<!-- Published copy of the working note tracks/PLAN.md (privacy-scrubbed and regenerated): do not edit it here. -->

# Importing SSX (2000) and SSX Tricky tracks into SSX 3: implementation plan (v2)

*Round TP2, 2026-12-04. **v2, for the user's approval; uncommitted.** v1 was round TP1. The independent review is
REVIEW.md (private notes) (round TR1, approved, with changes, R1-R9). Appendix: REFERENCE_REVIEW.md (the npiriou/ssx3-decomp-more
review). No fork edits were made.*

**Tags.**
- **[verified]**: settled this round (TP2) by reading the fork's code or the user's discs; the source is given.
- **[V]**: verified by the review (TR1); the source is in REVIEW.md (private notes).
- **[D]** / **[C]**: checked in round TP1 on the discs / in the fork's code or notes.
- **[R]**: read in the reference project. **[L]**: read in GlitcherOG/SSX-Library, second-hand, and only the files
  listed in `refs/ssx-library/FETCHED.txt`. **[I]**: my inference.
- **[T0 question]** and **Q*n***: open; the step named next to it answers it (§10).

## v2 changes (what changed from v1, and why)

| # | Change | Why |
|---|---|---|
| 1 | **The seam is a pc/ "virtual location"**: the location record, its section-map row, its mode-map entry and the section-name binding, all filled from the package (§2.3). v1 worlds have **one course section and one sky section**; the host gets larger world block pools (§2.3, §3.5). | R1: `loadTrack` activates a *location* through a static map; row 22 loads one section and no sky. Default taken (single section). |
| 2 | **Location-keyed data outside the world file** is audited at T0b (script banks, avalanche data, records, title, ~30 readers). The overlay covers member paths inside retail bigs; the manifest has an `event_scripts` field; camera triggers are stream type 17, not a `.cam` file. | R2 |
| 3 | **Save isolation moves to T0b**, with a scratch memory card and a byte-compare save-diff gate. | R3: three score paths alias location 22 to Snow Jam; the visited bit is written. |
| 4 | **Three identifiers** per track: slug, engine name (≤ 15 chars, `[A-Za-z0-9_]`), title (≤ 31 chars). | R4: `fileName` is 16 bytes, filled by an unbounded `strcpy`. |
| 5 | **Format-recon rounds F1-F3** before the compiler steps that need them; a **28-row stream-type table**, already filled with ARA1's counts this round (§3.6). | R5 |
| 6 | **Identity and determinism rewritten (§6):** the sim id hashes the compiled, decompressed sim blocks + sidecar + a runtime sim-ABI version; the IR hash is only a cache key; a literal-only RefPack encoder; no numpy or libm transcendentals on sim paths; pinned Python; the cross-OS hash gate moves to T1; behaviours use the game's `fSinCos`; imported tracks are fully resident, with a gate; remasters and HD apply at run time in the renderer, never by recompiling. | R6 |
| 7 | **New milestone order** T0a → T0b → F1 → T0c → T1 → F2/T2 → F3/T3 → T4-T9 (§9). T1 drops "offline renders from the IR" and adds a path-independent descent. | R7 |
| 8 | **The file overlay has a specification** (§2.4): its layer, disc-identical completion, existence checks, member overlays, mount priority; gate: no mounts = identical file-access log. | R8 |
| 9 | **Data handling** (§8): a disc-derived package is never exported; test fixtures are synthetic; a fork check rejects game material under `tools/tracks/` and `pc/tracks/`. | R9 |
| 10 | **The user's answers** are folded in: SSX 3 physics (D8); the first playable is bare Garibaldi free ride at T1; Freestyle is solo; imported tracks stay selectable under `classic = 1`; host-only source forms are allowed where they help. | Decisions log |
| 11 | **Smaller fixes from the review's recommendations:** provenance tags corrected (BDHandler / SFHandler were never read); OG audio names need a table; `gari.pbd` has no player starts; the Tricky surface enum has 20 values; FE rows wait for D6 and a dev selector serves T0-T2; records and replays carry the slug and sim id; delivery to Windows players is decided at T8. | REVIEW.md (private notes) §2, §5, §9 |

## Decisions log

| ID | Decision | Answer or default | By | Date |
|---|---|---|---|---|
| D1 | Where the converter lives | **The fork, `tools/tracks/`** (it ships with the game: the sim id depends on its version) | coordinator default, user did not object | 2026-12-04 |
| D2 | How a track plugs in | **Option B: a standalone world through a pc/ virtual location (22)**, confirmed or dropped by T0b / T0c | TR1 + default | 2026-12-04 |
| D3 | Converter language | **Python** (standard library only on sim paths). An in-game C++ import behind the same IR is a later option (T8 revisits it) | default | 2026-12-04 |
| D3b | How Windows players run the converter | **Open until T8.** Proposed: a pinned embeddable CPython shipped with the game | deferred | 2026-12-04 |
| D4 | Donor SSX 3 objects for Tricky pickups, signs, gems | **Later**, decided by the user with screenshots (T5 / T6) | user, later | 2026-12-04 |
| D5 | Imported tracks under `classic = 1` | **Selectable.** | user | 2026-12-04 |
| D6 | Menu placement | **Decided** (FE_PROPOSAL.md (private notes) §7, the user's sketches): a 4th row "Track Packs" on Select Peak (single player and Multi Play) opens the Track Packs menu: tabs SSX 2000 / Tricky / Custom, a track, then a mode. Built in round FE2 (FE.md). Career and Conquer the Mountain stay out | user | 2026-12-05 |
| D7 | SSX-Library code | **None copied**; importers are written from our own prose notes and the discs. The README credit SSX-Library asks for is added | default | 2026-12-04 |
| D8 | Ride feel | **SSX 3 physics.** A per-track `tuning` block is the only knob | user | 2026-12-04 |
| D9 | Sections per world (R1) | **One course section + one sky section for v1**, with larger host-only block pools; multi-section (override of the map row) only if a track can't fit | coordinator default | 2026-12-04 |
| D10 | First playable | **Bare Garibaldi free ride at T1, terrain only.** | user | 2026-12-04 |
| D11 | Freestyle | **Solo** (one human, no AI). | user | 2026-12-04 |
| D12 | Source changes for the PC build | **Host-only forms in `src/` are allowed where they help**. The PS2 build stays byte-identical; pc/ is still preferred when it is as simple | user | 2026-12-04 |
| D13 | Online policy (rebuilds per release, the identity hash) | **Follows docs/online/DESIGN.md** (being revised in parallel). This plan keeps R6's identity and determinism requirements either way (§6) | default | 2026-12-04 |
| D14 | PS2-era limits (the 1,500 bound texture ids, world-cache pools, the 500-entry file table, buffers) | **Raised on the host whenever a feature needs it.**. The PS2 build stays byte-identical, the classic gate identical (or re-baselined with a reason), the change deterministic | user | 2026-12-05 |

## 0. Summary

**Goal.** SSX Tricky's 11 worlds, then SSX (2000)'s 9, playable in the PC port as SSX 3 events:
- Race against 5 AI riders, Freestyle (solo), and free ride;
- with SSX 3's riders, physics, tricks, HUD and results;
- built so that the same machinery serves online races, custom tracks and other games' tracks (On Tour, ...).

**The approach in five points:**
1. **A standalone world per track, behind a pc/ virtual location.**
   - SSX 3 can already load a world other than the mountain. With `bIsBamLocation == 0`, `cGame::loadTrack` opens
     `data/worlds/<fileName>.big` [V gameload.cpp:697-703].
   - EA used this for debug tracks: `cTrackFileMan::scanTrackIndex` (dead in retail) gives each listed file location
     22 with `bIsBAM = 0` [V]. SSX On Tour ships its events as standalone worlds the same way [V].
   - What decides which sections load is a static **location map**, not the file name. pc/ fills location 22's
     record, map row, mode and section names from the package (§2.3).
2. **Three stages.** Per-game importers read the user's disc into an engine-neutral **Track IR**; a native compiler
   turns the IR into SSX 3's world format plus a small sidecar; pc/tracks registers, serves and runs it. Custom
   tracks and other games enter at the IR.
3. **SSX 3's code runs the track:** collision, AI, rails, scoring, results, rendering. What SSX 3 lacks (boost pads,
   laps, time gates, scripted resets, teleports, movers) is a small typed **behaviour set** in pc/, driven by data.
4. **Determinism and identity from the first IR step:** a byte-reproducible converter, a sim id over the compiled
   sim data, behaviours on the race tick using the game's own maths, and headless gates at every step.
5. **Retail is untouched.** Nothing changes unless an imported track is selected. The PS2 build stays
   byte-identical and `classic_check.sh` keeps passing; the real memory card is byte-compared at every step that
   writes one.

## 1. Sources: the discs and what each game stores per track

### 1.1 The user's discs [D]

