<!-- Published copy of the working note online/DESIGN.md (privacy-scrubbed and regenerated): do not edit it here. -->

# Online play with dedicated servers and up to 6 human riders: design v3 (rounds NP1, NR1, NP2, NR2, NP3, 2026-12-04)

**Status:** draft v3, for the user's review. It is design only: no fork edits and no commits.
- v1 (NP1): server-paced lockstep. Review NR1 (`REVIEW.md (private notes)`): proceed with changes.
- v2 (NP2): rollback on the server's input timeline, measured on this engine. Review NR2 (`REVIEW_v2.md (private notes)`): proceed
  with changes R1-R7.
- v3 (NP3, this round): NR2's changes, the user's answers of 2026-12-04 (performance first; reconnection with an
  automatic rider; the second PC), and new measurements. Lockstep with input delay stays only as an emergency
  fallback (§4.9).
- ST1 (after the user's approval of v3): the frame-end stall's root cause and its fix spec (§4.3.1).
- N0C: world residency measured; the simulation reads no streamed page during a race, so §6.1 is rewritten
  (`RESIDENCY.md`).

Scratch probes live in the session scratchpad (`np1/`, `nr1/`, `np2/`, `nr2/`, `np3/`, `st1/`); their results are quoted here.
Memory dumps there hold game data and stay in scratch.

**Evidence tags:** **[V]** verified by reading code (fork `ssx3/` at 02be6bf0); **[M]** measured by a probe (round
named when it matters); **[A]** assumed or estimated; **[S]** second-hand (a public page, not checked against code).

**Netcode terms:** **tick** = one fixed 60 Hz simulation step (16.7 ms). **input frame** = every rider's input for
one tick, as the server fixed it. **prediction** = simulating ahead with guessed remote inputs (their last input).
**rollback** = going back to a saved state and simulating forward again with the true inputs; that second pass is the
**re-simulation** and is never drawn. **snapshot** = a saved copy of the simulation state; a **journal** is a
snapshot kept as page deltas. **authoritative** = this machine's result is the truth (the server's).

---

## 0. How it works, in plain terms

**The model is Rocket League's, adapted to this engine.**

| | Rocket League | SSX 3 online (this design) |
|---|---|---|
| Who decides | the server simulates the match | the server simulates the race (the game itself, headless, 60 Hz) |
| What a client sends | its inputs only | its inputs only (4-28 bytes a tick) |
| Your own controls | applied at once, no delay | applied at once, no delay |
| Other players | predicted from their last inputs | predicted from their last inputs |
| What the server sends back | the true state of cars and ball | the true *inputs* of every rider per tick, plus a state hash now and then |
| When the guess was wrong | rewind to the server's state, replay your inputs | rewind to the first wrongly guessed tick, re-simulate to now |
| How it looks | other cars "snap", smoothed | other riders slide to their true line over a few frames |

**Why inputs and not states.** The game is deterministic: the same inputs give the bit-identical race on Linux and
Windows [M]. A client that has the server's inputs computes the server's state itself. One rider's state cannot be
sent portably anyway: objects point into the world, the paths and the other riders. Rolling back the whole simulation
as memory pages works on this engine [M NP2, NR2, NP3].

**What the player feels:**
- **Your rider** responds on the same frame as offline. Your client runs slightly ahead of the server's clock, so your
  inputs reach the server before it needs them and it never overrules your steering.
- **Other riders** are shown where your client predicts them. When one changed course, the news arrives one round
  trip later and their rider slides to the corrected line over about a tenth of a second.
- **Contacts** (shoulder checks, punches, knock-downs) are decided by the shared simulation. Under prediction a hit can
  appear a few frames late (§4.5).
- **The frame rate stays near offline.** Rollback work runs once per 60 Hz simulation tick and only when a guess was
  wrong; between ticks the renderer keeps drawing interpolated pictures as it does offline (§4.2).
- **A bad connection hurts only its owner.** Late inputs are replaced by the player's last input. Nobody waits.
- **If you drop out,** your rider keeps riding down the mountain, driven by a server-side bot. When you reconnect your
  game catches up in a second or two and you take control back at an announced tick (§4.6).

**What the server decides:** every rider's input for every tick, and so every position, place, time, score and
finish. A client cannot report a position; editing a client only breaks that client (§5).

---

## 1. What changed in v3, and why

