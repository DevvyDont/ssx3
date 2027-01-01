<!-- Published copy of the working note online/CTM3_TECH.md (privacy-scrubbed and regenerated): do not edit it here. -->

# Online Conquer the Mountain: the technical investigation (round CTM-T, 2026-12-20)

The user (2026-12-20, paraphrased in ~/ssx-scratch-backup/ctm3/USER_GOALS.md): online Conquer the Mountain (CTM), solo
and 2-player co-op, **unlocks every online cosmetic**, its **medals and events count for the leaderboards**, and its
riders earn their **money, stats and gear** (not maxed). So the career's progress must be trusted by the hub. This
note is the technical side; round CTM-D covers the game design (its questions are the user's seven). It builds on
docs/online/CTM.md (v2, 2026-12-07: two humans on one mountain, the one-rider sites S1-S25, the probes) and changes
what v2 assumed: each player's own local save and casual trust between friends.

**Revised by round K0 (2026-12-20) for the user's answers (CTM3.md (private notes) section 3) and K0's probes (CTM3.md (private notes) section 4; the
report ~/ssx-scratch-backup/k0/final/REPORT.md):** no 45-minute reload (world segments trim their frame logs, 4.3);
a co-op rejoin mid-free-roam by **snapshot join** from the partner (5.6); collectibles and Big Challenges **credited
to both riders**, Big Challenges for **both riders at once** (8.2, 10); career runs on **the open boards, tagged**
(7.3); **alpha careers wiped** at the first public season (9); the plan re-estimated (11). Sections 2-4 are CTM-T's
measurements as they were.

Investigation only: nothing landed. Measured on fork 63962c5c (0.9.6 + the controls docs) in a scratch clone, Linux
-O2 server and headless -O2 clients on this PC's loopback, the user's disc read only. Marks: **[M]** measured here
(the run named, section 2), **[C]** read in the code (file named), **[U]** unconfirmed (an estimate or a guess, with
how to confirm it). Player-visible names follow memory mode-name-slopestyle ("event", never "race", for the general
term).

## 0. The answer, in plain terms

- **Run every online CTM session on the dedicated race server, solo too (option a).** The server's simulation is the
  only thing that ever writes a career; clients send inputs and career commands, exactly as online races do today.
  That gives leaderboard-grade trust with no new trust machinery, one code path for solo and co-op, and a solo
  session that feels like offline (a solo client predicts its own rider perfectly; nothing remote to mispredict).
  Re-simulating client logs (b) is cheaper in server time but lets a local session be rewound and slowed (tool-
  assisted runs nobody can detect), turns any Windows/Linux divergence into lost progress, and needs a pending-
  progress chain; keep it as a moderation tool, not the trust model. Client trust (d) is out: memory edits would
  unlock every cosmetic and fake records.
- **The career lives on the hub, not on the player's PC.** One online career per account (one wallet, one progress;
  attributes and gear per rider: 6.1): ten character records
  (0xF88 bytes each, the game's own `cBECharProfileDB`, the heap pointer at +0x288 zeroed) as the truth, stored as a
  blob in results.db with a decoded summary beside it (money, stats, owned and equipped gear, medals, completion) for
  the hub's looks, profile and checks. The client never uploads a record; it receives read-only copies. The offline
  career and its save stay untouched.
- **A session is a chain of segments.** Each segment is one server session (one descriptor) started from the hub's
  committed records and ended by a commit back:
  - **world segments**: free roam on path 0 (Free Ride's world with `career 1`), 1-2 riders, collectibles, money,
    Big Challenges;
  - **event segments**: one career event run as an online race session (heats, results, input log, replay, boards),
    with the career's rules and rewards.
  The boundaries fall where the offline career already shows a load (an event's start and end, Transport, the
  lodge), plus a drop, a reconnect and a long pause. Measured reasons: a rejoin today replays a session from tick 0
  at 5.5-6.5x real time (an hour's world session: about 10 minutes of catching up), and the server and client keep
  every frame in memory (156 bytes a tick: 34 MB an hour, doubling arrays). Segments keep every log, replay,
  catch-up and re-check bounded, and they let solo and co-op reuse the race machinery that already works.
- **Measured cost** (section 2): a 2-rider world segment that streamed the whole mountain costs the server less per
  tick than a race (0.155 ms against 0.235 ms mean, -O2 on this PC) but more memory (118 MB against 45 MB peak), and
  each section load is one long tick (9-30 ms here; about 20-120 ms estimated on the VPS). Today's VPS (2 vCPUs, 3.7 GB)
  holds about 12-17 CTM sessions beside the 4 race servers [U until a box test]; a hundred concurrent players needs
  a second box or a larger plan.
- **What the design must respect** (section 10): a Transport or an event that both riders take together is a
  segment boundary (cheap); one rider leaving while the other keeps riding needs per-rider machinery (v2's travel
  routine, model B's outside rider: more rounds). A solo session can pause (the server freezes the world); co-op
  cannot without both agreeing. A drop in solo commits at the drop and ends the segment; a co-op drop parks the rider
  and regroups. The lodge shops between segments, validated by the game's own shop code on the server.
- **Plan** (section 11): solo online CTM first (rounds K1-K8: the records on the hub, the segment chain, world and
  event segments, the lodge, the looks, the boards), then co-op on top (K9-K13: v2's two-rider sites and the CTM-D
  rules). The offline career, the classic gate and the PS2 build stay as they are.

## 1. What changed since v2, and what it removes

| v2 (2026-12-07) | Now |
|---|---|
| Each player's own save; the lobby uploads the record | The hub holds the career; the server creates and writes it; no client upload |
| The server checks uploaded records (F8: CRC, ranges, gear) | Nothing to check: every record byte comes from the server's simulation or the hub's own shop job |
| The client writes its save at career commits (CTM2: the host writer, F2's reload) | No online save on the PC; the client's memory gets the offline career back after a session (UnpinProfiles, F2) |
| One long session, regroups only on reconnects | A chain of segments, boundaries at loads |
| Co-op only, "nothing is ranked" | Solo and co-op; events feed the boards; cosmetics unlock |
| Lodge between sessions, offline | Lodge between segments, validated on the server |

What v2 still gives unchanged: the measured two-human race fixes (B1, CTM.md 6.1), the per-rider career context
(2.3), the collectibles' per-location pools (2.4), the Big Challenge path (2.5), the seeded reward stream (S12), the
hash coverage (2.12) and the whole site audit (1.9, 6.6).

## 2. Measurements

**Setup [M]:** scratch clone of fork 63962c5c; `host_build.py --opt 2` (Linux client) and `--opt 2 --target server`;
loopback sessions on this PC (Ryzen 9 9950X3D, WSL2), one at a time: the keyed ssx3_server (connect tokens, sealed
packets, `SSX3_NET_INPUT_LOG`), one headless client at SCHED_IDLE riding a scripted pad (forward, a jump every 5 s,
random steering bursts), the other human slot on the server's bot; `/usr/bin/time -v` around the server. World runs
are online Free Ride on path 0 (the closest thing to a CTM world segment that exists: the career's world scripts and
streaming without its money, flakes and missions), Peak 3's backcountry from the top, riders apart
(`SSX3_FREEROAM_SPAWN`), with `SSX3_FREEROAM_PLACE` moving the riders' locations over the whole mountain so the
section commits of a long session happen (as rounds MEM1 and FS1 did). Scripts: ~/ssx-scratch-backup/ctm3/tech/scripts/.

### 2.1 The server per session

| Run | Ticks | Update per tick: mean / p99 / max (ms) | Ticks >= 8 ms / >= 16.7 ms | Process CPU (user + sys) | Peak RSS |
|---|---|---|---|---|---|
| r1: race, Snow Jam, 2 humans + 4 AI | 19,927 (5:32) | 0.235 / 0.404 / 1.49 | 0 / 0 | 13.5 + 5.4 s in 352 s: **5.4 %** of a core | 45 MB |
| w2: world, 2 humans apart, 12 commits over the mountain | 36,001 (10:00) | **0.155 / 0.303 / 29.6** | 11 / 6 | 20.2 + 9.5 s in 601 s: **4.9 %** | **118 MB** |
| w1: world, 1 human, 6 commits | 36,001 (10:00) | 0.129 / 0.244 / 23.8 | 6 / 4 | 19.0 + 9.7 s in 594 s: **4.8 %** | 97 MB |
| t1: world, 2 humans, no commit (1 min) | 3,601 | 0.155 / 0.286 / 0.76 | 0 / 0 | 3.0 + 1.3 s in 86 s | 35 MB |

- **A world segment is cheaper per tick than a race** (no AI riders) but its tail is the **section commits**: each
  load commit settles on one tick, 9.4-29.6 ms here (w2's twelve: 18.1, 13.7, 9.4, 29.6, 18.9, 17.0, 11.3, 20.8, 5.6,
  then an unload of 25 sections settling over 8 frames, 117 ms in all, its longest tick 11.8 ms, then 18.2, 13.6)
  [M]. Every one of w2's 11 ticks over 8 ms was a commit's (the server's slow-tick lines against the commit ticks). A race has none: its sections are resident from the start.
- **Memory follows residency:** the world server's peak grew with the pool (81 -> 337 of 384 blocks used, the arena's
  high-water 78.4 -> 85.3 MB) [M]. Free Ride's eviction is lazy, so a long session tends to the full pool: budget
  about 120 MB per world session, 45-50 MB per event segment.
- **The update is a fifth of the process's CPU** (w2: 5.6 s of updates in 29.7 s of CPU); the rest is the network,
  the hash chain, the logs and the 60 Hz wake-ups (sys 9.5 s). ALPHA.md (private notes) 3.2's "20 or more races by the mean" counted
  the update only.
- **On the VPS:** the same race's update mean is 0.48-0.54 ms there (ALPHA.md (private notes) 3.2, round DP) against 0.235 here, so
  the box is about 2.0-2.3 times slower per tick [M ratio]. Scaled: a world session about 10-11 % of a vCPU at the
  process level, a commit's long tick about 20-120 ms [U: a box run of section 2's world script confirms it].

### 2.2 The client in a world session (w2)

- 1,199 state hashes checked, **0 bad**; 1,334 rollbacks (depth 2, from the bot's slot it predicts), restore 0.08-0.09
  ms, a re-simulated tick 0.18-0.20 ms with its point; the ring's lean points 65.9 MB at the top of Peak 3, **84.9 MB**
  after the commits [M]. MEM1's fr6 had 0.074 ms a point and 0.24 ms a restore at 384 blocks (MODES_ONLINE.md 12.6).
- **Smaller than a race's set:** the race client (r1, six riders) had 178.8 MB of lean points against the world's
  84.9 MB; the hash-confirmed snapshots a desync restores (SESSION.md 18) were 1.4-1.9 MB (0.32-0.45 ms) in w2
  against 2.0-2.9 MB (0.57-0.77 ms) in r1 [M]. Two riders and no AI write fewer pages a tick than six riders, even
  with the whole mountain streaming.
- Peak working set 197 MB headless (a rendered Windows client in MEM1's six-rider run: 323 MB).
- **A solo client never rolled back** (w1: 0 rollbacks in 36,001 ticks, 0 bad of 1,199 hashes, 54 of its own inputs
  late at the server and repeated with no difference) [M]: with no remote slot there is nothing to mispredict; only a
  late input that the server's repeat gets wrong costs a rollback. That is why a solo session on the server feels like
  offline.

### 2.3 Re-simulation (for option b and for checks)

The race server's replay mode (`SSX3_NET_REPLAY`, LEADERBOARDS.md 12.3) re-ran each live run's input log on the same
-O2 server build, with the live run's test switches [M]:

| Log | Ticks | Result | Wall | CPU (user + sys) | Peak RSS |
|---|---|---|---|---|---|
| r1 race | 19,927 | MATCH: 664 state and 664 motion hashes | 21.8 s | 5.7 + 1.2 = 6.9 s | 39 MB |
| w2 world, 2 riders, 12 commits | 36,002 | **MATCH: 1,200 + 1,200** | 38.7 s | 7.2 + 2.3 = **9.5 s** | 111 MB |
| w1 world, 1 rider, 6 commits | 36,002 | MATCH: 1,200 + 1,200 | 38.4 s | 6.8 + 2.0 = 8.8 s | 88 MB |

- **A world session's log re-simulates exactly**, section commits included: the first time a Free Ride log has been
  re-run (L4 and RY re-ran races and Jams).
- **Re-simulation costs about a third of live hosting** (w2: 9.5 s of CPU against the live server's 29.7 s for the
  same 10 minutes; the live process pays for the network and 60 wake-ups a second), boot and load included: about **1
  minute of this PC's CPU per hour of 2-rider play**, so 2-2.3 minutes of a VPS vCPU [U, scaled], with no deadline.
- The replay is paced (its wall time is 3-4 times its CPU: the vblank runs at most 32 times as often), so a batch
  of re-runs is cheap to schedule at low priority.

### 2.4 From the code

- **The frame logs grow without bound** [C pc/net/session.cpp `Grow`, protocol.h `PcNetFrameRec`]: the server keeps
  every closed frame (`log`, 4 + 6 + 6 x 24 = 156 bytes a tick, whatever the human count) and the client every
  confirmed one, in arrays that double from 4,096 entries. An hour is 216,000 ticks: 33.7 MB, a 41 MB array; four
  hours 164 MB, plus a transient copy at each doubling (realloc). Beside them the group hashes (64 words per 30
  ticks: 1.8 MB an hour) and the cost samples (4 bytes a tick). On the 32-bit Windows client a 164 MB contiguous
  realloc late in a session is a crash risk (the session log's out-of-memory exit, 4).
- **A rejoin replays from tick 0** [C SESSION.md 8.3; M 14.5]: a new process's rejoin loads the course and fast-
  forwards the whole frame log at the catch-up rate, 330-390 ticks a second (5.5-6.5x real time) measured in round
  N3E; this round's -O2 replays ran about 930 ticks a second, boot and load included (2.3), so an -O2 client might
  reach 15x [U]: an hour's segment would still be about 4 minutes of catching up; a desync
  late in a session normally restores a local hash-confirmed snapshot (SESSION.md 18), but the reload from tick 0 is
  its fallback. Byte images cannot go from the Linux server to a Windows client (DESIGN.md 4.6.4).
- **One race server process per session** [C ssx3hub/races.py `launch`]: a descriptor of at most 4,096 bytes, the hub's
  cap `SSX3_MAX_RACES=4` on ports 37400-37403 (install.sh), the process's start hashes 189 MB of disc data (478 ms
  here [M], 0.5-2.1 s on the box: TOKENS.md 5). Free Ride already allows sessions with no time limit.
- **Input logs** [M]: w2's 10 minutes of two slots (one scripted pad, one bot) made 24,669 bytes. A person's pad costs
  72-85 bytes a second (REPLAYS.md 2): about 300 KB an hour a rider.
- **The career record** [C include/be/bedbprofile.h, src/be/beintbagt.cpp]: everything a career owns is in the
  0xF88-byte `cBECharProfileDB`: money and lifetime earnings, the seven attributes (`statDB`, 5-55), the 525 gear
  slots (`mBolts`: id and flags, owned / visible / equipped), the uber tricks (+0xBE6, 0x1FE bytes:
  `cBEBAGTInterface_stagedTricks` commits there), medals and best scores (`mScoreStats[26]`,
  `mPeakMainEventMedals[3]`), collectibles (`mCollectibles[23]`), Big Challenge flags (`mMissions[88]`), peak passes
  (+0x278), rewards and songs (`tRewardBits`), relations, messages. Offline, money is per character: each has its own
  career (online one for the account: 6.1).
- **The career's randomness** [C src/be/beintreward.cpp]: three `BXrand()` draws (random rewards and bolts: lines 349,
  455, 513). `BXrand` is the presentation stream online (DESIGN.md 4.3), so a reward could differ between the server
  and a client: v2's seeded career stream (S12) is required.
- **Today's online looks** [C ssx3hub/gear.py `look_ok`; HUB.md 17.2]: the client reads them from the player's offline
  career record (the shown bolts) and the hub accepts any 64 valid ids (every online cosmetic unlocked today: HUB.md section 11).
  The uber tricks travel the same way (`ubers` lines, round DS). Every online race rides `stats_max 1`
  (pc/net/race.cpp `LoadStats`; with 0 the race would take each machine's own boot profiles, a desync).

## 3. Authority: where the career lives and how it is trusted (topic 1)

### 3.1 What must be trusted

Every change to a career record: money (riding, tricks, places, flakes, Big Challenges, the earnings trophies),
medals and best scores, collectibles, Big Challenge flags, peak passes, rewards, the lodge's purchases (gear,
attributes, uber tricks, songs), and the equipped look; plus every run that goes to a board. A client may send only
what a player does: pad inputs and career decisions (accept, join, Transport, ready, dismiss, the lodge's order).

### 3.2 The options

| | (a) Live server, solo too | (b) Client runs solo; the server re-simulates the log | (c) Hybrid: live co-op, verified solo | (d) Client trust + plausibility |
|---|---|---|---|---|
| Who writes the record | the server's simulation, as it runs | the client's, then the server's re-run replaces it | (a) for co-op, (b) for solo | the client |
| Cheats it stops | everything but macros (as races: DESIGN.md 5) | edited memory and data; **not** rewinds, slow motion or retries inside a session (the local session has snapshots: the rollback ring is one), so a log can be tool-assisted | as (a) / (b) | almost nothing: money, medals and gear within ranges, every cosmetic |
| Boards | every event run, as races today | only with live runs or wall-clock checks streamed during play (which is (a)'s network dependency again) | co-op runs only, or solo runs flagged | no |
| A Windows / Linux divergence | a resync (SESSION.md 18); the server's record stands; nothing lost | the session's progress fails verification (lost, or a manual review) | (b)'s risk for solo | none detected |
| Feel | solo: offline-like (own input predicted exactly; a hold of one round trip per section commit; a drop ends the segment); co-op: as online Free Ride | offline (pause, no holds); progress "pending" until checked | | offline |
| Needs a connection | yes, throughout | at the start and at upload | | at upload |
| Server cost | a process per segment: about 5 % of a core here, 10-11 % of a VPS vCPU, 45-120 MB | about a third of (a)'s CPU (w2: 9.5 s against 29.7 s for the same 10 minutes), no deadline (batch, low priority), only memory while it runs | (a) for pairs | none |
| Code | one path (solo = co-op with one human); the race machinery reused | a client-side session runner and log writer, an upload and queue, pending records chained between sessions, re-runs on the release that made the log (two releases a day in the alpha: REPLAYS.md 3) | both paths | small, but useless |

**Recommendation: (a) for solo and co-op.** It is the only option where the boards and the unlocks are as trusted
as today's races without new machinery, it costs no lost progress when a client diverges, and it is one code path.
Its costs are a connection for the whole session (the user already wants online-only), server capacity (section 4:
fine for the alpha, a bigger box later) and a few feel details (a section commit's hold, no pause in co-op). Keep
(b)'s tool (`SSX3_NET_REPLAY`, inputlog_check.py) for what it already does: moderators re-check kept runs, and the
box can re-run a crashed segment's log to recover its progress (section 5.6).

### 3.3 What the client may never write

- No record bytes: the hub creates a career by asking the server for a fresh one (the game's own `init` and starting
  gear, from the box's disc) and stores only what servers return.
- No results, money, flakes, medals: they come from the confirmed simulation.
- The lodge's order is a proposal: the server applies it with the game's own shop code and refuses what the game
  would (section 5.5).
- The look: equip choices are proposals checked against the online career's owned gear (section 6.4).
- Commands are simulation inputs: an invalid one (a Transport to a locked peak, an accept with no offer) does nothing
  in the simulation, on every machine alike.

## 4. Server cost and capacity (topic 2)

### 4.1 Per session

| Segment | CPU (VPS, scaled from section 2) | Memory | Deadline risk |
|---|---|---|---|
| Event segment (a race with 4 AI, a trick event) | like a race: update about 0.5 ms mean, the process about 11 % of a vCPU | 45-50 MB | as races (measured fine at 6 at once) |
| World segment, 2 riders | update about 0.35 ms mean, the process about 10 % of a vCPU | up to about 120 MB (the full pool) | one long tick per section load: about 20-120 ms [U]: the clients already hold at a commit, so a player feels at most the hold they feel today; another session on the same vCPU can be late by that much |
| World segment, 1 rider | update about 0.3 ms mean, the process about 10 % of a vCPU (the overhead does not halve with one rider) | about 100 MB | as above, fewer commits |
| A solo world segment frozen by its pause (5.4) | the update stops, but the process's own work (network, wake-ups: four fifths of w2's CPU) goes on [U]; a long pause ends the segment | as before | none |

### 4.2 How many fit on today's box

The alpha VPS: 2 vCPUs (Haswell), 3.7 GB (3.3 GB available), the container capped at 2,500 MB (OPS.md (private notes) 1), 4 race
servers at most today, the hub (one Python process) and Caddy beside it.
- **By memory:** 2,500 MB less the hub (about 200 MB [U]) and 4 race servers (about 200 MB) leaves about 2.1 GB:
  about **17 world sessions** at 120 MB, or 40 event segments.
- **By CPU:** at 10-11 % of a vCPU each, two vCPUs at a 70 % ceiling (the deadlines need headroom) carry about
  **12-14 sessions** beside the races [U]. The update alone (ALPHA.md (private notes)'s way of counting) would say 30+.
- **So about 12-17 concurrent CTM sessions** on today's box, which covers the alpha (2-10 testers: even all of them
  solo at once). Confirm with a box run before raising caps: race_load.sh with the world descriptor of
  scripts/srvrun.sh (the coordinator runs it; this round never touches the VPS).
- **Ports and caps:** CTM sessions last hours, so they must not take the 4 race ports. A separate pool (for example
  `SSX3_MAX_CTM` sessions on their own port range, the ufw rule widened) with its own "Waiting for a server" state.
- **Disc and start:** each segment's server hashes 189 MB at its start (0.5-2.1 s on the box). A segment boundary
  is a load anyway; the hub can pass the release's known data hash later to skip it (a small change, after a check
  that the disc is the one hashed).

### 4.3 Hours-long sessions

- **Segments bound everything** (section 5.2): the frame logs (34 MB an hour each side), the input log (300 KB an hour
  a rider), the catch-up after a rejoin, the replay of a desync's fallback, the re-check of a kept run.
- **A world segment has no time limit (K0, superseding the 45-minute reload):** it keeps no free-roam replay (the
  user's answer), so the server and the clients **trim their frame logs** to a window (about a minute: the snapshot
  chain's 15 s, the rollback ring, a reconnect's gap) and write no input log [M K0 tr1: a 30 s window on the server
  and two clients, desyncs resynchronised through the trimmed log, a 5 s freeze caught up from the server's window,
  0 bad hashes; each log under 1.3 MB whatever the length]. The group hashes and cost samples trim the same way. What
  a trimmed segment cannot do: a rejoin or a spectator from tick 0; a new process joins by the snapshot join (co-op,
  5.6) or the segment ends (solo, a regroup). Event segments keep their whole logs (replays, boards).
- **Commits inside a segment** (every 5 minutes and at each Big Challenge's end): the server writes the records to
  its run folder and the hub stores them, so a server crash loses at most 5 minutes (5.6).

### 4.4 Scaling past one box

- **Per session, linear:** about 0.1 vCPU and 120 MB each, so a 4-vCPU / 8 GB plan roughly doubles the box; a second
  box needs the fleet split DESIGN.md 7 planned (the hub allocates a server on an agent; the career stays with the
  hub). Rough guide [U]: 100 concurrent CTM players are 50-100 sessions, 5-10 GB and 6-12 vCPUs.
- **Re-simulation (b)** would cost about 1 minute of this PC's CPU per hour of 2-rider play (2-2.3 minutes of a VPS
  vCPU) [M, scaled], without deadlines (a batch at low priority), so the same box could verify far more solo play
  than it can host live. It is the scaling lever if solo play ever outgrows the
  budget, at the price of 3.2's cheats and complexity; not needed now.
- **Egress:** a 2-rider world session sends about 2 x 250 B x 60 = 30 KB/s (TOKENS.md 7's per-client figure), 0.1 GB
  an hour [U]; a month of 10 testers playing 20 hours each is 20 GB. Check the plan's quota.

## 5. The open world online (topic 3)

### 5.1 What is already proven

Free Ride's world runs on the race server with per-rider locations, the union of the riders' sections committed on
the tick (D + 32), the client's hold, lazy eviction, never a rider's own location evicted, and MEM1's 384-block pool
(any six locations) [M OF2, MEM1, FS1]. This round's w2: two riders apart, twelve commits over the whole mountain, 10
minutes, 0 bad hashes of 1,199, rollback costs unchanged [M]. A world segment of CTM is that world with the career's
hooks turned back on (`freeroam_collectible`, `_cash`, `_mission`, `_game_mode`, `_hud`, `_paths`: CTM.md 1.8).

### 5.2 Segments

A **CTM session** (what the player starts from the hub and ends by quitting) is a chain of **segments**; each is one
server session from a descriptor, as every online race is.

| Segment | What runs | Starts from | Ends at |
|---|---|---|---|
| World | path 0, mode 4, event 12, `career 1`; 1-2 humans, no AI (a Big Challenge's mission riders apart); each rider at its own place | the committed records and each rider's spawn: a location and a session or start point (the career's `locLastHub`, an event's end area, a Transport target) | an event both join, a Transport, the lodge, a solo drop, a regroup, a long solo pause, Quit (no time limit: 4.3) |
| Event | one career event as an online race session: its course, heats, 4 AI (or the CTM-D rules), the career's handler and rewards; input log, replay, boards | the records committed at the world segment's end | the event's end (its results), a Quit (a DNF) |

- **Why segments** (2.4): bounded logs and memory, rejoins and fallbacks that never replay hours, re-checks of a
  kept run that re-run minutes, and the event segments reuse the race session whole (heats, the barrier, results,
  the hub's records, replays, spectators later).
- **The boundary is a load the career already has offline:** an event's start (EventStart's course load) and end,
  Transport (SectionLoad), the lodge (End -> the FE). Online it adds the server's start (0.5-2 s) and the clients'
  connect; the loading screen covers it (the user's question 7: a two-player loading screen fits here).
- **The commit at a boundary:** the old segment's server writes each human's record at its last tick; the hub
  stores them (6.1) and starts the next segment's server with them. The world's own state (breakables, the weather,
  the AI's places) restarts, as it does offline at a location load.
- **A segment's descriptor:** Free Ride's or a race's lines, plus `career 1`, each human's record hash and spawn,
  `stats_max 0` with the attributes taken from the records (never from a machine's own profiles: 2.4), looks and
  uber tricks from the records (no `look` / `ubers` lines). The records (3,976 bytes each) go to the clients in a new
  message after the accept (the descriptor's 4 KB carries only their hashes; v2's N4), and into the input log (7.3).

### 5.3 Two riders apart; Transport and loading for one or both

- **Both riders together** (a Transport vote, an event both join): one boundary, one load for both. No per-rider
  travel code at all: the next segment spawns both at the target. **Cheapest.**
- **One rider alone while the partner keeps riding** (a solo Transport in co-op, model B's solo event): needs v2's
  host travel routine (park rider k, the union commit loads the target, `putAtStartpoint` on rider k only: CTM.md
  2.7, B2) for a Transport inside the world segment, and for a solo event a second session for the leaver (an event
  segment of one) while the partner's world segment goes on with a parked slot; the leaver comes back by a regroup
  (both reload: 5.6) or by catching up the partner's segment (its age / 6: a 10-minute segment is about 100 s of
  catch-up [M rate]: too long; so a regroup).
- **Session points** (the same location, no load): per rider by `putAtStartpoint` on that rider only, inside the
  segment (v2's S9 / S10 through the career context). Cheap.
- **The lodge:** a boundary for both. In co-op the rider at the door asks, the partner's yes takes both in (5.5).
- **Memory with two apart:** each rider's location and the next plus an event's course are at most four locations;
  w2 rode two riders over eleven locations in 10 minutes inside the 384-block pool [M].

### 5.4 Pausing

- **Solo can pause.** A pause is a career command: the server stamps a freeze at tick T, every machine stops advancing
  the simulation from T (the game's own pause state; the menu is local presentation), and a resume command at U
  restarts it. Nothing remote waits on it. After a long pause (say 10 minutes) the server commits and ends the segment;
  unpausing starts the next segment from there (a load). The game's own pausing prompts (a Big Challenge offer, the
  Message Center, the FAQ popups: S7) can pause a solo world the same way. **K0 [C]: the overlays cannot read the timeline's pad while the
  world is frozen**: they read `SSXApp->Inputs` (cFEInput), which online carry the timeline's pads only as they are
  fed at a simulated tick (pc/net/race.cpp `PcRaceTickInput`, from the AI's tick), and the offer's pause state 3
  simulates none. So each prompt's answer is a career command, as above.
- **Co-op cannot freeze for one player.** Menus run over the live world (online races' pause, SESSION.md 14.2) and
  the rider rides on with neutral input; a freeze only when both ask (a design choice for CTM-D).

### 5.5 The lodge

The offline lodge is an FE state (End -> the FE's lodge -> TrackStart: CAREER.md), a whole-game purge that cannot sit
inside a simulation two machines share. So: a boundary.
- **One lodge for both (round COLODGE, 2026-12-31).** In co-op the lodge is a place the duo is in together. This
  replaces the lone visit (rounds K12, LODGE1, LODGE2: one shops, the other rides on), whose dead ends were a
  partner's Transport that ended the ride with one still inside, and a second rider at the door with no lodge.
  - **The door asks** (pc/ctm/world.cpp, `PcCtmWorldLodgeDoor`): the asker stands (`kPcCtmStopLodge`) while the partner
    answers a vote card, Cross or Triangle. Yes: `PcCtmBoundary(station, 4, location)`, the segment commits and ends for
    both. No, or no answer: the asker rides on, and the door asks again only after it has been away from it for 300
    ticks. A partner on a Big Challenge is not asked (`kVoteBusy`); one who has lost the connection is not either: in at
    once. A Transport to a station stays the Transport vote; that station's own door then asks.
  - **The hub** (career_sessions.py `lodge_open`, `lodge_call`, `lodge_step`, `lodge_sweep`): the session parks with
    `shared` = each one's menu, who is ready, who is here. `POST /v1/career/session/lodge {menu, ready, alone?}` says
    them; the session's JSON has both as `coop.lodge`. Each one's orders are shop jobs on their own career, as before.
    Both ready and no order running: the next world segment at the lodge's door, side by side
    (`start -3`, the waiting server of round COFLOW).
  - **Never stuck:** the page offers "alone" when the partner's game is gone (its event stream
    closed for `CTM_LODGE_GONE_S`) or this rider has been ready for a minute (the page's rule; the hub only asks that
    they are ready). The other keeps its lodge (`away: lodge`) and follows by Continue, a regroup. Leaving the session in
    the lodge leaves the other's lodge open.
  - **Never lost, never doubled:** the client sends what changed about 1.25 s after the buying stops (`Stored`,
    hublodge.cpp), not on the way out: a crash or a drop costs at most the purchase of that moment. A refused order says
    why in plain words and puts the stored career back, in the shop's own screen too: Buy Attributes, Buy Gear and Buy
    Tricks show copies of the money and points they took when they opened (`ShopAgain` takes them again).
  - **The partner on the screen** (pc/hub/lodgeduo.cpp): a panel beside the game's shop menus, and the page of both
    riders where Return to Game used to leave: attributes, what is new since coming in, Ready. "Coming
    in" is the career each one entered with (`coop.lodge`'s `from`); who stays when the partner rides on keeps it
    (`station.from`), a restarted game included.
- **Recommended:** the rider enters the lodge door -> the segment commits and ends for that rider -> the client opens
  the game's own lodge screens (Equip Gear, Buy Gear, Buy Attributes, the uber tricks, Music) on a scratch copy of the
  online record (never saved) -> Return to Game sends the hub an order: the items bought, the attributes bought or
  sold, the equips, the uber choices, the playlist (derived from the copy's changes) -> the hub runs a **shop job**:
  the release's server binary in a headless mode loads the committed record and applies each step through the game's
  own functions (`cBEEconInterface::buyAttribute` / `sellAttribute`, `setBoltBought`, the equip rules
  `applyBoltRules`, `cBEBAGTInterface`'s choices) with the disc's prices and locks, refusing what the game would
  refuse (money, a locked peak's store, an item of another character) -> the new record -> the next world segment
  starts at the lodge door. Cost: a short process (the boot and the back end's tables, no course: about 1-3 s [U]).
  **K0 [C]:** `buyAttribute` refuses short money and the cap itself, but `buyBolt` checks nothing (`reduceMoney` can
  go below 0): the store screen builds the list for sale and checks the price (src/fe/festatecharequipdetail.cpp),
  so the job re-applies those rules before each `buyBolt`.
- **Alternative:** the purchases as simulation commands inside a world segment (an in-world shop overlay). Avoids
  the boundary but needs the FE's shop screens as an in-game overlay (their rider preview, memory): a large round for
  little gain.
- **Alternative:** a Python copy of the price rules on the hub (a price table the release's server dumps from the
  box's disc). Cheaper to call, but a second implementation of the game's rules to keep equal.

### 5.6 Drops, reconnects, regroups, crashes

- **Solo drop:** the server freezes the world at the drop (5.4), commits at that tick and ends the segment; the
  return starts a new segment from the commit, at the place of the drop (a load). Progress lost: none. (Today's
  Rejoin would replay the segment from its tick 0 at its age / 6: worth it only for a segment a few minutes old, so
  not worth a second path.)
- **Co-op drop:** v2 (2.10): the dropped rider is parked (frozen, a ghost, earning nothing; no bot rides a career),
  the partner rides on; the return is the **snapshot join** below (K0), or as its fallback a **regroup** (a boundary
  for both: commit, a new segment with each rider at the session point nearest where it was), held until the staying
  rider's event or Big Challenge ends (at most 60 s).
- **A connection that drops in co-op (round CTMDROP1, 2026-12-29; replaces the hold and the regroup above for a game
  that is still running).** The server never holds a segment while one rider is there.
  - *In the world:* after 0.5 s of silence the server's bot steers the absent rider, as in any online event; it answers
    no prompt, starts no event, takes no Transport, and a Challenge does not fail or run out for that rider. 150 ticks
    later (3 s in all) the rider is parked. The first tick that is the player's own again puts the rider beside the
    partner (where the partner had ground under it some 2 s before) and the ride goes on. Nobody loads.
  - *Parks are simulation:* they follow from the frames' own AUTO and ABSENT flags on one tick on every machine, so
    there is no command, no echo and no hash hold to wait for (what made a desync unrecoverable in co-op).
  - *Catching up in place:* a world keeps 3,600 ticks of frames, so a game silent for up to 30 s catches up from its
    own state; a co-op career's client waits 30 s before it gives up (10 s in other events).
  - *In an event:* the normal race's rule: the bot until the player is back, its finish counting as the player's. A
    player still gone at the end is named (`[ctm] gone at the end: slots MASK`), the hub marks them away, and the
    partner does not wait for them to load the next world.
  - *Nobody there:* the segment holds (5 s in a world, 11 s in an event), commits and ends, as before.
  - *A game that was closed and started again* still regroups in a world (both load): the partner's snapshot leaves
    stale tables in a new process. In an event it catches up from the event's whole log and rides on.
  - *Two desyncs within 3,600 ticks* in a world: a regroup; the server hands nobody back after the second.
- **A co-op rider back mid-free-roam: the snapshot join (K0, the user's answer 17).** The partner's client runs the
  same Windows exe and keeps hash-confirmed snapshots (SESSION.md 18). The returning rider's new process loads the
  segment's start, **replays the segment's section commits from its own disc** (the server's list; the block layout
  follows the commit sequence alone [M K0 B2, B3]), sends its page hashes, receives through the server only the
  16-byte chunks of the partner's snapshot that differ (or a copy instruction for chunks it holds elsewhere: about
  0.3-0.6 MB, game state only [M K0 B3G]), restores it (5 ms) and catches up the seconds since from the server's
  frames, as SnapResync does; the partner never reloads. A whole set moved between two processes of the same build
  re-simulated to the same hashes for 1,600 ticks [M K0, Linux and Windows; on Windows the game's 10 pointers to
  its host objects must stay the joiner's: the host objects get a fixed address there]. Without the commit replay the
  difference would hold the sections loaded since the start (8.3 MB of disc data [M K0 B]): never sent (rule 1).
  Fallback: the regroup (no partner snapshot, a failed check, a desync during the join). The server's own snapshot
  cannot serve it (Linux image, Windows client).
- **A co-op rider back from its lodge (round LODGE1): its own snapshot.** Its game keeps the newest hash-confirmed
  snapshot of the world as it leaves (56 MB of host memory, nothing on disk), loads the segment again on Continue,
  replays the section commits from its own disc, puts its own snapshot back and catches up from the server's frames;
  the partner rides on and loads nothing. Nothing from the partner's process comes into it: the exchange is with the
  server alone. The lodge's purchases ride in on one tick: the hub hands the career the lodge left to the segment's
  server (`career SLOT HASH` in its control file), the server sends it to both games ahead of the unpark, and every
  machine changes the rider's record at the unpark's tick; that rider's commits are made from that career on. A
  parked rider's record earns nothing, so the change loses nothing; what the partner earns meanwhile is the partner's
  own career's, as in every park. A visit over 4 minutes, a new process, or any failed step: the regroup. The parts,
  the limits and the numbers: section 11, LODGE1.
- **A partner who joins later** (drop-in co-op, at the lodge or between events): a regroup (a segment start).
- **A desync:** the snapshot resync (SESSION.md 18). A trimmed world segment has no reload from tick 0: the fallback
  is the snapshot join (co-op) or a commit and a new segment (solo).
- **A server crash mid-segment:** the hub has the last commit (at most 5 minutes old); a world segment writes no input
  log since K0 (the trim), so the minutes since are lost; an event segment's log up to the last write. Option: the box re-runs that log offline (`SSX3_NET_REPLAY`) to the crash's last good tick and
  commits what it gives, so even those minutes are kept [U: needs the log written periodically, not only at heats'
  ends and exit; and a crash caused by the simulation would crash the re-run too].
- **The hub's restart:** lobbies and races are in memory by design (HUB.md 5.2); careers are in results.db. A running
  segment loses its hub, ends, and the player resumes from the last commit.

### 5.7 A solo world on the server

A solo world segment is the offline career's code with one human on the race server: the game's one-player
assumptions (one human, profile 0, rider 0) hold, so solo needs only the sites that any online career needs: the
seeded reward stream (S12), no save code in a session (S14), no Big Challenge preview (S21: a world rewind), the
pausing prompts (5.4), per-location collect pools (S3, S4, S17: Free Ride's union keeps several locations resident
where the offline game had one), the path-0 event handlers inside an event segment (one human: the retail handlers
as they are, with 5 AI), and the boundaries (8.2). That is why solo comes first (section 11).

## 6. The data model (topic 4)

### 6.1 What is stored

One online career per account: one wallet and one progress, whichever of the ten characters rides; each has its own
attributes and gear (CTM3_DESIGN.md 2.2 B, the user's answer 2; corrected by round K18: this section read it as the
offline game's profile, ten characters with a career each, and K1-K17 built that). The game's record stays as it is,
one per character: **all ten records of a stored career hold the same account part**, byte for byte, and each its own
rider's part:

| Part | Fields (cBECharProfileDB) |
|---|---|
| The account's | the first ride (+0x000), collectibles, Big Challenges, the peaks' flags (passes, open events), the last station (..0x27F); the money and lifetime earnings, the places visited, medals and bests, the peaks' medal counts, the highlights (+0xAC4..0xBBF); the best stats, the messages with their read bits and group flags (+0xDE4..0xF0F); the awards received (+0xF28); posters, cards, art, videos, toys, songs, the playlist, the cheat characters owned, the radio mode (+0xF30..0xF87) |
| The rider's | the AI's difficulty (+0x280: it follows how that rider, with its attributes, does), the gear owned and worn (+0x28C, +0x290), its id, its relations to the other riders, the seven attributes, the uber tricks (+0xBC0..0xDE3); the chosen cheat character (the ext's `cheats`), the medals that gave it its item (the ext's `items_won`, below) |
| Unused by the game | +0xF10 (0x18), +0xF2C (4): left alone |

The table is in the code twice, compared by the hub's self-test: pc/ctm/record.cpp `kAccount` and tools/online/career_rec.py
`FIELDS`. **How it stays so:** the simulation rides the pinned records unchanged (one record per human, as before); when
the server, a client or the re-run builds a commit, the ridden record's account part goes into the other nine before
the hash (PcCtmAccountShare), and the shop job does the same with the record it shopped for. So the server's file, the
client's hash, the re-run's end commit and the store agree with no step of the hub's between them, and the next
segment may ride any character. A new career has it from the game's own init. The hub refuses a commit, a shop result
or a new career whose ten records differ in the account's part (`career_rec.shared`). Half cash for a medal the
account has, a peak opened once, a collectible gone for every rider: the game's own rules on that record.

**Gear that can only be won is won per rider** (the user, 2026-12-22; round K18b). The game gives one item for an event's
first gold or platinum (none for a silver or bronze, none for a platinum after a gold): a random one the rider lacks,
from the peak's pool for the 14 course events, from a pool of 12 for the 6 rival events and the 6 peak runs. Measured on
the disc: every rider has 5 / 5 / 4 and 12 of them, none also sold, so the 26 medals give each rider all 26. With one
career per account the game would give each medal's item once for all ten riders. So the ext keeps which medals gave each
rider its item: `items_won`, ten hex masks in the characters' order, a bit per score type (0-25). Hook
`career_medal_item` (cBERewardInterface::calculateUserTrackMedalRewards; pc/ctm/ctm.cpp): at a rider's own first gold or
platinum of an event whose medal the account has, the event's award category counts as not given and the game's
`awardUser` runs as on a first win: the pick from the career's reward stream (S12) among the items this rider lacks, the
item in the awards' list the game shows, the gear. Cash, medal counts, trophies and unlocks stay as on any repeat. The
ridden rider's mask is simulation state (the rollback page, the state hash), so the server, a client and the re-run
agree. In co-op each player's own rider and career. A career joined from before K18 has each rider's own golds in it.

Stored in results.db (SQLite, WAL, already the hub's transactional store with its backup path: OPS.md (private notes) 6), not in
the JSON state file.

```sql
CREATE TABLE careers (account_id INTEGER PRIMARY KEY, created_at REAL NOT NULL, format INTEGER NOT NULL,
    records BLOB NOT NULL,       -- 10 x 0xF88: cBECharProfileDB per character, +0x288 (mpBoltsMap) zeroed
    ext BLOB,                    -- PC-only career state (format below); NULL until needed
    seq INTEGER NOT NULL,        -- the commit counter
    hash TEXT NOT NULL,          -- sha256 of records + ext (what a segment's descriptor names)
    summary TEXT NOT NULL,       -- JSON decoded by the hub at each commit (6.3)
    updated_at REAL NOT NULL);
CREATE TABLE career_commits (id INTEGER PRIMARY KEY AUTOINCREMENT, account_id INTEGER NOT NULL, seq INTEGER NOT NULL,
    run_key TEXT,                -- the segment (races.run_key) that wrote it; NULL for a shop job or a migration
    kind TEXT NOT NULL,          -- new | segment | interim | shop | migrate (K18's join) | restore (moderation)
    character INTEGER, hash_before TEXT NOT NULL, hash_after TEXT NOT NULL,
    delta TEXT NOT NULL,         -- JSON: money, medals, flakes, items, stats changed (for the audit and the profile)
    at REAL NOT NULL, UNIQUE (account_id, seq));
CREATE TABLE career_blobs (hash TEXT PRIMARY KEY, bytes BLOB NOT NULL, kept_at REAL NOT NULL);
                                 -- every committed version (zlib), so a kept run re-runs and a moderator restores
```

- **Size [C]:** 39,760 bytes a career raw; mostly zeros and repeats (zlib takes it to a few KB [U]). A commit every
  few minutes of play: 1,000 accounts x 100 commits stay well under a GB; old versions can be thinned to the ones a
  kept run or a moderator needs.
- **One writer:** the hub, in the records' transaction, from a server's output file or a shop job's. A segment's
  commit checks `hash_before` equals the career's current hash (a stale or replayed segment cannot overwrite newer
  progress).
- **Co-op:** each human's career is its own row; a co-op segment commits two rows in one transaction.
- **Careers from before round K18** (tests only: the mode was never on for players): joined once, at the first open of
  the store by a hub with K18 (meta `career_schema` 1 -> 2; `career_rec.join_riders`): money and earnings added up,
  otherwise the best of the ten per field (the last station, the messages' list, the playlist and the radio mode of the
  character last ridden), each rider's own part as it was; a `migrate` commit, the version from before kept, one log
  line per account. A second open changes nothing.

### 6.2 Format and versioning

- `format 1` = the retail layout (include/be/bedbprofile.h, 0xF88, CHECK_SIZE-guarded): it changes only if the PC game
  changes the record, which it should never do in place. PC-only state (co-op counters, the online career's own
  flags, a per-career reward stream's counter if S12 needs one) goes in `ext`: a small tagged format (`key value`
  lines or a versioned struct), parsed by both the game and the hub.
- **A migration** is a function from format N to N+1 run by the hub at its first start on a new release (as results.db's
  schema 1 -> 2 -> 3 were: LEADERBOARDS.md 12.2, 15.1), logged per account, with the old blob kept in `career_blobs`.
  For changes the hub cannot make itself (the game's own rules), the release's server runs a migrate job like the
  shop job.
- **The simulation hash:** a segment's records are simulation inputs (the attributes and the gear's rules ride with
  them), so the descriptor names their hashes, the input log carries their bytes (7.3), and the state hash covers
  each human's record less +0x288 (v2 2.12 said every 60 ticks; K1 takes it every tick, in the clock group).
- **The career file** (K1): 6.5.

### 6.3 What the hub reads from a record (the summary)

A Python decoder (struct offsets from bedbprofile.h, a self-test against a record the game wrote) fills `summary` at
each commit. Round K18: `account`, once: the money and lifetime earnings, medals per peak, best scores per event,
collectibles per location, Big Challenges done, peak passes, the cheat characters owned, a completion percent (the
game's own Mountain stats: the formula read from the FE's code [U]); `characters`, each rider's own: the attributes, the
owned and equipped gear ids (`mBolts` flags), the uber choices, the chosen cheat character.
Nothing in the summary is ever written back: it is a cache, re-derived from the blob (RANKED.md 7.1's rule for
derived tables).

### 6.4 Looks and the profile

- **The lobby look** = the online career's equipped gear of that character (the record's flags), no longer the
  offline save's. `PUT /v1/me/riders` and the lobby's `look` verb keep their shape, but the hub checks each id
  against the summary's owned set for that character (today `look_ok` checks only the shape) and the client builds
  the look profile (profile 8+, `look_profile`) from the online record instead of profile 0.
- **Equip without a session:** choosing worn gear in the Riders tab's Customize is an equip-only shop order (5.5),
  so it is validated by the game's own equip rules (one item per slot, the polygon budget, the textures that exist:
  HUB.md 17.2).
- **Customize** today opens Setup Character on the offline career profile (HUB.md 12.4, still open there). With
  online careers it opens on a scratch copy of the online record and sends an order; the offline save is never
  written by the hub's screens.
- **Uber tricks online** (round DS's `ubers`): the same: from the online career's record (owned and chosen), checked
  by the hub; today any valid variant passes.
- **The profile** (RANKED.md 6) and the website gain a career block from the summary (peaks open, medals, completion,
  the characters' looks); money and attributes are the player's own business unless the design shows them.

### 6.5 The career file and the descriptor's career lines (round K1, 2026-12-20)

What a segment reads and writes (fork pc/ctm/record.h, record.cpp; tools/online/career_rec.py reads and writes the
same). **A career** = the game's ten character records (cBECharProfileDB, the retail layout, character 0 Moby .. 9
Viggo in the game's order), each record's +0x288 (`mpBoltsMap`, a host pointer) zeroed, then `ext`; **its hash** =
SHA-256 of the records then the ext (the hub's `careers.hash`; Python's hashlib and the game's own code agree).

| Offset | Size | Field |
|---|---|---|
| 0x00 | 8 | `SSX3CAR1` |
| 0x08 | u32 | the header's size, 0x80 |
| 0x0C | u32 | the records' format, 1 (6.2: the retail layout) |
| 0x10 / 0x14 | u32 | records (10), a record's size (0xF88) |
| 0x18 | u32 | the ext's size (0 .. 1,024) |
| 0x1C | u32 | the kind: 0 a career, 1 a commit at a commit tick, 2 a segment's last commit (its end) |
| 0x20 | u32 | a commit's number in its segment (1, 2, ...); 0 for a career |
| 0x24 / 0x28 / 0x2C | i32 | a commit's segment tick, human slot and the character it rode; -1 for a career |
| 0x30 | 32 | a commit's base: the hash of the career the segment started from (`career_commits.hash_before`) |
| 0x50 | 32 | the hash (a commit's: the career's next hash, `hash_after`) |
| 0x70 | u32 | a commit's segment seed (the descriptor's `seed`); 0 for a career |
| 0x74 | 12 | zero |
| 0x80 | 10 x 0xF88 | the records |
| then | ext | `key value` lines, ASCII, keys in order, no duplicates; unknown keys are copied through |

Little-endian, every field aligned. The game refuses a file whose header, size, +0x288 words, ext text or hash is off,
and a career whose records do not fit this disc's (each record's character, gear count and gear ids must equal the
boot record's: the kept bolt map indexes them). K1's one ext key: `reward_draws N` (S12's draws so far, the stream's
seed input). A commit's records and ext form a career: the hub stores them as they are (`records`, `ext`), the file's
0x50 as `hash` and 0x30 as `hash_before`, and derives `delta` (`career_rec.py diff` names the fields per record).

**The descriptor's lines** (pc/ctm/ctm.cpp; written only with `career 1`, so other descriptors are unchanged):
`career 1`; `career_rec <slot> <64 hex>` (each human's career by hash: one line per human); `career_commit <ticks>`
(the interval; default 18,000 = 5 minutes, at least 60). K1's rules: path 0, freeride 1, humans 1, stats_max 0, no
`look` / `ubers` lines for the humans (their looks are the records' own gear, their ubers the records' trick choices,
their attributes the records' `statDB`); events come with K3, two careers with K9.

**Where the files are:** the game reads `SSX3_CAREER_DIR/<hash>.ssx3car` (default the save folder; the hub's run
folder from K4, a client receiving the bytes in a message then) and the authority (the race server; offline, the
one process) writes `SSX3_CAREER_OUT/career-<seq>-s<slot>.ssx3car` through a temporary file, then logs the line the
hub reads (K4):

    [ctm] commit 1 kind commit tick 1800 slot 0 character 3 base <64 hex> hash <64 hex> file <path> (the interval);
          money $4000 (+4000), earned $4000 (+4000), collectibles 2 (+2), attribute points 35 (+0), reward draws 0

A client logs `commit N tick T slot S hash H` only (a desync alarm; the server's file decides).

**For K4 and K9:** one file per human slot and commit, so co-op's two careers commit as two files with the same
`seq` and tick (the hub's one transaction); the reward stream, its draws and the seed mix are per profile already
(profile 1's is K9's); the base hash in every commit lets the hub refuse a stale segment (6.1's check).

## 7. Leaderboards (topic 5)

### 7.1 Today

26 SSX 3 boards plus the Track Packs boards, one per course and event (`race-ara1`, `bigair-cba2`, `bcjam-abc1`,
`peakrace-ebc3`, ...), each account's best run, every online run counted whatever the lobby's rules, Showoff tagged
"1v1" on its event's Jam board, each heat its own run (LEADERBOARDS.md 1, 2, 13). The basis of "any rules count":
**every online rider has maxed stats** and the hub writes `cheat 0` (2). Top-10 runs keep their input logs and
re-run with `inputlog_check.py` (12).

### 7.2 What a career run is

- **The run comes from an event segment,** which is an ordinary race session: the server's crossing lines, the
  heats' results, the input log, the replay; the hub's `record_results` needs to know only that the race is a career
  event (`races.kind = 'ctm'`, the career event's id, solo or co-op).
- **Stats differ:** a career rider rides its own attributes (5-55 per attribute, the character's maximum 11 levels),
  so a career run is never faster than the same rider maxed: it can only be handicapped. That makes a career run on
  the existing board fair to everyone else; it is the career rider who rides at a disadvantage until maxed.
- **The career's events map onto today's boards:** races (locations 0-4) onto `race-*`, Slopestyle / Big Air / Super
  Pipe onto theirs, the backcountry's peak challenges onto `peakrace-*` / `peakjam-*` / `bcjam-*` where the event is
  the same course and objective [U: CTM-D's list of the career's events per location says which are the same], and the
  rest (the rival challenges, the Big Challenges, any duo-scored event) onto new boards.

### 7.3 Options

| Option | What | For | Against |
|---|---|---|---|
| A. Shared boards, tagged | career runs on today's boards with a "Career" (solo) / "Co-op" tag, as Showoff's "1v1"; the run row records the rider's attribute total | one board per course, as the user ruled for Showoff; a career player sees where they stand | a maxed online run and a career run side by side (fair: the career run is the handicapped one) |
| B. Career boards | `ctm-<event>-<loc>` (and `-coop`) apart from today's | like for like (career stats against career stats) | 26+ more boards, thin populations in an alpha |
| C. A plus progress boards | A for runs, plus account boards for what has no run: medals (golds), completion percent, flakes, Big Challenges done, the fastest 100 % (play time) | the user asked that medals and completed events count | progress boards need a rule against farming (one career per account: they are naturally once) |

**The user's choice (2026-12-20, answer 22): the open boards, tagged** Career / Co-op (A's runs; C's progress boards
stay the recommendation for what has no run). **CTM-T's recommendation was C.** Runs on the shared boards with a tag (the user's own Showoff ruling: a hard run counts where
everyone looks), plus a few progress boards from the career summary. New run boards only for what has no board today
(the rival challenges, Big Challenges with a score or time, duo scores if CTM-D picks a shared score).

- **Duo runs:** if co-op Freestyle has one shared score (CTM-D's question 1), the run belongs to two accounts: a
  `run_members` table (run id, account id) and a duo board kind, ranked by the pair (each pair's best). Per-rider
  scores need nothing new (each human's own row, as a 2-human race today).
- **What is recorded:** as today (time in ms on the game clock, score in points, the heat, the build, the epoch), plus
  the medal (the career's own, from the event's thresholds), the attribute total, `career 1`, solo / co-op.
- **Verification:** unchanged in kind: the server ran the event. The kept log must also hold the records the event
  started from (the attributes and the gear rules are simulation inputs): input log version 3 adds each human's
  record bytes (3,976 each, zlib) to its payload, so `inputlog_check.py` and the replay viewer re-run a career event
  alone [C: the replay runs from the log and the descriptor only today].
- **Epochs:** a change to the career's simulation (the handlers' AI count, a reward rule) is a simulation change like
  any other: a new epoch for the boards it moves (LEADERBOARDS.md 4).
- **XP, ranks:** career segments are races in results.db, so today's XP rules would pay them (ride, finish, win...)
  unless excluded by `kind`; ratings should exclude them (a 1-human career race against AI is not a match). The
  design decides XP (CTM-D).

### 7.4 The medals each rider has won (round K19)

The career keeps one medal per event for the account (6.1). Beside it the hub counts every medal a rider wins, repeats
included (the user, 2026-12-22). The count is a query on the records, not a new store: a career event's race row (kind
`ctm`) names its rider and its medal, so the count starts with the career's first event and always agrees with the
records after a void, a removed run or a wipe. Not in the career file: it decides nothing in the simulation. The rules,
the reads and the timing: HUB.md 93.

## 8. Determinism and the career code (topic 6)

### 8.1 The rules a trusted career adds

- **Every decision is an input.** Accept or decline a Big Challenge, join an event, ready, Transport (target),
  Session (point), pause / resume (solo), dismiss results, enter the lodge: small commands in the rider's input, stamped
  by the server at the tick it closes and applied there on every machine (v2 2.9; Showoff's AUTO flag is the
  precedent: SESSION.md 28). The menus that make them are local presentation.
- **Nothing a menu does reaches the simulation except through a command.** The offline career's prompts pause the
  world and read the local pad (S7); in co-op they must not pause, in solo they may (5.4).
- **No machine runs the save code in a segment** (S14: the generator and loader rewrite the game heap and five
  interfaces). Online there is no online save on the PC at all; the server writes its records to a file from the
  confirmed simulation at a commit tick, outside the state the hash covers.
- **The career's randomness is a simulation stream** (S12: three `BXrand` draws in the rewards), seeded per career
  from the segment's seed and the career's award count, in the rollback set.
- **The records are inputs too:** the segment's descriptor names their hashes; every machine pins the same bytes into
  profiles 0 / 1 and fills `currentStat` from their `statDB` at one tick (v2 2.8, F1), with each machine's own
  `mpBoltsMap` pointer kept and the bolt map built for profile 1.
- **The commit file:** at a commit tick C (decided from simulation state, as Free Ride's section commits are), the
  server writes each human's career (+0x288 zeroed), its hash and C to `career-<seq>-s<slot>.ssx3car` in the
  segment's folder (6.5; K1: `SSX3_CAREER_OUT`) through a temporary file and logs a line the hub reads (as it reads
  the crossings today). Clients compare their own career's hash at C as a desync alarm only. **Built in K1:** C is
  every `career_commit` ticks of the segment's own clock (the AI tick since its first tick, rolled back with the
  game: a free ride's event timer does not run) at a live tick only (S20: the replay recording; a commit due during a
  playback waits for the next live tick), plus the segment's end (the race layer's `UnpinProfiles`, before the
  player's own profiles come back).

### 8.2 The one-rider sites under this design

v2's sites (CTM.md 1.9), by where they matter. "Boundary" means the design avoids the site by a segment boundary.

| Sites | Solo world | Solo event | Co-op world | Co-op event |
|---|---|---|---|---|
| S12 rewards' `BXrand`, S14 save code, S21 preview | needed | needed | needed | needed |
| S7 prompts that pause | may pause (5.4) | the event's own cards: as races | commands, no pause | as races |
| S8 `eventbegin` (the whole game enters the event) | boundary: the gate's trigger becomes a "start event" command that ends the world segment | n/a | boundary (model A); model B needs P4b and the outside rider | n/a |
| S9, S10, S11 travel, session point, paths | boundary (Transport); Session points: the game's own (one rider) | n/a | boundary if both travel; per-rider routine if one does (v2 CTM3) | n/a |
| S1, S6, S19, S23, S24 Big Challenges | the game's own (one human: `NumberOfPlayersAllocated == 1` holds) | n/a | both riders at once, credited to both (K0: two banks of the mission state, two mission riders, per-rider icons) | n/a |
| S2-S5, S17 collectibles, the cash's location | the bits are the one rider's (S2, S5 fine), but S3 / S4 / S17 need per-location pools even solo: Free Ride's union keeps several locations resident (w1: up to 22 sections), where the offline game had one | n/a | shared credit: the one write site (`cCollectPool::collect`) writes both records, both paid; dead at load only when both have the bit; per location (v2 CTM1's pools) | n/a |
| S13 awards log, S16 difficulty, S18 mountain conquered, S20 replay frame words, S22 FE menus' rider | profile 0 is the player: fine | fine | per profile (v2) | per profile; S25's handler fixes (CTM.md 6.1, measured) |
| S15 HUD rows (`Players[1 - rider]`) | fine | fine | the free-ride rows for the local rider (Free Ride's fix) | as races |
| The world scripts' station menus (`UserSelect`, ignored by Free Ride [C pc/net/freeride.cpp]) | become the Transport / lodge offers (commands or boundaries) | | the same, per rider | |

- **So solo is small:** S12, S14, S21, the boundaries, S4's pools (Free Ride keeps several locations resident
  even for one rider, w1 held up to 22 sections), the pausing prompts, the station menus. **Co-op adds v2's list**:
  S1-S6, S13, S16-S20, S22-S25 per rider.
- **The heavy unknowns are the same as v2's:** P2b (what a world script does to a taken flake), P3b (what the
  missions' world-update scripts touch), P4b (an outside rider during an event: only for model B).

### 8.3 Checks every round keeps

v2's gates (CTM.md 5): elf_check byte-identical, the classic gate at -O0 and -O2, races / trick events / Free Ride per
tick against the base, the sync test, Windows = Linux, the determinism audit; plus **the offline career route**
(CAREER.md's s0f) per tick against the base with `career` absent, and new: **a segment's input log re-runs to MATCH**
on the server (this round's w1 / w2 show Free Ride's logs already do) and its commit file equals the re-run's.

## 9. Migration and rollout (topic 7)

- **Today's online looks** come from the player's offline career record (the bolts it shows), and the hub accepts any
  64 valid ids (HUB.md 11, 17.2; `look_ok`). Under the user's rule they come from the online career. At the first
  start of the release that brings online CTM, the hub checks every account's six looks against its online career
  (none yet: only each character's starting gear is owned) and replaces each item it doesn't own with that
  character's default, logged per account (`career: looks: N items reset for account A`). Alternatives (the user's
  call, Q-T8): keep today's looks until the player changes them (grandfathered), or a one-time starter grant.
- **Uber tricks in normal matches** (round DS) come from the offline career too; the same rule can apply (Q-T9).
- **Maxed stats in normal matches stay** (`stats_max 1`, the default): only CTM segments write `stats_max 0` and carry
  records. Quick Match, lobbies, ranked and Track Packs are unchanged.
- **The offline career is untouched:** its save stays in %APPDATA%\SSX3\mc0, no online code writes it, and after a
  CTM session the client puts its offline profiles back (the races' `UnpinProfiles`) and the FE reloads the card's
  career before its menus (v2's F2), so offline play never sees online state and vice versa. No import of offline
  progress into the online career (an offline save cannot be trusted: that is the point).
- **The PS2 build stays byte-identical:** src/ only through host-only `PC_HOOK` lines, the new code in pc/ctm (game
  side) and the hub; the classic gate unchanged.
- **Protocol and API:** a protocol bump for the records message and the career commands; hub calls `GET
  /v1/me/career` (the summary), `POST /v1/career/sessions` (start solo, or a co-op lobby's start), `POST
  /v1/career/orders` (the lodge / equip), the looks' validation; older builds are refused by the build check as today.
- **The box:** a CTM server pool (its own cap and ports, ufw widened), results.db's new tables (a schema bump with
  the hub's migration, backed up by the existing path), the shop job in the sandbox like a race server.
- **Alpha careers are wiped at the first public season** (the user, answer 6): each career carries the epoch it was
  made in; the wipe is a hub job at that release (careers, commits and blobs of the alpha epoch; the looks back to
  the defaults), announced to the testers beforehand.

## 10. What the technical side means for the design (for round CTM-D)

1. **Together is cheap, apart is not.** A Transport both riders take (the user's vote idea) and an event both join
   are segment boundaries: no new travel or event machinery. One rider travelling or racing while the other keeps
   riding needs v2's per-rider travel routine and model B's outside rider: about three more rounds and the P4b probe.
2. **Every restructured event is an event segment of at most six riders.** 2 humans + 4 AI (2v2v2 as three teams of
   two) fits; 2v2 rivalries (2 humans + 2 AI rivals) fit; seven riders overflow the rider arrays (B1).
3. **Team scoring is the server's arithmetic** at the event's end (a shared score, team points, a duo target):
   cheap in the handler; a shared score needs duo rows on the boards (7.3).
4. **"Both must finish before a time"** matches the game's own end rule (`isRaceFinished` waits for every human) and
   the time handlers (`cGMTimeHandler`); the server checks the later finisher against the target.
5. **A loading screen exists at every boundary**, so the two-player loading screen (question 7) has a natural home;
   its data (each rider's stats, money, medals) comes from the hub's career summary.
6. **Solo can pause; co-op only if both pause.**
7. **Drop-in co-op and a partner's return are regroups:** a short load for both.
8. **Collectibles (the user: shared credit):** a flake either takes counts for both: a rule in the collect hook (one
   write site), the flake gone for both as the game's own shared pickup does (no per-rider drawing), an alert to the
   partner.
9. **Big Challenges (the user: both at once, credited to both):** about one round more than one at a time (K0).
10. **The lodge is between segments**, in co-op with a regroup or the partner riding on.
11. **The same character twice** works (two Psymons measured, CTM.md 6.1); an AI rival of the same character as a
    human in the same event is untested [U] (lobbies make every rider a different character today: HUB.md 36).

## 11. The revised plan

Every round: offline first behind the descriptor's `career 1` (inert without it), src only as host-only `PC_HOOK`
lines, new code in pc/ctm and the hub; section 8.3's gates. **Solo first**: it needs few of v2's two-rider sites and
proves the trusted pipeline end to end; co-op builds on it.

| Round | What | Its own test |
|---|---|---|
| K0 | **Done (2026-12-20):** the snapshot join (5.6), the trim (4.3), shared credit and P2b (8.2), both Big Challenges (8.2), the prompts (no: commands), the shop job (the store's checks are FE code), a boundary's time | ~/ssx-scratch-backup/k0/final/REPORT.md |
| K1 | **Done (2026-12-20):** `career 1` and its lines, the career file (6.5), the records pinned into profile 0 at the race's submit with the stats / looks / ubers from them, commits at commit ticks and the end, S12's stream (per profile, in the rollback set, `reward_draws` in the ext), S14 / S20 / S21 guards, the career word in the state hash's clock group; free ride with `career 1` earns money and takes the start location's flakes (K1's notes below) | passed: ~/ssx-scratch-backup/k1/final/REPORT.md |
| K2 | **Done (2026-12-21):** the career world segment (`career 1` + `freeride 1`, one human): the career's hooks on (Big Challenges, HUD, money, flakes), the rider's location followed as the offline location start does it (race location, visited, last hub, missions set up again), per-location collectibles' pools rebuilt from per-section records (S3, S4, S17, S19), event gates and station menus as boundaries (the end commit names them, then the session ends), the solo pause and the Big Challenge prompts as commands (protocol 15's CAREER message), the frame logs, hashes and cost samples bounded (no input log); a station start goes through the barrier (K2's notes below) | passed: ~/ssx-scratch-backup/k2/final/REPORT.md |
| K3 | **Done (2026-12-21):** a career Race (path 0, locations 0-13, one human and 5 AI) as a race session from the record (`career 1`, no `fr`): the track start goes on to EventStart with the gate's start flag, cGMRaceHandler's own heats, line-ups, difficulty and rewards; a heat ends at its first finish-line tick E as a match's heat (held after E + 1 until confirmed, 1.5 s), the next heat (or the same again) restarts as a match's (`cGame::restart`: the handler's line-up, EventStart loads its riders, the computer riders set up again as the offline next heat's new ones); the end commit (kind end) at E + 1 of the deciding heat, then the race's end; at most 8 heats; the message picks on the career's stream (S12); input log v3 with the careers, read back by the re-run; against the real offline career from the same record: the same heats' medal, cash, difficulty rule and award levels (K3's notes) | ~/ssx-scratch-backup/k3/final/REPORT.md |
| K4 | **Done (2026-12-21):** the hub's career store and the segment chain behind `hub_stub.py --ctm` (off by default): results.db's careers, career_commits and career_blobs (meta `career_schema` 1; RECORDS_SCHEMA unchanged), one writer, a commit stored only on the career's hash now; career_rec.py's summary (per character: money, attributes, gear owned and worn, medals, best scores, collectibles, Big Challenges, peaks, completion as the stats screen computes it); a new career from the server (`SSX3_CTM_NEW_CAREER`: the boot's profile 0 and the completion's totals, once per exe); world -> event at a Race course's gate -> world at the course's bottom (`start -2`), Transport as a command and a boundary (-> the world at its target), Quit ends the session; a station, a long pause, the solo drop (no bot rides a career: the world holds 5 s, then the end commit), the hub's end, another event's gate or a crash park it (`POST /v1/career/session/continue`); a crash keeps the last stored commit (files without their log line swept in); the CTM pool (`--ctm-ports`, `--max-ctm`, its own waiting state) | passed: ~/ssx-scratch-backup/k4/final/REPORT.md |
| K5 | **Done (2026-12-21):** the client (host-only, pc/hub/hubctm.cpp): the Play tab's Conquer the Mountain tile only when `/v1/status` names `ctm`; the career page (the rider card from the career file: money, collectibles, 7 attributes as levels of 11, peak medals; Ride / Continue / End session); the hand-offs on `career.segment` with the career file from `GET /v1/career/file` (cached by hash); the loading screen's career card and hints; the pause menu's Transport through the game's own map on the online record (hook `ctm_transport`; a Race event's Transport starts its event segment, start 254) and Quit ending the session; the offline profiles back after every segment (HUB.md 74) | Windows hidden: a session, then the offline career in the same process saves byte-identical to before. **Passed:** the final Windows exe hidden in %TEMP% with the hub on Windows (a fixture save; sign-in, Ride, a world that parks at its station, Continue, a world, pause > Quit): the game's profile save, options save and race tables identical before, after each segment and after the session (equal to Linux's); on Linux the map's Transport to Snow Jam's event started its event segment: ~/ssx-scratch-backup/k5/final/REPORT.md |
| K6 | **Done (2026-12-21):** the lodge. The career page's station menu (a session parked at a lodge's door: Enter the lodge, Continue, End session; Continue rides on past the station: `career_skip_station`); the client's lodge (pc/hub/hublodge.cpp: the game's own lodge, Equip / Buy Gear / Buy Attributes, on a scratch copy of the career pinned into profile 0, the offline profile put back byte for byte; hooks `ctm_lodge`, `ctm_lodge_item`); the order (`POST /v1/career/orders`: attribute points, items newly owned, the worn set); the shop job (pc/ctm/shop.cpp, `SSX3_CTM_SHOP`: the order re-applied through buyAttribute, buyBolt behind the store screen's checks, trySetBoltVisible, all or nothing; the result a career file of kind 3, stored as a commit of kind `shop`); HUB.md 75 | passed: an attribute and a jacket (a top) bought and worn in the lodge, the order done, the next segment from the shop's career (0 bad hashes; 5 points bought ride at speed level 2); forged orders refused by the job (another rider's item, too little money, a locked store, an owned item, another lodge's store, another lodge, a stale base) and by the hub (not at a lodge, another rider, stale, malformed); the job on Windows = Linux |
| K7 | **Done (2026-12-21):** online looks, uber tricks and cheat characters from the online career, behind `--ctm` (CTM3_DESIGN.md 10.4). The hub checks every look and uber trick against the account's online career (career_rec's summary: owned = flag 2, the chosen and owned uber variants, the unlocked and chosen cheat characters; no career: a new career's): `PUT /v1/me/look`, a lobby's `look`, `PUT /v1/me/riders` refuse an unowned item (403 `not_owned`), every forwarded look passes a filter, a race's slot lines carry the career's cheat character; the client's looks and uber tricks come from the online record (cached by hash), sent again when the career's hash changes; Customize on a scratch copy of the online career (pc/hub/hublodge.cpp's lodge code, offline profile put back byte for byte) sends an equip order (`worn`, `ubers`, `cheat`; no lodge) that the shop job applies (new lines `uber`, `buyuber`, `cheat`; the ext's `cheats`); the lodge shows Rider Details (uber tricks bought there); `POST /v1/me/career` makes the career at the first Customize; a save meanwhile writes the player's own profile; the looks' migration job (`--ctm-migrate-looks`: unowned items reset, Alpha Tester for every tester, a one-time notice); HUB.md 76 | passed: forged looks refused through the hub (`/v1/me/look`, `/v1/me/riders`, the lobby's look: 403); Customize -> equip order -> stored, the next client run and a hub restart show it (the hub's stored looks = the career's worn set); a lobby's scene and its race show the online look (the same look hash in the hub scene and the client's race, the same worn line on the server), a cheat character from the career rides a race (460 hashes, 0 bad); the shop job's equip / uber / cheat refusals, Windows = Linux; the migration on a scratch state and records file; a hub without `--ctm` as before |
| K8 | **Done (2026-12-21):** boards and progress behind `hub_stub.py --ctm`: a career event in the records (`races.kind` 'ctm', `race_riders.career`: columns a --ctm hub adds; RECORDS_SCHEMA stays 4): its heats, riders and XP as a match's, never rated; the player's finished heats (not the bot's) as runs on the course's open board, tagged by their race (`career` on every row, best, run and race read: solo = Career, coop = Co-op); the v3 log kept for a top-10 run; inputlog_check on career events (each segment heat, the careers from the log, the re-run's end commit against the store's); the progress boards (`career_progress`: Medal points, Completion, Collectibles, Big Challenges; `/v1/progress`, `/i/v1/progress`); the website's tags and its career progress pages; the alpha's wipe (`--ctm-wipe EPOCH`, offline, once per epoch); HUB.md 77 | passed: a loopback session through `hub_stub.py --ctm` (Linux -O2): world, station, Continue to Snow Jam, its gate, the event ridden two heats, the hub's end: the race of kind ctm, 2 runs on race-ara1 tagged solo, the v3 log kept; inputlog_check MATCH (1,074 hashes, both runs' times); the wipe on scratch copies; a hub without --ctm answers as fork main's; the hub's self-tests, the website's component and contract tests |
| K3c | **Done (2026-12-21):** K8's open question answered by measurement: a career event's rider takes slot 0's pad on the server, the client and the re-run (every heat), as a race's does; no simulation change. K8's tampered log re-ran identically because the online autopilot sends neutral pads (the client samples its pad at the frame's start, before the autopilot writes it at tick_input; its rider rides hands off, not as a computer) and the right stick (pad values 16-19) is read by no race. tools/online/inputlog_check.py: a career log without --records wants an end commit only after a heat that decided the event (it said MISMATCH for every undecided log); `--tamper --hold N`; `--info` counts pressed ticks; its notes: tamper a value the rider reads, ride test logs with scripted input; HUB.md 77 | passed: a Snow Jam career event ridden with scripted input (`SSX3_NET_PAD`, release_race.sh's ride; 2 heats, Linux -O2 loopback, 0 bad hashes on the client): untampered MATCH; left stick, forward released, a jump held, each over 2,000 ticks: MISMATCH (986 of 1,052 hashes, from the range's first check), in heat 2 too; the right stick: equal; the same on an autopilot event and an autopilot race; the hub's self-tests |
| K3d | **Done (2026-12-21):** solo Freestyle events (kinds 1-3: Slopestyle 5-7, Big Air 8-10, Super Pipe 11-13) as K3's Races (fork pc/ctm/event_trick.cpp; `career 1`, no `fr`, the human alone: `ai 0`, `riders 1`): cGMBigAirHandler's own heats against its five simulated scores (heat 1, heat 2 on the two heats' sum, the final; a time-out scores nothing), its medal, cash, Freestyle difficulty and awards; a heat ends at its first finish-line tick E as K3's (a time-out ends there too), the next heat (or the same again: heat 1 after a lost heat 2, the final after a lost final) restarts as K3's; the end commit at E + 1 of the heat that decides it; at most 8 heats; heat lines with scores (`score S`, riders `sS`); the hub's descriptor, Transport and records (HUB.md 81); against the real offline career from the same record: the same places, next heats, medal, cash, difficulty rule, award levels and records (K3d's notes); `career 2` Freestyle still refused (K11b) | ~/ssx-scratch-backup/k3d/final/REPORT.md |
| K3e | **Done (2026-12-21):** solo rival events (4 rival time, 5 rival points at a backcountry 14-16: the human and the rival, the handler's own heat and its repeat) and the peak runs (6-8 time, 9-11 points from their peak's backcountry, on the Marathon's world with the career's goal, grading and rewards) as event segments (fork pc/ctm/event_peak.cpp; dispatch lines in event.cpp); the map's Transport to them online (start 240 + event, the server checks the record's locks); the hub's routing, descriptors and boards | as K3's, plus the relations and the unlocks the medals walk: ~/ssx-scratch-backup/k3e/final/REPORT.md |
| K9 | **Done (2026-12-21):** the co-op world (`career 2`: `freeride 1`, two humans; a co-op event is refused: K11): rider 0 rides the host's career (profile 0: the race's location, pools and missions), rider 1 the partner's (profile 1, its own location for its visited places and last hub). **Shared credit** (fork pc/ctm/coop.cpp): a collectible either rider takes sets its bit at the instance's own location in each record that lacks it and pays that career's rider as the game pays a taker (cash, popup, the explore check); a take neither lacks pays nobody; a section's collectible stays dead at load only when both records have it; the scripts' count is both records'; each career's award targets (S13) its own; the partner's alert ("Partner: Collectible N/T", 3 s, once its tick is confirmed); the HUD without the opponent and the place, its collectibles row the shown rider's location. One player's pause does not freeze a co-op world. The hub: a stand-in co-op start (both players ask for each other), the co-op descriptor with both careers, both commits stored in one transaction, the partner's career file, a token per slot; the client loads both careers. First step: a taken flake goes DEBOUNCE, then DEAD 60 ticks later, and stays dead while its section stays loaded, whoever is near (no drawing per rider needed) | ~/ssx-scratch-backup/k9/final/REPORT.md |
| K10 | **Done (2026-12-21):** co-op Big Challenges, both riders at once, credited to both (v2 CTM4b; fork pc/ctm/coopmission.cpp): two banks of the mission state (cWScriptManState, the local mission, the running processes), the manager holding rider k's while rider k is updated and while the world scripts' update runs once per bank; both one-player gates open; a question read from the asking rider's record (the shared world's for both, icons drawn per local rider); updateWorld skipping either rider's; offers that never pause the world (a card, a command the server schedules at a tick); a pass completes, pays and unlocks in both records; the rider-along rule; P3b's log (K10's notes) | each rider runs its own challenge at the same time: both passes credited to both records (offline, sync test, loopback); one challenge, two riders: the rider-along rule (~/ssx-scratch-backup/k10/final/REPORT.md) |
| K10b | **Done (2026-12-21):** K10's second round (fork pc/ctm/coopmission.cpp): the challenge's HUD per local rider (the HUD's update and 2D pass read the shown rider's bank); a retry card per rider (a fail fails as the game's updateUI fails it, then Cross restarts, Triangle or 15 s gives up; the answer path of the offers); a challenge's start music, pass jingle and fail sound only on the machine that shows its rider, the partner's alert on the other; a location change ends only the leaving rider's challenge (rider 0's purge and setup keep rider 1's bank); the banks' edge cases (an unloaded section's processes in the other bank, a placed rider's reset event, a setup with rider 1's bank held); mission riders: the preview's playback rider only, refused in co-op (K10b's notes) | each rider's retry, fail, give-up and location change at the same time as the partner's challenge (offline, both screens), the HUD per screen; the sync test; a loopback at 65 ms (~/ssx-scratch-backup/k10b/final/REPORT.md) |
| K11 | **Done (2026-12-21):** co-op Races (`career 2` without `freeride`: two humans, 4 AI; fork pc/ctm/event.cpp) by CTM3.md (private notes) answers 10-11: 2v2v2 with the game's own three heats (the humans' duo and two AI duos, line-ups by the game's draws; the final's AI duo the peak's rival pair, a stand-in when a human rides one of them), place points 10/8/6/4/2/1, not last moves on in heats 1-2, the final's medal by the duo's place (bronze only with a human top 3), platinum on the faster rider's time; both humans medalled at the lock (S25), each in its own record (cash full or half by its own best medal, rewards, peak medals, trophies, the mountain check S18, its own award targets), the difficulty from the higher record moving both (S16), shared credit for collectibles; **the join at the gate** (CTM.md 2.6 model A): a co-op gate opens the partner's card (Cross Join, Triangle Not now, 10 s; Join: the event for both). The hub: the co-op event's descriptor, both commits as a pair, the race recorded with both humans (runs, careers, XP, badges per account). Open (K11's notes): Freestyle events, rivals, peak runs | both riders through a Race with the design's scoring: each record right (offline, loopback, the hub's self-tests; ~/ssx-scratch-backup/k11/final/REPORT.md) |
| K11b | **Done (2026-12-21):** co-op Freestyle events, rival events and peak runs (`career 2` without `freeride`, two humans; fork pc/ctm/event_trick.cpp, event_peak.cpp, their dispatch in event.cpp) by CTM3.md (private notes) answers 8, 9, 11-13, on K3d's and K3e's segments, as K11's Races: **Freestyle** (kinds 1-3) one duo score (both riders' own scores added) against the handler's five simulated scores doubled, through the game's own heats (heat 1, heat 2 on the two heats' sum, the final), its places, medal and Freestyle difficulty for both; **rivals** (4-5) 2v2 against the peak's rival pair (place points 3/2/1/0, a tie to whoever crossed first; rival points: the sums), a stand-in for a partner who is one of the pair, a duel when both players are the pair (winner gold, loser silver); **peak runs** (6-11) both inside the goal, the duo's medal the slower rider's (time) or the lower scorer's (points: both reach the target); platinum on the faster time (rivals), twice the target (Freestyle), the winner's own result (duel); both records at the lock as K11's (each its own cash, best and rewards); the vote's Transport to a backcountry event checks both records (the host's locked: refused, "Event locked"; only the partner's: carried, the host's mountain); the hub's routing, descriptors and records (HUB.md 86) | both riders through each kind against the solo segment's numbers where the rules coincide, each record right (career_rec); loopbacks with scripted input 0 bad hashes; inputlog_check MATCH with both slots' end commits; Windows = Linux: ~/ssx-scratch-backup/k11b/final/REPORT.md |
| K12 | **Done (2026-12-21):** the co-op flow (fork pc/ctm/world.cpp, ctm.cpp; tools/online/hub_stub.py; pc/hub/hubctm.cpp) by CTM3.md (private notes) answers 15-19 and CTM3_DESIGN.md 2.3, 7: **ride together** from a party of two (`POST /v1/career/sessions {party: true}`: the pair, `career.invite` to the other; a friend's **drop-in** on a solo session: its world segment ends for the regroup, both reload at the host's place); **the Transport vote** (every Transport a proposal opened at a server-stamped tick on every machine, the partner's Cross accepts, Triangle or 15 s declines; the partner parked: a Transport at once); **drops park**: past the drop's grace the absent rider is held where it is (neutral pads, no contact, earning nothing, its challenge ended, its record written one last time) and the partner rides on; its return (the same client) or its Rejoin (the hub's `regroup`) ends the segment and both reload at the staying rider's place (the regroup waits at most 60 s for its Big Challenge); **the lodge in co-op** (a lodge's door parks that rider, its client leaves for its own lodge and orders on its own career, its Continue regroups; both away: the station for both); **the both-pause freeze** (one pause runs on, the second freezes every machine at a tick stamped 30 ticks ahead, either Return runs both; 10 minutes as solo); **a co-op Quit or End session**: that player leaves, the other rides on solo. Session points per rider: not built (K2's per-location paths first) | a 20-minute loopback co-op session at 65 ms with a drop and a regroup; both careers right (~/ssx-scratch-backup/k12/final/REPORT.md) |
| K12b | **Done (2026-12-21):** **the snapshot join** (5.6; fork pc/net/snapjoin.cpp, JOIN in protocol 17: SESSION.md 44; HUB.md 85): a co-op rider whose process died mid-free-roam rejoins from the partner's snapshot: the server's section commit list, the joiner's replay of it from its own disc, the block hashes, the 16-byte chunks that differ (as bytes, zeros or copies of the joiner's own chunks) relayed by the server, each rebuilt block checked against the partner's hash, the restore at once, the unpark at a server-stamped tick; free section memory never sent nor written; a chunk equal to the joiner's own load in a section block refused; the host objects at a fixed address on both hosts (host/plat/hostobj.cpp; a word pointing into them keeps the joiner's value); the hub's Continue for a dropped member joins the running segment with its same token; K12's regroup whenever a step fails | Linux and Windows loopbacks (the -O2 server, two clients; client 1 killed 40-70 s in, a new process 10-15 s later; on Linux also after two section commits): 0 bad hashes after on both clients, no desync, the partner never reloads; 0.6-0.8 MB down and 0.8-1.5 MB up for the joiner, logged; the fallback forced four ways (each the regroup); the career self-test (~/ssx-scratch-backup/k12b/final/REPORT.md) |
| K12c | **Done (2026-12-21):** the snapshot join's hardening (5.6; fork pc/net/snapjoin.cpp; pc/net/ptrshape.cpp, ptrtab_data.c and tools/pc/ptrtab.py, new; pc/net/netgame.cpp, rollback.cpp; JOIN DONE carries the state hash in protocol 18: SESSION.md 44): **the server's word**: the joiner's DONE carries its state hash of the restored tick (the session's platform-independent hash), the server compares it with its own of that tick and refuses a mismatch (the regroup); the joiner runs no tick until the server takes it. **Pointer shapes**: a pointer table of the executable (function entries, vtable address points, spans) written into it at link time on both hosts (it survives the release's strip); every received word that differs from the joiner's is classified and two shapes are refused: a word in the code or in a vtable, and a vptr here (a vtable's address point) that becomes another image address. **CFG** for Windows investigated, not adopted (K12c's notes) | Linux loopbacks (a plain join and one after two section commits) and the Windows loopback: 0 words refused, the server's hash equal, 0 bad hashes after; the three new fallbacks forced (pointer, state hash, table: each the regroup) and a crafted vptr refused (~/ssx-scratch-backup/k12c/final/REPORT.md) |
| K13 | **Done (2026-12-21):** the co-op presentation, drawing only (fork pc/ctm/coophud.cpp, new; pc/net/spectate.cpp; pc/hub/hubload.cpp, hubctm.cpp; the texts in coop.cpp, coopmission.cpp, world.cpp; event.cpp's `PcCtmEventCoopResult`): **the partner's marker** (its nametag near; beyond the tags' 140 m in the picture its name and distance over the rider; off the picture "< P2  320 FT" under the top's middle towards its side, "Lodge" / "Away" for a parked partner, the game's units; the map's partner line is not built: TODO.md (private notes)); **notices** in the HUD message box's style (its font and backdrop) in a narrow column at the left under the collectibles: the partner's collectible, Big Challenge (on it, complete, ended), medal, joined / left / is back / riding with, dropped, in the lodge; each from its race tick once confirmed online (a rollback's undone one never shows), 3 s, two at once; K9-K12's placeholder alerts and cards replaced (the gate ask, the Transport vote (its proposer's wait, declined, did not answer) and the Big Challenge offer and retry cards in that column with the pad's Cross and Triangle pictures); **the two-player loading screen** (both riders' cards: name, character, the load or READY, money, collectibles, medals, the outfit's items, the 7 attributes as pips of 11; the place in the middle; the load waits for both as K12's); **results for two** (a heat's card from its confirmed end into the next heat's countdown: the heat, the duo's place and points, both riders' places, what comes next; the event's end: the duo's medal and each career's place, medal and cash, on the HUD after the last heat and on the results screen after the race, any event kind: K11's numbers). No message, hash or commit changes | frame dumps on both hosts at 16:9 and 4:3; hashes and commits unchanged against fork main (~/ssx-scratch-backup/k13/final/REPORT.md) |
| K13b | **Done (2026-12-21):** the loading screen's polish (fork pc/hub/hubload.cpp, hubctm.cpp): a career segment's panel names its place from the game's location table (the stations too: "Green Base Station", not "Track"; never the lobby's last match) with its own course picture, or no picture box where the place has none (the five stations: the game's own load screen shows location 0's there), the text taking the room; a world segment's HUD (and the radio's song card) is not drawn under the screen's dissolve into the ride (the UI pass off for those frames, as pc/net/dropin.cpp's held frames); no tip about the career being saved on the server (concise UI text) and co-op segments without the solo-only tips (the pause, the medal); "1 collectible". The partner on the pause map: not built (TODO.md (private notes): not small) | Linux frames before and after (4:3: the software back end has no other shape); Windows 16:9 and 4:3 before only (Defender quarantined the K13b dev exe); hashes and commits unchanged against K13 (~/ssx-scratch-backup/k13b/final/REPORT.md) |
| K14 | **Done (2026-12-21):** polish (fork pc/ctm/event.cpp, world.cpp, pc/net/marathon.cpp, freeride.cpp, pause.cpp; one `PC_HOOK` line in src/fe/ovstatemap.cpp; tools/online/hub_stub.py; HUB.md 87): **the partner's messages** in its own record: the co-op ranking runs the partner's processRiderRanking as rider 0 (the race table's slots 0 and the partner's swapped around the call, `PartnerAsRiderZero`), so its rival challenges, result and foreshadow messages, message flags, the rival locks and the played checks are its own (K11's Races and K11b's kinds alike); **every location's paths** in a world segment (Marathon's per-location path systems, MR, in a "world" mode: each rider rides the system of the location it rides, rider 0's between the riders' passes, as the offline swap) and **Session points** per rider (the pause menu's Session as offline; the map's Yes a career command stamped at a tick, that rider put at the point of its location's paths, its challenge failed; no partial restart); **a lost final ends the event** as offline (Races and Freestyle, solo and the duo's: no medal, back to the mountain; the next entry starts at heat 1); **`bFirstTimeWorldCircuit`** from the record (cleared at a location change, per rider, at a Transport to another location or a backcountry, and at an event's end, as the offline SectionLoad and PostEvent states; the hub's first segment at Happiness for a first-time character, as fereal.cpp) | each against the offline rules from the same record where they apply (the records with career_rec); loopbacks with scripted input 0 bad hashes; inputlog_check MATCH; Windows = Linux; the hub's self-test: ~/ssx-scratch-backup/k14/final/REPORT.md |
| K14b | **Done (2026-12-22):** what K14 left unproven: its inputlog_check MISMATCH was the score knob, not the game (the re-run drops the caller's `SSX3_*`): a log now names the test knobs that change its race (`test` line; fork pc/net/inputlog.cpp, netgame.cpp `kTestKnobs`) and inputlog_check refuses it unless `--test-knobs` sets them; knob-free logs of the four event kinds (solo and co-op, Race and Freestyle) MATCH; a Race's lost final ends the event as offline's, solo and co-op, with the hub's next segment; the co-op Race's messages per record; Windows = Linux for co-op events and a co-op world with a Session point; what draws the presentation stream differently between two runs (harmless); a solo Session point's log text (K14b's notes) | the checks themselves: ~/ssx-scratch-backup/k14b/final/REPORT.md |
| K15 | **Done (2026-12-22):** the rehearsal: whole co-op sessions through a real hub with real clients (tools/online/ctm_session.py, new; fork pc/testctl.cpp, new: a test's live control of a development client), and what they broke: the career page never handed a segment to the game (the career file "did not come"), an invited party member could not open the mode, Back / the lodge / the sign-in froze the page, a hub restart left both players without a session or stuck at Loading, a drop in a co-op event parked the partner too, and a grudge between riders desynced every machine of a segment (K15's notes below; HUB.md 89; the box's private test and load test: OPS.md (private notes) 20) | the scenarios of ctm_session.py, each career's chain compared with every server's commit files after each part; the hub's self-test (K15's part) |
| K16 | **Done (2026-12-22):** the rest of the rehearsal: Peaks 2 and 3 in co-op and solo, the unlocks that lead there, the All Peaks run, a lost run, the duel, a finished career, a third player, two on the same rider, and K15's list of what looked wrong. What broke: the awards an event gives were never listed online, and the partner's explore trophy, peaks and mountain were judged by the host's record (K16's notes below; HUB.md 91) | the scenarios of ctm_session.py (HUB.md 91.4); the gates |
| K17 | **Done (2026-12-22):** 0.10.0's deployment on the one box (OPS.md (private notes) 20): hub.env's switch and pool, the firewall, `ssx3-ops ctm` (who rides, off / on, the looks' reset, the wipe), the operator's `ctm`, a deleted account's career, a co-op session through a release in the box's image (vps/release_ctm.py), the first start on a 0.9.11 state and the way back (HUB.md 90) | the deployment's commands ridden in order in a rehearsal box on a state made by 0.9.11's own hub; release_ctm.py; the hub's self-test (K17's part) |
| K18 | **Done (2026-12-22):** one online career per account, as the user answered (CTM3.md (private notes) 2, CTM3_DESIGN.md 2.2 B; K1-K17 kept one per character): the money, medals, bests, peaks, collectibles, Big Challenges, awards, messages and cheat characters are the account's, the attributes, gear, uber tricks, relations and the AI's difficulty each rider's (6.1's table). The game's commit and the shop job put the ridden record's account part into the other nine before the hash (pc/ctm/record.cpp `PcCtmAccountShare`), the hub refuses a career that is not one and joined the stored ones once; the summary, the progress boards and the website follow; another rider takes over at a lodge's door (HUB.md 92) | two riders of one account in turn through a hub, solo and co-op, Linux and Windows (ctm_session.py `onecareer`); inputlog_check; the hub's self-test; web ci |
| K18b | **Done (2026-12-22):** gear that can only be won is won per rider (the user's rule; 6.1): a rider's own first gold or platinum of an event gives it its item though the account has the medal, at half cash and with no second medal; `items_won` in the ext, hook `career_medal_item` | ctm_session.py `wononly` (solo: a course event, a rival event, a peak run, two riders) and `woncoop`; inputlog_check; the hub's self-test |
| K19 | **Done (2026-12-22):** the medals each rider has won, repeats included, counted from the records (7.4, HUB.md 93): on the career page's rider card, the website's profile and in the data export; `ctm_medals_won` for the achievement One Trick | the hub's self-test (every kind of event, voids, removals, the wipe); ctm_session.py `medals` (the page's table against the servers' own files); the website's contract |

- **K1's notes for K2 on** (fork pc/ctm/ctm.cpp; tests in the report):
  - Built: `PC_HOOK`s `career_rand` (cBERewardInterface's three draws), `career_save` / `career_load`
    (cBESaveInterface's four calls) and `career_preview` (previewLocalMission); everything else in pc/ (the race
    layer's submit and unpin, the free ride's cash / collectible / collect-instance hooks, the rollback set, the state
    hash, tick_end). Without `career 1` nothing changes: a free ride and the offline career route ran tick-identical
    to the base.
  - The fixture (the boot's profile 0, `SSX3_NET_TABLES_DUMP` then `career_rec.py from-dump`), Peak 3's backcountry
    (location 16) from the top with a scripted ride: the commits differ from the fixture only in the ridden record's
    collectibles (location 16's), money, lifetime earnings and visited locations, and in every record's gear flag 0x10
    (the working "visible" copy: a load restores it from flag 4, the riders' load sets it by the gear rules: expected)
    plus the ext; each flake paid $2,000 (the game's own evAddCash), tricks a few dollars. A second segment from the
    first one's end commit carries everything and its taken flakes stay dead (S5, the game's own rule on path 0).
  - Test knobs: `SSX3_CTM_AWARD_TEST=tick:award,...` (an award at a segment tick, as an event's end: its draws on the
    career's stream; the presentation stream BXrandom stayed tick-identical to a run without them) and
    `SSX3_CTM_GUARD_TEST=tick` (the game's save calls in a segment: the player's own profile with a right checksum,
    the options save, a refused load).
  - Not exercised yet (no replay playback or Big Challenge in a K1 world segment): S20's deferred commit and S21's
    refusal: K2. The free ride's HUD still hides money and flakes, missions and gates stay off, the commit-time
    sections' flakes stay out (their pools: K2), `bFirstTimeWorldCircuit` stays 1 (the career's first-time flow) and
    S13's globals (`gNextEarningsLimit`, the user awards) are not set from the record yet (K2 / K3).
  - A free ride's timer end goes back to the menus (the end commit is written on the way); K4's segment end must
    end the server process after it.
  - The state hash takes the ridden record (less +0x288) and the streams every tick (6.2 said every 60; 4 KB of FNV a
    tick is cheap), only with `career 1`; the hash file's version is unchanged.
- **K2's notes for K3 on** (fork pc/ctm/world.cpp; tests in the report):
  - Built: pc/ctm/world.cpp; `PC_HOOK career_prompt` (the two prompts' onWidgetEvent: the local choice becomes a
    command); protocol 15 (`kNetMsgCareer`: pause, resume, prompt, quit; the server's echoes); `PcNetLogKeep` (the
    server's and the client's frame logs and hashes keep 3,600 ticks, trimmed 4,096 past it; `SSX3_NET_LOG_KEEP`
    for tests); race.cpp's cost samples in a 10 us histogram; freeride.cpp's hooks pass the career's own rules.
  - Pools: every instance the scripts register is kept with its section (a commit's running section, the start's by
    its resource id's bank byte); a location's pool is its sections' instances in world section order, and a commit's
    sections run their scripts in that order from their location's pool so far, so the game's own collect check (S5)
    and bit (S3) hold. Offline career vs segment: locations 14 (44), 17 (5) and 8 (2) identical, bit for bit.
  - Prompts freeze every machine at their tick (online the race otherwise runs on under a pause overlay; the server
    holds in race_hold); the server applies the answer through the overlay's own onWidgetEvent and echoes it; a
    client applies it at that tick once its inputs are confirmed; a rollback's re-run re-applies it. The solo pause:
    the client holds under its menu (the menu reads the device pad between ticks), the server at max(its tick, the
    client's) in race_hold; 10 minutes paused ends the segment (`pause` boundary). A held client sends a life sign
    (CAREER `held`) every 100 ms, or the server's bot takes its rider after 500 ms. A rollback's re-run holds the frames
    its first run held (kept by frame number: `PcRollbackFrameNo`; the held frames are outside the rolled-back state).
  - The sync test (8 ticks) passes on a segment with a Big Challenge (4,191 rollbacks) and across a location change
    and an event gate; it does no rollback across a prompt's answer (an answer is applied between ticks).
  - S20: a Big Challenge keeps the replay recording (startLocalMission resets it), so commits stay live; the only
    playback, the preview, is refused (S21, tested): the deferral never triggers in K2's flows.
  - Test knobs: `SSX3_CTM_OFFER_TEST=tick` (the location's first Big Challenge offered, as its trigger does),
    `SSX3_CTM_PROMPT=yes,no,...`, `SSX3_CTM_PREVIEW_TEST=1`, `SSX3_CTM_PAUSE_TEST=tick:frames` (a client's Start
    and Return), `SSX3_CTM_PAUSE_LIMIT=s`, `SSX3_CTM_POOL_LOG=1` (pools and money, offline careers too).
  - Open: the paths stay the start's (finish-zone resets elsewhere differ from offline); the Message Center stays
    shut; `cReplay_reset` at a location change is not done; `bFirstTimeWorldCircuit` and S13's globals still K3;
    a boundary's line (`[ctm] boundary <kind> arg ... location ... ai_tick ...`) is K4's input.
- **K3's notes for K4 on** (fork pc/ctm/event.cpp; tests in the report):
  - Built: `event.cpp` checks the descriptor (path 0, Race, location 0-13, 1 human, 5 AI, 6 riders, no format,
    match heats, host or drop-in), turns the track start into EventStart with the gate's start flag 1 (the offline
    gate's `cSectionMan::eventbegin` path; a path-0 descriptor race went straight to Riding, with no PreEvent, no
    barrier and a Finishline that waits for the heat standings forever), answers pc/net/match.cpp's heat functions
    while it runs (the session's heat START, the input log's heats and the replay come unchanged), keeps each heat's
    result in its rollback page and ends the segment at E + 1 of the deciding heat (race.cpp's finish rule). The
    commit's reason names the medal and the place; `career_commit` is refused in an event (it commits at its end only).
  - Not the heat standings' own "next heat" (`kGFSM_NextHeat`): its transport waits on the world's streaming (the
    focus box's distance) while the AI ticks, so the state at the next barrier hung on the load's frames: a re-run of
    a loopback event's log parted from the live run after heat 1. `cGame::restart` (a match's) gives the same
    line-ups, places and rewards; between heats the camera's transport is not shown (K13 if wanted). But
    `cGame::restart` keeps the computer riders, where the offline next heat (cGFNextHeatState) purges them and
    `cAI::initComputerRiders` makes new ones: so after a restart every computer gets what a new one gets
    (`cComputer::Init`, `setAttributeLevels`, `updateRiderDifficulty` for the new heat and the record's difficulty,
    the custom rules; event.cpp `PcCtmEventHeatComputers`, from race.cpp's heat restart). Without it heats 2 and 3 rode
    heat 1's computers: in the final the peak's rival had no shortcuts (path 1 where offline has 2) and every rider
    difficulty stayed at the record's old level. Each heat's computers are now the offline career's, value for value.
  - **Each heat's bodies (round HEATBODY, 2026-12-31).** The riders `cGame::restart` kept also kept their models, so
    heats 2 and 3 (and a Restart Event's heat 1) showed the first heat's bodies under the new names.
    pc/ctm/heatbody.cpp now does the offline purge inside the restart's load, on every machine: a character or cheat
    character changed, so the computer riders are hidden (`prepareToPurgeComputerRiders`), the game's updates held
    until no picture shows them (4 drawn frames; 12 frames at most), then purged and made again (`cleanupAfterRace`,
    `initAIRiders`) and loaded in the same hold, 12 ms of loading steps a frame (the event's start makes one step a
    frame). All of them, not the changed ones alone: the game's own functions make them in one order, so every machine
    draws the same random numbers. The same heat again keeps its riders. No ring runs there. A Freestyle event has no
    computer riders but two podium actors, whose characters only a Restart Event changes: made again the same way. At
    each event barrier `[ctm] body:` logs every computer rider's character with a print of the model it really has,
    the heap in use and the textures; ctm_session.py's `bodies` check wants one model a character and no model for
    two. `SSX3_CTM_HEAT_BODIES=0` (a test) leaves heat 1's bodies. The restart's load, from the restart to the
    barrier: 0.36 to 0.42 s with the disc image on a local disk (0.08 to 0.2 s before); 0.8 to 1 s in WSL with the
    image on /mnt/c, where each of the 160 or so small reads takes 2 ms. Over an event of 8 heats the heap stays
    within 0.1 MB and the textures within 10.
  - **A game started again after an event's first heat (round HEATBODY, 2026-12-31).** Its catch-up replays the race
    from tick 0 and waits at each later heat's barrier for that heat's START. The server sent only the newest heat's,
    and not that one when the slot's old process had ridden in the heat (`heatGo` stayed set), so on a fast link the
    new process waited there to the race's end (on a slow one the first START's repeats can bring heat 2's early: it
    got in by luck). The code is every online race's of several heats. `SrvFreshPeer` now clears both marks and the
    server keeps every heat's start (`PcNetServer::heats`) for a catch-up at an earlier barrier. No message changed.
    ctm_session.py `heataway`: a link cut over a restart, then the game killed in heats 2 and 3.
  - Two message picks wrote the presentation stream into the record: the foreshadow message
    (`pickForeshadowMessage`, from calculateUserTrackMedalRewards) and the rival challenge messages
    (`queueRivalChallengeMessages`, from processRiderRanking) draw BXrandom, so the commit's `mMessages` depended on
    the frames drawn (a headless server, its re-run and a rendering client differ). Both now draw from the career's
    stream (`career_rand`, two more sites; hooks.tsv).
  - Input log version 3: the careers ride in the log (the whole career file, its hash checks it: 39,888 bytes, 26.7
    KB coded with the log's byte runs; the design's 3,976 bytes zlib per record would need zlib in the build, K8 may
    want it). The writer writes 2 without careers. tools/online/hub_stub.py reads versions 1 and 2 only: K4 / K8.
  - Test knobs: `SSX3_CTM_EVENT_LOG=1` (each heat's result, the record's medal, money and difficulty, the award
    levels, the game flow's changes with pad frames, each heat's computer riders' difficulty at its ride's start),
    `SSX3_CTM_TEST_MAXSTATS=1` (the human at the character's maximum attributes from each heat's start: the autopilot
    places 6th at the fixture's own), `SSX3_CTM_TEST_DUMP=FILE` (the offline career's records at its event's start, for
    `career_rec.py from-dump`, and its race as a descriptor). An event segment's descriptor says `intro 1`, as the
    hub's races do (with `intro 0` the PreEvent overlay waits for a Cross).
  - Against the real offline career (round K3b): the S0f route (Transport to Snow Jam; Cross only between rides) rode
    the event through the game's own heat standings and `kGFSM_NextHeat`; its records at the event's start
    (`SSX3_CTM_TEST_DUMP`) made the segment's career, so both started from one record. Both with
    `SSX3_CTM_TEST_MAXSTATS` and the autopilot: the same places give the same medal and cash (gold $10,000; a 2nd in
    the final silver $5,000), the same difficulty steps (the game's win margins: 600 / 300 / 180 ticks; the offline
    final's margin was 122, so no step there, the segment's 354, so one), the same award levels in every heat
    (earnings 100,000, collectibles 40 / 60 / 70, Big Challenges 12 / 12 / 12; K3's first run's "offline 10,000" did
    not come back), and $500 flakes taken in the rides (the rides differ: the line-ups are drawn on other streams).
    Windows = Linux on an event segment: every simulation group of 33,796 ticks equal, the commit byte-identical.
  - Open: the event's quit or drop (the server's bot rides on: K4 decides), the client's results after the final and
    the heat standings between heats (the server restarts after 1.5 s; K5 / K13), Slopestyle / Big Air / Super Pipe
    and the rival events (not allowed by the check: their handlers' heats and scores), an event's replay in the
    client's viewer (the careers come only to SSX3_NET_REPLAY's re-run: K8), the online autopilot's frame of lag (a
    test matter: the session samples the pad at preUpdate, the autopilot writes it at tick_input; round K3c: not a
    lag, the autopilot's pad never reaches the session, so its rider rides hands off: HUB.md 77; round AP1: the
    session sends it, and the online event's heats place as offline's: HUB.md 77).
  - S13 (K1's and K2's notes): the track start (`cGFTrackStartState::gainFocus`) runs
    `cBERewardInterface::clearUserAwards` after the records are pinned at the race's submit, so `gNextEarningsLimit`
    and the collectible and Big Challenge limits come from the ridden record and the awards log starts empty, in a
    world segment as in an event (read in the code; the event log prints the earnings award's level, the same
    offline and online).
- **K4's notes for K5 on** (fork tools/online/hub_stub.py's CTM section, career_rec.py, pc/ctm; tests in the
  report):
  - The hub (`--ctm`, `--ctm-ports A-B` (37600-37611), `--max-ctm N` (12), `--ctm-commit TICKS` (18000),
    `--ctm-event-exit START` (-2), `--ctm-server-env KIND:K=V` (tests); HUB.md 73): a session is a chain of
    segments, each a server on the session's CTM port from its own folder (runs/ctmS_NN_KINDL_PORT_TIME: race.txt,
    careers/HASH.ssx3car written from the store, out/ for the commits, the server's log). The hub reads the log:
    each `[ctm] commit N kind ... file F` is stored as it comes (the file only from the segment's out/ folder), the
    boundary line, `[ctm] event over:` and the career's location (`[ctm] AI tick N: the career's location a -> b`).
    At the exit, out/'s files the log did not name are stored in their order (a kill between the atomic write and
    its line). The next step: world, an event gate at 0-4 (COURSES' Race rows) -> the event; a Transport -> the
    world at its target and start; Quit -> the session ends; a station, a long pause, the drop, the hub's end or an
    event gate elsewhere -> parked. Event: its end or its Quit -> the world at its course's bottom; the drop ->
    parked. A crashed or failed server -> parked at the place last known. A parked session holds no port.
  - The store: one writer; a commit is refused unless it parses (its hash), is a commit of the segment's slot and
    character, its base is the hash the segment started from, it is newer than the segment's last, and the career is
    still at the segment's last stored hash. Kinds: new, interim (a segment's commit), segment (its end); the delta
    (money, earned, collectibles, attribute points, gear owned, Big Challenges, medals, completion) and the server's
    commit number and tick in `delta`. Blobs: zlib of the records and the ext by hash (the template's too). The epoch
    in careers.epoch (the alpha's wipe: section 9). The records file's schema stays 4; the bump comes when CTM ships.
  - The new career: the release's server with `SSX3_CTM_NEW_CAREER=FILE` (and any descriptor: it exits at the pin)
    writes the boot's profile 0 as a career and logs `[ctm] new career H file F` and `[ctm] totals peaks .. collectibles
    .. big_challenges ..` (each location's peak, collectibles and Big Challenges, from the game's tables: results.db's
    meta career_totals, never git), 5 s; the hub keeps the file as a template per exe (size and time).
  - Game side: `kPcCtmCmdTransport` (6, arg location | (start + 1) << 8; `PcCtmLocalTransport` for K5's menu) is
    refused for a locked peak (`PcCtmTravelOk`) and answered (0x84); the boundaries transport, drop and hub; an event
    segment's Quit is a command too (the segment ends with its end commit); `SSX3_CTL`'s `end` in a career segment
    commits and ends (boundary hub; not a match end); the solo drop (`holdAbsent` in the session's configuration: no
    bot takes an absent career rider; the inputs it sent before it left run first, then the world holds,
    `PcCtmDropHold`, `SSX3_CTM_DROP_MS` 5,000, then the end commit at the last tick; back in time: rides on; the bot
    on the slot for another reason ends it at once); a
    client ends its segment at the server's goodbye (a Transport, the hub's end); `start -2` in a career world: the
    course's last Session point. Every career segment's server exits after its end commit (the free ride's
    dedicated exit, verified).
  - Test knobs: `SSX3_CTM_TRANSPORT_TEST=tick:location[:start]` (a client or offline), `SSX3_CTM_GATE_TEST=tick` (the
    server: a world at a course's gate, start -1), `SSX3_CTM_DROP_MS`, `SSX3_CTM_DROP_BOT=1` (the bot rides on, as
    K3's tests).
  - Found in the 20-minute run: a client leaves at its own (predicted) boundary, a station or a gate, with its
    goodbye right behind its last inputs; a server that held at once (absent) stopped two ticks short and ended with
    a drop, not the station: the hold now waits until the rider's received inputs are used
    (`PcNetServerSlotHasInput`), and the server reaches the boundary on its own. A Big Challenge's offer holds the
    world until its answer (K2): a headless test client needs `SSX3_CTM_PROMPT=no`. A client that ends a world
    segment goes back to the menus (K5's hand-off).
  - Found: a world spawned at a course (start -1, the gate) never rides into the start gate (Free Ride's course start
    is past it: 15,000 ticks at Snow Jam, no boundary), so the test knob stands in for that ride; the offline game's
    Transport to an event ("Transport to this area now?", CAREER.md) lands before the gate: K5's Transport to an event
    needs that spawn (the travel tables, S9-S11), or an event boundary straight from the command.
  - Open: the Transport and pause menus and the hand-offs (K5: `career.segment` / `career.session` events, `GET
    /v1/career/file`); a station's menu (K6: parked today); Slopestyle, Big Air, Super Pipe and the rival events
    (parked; it comes with a later round); an event segment's input log (version 3, written at the exit) is not
    re-run after a crash (a kill -9 leaves none: written only at the exit, CTM3_TECH 5.6's option needs periodic
    writes); the careers' boards and the event runs in records (K8); the per-epoch wipe and a restore from blobs.
- **K5's notes for K6 on** (fork pc/hub/hubctm.cpp, the hand-off; pc/ctm/world.cpp, the map's Transport; HUB.md 74;
  tests in the report):
  - The client shows CTM only when `/v1/status` names `ctm` (a hub with `--ctm`): the Play tab's Conquer the
    Mountain tile, then the career page (pc/ui: the rider card from the career's own file, Ride / Continue / End
    session, the loading card between segments). The page and the hand-off are host-only (pc/hub); no src change.
  - The hand-off: a `career.segment` (or a poll's session) with a connect token and state running -> the career file
    (`GET /v1/career/file`, cached by hash under the save folder's pc/ctm/) -> `PcCtmProvide` -> the race hand-off
    (the segment's `wire_id` as the race id). An ending or ended session's segment is never handed on. The next
    hand-off waits until pc/net's session of the last segment is off (`PcNetSessionOn`): a world segment leaves for
    the menus at the server's goodbye only once pc/net's next frame has ended its session (otherwise the next connect
    is refused "a session runs"). A hand-off that ends before its game module (refused, no reply) shows "Can't reach
    your session" on the career page and asks for the session again (the server's drop parks it).
  - A world segment has no results (straight back to the career page); an event keeps the game's results and
    standings, then the career page.
  - Transport: the pause menu of a world segment is Return, Transport, Options, Quit; Transport opens the game's map
    (style 2) over the frozen world (the pause menu stays beneath it). Its Yes is hook `ctm_transport`
    (host/drafts/cUITemplate_MAP_onWidgetEvent.cpp, both Yes popups): the career command 6 with start 254
    (`kPcCtmStartEvent`) for a Race event, which the hub turns into that event's segment at once
    (`ctm_transport_next`), else the location's game start (-1). This stands in for K4's open item (a Transport
    to an event lands before the gate): no spawn before the gate is needed. A Transport to a Slopestyle, Big Air,
    Super Pipe or rival event goes to the world at its location (those events are parked, K3). `Unfreeze` runs at
    the Transport and the Quit (a frozen server world never reached the boundary's end).
  - Quit in a world segment ends the session at once (no popup; help line "Save and end the session."); the end
    commit is the segment's. The hub's DELETE while the next segment's server is still loading is not answered by
    that server (an `end` before its race starts): the hub tells it to exit after 60 s and logs it as crashed with
    no commit; the career is unchanged (stays at the last stored commit). K13 or later: answer `end` at the barrier.
  - A new career's first world (location 17, start -1) meets a station at tick ~374, so a first session parks at
    once ("a station's menu"), and Continue starts the same place again: K6's station menu is the way on (today a
    test continues at another location: `ctm:continue:0`).
  - The offline profiles: the race layer's own restore after every segment (UnpinProfiles, RestorePlayers,
    RestoreHighScores) is enough; K5 found nothing to add. The test compares the game's own save data
    (`SSX3_CTM_SAVE_TEST`): the options save carries 23 uninitialized bits per player (generateSaveGame's bit
    fields: stack garbage that differs run to run) which the dump zeroes before hashing.
  - Test knobs: `SSX3_HUB_TEST` ctm: steps (HUB.md 74; the hub is not pumped during a segment, so steps wait for
    its end), `SSX3_CTM_SAVE_TEST=DIR`, `SSX3_CTM_MENU_TEST=TICK:FRAMES:KEYS[;...]` (pad presses per world segment;
    90 frames between presses; the map's state logged), `SSX3_CTM_PROMPT=no` (K2) for headless clients.
  - Open for K6: the station menus (the lodge, the shop) on the career page or in the world; the career page's
    summary (`/v1/me/career`) shows completion only; Options from the pause menu (the offline Options screen, on the
    online record); the event's heat standings between heats; End session during a segment (the pause menu's Quit
    is the way today).
- **K6's notes for K7 on** (fork pc/ctm/shop.cpp, pc/hub/hublodge.cpp, pc/hub/hubctm.cpp's station menu,
  tools/online/hub_stub.py's orders; HUB.md 75; tests in the report):
  - The lodge runs on the client, the shop on the server: the client sends only what changed (an order), never a
    record; the shop job applies it to the stored career with the game's own calls behind the store screen's
    checks, so a forged order (another rider's item, an unaffordable item, another store's or a locked store's item,
    an owned item, gear not owned in the worn set) changes nothing. The job is one process per order (about 5 s on
    Linux, most of it the boot to the back end's tables); a warm job server is the place to save that if lodges get
    busy.
  - Store rules as the game has them: the store is the record's last hub (17-18 store 1, 19-20 store 2, 21 store 3;
    cFEStateCharEquip's constructor), so the job also checks the hub's station location against the record's last
    hub, and a store behind a locked peak is refused (the game never shows it). Items a bought item brings along
    (their price is minus the item's id) are bought by buyBolt itself and left out of the order.
  - The worn set is the whole flag-4 set (body bolts included); the job puts on, then takes off, through
    trySetBoltVisible (up to 3 passes) and refuses unless the game's equip rules give exactly that set within the
    polygon budget. K7 (Customize on the online record) can reuse the same order with a worn set alone.
  - The lodge hides Rider Details (uber tricks, K7), Music and Save Game; Quit leaves without an order. The lodge's
    sub-screens come back to it through gInLodge (set while the online lodge is up, put back after).
  - Continue at a station: `career_skip_station CMD LOCATION` in the next world's descriptor; the segment's first
    such station command before race tick 1800 passes (sSim, the rollback's page). A Transport or another place
    needs no skip.
  - A copy of a record put aside is bytes (`unsigned char[kPcCtmRecordBytes]`), never a cBECharProfileDB object:
    its bolt map pointer is the live record's, and a static object's destructor at exit freed the game's map (the
    first lodge runs aborted at SSX3_CTL exit). Any later save-and-restore of records (K7's Customize) does the same.
  - Open: a career's lodge from the world itself (the game's "enter the lodge?" overlay) instead of the career page;
    the lodge's music (the front end's music mode is the lodge's after it); the career page's Rider Details.
- **K7's notes for K8 on** (tools/online/ssx3hub/gear.py's `ctm_owned`, `looks_forward`, `ctm_equip_order`,
  `ctm_migrate_looks`; tools/online/career_rec.py's `ubers_of`, `cheats_of`; pc/hub/hublodge.cpp's Customize mode;
  pc/hub/hubctm.cpp's online record; HUB.md 76):
  - Owned is read from the stored career's summary (or a new career's: the template) at every check; the client's
    looks are the online record's flag-4 set, sent with the Riders list whenever the career's hash changes. A career
    restored or wiped (K8's epoch wipe) makes stored looks that are no longer owned go out as the default (the
    forward filter): nothing else is needed for the wipe, but the migration job's notice could be reused.
  - The equip order is the K6 order with no lodge: one shop job (about 5 s) per Customize; session starts wait for
    it. A warm job server (K6's note) would serve both.
  - Cheat characters ride online with the career's choice (slot `cheat N`): a cheat model wears its own parts, so the
    race's worn check logs "NOT WHOLE" for that rider on every machine alike (the look's items are the base
    character's). The lobby's scene still shows the base character with its look. `CTM_CHEATS_ONLINE` turns the
    slot line off.
  - The race's records and boards (K8) see the cheat character only through the slot line (`races` has no column for
    it); a board may want to show it.
  - Open: the hub scene's cheat model; the Customize toast when the career is being made (the player opens Customize
    again after the `career.order` event); a career file whose download failed is not asked again for the same hash
    until the next change; the equip order ids restart with the hub (in memory, as the lodge's).
- **K8's notes for K9 on** (tools/online/ssx3hub/career_boards.py's `ctm_record_event`, `ctm_records_on`, `CTM_PROGRESS`,
  `ctm_wipe`, `ctm_fixture`; tools/online/inputlog_check.py; web/: the tags and `CareerPage`; HUB.md 77):
  - A career event is recorded at its server's exit from the server's own lines (`[ctm] event heat H (segment heat
    N) ...`, the crossings, `event over`): each segment heat is a heat of the race (a repeated heat too), the
    player's time the line's; a heat whose finish the bot drove gives no run (round VF's rule). The race is solo
    (humans 1, 5 AI); `races.kind` 'ctm' with `humans` > 1 reads as `coop`, so K11's co-op events only need their
    race recorded with both humans (one run per human per heat): the tag follows.
  - Never rated (no ladder); XP by xp_award's rules for one human (RANKED.md 5.1). No replay code: the in-hub viewer
    (PcNetHubReplayOpen) gives the server no careers, so a career event's replay needs its own path first.
  - The boards show the base character: the cheat character a career rode with (the slot line's `cheat N`) is not
    recorded (K7's note; `races` has no column for it).
  - The progress boards read `career_progress`, written in each career write's transaction (create, commit, shop)
    from its summary; a K4-K7 file gains its rows when the store opens. Collectibles and Big Challenges count the
    peaks' locations as the completion does (the new career job's totals); `of` is null until that job ran.
  - The wipe deletes the epoch's careers (with their commits, progress and the blobs no one needs; the new career
    template kept) and the epoch's career runs (their kept logs when no other run needs them); races, riders, heats
    and XP stay. Stored looks are reset to a new career's (the forward filter would hide them anyway) with a notice.
  - The website's test hub runs `--ctm` with no `--exe` (an internal-only hub: the store and the boards, no
    sessions); `--fixture DIR --ctm` adds made-up careers and one career event (HUB.md 40.7's fixture unchanged
    without it).
- **K9's notes for K10 on** (fork pc/ctm/coop.cpp, pc/ctm/ctm.cpp's `career 2`, pc/ctm/world.cpp's rider 1;
  tools/online/hub_stub.py's co-op session; pc/hub/hubctm.cpp's two careers; HUB.md 78; tests in the report):
  - Built: `PC_HOOK`s `career_collect` (cWScriptMan::collect: the whole co-op take), `career_collect_keep`
    (cCollectPool_collectInst: kept unless profile 1 has the bit too), `career_collect_count`
    (cCollectPool_collectCount: both records' bits), `career_awards` (cRiderMetrix::evAddCash: the rider's own career's award targets around the
    earnings award) and `career_hud_location` (renderCollectibles: the shown rider's location). Everything else in
    pc/: the award targets' banks in a rollback page ("career co-op") and the state hash, the alert in the HUD's 2D
    pass (pc/net/notice.cpp's card text), freeroam_hud's flags.
  - The first step (v2 6.3, K0's [U]): the collide script's MakeDead makes the taken instance's node DEBOUNCE at the
    take, DEAD 60 ticks later; it stayed DEAD for the rest of a 9,000-tick run with both riders thousands of units
    away. The focus script does not bring a taken flake back while its section stays loaded, so co-op needs no flake
    drawn per rider; a section loaded again decides with the both-have-it rule (S5).
  - Where a take lies: the first location whose pool holds the instance, in the order taker, taker's next, host,
    partner, then 0-22 (K2's pools: a location's sections' instances); its bit is its place there. The race's
    location stays the host's, so the scripts' own checks (S5's load, S19's count) read the host's location;
    rider 1's own location feeds its record's visited places and last hub only.
  - The partner is paid by its own rider's `flagEventAddCollectible` (the popup on that rider's HUD and its explore
    trophies' check); the earnings messages (the Message Center) stay rider 0's, as the game queues them.
  - Profile 1's award targets are computed at its first award from its record (what clearUserAwards does for
    profile 0 at the track start); swaps nest (an award inside an award).
  - Tests: offline lockstep (one process, both riders), a sync test (8 ticks, 0 failures), a loopback with the
    server and two clients (0 desyncs, both clients' commits equal to the server's); the hub's career self-test
    covers the co-op session with the stand-in server.
  - Open: co-op Big Challenges (K10: K2's are profile 0's mission state still); co-op events (K11); the lodge in
    co-op (refused for now, 409 `coop_lodge`), the both-pause freeze, the Transport vote and drops' regroup (K12;
    today either player's Quit or Transport ends the segment for both and a drop past grace ends it); the pairing
    stand-in (two `POST /v1/career/sessions {coop}` calls) until the party's invite (K12); the partner's marker
    (K13). Solo's collectibles row still reads the start's location (the section manager's), unchanged by K9.
- **K10's notes for K10b on** (fork pc/ctm/coopmission.cpp; its hooks in src/wscript and src/seg/seg_1FBE38.cpp;
  tests in the report):
  - Built: `PC_HOOK`s `career_missions_setup` (cWScriptMan::setupMissions: both riders' missions, the gate open),
    `career_missions_update` (cWScriptMan::update once per bank), `career_mission_skip` (updateWorld: either rider's
    challenge skipped; -1 at the loop's end), `career_mission_cmd` (doMissionCmd: the gates open, the questions per
    rider) and `career_mission_end` (missionPass, missionFail). The banks swap at `ai_rider` (each rider's pass: its
    events, collide scripts and offers) and around each bank's update; at rest the manager holds rider 0's. Each bank's
    `Being` is its rider (processStart's MissionStart event, SetupMissionRider's move, a timer pass's pay).
  - P3b's log (`SSX3_CTM_MISSION_LOG=1`): a challenge's world-update script hides its two icon instances
    (HideInstanceFunc), asks IsShowIcon and IsCompleted, and makes them again (MakeObjectFunc); the icons' focus
    scripts ask the same; a collide script asks for the collider; a running challenge's task asks for its rider. So
    the shared world answers for both (an icon is made when either rider is free and its career shows it) and each
    screen hides what its own rider's career does not show, or every icon while its rider runs one (drawing only,
    through jam_pickup_hidden when no Jam runs). An offer of a challenge whose icon the rider's career does not show is
    dropped.
  - Offers: the banks' menu queues are drained at the tick's end (the game's updateState never sees them: no pause);
    an offer is simulation state (expires as a decline after 15 s), the card is the view rider's (Cross starts,
    Triangle declines; the rider rides on neutral input while it shows). Offline the answer runs at the next tick;
    online a client sends `kPcCtmCmdMission`, the server schedules it 30 ticks ahead and sends `kPcCtmCmdMissionAt`
    to both clients (a client already past the tick rolls back to it). A fail is given up as the failed card's "no".
  - The rider-along rule: a challenge the partner runs is not offered ("Partner is on this Big Challenge"); two yeses
    at one tick: rider 0's starts, rider 1 rides along. The pass credits a record that lacks the challenge (completed,
    `getMissionCash` paid to that career's rider with its award targets, the next unlocked where locked); a record that
    has it gets nothing again.
  - Open for K10b (done: K10b's notes below): the challenge's HUD per local rider (today the HUD shows rider 0's
    bank on both screens); the retry card (a fail is given up); a timer pass's or fail's sounds play on both machines;
    rider 0's location change sets the missions up again and ends both riders' challenges (logged only); events pushed
    outside the riders' passes land in rider 0's bank; mission riders' playback (previews stay refused, S21); the
    loopback at 65 ms. The
    test switches: `SSX3_CTM_COOP_OFFER`, `SSX3_CTM_COOP_ANSWER`, `SSX3_CTM_COOP_ANSWER_DELAY`,
    `SSX3_CTM_COOP_PASS_TEST`, `SSX3_CTM_COOP_LEAD` (the server's lead: 1 makes the clients roll back to the answer).
- **K10b's notes for K11 on** (fork pc/ctm/coopmission.cpp; hooks in src/sound/soundsys.cpp, src/ai/rider.cpp,
  src/wscript/wscriptprocess.cpp, host/drafts/cOVStateHUD1P_onUpdate.cpp; host/gfx/uigroups.cpp calls
  PcCtmMissionHudBank around the HUD's onRender2D; pc/ctm/world.cpp calls PcCtmMissionLocationLeft):
  - The HUD per local rider: `career_hud_bank` puts the shown rider's bank in the manager around the onUpdate draft's
    mission reads (the goal flags, the clock) and around the HUD state's 2D pass (points, count, height, trick), then
    the held one back (Store / Load both ways: exact; the per-tick hashes of rider 1's screen equal rider 0's but for
    `rand.bx`, which differs per screen on fork main already).
  - The retry card: the failed challenge fails in its owner's bank (`doMissionCmd(Fail)`: the record, the fail script,
    the fail sound), stays that bank's `LocalMissionId` as the game's card keeps it, and opens an offer of kind retry
    (simulation state, hashed); its answer takes the offers' path (`kPcCtmCmdMission` / `kPcCtmCmdMissionAt`, no
    protocol change): yes `restartLocalMission`, no or 15 s `cancelLocalMission` (the game's reset of that rider).
  - Sounds: `career_mission_sound` (BigChallengeBegin, BigChallengeComplete, BigChallengeFailed) skips the call where
    the bank's rider is not the one this machine shows, on every run of a tick alike (pc/net/sndseam matches a
    re-simulation's call); the offer's chime (the game's `PlayIconSound(4)` at its card) on the owner's machine. K9's
    collectible chime lost its `First()` for the same reason: a rollback across the take used to stop it.
  - A location change: `PcCtmMissionLocationLeft(rider)` ends that rider's running challenge as the give-up's command
    does but without the rider's reset (End, the world's update, the music's end), drops its offer or retry card and
    shows "Big Challenge ended"; rider 0's (before ApplyLocation's purge) is followed by a setup that keeps rider 1's
    bank whole and adds no second process for its running challenge. Test switch: `SSX3_CTM_COOP_LEAVE=
    "rider:tick:location"` (a location start, as a Section gate's).
  - Edge cases: `career_mission_section` (cWScriptMan::purgeSection) unlinks and deletes the section's processes from
    the bank the manager does not hold (the game's own unload takes the held one's), and ends a challenge among them
    in either bank; `career_event_rider` (cRider::cleanupAfterPutAt) pushes a reset event outside the riders' passes
    into the placed rider's bank (not during the scripts' update, where the bank's own rider is placed).
  - Mission riders: the game's one mission rider (`cAI::MissionRiders`) is the preview's playback rider only
    (`cPlaybackMan::startPreview` / `stopPreview` are `initMissionRiders`' only callers; a running challenge loads none
    and reads no playback). With one loaded, `cAI::update` runs Players[0] and the mission rider only, so rider 1 would
    stop: previews stay refused in a career segment (S21) and a co-op world logs one if it ever appears. A preview per
    rider would need cAI::update's rider list and a playback per rider: not built (no running challenge needs it).
- **K11's notes for K12 on** (fork pc/ctm/event.cpp's co-op Race, pc/ctm/world.cpp's gate ask, pc/ctm/coop.cpp's
  credit in events; the hooks in src/main/gamemode.cpp and src/be/beintplayer.cpp; tools/online/hub_stub.py; HUB.md
  80; tests in the report):
  - Built: `PC_HOOK`s `career_coop_heat` (cGMRaceHandler::init: `iNumberAI` 4 and the co-op line-ups),
    `career_coop_finish` (cGMRaceHandler::raceFinish: the heat decided once every rider is in, by the duo's points),
    `career_coop_ranking` (cGameModeMan::raceFinish at the lock: `processRiderRanking` for both humans, the partner's
    inside its own award targets) and `career_difficulty` (getDifficultyLevel: the higher of both records). The
    event's rollback page grew a co-op part (the runs' partner places and times, the duo's points and medal), hashed
    in co-op only (a solo event's hash as before).
  - The line-ups (`CoopLineups`, at heat 1's init): heat 1 [host, partner, the game's two cheat draws as an AI duo,
    two from the pool]; heat 2 [host, partner, heat 1's best two AI, two from the pool]; the final [host, partner,
    the peak's rival pair, heat 2's best two AI]. The pool is the ten characters minus both humans and the pair,
    shuffled by the game's own GMrand / shuffleIntArray. A human who is one of the pair gets a stand-in from the pool;
    with both humans the pair, two stand-ins.
  - The scoring (`CoopScore`, a pure function; `SSX3_CTM_COOP_SCORE_TEST=1` runs all 720 orders: 480 go on in heats
    1-2, 144 repeat; the final 240 gold, 240 silver, 96 bronze, 144 none, 0 rule failures): a tie on points goes to
    the duo with the better single place. A heat repeats only when the duo is last; the runs left (K3's 8) end the
    event without a medal as solo.
  - Each record: the medal is the duo's (both), the score stored is each rider's own time (its `best`), platinum
    uses the faster time; cash full for a better medal than its own, half for a repeat, each from its own record
    (`calculateUserTrackMedalRewards` per profile); the Message Center stays rider 0's (as K9's). A difficulty win
    (the duo 1st with a human 1st, the solo margin over the best AI) or loss moves both records.
  - The gate ask: `PcCtmGateAsk` from freeroam_game_mode (the script's `Being` is the rider at the gate, its own
    location); simulation state in the world page (hashed in co-op); the partner's answer read at each tick's end
    from its pad as the simulation fed it (`PcRaceSampleAt`: rollback re-reads it), so no new message and protocol
    16 stays. Cross joins (the event's boundary for both), Triangle or 10 s cancels; the gate rider rides on during
    the card (no hold). Pressing Cross makes the partner jump once. Test switch: `SSX3_CTM_GATE_ASK_TEST=tick[:rider]`.
  - Open: Freestyle events (CTM3.md (private notes) answer 8: the duo score against the podium doubled; K3's solo segment still
    refuses them), rivals (9: 2v2 against the pair, a duel when the partners are the pair) and peak runs (12): each
    needs its solo segment first; the both-pause freeze and a dropped rider's wait (17-18, K12: today one player's
    pause runs on, a drop holds then ends the segment as K4's); the Transport vote (K12) uses the gate ask's pattern;
    model B (a solo event while the partner explores, CTM8). inputlog_check.py re-runs a co-op event's log and
    compares each human slot's end commit with its rider's stored one.
- **K3d's notes for K11b on** (fork pc/ctm/event_trick.cpp, its dispatches in pc/ctm/event.cpp;
  tools/online/hub_stub.py, inputlog_check.py; HUB.md 81; tests in the report):
  - Built: `event_trick.cpp` checks a Freestyle descriptor (path 0, the kind's mode and event, the location in its
    range, 1 human, `ai 0`, `riders 1`, no `fr`, `stats_max`, format, mission, match heats, host, drop-in or commit
    ticks; `career 2` refused: K11b), says what the segment rides, and answers event.cpp at four points: the check
    and the start (a dispatch on the event's kind, as asked), the decision (`Decided`: the Race handler sets
    `bIsEventDone`, cGMBigAirHandler never does: a Freestyle event is decided when the final's results are locked
    with `iNextHeat` 0) and the heat's line (`PcCtmTrickHeatEnd`: score, the simulated scores as slots 1-5). The rest
    of K3's segment rides unchanged: the gate's EventStart, the heat's end at its first finish-line tick E (a heat that
    times out reaches the finish line too: measured offline), the hold and the restart as a match's heat, the end
    commit at E + 1, the rollback page, the 8 heats, the input log v3. The human's code reads rider k's slot and score
    (`HumanRider`, `HumanScore`), so K11b's second human slots in.
  - The simulated scores: cGMBigAirHandler fills them at heat 1 (`fillScoreTable`: each the course's threshold with
    the game's jitter; the line-up from `buildRaceCharacterLineup`: the record's rival, the others shuffled), both on
    GMrand, so from the segment's seed: the server, the client and the re-run agree. Offline they come from the
    offline draws, so the comparison's simulated riders differ in characters and by a few percent in score; the
    rules do not.
  - A lost heat repeats as K3's Races do: heat 1 again after a lost heat 2, the final again after a lost final (each
    loss a Freestyle difficulty loss, as offline). Offline a lost final's standings go back to the mountain (Cross
    and Down + Cross both led to PostEvent and the world) and the next entry starts at heat 1 (the world's handler
    resets the heats); the segment retries in place under K3's rule. A design call if it should differ.
  - Against the real offline career (the S0f-style route: a new career, Transport to R&B, the gate's Cross; Cross
    only on the standings) from one record (`SSX3_CTM_TEST_DUMP` at EventStart, then `career_rec.py from-dump`),
    with `SSX3_CTM_TEST_SCORES` steering the human's points and the autopilot riding: (A) 150,000 then 310,000:
    heat 1 3rd, straight to the final, 1st: gold, $10,000, Freestyle difference +1; (B) 30,000, 200,000, 50,000,
    310,000: heat 1 5th, heat 2 3rd on the sum, the final lost (offline 4th; the segment's ride timed out: 6th) with
    difference -1, then the segment's final again: gold, difference back to 0; (C) 3,000,000 twice: platinum,
    $25,000. Each heat's place and next heat the same; at the end the same score type (played, medal, golds, best
    score), peak medal, career highlights, awards, difficulty and the award levels in every heat (earnings 100,000,
    collectibles 40 / 60 / 70, Big Challenges 12 / 12 / 12). Different by design: the flakes taken (the rides
    differ: $500 a flake), the gear a reward draw unlocks and the messages (the career's stream, S12), the rider's
    bests (the rides). Big Air (Crow's Nest) and Super Pipe (The Junction) segments ran the same way (platinum,
    $25,000).
  - Test knobs: `SSX3_CTM_TEST_SCORES=a,b,...` (the human's points in the n-th heat while it rides: a segment's heat
    run, or offline the n-th EventStart; never in a replay); `SSX3_CTM_TEST_DUMP=FILE` offline also writes FILE.end,
    the records once the event is decided; `SSX3_CTM_EVENT_LOG=1` adds each Freestyle heat's end (the record's
    medal, money, difficulty, award levels, the standings) and the handler's heats at every flow change.
  - Seen offline only with the score knob: the results' background replay re-runs the heat's end (its own points
    lost the final again and moved the difference back). The segment ends at E + 1, before any replay; whether the
    retail replay counts a win twice was not checked.
  - A loopback on one PC (the -O2 server, one -O2 client riding scripted input: forward held, a jump every 5 s;
    no knob) from the same record: R&B's Slopestyle ran its 8 heats (heat 1, heat 2, heat 1 again ...: time-outs
    and 6th places) to "out of heats" and the end commit; the client checked 3,194 hashes, 0 bad, no rollback, no
    bot tick. inputlog_check: MATCH (3,194 hashes, 8 crossings, the same end commit). Tampered copies: the left
    stick at 255 for 2,000 ticks in heat 1, or forward released in heat 6: MISMATCH at the range's first check
    (D-pad left, or the left stick at 1, re-ran equal: neither moves a ride). A time-out's crossing is logged as the
    player's; the hub's dnf keeps it off the board.
  - Windows = Linux on the R&B segment (the score knob, the autopilot): 22,392 ticks equal, the commit
    byte-identical; -O0 = -O2 the same. Unchanged against fork main's build: a Race event segment, a world segment,
    the offline career routes (R&B's Freestyle, Snow Jam's Race) and a classic race (-O0 too), tick for tick.
  - Open: co-op Freestyle (K11b: CTM3.md (private notes) answer 8); the heat standings and results on the client between heats
    (K13, as K3's); the lost final's retry (TODO.md (private notes)).
- **K3e's notes for K11b on** (fork pc/ctm/event_peak.cpp, its dispatch in event.cpp's PcCtmEventCheck
  (`PcCtmPeakEvent`, K3d's shape) / Begin / End / Diag / TickEnd and the heat limit; world.cpp's Transport;
  pc/net/marathon.cpp's career gate; the hook ctm_rival_rand; ssx3hub/career_sessions.py's `ctm_transport_next`, `CtmSegment`,
  `CtmSession.after`, `ctm_record_event`; tests in the report):
  - Built: `career 1` without `freeride 1` takes events 4-11. A rival event: location 14-16, mode 5 (rival time) or
    6 (rival points), 1 AI in slot 1 who must be getRival's (Mac, Nate, Psymon by peak; Griff, Zoe, Elise when the
    human is that rival). A peak run: mode 5 (6-8) or 6 (9-11), from location 14 + its peak, no AI. Each runs
    through the game's handler (cGMRivalTime / RivalPoint / Time / PointHandler) and K3's machinery: heats, the
    repeat of a lost rival heat (up to 8), the end commit, the version 3 log. The end text names the event and
    its result: a rival event won against the rival, a run inside its goal with its time or score.
  - A peak run's segment runs it once (`PcCtmPeakHeatsMax`). `cGame::restart` crashes in the Marathon's world: a
    run over the clock restarted and the server died (signal 11) before the second run's first tick. So a run
    that misses its goal ends its segment (the end text: missed its goal, no medal). The hub starts it again as a
    new segment from the top, as the offline Retry reloads it, up to `CTM_RUN_TRIES` (8) in a row; Quit from the
    pause menu goes to the world.
  - On the way down, each location the run's rider enters sets the record's visited flag and (a station) its last
    hub, as the offline location start does (`PcCtmPeakTickEnd`, from the Marathon's rider location). Without it
    the run's record differed from the offline one in `locLastHub` and `mVisitLocFlags`.
  - A peak run's handler is set up again after the career is pinned. PcNetMarathonSubmit sets it up at the
    descriptor's submit, before the pin, so its goal tier would come from another record. The Marathon's own
    rewards skip, RankAll and lenient clock (30 / 45 / 60 min) are off in a career run (`PcCtmEventOn()`): the
    career's clock is the goal (Peak 1's bronze tier: 48,000 ticks).
  - What loads in a peak run (Peak 1's time run, measured): the Marathon's world takes every location the run
    crosses: 14, 17, 0, 18, 1 and their sections. Its pool peaks at 161 of 384 blocks; the arena high-water is
    81.1 MB of 108. All Peaks (from 16 down) was not run: no test career unlocks it yet. The world needs no other
    care for Peak 1. A run that misses its goal ends its segment (above), so no `cGame::restart` there.
  - A rival event's result message (queueRivalResultMessage: the game's text for a won or lost rival heat) picks
    its variant with BXrand, outside the reward picks K3 moved to the career's stream (S12). The input log's re-run
    of a lost rival heat differed from the finish on: one message variant in the record (`mMessages`). The hook
    `ctm_rival_rand` (processRiderRanking, around that call) gives the pick the career's stream in events 4 and 5
    only, so a Race's draws stay as K3 left them. Freestyle (K3d) and co-op (K11b) can check their results' message
    picks the same way: a re-run of a heat the human loses.
  - Flakes: the Marathon world takes every collectible out (44 at Happiness at the start). The offline peak run
    has them. So an online run collects no flakes and no money from flakes. Open: K2's pools in the career run.
  - Transport: the map's Yes hands `ctm_transport` the entry's game event + 1 (K5's `race0` was the entry's game mode 0,
    so only a Race). World sends kPcCtmStartEvent (254) for a course's event, a Race or (new) a Freestyle event, which
    K3d's hub turns into that course's event segment (a co-op session's into the world there, K11b); start
    kPcCtmStartEventKind (240) + E for E 4-11; anything else -1, the world there. The server refuses a Transport to an
    event the record keeps locked (`PcCtmPeakUnlocked`: the map's isRivalEventLocked / isEventLocked, the peak's lock).
    The event segment's start stops the server if the event is locked anyway (the hub never sends one).
  - Hub: start 244-251 at a backcountry is that event's segment (a run only from its own peak's backcountry). Its
    descriptor names the rival. After the event, the world goes on where the run left the rider (the server's
    "career's location" line at a run's end: Peak 1's ends at Metro-City, location 1), from start -2; a rival event's
    world goes on at its backcountry. A co-op session's Transport to these events goes to the world there (K11b).
    Records: a rival time's runs on the backcountry's Race board (`race-abc1`), rival points' on its Backcountry
    board (`bcjam-*`), the runs' on the Marathon boards (`peakrace-*`, `peakjam-*`): the same course and measure
    as online's. A points event's heat value is its score.
  - Tests: `SSX3_CTM_TEST_LOAD=FILE` (offline: profile 0's records from a career file at the career's first ride,
    so the map reaches what that record unlocked); SSX3_CTM_TEST_MAXSTATS, SSX3_CTM_TEST_DUMP (start and FILE.end at
    the decided finish) and SSX3_CTM_EVENT_LOG for these events.
  - Open: rival points and the points runs were not run offline against the FE: their unlocks need Freestyle medals
    (K3d's events) and no test career has them yet. Co-op rivals and runs (K11b): `career 2` refuses them, and a
    co-op Transport to one goes to the world there. K12's accepted vote makes the boundary without `Transport`'s
    lock check, so when K11b routes them, the vote needs `PcCtmPeakUnlocked` for both careers.
- **K12's notes for K12b on** (fork pc/ctm/world.cpp's park, vote and co-op pause, pc/ctm/ctm.cpp's co-op drop and
  regroup, pc/net/race.cpp / format.cpp / freeride.cpp's parked rider, host/plat/eekernel.c's `regroup` control word;
  tools/online/hub_stub.py; pc/hub/hubctm.cpp; HUB.md 83; tests in the report):
  - Park (`Park`, simulation state in the world page, hashed in co-op): the rider's place and heading kept, `putAt`
    each tick's end (dropin.cpp's hold), its pads neutral in `PcRaceTickInput`, no contact (`net_contact_off`), no
    credit and no takes (coop.cpp; coopmission.cpp's pass, unlock and offers), `PcCtmMissionLocationLeft` (its
    challenge ends as K10b's location change). Its commit at that tick's end is its last: `PcCtmWorldCommitsRider`
    keeps its files out after it, and the hub stores the riding career's commits alone once the park line (`[ctm] park slot S kind
    drop|lodge location L race_tick T commit C`) names a commit before them.
  - Server-stamped decisions (K10's pattern): a park (the drop's, after the grace) and a Transport proposal are
    scheduled at a tick ahead (`Decide`: the server's own sequence 0x8000|n, sent to both slots, resent), kept per
    process, applied at that tick on the first run and every re-run; a client past it rolls back to it. The co-op
    echoes go through a queue per slot (two clients' commands count apart: per-slot sequences on the server). A drop's
    park is decided while its client's link is down: the server resends it to that slot until the segment's end, sends
    that client no state hash of the park's tick or later (pc/net `PcNetServerHashHold`: the echo may come after the
    frames it catches up with; the 20-minute test's first drop desynchronised that way before it), and the regroup
    comes 1 s after the client is back (it takes the park and rolls back to it first). The park's tick is 15 ahead
    of the server's: the partner's client ran ahead while the world held, and a park at the next tick let the
    server's hash of it reach that client before the echo (a false desync, once in three runs).
  - The vote answers from the partner's pad as the simulation fed it (the gate ask's way): no new message, protocol 16.
    Its HUD card shares the gate card's place (`PcCtmGateHudRender`). A gate while the partner is parked is the solo
    gate (the hub runs the event for the rider who rides); a parked rider's gate and a gate under a proposal do nothing.
  - The co-op freeze must hold every machine at one tick (the solo rule): a freeze at the server's tick lands behind
    the clients (they run ahead) and desynchronised both in the first test; stamped 30 ticks ahead and told at once it
    holds both at the same tick. A Return runs the resumer at once and the partner on the echo: the server waits
    (at most 2 s) until both clients' next inputs are in (the life signs carry each client's held tick), else the
    partner's inputs come late and the server's bot takes its rider.
  - The hub: a session's members, who is away (`dropped`, `lodge`, `joining`), each segment from the riders who ride
    (one: a solo segment of that player's career and character as slot 0; two: co-op); an away player sees its session
    parked (Continue / Rejoin regroups; End session leaves); co-op lodge orders per player (`order_by`); the
    `regroup` control word to the segment's server (`SSX3_CTL`), which ends it when the staying rider's Big
    Challenge is over (60 s at most) or at once in solo.
  - Open: Session points per rider (the session popup teleports `Players[0]` from `gPaths`, which holds only the start
    location's paths in a world segment: K2's open item; Marathon's per-location paths are the way); the gate rider
    still rides on during the partner's card (K11; recommended to keep: the partner answers within 10 s and holding
    would need a hold the partner's rollback can replay); the snapshot join (K12b) replaces the regroup's reload; a
    lodge rider's Continue while the partner rides an event waits for the event's end.
- **K13's notes for later rounds** (fork pc/ctm/coophud.cpp, new; pc/net/spectate.cpp's `PartnerMark`;
  pc/hub/hubload.cpp, hubctm.cpp's `PcHubCtmRiderOf` and `PcHubCtmStrip`; hubreturn.cpp's `CoopBlock`; event.cpp's
  `PcCtmEventCoopResult`; HUB.md 84; tests in the report):
  - Drawing only: nothing here is simulation state, hashed or sent. A notice is queued by the simulation's code on
    its first run (`PcCtmNotice` / `PcCtmNoticeFmt`, a formatter that re-checks the state so a notice a rollback
    undid is dropped: a collectible's bit, a park, a vote's outcome) with its race tick; it shows once that tick has
    run and is confirmed online (`PcNetConfirmedTick`), for 180 race ticks. Kinds and keys dedupe (a re-run queues
    nothing twice). The partner's medal is read from the partner's record at the event's lock.
  - The segment's notice (riding with / joined / left / is back) compares this process's previous segment
    (`PcCtmCoopHudBegin`, from the descriptor); a fresh process has no previous segment ("Riding with NAME").
    `SSX3_CTM_PREV=solo|coop|away` stands in for one (tests).
  - Place: the game's message box (element 0x3E, bottom centre) is where the trick names and meters' lines go, and
    the centre band (0x3A / 0x3B) is the game's own messages (a challenge's success, a collectible's cash), so the
    notices and cards stand in a column at the left under the collectibles, 190 wide, the text at 0.85 of the box's
    scale and broken at spaces. It follows the HUD's left group at 16:9 (native UI). A heat's card is centred: at
    the heat's end under the finish's text (y 290), at the next heat's start under the countdown (y 176).
  - The partner's marker uses the nametags' pass: inside 140 m in the picture the nametag as before; beyond it the
    name and distance over the rider; off the picture "< NAME  DIST" or "NAME  DIST >" under the timer's band (y 88,
    x 200-440), the slot's colour, dimmed with "Lodge" / "Away" when parked. Distances in the game's units (MPH
    players get ft / mi).
  - (Gone since round COOPLOAD, with money, collectibles and medals.) The loading screen's outfit line: worn bolts whose definition has an equip category (`categoryId >= 0`), up to
    four, as the equip screen names them. The bolt library has names only while the load starts (the race's own
    library, loaded during the load, has none), so the first names read stay for that slot's character.
  - Results for two read K11's numbers (`PcCtmEventCoopResult`: the run, heat, next, places, the duo's place and
    points, both medals and cash), so co-op Freestyle, rivals and peak runs (K11b) show with no change here as long
    as they fill that struct. Online the server restarts 1.5 s after a heat's end: the card stays into the next
    heat's first 300 ticks (its barrier and countdown). The event's end shows on the HUD from the last heat's
    confirmed end, and after the race on the results screen (pc/hub/hubreturn.cpp: "THE DUO", its medal, each
    rider's place, medal and cash under your result; `PcCtmCoopEndSummary` keeps it until the next segment's load).
    The game's own results overlays (the standings card) draw with the HUD off: nothing of ours over them.
  - Open: the partner on the pause map (K13b: not small, TODO.md (private notes)); the drop notice and the partner's medal notice
    were not seen in a test (the drop is online only; no test event ended with a medal); the vote's "declined" /
    "did not answer" texts not seen (the scripted partner accepts).
  - K13b (the loading screen; fork pc/hub/hubload.cpp): `CtmPlace` names a career segment's place from
    `cBELibrary_locationDB` (0-21; "The mountain" else) and the panel ignores the hub's match for a career (its title,
    pack, spectators: a lobby's last match could linger there). `PcHubUiCoursePicture` has COURSPIC's 17 courses
    (0-16, the backcountry included); a station has none, so the box goes and the name, mode and facts move left and
    up. The dissolve (round LS: 250 ms whole, 700 ms fading over the race's first frames) shows a world segment's
    first frames, which have no intro: `PcHubLoadGameFrame` sets `cRenderToggles_m_DisableHUD` for the frame while
    the screen covers a career world segment and `PcHubLoadRenderTop` puts it back (a debug menu's own toggle is
    left alone; `Open` puts it back if a race was left in between). The tips: `Tips` counts each list
    (`kCtmCoopTips`, `kCtmCoopEventTips` for co-op).
- **K12b's notes** (fork pc/net/snapjoin.cpp (new); pc/net/protocol, session (JOIN, protocol 17: SESSION.md 44);
  pc/net/rollback.cpp's join set, pick, page view and apply; pc/net/freeride.cpp's commit list and replay;
  pc/net/netgame.cpp; pc/ctm/world.cpp's unpark, ctm.cpp's co-op drop; host/plat/hostobj.cpp; tools/online/hub_stub.py;
  HUB.md 85; tests in the report):
  - The flow: the server takes the join when a fresh process rejoins a drop-parked co-op slot whose partner rides
    (`kNetConnJoin`, ACCEPT `kNetAcceptJoin`; no frames to it meanwhile). The joiner fetches the section commit list,
    replays it (each commit at once, settled before the next), sends HELLO (its set's ranges, the kept ranges' hash,
    its commit count, its section block table, a hash per 4 KB block); the partner waits for a hash-confirmed snapshot
    at or after the park with the same commits and its sections settled, checks the section tables are equal, sends
    DIFF (the snapshot's tick, pads, a hash per block); the joiner sends the 64-bit hashes of the 16-byte chunks of the
    blocks that differ; the partner sends DATA (per block a bitmap of the chunks that differ, each a literal, a zero or
    a copy of one of the joiner's chunks); the joiner rebuilds, checks every block's hash, restores (0.1-0.7 ms) and
    catches up from the server's frames from the snapshot's tick; DONE makes the server's slot restored; the unpark
    comes 15 ticks ahead (`kPcCtmCmdUnparkAt`) on every machine. The partner's game is never held.
  - Masks: free section memory (free blocks and the tails past each block's fill) is in no hash, never sent and never
    written (the joiner keeps its own bytes there). Kept-live ranges travel and are put back over as in any restore;
    their list is compared by hash (logged).
  - Rule 1: the joiner keeps a copy of its section blocks' used extents as its own loads left them (at load and
    after each replayed commit; 4.8-15 MB, freed at the join's end) and builds the chunks it compares from it, so a
    partner's chunk equal to the disc's comes as a copy of the joiner's own; a literal chunk equal to those bytes at
    its place is refused (the join fails: the regroup). 1,040-1,824 bytes of literals land in section blocks per
    join (runtime writes, K0's finding), 0 refused in the final runs. (An earlier build compared the joiner's live
    bytes: after a commit replay its own runtime writes differed from the partner's, the disc's bytes came as
    literals and were refused.)
  - Host objects: a fixed 16 MB region at 0x0F000000 on both hosts (a malloc fallback logs one line); a received word
    where the joiner's points into the region keeps the joiner's (4-8 a join), 0-2 a join point there only on the
    partner's side (passed through: no crash, no bad hash after).
  - Found while testing: 32-bit chunk hashes gave a false copy about once a join (the block check caught it: the
    regroup); a sound-thread write between the partner's hash and its copy (the partner now hashes its copy); the
    joiner's arena past its set holds old bytes (zeroed before HELLO: both sides take unhashed blocks as zero).
  - Trust (HUB.md's server-held careers, 3 above): the server relays the exchange without checking game memory. A
    malicious partner **cannot** name addresses (blocks are indices into the joiner's own set, at most 4,096; chunks
    are bitmap positions inside them; copies index the joiner's own staged chunks), write outside the joiner's
    rollback set, write free section memory, replace the joiner's own host-object pointers, exceed the stream caps
    (HELLO / DIFF 4 MB, chunk hashes 8 MB, DATA 24 MB; 64 MB relayed a join), make the server stall (90 s, then the
    regroup), or touch the career record, the boards or the other player's game (both come from the server's own
    simulation). It **can** make the join fail (the regroup) and can write any bytes into the joiner's set, since
    the block hashes are its own: game state (seen as bad hashes against the server, then the desync's recovery) and
    the game's own pointers in the arena, which a 32-bit host dereferences, so a crafted snapshot can crash the
    joiner's game and might corrupt its process beyond the game. The join only runs between the two members of a
    co-op party (friends who chose each other); it needs `SSX3_NET_SNAPJOIN=1` (server) and
    `SSX3_HUB_SNAPJOIN=1` (hub), both off by default (K12c's notes, below).
  - Open: Windows with Linux in one pair falls back (the tables and layouts differ); an event segment's drop stays
    K12's; the hub's client side (a fresh game picks the running segment up from `career.segment`: hubctm.cpp's
    hand-off, `handed` 0 in a new process) was not run end to end with a real hub here.
- **K12c's notes** (fork pc/net/snapjoin.cpp's ShapeCheck, view and DONE; pc/net/ptrshape.cpp / .h and ptrtab_data.c
  (new); tools/pc/ptrtab.py (new), host_build.py; pc/net/netgame.cpp's instant hashes; pc/net/rollback.cpp's kept
  ranges; protocol 18: SESSION.md 44; tests in the report):
  - The server's word: the server keeps an instant state hash (PcNetGlueHash, not the checks' chains) of every check
    tick's state at the entry of the frame after it, where a client's snapshot of that tick is taken (at the tick
    itself the parked rider's place still differs: measured), the last 2,048. The joiner hashes the state it
    restored and sends it with DONE; equal, the server takes the restore; else FAIL (the regroup). It catches any
    difference in the simulated state (riders, AI clocks, random streams, an imported track's and the career's
    sim state); it does not see memory outside the hash (presentation, free memory, the allocators' lists, objects
    the hash does not read).
  - The pointer table: tools/pc/ptrtab.py reads the linked executable's symbols (ELF or PE/COFF) and writes the
    function entries, the vtables' address points (after each typeinfo slot) and the code, vtable and data spans
    into gPcPtrTab (pc/net/ptrtab_data.c: 384 KB reserved in read-only data), checked by an anchor function's
    address; a link fails when it does not fit. ~20,000 entries and ~1,700 address points in ~840 vtables on both
    hosts. A table not made for this executable: no join (the regroup).
  - The rules come from audits of honest joins (SSX3_NET_SNAPJOIN_AUDIT=FILE writes each differing word; `ptrtab.py
    EXE --audit FILE` classifies them). The image lies at 1-12 MB, so many numbers look like image addresses:
    honest snapshots carried 92-181 values in the code that are no function's entry (stale return addresses in
    uninitialised arena buffers, 16-bit pairs such as 0x00400010), 2-10 values inside a vtable, round numbers that
    are function entries (0x3C0000), and 79-306 vptrs here that become an arena address, zero or a number there (a
    freed object's first word: the allocator's link). The brief's rules (a code value must be an entry, a vptr must
    stay a vptr) refused every honest join, so ShapeCheck refuses only a word in the code or a vtable (never in the
    rollback set) and a vptr here that becomes another image address (code, the inside of a vtable, read-only or
    other image data): 0 such words in the honest joins (Linux and Windows: 67-306 vptr words each). Words are read
    aligned in the composed
    view (the joiner's bytes, the kept ranges, the staged blocks): K12b's host-object rule read misaligned words
    (its 0-2 "foreign" a join), now 0.
  - CFG (`-mguard=cf`, llvm-mingw): it builds (+164 KB, 6,318 guard entries) but the exe does not start: Windows
    reserves a 64 MB CFG bitmap after the image at process creation, and the loader's later allocations then pass
    the EE hardware window at 0x10000000 (host/plat/hwmap.c: error 487). Probes (~/ssx-scratch-backup/k12c/final/
    cfg_probes): with a fixed base (the port's) Windows treats every image address as a valid target (a call into a
    function's middle runs); the image's own guard table can be applied with SetProcessValidCallTargets (aligned
    entries only; then the middle call stops the process, 0xC0000409). Defender did not react to the CFG exe. Not
    adopted: it would need a layout change (the hardware windows or the arena's place) or the 64-bit build.
  - Residual risk (for the user): see the round's report; in short, a malicious partner can no longer change what
    the joiner simulates or put a code address over a live object's vptr without the join failing, but it can still
    write unhashed memory, including a fake vtable in the arena for an object whose vptr differs on its side, so a
    crafted snapshot can still crash the joiner's game and might take over its process; party members only, and
    switchable.
  - **The user's call (2026-12-22): off for 0.10.0.** The server's `SSX3_NET_SNAPJOIN` and the hub's
    `SSX3_HUB_SNAPJOIN` default to off since fork f8a4c25b (1 turns each on: tests), so a dropped member's
    Continue regroups (K12's). The code stays, to revisit with the 64-bit build (CFG, a wider image layout).
- **LODGE1's notes for later rounds** (fork pc/net/snapjoin.cpp's own-snapshot half and stream 5, pc/net/heapbase.cpp,
  pc/ctm/gear.cpp, pc/ctm/ctm.cpp's swaps, world.cpp's `Unpark`).
  **Since round COLODGE no rider visits the lodge alone:** nothing arms this return any more; the hub's part and the scenarios `lodgefar`, `lodgeshift`, `lodgefail` and
  `lodgeprobe` are gone, the game's part is kept for a return after a lost connection:
  - **Why a snapshot fits another load.** What a rollback keeps live (the sound's and the file layer's state, the
    renderer's caches) points into the game's heap, so the new load must place every block where the old one did.
    It does once two things are out of the way at the load's start (heapbase.cpp): the front end's string files,
    unloaded there and no later, and the small-block pools. Some 50 of their slots outlive a world or are the
    menus', elsewhere each time; a co-op world therefore takes its slots from a line up (`kLine`), the rest from the
    pool's start, the free lists are put in order at the load's start, its first block and `gainFocus`, and every
    allocation looks at the side it is due (`PcHeapBaseAlloc`: the menus load while the world still runs and frees). The same
    slots in use is not enough to see (the hash of the first version was equal, and other objects sat in them):
    `SSX3_HEAP_LIST=DIR` writes every block with its first words. The mounted archives' nodes went to the
    presentation pool (host/plat/rollset.c). A return whose layout differs from the snapshot's is a regroup.
  - **Texture ids are such a table too.** The restored state holds them (models, the HUD); the renderer's list gave the
    id freed last, so a later load numbered the same textures otherwise, and the returning player saw skin on the boost
    meter and riders without their clothes: every hash right, only a picture showed it. A co-op world now takes the
    lowest free id from `kWorldTexture` up, all else the ids below (`GfxTextureSide`), and a return whose textures are
    not the snapshot's by id, name and size is a regroup (`OwnTextures`).
  - **But not the camera's (round LODGE2).** The hull pages' images and light maps stream around each machine's own
    camera and go 11 ticks after it leaves (RESIDENCY.md 4.3); their table stays live across a restore, and an image's
    id is its number on the disc. The check above took them for the world's: a regroup for every rider who had ridden
    down a course before the lodge (102 of 262 textures away), and on the server for one who had not (8 of 243: most
    likely its last page still on its way at the barrier; the same build has all 243 here). `StreamedTextures` marks
    them by the page they came in; an image of a section's own (locked) page must be there as before.
  - **The locations' path systems** (pc/net/marathon.cpp `sSets`) are a host table of pointers into the arena. A
    section commit during the ride puts a path file elsewhere than the same commit replayed at the return's start, so
    after the restore they pointed at other bytes: no session point 0, a desync at the unpark, a crash at the next
    leave. Kept with the snapshot and put back with it (`PcNetPathsKeep`, `PcNetPathsBack`).
  - **The painter queries' list (round LODGE2): the one crash in 29 far visits.** The game links its world painter
    queries in one list. The first six are the sound's, in the presentation pool, which stays this load's; the 73 of
    the world lights and the render state lie in the arena's 32-byte blocks. A load gives those blocks out in another
    order now and then, some 0x20 steps up or down (most likely the section load's timing, not measured), with the
    same slots in use, so the layout's hash is equal. After the restore the sixth query still pointed at this load's
    first one of the arena. That one further down the list than the snapshot's first: the nodes before it are lost,
    nothing shows it (3 returns of 16 audited; 4 of 12 far visits with the fix put a link right), and the next leave
    crashes in the destructor's walk. Not in the list: it points at another object, and `cWorldPainterMan::reset`
    crashes at the unpark. The list is now kept at the leave (`QueryWalk`), compared with this load's by type before
    anything is written (`QueryPlan`), linked again after the restore and read once more (`QueryPut`): one link to put
    right; the sound's queries keep their data in the pool too. A list that is not the leave's is a regroup; it is
    linked whole first, because leaving the world walks it.
  - **What else points from live memory into the arena** (`SSX3_NET_SNAPJOIN_AUDIT=1`: by name, at bytes the restore
    changes). A block of 8 to 512 bytes may hold another object after the restore; larger ones lie where they were.
    - `WorldPainterQuery`: the above. `cPS2ChunkResolve`, the renderer's, live: the world and the texture manager, a
      32- and a 256-byte block; put right too (`ResolverPut`). No return was seen with these moved but in the test.
    - `mBankMonitorInstance`: the riders' positions; `stream manager`: the world cache. Large blocks: right as they are.
    - `PS2GraphicsMan`: the texels and palettes its textures were made from, read once, then (the terrain's,
      which `GetTexel` reads again, were not among them).
    - `snd .bss`: `rendermode` 68, 320 reads as an address. The rest (the stream, sample, speech and music buffers, the
      streamed pages): file data past their headers, mostly odd values.
    - The host's own data: the rollback's kept ranges (set by this load, all in large blocks), its AI pointer (its ring
      starts anew after a join), the free ride's start points (written again before each use), the path systems (above).
  - **To test it:** `SSX3_HEAP_SHIFT=N` puts a load's queries N blocks further up, `N,all` its other 32- and 256-byte
    blocks too; `lodgeshift` (ctm_session.py) makes returns with them lower and higher than at the leave.
  - **What is still moved by hand:** pointers to the host's objects, and pointers into the presentation pool, which
    take this load's value at the same place or are found by the block's name and size (`PoolPointers`). Before
    this and the line above, the second leave after a return crashed in the world painter's list, 3 runs of 3; which
    of the two it was, was not separated.
  - **The look** (gear.cpp): the simulation keeps the model the world was loaded with; the machines that draw build
    a second one from the disc's files in the presentation pool, a file a frame, and draw it in the first one's pose.
    New cloth does not blow about and the shadow keeps the old outline until the next load.
  - **The wait grows with the visit:** the catch-up plays every tick since the snapshot, 1.7 ms each at best and
    about 4.7 ms on a PC busy with other games: 3 minutes away cost 77 s behind the loading screen there. The hub
    regroups after 150 s (`CTM_SNAPJOIN_S`).
  - **Every way out ends in the regroup, and soon:** a client that cannot join says so (FAIL, also before its first
    REQ), and a return the server will not take as a join (over the longest visit, switched off) fails as it
    connects. Both once waited for a clock (90 s and 150 s): `lodgefail` fails a regroup slower than a minute.
  - **The world can end while a rider loads its way back** (the partner's gate, a Transport, a refused return): the
    load is called off at its barrier. The overlay's "go on" it left (`cOVStateManager_mStatus`) crashed the next
    world's first update; an online load clears it now (`PcHook_game_load`; round R5C had met the same static).
  - **Where it comes back:** at the station's start (session point 0, off at 30 km/h), as the game's own entry to a
    station (`cRider::initAlways`) and as both riders do after a regroup. The door was tried first: there it stands
    against the building, drifts along the wall and in 3 returns of 6 hardly got away (81 to 303 units in the time of
    1,160). Only turned away from the door was tried.
  - **Limits:** 16 visits a segment and rider; a re-run of a world segment's input log would not know a visit's
    career (world segments write none).
  - Test switches: `SSX3_NET_LODGEJOIN=0` (server): every return regroups;
    `SSX3_NET_LODGE_TICKS`: the longest visit; `SSX3_NET_SNAPJOIN_FAIL=keep|list|restore|queries|hash|career`.
- **K11b's notes for later rounds** (fork pc/ctm/event_trick.cpp's and event_peak.cpp's co-op parts, event.cpp's
  co-op ranking and `PcCtmEventCoopResult`'s kind, world.cpp's Transport lock, coophud.cpp's texts by kind, four
  `PC_HOOK` lines in src/main/gamemode.cpp; hub_stub.py; HUB.md 86; tests in the report):
  - Built: `career 2` without `freeride 1` takes every event kind. A co-op Freestyle event: `humans 2`, `ai 0`,
    `riders 2`; the handler's five simulated scores doubled once per event (`career_coop_podium`, at the end of
    fillScoreTable, which the game calls only for a new event); a simulated rider named after the partner swaps
    with the spare character. A heat's result is decided by the event (`career_coop_event_finish` replaces the
    handler's raceFinish): each rider's own score in the score table's spare column 6 + k, the duo's sum in
    column 0 (the human's row the game's own rules read), then the game's heat rules on column 0 (heat 1 against
    the two heats' sum, heat 2's top 3, the final's top 3). A rival event: slots 2-3 the pair's riders the players
    don't ride, in pair order (`career_coop_rivals` at the handler's init: `iNumberAI` 2), the stand-in drawn by the
    hub (a character neither player's nor the pair's); the duel `ai 0`. A run: both riders, `ai 0`.
  - Answer 12 for the points runs (how it is read): each rider's own score against the run's tiers, and the duo's
    medal is the lower scorer's tier, so both must reach the target and nobody is carried (the time runs' rule
    mirrored: the slower rider's time).
  - Platinum: the faster rider's time against the event's (rival time, answer 11), the duo's sum against twice the
    target (Freestyle), the duo's sum against the doubled target in rival points; in the duel the winner's own time or
    score against the plain target (one rider won it).
  - Ties: a 2v2 rival time tie on place points goes to whoever crossed first (so the duo needs 1st place); a points
    tie, a duel tie or nobody finishing rides the heat again (as a lost heat; K3's run limit of 8 stands).
  - Contact between the two players is off in co-op Freestyle events and peak runs (`PcCtmEventGhosts`, read by
    pc/net/format.cpp's `net_contact_off`: two lines in K12b's file); rival events and Races keep contact.
  - The Transport vote's lock (K3e's open item): the host's record locked: the server refuses it at the proposal
    (`kPcCtmTransportLocked`, echoed in `kPcCtmCmdTransported`) and the proposer sees "Event locked" for 3 s, no
    vote; only the partner's locked: allowed and logged "carried" (the event runs on the host's mountain,
    CTM3_DESIGN.md 2.3 A); the partner's medal still goes into its own record.
  - **Found, not changed: the partner's game messages land in the host's record.** processRiderRanking's messages
    (queueMessage, isMessageFlagSet, setMessageFlag, getMessageList) are hard-wired to profile 0, so the partner's
    ranking queues its result or rival message into the host's record (co-op Freestyle: the host's record had one
    message more than the solo run's, the partner's none). K11's co-op Races do the same. Proposed: swap the message
    block (the record's `mMessages` / `mNumMessages` and their flags) between profile 0's and profile 1's records
    around the partner's ranking, as K9 swaps the award targets (TODO.md (private notes)).
  - The screens (K13's `PcCtmEventCoopResult`, new field `kind`): a Race's points as K11's; Freestyle: `points[0]` the
    duo's score, the card "Heat 1   Duo 3rd   45000 pts"; rivals: the duo's and the pair's place points (rival time)
    or scores (rival points), "Heat 1   Duo 1   Pair 5" when the heat is ridden again; the duel: "Duel" in place of
    the duo's medal (each its own medal below), "Duel: a tie" for its heat again; a run: its end only (one run a
    segment). An undecided heat carries no duo medal (an event out of heats says "No medal"). The duel's loser is paid
    a silver in its own record.
  - A duel's and a run's race also loads the game's two podium actors after the riders (`cAI::initAIActors` on the
    career path when no AI rides): the co-op decision, the places and the heat line count only the racing riders
    (`PcCtmPeakCoopRiders`: 2 + the handler's AI), so the hub records no AI rows for them.
  - K13's three questions about K11's co-op Race (its results screen): (1) the AI rider "Zoe" beside the human Zoe
    is a cheat character: heat 1's two GMrand draws (and heat 2's when one of them is among heat 1's best two AI)
    ride on the host's character with the cheat id in `iCheatCharacters`, as the game's own
    `cGMRaceHandler::applyHeatLineup` gives a cheat character the player's character; the pool excludes both humans
    and the pair. The results screen names a rider by that character, not by its cheat character (presentation,
    open). (2) "THE DUO: No medal" after places 1 and 3 (16 points, the duo 1st) is the run limit: that heat was the
    segment's 8th (K13's own TODO line: heat 2 won after seven heats), so the event ended out of heats with no medal;
    the scoring is right (SSX3_CTM_COOP_SCORE_TEST now names both orders). (3) "Duo 3rd   3 pts" is the humans'
    duo's place points for that heat: 3 is only 5th + 6th (2 + 1), last of the three duos, so "Heat 1 again". A
    scripted co-op Race (Snow Jam, the duo last in every heat 1) ran out of heats the same way: 8 heats, no medal in
    either record (career_rec: only the collectibles' cash).
- **K14's notes for later rounds** (fork pc/ctm/event.cpp, world.cpp, pc/net/marathon.cpp, freeride.cpp, pause.cpp,
  src/fe/ovstatemap.cpp's `ctm_session`; hub_stub.py; HUB.md 87; tests in the report):
  - The partner's messages: K11b proposed swapping the message block; K14 swaps the race table's player slots 0 and
    the partner's (`cBELibrary_raceDB.playerID` and its inverse `riderID`) around the partner's processRiderRanking,
    which then runs as rider 0. Every rider-indexed lookup in it (the profile, the character, the message functions'
    rider 0, the message group flags, `isRivalEventLocked`, `hasPlayedEvent`) is the partner's; the streams are the
    same as before (`career_rand` / `ctm_rival_rand` take the profile, 1 either way). The host's own call unchanged.
  - The paths: offline the career keeps one path system, the last location the stream loaded (cAI's swap at each
    location's load; `removeInjectedFile` is empty). A career world now keeps each location's system as a Marathon
    run does (pc/net/marathon.cpp's `world` mode: none of the run's finish, HUD, bots or measure): a rider rides the
    location it approaches once that location is loaded, else its current one (the swap's order), re-attached as
    the swap re-attaches (`initPath(0)`); between the riders' passes gPaths is rider 0's (the race's location:
    the world scripts' and the menus' one system). The attachments are in the rollback set (MR's page), the systems
    are built at section commits. Memory: a location's system is a copy of the game's struct that points at the
    loaded file's data, freed with the location's section as before; no extra loads.
  - Session points: the online pause menu has Session (Return, Transport, Session, Options, Quit); the map's Yes
    (`ctm_session`) sends `kPcCtmCmdSession`; the server stamps it 30 ticks ahead (`kPcCtmCmdSessionAt`, the park's
    and the vote's schedule) and both machines put that rider at the point of its own location's system at the
    tick's end: its active Big Challenge failed (its own bank in co-op), `putAtStartpoint(id, 2)` and
    `cleanupAfterPutAt(1)` past the free ride's spawn row. The offline state's `partialRestart` (the whole game's
    scripts) and its white fade stay out: the world is both riders'. A co-op partner has the row only while it
    rides rider 0's location (the map lists the race's location's points from gPaths: per-rider lists need the map's
    view hooks). Knob: `SSX3_CTM_SESSION_TEST=tick:point`.
  - The lost final: `kPcCtmEventLost`; the event's end commit's log line says so (lost,
    no medal, the world next); the hub routes it as any event's end (the course's bottom). Lost heats before the final are still
    retried in place (offline's Retry). Rival events and peak runs have no heats: the hub's missed-run retry (K3e)
    is the offline results' Retry and stays. K14 forced the Freestyle one only (`SSX3_CTM_TEST_SCORES`); K14b's
    notes below show the Races', solo and co-op. Both handlers end there by the same check (the final locked, its next
    heat the final again, not decided).
  - `bFirstTimeWorldCircuit`: offline the career's first ride for a first-time character is at Happiness (14), the
    helicopter's drop-off (cRider::initAlways); a segment's start -1 already keeps that drop-off. The flag now clears
    as offline: rider 0's location change (and the partner's, per rider), a Transport to another location or a
    backcountry (every rider), an event's end (Done or Lost: every rider, PostEvent). Knob:
    `SSX3_CTM_RESET_LOG=1` (a reset button's press and where the rider is 60 ticks later, offline and online).
- **K14b's notes** (fork pc/net/inputlog.cpp / .h, netgame.cpp, nettest.cpp, pc/ctm/world.cpp's log texts,
  tools/online/inputlog_check.py; LEADERBOARDS.md 12; HUB.md 77; tests in the report):
  - **The MISMATCH was the score knob.** Reproduced (R&B's solo Freestyle, scripted ride, `SSX3_CTM_TEST_SCORES` on the
    server and the client): the first state hash that differs is the first check after the finish; per tick only the
    `clock` column (it holds the event's results) differs, from the finish line's tick on, and every rider column stays
    equal to the log's end. inputlog_check starts its re-run without the caller's `SSX3_*` settings, so the live race
    locked the knob's 200,000 points and the re-run the ride's own 8,172. The same log re-run with the knob set: 0 of
    558 hashes differ. A server built before K14 (235c49e3) re-runs that log to the same two results at the same tick:
    K14 did not bring it. The tools now say so: LEADERBOARDS.md 12.3's test switches. A rider's points are in no state
    hash before the finish, so a difference in points alone shows at the heat's end only.
  - **Knob-free events re-run to a MATCH** (the autopilot's pads, AP1; -O2 server and clients on loopback, whole
    events; every client's checks 0 bad):
    - R&B's solo Freestyle: 8 heats, out of heats; 2,614 state hashes, 8 crossings, the end commit.
    - Crow's Nest's co-op Freestyle (Big Air): 8 heats, out of heats; 673 hashes, 16 crossings, both end commits.
    - Snow Jam's solo Race: three 1st places, gold; 1,137 hashes, 3 crossings, the end commit; its heat times and its
      commit are the offline lockstep run's.
    - Snow Jam's co-op Race: the duo 1st three times, gold for both; 1,153 hashes, 6 crossings, both end commits.
    - No knob-free ride reached a Freestyle final (the bot scores too little); a Big Air event steered to a lost final
      by the knob MATCHes with `--test-knobs`.
  - **A Race's lost final** (the autopilot wins heats 1 and 2, then its hands are off the pad in the final):
    - Offline (the real career's front end, `SSX3_CTM_TEST_MAXSTATS`): 1st, 1st, 6th. The results locked, no medal, no
      message, a difficulty loss, the standings to PostEvent and the mountain; the next entry starts at heat 1.
    - A segment from the same start record (loopback): 1st, 1st, 5th; the event over with no medal, one end commit,
      which changes the fields offline's record changes. The two differ in the flakes taken, the relations and best
      times of other rides, and the difficulty loss (the game gives it to last place only).
    - A session through a local hub (a new career, no knob on the server): the world at Happiness, a Transport to Snow
      Jam, its gate, the event 1st, 1st, 6th; the end commit stored, the event recorded (3 heats, 3 runs, its log
      kept), the next segment the world at Snow Jam from the course's bottom (start -2) on that career. inputlog_check
      `--run` against the hub's records: MATCH (18 rider-heats, 3 runs, the store's end commit).
    - Co-op (two autopilots, both off the pad in the final): the duo 1st, 1st, then 6th and 5th; the event over, no
      medal and a difficulty loss in both records, both end commits; its log MATCHes. The hub's step after an event's
      end does not look at the number of riders (`CtmSession.after`); a co-op session through a hub was not run.
  - **The co-op Race's messages:** a final that gave gold to both records, its log re-run on fork 235c49e3 (before K14)
    and on this build. Before, the host's record gained 2 messages and the partner's none; now each gains one, its own.
    Nothing else in the two records differs but the partner's first-time flag (K14's too).
  - **Windows = Linux** (-O2, offline lockstep, both riders on pad scripts): a co-op Race (5 heats to a lost final,
    76,678 ticks), a co-op Freestyle event (8 heats, 111,515 ticks) and a co-op world with the partner's Session point
    (put there at tick 301; 3,006 ticks): every simulation column equal, both commits byte-identical. K14's co-op run
    on Windows had asked for exit tick 0 and left at once.
  - **The presentation stream (`rand.bx`) differs between two runs of one build** wherever a descriptor race shows its
    intro (seen in K11 to K14). The wait's camera blends into the countdown's over 400 ms of wall clock
    (pc/net/prerace.cpp `Blend`, SESSION.md 16.6). A fast lockstep run simulates hundreds of ticks in that time, so the
    drawn camera differs from run to run; `cRider::updateLOD` (in renderBody) picks a rider's level of detail a tick
    earlier or later; `cDynamicSprayFX::selectEmittersForLOD` switches other spray emitters on, and each emitter's
    update draws BXrand. With `SSX3_WAIT_CAMERA=0` two runs are equal in every column, rand.bx too: use it when a
    comparison should hold there. It does not reach the simulation: the levels of detail part and no simulation column
    does, and a whole Race event with the stream reseeded from the clock at every frame and tick
    (`SSX3_RACE_BX_SCRAMBLE=1`) equals the plain run in every simulation column over 34,571 ticks, its end commit
    byte-identical.
  - Small: a solo world's Session point no longer logs that it is co-op's.
- **K15's notes** (fork tools/online/ctm_session.py, new; pc/testctl.cpp, new; pc/hub/hubctm.cpp, hubplay.cpp, hublodge.cpp,
  hubload.cpp, hubrecords.cpp, hubhttp.cpp; pc/ctm/ctm.cpp, world.cpp, coopmission.cpp; pc/net/spectate.cpp;
  tools/online/hub_stub.py; vps/race_load.sh; HUB.md 89; tests in the report):
  - **Why the rounds before missed it:** K4 to K14b drove the hub's calls from a script and gave each client its segment
    by environment; the career page's own hand-off had last run in K5 (solo, one career). K9's second career made its
    loop fetch the file for ever (`SaveFsStat(...) == 0` read as "there"), so from K9 on no segment, solo or co-op,
    could be ridden from the page. From here on a change to the flow is ridden through ctm_session.py.
  - **A desync of an evening's length** (the 91-minute run's, in its 25th segment; solo and co-op, since K1): bumps raise
    one rider's grudge against another (`cBEAggressionInterface::applyAggression`); past 15 points
    `queueAggressionMessage` draws `BXrand` for whether the rider's message comes and which, and `queueMessage` for its
    variant. `BXrand` is the presentation's stream (drawn per rendered frame, DETERMINISM.md section 6) and the message
    lands in the career's record (`mMessages`, `mMessageGroupFlags`), which is in the hash: the server and each client
    wrote different records. Each client then showed RECONNECTING, tried three snapshots and left for the career page;
    nothing committed was lost. Both draws come from the career's own stream now (hook `career_rand`, as S12's; it counts
    a draw only when one was made). Test: scenario `grudge` (`SSX3_CTM_AWARD_TEST=1200:-1`): 2 desyncs without the hooks,
    none with them.
  - **The partner's last station:** a segment's start set the last hub and the visited flag in the host's record only (the
    game's track start does rider 0's), so after a Transport to another station the second player's lodge refused every
    order (the record's last station was still the old one), and an event's course never counted as
    visited on that player's own map. Both records get them at the segment's first tick now (`PcCtmPartnerStart`).
  - **A segment's last ticks:** the server's goodbye comes with its last frames, and a rider past the finish line is
    drawn a few ticks behind them (SESSION.md, round SR): every second client ended its event there, a quit in heat 2 with the event
    not decided in its log, so its results had no duo, no medal line and no hub screen (the server's commit
    was right all along). The client rides the frames it holds first, fast (netgame.cpp `CareerByeRidden`).
  - **A test build of src/ needs a commit:** host_build.py compiles the game's units from the tree at HEAD, so a hook
    added to src/ and not committed is not in the exe (`--host-only` never rebuilds them either).
  - **The front end's rule:** a cFEState leaves only when its screen's "TransitionOut" has played
    (`cUIState::onLoseTransition` returns 0; the screen's end event moves it on), so a page goes with PcHubGo, never with
    a bare push. The test control's `states` line shows a page stuck in mode 6.
  - **A drop in an event:** 11 s of grace there (a client gives its server up after 10 s; the staying client holds for
    15), the boundary's argument is a bit per absent slot, the hub keeps the partner riding (the world at the course,
    start -1). The event is lost for both, as before: no heat is kept, no medal.
  - **A world held for an absent rider** runs on with one frame a tick, and the staying client stood a ring's reach (30
    ticks) ahead of it by then: it stayed there, and the first correction was past the ring, which the server took for a
    desync: an event had waited its 8 s for the partner, then ended on the player who had stayed. After a hold of a
    second or more a career's client now waits until its prediction is back at its cap (netgame.cpp `HeldDeep`). Its
    screen says "Waiting for NAME" (the card, `PcNetHeldForPartner`); it flickered between RECONNECTING and RECONNECTED,
    as a holding server speaks once a second and 500 ms of silence counted as a lost link (2 s in a co-op career now).
  - **After a hub's restart** (its own stop, or killed with its servers as a container ends): the sessions are back,
    parked; the players press Continue. What a killed hub had not read yet from its servers' folders is stored first.
    What a race server had not committed is lost with it, at most `--ctm-commit` ticks (18000: five minutes; 3600
    proposed for the private test: a commit is about 4 KB in the store).
  - **A Big Challenge's start is seated,** as offline: the player pushes up to go. A test's autopilot waits there
    (`PcSitStartWaiting` answers for a Free Ride's start only).
  - Test switches: `SSX3_CTM_COOP_OFFER`'s id under 1000 is the N-th challenge open to that rider at its location;
    `SSX3_CTM_LODGE_TEST`'s step `first` buys and wears the first item the money buys (this switch and K12's `tick:rider`
    share the name: the segment reads it at its start, the lodge when it opens).
- **K16's notes** (fork pc/ctm/coophud.cpp, coop.cpp, event.cpp; pc/net/netgame.cpp, freeride.cpp; pc/hub/hubrace.cpp, hubctm.cpp,
  hubreturn.cpp; pc/net/podium.cpp, race.cpp; pc/ui/uiassets.cpp; hooks in src/be/beintreward.cpp, src/fe/ovtemplatedialog.cpp and
  host/drafts/cOVState_REWARDS_checkRewardList.cpp; tools/online/ctm_session.py; HUB.md 91; tests in the report):
  - **Rider 0 asked for everyone, again (S18 and the explore trophy):** `getBigChallengesMedal(profile, ...)` and
    `isMountainConquered(profile, ...)` take a profile, and inside a running game both end in profile 0's record
    (`isMissionCompleted`, `getCurrentHighlightLevel`). Under K14's swap that is even the host's record of the partner's
    character. The hooks `career_missions_done` and `career_highlights` answer for the asked profile in a co-op career.
    An explore trophy opens the next peak, so a new player beside an advanced host could get a pass early, or none.
  - **The awards log** (`cBELibrary_userAwards`, what the list after an event reads) is one for the game: the co-op banks of
    S13 (`PcCtmCoopAwardsEnter` / `Leave`) swap it with the targets now, so the game's holds the host's and the bank the
    partner's (simulation state, the same on every machine); the list takes this machine's rider's.
  - **The list after an event** (`kOVSTATE_REWARDS`) comes before the results as offline: `cOVStateManager_gotoOverlay` shows it
    only on the path without a new record, and online the records path went straight to the results. Any script that
    drives the results presses Cross once more (ctm_session.py waits for overlay 16).
  - `mLastEventMedal` holds the last medal given, the partner's: the duel's winner wore the loser's silver on its finish
    banner. Each screen sets its own rider's before it is drawn (after the segment's end commit, nothing hashes it).
  - The results list's screen has three medal icons, each on its row, and its "TransitionIn" sets their places every
    frame: an icon moved once goes back. A row past the third takes an icon no other player's row needs, placed each frame.
  - **A first visit's opening** (`isFirstTimeWC` at Happiness: 923 ticks of helicopter before race tick 0) is scripted for one
    rider. The scripts carry rider 0 away and put it back on its start; the partner was simulated all that time from its
    own start (every machine alike, so no hash could show it). `PcCtmPartnerPlace` runs at each tick's end before race
    tick 0 and at that one: once rider 0 is back on its spawn spot and the partner is more than 15 m away, the partner
    gets the game's own new start (`initAlways`). Peak 2's and 3's first visits go the same way.
    **The ticks must be as many everywhere (round DS1, 2026-12-26):** a world's descriptor has intro 0, so the pads were not
    held neutral, and a Cross reached the game's own cutscene skip: 416 ticks on one PC, 923 on the server, a desync at tick
    30 for both players, the ride loaded again (repeated on 0.10.0 and 0.10.1, and for a career ridden alone). Races had the same in
    round N3F. Now the pads are held from the load to the barrier's release in every free ride and world, and the opening's
    skip is the races' (pc/net/prerace.cpp: a fade, the other ticks unseen, WAITING FOR PLAYERS). Repeat it:
    `ctm_session.py --scenario skipopening`.
  - **A peak run ranks nobody:** `iRanking` keeps the 9s it is cleared to (the handler grades against the goal), and the
    final standings, the podium and the hub's results read it. A client sets the places by time or points once the event
    is over (`PcCtmRunPlaces`). A won run's places in the records are its medal's tier for both. A missed one stored
    151587082 (0x09090909 + 1; `race_riders`, `race_heats`): the server's lines say place 0 now (event.cpp
    `PcCtmEventPlace`) and the hub stores NULL, which its statistics and XP skip; the API gives the website 0, its "-". Not a
    1st by order: that would be a win for a lost run, and a bonus for beating one's own partner. inputlog_check.py read
    a points run's points as ticks and a run out of its clock as finished (MISMATCH): it follows the hub's rule now.
  - **Who still reads the cleared tables** (looked for in every reader of `uiFinalScores`, `iRanking`, `iCharRank`): a next
    heat's set-up clears them while the finish scene stands for one more frame, and the final standings list two riders
    of a one-rider event. Both fixed. The heat score columns of the offline pre-heat screens are not shown online.
  - **A client's commit at the server's goodbye is a prediction:** a client that hears it before the boundary's frame has
    run 3 to 8 ticks past the server's last commit. Once in 42 its career had changed in them (every state hash
    agreed). Nothing is stored from it; ctm_session.py's K18 check leaves such commits out now.
  - **A dead server:** a client in a race reads nothing from the hub (no page pumps it), so it could not know. While its link
    is lost it pumps the back end alone (`PcHubListen`, four times a second); a session parked without this player away,
    a newer segment, or `race.results` for the race it rides ends the client's session at once. A player's own lost link
    is `away: dropped` and waits as before: the 7 s loss still comes back by itself.
  - Points events tie easily between two autopilots (both the same few points, and a tie rides the heat again, up to 8):
    the session script makes the pad jump, grab and spin in them.
- **DUOUI's notes** (fork pc/net/teams.cpp, teamui.cpp, promptsound.cpp; pc/ctm/coophud.cpp, coopstand.cpp, event.cpp,
  event_trick.cpp, world.cpp; pc/net/spectate.cpp, colours.cpp, notice.cpp):
  - **One team table** (`PcTeams`, pc/net/teams.h): each team's riders, name, colour and how it scores (the sum, or place
    points), given with the event, any number of teams of up to six riders. The rules, the HUD, the tags, the radar and
    the standings read it; nothing in it knows co-op. One's own team is blue on one's own screen (orange before COSCREEN), the
    others in the table's order.
  - **Trick events' podium:** the three AI duos have the doubled 1st, 2nd and 3rd scores, the bars as before; the top one
    is the peak's rival pair, the others riders neither player uses, the same on every machine.
  - **Prompts are one card** in the radio's box (`PcCardFrame`), one at a time; the radio and the speed give way to it.
    `PcUiSoundOnce` sounds a prompt once by its key: a tick run again, or a player who comes back to it, hears nothing.
  - **The mountain's main bank is not the menus':** data/config/banks.inf gives [WORLD] zbxsfx.bnk and [FE]
    SSX3Menu.bnk. zbxsfx.bnk has no patch 4, 16 or 17, so `MenuSound`'s back, challenge and mail are silent during a
    ride. A co-op segment's load reads SSX3Menu.bnk and the Transport cutscene's bank (script 166) from the player's
    disc into slots 6 and 11, which are empty there.
  - **A bank in host memory must be detached at `game_purge`:** `InGamePurge` unloads every slot and frees its memory as
    the game's own (T5F5's crash, seen here again at the end of the first segment).
  - The panels' entrance puts its texts' places and colours back every frame: both are set again each frame.
- **COOPLOAD's notes** (fork pc/hub/coopload.cpp, new; hubload.cpp, hubreturn.cpp, hubctm.cpp; pc/net/prerace.cpp;
  pc/ctm/world.cpp, coophud.cpp; hooks `fe_render`, `game_preload_2d`):
  - **There were three screens in a row, not two**, each another module's: the game's own front-end load screen (1 s),
    the career page with "Loading" (13.5 s here), the next part's loading screen (4 s): 18 to 19.5 s. After an event the
    results were held 6 s on the way out as well. Now one cover (`coopload.cpp`) draws in all four modules' frames from
    the first frame after the part to the crossfade into the ride; no module fades under it.
  - **The next part is known at once:** a world's end knows its own reason (`PcCtmWorldNext`: Transport's place, the
    gate's event), an event's end goes back to the mountain at that event's place. The hub's segment corrects it when it
    differs. The riders and their attributes come from the ended part's record, then from the new careers' files.
  - **What the wait is:** the next segment's server, a new process: about 5 s of start, 3 s of load, then the hash of the
    disc's simulation data (188.9 MB), of which about 6 s are waited for on this PC; it listens only then. The clients'
    own load is 0.5 s, the go's clock lead 2.75 s. The hash known per release and disc would save its 6 s with no
    change to the segment change; a server started ahead, up to 5 s more. Neither is done.
  - **When it does not take over:** the partner is gone or away, the session is parked or ends: the results, the career
    page and its dialogs as before. After 45 s with no server the page shows again.
  - **The start waits for the partner** (one skipped the opening, the other has not): a card names the event and
    "Waiting for NAME" after 1 s, in DUOUI's box, in place of the lobby's line.
  - **The lodge:** going in, the same screen says "Lodge" and the station, the partner RIDING; coming back, only this
    player loads. A catch-up's frames there are counted by the renderer but never shown.
  - `ctm_session.py --scenario start,loads` counts the pictures between two rides and those that were the cover's.
- **COFLOW's notes** (fork pc/net/match.cpp, podium.cpp, race.cpp, netgame.cpp; pc/hub/coopload.cpp; pc/sitstart.cpp;
  pc/ctm/event_trick.cpp; hooks `net_podium_part`, `loading_loop`; the hub's career_sessions.py):
  - **Music in every heat:** the song that is held while the partner still rides ended with no order for the next one.
    `cGameModeMan`'s heat was read for that, which a career's event does not set; it reads the career's own count now
    (`SongHeats`, `SongHeat`). Ordinary online heats read the right one and were never silent.
  - **The podium's tune:** the game plays it for its champion alone, by rider 0's rank. Online, rider 0 is often not on the
    podium: the podium was silent then, in ordinary online events too. `PodiumTune` plays it at the podium's first
    frame in both.
  - **Teams on the podium** (`TeamPodium`, by the table `PcTeams`, any size up to six): each step's part in the script goes
    to the team's better rider; the others stand beside it. A script has three parts and no more, so a rider beside
    another is driven by another step's part: its own character's cheer, not in step with its neighbour. A pair stands
    106 cm apart, three 82 cm, more in rows behind. The players' step picks the script: the champion's, or the
    career's own for a second or a third place. In the champion's the winner has a board at the left hand, so the
    partner stands beyond it, and the last seconds are the winner's close picture alone, as offline.
  - **Freestyle's podium:** the game loads two riders for it. In a co-op event they take the characters of the sheet's
    first duo (`PcHook_career_coop_podium`, the descriptor's `career_podium 1`; a log kept without it re-runs as
    before), so the best other duo is there whole and the third step stays empty. Four
    riders more would be two more models and their memory for each Freestyle event: not done.
  - **After an event** the world starts at `kPcCtmStartSit` (-3, the hub's `CTM_EVENT_SIT`): the course's ordinary free ride
    start, both riders sitting beside each other; each gets up when its player pushes up. Alone it is the course's
    bottom as before (-2). The bottom was also in the finish zone, whose music state cut into the ride's song.
  - **A server that waits:** `SSX3_SERVER_STANDBY=1` starts a race server that does what every part needs (its start, the hash
    of the disc's data) and then reads its part's variables from its standard input, up to `go`. It holds no port and
    no descriptor until then, and ends if its input closes. The hub starts one `CTM_STANDBY_S` (8 s) after a co-op
    part began and gives it the next part; none ready: a new process as before. It costs one idle process a session
    (14 MB, no processor time). `SSX3_HUB_STANDBY=0` turns it off.
  - **The go's lead** in a co-op part is 500 ms (`CTM_COOP_SYNC_MS`), 2,500 in an ordinary event: its two riders were in
    sync in the part before.
  - **The loads, on this PC:** mountain to mountain 18.0 s before, 4.6 to 6.7 after; mountain to event 17.9 and 4.8 to 6.8;
    event to mountain 6.5 and 5.0 to 5.8. After a part shorter than the waiting server's own start (about 20 s with
    its 8) the rest of that start is waited for: 11.6 to 15.7 s.
  - **One loop:** the loading music faded out at the front end's load and began again a second later. It plays through.
  - Not done: the client's load of the next course while the server loads (1.5 s at most), and the front end's own load on
    the way (0.8 s), which a co-op session has no use for.
- **Round COLODGE (one lodge for both):** what it does is in 5.5. For later rounds:
  - The question is the Transport vote's (`OpenVote(.., lodge)`, `voteLodge`), so one is open at a time and a Transport
    during it is refused as before. `doorFree` and `voteLodge` are in the world's hash (30 words in co-op).
  - `career_skip_station` passes once a **rider** now (a bit each): after the lodge both start at its door.
  - The partner's career file is readable by its session's partner while it lasts (`GET career file`): the page's
    attributes and "new since" are read from the two records, not sent apart.
  - **A test client must be optimised like the server** (`lin2` with `srv2`): `PcCtmMissionHash` hashes
    `cWScriptManState` raw, padding too, and an -O0 client copies the padding otherwise: a desync at tick 30, every time.
  - Scenarios (ctm_session.py, real time): `lodge`, `lodgedrop`, `lodgequit`, `lodgewait`, `lodgebusy`, `cutlodge`,
    `spend`, `stations`; money from `--career-a peaks --career-b peaks`.
- **Round COCHAL (Big Challenges for both, an event's vote):**
  - **Gates on the partner's screen only, the cause:** a challenge's world-update script hides, with its icons, every
    object the challenge puts out. `coopmission.cpp` took each object that script touched for an *icon*, and icons are
    hidden from the rider whose challenge runs: so the runner lost the gates and the partner saw them. Now an icon is
    only what the world-update script itself makes (`MakeObject`); what a running challenge makes or shows is that
    rider's *objects* (`MSim::obj`, in the hash), drawn on both screens. The icon table (64) also overflowed: 1,024.
  - **While one runs,** another challenge's script no longer hides an object it uses (a tier's update hid the gates it
    shares with the next tier), and the partner rides through its objects (hook `jam_object_hits`: they leave that
    rider's hits, so nothing is taken, tripped or broken for the runner).
  - **The kinds** (88 challenges): 50 have no object of their own, 14 are gates, 24 have other objects (hoops, ice,
    breakables, a moving target). `ctm_session.py --scenario start,objects` rides a first tier of each at 13 places.
  - **The stop:** while a card asks (offer or retry) the rider's pad is the left stick held back and nothing else
    (`PcCtmWorldStopPad`, from `PcCtmWorldRiderStop`'s reason), in simulation on every machine. Only while cruising: in
    the air, on a rail or in a crash the pad is neutral, so that ends first. Not the finish line's state (Showoff's
    time-out): it marks the race as over and plays the finish's reactions. The brake stops a rider in about 1.5 s; on
    a street over 30 degrees the game lets it creep, slip and roll backwards after some seconds, so `StopHold` takes the
    rest of its speed off, as the finish's stop does (not over 60 degrees). A new reason to stop is one line there. The
    card asks 60 s (was 15): the partner is not held.
  - **The card and the pause menu:** the card reads the UI's Next (Cross or Start) of this machine's pad, so Start began
    the challenge and a Cross in the menu answered the card under it. Now nothing counts for the card from Start until
    the menu is closed and the buttons are let go.
  - **Two cards at once:** the partner's Transport or gate card is drawn before the challenge's, and one Cross answered
    both. The challenge's card has the pad only while it is the card on the screen (`CardShown`).
  - **A pass** left the challenge's gates standing until another challenge ended: `updateWorld` leaves out the manager's
    own challenge, at a pass still the passed one. `Pass` now runs that one's world update too. (Seen with the test
    switch, which skips the task's script; a real win may put some away itself.)
  - **The pause menu:** Restart Challenge and Quit Challenge as offline, no Transport, no Session while one runs. They
    are commands of the retry card's kind (`kPcCtmCmdMissionAt`, the act in its argument). The simulation refuses a
    Session or a Transport of a rider with a challenge too.
  - **The partner's Transport or event gate meanwhile** is not asked: Cross, the card's Yes, is the runner's jump. Who
    proposed reads "NAME is on a Big Challenge", the runner gets a notice.
  - **End Event and Restart Event** (`eventvote.cpp`): the menu's rows send the END / RESTART requests; the server's
    grant is a flag of the asker's slot in a frame (`kNetSlotEndEvent`, `kNetSlotRestart`), the partner's card opens 32
    ticks later on every machine and its answer is read from its pad: Yes is Cross and Triangle held half a second; there
    is no No (Triangle alone is the handplant), 15 s without a Yes close it. With the partner on the server's bot it is
    accepted at once. No protocol number moved: the flags byte had room.
  - **Restart** starts the event's handler anew in the same segment (heat 1, new line-ups: about 3 s, against 18 to 20 s
    for a new segment); not offered past the segment's 5th heat (8 at most, 3 needed). A peak run, whose segment is one
    run, is started again by the hub (`boundary quit arg 17`). **End** is `arg 16`: both to the mountain, no medal.
  - **Quit in a co-op event** (arg: who) now leaves the session, as its help line says and as in the world; before, it
    took both to the mountain. The partner rides on.
  - **No HUD and no card for a whole segment (found on the way):** the loading screen's dissolve switched the HUD off in
    the frame's update and on again after the render. A rollback point taken between the two held the "off", so a
    rollback to it left the HUD off (Metro-City, every time, on a real link). Now switched off at the render
    (`PcHubLoadRenderViews`). The rule: a presentation switch is never set where a rollback point can hold it.
  - **A card's row of three buttons:** the game's text line holds two pictures (six pieces); `ButtonLine` goes on in a
    second line after them.
  - `ctm_session.py` scenarios `objects`, `endings`, `challenge`, `eventvote`, `eventaway`, `eventquit`.
- **COSCREEN's notes** (fork pc/net/edgemark.cpp, pc/ctm/coopsign.cpp, new; spectate.cpp, teamui.cpp, teams.cpp,
  format.cpp, race.cpp; pc/ctm/coophud.cpp, event.cpp, coopmission.cpp's `PcCtmMissionNowOf`; the hub's `ready` call):
  - **Between heats 12 s** (`kStandMs` in event.cpp, the server's and both clients' own count from the confirmed end).
  - **The final results wait for both players, by the hub:** the event's server has ended by then and the next one loads,
    so `POST /v1/career/session/ready {segment}` tells the partner's session (`coop.partner_ready`). At most 30 s from
    the first list: the count used to start before the podium, so the results were cut or never seen. The awards' list
    goes on by itself after 12 s. No hub, an old hub (404) or a partner away: a press leaves at once.
  - **Rows came before their panel** because our fill took the texts' animation off (`deleteAnimation`) and set them
    opaque. It now leaves both alone and sets red, green and blue only, each frame. `SSX3_TABLE_LOG=1` logs the
    opacities of an entrance.
  - **A co-op peak run's HUD is the solo run's:** the game takes the goal away and shows OPPONENT for any two riders
    (cOVStateHUD1P::onUpdate). `PcCtmCoopHudFlags` puts the solo flags back, in the hook that follows it. The partner's
    score stands under the goal, green once it has it: the lower score decides both medals. Without a medal the
    results say who missed the goal, and the goal (`PcCtmPeakRunMissed`).
  - **The partner's marker** (`PcEdgeMarkStep`, no game in it): an angle round a rounded frame inside the picture's
    edge; behind the camera the direction turns down to the bottom's middle, so left and right meet there and nothing
    flips. A damped spring in steps of 1/480 s with its target moved evenly over the frame, and a speed limit
    (`kPcEdgeMarkSpeed`): the same way at any frame rate. Between ticks the pacer moves it as a world mark with a
    made-up matrix (a point one unit ahead of a camera along z). `SSX3_MARK_LOG=1` logs each frame.
  - **The list is filled again when a player presses on it:** the menu's row and a peak run's colours are set each frame,
    or they go back to the game's. A long name stands smaller (to 4/5, then ".."), its size set each frame too: the
    entrance puts the texts' own back.
  - **A button in a card's text needs a space after it:** the game reads a picture's name up to the next space, and a
    name without a picture is a null read (the triangle token with a colon right after it ended the game). `ButtonLine` puts one in.
  - `ctm_session.py --scenario start,partner` rides the marker, the challenge's sign, its pass and its fail.
    `points` rides the Peak 1 points run (careers `peaks`: a new one has it locked), `pointsmiss` one that a rider misses; `both` has both riders on a
    challenge at once (the sign then stands under one's own goal, count and height).
  - **The marker is name, distance, arrow from the top down,** the arrow always as far under the last line: over the
    rider it points down at them, at the edge it turns to them. Texts over the world take the duo's colour lighter
    (`PcTeamsLight`) and a dark edge all round (`PcTeamOutlined`); the tables keep the plain colour.
  - **What the collectible's counter takes off the HUD for a moment** (`renderFilterMask` of the HUD's rider: the place,
    the goal, the scores to beat) takes ours at the same corner with it.
  - **A countdown has one form,** `PcCountText`'s "0:19", three spaces after its words: the cards, the tables, the wait.
- **Before co-op:** K1-K4 and K9. K5-K8 can run beside K9-K10 (other files).
- **Later:** model B (v2 CTM8, after P4b), a warm server across segments if boundaries feel slow (K0: 3-4 s after
  the server is up, Linux and Windows alike, 2.5 s of it the go's clock sync), re-checking solo logs (b) if the box ever runs short.
- **Re-estimated (K0):** solo K1-K8 as before (eight rounds; K2 a little larger with the trim); co-op K9-K13 plus
  K10b (both Big Challenges at once) and K12b (the snapshot join): seven rounds where CTM-T had five. The 45-minute
  reload's work (the quiet point, its cap) is gone.
- **Release cut:** solo online CTM after K1-K8 could ship as its own alpha step before co-op (Q-T12).

## 12. Risks

| Risk | Why | Mitigation |
|---|---|---|
| Box capacity | 12-17 sessions estimated [U] | a box run of the world script before the CTM alpha; the CTM pool's own cap; a larger plan or a second box later (4.4) |
| Long ticks at section commits | 20-120 ms on the box [U] can delay another session sharing that vCPU | measure with the box run; if it matters, read a commit's files on a loader thread ahead of the commit tick (the parse stays on the tick) |
| Windows / Linux divergence in career code never run online (missions, rewards, the station menus) | a divergence costs resyncs | the server's record stands (no progress lost); K1-K3's Windows = Linux runs on the career route; the determinism audit |
| A segment boundary feels slow | the server's start + connect + load, beside the offline load | K0 measures it; skip the disc hash (known per release); a warm server later |
| Long world segments (no time limit since K0) | an array not trimmed grows; a new process cannot replay from tick 0 | every per-tick array trimmed to the window (K2's 60-minute test); the snapshot join or a regroup for a new process |
| A malicious co-op partner's snapshot | it writes the joiner's game memory | **off by default (the user's call, 2026-12-22): drops regroup**; when on, the server's state hash before the joiner runs on, the pointer-shape rules (K12c); party members only; the rest stated in K12c's notes |
| The snapshot join carries disc bytes | rule 1 | the commit replay first (no section is sent); chunk-level exchange; the joiner refuses and logs chunks in unmodified section memory (K12b) |
| P2b, P3b, P4b (co-op) | v2's unknowns | probes before K9, K10, model B |
| Retail back-end calls with side effects on the server (the shop job, the bolt map) | S14-like heap writes | the shop job runs in its own process, never inside a segment |
| The hub's single store | careers in results.db | the daily backup (14 kept), `career_blobs` for restores, admin commands to restore a career to a commit |
| Releases twice a day | careers must outlive builds | the retail record format is stable; kept career logs follow REPLAYS.md 3's rule (gameplay changes behind descriptor lines) |
| Exploits inside the game's own economy | an event or a challenge repeated for money | design; the commits' deltas let the hub see a farm |
| Account deletion | careers are account data | the deletion removes `careers`, `career_commits` and the blobs no kept run needs |

## 13. Questions for the user (answered 2026-12-20: CTM3.md (private notes) section 3; kept as asked)

1. **Q-T1 Trust.** Every online CTM session runs on our server, solo too (recommended), or solo runs on the PC and the
   server re-checks the recording afterwards (cheaper for the box, but a recording can be edited with rewinds and
   slow motion, and a mismatch would lose the session's progress)?
2. **Q-T2 Where the career lives.** One online career per account on the hub (ten characters, as the game's profile;
   built since K18 as one wallet and progress for all ten: 6.1),
   separate from the offline save, starting fresh with no import of offline progress? Recommended: yes.
3. **Q-T3 Loads.** Accept a short load at each event's start and end, at Transport and the lodge (as offline), and
   after about 45 minutes in free roam at a quiet moment? Recommended: yes (it keeps reconnects, replays and memory
   bounded).
4. **Q-T4 Pause.** Solo: the pause freezes the world (after 10 minutes paused the session saves and ends)? Co-op:
   menus over the running world, frozen only when both pause? Recommended: yes to both.
5. **Q-T5 Drops.** Solo: progress is kept to the drop, coming back reloads there; co-op: the dropped rider waits
   frozen and both reload together on their return? Recommended: yes.
6. **Q-T6 The lodge.** Entering the lodge ends your segment; you shop on the game's own screens, the server checks
   the order with the game's own shop rules, and you come back at the lodge door (in co-op the partner rides on or
   comes along)? Recommended: yes.
7. **Q-T7 Boards.** Career event runs on the existing boards with a "Career" / "Co-op" tag (as Showoff's "1v1"), plus
   a few career boards (golds, completion, flakes)? Recommended: yes.
8. **Q-T8 Today's looks.** When online CTM ships, reset everyone's online gear to the defaults (recommended), or keep
   today's looks until changed?
9. **Q-T9 Uber tricks** in normal online matches: from the online career like the cosmetics (recommended), or as
   today (the offline save's choices)?
10. **Q-T10 Capacity.** A load test of CTM sessions on the alpha VPS (by the coordinator) before the CTM alpha, and a
    separate cap for CTM sessions (about 12 to start)? Recommended: yes.
11. **Q-T11 Alpha careers.** Decide at the first public season whether alpha careers are kept or wiped? Recommended:
    decide later; nothing technical forces it now.
12. **Q-T12 Order.** Build and test solo online CTM first (K1-K8), then co-op (K9-K13), both inside 0.10.0, or ship
    solo as an earlier alpha step? Recommended: solo first; ship it alone only if co-op runs long.

## 14. Sources

- Notes: CTM.md (v2), CTM_REVIEW.md (private notes), DESIGN.md (0, 4.2, 5), SESSION.md (8, 14, 18), MODES_ONLINE.md (12), HUB.md (4.5,
  5, 11, 12.4, 13, 17.2), RANKED.md (5.5, 6.1, 7.1), LEADERBOARDS.md (1-4, 12, 13), REPLAYS.md (1-3), OPS.md (private notes) (1-11),
  ALPHA.md (private notes) (3), docs/port/CAREER.md, the two briefs.
- Code (fork 63962c5c): include/be/bedbprofile.h, src/be/beintbagt.cpp, beintreward.cpp, pc/net/race.cpp (LoadStats,
  ApplyStats, the descriptor), pc/net/session.cpp (Grow), protocol.h, pc/net/freeride.cpp (the station menus),
  tools/online/hub_stub.py (save_state, look_ok, riders_of, launch), vps/race_load.sh, install.sh.
- Runs: section 2; scripts ~/ssx-scratch-backup/ctm3/tech/scripts/ (setup.sh, build.sh, srvrun.sh, seq1.sh,
  replay.sh); the logs' relevant lines in runs_summary.txt beside this file; the full logs, the clones and the builds
  (which embed game data) deleted.