| Game | File in `builds/` | Serial (SYSTEM.CNF) | VER | sha1 | Size |
|---|---|---|---|---|---|
| SSX (2000) | `SSX (USA).bin` + `.cue` (one MODE2/2352 track) | SLUS_200.95 | 1.00 | `7820e8bca1ea6b8407295a90b2e75b173a16077c` | 669,223,968 |
| SSX Tricky | `SSX Tricky (USA).iso` | SLUS_203.26 | 1.00 | `32f2e711c3f6bf773137d8ab1f46e24dd41dc8c4` | 2,902,425,600 |
| SSX 3 | `SSX 3 (USA).iso` | SLUS_207.72 | — | (the project's known image) | — |
| SSX On Tour | `SSX on Tour (USA).iso` | ULUS-10042 (the **PSP** UMD) [V] | — | — | — |

- **The SSX (2000) image is raw 2352-byte sectors** (2048 user bytes at +24, Mode 2 Form 1). Stripping them gives a
  standard ISO 9660 image (`builds/x/tracks/ssx_og.iso`, gitignored). The importer accepts either form.
- **How a disc is identified:** the serial and VER in `SYSTEM.CNF`, then sha256 of the **member files the importer
  reads** (not the whole image, so a re-dump or a .bin / .iso difference doesn't matter). The manifest records them.
- **Other revisions** (Greatest Hits, PAL, Japanese) are unknown. The importer accepts only member hashes it knows
  and names the rest "unsupported revision" (Q1).
- **The On Tour disc is the PSP version.** Its `data/worlds/p1_*.big` standalone event worlds (`.xdb` / `.xsb` /
  `.xhm` / `.xsm`) are our closest layout reference for standalone worlds [V].

### 1.2 Per-track files [D unless tagged]

Every track member is RefPack-compressed (`10FB`); `tools/port/tex_convert.py` `refpack_decode` reads them.

**SSX Tricky.** One **COFB** archive per world, `DATA/MODELS/<CODE>.BIG`: ALASKA, ALOHA, ELYSIUM, GARI, MEGAPLE,
MERQUER, MESA, PIPE, SNOW, TRICK, UNTRACK, plus SSXFE (the front end). Garibaldi's 11 members:

| Member | Content | Confidence |
|---|---|---|
| `gari.pbd` (4.1 MB unpacked) | The world: player starts, Bezier patches (0x1C0 each), instances (0x100), particle instances, materials, material blocks, lights, splines and segments, texture flipbooks, models (prefabs), particle models, cameras, a hash table | Counts [V exact]: 3,885 patches, 3,393 instances, 942 lights, 169 splines, 542 segments, 648 models, 121 textures; **`player_starts = 0`** [V], so start lanes come from the AIP. Layout [R] tricky_assets.py; names match the Tricky decomp's `cCourseResolve_Common::Resolve*` symbols (refs/ssxdvd) |
| `gari.ssh`, `gari_L.ssh`, `gari_sky.ssh` | Textures, lightmap pages, sky textures (SHPS, "G278") | Magic [D] |
| `gari_sky.pbd` | Sky dome | [D] |
| `gari.ltg` | Spatial grid: per sub-cell lists of patches, instances, segments, lights; each instance list's gem tail is Showoff only | [V] round R3: importers/tricky/ltg.py, TRICKY.md §19 |
| `gari.ssf` | Collision meshes, sphere bodies, physics properties, effect slots and chains (the object logic) | [R] tricky_collision.py. SSX-Library's SFHandler is **not** in our fetched set |
| `gari.aip` / `gari.sop` | Race paths + AI paths with typed events / the Showoff variant | [R], [L] AIPSOPHandler |
| `gari.map` | A text map from EA's editor ("ColdFusion"): instance and object names | [D] text |
| `gari.adl` | Unknown | open (Q5) |

Elsewhere on the Tricky disc: per-world audio banks `DATA/AUDIO/<WORLD>.BIG` plus MUSIC / JUKEBOX / SPEECH; cameras
`DATA/CAMERA/*.CML`; course cards `DATA/TEXTURES/PS2LOAD.BIG`; flythrough movies `DATA/VIDEO/*.SSS`; race rules and
Showoff times in the executable `SLUS_203.26` [R tricky_race_settings.py].

**Tricky surfaces.** The enum has **20 values (0-19)** [L TrickyEnums.cs]. Garibaldi uses 9 of them (0, 1, 3, 4, 5,
9, 10, 17, 18) [V]. **Surface 0 "Reset" covers 622 of its 3,885 patches (16 %)** [V], so its meaning matters from
the first descent (§4.1).

**SSX (2000).** One **BIGF** archive per track, `DATA/MODELS/<TRACK>.BIG`: ALOHA, ELYSIUM, MEGAPLEX, MERQUERY, MESA,
PIPE, SNOW, UNTRACK, WARMUP, plus the front end `DATA/FEART/TRACK/BXFE3D.*`. Snowdream's members [V 11 members, all
`10FB`; no `.sop`]:

| Member | Content (second-hand unless tagged) |
|---|---|
| `snowdream.wdf` | World chunks on a grid: instances, Bezier patches (16 control vectors, 4 UV points, a lightmap point), lights, spline segments [L WDFHandler] |
| `snowdream.wdx` | The index: grid groups, materials, splines, model offsets [L WDXHandler] |
| `snowdream.wdr` | Models (strips) [L WDRHandler] |
| `snowdream.wds` | Unknown structs [L WDSHandler] (Q5) |
| `snowdream.wfx` | Effect slots and collision models [L WFXHandler] |
| `snowdream.aip` | Race line + AI paths with events [L AIPHandler] |
| `snowdream.map` | ColdFusion text map [D] |
| `snowdream.ssh`, `snowdreaml.ssh`, `snowdream_sky.ssh` / `.mdr` | Textures, lightmaps, sky [D] |

- SSX-Library's OG readers still have many `U0..Un` unknown fields, so OG is the riskier importer (T7).
- **OG audio bank names differ from the model names** (`MERQURY` / `PIPEDRM` vs `MERQUERY` / `PIPE`) [V]: the
  importer keeps a name table, never `<TRACK>.BIG`.
- Cameras are `DATA/CAMERA/*.CAM` / `.CM2`; the executable is `SLUS_200.95`.

### 1.3 What each game stores per track, and where it goes

The SSX 3 column names stream block types (`eBxStreamDataType`, include/world/worldcache.h; §3.6 has all 28).

| Kind | Tricky | SSX (2000) | SSX 3 target |
|---|---|---|---|
| Terrain (drawn and collided) | PBD patches + surface id | WDF patches | 1 Patch (power basis, TERRAIN.md); collision is tessellated from the patches (TERRAIN.md §7) |
| Object collision | SSF meshes, sphere bodies | WFX collision models | 12 CollideModel |
| Surfaces | 20 surface ids [L] | unknown | patch `m_sSurfaceType` (12 values) + SurfPropCache |
| Rails | PBD splines + segments, style, NonGrind | WDX / WDF splines | 8 Spline |
| Race / AI paths, start, checkpoints, finish, recovery | AIP / SOP (finish event 9, checkpoint 11, recovery keys 103-105) [R] | AIP | 14 AIPath (WorldAIP) |
| Instances, models | PBD instances + LTG mode lists, prefabs | WDF instances, WDR | 3 Instance, 2 Model |
| Materials, textures, lightmaps | PBD materials, SSH, `_L.ssh` 8 x 8 tiles | WDX materials, SSH, `l.ssh` | 0 Material, 9 Image, 10 LightPage |
| Lights | PBD lights | WDF lights | baked into instance colour (6 / 7 optional) |
| Sky | `_sky.pbd` / `.ssh` | `_sky.mdr` / `.ssh` | the world's sky section |
| Fog | unknown | unknown | open (Q6) |
| Particles, effects, object logic | SSF effect chains, particle models | WFX | 4 / 5 Particle*, 16 ColdSpell, or pc/ behaviours |
| Ambient / object sounds | `DATA/AUDIO/<W>.BIG`, SSF sound refs | `DATA/AUDIO/` (name table) | 20 AudioBank / cWorldSound (Q7) |
| Music | MUSIC.BIG / JUKEBOX.BIG | MUSIC.BIG | SSX 3's EA Trax (§5.3) |
| Cameras | `.CML` | `.CAM` / `.CM2` | 17 CameraFile, or none (§2.3) |
| Event rules | executable catalogue, LTG / SSF mode lists | executable | the sidecar's rules (§2.6) |

**Still to verify on the discs:** OG field layouts (T7), the ADL member (Q5), fog and course rules in both
executables (Q6, T5), and the coordinate frame: Tricky is plausibly cm with Z up like SSX 3 [V plausible]; OG is not
checked.

## 2. Target: how SSX 3 represents a track, and where an import plugs in

### 2.1 The mountain

- **One world, `DATA/WORLDS/BAM.BIG`.** Its members [verified, TP2, the user's SSX 3 ISO]: `bam.sdb` (32,780 bytes),
  `bam.ssb` (109,051,904), `bam.phm` (1,434,868), `bam.psm` (2,552,812), `serial.txt` (128). No `.cam` [V].
  - `bam.sdb` is the section database: a 0x50-byte header, **49** 0x58-byte section records (4,392 bytes in all),
    8 zero bytes (16-alignment), then the **183 BSP nodes** (0x60 each) and the **159 hull records** (0x44 each)
    [verified, F1: FORMAT.md §2; the hull table and every per-type count regenerate from the `.ssb`].
  - `bam.ssb` is a stream of 0x8000-byte `CBXS` / `CEND` chunks of RefPack data. A page's chunks concatenate into
    typed blocks: an 8-byte header with the type, a 24-bit size and the RID = `index << 8 | section` (MODELS.md §1).
- **Pages** [verified, TP2; F1]: 159 pages = 159 hulls = **one global page per section** (each of the 49 sections'
  own blocks sits in it) + **110 tree pages** on the sections' BSP trees, which hold only shared (0xFF) images and
  light pages; 6 global pages (TRANSP, the skies) carry shared images too. The shared section holds every image
  (6,203 blocks, 788 ids) and light page (623); no section has its own.
  - So a section's geometry, collision, rails and AI paths arrive together in one page; only textures stream
    separately, by the stream foci over the BSP [verified, F1: FORMAT.md §4 (Q9)].
  - Section pages are 15 KB (the skies) to **5,260 KB (CRA3)**; ARA1's is 4,980 KB.
- **The location map, not the file, picks the sections** [V]:
  - `loadTrack` calls `cSectionMan_activate(SectionMan, locationID, 0)` (gameload.cpp:723-724).
  - `activate` / `isLoaded` read the static table `cSectionMan_mLocationMap[location]` (game.cpp:837, 906): a
    section count, up to 6 back-end (BE) section ids, a sky id and a transport id. Location 0 (ARA1): BE 0, 37, 40,
    sky 44 (`ASKY`), transport 43 (`TRANSP`).
  - `cSectionMan::init` binds BE section ids to world sections **by name** (strcmp against the world's section
    names, game.cpp:680-697).
  - Only SKY-type sections reach `skyLoadComplete` (game.cpp:1319-1328).
- **Events:** the 23 records of `cBELibrary_locationDB` (`tBELocationDB`, 0x64 bytes: `locationName[32]`,
  `fileName[16]`, `bigfileName[16]`, peak, type, script id, difficulty) [C include/be/beintnewrace.h:267-272], the
  peak tiers in `cBELibrary_peakDB`.

### 2.2 Where an imported track plugs in

| Option | How | Verdict |
|---|---|---|
| A. Append to BAM (the reference) | A copy of BAM plus a section, leasing an event's slot | Rejected: ~113 MB copy per variant, shared-id collisions, template leakage, allocator patches anyway (REFERENCE_REVIEW E4-E6) |
| **B. Standalone world + virtual location 22** | `data/worlds/<engine name>.big` with its own sdb / ssb; pc/ fills location 22 | **Chosen** (D2), proven step by step in T0a-T0c |
| B'. Standalone world under a leased retail location | Inherits scripts, map row, sky, HUD | Only as a diagnostic in T0; brings back template leakage and record aliasing |
| C. pc/ builds the world in memory | No format writing | Rejected: reimplements resolve, collision setup and streaming |
| D. Convert at load time, in C++ in the game | No Python for players | Revisit at T8, behind the same IR |

### 2.3 The virtual location (R1, R2, R4)

As shipped, location 22 is EA's debug slot [V]:
- its map row lists **1 section, BE 49** (named `dbg`, type COURSE, not SKY); sky −1 falls back to 49, so **no sky
  loads**; transport −1;
- if no world section is named `dbg`, BE 49 binds to world section 0;
- its default mode is **Freeride** (`cSectionMan_mLocationModeMap[22]`);
- `setDebugLocationFile` copies one name into `fileName`, `bigfileName` **and** `locationName`, with no bounds
  (beintnewrace.cpp:134-141);
- 22 is also the section manager's "no location yet" value (`mBELocationID = 22`, game.cpp:704).

**pc/tracks owns all of location 22 while an imported track is selected,** filled from the package and restored on
leaving:
1. **The record:** `fileName` = `bigfileName` = the engine name; `locationName` = the title (written separately from
   the file name); peak (it picks the IRR bank and ambience; `setSky` defaults to peak A); type; script id;
   difficulty (0-2).
2. **The map row:** 1 course section, bound to the world's course section by name. **Its BE id is a retail event
   section of the event's kind** (race 0-4, e.g. `ARA1`; slopestyle 5-7; big air 8-10; half pipe 11-13), never 49
   `dbg` [verified, T0c: T0.md §8.3]:
   - path files (start points) load only below BE 22;
   - the ground's BE id feeds rider physics and the camera (`mGroundMaterial`: < 17, 11-13).

   The sky id is a SKY-type BE id whose name the world's sky section carries (e.g. BE 44 `ASKY`); transport −1.
   The world has its own section table, so reusing retail section *names* inside it is harmless.
3. **The mode map entry:** the event's mode (race / freestyle / freeride).
4. **The section-name binding:** by name, as the game already does.

This is a host-only data change at selection time (D12): no retail code path changes, and retail locations never
see it.

**Single section for v1 (D9).**
- Garibaldi's course section is estimated at **5-6 MB** [I: ARA1's per-type sizes scaled by Garibaldi's counts:
  patches x2.0, instances x1.1, models x0.7]. Retail's largest is 5.3 MB.
- The world cache's pools are 2 x 16 KB, 0 x 32 KB and **53 x 128 KB = 6.8 MB**; `getFreeBlock` has no empty
  check, so a dry pool is a crash (CAREER.md). `cSectionBlockAllocator::allocate` never fails either: a resource
  bigger than a block runs past it (T0c).
- **Done in T0c (D14):** the host's pools are 8 x 16 KB, 0 x 32 KB and **96 x 128 KB = 12 MB** (pc/tracks/pools.cpp,
  written at boot). A guard (hook `world_alloc`) stops the game, naming the resource, when one is bigger than its
  pool's block. Snow Jam's standalone world uses 49 blocks; classic_check is identical (T0.md §8).
- **The pool sizes come from a data table**, `cWorldMemoryMan_m_BlockMemType[3]`, read once by the
  `cWorldMemoryMan` constructor [verified, src/world/worldcache.cpp:276-278]. Larger pools on the host are a data
  write before boot, not a code change.
- Gate (T0c, T1): pool low-water marks through the world-cache counters (the `[tracks] world pools` line), and
  classic_check unchanged with the larger pools: passed in T0c.
- Multi-section worlds (a row with up to 6 course sections) stay available if a track ever exceeds the budget.

**Engine names (R4).** Each package has three identifiers, all checked by the validator:
- the **slug**, any length (`tricky.garibaldi`);
- the **engine name**: 1-15 characters of `[A-Za-z0-9_]`, unique among installed packages, never a retail name
  (`ARA1` ... `ESS3`, `dbg`, `BAM`, `DBG`, the section names of §2.1). It names the big and its members
  (`data/worlds/<name>.sdb` / `.ssb`). `scanTrackIndex`'s cut at the first `.` doesn't apply: pc/ never goes
  through it;
- the **title**: at most 31 characters, localisable.

**Location-keyed data outside the world file (R2)** [V unless tagged]:

| Item | Where | v1 plan |
|---|---|---|
| Event script filter table | `data/scripts/scdat.big\|data/scripts/scfilter<fileName>.dat` | None: a missing file gives handle 0, which the loader skips [verified ssxscriptengine.cpp:452-458] |
| Event script bank 1 | `data/scripts/scdat.big\|data/scripts/scdat_<fileName>.big` | None at first: a missing bank clears the slot [verified ssxscriptengine.cpp:2588-2590]. Whether the race then runs cleanly is a T0b question. Later: manifest `event_scripts` = `none` / `native` (a bank served as a member overlay) / `behaviours` |
| Avalanche data | `<fileName>%s` (avalanche.cpp:1130, 1209) | T0b audit row |
| Camera triggers | stream type 17 CameraFile; the `.cam` path in `loadTrack` is the non-streaming fallback (gameload.cpp:732) | Ship type 17 or none (F3) |
| Records, medals, rider bests | beintscore.cpp:202-203, 297-298, 651-652 rewrite 22 to ARA1 | Isolated (§2.5) |
| Visited bit | gamestate.cpp:790-793 | Isolated (§2.5) |
| Title on loading hints | `getLocationName1` (festateloadhint.cpp:662, 804) | The record's `locationName` |
| ~30 other readers | REVIEW.md (private notes) Appendix A: sound bank manager, soundsys, AI (computer.cpp:252, 1430; rider.cpp:697-717, 5463), map, pause, dirtysock, ... | The T0b audit table: each row inherit / pc/ hook / package data |

