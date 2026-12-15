<!-- Published copy of the working note online/RESIDENCY.md (privacy-scrubbed and regenerated): do not edit it here. -->

# World residency for online races: measured, and the specification for N0a / N2 (round N0C, 2026-12-04)

**Status:** measurement and design; no fork commits. Fork at 6841b32c (host/ with N0E's uncommitted work as it was on
2026-12-04 22:40). Evidence tags as in DESIGN.md: **[V]** read in code, **[M]** measured, **[A]** assumed / estimated.
Scratch: `n0c/` (probe `src/pc/n0cprobe.cpp`, scratch-only src patches `pdir2/`, scripts `tools/`, runs). Game data,
logs and the parsed page tables stay in scratch.

## 0. The answer, in plain terms

- SSX 3's world streams at two levels. **Sections** (49 on the mountain; a race uses 4-5) are loaded with their
  **global page**: every piece of data the simulation reads arrives there: terrain patches, collision models,
  instances, rails (splines), AI paths, world scripts, missions, avalanches, camera triggers, NIS anchors, surface
  painting. **Hull pages** (110 on the mountain; 7-10 per race) carry only **textures and light maps**
  (`Image`, `LightPage`) [M: every block of `bam.ssb` decoded].
- During a race the section set never changes [M NP3, and here on all five courses]. So **the simulation's world is
  already fully resident and identical on every machine for the whole race**; it costs 4.6-6.3 MB (the PS2's own
  section pool). Nothing that streams during the race is read by the simulation.
- **Freeze-the-focus test:** freezing the stream focus at the start, making the whole course resident, or streaming
  normally gives **byte-identical riders and `AIrand` for the whole race**, with the human riding (Snow Jam) and with
  5 AI riders far from the focus (all 5 courses) [M]. AI riders and a riding human outside the focus read no hull
  page. **The residency set does not have to follow any rider.**
- One effect was found, and it is **before** the race: on course 1 (`BRA2`), changing which pages are
  resident **during the pre-race intro** changes the riders from race tick 999; changing it from race tick 1 on
  does not [M]. So the pre-race phase must start from the same streaming state on every machine: it belongs behind
  the load barrier (§4.2).
- So the §6.1 v3 machinery (per-tick residency decisions over 6 riders, staged commits at D + L, the late-page clock
  hold) is **not needed for races**. What is needed: (1) the section set fixed by the race descriptor and loaded
  behind the load barrier; (2) hull pages turned into a per-client presentation stream outside the rollback set and
  out of the game heap; (3) the stream pause unable to stop the simulation online. The v3 machinery stays the plan
  for free roam (Conquer the Mountain online, a stretch goal), with sections as the unit (§4.8).

## 1. What streams, and who reads it

**Sections and pages** [V `worldcache.h`, `worldview.h`, `cWorldView::update` worldcache.cpp:1439]. `bam.sdb` holds 49
sections, 183 BSP nodes and 159 hulls. Each section has one **global hull page** (`m_BSP.m_iGlobalHull`), touched
and **locked** when the section is queued; the section becomes Loaded only when that page is in. The other 110 pages
hang off the sections' BSP trees and are touched by the stream foci (`refreshStreamFocus` worldview.cpp:378,
`recursiveTreeFocus` :535) within the load radius (45,000 units in a race: `cCamera::updateStreamFocus`
camera.cpp:735, `Far` 30,000 × 1.5), expire 6 ticks after the last touch and are freed 5 frames later
(`updatePages` worldcache.cpp:920). Sky sections have no tree pages; transitions have 1; a race section 6 or 8.