| Topic | v2 | v3 | Why |
|---|---|---|---|
| Performance | a budget table; "always roll back" on every confirmation | **a measurable target** (§4.2.1); rollback **only on a misprediction**, once per **simulation tick**; **page-journal (delta) snapshots** from N0a; pictures keep flowing during the work; a render thread as the structural fix | the user's expectation: single-player frame rates (500-1,000 fps) hold online too; NR2 R1 |
| Snapshot cost | full 48.8 MB copies (3.0 ms each) | the high-water copy (20 MB, **0.8 ms**) as the simple form; a soft-dirty page journal (**0.65 ms/tick** on Linux, ~210 pages) and Windows write-watch as the real one [M] | NR2 R1; measured this round |
| Streaming | whole-course residency | **sections fixed by the race, hull pages presentation-only** (N0C): every type the simulation reads arrives with a section's global page, and a race's section set never changes; hull pages (textures, light maps) stream per client outside the rollback set (§6.1; v3's per-tick decisions over 6 riders remain only for free roam) | the user: no whole-course loading; NR2 E; N0C |
| Disconnects | neutral input / a bot later / DNF | **the automatic rider**: a server-side input bot drives the absent rider down the mountain; **reconnect** = fast-forward from the input log, then a control handover at an announced tick; a desync uses the same path (§4.6) | the user's answer 3 |
| Determinism | a gate on "a second physical machine" | a **static audit** of both binaries (done, §4.7.1), **our own correctly rounded libm**, CI checks of imports and instructions, and the gate on the user's **second PC** (Ryzen 5 3600, Windows, another connection) | the user's answer 4 and the coordinator's correction |
| Local input | "the local sample" | **the decoded 8-bit sample it sends** (R4) | NR2 R4 |
| Client lead | "about one tick early" | **adaptive**: p99 arrival jitter + 1 tick; capped prediction window (§4.1) | NR2 R5, C |
| Early input forwarding | a lever | **dropped** (fairness leak, ~1 tick gain) | NR2 B |
| AI random stream | shared `AIrand` | **per-rider streams online** (host-only) | NR2 A |
| Input maps | from the descriptor | **whitelisted** shipped maps; value domains validated | NR2 D |
| Sound under rollback | muted during re-sim | a **reconciliation layer** at the SNDPLATFORM seam (§4.3) | NR2 R3 |
| Keyframes | 3 | 1, all snapshot memory allocated at startup | NR2 G |
| N0 order | N0a-d | **N0d now; N0c and the stall's root cause before N0a passes; CTM out** (§10) | NR2 R7 |
| Input-delay hybrid knob | NR2 C proposed one | **not proposed**: the user ruled out added local delay | the user |
| Steam Deck / Linux handhelds | a minimum-spec question | **out of scope** until the Vulkan / DX12 renderer | the user's answer 2 |
| Server tick | 60 Hz | 60 Hz, like the game's logic loop (unchanged, confirmed) | the user's answer 1 |

### 1.1 NR2's required changes and recommendations, item by item

| # | NR2 asked | v3 |
|---|---|---|
| R1 | measured costs; high-water copies as the simple form; deltas in N0a | **done**: §4.2 uses this round's measurements (high-water 0.82 ms copy / 0.80-0.96 ms restore; journal 0.65 ms/tick; cold first tick 0.37 ms; real-time re-sim 0.24 ms/tick); deltas are part of N0a |
| R2 | root-cause the dropped frame; a rendered identity test; how arena presentation state is excluded | **root cause found (ST1, §4.3.1)**: the re-simulation skips three frame-paced inputs of the world streamer (the vblank counter, the render's stream-focus step, the frame counter); fixed in the probe, the sync test runs 2,300 continuous restores with no dropped frame [M]. The rendered identity test is in N0a (§10). Presentation state: §4.3 |
| R3 | sound reconciliation | **done** (design): §4.3; the sync test runs with `SSX3_AUDIO=wav` |
| R4 | the local rider uses the quantised sample | **done**: §4.1 |
| R5 | adaptive lead | **done**: §4.1 |
| R6 | coverage: 2 humans, bumps and punches, the finish, the boot path | **done** (as N0 checks, §10); this round adds a new hazard to the list: host renderer objects live in the game heap (§4.3) |
| R7 | re-order N0; name the clock mode | **done**: §10; clients run in real time with time dilation through the vblank period (§4.1) |
| A | per-rider `AIrand` streams online | **accepted** (§4.4) |
| B | drop early forwarding | **accepted** |
| C | a capped prediction window; a 0-2 tick delay knob | window **accepted** (15 ticks); the delay knob **rejected** (the user's rule) |
| D | whitelist input maps, validate domains | **accepted** (§5) |
| E | size whole-course residency | **replaced**: no whole-course residency; deterministic residency sized from measurement (§6.1) |
| F | keep a Windows-exe server open | **kept open** (§4.6.4), not v1 |
| G | one keyframe, startup allocation | **accepted** |

---

## 2. Measured facts

| Fact | Value | Source |
|---|---|---|
| Tick | fixed 60 per vblank-paced second (59.94 Hz), no variable dt | [V] FRAMERATE.md §1-2 |
| Cross-platform determinism | Linux and Windows exes: identical tick logs, 3,000 race ticks, 6 riders, same CPU | [M] NP1, NR1 |
| Real time vs lockstep | identical, with and without rollbacks, at 1× and 4× clock | [M] NR2 |
| Simulation step alone (`cGame::update`, no render) | 0.17 ms per tick; 0.37 ms for the first tick after a restore; 0.24 ms in real time (colder caches) | [M] NP2, NR2 |
| Live state | arena data contiguous up to 0x022A3000 (18.6 MB) + 753 KB game `.data`/`.bss` | [M] NR2, NP3 |
| High-water copy (20.4 MB incl. a 1 MB pad) | copy 0.82-0.85 ms, restore 0.80-0.96 ms (Linux and Windows) | [M] NP3 |
| Pages written per tick | 206.5 average, max 352 (soft-dirty, after dropping written-but-unchanged pages) | [M] NP3, 2,300 ticks |
| Soft-dirty journal (Linux) | 0.645 ms per tick: pagemap read 0.08, journal copy 0.26, `clear_refs` 0.31 | [M] NP3 |
| Journal rollback identity | 229 rollbacks of 8 ticks restored from the journal: tick log identical to the reference for 3,000 ticks; `AIrand`, `GMrand` and all 6 riders' hashes identical every tick | [M] NP3 |
| Mirror writes | 0 pages written only through the uncached mirrors (+0x20000000 / +0x30000000) on this route | [M] NP3 |
| The presentation stall | continuous 1-tick rollbacks (journal restores): frame ends stop at race tick 2541, as NP2 found with full copies | [M] NP3 |
| Its cause | rollbacks freeze the world streamer: hull page 29 (requested at race tick 1124) never finishes loading; at race tick 2541 the camera comes within 20,000 units of it and `cGame::render` skips the frame (stream pause). Fixed by replaying the vblank counter, the frame counter and the render's stream-focus step in the re-simulation: no dropped frame, riders identical (§4.3.1) | [M] ST1 |
| Offline frame pacing (Windows D3D11, hidden, vsync 0, uncapped, the s0c race) | 580 and 712 pictures/s in two runs; picture gaps p50 1.0-1.3 ms, p99 5.8-6.4, p99.9 7.5-7.8; ~57-60 gaps over 4 ms a second (one per tick) | [M] NP3 |
| Rollback work in one block (8-tick rollback on **every** tick, high-water copies, ~3.1 ms a tick) | 490 pictures/s; p99 9.5 ms, p99.9 11.3, max 12.6; **the race identical to offline** (real time, D3D11, exact restores incl. `.data`; one frame-end line missing at the first rollback) | [M] NP3 |
| The same work with pictures between re-sim ticks and copy chunks | 565 pictures/s; p99 5.0 ms, p99.9 6.4 (better than offline), but the tick grew to 12 ms (pictures inside it), so the race fell behind real time (§4.2.2) | [M] NP3 |
| Host renderer objects in the game heap | `cPCGridMesh` is deleted by `cGarbageMan_Update` through `HostDelete` → `operator_delete` → the game's `cDynamicMemMan` (dlmalloc in the arena): a crash in `dlfree` after rollbacks that restored the arena but not `.data` | [M] NP3 crash backtrace |
| World residency during a race | the section set is fixed: 5 of 49 sections loaded and active, 49 of 53 128 KB pool blocks + 1 of 2 16 KB (6.3 MB) for all 12,000 ticks; **hull pages** stream: 7-9 of 159 active around the one focus | [M] NP3 |
| What the simulation reads from the stream | only the sections' global pages (terrain, collision, instances, rails, AI paths, scripts, avalanches, ...: 74 MB on the mountain, 4.6-6.3 MB per race); the 110 streamed hull pages hold only `Image` and `LightPage` (79 MB). Freezing the focus, or making the whole course resident from race tick 1, leaves riders and `AIrand` identical on all 5 courses; pre-race residency changed course 1's race from tick 999 | [M] N0C (`RESIDENCY.md`) |
| Static audit | no approximate or fused instructions in game code; libm comes from glibc (Linux) and the UCRT + mingw-w64 (Windows); the simulation calls `expf`/`logf` (input-map VM) | [M] NP3 (§4.7.1) |
| Human input recordings | none on any disc (`PLAYBACK.BIG` empty) | [M] NP2 |
| Input sample | 100 bytes raw, 4-28 bytes compressed (`cInputSync`) | [V] |

**How NP3 measured** (`np3/`, scratch; the probe is NP2's, rebuilt):
- **Linux, headless** (`run_np2.py`, null graphics and audio, lockstep, the classic Snow Jam route, 1 human + 5 AI):
  mode 3 keeps a soft-dirty page journal (each tick: read `/proc/self/pagemap` for the arena, its two mirrors and
  the game data; journal the old contents of changed pages; `clear_refs`), and rolls back 8 ticks every 10 from the
  journal, comparing the result with the straight state. Mode 4 keeps a ring of high-water copies and rolls back 8
  ticks on every tick. A world line every 30 ticks logs sections, pool blocks and hull pages.
- **Windows, D3D11** (`run_win.py`, the test PC through WSL interop, hidden window, `fps = uncapped`, `vsync = 0`):
  the same route in real time with `SSX3_PACE_TRACE`; pictures counted over 18 s of racing (race ticks ~800-1,850).
  Mode 4 with the game data ranges from the Windows link map (`wranges.txt`), in one block or spread.

---

## 3. How the original online works (unchanged, condensed)

- **Deterministic input lockstep between two PS2s** [V]: each peer sends only pad samples (`cInputSync`), the
  simulation step waits for every pad (`gameload.cpp:1606`), the host sends `AIRandSeed[6]` and a 0xC44-byte race
  blob, and every 60 AI ticks a checksum detects a desync without recovery.
- **Two humans** in `cAI::Players[2]`; the remote `cPlayer` is fed by the network (`createremoteinput`). Both machines
  simulate all 6 riders.
- **Keep:** the remote-rider representation, `cInputSync`'s compression, `cGameComm` as the seam its ~83 readers use,
  the seed and the race blob as the race descriptor. **Replace:** DirtySock, LobbyMan, BuddyMan, VoIP, DNAS,
  `cCommSystem`, the FE online screens. The 2-player assumptions (`Players[2]`, `cGameComm`'s `[2]` arrays, ~50
  `bIsHost` sites, the 2-viewer `cWorldView`) are tabled in NR1 §3.2. SSX On Tour extended `cGameComm` to 4 players
  with disable / rejoin (`gamecomm.h:19-21`).

---

## 4. Netcode v3: rollback on a server-paced input timeline

### 4.1 The protocol

- **One timeline, owned by the server,** which runs the race at 60 Hz in real time and never stalls. At tick T's
  deadline it fixes input frame T (each player's input if it arrived, otherwise their last one; an absent player's
  from the bot, §4.6), simulates T, and broadcasts frame T redundantly. Every 30 ticks it adds its state hash.
- **Clients run ahead** of the server by their one-way latency plus a **lead margin = the p99 of their inputs'
  arrival jitter + 1 tick** (NR2 R5), measured by the server and reported in every frame packet. The client keeps the
  margin by nudging its tick rate by up to ±2% (time dilation): online clients run in **real time** (not lockstep),
  the vblank period stretched or shrunk (R7). A larger lead costs only remote-prediction depth, never local delay.
- **Prediction is capped** at 15 ticks (250 ms) beyond the newest confirmed frame (NR2 C). Past it the client slows
  its clock (dilation down to -10%) instead of predicting further; a slow or lagging machine cannot spiral.
- **Each client, every simulation tick:**
  1. samples the pad, **quantises it exactly as `cInputSync` sends it, and decodes it back** (R4); the decoded sample
     is both what it sends (stamped with the tick) and what its own rider uses, so the local rider never mispredicts
     against the server's copy;
  2. uses, for every other rider, the server's frame if it has it, else that rider's last known input;
  3. saves the tick's journal entry (§4.2.3).
- **When frames arrive** (at most once per simulation tick, at its top: never per rendered picture):
  - every confirmed input that matches the prediction just confirms the tick: **no rollback, no work**;
  - at the **first tick m whose confirmed input differs**, the client restores the state of m from the journal,
    re-simulates m..now with the confirmed inputs (and the usual predictions beyond them), and carries on. §4.5
    smooths the visible change.
- **A lost press edge** (a button pressed and released between two of the client's late samples) is carried into the
  next open tick (R5), so a late packet never eats a jump.
- **No early forwarding** of other players' inputs (NR2 B): only closed frames are sent.
- **AI riders** (when fewer than 6 humans) are simulated by everyone, each on its own random stream online (§4.4).
- **Bandwidth:** up ~3-8 KB/s, down ~6-18 KB/s per client with redundancy [A].

### 4.2 Performance: the frame rate stays near offline

#### 4.2.1 The target (proposed, measurable)

Measured on the same route offline and online, with the same settings (`fps = uncapped`, `vsync = 0`), over a whole
race, by `SSX3_PACE_TRACE` (gaps between presented pictures) and the overlay:

| Metric | Main PC (Ryzen 9 9950X3D, RTX 5080) | Second PC (Ryzen 5 3600, GTX 1660) |
|---|---|---|
| Average fps online / offline | ≥ 0.90 | ≥ 0.85 |
| p99 picture gap online | ≤ offline p99 + 1.0 ms | ≤ offline p99 + 2.0 ms |
| p99.9 picture gap online | ≤ offline p99.9 + 2.0 ms | ≤ offline p99.9 + 4.0 ms |
| Ticks whose simulation work (incl. rollback) misses the vblank | 0 per race | < 1 per minute |
| Conditions | 5 remote humans (bots), 100 ms RTT, 2% loss, the N0d misprediction rate | same |

- The server tick stays 60 Hz (the user's answer 1). Server target: p99 tick time ≤ 4 ms and zero missed deadlines
  per race on the chosen VPS class (§5).
- The second PC is the mid-range yardstick; it is measured offline first (its baseline), then online.

#### 4.2.2 Where a picture's time goes today, offline

The uncapped renderer draws pictures on the main thread (EE thread 1) only while main waits for the next tick
(FRAMERATE.md §4). The tick itself (update + the game's render traversal) is a stretch with no picture.

Measured [M NP3] (Windows D3D11, the test PC, hidden, vsync 0, uncapped, 18 s of the s0c race; the rollback rows
are the worst case: an 8-tick rollback on **every** tick with high-water copies, ~3.1 ms of work per tick):

| Run | Pictures/s | Gap p50 | p90 | p99 | p99.9 | max | Gaps > 4 ms per s |
|---|---|---|---|---|---|---|---|
| Offline (two runs) | 580 / 712 | 1.33 / 1.00 | 4.35 / 2.34 | 6.43 / 5.79 | 7.77 / 7.49 | 11.0 / 68.5 | 59.7 / 56.8 |
| Rollback work in one block | 490 | 1.16 | 7.33 | 9.52 | 11.29 | 12.6 | 59.9 |
| Same work, pictures in between | 565 | 1.52 | 2.79 | 5.03 | 6.41 | 18.7 | 17.2 |

Run-to-run variance is large (the two offline runs differ by 20% in average fps), so N0's comparisons use several
runs per case.

- **Offline already has a gap per tick:** about 60 gaps over 4 ms a second, one per tick, the length of the tick on
  main (2-4 ms). That is the offline p99 today.
- **Rollback work in one block** adds its length to that gap: an 8-tick rollback on every tick with high-water copies
  (~3.1 ms) raises p99 by about the same amount (+3.1 ms), and the average fps drops to 0.69-0.84× of the two
  offline runs.
- **Spreading the work** (a picture between re-sim ticks and between copy chunks, at most one per 1.5 ms) keeps the
  gaps near offline at the cost of a longer tick. The probe drew a picture whenever one was due and 1.5 ms had passed. Each
  picture costs ~1 ms, so the tick's wall time grew from 3 ms to 12 ms on average (39 ms at most). The race then fell
  behind real time, and the test's pad script (indexed by vblank) landed on other ticks from race tick 1,305. That is most
  likely a probe artefact, not a determinism failure: the block run, with the same restores, stayed identical [A]. The product
  rule: inside the work, a picture is drawn only if the tick's remaining work plus the picture still ends before the
  next vblank, with a margin. The render thread (§4.2.5) removes the trade altogether.

#### 4.2.3 Snapshots: a page journal, not copies

- **The simple form (first step):** copy the live data up to the arena's high-water mark plus the game's `.data` /
  `.bss` (20.4 MB): 0.82 ms per copy, 0.80-0.96 ms per restore [M]. The arena is filled bottom-up, so the mark is the
  game heap's top (the probe scanned for it; the real code asks `cDynamicMemMan`). It scales with residency, so it is
  only the stepping stone.
- **The real form: a per-tick page journal.** At each tick boundary, find the pages written during the last tick,
  keep their *old* contents (from a shadow copy) in that tick's journal entry, and update the shadow. Restoring to
  tick m applies the entries now..m+1 in reverse, **each page once** (the union: ~270 pages for 8 ticks [M NP2]).
  - Measured on Linux with soft-dirty bits: **0.645 ms per tick**, of which `clear_refs` (a walk of the whole
    process's page tables) is 0.31 ms and the journal copies 0.26 ms; 206 pages per tick [M].
  - The restore as probed applied every entry (1,602 page copies, 1.14 ms); applying each page once cuts it to ~0.1
    ms plus one `clear_refs` [A from the page counts].
  - Identity: 229 journal rollbacks reproduced the reference race exactly [M].
  - **Windows** (the clients): `GetWriteWatch(WRITE_WATCH_FLAG_RESET)` on a `MEM_WRITE_WATCH` region. The arena is
    an image section today (it holds its fixed address that way, mem.c), so it moves to a `VirtualAlloc` at the same
    address made before anything else can take it (a hole left in the image's reservation). The game's 753 KB of
    `.data` / `.bss` stay in the image: copy them whole per tick (~0.04 ms) or compare them. Measured with a standalone benchmark on the test PC [M NP3]: `GetWriteWatch` with reset over
    20 MB with ~206 written pages takes **0.021 ms** (15× cheaper than Linux's `clear_refs`); the journal copies add
    ~0.26 ms [A, from Linux]. Write-protect plus a vectored exception handler costs 7-8 µs per fault (1.5 ms a tick):
    rejected.
  - Linux (the server never rolls back; Linux clients are for development): soft-dirty as measured, or
    `userfaultfd` write-protect to avoid the whole-process walk.
- **Ticks re-simulated during a rollback also take points** (a later misprediction can reach back into them). So a
  rollback costs restore + D × (update + render + point). The model's estimate was ≈ 0.2 + 8 × (0.24 + 0.28) ≈ 4.4 ms
  [A]; it left out the re-simulated frame's render, which identity needs (ROLLBACK.md §10), and assumed a journal.
  **Measured** (main PC, -O0, the sync test at D = 8, ms; ROLLBACK.md §11) [M N0A4]:

  | | Update | Render (dropped) | Point | Restore | D = 8 |
  |---|---|---|---|---|---|
  | N0A3, full copies and full renders (Linux / Windows) | 0.29 / 0.21 | 1.54 / 1.38 | 1.08 / 0.63 | 1.05 / 0.72 | 24.3 / 18.5 |
  | N0A4, static part split off and lean dropped renders | 0.19 / 0.20 | 0.22 / 0.24 | 0.18 / 0.11 | 0.18 / 0.19 | 4.85 / 4.64 |

  - The points are copies of the pages written in the race (737 of 3,944 arena pages, 2.9 MB), found once per page
    by write protection (one fault a page per race, not a journal's tracking per tick), plus the 0.6 MB of game data.
    Windows' write watch is not needed: the arena is an image section and cannot carry `MEM_WRITE_WATCH`.
  - The dropped render runs the game's render code (presentation state the update reads) and skips the host's
    geometry (skinning, lighting, effects, records).
  - So the per-tick terms are update ≈ 0.2, render ≈ 0.23, point ≈ 0.11-0.18 at -O0: 4.6-4.9 ms at D = 8, about
    0.6 ms a re-simulated tick. The 4.5 ms target needs a little more (a point every second re-simulated frame, or
    -O2: §4.2.6).
- **Memory:** the shadow (20 MB) + journals for the 15-tick window (~15 × 0.85 MB) + 1 keyframe; all allocated at
  startup.

#### 4.2.4 Rollback only on a misprediction, once per tick

- v2's "always roll back" re-simulated D ticks on every confirmation. v3 rolls back only when a confirmed input
  differs from the prediction, to the first such tick. With 5 remote humans that may still be frequent (N0d
  measures it), so the design also shrinks each rollback:
  - per-rider random streams stop one rider's misprediction from shifting the others' draws (§4.4);
  - the journal makes the restore cost proportional to the pages written, not to residency;
  - re-simulated ticks cost about 0.6 ms each at -O0, render and point included [M N0A4, §4.2.3]; -O2 is the
    multiplier (§4.2.6).
- Frames are applied at the top of a simulation tick, never per rendered picture, so the rollback rate is bounded
  by 60 a second whatever the frame rate.

#### 4.2.5 Rendering never waits for the simulation: the render thread

- **Step 1 (S):** pictures between re-sim ticks and copy chunks, from the pacer's own copies (§4.2.2). The probe did
  this with `sHostPresenter::present` from inside the rollback.
- **Step 2 (M), the structural fix:** move picture drawing to its own host thread. The pacer already copies each
  tick's frame (~1.1 MB) and draws from its copies (FRAMERATE.md §4), so a render thread can keep drawing interpolated
  pictures while the main thread runs the tick, the rollback, or a load. It also removes today's offline gap per tick
  (§4.2.2): offline p99 improves too.
  - Preconditions: the pacer's kept frames must not point at memory the tick may free (the frame arenas already
    rotate in threes; the model / character / terrain caches retire entries two frames late); texture uploads from
    the EE threads go through the back end's existing lock or a queue; the SDL event pump stays on the window's
    thread.
  - **Host renderer objects must leave the game heap** (both steps need it): today `cPCGridMesh` and friends are
    allocated with the game's `operator new` and freed by the game's `cGarbageMan` [M backtrace]. A restore reverts
    the game heap under them. They move to the host heap with a host-side deferred-delete queue (presentation state,
    outside the rollback set).
- **Step 2 done (round R1, 2026-12-05; docs/port/RENDERTHREAD.md):** setting `render_thread` (default 1). With a
  rollback on every tick (`SSX3_SYNCTEST=8`, real time, uncapped) on Windows D3D11: 0.94x (run 2) to 1.00x (run 1) of
  offline fps with p99 +0.04 to +0.95 ms, where `render_thread = 0` gave 0.64-0.88x and p99 +2 to +23 ms; K = 4:
  0.99-1.05x. Linux software: K = 8 0.93-1.01x, p99 +0.05 ms. The online loopback race (lat 100, hidden, scripted):
  the client 889-965 fps against 741-804 off in the race, p99 2.4-2.9 ms against 5.5-5.9, gaps over 25 ms in the whole run 1-2 against 21-29, main waiting for the render thread once in ~16,000 ticks. Offline p99 itself fell from 9-11 ms to 2.5-4.8 ms (the per-tick gap of §4.2.2 is gone); what is left
  is a picture's own cost (1.6 ms p50 of CPU at -O0: §4.2.6).
- The simulation itself stays on the EE threads (one at a time, the baton). It is not split across cores: one
  re-simulated tick is about 0.6 ms with its dropped render and point (§4.2.3), so parallelism inside the tick is
  not needed.

#### 4.2.6 -O2

- **Built and identical** (rounds O2A, O2B; docs/port/O2.md): `host_build.py --opt 2` builds every game, host/ and
  pc/ unit at -O2 with one pinned LLVM for both targets (llvm-mingw's clang 23: Windows, and the Linux i386 host and
  server), the float flags unchanged (`-msse2 -mfpmath=sse -ffp-contract=off`, no fast-math) and the safety flags
  decompiled code needs (`-fno-strict-aliasing -fwrapv -fno-delete-null-pointer-checks`). The UB classes found are
  closed by IR passes (O2.md section 2: writes to const objects, over-aligned views, replaced / seam functions) and
  three host-only source fixes.
- **Coverage** [M O2.md §8.1]: -O0 and -O2 give the same state hash at every tick on every route the online work runs
  (the 5 Race tracks, the finish, the 4 freestyle events, 2 humans with contact, Conquer the Mountain free roam), with
  the render thread on, under the sync test with wrong predictions, and in the net session at lat 100 (-O2 server with
  -O0 or -O2 clients: 0 bad hashes; bot, rejoin, spectator). Linux -O2 and Windows -O2 differ only in `rand.bx`, as at
  -O0. full_check.sh builds and checks -O2 on every round.
- **Speed** [M O2.md §5, §8]: the re-simulated tick 2.1x faster on Linux and 2.4x on Windows (0.58 -> 0.27 ms and 0.57
  -> 0.24, points included), the server tick 1.8x (the update 0.52 -> 0.29 ms mean, p99 1.09 -> 0.53, a quiet PC), the
  reconnect fast-forward about 3x. The -O2 build keeps the frame pointers (whole crash backtraces and thread dumps)
  for no measured cost.
- **The default**: -O2 is one flag away in play.sh, the test bundle and the server build (`--opt 2` / `SSX3_OPT=2`);
  the default stays -O0 until the user decides (O2.md section 8.7). -O2 is not required to meet §4.2.1 on the main PC
  if the journal and spreading hold; the second PC decides.

### 4.3 State outside the snapshot, and how each piece is handled

| State | Where | Handling | Evidence |
|---|---|---|---|
| EE threads, kernel tables, the virtual clock | host | outside; rollback only at a tick boundary with the other EE threads blocked | [M] 2,500+ rollbacks |
| Pad cache | arena | excluded (split out of the journal's page records); the re-sim feeds `InputPads` from the timeline | [M] |
| Input timeline, frames, journals, the net session | host heap | outside by construction | design |
| Interrupt timers (`TIMER_ticks`, `cAppMan` `TimerTick` / `FracTick`, ...) | `.data` / arena | **not harmless** (ST1): a restore moves `TimerTick` back and the re-simulation does not advance it, so it lags the vblanks by the depth of every rollback. Kept live across a restore; the re-simulation sets `TimerTick` per tick from the timeline (§4.3.1) | [M] ST1 |
| Frame-paced render steps: the stream-focus step of `cGame::render`, the frame counter (`getCurrentFrameCount`), `cGarbageMan`'s four cans | arena / `.data` | run (or replayed) once per re-simulated tick, as the drawn frame ran them (§4.3.1) | [M] ST1 |
| **Streaming**: hull pages (textures, light maps), the page table and stream manager in `cWorldCache`, the loader thread | arena (a presentation pool after H1) + host | **outside**: presentation, per client; the page data and `cHullPage`s move to a presentation pool, the page table, `cStreamMan` and the type 9 / 10 tags are excluded, the re-simulation skips the page work (RESIDENCY.md §4.3, H1-H3). Sections never change in a race | [M] N0C |
| **Host renderer objects in the game heap** (`cPCGridMesh`, ...) | arena (game heap) | **move to the host heap** with a host deferred-delete queue (§4.2.5) | [M] NP3 crash |
| Render outputs inside arena objects (skin matrices, sway matrices, "rendered" flags, the frame counter) | arena / `.data` | presentation, rewritten every drawn tick. With misprediction-only rollback they are restored rarely; a restore re-renders them on the next drawn tick. The rendered identity test (N0a) checks that nothing visible depends on their restored values | [M] 34-51 KB residual per rollback |
| Interpolation's previous poses (FRAMERATE F1) | host (pacer) | outside; after a rollback the pacer's tick B is the last *drawn* tick; the next drawn tick is interpolated from it, and the visual offset (§4.5) covers the jump | design |
| Camera, particles, `BXrand` | arena / `.data` | inside, re-simulated. `BXrand` excluded from the restore (cosmetic: riders identical for ~2,000 ticks after it diverged [M]) so re-simulation does not re-roll visible randomness | [M] NP2, NR2 |
| **Sound** (NR2 R3) | arena handles + host | **reconciliation at the SNDPLATFORM seam**: every request is keyed by (tick, emitter, sound id); during re-simulation requests are recorded, not played; after the re-sim, requests the visible pass already played are matched and kept, predicted sounds that vanished are stopped (with a short fade), new ones start late by their offset; queries (is-playing, handles) return the same values whether muted or not. The sync test runs with `SSX3_AUDIO=wav` | design; [V] stateful script / NIS sound paths |
| Rumble | host pad | ignored during re-simulation | design |
| `pc/` features, the host log | host | outside; simulation-changing features forced classic online | design |
| `cGameComm` counters fed by the net session | arena | written by the session only; excluded | design |

**The rollback set** = the arena up to its high-water mark + the game's `.data` / `.bss`, minus the exclusions above,
maintained in `pc/net/`. The sync-test mode (every tick: roll back k ticks, re-simulate, compare) is GGPO's SyncTest;
the probes are its prototype.

#### 4.3.1 The frame-end stall after restores: root cause and fix (round ST1)

**Cause** [M ST1, Snow Jam lockstep, the NR2 recording]. The world streamer is clocked and steered by three things that
happen per *drawn frame*, outside `cGame::update`, and the re-simulation (update only) does not reproduce them:
1. **The vblank counter** `cAppMan::TimerTick` (arena). `cStreamMan::update` throttles hull-page streaming with it
   (`m_fTicksLeft -= TimerTick - m_iLastTimerTick`: one stream chunk per 7.68 ticks on this route). A restore moves it back
   and no vblank arrives during the re-simulation, so after k rollbacks of depth d it lags the vblanks by k x d
   (1,920 at race tick 2541 in the 30-tick run); with continuous restores it is frozen, and so is the throttle.
2. **The stream focus.** Only `cGame::render` moves the foci to the cameras (`IsReady_22B008`:
   `cGameViewMan::updateStreamFocus` -> `cWorldView::setFocus`, then `getFocus` -> `refreshStreamFocus` ->
   `touchPage`). The re-simulation never renders, so the snapshot chain keeps the focus where the last drawn frame
   before the window left it, and page requests made from drawn frames inside the window are thrown away.
3. **The frame counter** (`getCurrentFrameCount`, advanced by `DrawFrame`; restored, not advanced): it times the
   purge of inactive hull pages (5 frames) and other deferred deletes (board wake 3 frames, FE async files, light
   clock). `cGarbageMan`'s four cans rotate per drawn frame too.

So every rollback whose window covers a page load discards that load's progress. On the route, hull page 29 is
requested at AI tick 1304 (race 1124) and takes 144 ticks offline (78 hull chunks); with 30-tick rollbacks it restarts
after every rollback and never completes, and with 1-tick rollbacks it is never even requested. The focus's safe
radius (distance to the nearest unloaded page) then shrinks as the camera approaches it, from AI tick 1448 on; at race
tick 2541 it falls below 2/3 of the view distance (19,993 < 20,000), `cCamera::updateStreamFocus` clears
`bStreamIsReady`, `cGame::render` returns before drawing (`StreamFocusRender` false, `IsStreamPaused` set) and no frame
ends. The next update takes the stream-pause path (bandwidth unthrottled, no simulation step), loads the page from the
buffered chunks at once, and drawing resumes, until the next restore puts the page back. Hence one dropped frame per
rollback with sparse rollbacks, and no frame at all with continuous ones; the history dependence is whether a rollback
period covered the page's load (race 1124-1268), not the restore count. Runs started after the load never stall
until the next request (AI tick 3085). Not streaming I/O: the bytes were in the stream buffer all along.

**Fix (spec for N0a's `pc/net/rollback`).** The re-simulation replays a frame's frame-paced steps, from the timeline:
1. Record per tick, at the update entry: `TimerTick`, the frame counter, `cGarbageMan_mCurCan`.
2. Restore: `TimerTick` and `FracTick` stay live (saved before the restore, put back after); they belong to the
   interrupt, like the pad cache.
3. For each re-simulated tick t: `cAppMan::Tick`++ (as the main loop does), `TimerTick` = rec[t], the frame counter
   = rec[t]; run `cGame::update`; add any vblank delivered inside the update to the live `TimerTick` (real time: the
   host kernel delivers interrupts at kernel calls). Then, if a render followed tick t when it was first run (the
   frame counter advanced, or the render paused on the stream; catch-up frames run 2+ updates per render), run the
   render's stream step without drawing (`updateStreamFocus`, then `IsReady_22B008`'s `IsStreamPaused` /
   `m_bFlushStreamer` logic), and `cGarbageMan_Update` when rec[t+1]'s can differs.
4. After the re-simulation: `TimerTick` = the live value, the frame counter = rec[now].
5. Re-simulate frames, not ticks: a recorded stream-pause frame (an update that did not advance the tick) is
   repeated, and the re-simulation checks that it ends on the target tick. **All of 1-5 or none:** the stream step
   without the timer replay is worse than nothing (the re-simulation pauses on a stale stream, its updates stop
   advancing, and the riders diverge [M]).

With §6.1 (N0C: hull pages are presentation only, H1-H3) the streamer leaves the rollback set and items 2-3's stream
part fall away; the timer and frame-counter replay stay (the light clock, deferred deletes, the network clocks).

**Evidence** [M ST1, scratch `st1/`]. Lockstep, rollbacks from AI tick 780 to 3080, 3,000 race ticks:

| Run | Frame ends missing | Riders, `AIrand`, `GMrand` | Stream + focus state vs offline, every tick | Bytes differing after a re-sim (avg) |
|---|---|---|---|---|
| depth 30 every 30, as before | 13 (2541, 2551, 2581, ...) | identical | differs from AI 1304 | 443 KB |
| depth 30, timer replay only | 13 | identical | differs (page 29 still restarts) | — |
| depth 30, the fix | **0** | identical | **identical** | 42 KB |
| depth 1 every tick, as before | 361 (race 2541-2901: livelock) | identical | differs | — |
| depth 1, the render's stream step without the timer replay | 1 | **diverge from AI tick 2763** | differs | — |
| depth 1 every tick, the fix | **0** | identical | **identical** | 29 KB (32 KB without the can replay) |

Real time (`SSX3_LOCKSTEP=0`): 30-tick rollbacks as before drop 26 frames on the stream pause; with the fix, depth 1
and depth 8 have **no** stream-pause frame and identical riders. Their remaining skipped tick-log lines (96 run
alone, up to 489 beside other runs) are catch-up frames (2 updates per picture) from the probe's ~11 ms of full copies
and byte compares per tick, the cost §4.2.3's journal removes.
`BXrand` differs from AI tick ~1140 in all rollback runs, fixed or not (render-side draws, already excluded, §4.3).

### 4.4 How often rollbacks happen; per-rider random streams

- **No human recordings exist** (§2). Model [A]: buttons change a few times a second; analog sticks at 8 bits change
  on most ticks while steering; with 5 remote humans, some input changes in almost every tick. **N0d measures it**
  (a per-tick pad recorder; a tester plays 3-5 races; change rates at 8/7/6 bits with hysteresis). Levers: 6-7 bit
  sticks with a hysteresis band; 30 Hz stick sampling as in 2003 (`numsamples = 2`).
- **Per-rider `AIrand` streams online (NR2 A, accepted).** One extra draw shifted the AI riders 46-844 ticks later
  and the human's state in 2 of 3 trials [M NR2]. Online, `AIrand()` (a host override) draws from stream k while
  rider k is updated (set by the `cAI` update loop) and from a shared stream otherwise; seeds = f(race seed, slot).
  Host-only, online-only; the classic gate is unaffected. `syncCheckSum`'s draw then matters to no one (online never
  meets the 2003 game).

### 4.5 Corrections, smoothing and contacts

- **Other riders:** after a rollback, each one's corrected pose is drawn with a visual offset (old drawn pose minus new
  simulated pose) that decays over ~100-150 ms; riders move ~35 units per tick at race speed [M], so an 8-tick
  steering misprediction is a short slide. A remote trick still starts about one RTT into its animation (visible,
  acceptable). **Under input spam** (carves, spin taps) a correction comes every few ticks. The air's spin lives in
  the bones, not in mMatrix, so N1D's root offset never sees a spin correction (PLAYTEST.md (private notes) 41). Round SM's spring
  offsets on the hips plus a pose blend measured well in world space per tick at 60 fps, but the user's 0.2.0 test
  (spectating at ~1,000 fps over the alpha server) looked worse than N1D: the camera shook and the body slid against
  it (PLAYTEST.md (private notes) 42). Reverted in 0.2.1 (fork 6c14bb23); N1D's smoothing is current. Any replacement is measured on
  screen, picture by picture, relative to the camera, at the play-test frame rate (tools/online/view_test.py, PLAYTEST.md (private notes)
  43).
- **Chosen in round SR (PLAYTEST.md (private notes) 43.5):** (C) a client whose rider has finished runs confirmed ticks only, a round
  trip and 3 ticks behind the server, after slowing down (at most 10%) to get there: a spectator's view is the
  server's run, never corrected (rider and camera jitter -54% to -75% against N1D, within noise of the truth); (E) the
  prediction releases a button whose press outlasts the slot's previous press of it, so a one-tick tap is predicted
  released (spin-tap rollbacks -40% to -46%, the spinning rider's jitter -54% / -68%). N1D stays the smoothing.
  Dropped: SM's pose blend on N1D's root (no frame beats N1D on every pattern), and one offset for body and camera
  (not needed: N1D moves both by the same d; SM's split was the hips' lever arm).
- **Your own rider** never mispredicts its inputs (R4); it can still move through a contact. Small corrections are
  smoothed, a knock-down that did or did not happen is applied at once.
- **Contacts** are exact once confirmed. Under prediction a predicted hit can be undone, an unpredicted one appears
  ~RTT late. Knobs for N1's play test: the knock-down reaction delayed a few ticks on the visible pass; remote riders
  near you drawn a few ticks behind.

### 4.6 Disconnects, the automatic rider, reconnection, desyncs

#### 4.6.1 Who drives a dropped rider

- **The game's computer-rider control cannot simply take over a human's rider** [V]. Riders take their controls from
  `cRiderHandler::getControlCmd` (virtual). `cComputer` overrides it with the AI's decisions over its
  `cComputerState` (cruise logic, paths; `computer.h`), while `cPlayer` derives it from its `cInput`. A `cPlayer` has
  no `cComputerState`; giving it one is a new object grafted into a class with a virtual base (L), and it would have to
  be switched on every machine at the same tick.
- **So the server drives it with inputs:** from the first open tick after a drop is detected (no packets for 500 ms),
  the server fills that player's input from a **server-side input bot**. The bot reads the server's own simulation
  (the rider's position, heading, speed and the race's AI path ahead) and produces pad samples: stick toward the
  line, tuck on straights, jump at the path's jump markers, no tricks at first.
  - Evidence it works at the input level: the debug autopilot (`SSX3_AUTO`, scratch only, MODES.md) drove human
    riders through whole Snow Jam races and events from the pad [M earlier rounds].
  - **No determinism is needed:** the bot runs only on the server; its output is ordinary input frames, so clients,
    replays and the input log see inputs like any other.
  - Frames carry a per-slot "automatic" flag for the HUD (the name tag shows "AUTO").
  - DNF only if the player has not returned when the race ends, or after a long absence (the user's call, §12).
- The fallback "spectate on rejoin" is not needed: the bot is feasible with existing evidence. It remains the path
  for a client that desyncs twice in one race (§4.6.3).

#### 4.6.2 Reconnection and the handover

1. The client reconnects within the race (the same connect token, or a resume token from the first connect).
2. **Catch-up.** It loads the race from the descriptor and **fast-forwards** the server's input log, bot inputs
   included, at the re-simulation speed: 0.17-0.24 ms per tick, so a 3-minute race takes **1.8-2.6 s** on the main
   PC [M]; the second PC is measured in N0b. If its process survived (a network drop, not a crash), it starts from
   its own newest confirmed journal state instead, and the catch-up is a few hundred ms. Frames that arrive meanwhile
   are appended; the catch-up runs at full speed until the client is ahead of the server by its lead margin.
3. **Handover.** The client reports "caught up at tick t". The server answers with **T_r = its current tick + the
   client's lead + 30 ticks** and the event "slot k: player from T_r" in the frames. The server uses the bot's input up
   to T_r - 1 and the player's from T_r. The client shows its rider as remote (bot-driven, from the frames) until
   T_r, with a "Get ready 3-2-1" overlay, then predicts it from its own input. Nothing changes in the simulation: only
   the source of slot k's input.
4. The fallback of the fallback: if the client cannot catch up (too slow, repeated loss), it spectates the race.

#### 4.6.3 Desyncs

- A hash mismatch (expected rate: zero; each is a bug report) takes the same path: the client stops sending inputs
  for that race, the server's bot drives its rider, and the client resyncs: first from its keyframe (one, hash-
  verified, every 2 s), else by the full fast-forward of §4.6.2, then the handover.
- It reports the first divergent tick and the field-hash difference.
- A second desync in the same race is systematic (a CPU, OS or build difference: NR2 §4.3): the client spectates the
  rest of the race with its rider on the bot, and the report goes to the determinism gate's triage.

#### 4.6.4 Join, spectate, replays

- Late join and spectating use the same fast-forward; spectators get frames a few seconds late and need no prediction.
- Replays and dispute checks are the input log (~100 KB for a 3-minute 6-player race [A]).
- State transfer stays out of v1 (byte images cannot cross the Linux and Windows builds [M NR2]). A Windows-exe
  server with the same arena layout would allow a page-delta resync later (NR2 F).

### 4.7 Determinism without a lab: audit, own libm, gate

#### 4.7.1 The static audit (done this round, both binaries)

Disassembly of `play/ssx3_host.exe` (Windows, llvm-mingw clang 23, 02be6bf0) and `play/build/ssx3_host` (Linux,
system clang), every instruction attributed to its function [M]:

| Hazard | Windows exe | Linux exe |
|---|---|---|
| `rcpss` / `rsqrtss` / `rcpps` / `rsqrtps` (approximations that differ between Intel and AMD) | none | none |
| FMA (`vfmadd*` and friends) | none | none |
| x87 transcendentals (`fsin`, `fcos`, `fptan`, `f2xm1`, `fyl2x`, ...) | `fpatan` once, in the CRT's static `atanf` (callers: the FOV code in `pc/` only) | none |
| Other x87 (`fsqrt`, `fprem`, `frndint`, `fldcw`) | in the CRT's `sqrtf`, `fmodf`, `ceilf`, `floorf` (exact operations); `fldcw` in `cPS2GraphicsMan_flipDisplayBuffers` and the pacer (float-to-int truncation) | `fldcw` in the same two places |
| MXCSR writes | `fptrap.c` (exception masks, debug only), the CRT's `__mingw_setfp_sse` | `fptrap.c` |
| Math from the OS | UCRT `api-ms-win-crt-math`: `cos`, `exp`, `exp2f`, `log`, `log2f`, `lrintf`, `powf`, `sin`, `sqrt`, `tan`; static mingw-w64: `atanf`, `ceilf`, `floorf`, `fmodf`, `sqrtf` | glibc `libm.so.6`: `atanf`, `ceilf`, `cos`, `cosf`, `exp2f`, `expf`, `floorf`, `fmodf`, `log`, `log2f`, `logf`, `lrintf`, `sin`, `sinf`, `sqrtf`, `tanf` |

Callers of the transcendental functions (Linux build): the simulation uses `expf` / `logf` in the **input-map VM**
(`cInputExec_execute`, `cInputMapParser_parseUnaryFunc`, `pow_4138`), which every machine runs for every human rider;
`cCTVolume_getBoundaryPointClosestTo` (camera triggers) and `cLoadTimer_update` (load timing) also call them;
`fmodf` only in music (`cSongInstance`); `sinf` / `cosf` / `tanf` / `atanf` / `exp2f` / `log2f` only in host and
`pc/` presentation code. `sqrtf` (43 callers) is correctly rounded on every platform and safe.

So the hazards are not CPU instructions but **libraries**: glibc's `expf` and the UCRT's `exp`-based float path are
different implementations, the UCRT changes with Windows updates and may dispatch on CPU features [S], and glibc
dispatches some functions on CPU features too [S]. Both PCs being AMD (Zen 2 vs Zen 5) does not cover Intel; the
audit does, because no CPU-dependent instruction is left once the libraries are ours.

#### 4.7.2 The fix

- **Our own libm, compiled into both builds:** correctly rounded single-precision functions (the CORE-MATH project's
  binary32 functions are correctly rounded for every input, MIT-licensed [S]; to verify before adopting) for every
  math function the simulation can reach, plus `sqrtf` as the SSE instruction. Correctly rounded results are the same
  on every implementation by definition, so no table of "known good" outputs is needed.
- **CI checks on every build** (a script in `tools/port/`, S):
  - the exe's import table and the ELF's dynamic symbols contain no math functions (only our own);
  - a disassembly scan of game, `host/` and `pc/` simulation objects finds no `rcp*`, `rsqrt*`, FMA or x87
    transcendental instructions;
  - the compile flags of every simulation object are the pinned set.
- **An FP-environment guard:** at the top of each tick, `stmxcsr` is compared with the expected value (round to nearest,
  no FTZ/DAZ) and restored if a driver or library changed it; a change is logged once.

#### 4.7.3 The gate, with the user's two PCs

- **Machines:** the main PC (Ryzen 9 9950X3D, Windows + WSL) and the **second PC** (Ryzen 5 3600 + GTX 1660,
  Windows, on another internet connection, with Claude Code able to join as a Remote Control peer).
- **What crosses between them:** the user copies the build (`play/`) and uses their own ISO on each PC. Test scripts
  and expected results travel as text; only text comes back (hashes, tick logs, timing). No game data goes through
  any service.
- **N0b, the determinism gate:** on both PCs, the same build runs the same scripted race (the s0c route and the
  online path with a loopback session): headless lockstep, real time, and real time with perturbations (stalls,
  injected disc latency, CPU load, other cameras, a different `BXrand` seed). Per-tick field hashes and tick logs are
  compared as text. The Linux server build runs the same races in WSL on the main PC.
- **Performance yardstick:** the second PC measures §4.2.1's offline baseline and online targets (no DLSS on a GTX
  1660).
- **Real-internet tests (N1 onwards):** two homes, two ISPs. A server reachable from both: a cheap VPS (preferred: the
  first rented server is also the third machine for the gate, an Intel or another AMD CPU) or a port forward at one
  end.
- **The M1 MacBook (optional):** a VM running Windows on ARM (its built-in x86 emulation runs 32-bit exes) or Linux
  on ARM with an x86 emulator (FEX, box86) would run our SSE2 code as ARM float operations [A]. Matching hashes there
  would confirm what the audit shows statically: no dependence on x87 or approximate instructions. It proves nothing
  about real Intel or AMD hardware, NaN-payload details or performance. Optional.
- **Community testers** with their own discs widen the CPU / OS coverage after N3 (Intel CPUs, Windows 10 vs 11).

### 4.8 Hash and checksum

- The per-tick hash is a host function over **named numeric fields** (each rider's position, rotation, matrices,
  velocity, slews, motion state, timers, scores; the race clocks; the random streams), never raw bytes (uninitialised
  host stack words in `CollideInfo` [M NP2]).
- Every 30 ticks the server sends its hash; the client compares the hash of the same confirmed tick.

### 4.9 Emergency fallback: lockstep with input delay

The same server and protocol can run a client in delay mode (its own input applied D ticks late, no prediction, no
rollback). The user ruled out added local delay, so it is not offered as a setting; it stays documented only for the
case that rollback cannot be made exact on some event.

---

## 5. The dedicated server

- **The game runs headless already** (the Linux i386 host with null graphics, audio and movies) [M].
- **A server target** (`host_build.py --target server`): null back ends; a control channel to the fleet agent (load
  descriptor X; report ticks, hashes, results, desyncs); a "server mode" boot that skips the FE and loads the race.
- **The server never rolls back.** It simulates each tick once at its deadline, at 60 Hz. It also runs the input bots
  for absent players (§4.6.1). It loads the race's sections only, never a hull page (§6.1).
- **Cost that matters:** p99 tick time and missed deadlines on the target VPS class (N3), not mean CPU. Headless
  whole frame: 1.13 ms per tick at -O0 on the main PC [M]; a shared vCPU may be 2-4× slower [A]. One process per race.
- **Memory:** 35 MB RSS today; no extra residency for 6 riders (the race's sections are already all resident; §6.1).
- **Authority and cheating:** inputs only; inputs validated (24 values, value domains: digital buttons 0/1, analog
  ranges), ticks already closed ignored, inputs more than 1 s ahead rejected (NR2 §4.5); **input maps whitelisted**
  (only the shipped maps or validated remaps in the descriptor: NR2 D); a speed hack does nothing; a lag switch only
  repeats the lagger's last input; a modified client desyncs only itself. Bots and macros remain unsolved by any
  model. A build id (toolchain included) and a simulation-data hash must match at connect.
- **Data:** the server needs the simulation's data from a disc, never distributed (legal side deferred, §12).

---

## 6. Changes to the core game

All follow the layering rule (PORT_LAYER.md): `src/` stays faithful and byte-identical on the PS2; behaviour lives in
`pc/`, through `PC_HOOK` sites or guarded overrides; host-only refactors of core systems are allowed when they help
(the user). Sizes: S < 300 lines, M 300-1,500, L > 1,500 [A].

| # | Change | Where (seam) | Size |
|---|---|---|---|
| 1 | **Net session** (`pc/net/`): UDP, connect tokens, clock sync, adaptive lead and dilation, the capped prediction window, the input timeline, frames, redundancy, hashes, the input log, disconnects and the handover | new code, behind the `cGameComm` overrides | L |
| 2 | **Rollback driver** (`pc/net/rollback`): the rollback set, the page journal (soft-dirty / write-watch), misprediction detection, re-simulation, the keyframe, the sync-test mode | a `PC_HOOK` at the top of `cGame::update` | M |
| 3 | **Arena as a write-watch region on Windows** (a `VirtualAlloc` at the fixed address instead of the image section) | `host/plat/mem.c` | S-M |
| 4 | **Host renderer objects out of the game heap** (host heap + deferred deletes) | `host/gfx` | M |
| 5 | **Presenting during the work, then the render thread** (§4.2.5) | `host/gfx/framepace.cpp`, `host/plat/eekernel.c` | S, then M |
| 6 | **Sound reconciliation** at SNDPLATFORM (§4.3); rumble off in re-sim | host audio, the pad device | M |
| 7 | **Presentation smoothing** (visual offsets) | `pc/`, next to the interpolation | M |
| 8 | **`cGameComm` on the net session** | `seg/seg_156860` overrides | M |
| 9 | **`cInputSync` for 6 pads**, the quantise-decode local path (R4) | `gamestate.cpp` overrides | M |
| 10 | **`Players[6]`** (approved), NR1's two guards | `include/ai/ai.h` dual form | S |
| 11 | **N humans in `InitPlayers`**; the guest camera and the `Players[0]`-means-local audit | `ai.cpp`, `gameload.cpp` overrides | M |
| 12 | **Rider-count policy and slots** (`setGameMode`, the max-AI table, ~50 `bIsHost` sites) | `be/` overrides | M-L |
| 13 | **Race descriptor + load barrier**; server-mode boot | `syncGame` / `syncWait` overrides, `pc/` | M |
| 14 | **Residency** (§6.1): sections fixed behind the load barrier; hull pages a presentation stream (pool, exclusions, re-sim skip, no stream pause online) | `world/`, `main/` host-only forms, `host/plat`, `pc/net` | S-M |
| 15 | **Determinism hardening:** our libm, the CI checks, the MXCSR guard, the field hash, per-rider streams, classic values forced online | host/, pc/, tools/port | M |
| 16 | **The input bot** for absent players (server only) | server mode | M |
| 17 | **HUD for 6 humans:** name tags, ping, AUTO, the 6-player results | `pc/` + FE (UI phase) | S now, M later |
| 18 | **Results** to the backend; the old reporter unused; the old online code never initialised | server mode, FE | S |

### 6.1 Streaming: residency (no whole-course loading) — measured by N0C

The full measurement and specification are in `RESIDENCY.md`. In short [M N0C unless tagged]:

- **Two levels.** Sections (49 on the mountain, 4-5 per race) load with a **global page**, locked while the section
  is loaded; it carries **every type the simulation reads** (patches, collision models, instances, splines, AI
  paths, world scripts, avalanches, NIS anchors, camera triggers, the world painter). The 110 **hull pages** that
  stream around the focus carry **only `Image` and `LightPage`** (textures, light maps), in the shared bank, which
  `addBxStreamDataTest` allocates from the game heap [V].
- **A race's section set never changes** (all 5 courses): its simulation data, 4.6-6.3 MB in the PS2's section
  pool, is resident for the whole race on every machine. Hull pages: 7-10 per course, 318-1,015 KB each; 4-6
  active at once around the camera; 5-8 (3.6-6.6 MB) to follow 6 riders 2 km apart; 5.1-7.9 MB for the whole course.
- **Freeze-the-focus test:** focus frozen at the start, whole course resident, or normal streaming: riders and
  `AIrand` identical for the whole race (Snow Jam with the human riding; all 5 courses with 5 AI riding far from the
  focus). Making the whole course resident from race tick 1 on leaves even course 1 identical. **No rider's
  simulation reads a hull page; residency need not follow the riders.**
- **One dependence, before the race:** extra page loads during course 1's pre-race intro change the race from tick
  999 (with the streamed data moved out of the game heap too). The pre-race phase waits on the stream by design
  (`cGFNextHeatState`, `updatePause_2306B8`).

**The design (replaces v3's per-tick decisions, staged commits and clock holds for races):**
1. **Sections are the unit; the race descriptor decides them** (the game's own event set), loaded before tick 0
   behind the load barrier; constant during the race and in the state hash at tick 0.
2. **The barrier covers the pre-race phase:** a client is ready when its sections, its start-area pages (the
   game's own 20,000-unit test) and the riders are loaded; online, the stream-gated pre-race waits then read
   "ready", so every machine runs the same pre-race updates.
3. **Hull pages are a per-client presentation stream** around the local camera(s): their data and `cHullPage`s come
   from a presentation pool below 64 MB (the 24-bit address tags), not the game heap (H1); the page table,
   `cStreamMan` and the type 9 / 10 tags are excluded from the rollback set and the hash (H2); the re-simulation
   skips the page work (H3); online the stream pause never stops the simulation (H4); no PS2 bandwidth model (H5).
4. **Late pages:** in a race a late page is a missing texture, never a clock hold; before the race a late client
   holds the barrier.
5. **The server** loads the race's sections only: no hull pages, no foci, no extra memory for 6 riders.
6. **Cost per tick:** zero for the simulation; per drawn frame on a client, one stream chunk within a budget.
7. **Free roam** (Conquer the Mountain online, stretch): sections change while riding and carry the simulation
   data, so v3's mechanism (decide from confirmed state at D, stage, commit at D + L, hold the clock if late)
   applies with sections as the unit, and the section pool must hold the union of the riders' sets.

---

## 7. Backend services

*v3: unchanged from v1 and v2. NR1's backend notes (recs. 6, 7, 11, 12, and the privacy policy / terms page before any
public sign-up) and every decision here are deferred to the hub stage (§12).*

**Goal:** the least to run for a small community project, with a path to grow. Everything except game traffic is
HTTPS (REST + JSON) or a WebSocket.

### 7.1 Pieces

| Service | Minimal first | Grows to |
|---|---|---|
| **Accounts** | email + password (Argon2id), email verification, password reset; optional Discord OAuth link (the community lives on Discord); access token (JWT, 15 min) + refresh token (stored hashed, revocable) | 2FA, account linking (Steam OpenID), data export / deletion |
| **Hub** | presence and party / lobby state over a WebSocket; lobbies (create, join by code, ready, start), a quick-match queue per region and mode (fill to 6, or start after a timeout with AI filling the rest) | friends, invites, chat, skill-based matching, tournaments |
| **Fleet** | one **agent** per server machine: keeps K pre-warmed server processes, starts one per race on a free UDP port, reports health and load; the **allocator** (in the API) picks a machine in the player's region and returns its address and connect tokens | several regions; autoscaling on a cloud API; or a managed or orchestration layer (Agones on Kubernetes, Edgegap-style) |
| **Results, stats** | the server posts signed results (race id, players, finish ticks, scores, DNF, desyncs, the input log's hash) to the API; leaderboards per track and event | ranked: **OpenSkill** (Weng-Lin / Plackett-Luce, built for free-for-all with N players; open implementations, said to avoid TrueSkill's patent issues [A]), seasons, replays stored as input logs |
| **Moderation** | reports (with race id), bans by account, a name filter | review tools, appeals, chat moderation |
| **Web** | a small site: sign-up, login, profile, password reset, leaderboards, server status | news, replays viewer, stats pages |
| **Observability** | structured logs; Prometheus metrics from the agents and servers (tick time, late inputs per player, packet loss, desyncs, races and players); Grafana | alerts, per-race desync forensics (the tick hashes), crash dumps |

### 7.2 Game traffic

- UDP, one socket per server process. Unreliable, redundant input packets (each carries the last few unacked
  inputs). A small reliable channel for setup, commands and results.
- **Connection security:** the API issues each player a **connect token**: player id, race id, server address, expiry,
  and per-session keys, encrypted and signed with a key shared by the API and the fleet. The server accepts only valid
  tokens, without calling the API, and all packets are encrypted and authenticated (AEAD) with the session keys.
  - This is the netcode.io pattern.
  - Library candidates to verify before choosing (rule 5: check docs, licenses and an i686 mingw build first):
    **netcode + reliable** (C, by the netcode.io author) or **ENet** (C) plus our own token check over libsodium.
  - **Chosen (round N3A, TOKENS.md):** our own session (pc/net, N1B..N2A) keeps its transport; the netcode.io pattern
    is built on **Monocypher 4.0.3** (one C file, BSD-2-Clause or CC0; XChaCha20-Poly1305 and BLAKE2b; pinned in
    tools/port/fetch_deps.sh with its sha256, its tests pass on i386 Linux and i686 mingw). Token format v1, a
    request / challenge / response handshake (no reply larger than its request), every later packet sealed with a
    64-bit sequence and a 256-entry replay window. Python's `cryptography` opens and makes the tokens too, so the API
    can issue them with standard libraries.
- Clients never learn each other's IP addresses, unlike P2P: a privacy and DDoS win.

### 7.3 Build vs adopt (D3, deferred)

| | Custom minimal (Go or TypeScript + Postgres) | Nakama (Heroic Labs, open source, self-hosted Go binary + Postgres) | Managed (PlayFab, etc.) |
|---|---|---|---|
| Fits | accounts, lobbies, queue, allocator, results: about 3-5k lines | accounts, friends, groups, parties, presence, chat, matchmaker, leaderboards, tournaments built in; custom logic (allocator, results validation, OpenSkill) as server modules | most features; vendor lock-in, pricing per player, terms |
| Cost | 1 VPS (~$10-40/month [A]) | the same VPS | free tiers then usage |
| Maintenance | everything is ours | upgrades of a third-party server; learn its runtime | little, but out of our control |
| Client | plain REST + WebSocket from C++ | its REST + WebSocket APIs from C++ (to check on i686 mingw) | vendor SDKs (32-bit Windows support to check) |

**Recommendation:**
- Start custom-minimal for N3 (tokens, allocator, results). Those are game-specific anyway, and small.
- When the hub features land (N4), adopt Nakama, if a short spike confirms its license, a client path from the 32-bit
  exe, and that its matchmaker can call our allocator. Friends, parties, presence and chat are months of work to
  write and test ourselves.
- Avoid managed services for a community project that must outlive budgets and terms.

### 7.4 Minimal first architecture

```
  players (PC exe) --HTTPS/WSS--> [ API + hub ] -- Postgres
        |                               |  allocate(region) / results
        |  UDP (token, AEAD)            v
        +--------------------------> [ fleet agent ] -- spawns --> ssx3_server (1 process per race, null gfx)
```

- One VPS runs the API, Postgres, the agent and the game servers (Docker Compose).
- **Growth path:**
  - more agent VPSs in other regions;
  - a managed Postgres;
  - Nakama for the hub;
  - autoscaling agents;
  - an orchestration layer only if load ever needs it.

---

## 8. Security and privacy

- **Authentication.** Passwords are hashed with Argon2id, with rate-limited logins. Tokens:
  - short-lived access tokens;
  - refresh tokens stored hashed;
  - connect tokens per race (above).
  The game servers trust only tokens signed by the API.
- **Encryption.** TLS for every HTTP and WebSocket call. AEAD on game packets, with keys from the connect token.
- **Personal data:**
  - stored: email, display name, password hash, optional Discord id, match history and ratings;
  - logs: IP addresses, with short retention;
  - not stored: real names, birth dates, payment data.
  - Age gate 13+ in the terms (COPPA). A data export and an account deletion (GDPR-style).
  - The original asked for birth date, gender and "spam" opt-ins (`BORN`, `GEND`, `SPAM` tags): don't.
- **Abuse:** in-game report with race id; account bans; a display-name filter. Chat (if any) is moderated or
  friends-only. The server IPs are public, so host with a provider that has DDoS protection.
- **Integrity:** build id and simulation-data hash at connect (built, N3A: TOKENS.md §5); server-side results only;
  replays (input logs) kept for disputes.

---

## 9. The community revival (ssxor.org) and other prior art (read only; nobody contacted)

- **ssxor.org [S]:** a landing page with a "Server Address Patcher" that generates PCSX2 `.pnach` files pointing the
  game at custom servers, a setup video and a Discord.
  - Its server is **Project MComm** (github.com/GlitcherOG/Project-Mcomm): "A WIP SSX 3 Server", C# / .NET,
    **GPL-3.0**, ports 11000 (listener), 10901 (game) and 13505 (buddy).
  - Working: account creation, personas, rooms with chat, password rooms, buddy search, messaging, leaderboards,
    ranked play and news. Not done: voice, kick, buddy removal and blocking; Quick Play has no checkmark.
  - Hosts port-forward all three ports. The README does not say how the in-race traffic flows. Our code reading says
    the race itself is the game's own P2P lockstep (§3), so the server most likely replaces EA's lobby and buddy
    services only.
- **ssx3-120 [S]** (github.com/brad-richardson/ssx3-120): an Android / iOS recompilation (PS2Recomp engine, GPL-3.0)
  with an "Online (Alpha)" Quick Matchup: "match + UDP relay, no direct peer IPs", default server `ssx.bradr.dev`.
  - That suggests the original 2-player lockstep runs through a relay, which is our model's shape.
- **Compatibility (deferred, §12): recommend no.**
  - Their players run the PS2 game in PCSX2: 2 players, P2P lockstep with PS2-side DNAS and lobby protocols.
  - Bridging would cap us at their protocol, and we would gain little.
  - What we learn from them: the community wants rooms, chat, buddies, leaderboards and ranked; Quick Play is the
    hard part, because it needs population; and "no direct peer IPs" already matters to players.
  - Their GPL-3 code is a protocol reference only. Do not copy it into the fork.

---

---

## 10. Milestones (backend first; reordered per NR2 R7)

| # | Slice | Checks | Effort / risk |
|---|---|---|---|
| **N0d** (now) | **Input statistics:** a per-tick pad recorder (`pc/`, S); a tester plays 3-5 races | per-tick change rates at 8 / 7 / 6 bits; the expected misprediction rate with 5 remote humans | S / none |
| **N0e** (now) | **Host hygiene for rollback:** host renderer objects out of the game heap; the arena as a write-watch region on Windows; the high-water mark from `cDynamicMemMan`; the MXCSR guard | the classic gate still passes; the Windows exe boots and races; a rollback run with D3D11 and real graphics survives a whole race | M / low |
| **N0c** (measured, N0C: `RESIDENCY.md`; races need no commit mechanism, §6.1) | **Deterministic residency:** measure bytes per hull page and the union for 6 spread riders (the probe's world line + a per-page set); classify which stream data types the simulation reads; freeze-the-focus test for AI riders; then the commit-at-fixed-ticks mechanism | the same race with the focus frozen vs live (AI riders' ticks); with commits at fixed ticks, the race identical under injected disc latency (0, 50, 500 ms per read) | M-L / **high** |
| **N0a** | **Rollback, productised:** `pc/net/rollback` with the page journal, misprediction-only rollback, sound reconciliation, the sync-test mode, pictures budgeted inside the work. **Entry criterion:** the root cause of the frame-end stall after restores (race tick 2541, NP2 / NR2 / NP3): **met** (ST1); N0a implements its replay (§4.3.1) | sync test at k = 1, 8, 15 over whole races of Race and one trick event: identical field hash every tick, no dropped frame end; a **rendered identity test** (software back end, `SSX3_FRAME_DIR`: a replay with always-rollback renders the same frames as without); audio on (`SSX3_AUDIO=wav`) with reconciliation; §4.2.1's targets with synthetic mispredictions on the main PC | M / medium |
| **N0b** | **Determinism gate:** our libm, the CI import / instruction checks, the field hash, per-rider streams; tick-indexed replays on the online path | identical per-tick hashes on **both PCs** (main + second), Linux server build vs Windows clients, lockstep and real time with perturbations; text results only | M / go / no-go |
| **N0f** | **Coverage gaps (NR2 R6):** a 2-human run with `Players[1]` remote from a recording; a scripted bump-and-punch scenario; the finish and the results transition (a predicted finish must not trigger it); boot-path independence (server-mode load vs FE, a second race after a first) | identical hashes in each; the finish only on confirmed ticks. **N0F** (COVERAGE.md): 0 sync failures over the finish, every track and event kind, 2 humans in contact, with wrong predictions; the results gate built; fixed: the async file requests restored under a live queue (a crash at the next race's load); open: race seeds and the intro on server ticks | M / medium |
| N1 | **LAN slice, 2 humans:** server + 2 clients; lead and dilation; smoothing; the bot and the reconnection handover; latency / jitter / loss simulation (50, 100, 150 ms, 2% loss) | confirmed hashes agree; kill a client mid-race and reconnect (catch-up + handover); a spectator at tick 5,000; §4.2.1 measured on both PCs; **a tester plays it** | L / medium |
| N1i (**done**, N1I / N1I2: SESSION.md §9) | **Real internet:** the main PC and the second PC in two homes, a VPS server | the same checks over real paths. **The two PCs over Tailscale (65-70 ms, a direct path), the server on either PC: 0 bad hashes in every race, a 3 s cut caught up; no firewall change. The VPS server moves to N3** | S / low |
| N2 (**N2A done**: RACE.md §11, SESSION.md §10) | **6 humans:** `Players[6]` with guards; 6 pads; bots that bunch and fight | 6 scripted clients + server, identical hashes; rollback cost with 5 remote humans; CPU and memory per race. **N2A: `Players[6]` (host dual form; elf_check byte-identical, classic identical at -O0 and -O2, no literal `cAI` offsets) and 3 more PS2 sizes (focus boxes 6 to 12, the AI count, the replay's highlights); Linux sessions with 3, 4 and 6 humans and Windows -O2 loopback races: 0 bad hashes, everyone finishes; the sync test with 5 remote humans: 0 failures; rollback cost +17% update, +50% point / restore per frame; 228 MB, ~50 s CPU a client per race** | L / medium |
| N3 (**game side done**: N3A, TOKENS.md) | **Internet-ready:** tokens + AEAD, fleet agent and allocator, results to the API, build and data hashes | bots end to end on a VPS; spoofed / replayed packets rejected; p99 tick time and missed deadlines on the VPS. **N3A: connect tokens (v1) with a stand-in issuer, the challenge handshake, every packet sealed (XChaCha20-Poly1305, Monocypher), the replay window; build id + data hash at connect with the refusal on screen; rejection tests, a fuzz (ASan / UBSan), 2- and 6-human sessions with tokens on both OSes: 0 bad hashes; the results gate made deterministic (ROLLBACK.md §13). The API, the allocator, the fleet agent and the VPS wait for the user's hosting decisions (§12). N3B (SESSION.md §9.7): secure sessions between the two PCs over Tailscale, the server on either PC, a 3 s cut, three refused clients over the real link (an expired token, another server's, no token); no key or token left on either PC; the player's .bat joins with a token. N3C (SESSION.md §12): the desync at the results after a cut was the server and spectators entering the results 32 ticks before the clients (no results gate without a ring): `PcRollbackGateOnly` gates them at finish + 32 as well; the 30-tick checks now chain every tick's groups (protocol 4; about 7 us a tick); a client that is not racing leaves on the server's goodbye; the secure CONNECT goes when the handshake completes (accepted 205-216 ms after the first send at a 65 ms round trip, three round trips; was about 310); loopback_race.sh now applies the server's latency (it never did)** | M / low |
| N4 | Accounts and hub backend (after §12's deferred decisions) | API tests; a CLI bot queues, races, sees results | L / low-medium |
| N5 | Stats and ranked | rating updates; a replay reproduces the server's result | M / low |
| N6 | Client UI (hub, lobby, 6-player results, AUTO tags) | the user's call | L |
| R | **Render thread** (§4.2.5 step 2) | offline and online p99 picture gaps below today's offline p99 | M / medium |
| O2 | **-O2 build** with one pinned LLVM for both targets | identical hashes -O0 vs -O2 on both PCs; per-tick cost | M-L / research |

Conquer the Mountain online is a stretch goal and not in N0 (NR2).

**The other modes online (round O1, 2026-12-06): MODES_ONLINE.md.** Slopestyle, Big Air and Super Pipe for 2-6
humans run on the game's own online handler (`cGMMPSlopeHandler`) with two two-player limits fixed (M1); Free Ride
on one location (M2), then across a peak with a per-rider section set (M3); the user's open decisions D1-D10 there.

---

## 11. Risks, ranked

1. **The rollback set beyond the probed route** (other events, NIS, avalanches, trick events). *Retire:* N0a's sync
   test over every event type; N0f.
2. **The frame-end stall after restores** (race tick 2541): **explained** (ST1, §4.3.1: the re-simulation skipped the
   world streamer's frame-paced inputs). *Retire:* N0a implements §4.3.1's replay; its sync test checks it.
3. **Residency:** retired as a large item by N0C (the simulation reads no streamed page in a race). What remains:
   the pre-race phase's dependence on stream progress (course 1) behind the load barrier. *Retire:* N0a / N0f.
4. **Frame time under frequent mispredictions** on the second PC. *Retire:* the journal, budgeted pictures, then the
   render thread and -O2; §4.2.1 measured on both PCs.
5. **Cross-machine determinism** (libraries, Windows versions, compilers). *Retire:* our libm and the CI checks;
   N0b on both PCs; later a VPS and community testers.
6. **Host state that leaks into the rollback set** (the renderer's heap objects were one; there may be others).
   *Retire:* N0e; the sync test with real graphics. Round TN: the imported tracks' own per-tick state (pc/tracks'
   rings, outside the set) was another; it is now a page in the set and in the state hash (SESSION.md section 38).
7. **Contacts under prediction** look wrong. *Retire:* N1 play tests and §4.5's knobs.
8. **Misprediction frequency**: measured (N0d, the user's 4 races, INPUT_STATS.md): 46.5% of ticks per human; with
   5 remote humans a rollback on 93-99% of ticks. *Retired:* the cost now rests on R and O2.

---

## 12. Decisions

**Settled by the user (2026-12-04):**
- Rollback, Rocket League style; no added local input delay (lockstep stays documented as an emergency fallback,
  never offered as a setting).
- `cAI::Players[6]` as a host-only layout change; host-only refactors of core systems are fine when beneficial.
- Performance: online frame rates must stay near offline; no whole-course loading; the server ticks at 60 Hz.
- Reconnection: the dropped rider rides on automatically; the player takes control back on reconnect.
- Steam Deck / Linux handhelds: out of scope until the Vulkan / DX12 renderer.
- Test machines: the main PC and a second PC (Ryzen 5 3600 + GTX 1660, Windows, another connection); the M1 MacBook
  optional.

**My recommendations, applied now (best judgment; the user may overrule):**
- The target of §4.2.1 (≥ 0.90× offline fps and p99 within +1 ms on the main PC; ≥ 0.85× and +2 ms on the second PC).
- Misprediction-only rollback with a per-tick page journal; frames applied once per simulation tick.
- Budgeted pictures inside the rollback work first, the render thread as its own slice (R).
- Deterministic residency (§6.1) instead of whole-course loading.
- The server-side input bot for absent players and a handover at an announced tick; spectate only after a second
  desync or a failed catch-up.
- Our own correctly rounded libm and CI import / instruction checks; one pinned LLVM for both builds.
- Per-rider `AIrand` streams online; a 15-tick prediction cap; no early forwarding; whitelisted input maps.
- One keyframe; all snapshot memory allocated at startup.

**Deferred to the internet / hub stages (the user):**
- login (Discord OAuth first per NR1) and the identity-vs-Nakama order;
- hosting: region, who pays and operates, egress (D8); the first VPS doubles as the third gate machine;
- the server data's legal side (D5);
- duplicate characters; event scope (Race first; trick events next; CTM later; the plan: MODES_ONLINE.md);
- ranked rating (OpenSkill; races with at least 2 humans);
- disconnect details: how long a rider stays on the bot before a DNF, and whether bot-ridden finishes count for
  ranked;
- ssxor / PCSX2 compatibility (recommended: no; D6);
- the transport library (netcode + reliable, or ENet with our tokens; D4), after a verification spike before N1.

**Open technical questions:**
- Answered (N0C): hull pages are 318-1,028 KB of textures and light maps; no rider's simulation reads them.
- Which pre-race step on course 1 depends on the stream's progress (N0C; removed by the barrier either way)?
- What does the 0xC44 sync blob carry; anything per machine?
- Why does -O2 crash, and what is its speed-up (O2)?
- How often do real players' inputs change at 8 bits (N0d)?