The T0b audit also greps `getLocationFile`, `getLocationName*`, `getLocationType`, `getLocationDifficulty`, readers
of `mBELocationID` that treat 22 as "no location", and tables sized 17 or 23. The table stays in the fork's notes and
is updated whenever a retail-side feature touches the location.

### 2.4 The file overlay (R8)

The game reads the disc by sector and parses ISO 9660 itself: RealCore's `CDVD_` / `FILEDEV_` / `FILESYS_` code
stays as is, and `host/plat/cdvd.c` serves the user's image by sector [C]. Its name lookup is EA's own
(`CDVD_initFileSystem`, `CDVD_findFileNumber`, `CDVD_hashname`, `CDVD_readFileEntry`); members of a big are found by
`BIG_locateentry` / `BIG_locateentryz` [verified, names in src/ealib].

**Specification:**
- **Layer: virtual extents.** Mounted host files get entries in the game's own file table with sector numbers past
  the end of the image. `cdvd.c` serves reads of those sectors from the host files. Everything above (FILESYS,
  ASYNCFILE, `cStreamMan`'s page reads, BIG lookups) runs unchanged. [I; T0a confirms the file table can take
  extra entries, or picks the next layer up, FILESYS open.]
- **Completion semantics identical to the disc.** Overlay reads take the same `sceCdRead` path, and the callback runs
  at the next scheduling point, so lockstep runs keep repeating.
- **Existence checks** answer for mounted files (`cTrackFileMan_checkLocation` and FILESYS opens).
- **Member overlays inside retail bigs** (`scdat.big|scdat_<name>.big`): where the `big|member` path is split is a
  T0a question. Not needed for v1 (`event_scripts = none`); specified before `native` banks are used.
- **Mounts:** an ordered list (packages, then mods), a conflict report when two mounts claim one path, and a
  file-access log. The mod manager (roadmap item 7) and HD packs reuse it.
- **Gate:** with no mounts, classic_check passes and the boot's file-access log is byte-identical to today's.

### 2.5 Results and save isolation (R3)

- **No imported-track run ever writes the retail save.** The three score aliases (22 → ARA1), the visited bit and
  every other location-keyed save write found by the audit are skipped for imported tracks (a guarded host-only form
  or a PC_HOOK at each site, D12). `cGameModeMan::raceFinish` already skips stats, ranking and rewards for locations
  ≥ 17 (gamemode.cpp:405), but that isolation is partial.
- **Imported-track records** go to `<save dir>/pc/tracks.*`: versioned, keyed by **slug + ruleset version**, and
  storing the **sim id** with each record, so a converter fix never mixes records from different geometry.
- **Replays and ghosts** store the slug and the sim id, and refuse to play on a mismatch.
- **Development runs** use a scratch memory-card folder.
- **Gate (from T0b on, every step):** finish an imported event, Next Event, quit. Byte-compare the memory card before
  and after: only `pc/tracks.*` may change. A Quick Play race writes no card by itself, so the gate also compares the
  save images the game would write (`generateSaveGame` / `generateSaveProfile`) against the same race on a retail
  location (T0.md §7).

### 2.6 What pc/ adds (layering per PORT_LAYER.md)

- **host/plat: the file overlay** (§2.4).
- **pc/tracks: registry.** Scans installed packages, checks their hashes, and shows "needs rebuild" (never a broken
  track) when a source disc is missing or changed, or after a converter update.
- **pc/tracks: selection.** Fills the virtual location (§2.3). The Track Packs menu (D6, FE.md) picks the track and
  mode; the development selector (an environment variable) stays for scripts.
- **FE (after D6).** Menus are LUI data banks (FE.LUI, OV.LUI); the map screen reads per-location picture records and
  course cards (ovstatemap.cpp:458, 776); loading hints read the title. Each screen is reached either through its
  data bank or a PC_HOOK, listed per screen when D6 is decided. One registry serves every menu (REFERENCE_REVIEW E7).
- **pc/tracks: rules.** Mode, laps or time limit, AI count, checkpoints and their bonuses, applied at the race-setup
  seams. The AI count is the game mode's `iNumberAI` after `cGameModeMan_initGameMode` [verified
  gamestate.cpp:548-553], so Freestyle's solo rule (D11) is a value there.
- **pc/tracks: behaviours** (§4.5), ticked from one PC_HOOK in the race update.
- **Setting:** `tracks = on|off`. Imported tracks stay selectable under `classic = 1` (D5); the classic gate never
  selects one, and retail events behave identically either way.
- **Source changes (D12):** pc/ first; a guarded host-only form in `src/` where it is simpler or the only route
  (score aliases, pool sizes, the map row). Each is registered (pc/hooks.tsv or the override list), and the PS2 build
  stays byte-identical.

## 3. Architecture: importers, the Track IR, the native compiler

```
user's disc ──► importer (per game) ──► Track IR ──► validator ──► native compiler ──► <name>.big + <name>.pctrk
 (read only)     tricky / og / ...      (cache key:   (rules,       (deterministic,     (in the user's cache;
                 custom: authoring       IR hash)      budgets)      literal RefPack)    sim id over the output)
                                                                                 │
                              pc/tracks registry ◄── sim id, full id ◄───────────┘ ──► game (virtual location)
```

### 3.1 Where code lives and in what language

**Converter: Python, in the fork's `tools/tracks/`** (D1, D3).
- Layout: `ir/` (schema, reader / writer, validator), `importers/{tricky,og,bam}/`, `native/` (the compiler and the
  RefPack encoder), `selftest/` (synthetic fixtures only, §8).
- **Determinism rules (R6.2):**
  - a pinned minimum Python (3.12; the development box has 3.12.3 [verified]);
  - standard library only on any path that feeds sim data: **no numpy** there;
  - **no libm transcendentals** (`math.sin`, `cos`, `exp`, `pow`, `atan2`) in sim derivation: our own
    implementations or tables. `+ - * / sqrt` in float64 are portable; float32 rounding goes through
    `struct.pack('<f')`;
  - no timestamps, absolute paths or dict-order dependence in outputs.
- It contains no game data and no tables copied from the discs; mapping tables (surfaces, AI keys) are our own code.
- **Players on Windows (D3b, T8):** proposed, a pinned embeddable CPython shipped with the game. The identity never
  depends on the language, so a later C++ import (option D) must produce the same native bytes.

**Runtime: C++ in the fork.** `pc/tracks/` (registry, virtual location, rules, behaviours, FE rows, isolation) and
`host/plat/` (the overlay). In `src/`, only registered hooks and guarded host-only forms (D12).