**Every block on the disc, by type and page kind** [M: `bam.ssb` decoded page by page, 159 pages = 159 hulls; the
decoded sizes equal each hull's `m_uiTotalDataSize`]:

| Type (`eBxStreamDataType`) | Global pages | Tree (streamed) pages | Readers (resolve: worldview.cpp) | Class |
|---|---|---|---|---|
| 1 Patch (terrain) | 30,644 / 12.9 MB | 0 | nash list 1 (:1389); `cBXNash_terrainIntersect1`: rider (rider.cpp:972, :5522), AI air predictor (airpredictor.cpp:294), camera | **sim** |
| 3 Instance, 12 CollideModel | 41,113 / 23.2 MB; 4,616 / 6.1 MB | 0 | nash list 0 (:1403), `resolveCollideModel` (:1442); `staticObjectIntersect1` (airpredictor.cpp:296) | **sim** (+ render) |
| 8 Spline (rails) | 2,659 / 1.7 MB | 0 | segments into nash list 2 (:1424): grinds | **sim** |
| 14 AIPath | 147 / 0.7 MB | 0 | `cAI_swaploadInjectedPathFile` (:1478) | **sim** |
| 16 ColdSpell (world scripts), 18 NISTable, 22 Avalanche, 21 Radar, 19 Mission | 49 / 1.4 MB; 49 / 4 KB; 49 / 0.2 MB; 11 / 64 KB; none on the disc | 0 | `cWScriptCache_load1` + `cGame_loadWScriptManSection` (:1456), script engine anchors (:1463), `cAvalanche_resolve` (:1485), `setRadarCourseData` (:1472), BE missions (:1469) | **sim** |
| 15 WorldPainter, 17 CameraFile | 49 / 0.3 MB; 20 / 0.1 MB | 0 | `cWorldPainterMan_load1` (:1451), camera triggers (:1448) | sim-adjacent (audio / camera) |
| 0 Material, 2 Model, 4-7 particles / lights / halos, 11 VisCurtain, 13 IcePick, 20 AudioBank | 30.6 MB together | 0 | graphics manager, occlusion, world audio | presentation |
| **9 Image** | 56 / 1.7 MB | **6,147 / 52.1 MB** | `AddTexture(..., "strm_tex")` (:1393); texels read only by lens flares (`lensfx.cpp:619` `GetTexel`) | **presentation** |
| **10 LightPage** | 0 | **623 / 26.7 MB** | `AddTexture(..., "strm_lpg")` (:1398); patches carry its id (:1390) | **presentation** |

So **tree pages hold only Image and LightPage, all in the shared bank (`0xFF`)** [M]. Where they live
[V `addBxStreamDataTest` worldcache.cpp:1113]: shared-bank blocks go through `operator new` (tag
`BxStream SHAREDMEM`, type `0x45000000`, :1134) into **the game heap** (`cDynamicMemMan`, dlmalloc in the arena),
the same heap as every simulation object; section-bank blocks go to the section's block allocator in the world pool;
`AIPath` to the game heap (:1145). The page's `cHullPage` and its entry table are game-heap allocations too
(`updatePages`, `cHullPage` ctor). A resource's address is kept as `(address >> 2)` in 24 bits
(`tWorldCacheDataTag`), so all of it had to stay below 64 MB; since round MEM1 an address at or above 64 MB is a
host-only "far" tag (the address in the tag word's shadow: include/world/wctag.h, docs/port/LIMITS.md), and the arena
reaches 128 MB.

## 2. Sizes

**Per race course** [M: the section set logged during the race; page sizes decoded; unions from the riders' logged
positions every 4 ticks through a replica of `recursiveTreeFocus`, checked against the logged Active set: the camera
focus's computed maximum equals the logged maximum on every course]:

| Course (debug FE order) | Sections (race) | Sim data (section pool) | Tree pages: n, min / mean / max | Whole course (tree) | Active at once, camera focus | 6 real riders' union | 6 riders 0.5 / 1 / 2 km apart |
|---|---|---|---|---|---|---|---|
| 0 Snow Jam (`ARA1`) | TRANSP, A_ARA1, ARA1, ARA1_B, ASKY | 6.1 MB | 10: 330 / 640 / 746 KB | 6.4 MB | 5 | 5 (3.6 MB) | 5 / 6 / 7 pages (3.6 / 4.3 / 5.0 MB) |
| 1 `BRA2` | TRANSP, B_BRA2, BRA2, BSKY | 4.6 MB | 7: 492 / 731 / 1,015 KB | 5.1 MB | 4 | 5 (4.0 MB) | 5 / 5 / 6 (4.0 / 4.0 / 4.6 MB) |
| 2 `CRA3` | TRANSP, C_CRA3, CRA3, CRA3_D, CSKY | 6.3 MB | 10: 476 / 792 / 883 KB | 7.9 MB | 5 | 6 (5.2 MB) | 6 / 6 / 8 (4.8 / 5.2 / 6.6 MB) |
| 3 `DRA4` (avalanche) | TRANSP, D_DRA4, DRA4, DRA4_A, DSKY | 6.0 MB | 10: 318 / 734 / 868 KB | 7.3 MB | 6 | 7 (5.8 MB) | 7 / 7 / 8 (5.4 / 5.8 / 6.6 MB) |
| 4 `ERA5` | TRANSP, E_ERA5, ERA5, ERA5_C, ESKY | 5.5 MB | 10: 622 / 709 / 762 KB | 7.1 MB | 5 | 7 (4.9 MB) | 6 / 7 / 8 (4.4 / 5.0 / 5.8 MB) |

- Courses are 4.4-5.7 km of path. "Active at once" counts tree pages; NP3's "7-9 of 159" included the 5 locked
  global pages.
- The sim data (section-bank bytes of the global pages) fits the PS2's pool on every course (Snow Jam: 6,016 KB in
  49 of 53 128 KB blocks [M NP3]); the global pages add 0.3 MB of shared data (sky textures).
- **Following all 6 riders** would keep 5-8 tree pages (3.6-6.6 MB), close to the whole course (5.1-7.9 MB): little
  to save, and nothing the simulation needs.

**The open mountain** [M]: all 49 sections hold 74 MB of simulation data and 78.8 MB of tree pages (104 MB on the
disc); per peak, sim / tree: A 19.5 / 20.8 MB, B 7.3 / 7.0, C 11.8 / 12.7, D 15.5 / 17.0, E 19.8 / 21.3. Global pages
are 171 KB-5.3 MB, tree pages 318 KB-1,028 KB (median 726 KB; 0.80 of that on the disc). The arena had ~29 MB free
below 64 MB [M NR2], so whole-mountain residency was impossible there and whole-peak residency tight. Round MEM1: the
arena is 108 MB (to 128 MB), the game heap 92 MB with rollback on; a free ride's section pool of 384 blocks holds any
six locations (the largest union: 287 estimated blocks); the whole mountain's 640 still does not fit beside the rest.

## 3. The freeze-the-focus test and the residency perturbations

**Setup** [M]: Linux headless host, null graphics and audio, lockstep, classic, debug FE Quick Play / Race / 5 AI; a
probe at the top of `cGame::update` hashes each rider (position block 0x110 + 0x44, velocity, motion state) and
`AIrand` every tick, and logs positions, the hull each rider is in and that page's state. Modes: **ALL** touches and
locks every tree page of the loaded sections every update (the whole course resident); **FREEZE=t** keeps the
camera's stream focus where it was at race tick t (a scratch src patch in `cCamera::updateStreamFocus`); **POOL**
moves the streamed presentation data (tags `BxStream SHAREDMEM` / type `0x45000000`, `cHullPage`,
`cHullPage Entries`) out of the game heap into a pool at 0x03000000-0x04000000.

| Runs | Course, human | Result |
|---|---|---|
| normal vs normal (repeat) | 0, riding (s0c script) | identical, 14,826 ticks (the race is deterministic per configuration) |
| normal vs ALL | 0, riding | **identical** (riders, `AIrand`) to the finish |
| normal vs FREEZE=300 | 0, riding | **identical**: the human and the AI ride on non-resident pages from tick ~300 (the page set stops changing; 12 state changes against 41) |
| normal vs ALL | 0, 2, 3, 4, idle at the start (the AI ride 4-6 km away from the focus) | **identical** for the whole race (14,667-16,000 ticks each) |
| normal vs ALL | 1 (`BRA2`), idle | riders differ from race tick **999** (rider 4), `AIrand` from 1,318; repeats of each mode identical |
| the same with POOL in both | 1, idle | the same ticks (999 / 1,318): the game-heap layout is not the cause |
| normal vs ALL from race tick 1 / 500 / 2,000 | 1, idle | **identical** (6,000 ticks) |

**Reading:** in-race residency never reaches the simulation, on any course, for any rider. On `BRA2` the extra
pre-race page loads change the race start state: the pre-race phase made one `AnimSequence` allocation fewer (in
the intro, beside the race cameras' allocations) with the same number of updates (495) before race tick 1, so some
intro step depends on the stream's progress [M; the exact step not traced]. The pre-race phase is stream-gated by
design: `cGFNextHeatState` waits for the start focus's safe radius (≥ 20,000) before the transport ends
(gamestate.cpp:993-1003, also :1564-1571), and `cGame::update` skips the simulation while the views or the section
manager are not ready (`updatePause_2306B8`, gameload.cpp:1478).

## 4. Specification (for N0a, N0f and N2)

### 4.1 The residency decision

- **Unit:** the section, not the hull page. **Input:** the race descriptor (event, course; §6 #13). **Rule:** the
  section set the game's own `cSectionMan::eventbegin` / `loadMode` picks for that event (4-5 sections). **Tick:**
  before race tick 0, behind the load barrier; it never changes during a race. Every machine and the server load
  the same set from the same data (the data hash in the descriptor, N3).
- **Check (N0a sync test, N0f):** the section states and the section pool are part of the state hash at race tick 0
  and stay constant; a section change during a race is a desync-class error (log and abort the race), since races
  have none [M on all five courses].

### 4.2 The load barrier covers the pre-race phase

- A client reports ready when (1) its race sections are Loaded / Active, and (2) its start-area hull pages are
  resident, i.e. the condition the game waits for (`getTestFocus` safe radius ≥ 20,000 at the event start position)
  holds, (3) the riders and NIS data are loaded. The server starts the pre-race phase at a common tick after every
  ready report.
- Host-only, online: from the barrier on, the stream-gated waits in the pre-race phase (`cGFNextHeatState`
  NH_READY's focus test, the transport-end test at gamestate.cpp:1571, `cSectionMan::m_bStreamReady`) read
  "ready" (they were satisfied before the barrier), so the pre-race phase runs the same updates on every machine.
- **Check:** the `BRA2` pair above (normal vs ALL) becomes identical with the barrier in place; N0f adds it to its
  boot-path independence test (server-mode load vs FE).

### 4.3 Hull pages: a per-client presentation stream

Each client streams hull pages around its own camera(s) as today (1 focus; 2 in split screen; the spectator camera's
target when spectating). They never enter the rollback set, the journal, the state hash or the server. Changes:

| # | Change | Where | Size |
|---|---|---|---|
| H1 | Image / LightPage blocks of the shared bank (`addBxStreamDataTest`'s `0x45000000` case) and the `cHullPage` objects and entry tables come from a **presentation pool**, not the game heap. The pool sits in a fixed range (the arena's top: 0x07000000-0x08000000 since round MEM1, above 64 MB as far tags; below 64 MB before), excluded from the journal and the hash like the pad cache, e.g. carved from the arena's top: 16 MB (the probe's pool peaked at 3.6 MB on `BRA2` with every page resident); the game heap's `EndOfHeap` stops below it. Frees: `removeBxStreamData`'s `cMemMan_free` and the `cHullPage` destructor route by address | host-only forms in `world/worldcache.cpp` (the two allocations, the free), the pool in `host/plat` (N0E's area: coordinate) | S-M |
| H2 | **Excluded from the rollback set and the hash:** `cWorldCache::m_StreamMan` (+0x300, 0xE8 bytes), `m_uiNumHullPage` .. `m_iTouchStaleAge` (+0x3EC .. +0x1BF4), the shared table's tag arrays for types 9 and 10 (`m_pSharedCacheTable->m_pCacheTable[9 / 10]`), the graphics manager's texture registry (host-side after N0E) | `pc/net/rollback` range list | S |
| H3 | **Re-simulation skips the page work:** `cWorldCache::update` runs `m_WorldView.update()`'s section part only (no `refreshStreamFocus`), no `updatePages`, no `cStreamMan::update`; the forward (drawn) tick runs all of it. This replaces §4.3.1's render stream-focus replay; its timer and frame-counter replay stay (light clock, deferred deletes) | a host flag read by `cWorldCache::update` (host-only form) | S |
| H4 | **The stream pause cannot stop the simulation online:** `updatePause_2306B8` takes the normal path regardless of `cGameViewMan_isStreamReady` once the race runs; `cGame::render`'s `StreamFocusRender` (ssxapp.cpp:3494, ssxappdtor.cpp:1734) draws with the textures it has instead of setting `IsStreamPaused`. Offline keeps the classic pause | host-only branches in `main/gameload.cpp`, `main/ssxapp.cpp` | S |
| H5 | **No PS2 bandwidth model online:** `m_bLimitBandWidth` off (or a host rate) so a page arrives in milliseconds; decompression keeps a per-frame budget (e.g. ≤ 1 ms) on the main thread or moves to the loader thread | `cStreamMan` host-only form | S |

With H1-H3 the streamer's state is outside the rollback set (§4.3's "Streaming" row), and §6.1 v3's staged commits
are not needed: nothing it loads is read by the simulation.

### 4.4 The late-page rule

- **During a race:** a late hull page never holds the clock. It is a missing texture for a few frames at worst; with
  a 45,000-unit load radius (~21 s of riding at 2,100 units/s) and H5, a page is requested long before it is seen.
- **Before the race:** a client whose sections or start pages are late holds the barrier (the server waits up to its
  join timeout, then starts without it and the automatic rider drives that slot, §4.6.1).
- **Free roam (later):** see §4.8.

### 4.5 The server's view

The server loads the race's sections (4.6-6.3 MB of simulation data), never a tree page: null graphics, H4's path,
no focus. Its world memory is the same on every course and needs no 6-focus residency (DESIGN §5's "extra residency
of 6 foci" is zero). A data check (the descriptor's hash of `BAM.BIG`) stays.

### 4.6 Cost per tick

- Simulation: **zero** (no residency decision, no commit, no extra journal pages: H1 keeps 0.3-1 MB texture loads
  out of the journal, which would otherwise add ~180 journal pages per page load).
- Presentation, per drawn frame, client only: the camera focus walk (a 15-node BSP, microseconds), one stream chunk
  (32 KB in, RefPack out) per budget [A ~0.1-0.5 ms at -O0; measure in N0a], `AddTexture` of what completed.

### 4.7 Changes to cStreamMan / cGame::render / cGame::update, summarised

`cStreamMan`: H5 (rate). `cWorldCache`: H1 (allocations), H3 (re-sim skip). `cGame::render`: H4 (no stream pause
online); the focus still moves there, per drawn frame. `cGame::update`: H4 (`updatePause_2306B8`), §4.2's pre-race
readiness. `pc/net`: H2's ranges, §4.1's hash check, §4.2's barrier. All host-only forms; the PS2 build unchanged.

### 4.8 Free roam (Conquer the Mountain online, stretch)

There sections change while riding (`cSectionMan::update`'s mode switches; the game holds the stream with
`kStreamRate_WaitLoad` until `isPreLoadModeDone`), and sections carry all the simulation data, so §6.1 v3's
mechanism applies with **sections** as the unit: the needed section set = the union of each rider's mode set from
confirmed state at tick D, loads staged off the rollback set, committed at D + L, a late machine holds its clock. A
section is 0.2-5.3 MB of global page; two riders on different peaks need two sets (~12 MB), above the PS2 pool
(53 × 128 KB): raise the block count (host-only, `cWorldMemoryMan_m_BlockMemType`) within the arena's ~29 MB.

## 5. How it was measured

- `tools/sdb.py`, `tools/ssb.py`, `tools/pages.py`: parse `bam.sdb` (header, sections, nodes, hulls) and decode every
  `bam.ssb` page (CBXS / CEND chunks, RefPack via `tools/port/tex_convert.py`) into blocks (type, size, resource id).
- Probe `n0cprobe.cpp` (hooked from `PcHook_game_lock30fps`), scratch patches `pdir2/01_n0c_focus.patch`
  (`N0C_FocusPos` in `cCamera::updateStreamFocus`) and `02_n0c_pool.patch` (`N0C_PoolAlloc` / `N0C_PoolFree` in
  `cMemMan_alloc` / `cMemMan_internalFree`); `run.py OUT TRACK RIDE TICKS [N0C_ALL=1 N0C_FREEZE=t N0C_POOL=1
  N0C_ALL_FROM=t]`; `tools/cmp.py`, `tools/union.py`, `tools/course.py`. Each run takes ~20 s.

## 6. Open

- **Free Ride (round OF1, MODES_ONLINE.md 8):** the section set is no longer fixed for a session: the union of the
  riders' locations, committed on the tick (8.1), in a section pool raised to 120 blocks of 128 KB while a free ride
  is loaded (8.2; with the 16 MB presentation pool the arena peaks near 60 MB). Sections are only added (an unload
  under the stream pause did not settle); a location past the pool is left out.
  **Round OF2 (MODES_ONLINE.md 12.1-12.2):** unloads, lazily (only when the pool needs the room; never a rider's
  current or next location; a commit loads or unloads, never both: an unload settles in about 8 frames). The pool
  stays 120 blocks: OF1's 224-block pool was the whole 28 MB game heap (the arena's 20-64 MB less the presentation
  pool's 16 MB at its top), and the 64 MB ceiling is the world cache's 24-bit (address >> 2) tags. Measured at 120:
  the arena's high-water 44.7 MB of 48 (6 riders) and 41.5 (a 2-human client); the presentation pool's peak 5.7 MB.
  A whole mountain for six apart needs the ceiling lifted (a host-only wider tag) or a smaller presentation pool.
  **Round MEM1 (MODES_ONLINE.md 12.6; docs/port/LIMITS.md):** H1's 64 MB ceiling is lifted on the host: a tag whose
  address lies at or above 64 MB is stored far (its field a marker, the address in the tag word's shadow, outside the
  rollback set), the arena is 0x01400000-0x08000000 (108 MB; 128 MB is MEMSYS_validaddress's main memory), the
  presentation pool its top 16 MB (0x07000000-0x08000000), and a free ride's section pool 384 blocks: six riders on
  six locations, the largest union (0, 2, 3, 4, 5, 16) 271 blocks used, the game heap's high-water at 80.8 MB with
  rollback on (the heap ends at 0x07000000, 112 MB): its sections past 64 MB are far tags.

- The pre-race step on `BRA2` that depends on stream progress is not traced (an intro `AnimSequence`); §4.2's
  barrier removes the dependence either way. N0f should confirm it with the barrier implemented.
- Course 1's name (`BRA2`) and the other courses' event names: the debug FE order is used here.
- Split screen (2 foci, 22,500-unit radius) online and the spectator camera: presentation only, not measured.

## 7. A section commit without the stall; spectating across zones (round SP, 2026-12-09; fork issues #30, #37)

**#30, measured.** The user's 3-player All Peaks (0.4.0-alpha) froze every machine at each section commit of the
multi-rider world (MODES_ONLINE.md 8, 18): 110-290 ms on the test PCs and on the race server alike. A wall-clock
sampler on the main thread and per-frame disc counters (Linux loopback, scratch only) found the cost is not the CPU
(the stream's decompression, `REF_decode`, about 3.5 ms in all) but the stream's shape: one stream buffer, emptied
once a frame by main under the game's stream pause, refilled by the CD reader thread (EE priority 12, under main's 1)
only while main waits for the next vblank: 0.3-0.7 MB a frame, 2-13 frames a commit. Then, on an online client: the
ring's restart (`PageHash` over 14,533 arena pages: 11-19 ms), waiting for the server's own slower settle, the
confirmed-only ticks around the commit (one round trip before it, kSettleLock's 8 after).

**#30, changed (fork, pc/net/freeride.cpp `Pump`; host/plat/eekernel.c `HostYieldEeThreads`).**
- A load commit runs the stream pause's own frame work in rounds within its frame: the world's update with the
  bandwidth limit lifted, the views', the section manager's while its stream is not ready; between rounds main lets
  every other ready EE thread run until each waits (`HostYieldEeThreads`: the reader's chain of reads goes on to its
  end; no kernel time passes). Until the sections are in (the settle test without the views' pause flag), and the
  views' pages too, at most 100 ms a frame.
- Sections still out after that hold the next frames whole (race_hold: drawn, not simulated), each pumping on. So
  the tick after the commit always runs on the loaded sections and after their scripts, whatever the frames it took:
  an offline All Peaks pumped one round a frame (6 held frames at commit 1, 3 at commit 2) hashes as one pumped at
  once (every group but rand.bx, the presentation's, to race tick 15,000). Before, the tick after the commit ran on
  the old sections and the next one on the new: a run's state after a commit differs from 0.4.0's (not a desync:
  every machine runs the same code).
- Unloads run with the ticks as before. An online client keeps its confirmed-only ticks after the commit
  (`sLockUntil`, which a settle within the frame never set).
- The ring's start: `PageHash` runs four FNV-1a lanes (11.2 -> 7.4 ms on Windows); the start is timed in its log line.
- A pending fence goes before the ring's arena high-water restart: a commit's load, now within its frame, can grow the
  arena before the ring's frame check (freeride_check's six-location run, All Peaks' commit 8); the fence keeps the
  new ring's first point as the snapshot an online desync recovers from.

**Numbers** (Windows loopback: race server + one D3D11 client, 1920x1080 windowed, uncapped, render thread; the
3-human All Peaks descriptor, slots 1-2 the server's bots; SSX3_NET_SIM lat 40 jitter 10; 0.4.0's exe against
this one; logs and SSX3_PERF_TIMES):

| | commit 1 (+5 sections) | commit 2 (+2, Peak 2's) |
|---|---|---|
| server: commit to its settled tick | 117.0 -> 7.9 ms (pump 7.2) | 66.5 -> 15.3 ms (pump 14.4) |
| client: longest wall time without a new game frame | 154.2 -> 68.2 ms | 124.1 -> 96.7 ms |
| client: the pump / the ring's start | 29.6 / 14.1 ms | 60.5 / 14.0 ms |

- Pictures: no long picture in either run (the render thread presents on: longest 14-16 ms, p99 2.2 ms over the
  whole run); a commit shows as motion standing still, which the game-frame gaps measure. Elsewhere the gap's p99
  is 26 ms in both runs.
- Hashes 485 / 485, 0 bad in each. Linux loopbacks (null graphics, the disc over /mnt/c): the server's pump 22-23 /
  35-37 ms, the client's 26-30 / 43-49 ms; 566 hashes, 0 bad, 1,946 rollbacks. The sync test (8 ticks, wrong
  guesses) over a whole offline All Peaks to every rider's finish (11 commits, each pumped in its frame): 162
  windows, 0 failures.
- The spectate switch across zones (below) cost one 83 ms game-frame gap in both runs (the new place's pages); the
  fade now shows black there, not a frozen view.
- What is left on a client: the new sections' own load work on main (their pages' resolve: decompression and the
  PC's texture and model conversion at load), 28 ms / 60 ms against the null-graphics server's 7 / 14 (a scratch
  timing of the pump's rounds on Windows: all of it in the world's update, 4-8 ms a round on the client against
  0.5-3 on the server; the yields to the reader take no time: the disc is not the limit there); the ring's
  restart (14 ms); the round trip before the commit and the confirmed-only ticks after it. Next steps, not built:
  the texture conversion off the main thread, or a prefetch of the next sections' disc ranges at the decision
  (32 ticks ahead) into memory.

**#37 (fork, pc/net/spectate.cpp; pc/net/prerace.cpp `PcNetDrawBlackUnderHud`).** A switch to a rider more than
20,000 units from the watched one (the stream focus's radius is 45,000: another zone) fades: the old view is held
while the picture fades to black (150 ms, in the game's transitions' layer under the HUD and the prompt), the choice
is noted at black (the camera jumps), the black holds until the new place's pages are in (the views' stream ready
and no stream pause; 3 pictures at least, 2 s at most), then a fade-in (250 ms) and a 600 ms cooldown. Presses while
it fades out move its target (no load yet); presses from the jump to the cooldown's end wait, the last one kept, and
act then. Near switches cut as before, with no cooldown. All of it is this machine's presentation (wall clock, first
runs only); the choice by tick, which the camera follows, is as before. Linux loopback: the fade to rider 1 (67,613
units away) at race tick 14,501, a test pick of rider 2 during the fade-out moved it (the jump at 14,510), picks at
14,512 and 14,530 waited out the cooldown (the last one, rider 2, already watched); 117 ms at black (3 pictures) on
Windows. Frames: ~/ssx/review/sp/.

**#40, round ST (2026-12-10): what is left at a commit, measured deeper.** Windows loopback as above (the -O0 client
with a scratch stall sampler on main; five rounds' builds on the same PC, so single runs vary by 10-20 %), the base
(fork c7df15d5) against this round:

| | commit 1 | commit 2 |
|---|---|---|
| client: the ring's start | 13.4 -> 9.0 ms | 12.3 -> 6.7 ms |
| client: the pump (within its frame) | 25.3 -> 37.3 ms | 52.3 -> 63.0 ms |
| client: settled after the commit | 42.3 -> 50.5 ms | 69.1 -> 74.6 ms |

- Changed: the ring's start hashes the static part on four threads (host/plat/rollset.c `PlatPageHashes`, the same
  hashes). Hashes 485 / 485, 0 bad, in both runs.
- The sampler at the commit frames (74-90 ms without a new game frame) splits the pump's work three ways: the PC
  renderer's terrain at resolve (`cPCBezierMan::PatchResolved`: `GfxEvalPatchGrid`, then `weld`, which alone held 17
  of 38 samples at commit 2 and 5 of 34 at commit 1); the stream's own decode and copies (`REF_decode`, `MEM_copy`, a
  few samples); and 30-50 % with the instruction pointer in ntdll and KERNELBASE on the stack, which looks like the
  rollback split's write faults: each arena page the load writes for the first time since the ring's start faults
  once (Windows' exception dispatch, the page copied, VirtualProtect). Not proven: the next step is to count the
  faults (`PlatSetConversions`) across a commit.
- Tried and dropped: a weld hash that grows with its points (2^15 buckets up to 2^21). The weld's share did not fall
  (17 of 46 samples at commit 2): the cost is the 27-cell search per boundary vertex itself, not long chains (and
  at -O0; the release's -O2 is several times faster there).
- Next steps, not built: (1) the terrain off the commit frame: PatchResolved only queues; grids built under a
  per-frame budget at the frame's end and on demand at a patch's first draw (the weld then runs in another order:
  renderer only, never the state). (2) The split's protection lifted for a commit's load: the ring restarts right
  after the commit and no rollback crosses it (the confirmed-only ticks), so those faults buy nothing; this needs the
  fault count first and a sync-test run. (3) The round trip before the commit and kSettleLock's 8 ticks after it,
  unchanged.

## 8. The Marathon's transitions (round MA, 2026-12-14; fork issue #63: measured, not changed)

The user's 0.7.2 test: moving through a Marathon's transition segments still stutters a little. Measured on Peak 1
(the descriptor of round MR: 2 humans, slot 0 the autopilot) with a scratch log of every game-frame gap (the wall
clock between two first-run frames) over 20 ms, by race tick, against the section commits, rider 0's location and
the music's song starts; the Windows runs at -O2 (the release's), D3D11 1280x720, hidden window, uncapped.

**What stalls: the section commits, and nothing else.** The multi-rider world (MODES_ONLINE.md 8, 18.6) commits four
loads in a Peak 1 run, all of them in the transition segments, two per station, decided by the leading rider:

| Commit (race tick, offline) | Sections | Where the leader is |
|---|---|---|
| 1 (11,729) | + 17 (station A) and 35, 37, 38, 39 | entering station A |
| 2 (13,988) | + 0 (Snow Jam), 40 | in station A, before its exit |
| 3 (27,675) | + 18 (station B) and 41, 42, 45 | entering station B |
| 4 (29,794) | + 1 (Metro-City) | in station B |

| | commit 1 | commit 2 | commit 3 | commit 4 |
|---|---|---|---|---|
| Windows offline: game frame gap | 50.9 ms | 77.2 ms | 53.7 ms | 62.3 ms |
| Windows offline: the pump (within its frame) | 30.1 ms | 58.5 ms | 35.2 ms | 43.6 ms |
| Windows offline: the picture interval | 102 ms | 78 ms | 53 ms | 62 ms |
| Windows client online: standing still (two frames) | 55.8 + 62.7 ms | 80.7 + 88.7 ms | - | - |
| Windows client online: the pump / the ring's start | 34.9 / 7.9 ms | 59.8 / 7.1 ms | - | - |
| Linux offline (null graphics): game frame gap | 51.4 ms | 71.4 ms | 60.6 ms | 57.8 ms |

- Elsewhere in the Windows runs no game frame took over 25 ms past the start (offline to race tick 31,000: 11 gaps
  over 20 ms, four in the helicopter's opening (20-32 ms), the four commits, three of 20-23 ms; pictures p50
  16.7 ms, p99 17.9 ms). The songs the stations
  now start (round MA, fork issue #56; AUDIO.md) cost no frame: a song opens its streams asynchronously.
- Online the client stands still for two frames at each commit: first the wait for the commit tick's confirmation
  (the client runs ahead of the server's confirmed ticks by its prediction lead, about a round trip, and no rollback
  may cross a commit: PcNetFreeRideLockFrom), then the pump, the ring's restart and the confirmed-only ticks after it
  (kSettleLock). 118 and 169 ms in all at commits 1 and 2 with a simulated 40 ms latency (jitter 10); more on a
  longer round trip. Hashes 516 checked, 0 bad.
- Linux only: one more gap at station B's exit (69 ms at race tick 28,805, no commit there), not on Windows: the disc
  over /mnt/c.

**Options (not built; the user's choice):**
1. *The run's sections loaded at its start* (Marathon only). A run's route is fixed, and Peak 1's whole route fits
   the raised pool (161 of 384 blocks after commit 4): its sections could load with the run's own load, behind the
   helicopter, and no commit would come in the transitions at all, offline or online (both parts of the online
   stall go). To check first: the sections' global world scripts and the missions' world-update scripts would run
   at the start (round FS1 / MW: particle systems, avalanches, the Big Challenges' objects), the load's length and
   the ring's size (arena high-water) with every section resident, and whether Peak 2 and All Peaks fit (All Peaks
   evicts: round SP's 11 commits); the state differs from today's (every machine alike).
2. *A cheaper pump* (round ST's next steps, RESIDENCY 7): the PC renderer's terrain at resolve off the commit frame
   (`cPCBezierMan::PatchResolved`: grids built under a per-frame budget), and the split's write protection lifted
   for a commit's load online. These shorten every commit (30-60 ms of the pump on Windows) but leave the online
   wait for the confirmation.
3. *Fewer, earlier commits*: the four loads as two (a station's commit taking the next course with it), halving the
   stalls; the pool has the room on Peak 1.

## 9. Each view its rider's sections; the route at the start withdrawn (round MST, 2026-12-15; fork issues #96, #63)

**#96: the cause.** The PS2 draws only active sections (the world view's state 6: FrustumIntersector's patch and
instance tests, the crowds, flag sets, conveyors, lens flares), and the career's `cSectionMan::load(B)` unloads every
section outside B's list and loads B's resident but inactive (state 5: collidable, not drawn) until
`cSectionMan::activate(B)`. So in a transition the career draws only what the two locations share (the transition
section). The multi-rider world activates every section a commit loads (`activateSection`) and keeps those no rider
needs (lazy eviction), and its commits follow the leading rider: every view drew the next course before its own
rider's Activate, the last location's sections and the other riders', wherever the courses' terrain overlaps. Measured
(All Peaks, 2 riders, a scratch log of each frame's frustum lists by section): station C before Ruthless Ridge drew
CRA3 (up to 72 patches, 209 instances) and station C's branch to location 9 (section 30: up to 187 patches), which
hang in the sky over the station; Gravitude drew station C (and its lens flare); station D drew DRA4 and the branch
to Peak 2's backcountry (32); DRA4 drew from station D. The skies (44-48) never reached the frustum lists.

**#96: the fix (presentation only).** Hooks `view_sections` / `view_sections_end` (src/main/ssxapp.cpp
`cGame::render`, host-only `PC_HOOK` lines around a view's draw): for view 0, every active section outside the shown
rider's career set (its location's list; in a transition, from its own Load to its Activate, only what the two lists
share; the skies and 43 always) is marked loaded for the draw and active again after it. Collision, residency and
streaming are untouched. Proof: the scratch log shows no drawn section outside the career set over an All Peaks run;
the state hashes are identical with and without it (63 field groups: 60,923 ticks of All Peaks, 35,643 and 33,183 in
the frame runs; rand.bx, the presentation's random, aside); frames of station C before Ruthless Ridge (software back
end, race ticks 33,900-34,700) lose the terrain hanging in the sky (the round's scratch backup, final/shots, local
only); a Peak 1 loopback (2,943 hashes, 0 bad) and a sync test with a scrambled BXrandom (K 8, 14,476 rollbacks)
passed. SSX3_WORLD_DRAWN=0 (a test): every resident section drawn, as before. Left: a view of an AI rider (a finished
player watching one: AI riders have no Section commands of their own, `sSim.cur` -1) and a split-screen second view
still draw every resident section.

**#63: section 8's option 1 built, measured and withdrawn.** A scratch build loaded a run's whole route at the load
barrier (`PcNetFreeRidePreload`: one commit before race tick 0 on every machine, pumped in at once, the global
scripts per section; a Marathon pool of 416 blocks: All Peaks' 38 sections estimate 396, 357 used; the patch is in the
round's scratch backup, final/reference, not for landing). The stutter went:

| Frame gaps over 20 ms in the run (Linux lockstep, null graphics) | before (0.8.2) | the route at the barrier |
|---|---|---|
| Peak 1 | 4: 33, 54, 31, 35 ms (the 4 commits) | 0 (the barrier: 126 ms) |
| Peak 2 | 6: 28-54 ms (the 6 commits) | 0 (187 ms) |
| All Peaks | 10: 31-60 ms (11 commits) | 0 (296 ms) |

A Peak 1 loopback passed (2,943 hashes, 0 bad; one commit, at tick 0, on server and client). **But it changes the
physics, so it is withdrawn.** A resident section collides whatever its state (the terrain intersect has no state
test), and the courses' terrain overlaps where the career never has both resident: on Peak 1, Happiness's run-out
before station A's Load gate overlaps station A's sections (35, 17), which the career loads only at that gate. With
the route resident from the start, rider 1 was deflected there at AI tick 11,231 (the hashes' first difference:
r1.pos, r1.ground) and rider 0, the autopilot, stayed stuck against that terrain for 14,000 ticks (frames: final/shots/
preload_physics; rider 0's own motion first differs at AI tick 11,611, the frustum lists there show 35 and 17).
The same overlap likely reaches today's world whenever a commit makes those sections resident before a rider's own
Load: in the 0.8.2 run rider 0 passed that spot 118 ticks before the leader's station A commit (AI tick 11,729), so a
rider about 2 s further behind the leader meets them resident (not reproduced in this round's 2-rider runs).

**What #63 needs next.** (a) Per-rider collision: the terrain intersect skips sections outside the querying rider's
career set (`sSim.cur` / `next`, simulation state, alike everywhere): a simulation change in src/ hooks (cBXNash's
terrain queries and the rider that asks), which would also close the trailing-rider overlap above; then the route at
the barrier is safe. (b) Physics-neutral: a cheaper pump (option 2), measured on Windows first (where the stall is the
user's; this round's Windows runs could not happen: the user's game ran throughout). Option 3 (fewer, earlier
commits) moves residency earlier too, with the same physics question.