**Data: never in git.** Disc-derived files go to a user cache (`%APPDATA%\SSX3\tracks\` on Windows,
`$XDG_DATA_HOME/ssx3/tracks` on Linux). Development scratch goes to `builds/x/tracks/`.

### 3.2 The Track IR (schema 1)

A directory of a manifest and chunks.
- **`manifest.json`:** `schema` (semver); the three identifiers (slug, engine name, title); `origin` (game, serial,
  VER, sha256 of each source member read); `importer` (name + version); `license` (`user-disc-derived` | an author
  licence for custom tracks); `modes` with their rules; `event_scripts` (`none` | `native` | `behaviours`); `peak`;
  the chunk table (name, kind, sim / render class, sha256, size); the `unsupported` list.
- **Chunks:** little-endian binary arrays with a typed header, JSON for small tables. Units are explicit:
  **centimetres, seconds, radians, Z up**.
  - `patches` (16 power-basis float3 coefficients, corner UVs, lightmap rectangle, texture refs, surface, flags);
    `meshes`, `materials`, `textures`, `lightmaps`; `instances` (model ref, matrix, flags, baked lighting, mode mask);
    `collision` (triangle meshes and sphere bodies, a surface per face or part); `rails` (cubic segments, arc length
    in cm, style, initial state); `paths` (race line, AI paths, alternates, typed events in IR enums); `markers`
    (6 start lanes, checkpoints, finish, recovery anchors); `volumes`; `behaviours`; `sky`, `fog`, `audio`,
    `cameras`; `provenance` (a source id per element).
  - **A `native` hints namespace**, kept apart from the neutral fields, holds anything SSX 3-specific, so the IR
    doesn't drift silently towards SSX 3's shapes.
- **Canonical form:** sorted keys, floats as raw bits, no timestamps or absolute paths, stable element order. Two
  importer runs on the same disc give byte-identical chunks (a gate).
- **The IR hash is the cache key only:** it decides when to recompile. It is **not** the track's identity (§6).
- **Distribution:** a stored-zip form exists **for custom tracks only**. A disc-derived IR or package has no export
  or share path (§8).

### 3.3 Importers

- `importers/tricky`: COFB + RefPack → PBD, LTG, SSF, AIP / SOP, SSH, sky → IR; the executable's course catalogue
  (times) by address tables keyed to the known `SLUS_203.26` hash.
- `importers/og`: BIGF → WDF, WDX, WDR, WFX, WDS, AIP, SSH → IR; its executable for rules; the audio name table.
- `importers/bam`: retail SSX 3 sections → IR, **a test tool only**, and only for the kinds each step needs.
- Later: `importers/ontour` (the PSP disc); custom tracks (T9).
- Importers are written from our own prose notes and the discs, never by translating SSX-Library's C# (D7).
- Anything an importer can't map is **an error with the source id**, or an entry in the manifest's `unsupported`
  list that the validator shows. Never a silent default.

### 3.4 The validator

- Schema, units, finite floats, positions inside the world bounds, spline polynomials that evaluate inside their
  segment (E1).
- Every reference resolves; enums are total (the Tricky surface map covers all 20 values).
- The identifiers (§2.3).
- 6 start lanes; a finish reachable on the main path; every checkpoint on a path; recovery anchors along the route.
- **Budgets with real numbers:** section page size against the host pools; texture ids below the engine's reserved
  range: the world's images + light pages take the engine's bound texture ids, 0-1,499 on the PS2 (BAM: 788 + 623 =
  1,411; every other texture takes an id from 1,500 on, which is where the reference's lightmaps collided, E4)
  [verified, F1: FORMAT.md §5]; the host raises it when a track needs more (D14; FORMAT.md §8);
  ids per section.
- It runs after the importer and before the compiler. Custom tracks get the same checks.

### 3.5 The native compiler

**IR → `<name>.big` (BIGF) + `<name>.pctrk`:**
- `<name>.sdb` / `<name>.ssb` in retail layout (F1): a course section named after a retail event section of the
  event's kind (§2.3, T0.md §8.3), a sky section, and the shared
  section for images and light pages;
- RIDs from 0 in the track's own space;
- block types per §3.6;
- a **literal-only RefPack encoder** (deterministic and simple; the reference split its streams the same way). The
  identity hashes decompressed blocks, so a better encoder later changes nothing;
- the 0x8000-byte `CBXS` / `CEND` envelope enforced (E3);
- the sidecar `<name>.pctrk`: behaviours, volumes, rules, tuning;
- **a budget report** per track: section page size, pool blocks needed, heap estimate (48 MB heap), texture ids.

**Round-trip tests:** our own decoders (`model_convert.World`, `terrain_convert.py`) read the output as they read
retail, and reproduce the IR for the kinds emitted.

### 3.6 The 28 stream types: counts on ARA1 and the v1 decision (R5)

Counts [verified, TP2]: a scratch script over the user's SSX 3 ISO with `tools/port/model_convert.World`, counting
blocks by `RID & 0xFF`. "ARA1" is world section 8 (one page); "sections" = how many of the 49 sections have the type.
The names come from On Tour (worldcache.h); retail's resolve uses type 18 as an anchor table (same header). F1
re-counted every row with `tools/tracks/sdb.py` (same counts) and described types 13-18 and 22 (FORMAT.md §6).

| Type | Name | ARA1 blocks (KB) | BAM total | v1 plan | Step |
|---|---|---|---|---|---|
| 0 | Material | 130 (2) | 2,575 | emit | T1 |
| 1 | Patch | 1,913 (807) | 30,644 | emit | T1 |
| 2 | Model | 963 (1,611) | 10,644 | emit | T2 |
| 3 | Instance | 3,052 (1,683) | 41,113 | emit | T2 |
| 4 / 5 | ParticleModel / ParticleInstance | 7 / 7 (3) | 141 / 141 | omit if the strip test passes | T5-T6 |
| 6 / 7 | RealTimeLight / HaloLight | 190 / 128 (30) | 1,962 / 1,679 | omit (lighting baked) if the strip test passes | T6 |
| 8 | Spline | 171 (117) | 2,659 | emit (rails) | F2 / T2 |
| 9 / 10 | Image / LightPage | 0 own; all in the shared section | 6,203 / 623 | emit, shared section | T1 |
| 11 | VisCurtain | 17 (3) | 167 | may be absent (T0c strip test: no change) | F3 |
| 12 | CollideModel | 285 (309) | 4,616 | emit | F2 / T2 |
| 13 | IcePick: the world audio file (instance-audio records keyed by instance RID) | 1 (58) | 49 (one per section; 6 are the 16-byte empty form) | emit as found; the 16-byte empty form when the import has no world audio | F1 done |
| 14 | AIPath: the path file (AI and track paths, checkpoints, start points); RID index 0 = default, 1 / 2 = challenge variants | 3 (61) | 147 (three per section) | emit: **the free-ride start is its type-2 start point 1** (Q10); T1 needs a minimal file | F3 / T3 |
| 15 | WorldPainter: 2-D painted layers (music, mix, ambience zones; light regions) | 1 (23) | 49 (one per section; 6 are 8 zero bytes, dropped) | emit as found; 8 zero bytes when none | F1 done |
| 16 | ColdSpell (world-script cache); +0xC must equal the sdb checksum | 1 (100) | 49 (one per section; the skies' are zero, dropped) | empty or behaviours | F2 |
| 17 | CameraFile | 1 (6) | 20 | emit or none (§2.3) | F3 |
| 18 | NISTable: the anchor table, 18 instance-RID slots (podium, NIS placements) | 1 (<1) | 49 (one per section, 72 bytes each) | emit; slots -1 or the import's own instances | F1 done |
| 19 | Mission | 0 | **0** | omit | — |
| 20 | AudioBank | 2 (154) | 98 (two per section) | the peak's bank for v1 (Q7) | T6 |
| 21 | Radar: the HUD's course-progress bar (T0c strip test) | 1 (6) | 11 | emit when the bar is wanted; may be absent | F3 |
| 22 | Avalanche: cookie 0x2BEEF00 + a stream laid out by the scripts' avalanche list | 1 (empty) | 49 (one per section; 42 empty, 7 with data) | omit or empty (an empty block still resets the avalanche: FORMAT.md §6.6); strip-test in T0c | F1 done |
| 23-27 | Model / RGB / Coord / Normal / UV buffers | 0 | **0** | omit (absent on the disc) | — |

- Types 13, 14, 15, 16, 18, 20 and 22 appear in **every** section, sky and transport included: they are per-section
  tables the engine may expect. Until F1-F3 explain them, the compiler emits a minimal form. F1 found the disc's own
  minimal forms (TRANSP and the skies): type 13 16 bytes (count 0), 15 8 zero bytes, 16 zero (dropped), 18 all -1
  slots (the skies; TRANSP sets slots 5 and 6), 22 empty (FORMAT.md §6).
- **Strip tests** (T0c) answer "what happens when type N is absent" cheaply: repack ARA1 with that type removed and
  ride it. **Done (T0.md §8.4):** with 13, 15, 21, 11, 17, 18, 22 or 20 absent, the race runs with no fault and
  its tick log is unchanged (3,000 ticks; 17 and 18 to the finish). 15 changes the lighting, 21 removes the HUD's
  progress bar, and 17 changes the camera behind the results screen.

### 3.7 Converter rules (from the reference's errors, REFERENCE_REVIEW.md §3)

1. Units declared per field, converted only at the importer boundary (E1).
2. Every enum through a total, reviewed mapping table with a status column (verified / provisional) (E2, E15).
3. The writer enforces every reader limit, checked by a round-trip decode (E3).
4. A track's own id space; no copies of retail containers (E4, E5).
5. Nothing inherited from a template event without a manifest entry (E6).
6. One registry for all menus (E7).
7. A behaviour's flags and lifecycle defined in one place (E9, E10).
8. A headless gate for every claim (E12).
9. Determinism rules (§3.1) on every sim path.

## 4. Gameplay

### 4.1 Physics and surfaces (D8: SSX 3 physics)

- SSX 3's rider physics run unchanged; Tricky and OG friction and speed values are not carried over.
- **Surfaces:** each source surface id maps to an SSX 3 surface record through `importers/<game>/surfaces.py`,
  total over the source enum (20 values for Tricky). A track may override per patch or region in its manifest.
- **"Reset" and "NoCollision"** become IR flags (reset-on-contact, non-collidable), not borrowed surface numbers.
  Reset covers 16 % of Garibaldi, so T1's descent exercises it.
- **Feel risk:** the courses were built for their own speeds and jumps. Measure first (a scripted descent logs speeds
  and airtimes per segment); then a per-track `tuning` block (a speed scale on boost volumes, surface overrides) is
  the only knob. Global physics never change.

### 4.2 Rails, boost, tricks, uber

- IR rails become type-8 splines with SSX 3's rail flags; source styles map to SSX 3 rail surfaces; NonGrind segments
  become inactive rails a behaviour can switch on (Mesa's rails 87 / 88 [R]).
- SSX 3's adrenaline, boost, tricks and ubers apply as they are.
- Tricky pickups and gems: IR `pickup` volumes, compiled to SSX 3 pickup objects where one exists (donor objects,
  D4, compiler-side only).

### 4.3 Race logic and modes

- **Start:** 6 start lanes from the AIP (Garibaldi's PBD has no player starts [V]). The 6-rider grid is the game's own.
- **Checkpoints and finish:** IR markers compiled to WorldAIP events; results, standings and replay come from SSX 3's
  finish flow.
- **Event scripts (T3, not T5):** SSX 3 events run Luno script banks per location. Everything retail scripts do for
  an event (start sequence, gates, ambient objects) comes from pc/ behaviours or is confirmed unnecessary, per the
  manifest's `event_scripts`.
- **Laps (Tokyo, OG circuits):** a `lap` rule with a counted gate; the finish fires on the last pass.
- **Freestyle (D11): solo**, as in Tricky's Showoff. SSX 3's slopestyle scoring; the time limit from the source
  catalogue; SOP time gates become `time_gate` behaviours. AI count 0 through `iNumberAI` (§2.6). Whether slopestyle
  scoring and results take 0 AI cleanly is a T5 check. Medals by score (the user, 2026-12-05): Tricky's own Showoff
  thresholds exist (SLUS_203.26 0x335370 and Pipedream's constants in 0x16BAA8; FREESTYLE.md 7.2); Untracked runs
  SSX 3's Happiness Jam rule (game mode 6, event 5: a 1v1 against the peak's rival, 300 s; FREESTYLE.md 7.3). Both
  found by T5F3, **built by T5F4** (FREESTYLE.md 8: importer / compiler 18, IR 1.13, behaviour member 7; the medal
  and the track's bests in pc/freestyle.txt; the solo pre-event states the goal and the clock). Round T5F5: the clock
  at 0 is SSX 3's DNF (the user's decision), the results' replay keeps the run's clock, the crash on Quit fixed
  (FREESTYLE.md 11); T5F5b: an imported grind rail takes handplants by its SSX 3 surface (importer 30, 11.6).
  Round T5F6 part 1 (importer / compiler 31, IR 1.24, behaviour member 15; FREESTYLE.md 12): a snowflake's box turns
  with it as Tricky's does, the cut-out panes break (box triggers no longer solid), the poles keep Tricky's collision,
  SSX3_CTL on Linux; part 2 (T5F6B, importer / compiler 32): the shatter twins undrawn (the glass flicker), Tricky's
  sorted translucent list, a ridden handplant (Circle) (FREESTYLE.md 12.6-12.7). Round T5F7: that list checked by
  frames on all 11 courses, both back ends (TRICKY.md 35: Tricky's list 2 writes depth too), a snowflake taken under
  the sync test (FREESTYLE.md 13).
  Round T5F8: the user's replay crash fixed (the console's `spectral` / `warp` made at AI ticks and again in the
  replay; fork 4e399140, docs/port/CONSOLE.md); the shortcut gates' glass open (TRICKY.md 34).
- **Free ride:** location 22's default mode [V]; 0 AI, no timer. **A standalone single event (round FR1, [V]):**
  SSX 3's free ride while ridden, presented as its points challenge: the points HUD (points top right, a clock
  counting up), the race music past its intro at the run's start, a finish overlay and one-rider results (time,
  points, Restart, Quit), the single events' pause menu, Quit back to Track Packs; Conquer the Mountain's free ride
  unchanged (FREERIDE.md).
- **Objects per mode (round R3, [V]):** one world per mode (`_F`, `_R`, `_S`, COMPILER.md §7.6). Tricky's gem tail
  (the LTG) and its bit-31 patches (the yellow ramps) are Showoff only, its boosts Race only, a rail grindable
  where it is drawn (the user's rule A); RECON_MODES.md (private notes), TRICKY.md §19, COMPILER.md §16.
- **Respawn:** recovery anchors from source recovery regions (Tricky AIP keys 103 / 104 / 105), reset volumes (with an
  optional delay, as in Alaska's rivers), reset surfaces. Gate: a scripted "ride off the course" run recovers within
  N seconds with no reset loop (E13).

### 4.4 AI for 5 riders

- SSX 3's AI reads the compiled WorldAIP through the explicit key table (REFERENCE_REVIEW §4); Tricky's and OG's AI
  code is not imported.
- **Location-specific AI branches** (computer.cpp:252; rider.cpp:697, 717, 5463) take their defaults for location
  22. Per-track AI tuning (speed profile per path region and difficulty) comes only through the manifest.
- Gate: 5 AI finish a headless race within a time window; none stalls more than N s.

### 4.5 Behaviours (what SSX 3 lacks, implemented once in pc/tracks)

`force`, `boost_pad`, `lap_gate`, `time_gate`, `reset` (immediate or delayed), `teleport`, `toggle_rail`, `mover`
(an instance along a spline: trains, cables), `animated_collider`, `breakable`, `counter`, `pickup`, `sound_emitter`,
`particle_emitter`.
- Each one: typed parameters, a lifecycle (race start, tick, finish, restart, quit), a unit test, a headless scenario.
- **Maths:** float32, the sim's compiler flags, and the game's own functions for trigonometry (`fSinCos(float* s,
  float* c, float angle)`, used across 34 files of src/ [verified]). Never host libm transcendentals.
- Tricky's SSF effect chains are translated by the importer into behaviours plus simple trigger → action wiring. A
  chain that doesn't fit goes on the `unsupported` list, not into a hand port (E11, E14).
- Order of work: passages and shortcuts (teleport, breakable walls), time gates, moving colliders, then decoration.
- **Status (round R2A2B, 2026-12-05):** SSX 3's own objects first: the chains that SSX 3's world scripts can express
  (AnimObject / AnimDelta / AnimCombo, TexFlip, UVScroll, Debounce, State, signals, waits, hide) are compiled into
  the course's type-16 file (IR 1.7, importer / compiler 12: TRICKY.md §18, COMPILER.md §15, WSCRIPT.md §8), and an
  animated collider is SSX 3's instance carrying its own record. pc/tracks keeps reset volumes, forces, LapBoost /
  ZBoost / TubeEndBoost, the lap gate and the doors' `anim` toggle; Cracked, Flags, Movie, CrowdBox, MeshAnim,
  pickups, sounds and particles stay `unsupported` (R2b / R2c).
- **Status (round R2B, 2026-12-05):** the hit effects (IR 1.9, importer / compiler 14: TRICKY.md §20, COMPILER.md
  §17): MeshAnim (`MakeMeshAnim`, the shatter twins kept hidden), State, Counter (`MakeCounter`, signals 500-502) and
  Tricky's slot 4 as the expire script are SSX 3's own; hit-only meshes report to the collide script (flag 2). The
  one `breakable` with a strength, Tricky's Cracked node (Megaplex's 20 glass panes), is pc/tracks/hits.cpp: a
  per-tick ring, the contacts from the rider's object test and its touchdowns on the glass, the crack and break
  scripts run through cWScriptMan. Flags, Movie, CrowdBox, pickups, sounds and particles stay `unsupported` (R2c).
- **Status (rounds R2C / R2C2, 2026-12-05):** Tricky's course sounds (IR 1.11, importer / compiler 16: TRICKY.md §22,
  COMPILER.md §19, IR.md §22): the course bank (EA BNKl v5, SSX 3's format) whole in a `.bnk` member on bank slot 8,
  script sounds as PlayAudio, the ADL's hit sounds; the host's SPU2 RAM raised to 4 MB (AUDIO.md, FORMAT.md §8); the
  panes' crack sound; Pipedream's 24 targets count (hit-reporting boxes, pc/tracks/hits.cpp) and the Counter plays
  sound 82. Open: the ADL's ambient emitters and the swap banks, the crowds (CrowdBox read: TRICKY.md §22.6), the
  show's fire particles, Flags, Movie.
- **Status (round R2D, 2026-12-06):** importer / compiler 17, IR 1.12: the crowds (CrowdBox: CROWD.SSH's 16 images
  animated per instance, pc/tracks/crowds.cpp), the ADL's ambient emitters with the crowd bank (slot 9) and the swap
  banks (slot 27) through pc/tracks/sounds.cpp, the sound seam's presentation scope (R2C2's sounds no longer undone
  by rollback); TRICKY.md 22.6-22.11. Open: the crowd's reaction (CROWD.INF), id 102's rider-picked swap, Merqury's
  id 122 (22.9), the show's fire particles, Flags, Movie.
- **Round G2 (2026-12-06):** R2C2 / R2D's "second race" fault in `cSpinControl_isGrabPlaying` was a descriptor race's
  results replay leaving the race's path (pc/net: the unpinned attributes, the per-rider AIrand streams outside the
  replay frames), retail and imported tracks alike; fixed in pc/net/race.cpp (online/RACE.md §12). Track Packs races
  from the front end were never affected: a Track Packs Megaplex race's replay (the autopilot, -O2) equals the race in
  each of 13 loops (18,135 ticks), no fault.
- **Round R2E (2026-12-06):** importer / compiler 19, IR 1.14, behaviour member 8: the forces act on the riders
  Tricky's test picks (the world boxes overlapping, then the rider's sphere, 100 x the character's scale, against the
  object's box faces or mesh; LapBoost the boxes alone), ZBoost's catch held to the target height in the rollback ring,
  and a caught rider's wipeout ended as Tricky's 0x11cae8 call does; the 150 cm force margin and ZBoost's column are
  gone (TRICKY.md 23). Megaplex's air-shaft stall (FREESTYLE.md 6.3) is fixed; the tube lifts once per pass.
- **Round R2F (2026-12-06):** importer / compiler 20, IR 1.15; the behaviour member is unchanged. Tricky's particle
  emitters (effect record 2) are decoded: SSX 3's tParticleData less three words, the same setup (TRICKY.md 24). They
  are ported as a `.ptc` member run by SSX 3's own static-emitter code (pc/tracks/particles.cpp, hook
  `track_particles_render`), presentation only. What fires them:
  - the gems' burst (pc/tracks/race.cpp `Pickups`)
  - Pipedream's show (36 fires from the stands' output script)
  - the scripts' and hits' prop effects
  - the props' endless emitters

  Open:
  - **the draw**: the sprites are clipped at the hook point (TRICKY.md 24.6), so nothing shows yet
  - the boosts' particles (type-17 / 18 chains)
  - the PBDs' particle instances and models (T6)
  - a CollideEmitter at the hit's contact
  - Flags and Movie (TRICKY.md 24.5)
- **Round R2G (2026-12-06):** importer / compiler 22, IR 1.17, behaviour member version 11 (TRICKY.md 25).
  - **The particles are on screen.** The draw was right (frames: play/review/r2g/). R2F's test fired a burst behind
    the camera, and no gem was ever taken.
  - **The gems are taken again.** Their spin node (R2A2A) cleared the drawn bit the pickup test asked for. A gem is
    now live while drawn by the world or by a live node. It is taken by Tricky's own test, the forces' sphere against
    its box. Its death replaces its node with a dead node, as Tricky's factory does.
  - **Movie (23)** is Tricky's jumbotron: each billboard plays DATA/VIDEO/J<course>.SSS (128 x 64, 4-bit, 15 fps
    [I]). **Flag (13)** waves the flag object's own mesh. Both were read, not ported (TRICKY.md 25.4, 25.5).
  Open:
  - Movie's texture target and an animated host texture
  - Flag's wave (0x144e48)
  - a hit-fired burst on screen
  - the rest of R2F's list
- **Round R2H (2026-12-06):** importer / compiler 24, IR 1.19 (TRICKY.md 26). Presentation only.
  - **Flags wave** as Tricky's 0x144e48: each `Flg_*` object is drawn as Tricky's 8 x 2 grid from its own model,
    moved by Tricky's sine rule each presented tick (Elysium, Megaplex, Mesa, Snowdream: 119 flags).
  - **The jumbotron plays:** the course's DATA/VIDEO/J<course>.SSS (DXT1, not 4-bit: TRICKY.md 26.2) is decoded at
    convert time into a `.scn` member; a host texture shows the next frame every 4 ticks on every screen (Aloha,
    Elysium, Garibaldi's 8, Megaplex, Merqury, Mesa, Snowdream).
  - **The boosts' particles** fire when a rider hits a speed or trick boost (Tricky's static-object test).
  - **The solo results title** reads "<track> - SHOWOFF" (Tricky's name for the event).
  Open:
  - the boosts' gameplay (records 17 / 18: speed, trick points) and State 2
  - the movie state bytes +21 / +23 (renderer slot 480) [I]
  - the rest of R2F's list (the PBDs' particle instances, a CollideEmitter at the hit's contact)
- **Round R5 (2026-12-06):** importer / compiler 26, IR 1.21, behaviour member 12, .ptc 3 (TRICKY.md 28).
  - **The boosts work.** Tricky's records 17 / 18 set its power-up timers (+308 speed, +312 trick; s) to the larger of
    the two; SSX 3 kept that mechanism (mPowerUpBoostTimer / mPowerUpTrickTimer). The boosts are now pickups (IR
    `effect`), taken in the tick by R2G's test (one test: R2H's presented-tick test is gone), by a rider in Tricky's
    states (ground, air, rail; not past the finish), once (State 2 kills it), by humans and computers alike.
  - **The top speed:** rider rule `powerup_keeps_top_speed` false (hook track_powerup_speed): a speed boost rides at a
    full bar's top speed, as Tricky's cap does while +308 runs.
  - The gems follow the same rider rule (a wiped-out rider no longer takes one).
  Open:
  - SSX 3's own tuning kept: spin x 2 (Tricky x 1.6), the bar not burning, the add, the landing rule (TRICKY.md 28.4)
  - Tricky's HUD message (115) for a human's boost; whether its computers steer for boosts (R4 / R4C)
- **Round R4D (2026-12-06):** importer / compiler 28, IR 1.23, behaviour member 14 (TRICKY.md 30).
  - **Tricky's rail spheres:** Tricky's railslide has no low-speed exit either; it meets objects on a rail with the
    board's spheres (mask 3, 0x10c000), SSX 3 with its body's (22). Rider rule `rail_body_spheres` false (hook
    track_rail_spheres): Elysium's rail no longer holds the autopilot human (rules on). Mesa's passive railslide
    (a plain low point) stays: Tricky's rail has no exit for it either.
  - **Merqury's G1 pit:** the sewer's brick wall breaks when its trigger is hit, as in Tricky; the importer now
    translates a MeshAnim's start velocity (0x1466b8), so the trigger's chain is emitted.
  - **The stuck rule's end** (0x139ab8): computers only; its control states 19-20 tail is not ported (no SSX 3
    counterpart found).
  - **The reset and path rules stay held:** with both on the autopilot human is slower on several courses (30.5).
  Open:
  - the held rules (a gate over more seeds, or the courses' own lines); Tricky's skill switch (0x13a220)
  - the stuck rule's control states 19-20; Merqury's other record-5 chain (instance 4212)
- **Round R2I (2026-12-06):** importer 29; IR 1.23, compiler 28, behaviour member 14 unchanged (TRICKY.md 31).
  Presentation only: the tick logs of the 11 courses' races are R4D's.
  - **The crowd's reaction:** Tricky's crowd system is SSX 3's cCrowdSys (CROWD.INF and the cheers' `.eam` files are
    the same bytes on both discs). Tricky's crowd emitters are now crowd objects of it (as 0x22bf60 makes them), its
    instances play Tricky's crowd bank (slot 9, now with the cheer patches 16-18), SSX 3's rider code asks for the
    cheers by Tricky's own thresholds, and the crowds' excitement is (the view's current cheer + 4) & 7 for the
    local humans in range (crowds.cpp; R2D counted a computer in slot 1).
  - **pc/tracks' statics over 64 KB on the heap:** sounds.cpp 451 -> 10 KB, hits.cpp 135 -> 6, results.cpp 132 ->
    52, race.cpp 115 -> 77 (sRace 87 -> 49); pc/ static data 1,323 -> 635 KB, about 690 KB more room below the arena.
  Open:
  - CrowdBox's 7 in the race object's state 1 (the state not identified, 31.2)
  - id 122's 2D voice when 0x32de88 is 4 (a front-end mode [I], 31.3); id 102's rider chants (the rider word +272
    and the chant banks, 31.4)
- **Round R2J (2026-12-06):** importer 35; the compiler and the IR unchanged (TRICKY.md 36). Presentation only: the
  races' tick logs are unchanged. The play-test (PLAYTEST_USER_1.md (private notes) M):
  - **The jumbotrons' slats:** a UVScroll of mode 2 turns its scroll round after each on phase (Tricky 0x1422e0); the
    importer dropped the mode, so the slats slid one way and showed two ads cut together. Now SSX 3's Type 2
    (PingPong), on the 7 courses that use it.
  - **The flare smoke:** Tricky's particle program clamps a particle's alpha to 0..255, SSX 3's does not; Snowdream's
    darken smoke went black where its alpha fell below 0. The host clamps the alpha for Tricky's emitters
    (`GfxSetParticleAlphaClamp`, every course).
  Open: the flares' pink glow and star are Tricky's LensFX on lights flagged 0x10 / 0x20 / 0x40 (7 courses, 561
  lights; 36.3). Its draw (0x1cc190, 0x1ea520) is not read and the lights are not imported: the next round.
- **Round R2K (2026-12-06):** importer 37, compiler 37, IR 1.29 (the lens chunk), member `.lfx` 1 (TRICKY.md 38,
  IR.md 37, COMPILER.md 34). Presentation only: the races' tick logs are unchanged. The play-test
  (PLAYTEST_USER_1.md (private notes) Q):
  - **Tricky's LensFX on lights:** the ring, the glow and the star Tricky draws at its flagged lights (576 lights in 8
    worlds: Snowdream's flares and lamps, Merqury, Mesa, Megaplex, Aloha, Elysium, Untracked, TRICK). The rules come
    from Tricky's code (0x1cc190: sizes, the k^4 growth towards the view's centre, the turn, the fade; 0x1ea520: the
    depth test) and its world table (the alphas, the size bases, the depth limit).
  - pc/tracks/lens.cpp draws it on SSX 3's own lens machinery (the light halos' state and depth reads, view sprites
    re-projected at an uncapped frame rate), from a new hook after SSX 3's light halos.
  Open:
  - the gather tests every flagged light rather than the LTG's visible sub-cells (the same lights [I], 38.2)
  - Aloha's 19 near-black lights normalise to full red as in Tricky's code (38.1): the user's Tricky can confirm
- **Rounds T5F9 / T5F10 (2026-12-06):** importer 38, compiler 38, IR 1.30 (T5F9's 36 / 36 / 1.28, rebased onto R2K
  in T5F10); the behaviour member, pc/ and host/ unchanged (TRICKY.md 37).
  - **Delayed breaks:** a hit chain's steps after a wait are a MakeDebounce for the wait plus the owner's expire
    script, which SSX 3's Debounce runs when it ends. The state is rollback-safe and replays. Elysium's 56 half-pipe
    panes now shatter. Merqury's highway and globe triggers and Mesa's fireworks trigger are emitted.
  - **Solid records:** hits on records whose hit chain translates now run that chain (IR `report`, surface flag 2),
    on 8 courses.
  - **The compiler** binds the expire script on the hit carrier.
  - **The carriers' places (T5F10):** a carrier's nodes take its drawn model's mesh nodes' matrices, as Tricky's
    object test places a part (0x25bf48; TRICKY.md 37.5). Aloha's 24 shortcut-cover wedges, Merqury's 3 stone
    gargoyles and a Megaplex bumper now collide where they are drawn; an autopilot rider meets an Aloha cover.
  - **Checks:** sync test, replay and Windows = Linux across Elysium's breaks; the other courses' races unchanged.
  Open: the cover's break not yet seen by frame (the camera's rider never reaches a cover; 37.6). M4: which course
    the user's gates were on is still asked (answered in T5F11: Aloha's red and blue gates).
- **Round T5F11 (2026-12-06):** importer 39, compiler 39, IR 1.30 (no schema change); the behaviour member, pc/,
  host/ and src/ unchanged (TRICKY.md 39). The user's gates were Aloha's red and blue shortcut gates (M4 answered).
  - **The gates:** a hit chain's event record (21) runs the SSF event's records (BreakLogo<N>: the logo restoring,
    its broken twin's MeshAnim). The 43 red and blue gates on 7 courses and Pipedream's 8 break walls now break.
  - **The balloons:** a box record's surface on every model node (Snowdream's balloons reported no hit); a solid
    object whose hit chain makes it dead or restoring at once lets the rider through, as Tricky's object test reads
    the solid bit after the hit chain (Snowdream's 14 balloons, Mesa's 25 fences and 14 hole covers).
  - **Checks:** a red and a blue gate break by frame; the balloon pops (log: sound, bursts, the rider flies on); sync
    test, replay and Windows = Linux across a gate and the pop; the other races unchanged but Mesa's hole cover.
  Open: the balloon's pop not seen by frame (PLAYTEST_USER_1 R2).
- **Round T5F12 (2026-12-06):** compiler 40; importer 39, IR 1.30 (no schema change); the behaviour member, pc/, host/
  and src/ unchanged (TRICKY.md 40, COMPILER.md 37). The user's dynamic metal ramps (PLAYTEST_USER_1 S).
  - **The cause:** an animated instance with its own collision reads each part's surface by its model node's index;
    the records listed them per collide mesh, so a model whose mesh is in node 1 (Aloha's kicker and side-to-side
    barriers, Elysium's kickers, Megaplex's ramps, doors, flippers, pillars, Merqury's train) read past its record:
    no ride surface (riders went through) and stray wall bits (the bumps).
  - **The fix:** such records are written in node order; a script-animated instance's box holds all its poses (as
    Tricky's PBD box does).
  - **Checks:** see TRICKY.md 40.4.
  Open: Pipedream has no such object in Tricky's data (the user's spot asked: PLAYTEST_USER_1 S); Tricky's object
  test never walls a record with a surface word (the port keeps the wall bit on those: TRICKY.md 40.5).
- **Round T5F13 (2026-12-06):** pc/ and host/ only (no importer, compiler or IR change; TRICKY.md 35.5). The
  user prefers the smooth ice curtain (PLAYTEST_USER_1 O1): imported tracks' sorted see-through pieces now write depth
  only over alpha 0x5C by default (setting `track_translucency = smooth`); `tricky` gives Tricky's own state (AREF
  0x0A, AFAIL KEEP). SSX 3's tracks unchanged. Rejected: no depth writes, AREF 0x7F, a box-centre sort (TRICKY.md
  35.5). Checks: frames of all 11 courses both ways on both back ends, tick logs unchanged, classic -O0 / -O2,
  elf_check, the static checks. Costs: Aloha's tube pattern and the sun's flare through glass return (O2, O3).
- **Round T5F14 (2026-12-06):** pc/ and host/ only (no importer, compiler or IR change; TRICKY.md 41). Megaplex's lap
  tube: after the ZBoost snap the eye drawn eases after the rider as Tricky's (0.8 a tick, 0x174238; the pacer gets
  the leap) instead of cutting; while a tube force holds a rider its chase camera's jump swoop ends as on a landing (it
  rose above the rider). Presentation only: tick logs unchanged. Tricks in the tube unchanged (no rule in Tricky's
  code). Answers PLAYTEST_USER_1 T.
- **Round T5F15 (2026-12-06):** importer 42, IR 1.32, compiler 42, behaviour member 16 (TRICKY.md 42, COMPILER.md
  38, IR.md 41). The reset objects the user met on Elysium (a grindable crowd stand's rail, OFF LIMITS) and the
  "random" out-of-bounds zones: Tricky resets a rider when its static-object query finds the rider's body touching
  the object (a mesh one- or two-sided, a box object's LOD box; on a rail the back and head only), where the port
  had tested the rider's position within 1-1.5 m of the triangles or inside the instance's axis-aligned box (a yawed
  wall's box reached up to 14 m off it). The port now builds Tricky's body from SSX 3's rider and runs Tricky's tests
  for every mesh and box reset object on the 11 courses (meshes' parts in their model nodes' frames). Answers
  PLAYTEST_USER_1 U. Open: the sphere bodies (rivers, Merqury's zones) keep the box test (their octrees are not
  decoded).

## 5. Rendering and audio

### 5.1 Rendering

- The compiled world uses the formats our D3D11 renderer already draws: patches (TERRAIN.md §8), MDR models
  (MODELS.md §8), converted textures (TEXTURES.md). So T1 needs no renderer work [I, checked at T0c / T1].
- **Lightmaps:** Tricky's 8 x 8 tiles keep their axes; the reference's half-texel inset is checked by the seam test
  (`terrain_convert.py seams`) and frame dumps.
- **Instance lighting:** baked from source lights into instance colours.
- **Sky:** each track's own sky section (§2.3). Tricky skies' open upper rim [R] is a compiler option
  (`close_sky_rim`).
- **Fog:** open (Q6).
- **Remastered placeables and HD textures (R6.5):** applied **at run time in the renderer**, keyed by stable element
  ids (the IR's provenance ids carried into a small render-side index), like the HD texture-pack path (RENDERER3D
  S8). The world is never recompiled for them, so pages, block sizes, ids and the sim id never move.

### 5.2 Ambient and object sounds

v1: SSX 3's own world-sound bank for the package's `peak`. Later: the source world's audio bank converted to SSX 3's
format (Q7), and object sounds through `sound_emitter`.

### 5.3 Music

SSX 3's EA Trax by default. Tricky or OG music from the user's own disc is a later, optional milestone and a setting.

## 6. Identity, determinism and online readiness (R6)

The online design (docs/online/DESIGN.md, being revised) owns the policy: a build id plus a simulation-data hash
must match at connect. This section is what the track side guarantees.

**Identity.**
- **sim id** = sha256 over:
  - the canonical **decompressed** blocks of every sim-relevant native type (a type is left out only once it is shown
    render-only; by default everything except images, light pages, lights, particles and audio);
  - the sidecar's sim sections (behaviours, volumes, rules, tuning);
  - the manifest's `unsupported` list;
  - the **runtime sim-ABI version**: a number in the exe, bumped whenever engine sim code or pc/ behaviour code
    changes.
- **full id** adds the render and audio blocks.
- **IR hash:** the cache key, nothing more.
- Working assumption (D13): one game release = one converter = one sim id per track. The game rebuilds packages
  automatically after an update (the disc paths are already configured), and only players on the same release race
  each other on imported tracks.

**Determinism.**
1. Compiled data is byte-identical on every machine: the converter rules (§3.1), checked by **the cross-OS hash gate
   at T1** (the same disc converted on Windows and on Linux gives the same sim id).
2. Behaviours use the race tick, the game's random source, fixed-order containers and the game's own maths: no wall
   clock, no host rand, no pointer-order iteration, no host libm.
3. **Imported tracks are fully resident on the host:** the course section, the sky and their texture pages stay
   loaded for the whole race, within a stated memory budget. Gate: the world cache's counters show no purge and no
   load of the track's pages after the start, and pool low-water marks stay above a margin. So the simulation can't
   depend on streaming state.
4. **What our evidence proves:** a lockstep run (`SSX3_LOCKSTEP=1`, a virtual clock) repeats byte-identically, and
   Windows and Linux builds log the same race under it [C HOST_BUILD.md]. Outside lockstep, kernel counts drift
   (HOST_BUILD.md:179-226). That is repeatability, not real-time sync between peers; real-time sync is the online
   design's to solve.

**Servers and peers.**
- Each player builds packages from their own disc; peers compare ids, and nothing copyrighted is exchanged.
- **A dedicated server needs the sim data too, so its operator needs their own discs** (as DESIGN.md already states
  for the server data pack). "Nothing copyrighted is exchanged" holds for peers and servers alike only on that basis.
- A server profile is derived by **dropping** render blocks from the same compiled output, never by recompiling, so
  its sim id equals the clients'.
- The lobby protocol carries the slug and sim id: location 22 alone identifies nothing (the original code takes the
  location index from the network, tagsunk.cpp:747).
- 6 humans is separate work (riders-cap.md). A track supplies 6 start lanes and 6-rider paths, which the validator
  requires.

## 7. The reference project (summary; detail in REFERENCE_REVIEW.md)

- **What it is:** a Python converter from the user's Tricky disc into SSX 3's BAM format (one BAM copy per course and
  mode), plus 38 Rust hooks in andersfischernielsen's recomp. All 19 Tricky events load; Garibaldi was ridden to its
  results; the rest was checked by eye or not at all.
- **Errors (E1-E15):** unit conversion, enum copies, the stream envelope, id collisions, BAM copies, template leakage,
  menus in one bank, an open heap corruption, behaviour order and lifecycle, no automated verification, open reset
  loops, hand ports, unverified visual mappings.
- **Kept as knowledge, with credit:** formats, the Tricky surface list, the AI key table, catalogue times, the
  inventories, recovery details. We copy no code.

## 8. Data handling and credit (R9)

- **Never in git:** discs, extracts, IR or packages derived from discs. They live in the user's cache or
  `builds/x/tracks/`.
- **A disc-derived package is never for distribution:** the tools have no export or share path for it. The
  stored-zip form is for custom tracks only, with the author's licence.
- **Test fixtures in `tools/tracks/selftest/` are synthetic** (hand-made patches, paths, a tiny world). Tests on the
  user's discs run locally and commit nothing.
- **A fork check rejects game material** under `tools/tracks/` and `pc/tracks/`: binary files, known magics (`10FB`,
  `COFB`, `BIGF`, `SHPS`, `CBXS`), and files over a size limit. The fork has no CI workflow today [verified: no
  `.github/`], so it runs as a script in `full_check.sh`, and as a CI job if CI is added (the reference has one,
  `.github/workflows/no-game-material.yml`).
- **Credit** in the fork README: SSX-Library (its README requires it), the reference project (MIT), the ssxdvd symbol
  names, by repository name only; swax/OpenSlope if we use its facts (its licence is unchecked).
- **Hard rules still apply:** no downloads of game data; nothing pushed without asking; never anything towards
  `ssxdecomp/ssx3`.

## 9. Milestones

Every gate runs headless on the Linux host (`SSX3_LOCKSTEP=1`, `SSX3_TICK_LOG=1`, pad scripts, `SSX3_FRAME_DIR` frame
dumps, the RACE.md autopilot), plus `full_check.sh` unchanged (PS2 byte-identical, `classic_check.sh`). From T0b on,
the save-diff gate (§2.5) runs at every step. Effort: S = a round, M = 2-4 rounds, L = 5+ rounds [I].

Each step changes one thing, so a failure points at it.

| Step | Delivers | Checked by | Effort | Risk |
|---|---|---|---|---|
| **T0a** Overlay only | The file overlay (§2.4) and a development selector. A copy of BAM.BIG (in `builds/x/tracks/`) is served by the overlay under a new name, through ARA1's own record with `bigfileName` changed | Tick log **byte-identical** to retail ARA1; classic_check passes; with no mounts, the file-access log is identical | S-M | Medium: the overlay's layer (T0a questions) |
| **T0b** Location 22 semantics | The pc/ virtual location (§2.3); the same BAM (members renamed to the engine name, data untouched) through location 22, with its map row set to ARA1's sections, sky and transport; the **audit table** (§2.3); save isolation (§2.5) | **Done (rounds T0B, T0B2; T0.md §6-7):** every difference from T0a's tick log is explained by an audit row; the **save-diff gate** (save images after a 22 race = after an ARA1 race; the hooked writes skipped when forced); restart / quit with no fault, 22 restored at the FE; Next Event / Transport hidden for imported tracks; Windows tick log = Linux's | M | **High**: decides option B |
| **F1** Format recon | Notes (TERRAIN.md / MODELS.md style): the sdb (its 28 KB of further tables), pages and hull pages, the shared section, the reserved texture-id range, types 13 / 15 / 18 / 22; the start position's source (Q10) | Each claim checked on ARA1 by a decoder; the §3.6 table updated | M | Medium |
| **T0c** Standalone repack | ARA1's own page, ASKY's page and the shared pages they use, repacked unmodified into a standalone `<name>.sdb` / `.ssb` (keeping BAM's section numbers, so RIDs need no rewrite); larger host pools; strip tests (§3.6) | **Done (round T0C; T0.md §8):** `tools/tracks/repack.py` (keep and stub forms, byte-reproducible); the tick log through 22 = T0b's on Linux and Windows, free ride too (type 14's start point); the big has no `.phm` / `.psm`; pools 96 x 128 KB with a guard and counters (49 blocks used, no section page reloaded after the start; tree-page textures stream as in retail); classic_check identical; the strip tests (Q11). Section naming: retail event names, never `dbg` (§2.3) | M | Medium |
| **T1** First playable: Garibaldi free ride, terrain only (D10) | The IR for patches, materials, images, light pages, sky and a start; the Tricky importer for those; the `bam` importer for the same kinds; the compiler with the RefPack encoder; the validator; identity | **The SSX 3 side done (round T1A; COMPILER.md, IR.md):** the IR schema 1; `ir.py`, `shape.py`, `validate.py`, `compile.py`, `importers/bam`. ARA1 -> IR -> native gives the same blocks. The IR, big and sim id are byte-identical on two runs and on Windows' existing Python 3.14 (= Linux 3.12.3). The compiled worlds (ARA1 via bam, and T1B's Garibaldi) free-ride through 22 with no fault; the Windows tick log = Linux's; Race runs too. The Garibaldi descent reaches the bottom with no fall-through. Fully resident: 0 blocks streamed after tick 1. The path file carries a synthetic AI and track path; with none, the load faults. `play\ssx3_track.bat` (COMPILER.md §5). **Open:** the reference PCSX2 sign-off; automated frame invariants (seams, NaNs, coverage) are not built. Checks: Validator clean; importer and compiler byte-reproducible; **cross-OS hash gate** (Windows = Linux sim id); ARA1 terrain → IR → native gives the same blocks; golden frame dumps from the host renderer plus invariants (seams, no NaNs, coverage), and **the user signs off against PCSX2 Tricky screenshots**; a **pad-scripted straight-line descent** (path-independent): the rider stays on the snow from the start to the bottom, no fall-through, no reset loop; resident-memory budget **The user's sign-off (2026-12-05):** two side-by-side videos of Garibaldi (port vs PCSX2 Tricky, a race ridden in step): solid for the terrain alone. Frames checked: the course shape, the red chevron strips, the half pipe and the ice gully match; texture orientation right; no seams seen; lightmap shadows in the same places; the port reads a little brighter and bluer in places (no sky, SSX 3's own fog / colour: recheck when the sky and fog land, T6). **T1 done.** | M | Medium (section packing, light pages, Reset surfaces) |
| **F2 / T2** Objects | F2: types 8, 12, 16. T2: instances, models, collision meshes and spheres, rails (E1 units) | Rail grind scenario (attaches on a known rail); collision scenario (hits a known wall); spline-range check; strip-test results applied **The SSX 3 side done (round T2A; COMPILER.md §7, IR.md §11, FORMAT.md §12-15):** IR schema 1.1; `objects.py` (every object block of BAM round-trips), `objmap.py`, the bam importer, the compiler (types 2, 3, 8, 12 and a script-less 16 with the checksum), the validator (E1, references, budgets). ARA1's objects -> IR -> native = retail; byte-reproducible; Windows = Linux. Headless: rails grind on compiled Snow Jam and T2B's Garibaldi, walls stop the rider (A/B), the skies draw. **Open:** a trapped spot on Garibaldi (COMPILER.md §7.5); T2B's visual review items; the user's sign-off | M-L | Medium |
| **F3 / T3** Race logic | F3: types 14, 17, 21 and the rest needed. T3: AIP → markers, checkpoints, finish, recovery; rules; event scripts or behaviours; FE rows (after D6) | 1 human (autopilot) finishes; results screen; restart / quit / Next Event soak with no fault (E8); off-course recovery scenario (E13); save-diff gate **Done except the FE rows (round T3A; COMPILER.md §8, IR.md §12, FORMAT.md §16-18, TRICKY.md §10):** IR 1.2 (the race chunk), types 14 / 17 / 21 round-trip, the Tricky race data (AI paths, the race line, the finish, reset objects as volumes, the reset surface as the native patch flag); Garibaldi race start to results on Linux and Windows (tick logs equal), soak, E13, save diff, sync test 0 failures; bam Snow Jam = retail with each difference explained; event scripts: none needed. **Open:** the FE rows (D6), a pause-menu restart on an imported race, unmapped Tricky race-line codes | M | Medium |
| **T4** AI | 5 AI on the converted paths with the explicit key table; location-default AI branches confirmed | 6 riders finish within a window; two lockstep runs identical; Windows = Linux tick log under lockstep **Done (round T4A; COMPILER.md §9, TRICKY.md §11):** jump speeds converted, gaps as reset zones, weight 0 unusable; the computers within 1.25 x retail Snow Jam's worst distance behind the line, no stall over 5 s, no reset loop; location 22 takes every AI branch's default; lockstep, Windows = Linux, sync test 0 failures, online loopback 0 bad hashes; pause restart / quit / race again clean. **Round R4 (TRICKY.md §27, COMPILER.md §24):** Tricky's jump word decoded (km/h from bit 2, two trick bits); Tricky's reset lead and placement and its path switch ported as rider rules (IR 1.20), held at SSX 3's for now (round R4B): with either one on, Merqury's passive race is held back by SSX 3's rubber band waiting for the stalled input-less human (§27.6), not by a corridor **Round R4C (TRICKY.md §29, COMPILER.md §28):** Tricky's own catch-up (setupWarp 0x13a0f0, rivals and thresholds 0x115100: the warp 0.70-1.50 by the gap along the computer's line, per course and difficulty) replaces SSX 3's rubber band on imported tracks (IR 1.22 `catch_up`); a racing (autopilot) human's gate keeps the two rules held: with both on, Elysium's human is held in a railslide at a rail's low point (= Mesa's railslide in place) | M | Medium-High (feel and tuning) |
| **T5** Freestyle + behaviours | SOP, time gates, Showoff times, solo Freestyle (D11); force / boost / lap / reset / teleport / breakable; D4 with the user | Per-behaviour scenarios; Tokyo laps; a solo Freestyle run to the results **Behaviours done (round T5A; COMPILER.md §11, IR.md §13, TRICKY.md §13):** IR 1.3 (`behaviours.json`); the boosts (Alaska's ForceWind, Megaplex's conveyors, tubes, exhausts, air shafts and the tube lift, Merqury's sand boosts) as forces; the doors (Elysium, Megaplex) hidden with their collision off by their real triggers; Megaplex's laps (3 laps + the start section; the position, the AI and the results count laps; Tricky's call-outs in the overlay's notice); deep powder kept (the Snowdream stop is a 13 m climb). All stateless or in game memory: the sync test (K=8, WRONG=2) has 0 failures. **T5B (COMPILER.md §12, IR.md §14, TRICKY.md §14):** IR 1.4 `rider_rules`, Tricky's take-off with no early damping and no vertical loss (flag 0x20, hook takeoff_damping): every boosted air in Pipedream's last pipe clears the top glass tier. Location 22's race music is the host event's (EA Trax). Alaska's lanes start on the floating gate and drop at "go". Trick Tutorial's dead-end AI paths are extended past the finish, and its computers finish. Open: Aloha's reset trap (§12.6), the doors' opening animation (AnimObject), LapBoost's exact centring and exit rule, the other node types (Roller, Fence, MeshAnim, ...), donor objects (D4, the user); pickups and solo Freestyle done in T5F | L | High (the long tail) **T5C (2026-12-05; COMPILER.md §13, IR.md §16, TRICKY.md §16):** Megaplex's lap tube by Tricky's rules: reset triggers tested as meshes (IR 1.6 `tris`), ZBoost z only, LapBoost's lap gate / radius / nudge / damping / exits and TubeEndBoost's exits, the lap texts with the HUD's mission-success pop-out (host/gfx's UI traversal). **T5F (2026-12-05; FREESTYLE.md, COMPILER.md §18, IR.md §21):** solo Freestyle (D11) runs from Track Packs on every course whose list has it: IR 1.10 `race_freestyle` (the SOP's paths, lanes, time gates as checkpoints, Showoff's clock from the course table), the gems as `pickup` behaviours (SSX 3's own trick multiplier, dead on the hit, in game memory), Megaplex's laps in Freestyle, a time-out as a finish with its points, the results with the rider alone. Open: medals and Untracked's clock (the user), Megaplex's lap-2 tube trap of the autopilot (§5 of FREESTYLE.md). |
| **T6** All Tricky worlds | 11 worlds, 19 events; sky, fog, lighting polish; world audio v1 | All 19 load, run 7,500 frames and ride to the finish under the autopilot; frame dumps reviewed once by the user **Part 1 done (round T6A; COMPILER.md §10, TRICKY.md §12, T0.md §9):** all 11 course worlds import and compile F / R / S with no per-track code and no raised host limit; collision carriers (SSX 3 pairs collide meshes with render mesh nodes); ridden pieces' surfaces from the record's surface word; 7,500 free-ride ticks clean on all 11; the autopilot finishes 9 of 11 (Alaska: Tricky's ForceWind triggers, Elysium: the finish door, both T5); Megaplex runs one lap (laps: T5); Windows = Linux on 3 worlds; contact sheets made for the user's review. **With T5A's behaviours:** the autopilot human finishes all 11 races, the passive human all but Snowdream (the 13 m climb), all 5 computers on 10 (Trick Tutorial's AI paths end short of the finish: COMPILER.md §11.4). Part 2: sky, fog, lighting after that review | M | Medium |
| **T7** SSX (2000) | The OG importer; the unknown fields verified on the disc | T1-T4's gates on Snowdream, then all 9 **Started (round T7A, 2026-12-07; OG.md):** the disc extracted (`builds/ssx2000/`); BIGF, SHPS GIMX, .wdx, .wdf and .aip read and re-encoded byte-identical on all 9 tracks, their layouts checked in SLUS_200.95's world loader (0x221a30) and patch walk; the patch is Tricky's basis and size with moved fields and a material index; `importers/og` (IR schema 1: terrain, light pages, sky images, starts) imports, validates and compiles all 9 with no compiler change; Snow Dream free-rides start to bottom on Linux (no fall-through) and Windows (tick log = Linux's); 7 others ride 9,000 ticks; **Round T7B (2026-12-07; OG.md §13):** Pipe Dream's fault fixed (the host files frustum boxes against the view, not the PS2's guard band; Pipe Dream's closed tube put 553 patches in the 512-entry crossing list: hook `track_guard_band`, pc/tracks/frustum.cpp); Aloha's hole is the course's edge with a reset zone over it, not a missing object; the objects imported (importer 2: .wdr / .mdr models, the 0x110 instance, .wfx collision meshes and sphere bodies, rails, the sky model, the materials' flags), 23 check claims on all 9, all 9 validate, compile and ride 9,000 ticks on Linux with no fault (Elysium, Megaplex, Merquery and Mesa: the unsteered rider now stops against solid objects); Windows tick logs = Linux's (0-3,000) on Pipe Dream and Snow Dream; frames show every track's objects and sky, and a rail grind on Pipe Dream; the effect records' form (u16 type, u16 size) and their dispatcher (0x123098, 18 kinds) found; **open:** the effect kinds' meanings, the reset zones and a steering autopilot on the AI paths (T7C: to ride to the bottom), animated meshes, 4 inside-out closed meshes, dark untextured blocks drawn on 3 tracks, the user's questions Q-OG1-4; **Round T7C (2026-12-07; OG.md §14):** the race read in SLUS_200.95 and imported (importer 3, `ograce.py`): the AI paths (codes 14 jump, 15 reset zones by argument, 16 speed zone, 19 fork; the path word = Tricky's weight), the race lines (10 finish, 12 checkpoints, 19 fork; music / speech / warm-up cues listed), the start race line (the header's third word), Megaplex's lap gate (4 passes, 0x1054d8), the reset objects (slot 1's type-12 effect: 594 volumes on 7 tracks), method-2 collision per mesh box (Merquery's gantry no longer closes the road); surface 0 has no reset in OG's code; 6-rider races with the autopilot (pc/net's input bot on the converted paths, SSX 3's AI for the 5 computers) reach the finish and the results on 7 tracks (two runs and Windows = Linux identical on Snow and Pipe), free ride to the finish on 6; **open:** Megaplex's shaft needs the fans (T7D), no rider climbs Merquery's glass ramp from its foot (its computers pass after resets, the autopilot circles), OG's reset placement (past a jump zone: Mesa's free ride loops in the river) as a rider rule (Q-OG6); **Round T7D (2026-12-07; OG.md §15):** the 18 effect-record kinds read in SLUS_200.95 (the player, the slot sets, the node classes = Tricky's with fields 4 bytes earlier) and imported (importer 4, `ogbehaviours.py`, IR 1.33, compiler 43 / member 17): the forces (Boost, LapBoost, ZBoost with OG's 40,000 cm snap, RandomBoost: `random`, a deterministic draw), the pickups (jumboflake multiplier, bonusspeed 3 s, bonustrick 10 s; `powerup_keeps_top_speed` false), dead toggles (breakables, icicles, fences, glass, Pipe Dream's secret door, Aloha's start area: State 2 on the object or through record 6), OG's reset placement (`reset_nearest_path` false: the own path, past a jump zone), "Warm Up"; Megaplex's lap is the end tube (LapBoost + ZBoost + RandomBoost): its 4 laps count and the race finishes; Merquery's glass ramp is a 9.5 m kicker a slowed rider cannot climb: OG's placement resets it past the jump; all 9 race to the finish (the autopilot's human on each; two runs and Windows = Linux identical on Megaplex and Mesa) and 7 free ride to the bottom (Mesa no longer loops: 3 resets); **open:** the free-ride autopilot circles on Megaplex (after a lift) and Merquery (in the subway), animated meshes (format read, player not), debris, particles, sounds, signals, waits and speed tests, the 30 km/h reset speed, Q-OG8-10; **Round T7E (2026-12-07; OG.md §16):** OG's mesh animation player read in SLUS_200.95 (the block: a rest matrix = the pose at frame 1, a channel mask, cubic keys in frames; channels 0-2 translation, 3-5 rotations in radians; only effect nodes play it: AnimObject / AnimDelta / AnimCombo = Tricky's records 4 bytes earlier) and imported (importer 5, `oganim.py`: a node per animated mesh with its rest matrix and anim; `ogscripts.py`: the start chains through Tricky's scripts, 41 scripts on 8 tracks); the animated instances collide posed (no compiler change); OG's 30 km/h reset start (IR 1.34 `reset_from_rest` false, compiler 44, the host-only hook `track_reset_end`); Aloha's start-area hiding kept, with the importer's `--keep-shown triggertopdissapear_00` to drop it; debris read (MeshAnim 0x12d4f8: Tricky's record 4 bytes earlier, VelScale the constant 0.8), not ported; races: 8 of 9 humans finish (Merquery's autopilot circles at the glass ramp; Elysium's after 9 resets at the closed iris), the 5 AI finish on Elysium, Megaplex and Merquery; free ride reaches the bottom on 8 (not Megaplex); two runs and Windows = Linux identical (Mesa, Pipe; Megaplex, Elysium twice); **open:** debris (a hit must start the twin's MakeMeshAnim from pc/tracks), Elysium's iris (a toggle after a wait: it now stays closed, riders pass by resets), the hit / signal entries' animations, particles, sounds, the autopilot's circling at Merquery's glass ramp **T7F (2026-12-07; OG.md §17):** OG's wait record read (f32 countdown, 121 frames for 2 s); a State 2 behind waits is a delayed toggle (IR 1.35 `delay`, member 18, a per-tick ring in pc/tracks); a toggle made through an apply runs the applied effect's animations at its first hit (an unbound world script, IR 1.35 `script`): Elysium's finish iris opens over 1.6 s (signal 48 frames, not 3) and goes 2 s after its first trigger, the human P2 with 0 resets; Merquery's highway trigger wall goes 0.03 s after its hit. Debris, the other effect kinds and Merquery's glass ramp: open. **T7G (2026-12-07; OG.md §18):** the 9 courses in Track Packs' SSX 2000 tab and the hub's lists, with OG's own titles, descriptions and loading pictures (read from the user's disc when play.sh converts them: SSX3_OG_ISO) and OG's own modes (the track select screen's masks, 0x2aed90): Showoff as Slopestyle with OG's clock (race_freestyle), Warm Up as Free Ride; Megaplex's Slopestyle listed, not built (8 checkpoints over SSX 3's 6). Debris (importer 8): the junk twins hidden with one node per mesh (24 at most), MakeMeshAnim in the breakable's start script with the hitting rider's contact; presentation only. The human finishes 8 of 9 races (not Merquery). Open: sounds (OG's banks are BNKl version 4), particles, speed tests and the hit chains' other records; Merquery's glass ramp; Megaplex's Slopestyle; OG's Showoff medals; 32-mesh debris over 24. **T7H (2026-12-07; OG.md §19):** OG's course banks (BNKl version 4) converted to version 5 at import, and the hit chains' sounds (record 7) played as box hits by OG's rules (Debounce frames, once, the 50-frame history, 100 m); the rider speed tests (record 4) on the toggles' triggers (Mesa's rolling pipes, Merquery's sewer wall). The human finishes all 9 races (Merquery after circling at its glass ramp). Open: particles (Snow Dream's snowfall and fireworks first), the other records, OG's ambient SoundBoxes (read, not ported), the two autopilot stalls, and the user's look comparison Q-OG1 / Q-OG5 (waits on the reference PCSX2 screenshots). **T7L (2026-12-07; OG.md §20):** imported tracks draw no fog (location 22's painter default, density 0); OG has no GS fog (no FOGCOL, no FGE in its terrain / model tags) and draws its terrain with SSX 3's state, yet the port's snow is about 2x the reference PCSX2 frames (the sheen: the doubled tints clipping); the source of OG's factor and haze not found, nothing changed; Q-OG10 asks for PCSX2 GS dumps. **T7M (2026-12-07; OG.md §20.7):** OG's light pages reach its GS as stored (PSMCT32, TCC 1, colour 0x80), so the factor 2 is not in OG's code; OG's pages mostly exceed 0x80 (Warm Up mean ~210) where SSX 3's rarely do (mean 76); the reference PCSX2 runs Blending Accuracy Basic, which [I] caps As at 0x80; no OG pass reads the Z buffer (only the lens flares read it back); the one full-screen pass is a frame feedback at the flip (a speed blur); nothing changed; Q-OG12 asks for a Basic / Maximum screenshot pair. **T7P (2026-12-07; OG.md §22):** OG's particles: record 1's emitters (Tricky's parameter block) from the start and hit chains, the hit-only triggers' fires as trigger boxes behind their record-4 draws (the fireworks on Snow Dream, Mesa, Aloha, Elysium, Merquery), the undrawn objects' start emitters, and Snow Dream's snowfall (OG's SnowFallMan through SSX 3's snow box, on every visit: a decision for the play-test report of constant snowfall); IR 1.38, .ptc version 4, compiler 48, importer 11. Open: the slot-4 chains and signals (node rules), TrickTrigger, SplinePath, the firework sounds after the waits, the ambient SoundBoxes. **T7I (2026-12-07; OG.md §21):** the play-test items: the trick multipliers Showoff only (the .wdf sub-cells' Showoff tail); objects whose hit chain kills them at once ridden through (glass panels, icicles, fences: no walls); the pole guides and other Rollers as SSX 3's rigid bodies (AddRoller collide scripts, compiler 49); the chevrons' UVScroll on every instance of the model; the grind sound skipped (OG's global bank, Q-OG14). **T7N (2026-12-07; OG.md §20.9):** OG's far plane is the course record's (in a race never under 300 m: Pipe Dream, Untracked, Warm Up 400 m) with a hard cut, no fade; its patches share one 2,048-record pool, with no per-LOD caps; the imports carry both (importer 14, IR 1.41, compiler 51; hook track_draw_distance, PcTracksPatchPool); Pipe Dream's black holes past 300 m filled, no patch dropped; the flip's feedback is a 0.6 s blur after camera cuts, not a speed blur, and does not hide pop-in (not ported). **T7R (2026-12-07; OG.md §23):** OG's own ride tag, an instance's u16 +0xFE: a tagged instance is ground with that surface and no wall, an untagged one a solid with no ride surface (importer 15; the up-facing guess gone); Merquery's glass ramps and roofs, its office floor and Megaplex's moving ramps ride; OG surfaces 12 / 13 / 14 = wood / metal / glass (the rider's sound switch); the autopilot's Merquery race now stops at the sewer, Elysium's at the glass dividers (OG solids). **T7Q (2026-12-07; OG.md §24):** Mesa's pipes roll after a fast hit (the Roller behind the speed test, from the toggle's start script); Snow Dream's 5 chair lifts run (SplinePath -> AddMultiSpline on IR rails, IR 1.42; the instance pool 64 -> 256 on imported tracks, hook instance_pool, the compiler refuses a world over it); OG's object contact (the collide script before the response, a Roller never wipes out; rider rule response_before_hit_script, hook object_hit, member version 20; OG imports only): Snow Dream's Roller 1888 stall and Aloha's Roller wipeout gone (importer 16, compiler 52). **T7S (2026-12-07; OG.md §25):** Elysium's 40 glass dividers carry OG's Cracked node (Tricky's; strength 2 km/h, the break in slot 4): pc/tracks' Cracked, the break as the expire script (importer 17), hits.cpp's loss with the signed closing speed; Elysium's race and Slopestyle finish again. Merquery's sewer stop is the autopilot (no jump at the kicker the computers jump over the rods); Megaplex's 88 hit-only panes open. **T7T (2026-12-07; OG.md 26):** the slot-4 callers identified (Counter, Timer, Cracked, TrickTrigger; all 155 emitters are the 13 TrickTriggers' fireworks); TrickTrigger boxes and the box rows' sounds after waits and tests (importer 18, IR 1.43, the .ptc member's version 5); Megaplex's 88 hit-only panes under their covers (pc/tracks' pane table 64 -> 256); Megaplex's Slopestyle compiles (compiler 53, the behaviour member's version 21: 8 gates over 4 passes) and a Jam's Slopestyle runs the laps. Open: the ambient SoundBoxes, the start's gates on Megaplex (26.4). | L | **High** (OG formats least known) |
| **T8** Packaging | The registry's checks ("needs rebuild", tampering), automatic rebuilds after an update, the custom-track container, D3b (how Windows players run the converter), option D revisited | Tampering detected; a mismatched sim id refused in a two-instance test; a rebuild after a simulated converter update | S-M | Low |
| **T9** Custom tracks (later) | First, Tricky-format levels from community editors through our Tricky importer [I: such editors exist, unchecked]; later a glTF / Blender path, which needs patch fitting (SSX 3 terrain is Bezier patches) | A tiny hand-made test track passes every gate | M | Medium |

**Why this order.** T0a-T0c prove the seam on retail data the engine already accepts, one change at a time: the
overlay, then location 22, then a standalone file. F1 comes before T0c because the repack must write an sdb. T1 is
the first foreign data, the smallest slice that is playable (the user's proof of concept). Identity and the cross-OS
gate start at T1, not T8.

## 10. What the user provides, the remaining decisions, the open questions

**Provided** (in `builds/`, read only): the SSX (2000), SSX Tricky, SSX 3 and SSX On Tour (PSP) discs.

**Wanted from the user:**
- PCSX2 screenshots of Tricky courses (Garibaldi first, for T1's sign-off) and OG courses; short runs for ride-feel
  comparison.
- Later, other revisions of either disc if they exist (Q1).

**Decisions still open** (none blocks T0a):
- **D4** donor objects and **D6** menu placement: the user decides later, with screenshots (D6 before T3's FE work,
  D4 by T5).
- **D3b** how Windows players run the converter: decided at T8 (proposed: an embeddable CPython).
- **D13** online policy: follows docs/online/DESIGN.md once revised.

**T0 questions** (answered by the step named):

| # | Question | Step |
|---|---|---|
| Q2 | Can the game's file table (`CDVD_initFileSystem` / `CDVD_findFileNumber`) take extra entries, or does the overlay sit at FILESYS open? Where is the `big\|member` path split? How does `cTrackFileMan_checkLocation` test existence? | T0a: **answered** (T0.md §1: the table takes extra entries, virtual extents; 337 of 500 free) |
| Q3 | For every location reader (REVIEW.md (private notes) Appendix A plus the greps in §2.3): what does it do with 22, and do we inherit, hook, or supply data? Which readers treat 22 as "no location"? | T0b: **answered** (LOCATION22.md §2: about 140 reader functions, each inherit / pc/ hook / package data / n/a; open: cCollectPool::collect) |
| Q4 | Does a race run cleanly with no script bank 1 and no filter table (both loaders tolerate the missing file [verified])? What does the avalanche code do with no data? | T0b: **answered** (LOCATION22.md §4: the race runs, 3,000 ticks, no fault; the avalanche files are an editor path) |
| Q8 | Is a sky section enough, or does anything need the transport section or a camera file? | T0b: **part** (a course section + sky is enough: no transport, no connectors, no .cam; the `dbg` binding on BAM faults: that section has no race start points (T0B2). T0c: a standalone world's section named `dbg` faults too, because BE 49 >= 22 refuses the path file; courses bind a retail event BE id, T0.md §8.3) |
| Q9 | The sdb's further tables, hull pages, the reserved texture-id range; what streams per hull page | F1: **answered** (FORMAT.md §2-5: BSP + hull table; global pages hold the section, tree pages only shared textures; ids 0-1,499) |
| Q10 | Where the rider's start position comes from in free ride (type 14, type 18, or the record); fallback: a pc/ spawn for free ride | F1: **answered** (FORMAT.md §7: type 14's start point, type 2 arg 1, read in place; race gates are its type-1 points) |
| Q11 | Which block types may be absent (strip tests); are `.phm` / `.psm` needed; do larger host pools leave classic_check unchanged | T0c: **answered** (T0.md §8: 13, 15, 21, 11, 17, 18, 22, 20 may be absent, none touches the simulation; 15 / 21 / 17 are visible; `.phm` / `.psm` are not needed; classic_check identical with the pools raised for every world) |
| Q12 | Does the standalone path also load in the PS2 all-C build (an optional cross-check) [U] | T0c: **skipped** (not cheap: the PS2 has no overlay or selector, so it needs a rebuilt ISO; T0.md §8.5) |

**Other open questions:**
- **Q1** Other Tricky / OG revisions with different track files.
- **Q5** The Tricky `.adl` member, OG `.wds`, OG's unknown WDF / WDX fields (T7; T7A read the patch, chunk, index and path layouts: OG.md).
- **Q6** Fog: where both source games keep it, and SSX 3's fog per section (T6).
- **Q7** World audio bank formats (T6).

**Next step once the user approves v2:** commit the plan and the review in the workspace, then round T0a.
