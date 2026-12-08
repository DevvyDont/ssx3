<!-- Published copy of the working note tracks/REFERENCE_REVIEW.md (privacy-scrubbed and regenerated): do not edit it here. -->

# Reference review: npiriou/ssx3-decomp-more (Tricky courses in SSX 3)

*Round TP1, 2026-12-04. Draft, uncommitted. Appendix to PLAN.md §7.*

**Source:** https://github.com/npiriou/ssx3-decomp-more (MIT), read-only. The Tricky work exists only on the default
branch `codex/bonus-garibaldi` (commit `dd61933`, 2026-11-23). The other five branches (main, modern-runtime,
overnight-playable, phase3-draw-layer, reorg-modules) have no Tricky or `custom_` files: I checked their git trees.
Its text files are saved in `refs/ssx3-more/codex_bonus-garibaldi/` (gitignored), with the file list and commit in
`refs/ssx3-more/FETCHED.txt`. No image, video or binary file was fetched, and the repo was not cloned.

**Tags.** [R] = read in the reference's own files (path given). [D] = checked on the user's discs this round.
[I] = my inference.

## 1. What it is

- A **plugin** of andersfischernielsen/ssx3-decomp, the Rust static recompilation of SSX 3 (our
  `refs/ssx3-rust`). The plugin is a manifest (`plugin.toml`), a Python importer that runs on the user's own two
  USA discs, and a Rust crate of 38 hooks on the recompiled game functions [R README.md, PLAN_STATUS.md].
- It covers all 11 Tricky worlds as 19 events (each of the 8 main courses has Race and Freestyle; Untracked has
  Race only; Pipedream and the Trick Tutorial have Freestyle only). They appear under a "Peak Tricky" row in Single
  Event [R docs/modding/custom-tracks.md].
- **Status, in its own words:**
  - All 19 events load and run 7,500 frames headless.
  - Garibaldi Race was ridden to the results with no steering input.
  - "No automated tests or replay gates are run" [R custom-tracks.md "Current limits"; PLAN_STATUS.md "Not verified"].

## 2. How it works [R unless tagged]

1. **Disc check:** each disc's `SYSTEM.CNF` must contain `SLUS_207.72` (SSX 3) or `SLUS_203.26` (Tricky)
   (`tools/build_tricky_world.py` `_verify_disc`).
2. **Read Tricky.** Each course is one COFB archive, `DATA/MODELS/<CODE>.BIG`, and its members are RefPack-compressed
   ([D] GARI.BIG: 11 members, all `10FB`). The importer reads:
   - `.pbd`: patches, instances, models, materials, splines, lights, textures (`tools/tricky_assets.py` `parse_pbd`;
     [D] gari.pbd header: 3,885 patches of 0x1C0 bytes, 3,393 instances, 169 splines, 542 segments, 121 textures,
     648 models);
   - `.ltg`: per-mode spatial instance lists;
   - `.ssf`: collision meshes, sphere bodies, properties, effect chains (`tools/tricky_collision.py`,
     `tricky_object_effects.py`);
   - `.aip` / `.sop`: race / Showoff paths;
   - `.ssh` / `_L.ssh`: textures and lightmaps.
3. **Write SSX 3's own world format.** For each course and mode it builds **one derived copy of the retail
   `DATA/WORLDS/BAM.BIG`**. That copy is the whole retail `bam.sdb` / `bam.ssb` plus one appended location at
   physical section 49 (`tools/ssx3_world_archive.py` `append_location`; `build_tricky_world.py` reads the retail
   BAM and `ARA1` as the template).
   - Patches keep Tricky's 16 power-basis coefficient vectors unchanged (type 1).
   - Models are rebuilt as MDR with DMA / VIF chains (type 2), and instances are type 3.
   - Collision becomes type 12, rails type 8, and AI / race paths type 14 (WorldAIP).
   - Properties become type 16 (ColdSpell world data).
   - Textures become type 9 / 10, at shared ids appended after the retail range.
   - Garibaldi's numbers are in custom-tracks.md "Converted Garibaldi resources".
4. **Template event.** A course "leases" the logical section slot of a template event (ARA1 for Race, ASS1 for
   Freestyle) and takes its rules, HUD and results flow from that event. Custom course ids never index the retail
   17-entry track tables. A separate TrackInfo copy supplies the name (custom-tracks.md "Runtime architecture").
5. **Tricky gameplay that SSX 3 lacks:**
   - It goes in a `TFX2` sidecar (`tools/tricky_gameplay.py`): boost pushes, lifts, the Tokyo lap mouth and tube
     launches.
   - Tricky's SSF effect chains are compiled to native Luno object callbacks (`tools/tricky_object_effects.py`,
     48 KB).
   - Pickups, shortcut panels and score gems are swapped for retail ARA1 / ASS1 objects
     (`tools/ssx3_interactives.py`).
   - Hand-written Rust ports of game functions carry the rest (`src/custom_*.rs`, `src/core_*.rs`).
     `src/custom_luno_execute.rs` alone is 242 KB, 6,329 lines.
6. **Surfaces** go through an explicit table (`tools/ssx3_surfaces.py`), and an unknown source surface fails the
   conversion (custom-tracks.md "Surface policy").
7. **Engine patches it needs:**
   - TexMan's free-list start is moved past the appended shared texture ids.
   - The 53 x 128 KiB geometry block pool allocates on first use and grows for oversized resources.
   - The finish presentation queues are emptied.
   - Results skip records, profile and career writes (custom-tracks.md).

## 3. Errors and weaknesses, with evidence

These are the "errors in their import process" the user warned about. Most are recorded by the project itself and
some were fixed later. They show where a converter goes wrong, so each one becomes a rule or a check in our plan
(PLAN.md §3.6 lists them as converter rules).

| # | Error / weakness | Evidence [R] | Symptom | Our rule |
|---|---|---|---|---|
| E1 | **Units copied without conversion.** Tricky authors a spline's inverse arc-length polynomial for metres, and SSX 3 feeds it centimetres. | docs/investigation/tricky-spline-distance-units.md; fix in `tools/ssx3_splines.py` (divides by 1e6 / 1e4 / 1e2 / 1) | The Snowdream chairlift flew to 4.5e12 cm; the game stalled in `Cell_GatherObjects` after about 20 s | Every IR field has a declared unit. The importer converts at the boundary, and the validator range-checks positions against the world bounds. |
| E2 | **Enum values copied by number** between different enums: Tricky AI path event keys 101 / 103 were copied as is, and 104 / 105 were dropped. | docs/plans/tricky-mechanics-implementation.md, "Recovered AI event conversion" | Speed policy and recovery boundaries broken | Every enum crosses through an explicit, total mapping table. An unknown value is an error, never a passthrough. The IR has its own enums. |
| E3 | **Stream envelope overrun:** compressed blocks larger than the 32 KiB CBXS chunk. | custom-tracks.md ("Larger compressed blocks overrun the native reader and corrupt models during loading") | Models corrupted at load | The native writer enforces the reader's limits, with a round-trip test through our decoder (MODELS.md §1 stream rules) before anything runs. |
| E4 | **Global id ranges collided:** appended lightmaps took TexMan ids from 1,500 on and overwrote global FX textures. | custom-tracks.md (the `exlm` anger icon) | Wrong FX textures in game | A standalone world (PLAN §2.3) has its own shared-id space. Any id the track allocates is checked against the engine's reserved ranges. |
| E5 | **One archive per course and mode, each a full copy of retail BAM** (about 113 MB [D BAM.BIG size]) plus a course in one leaf section. | `ssx3_world_archive.append_location`; custom-tracks.md ("one world location at physical section 49", "The single texture leaf is retained") | About 2 GB of cache for 19 variants [I]. Two allocator patches were needed because a whole course sits in one section (block pool and TexMan, #7 above). | Standalone track worlds with their own sections, sized like retail sections. No copy of BAM. |
| E6 | **Borrowed template leaks into the course:** ARA1 / ASS1 rules, Snow Jam camera paths, template ambience, the ASKY sky slot. | custom-tracks.md (finish queues emptied, "native template ambiance remains in use", "Their camera paths belong to Snow Jam") | Wrong ambience; cinematics had to be suppressed by hand | The track package states its own rules, cameras, sky and ambience, or explicitly "none". A template is a default the validator reports, never a silent inheritance. |
| E7 | **Menus patched in one bank only:** FE.LUI got the Peak Tricky rows but OV.LUI (the in-game Select Peak) did not. | README.md "Known limit"; implementation plan "Next Event map" | Peak Tricky missing after a race | Menus come from one registry, used by every screen that lists events. |
| E8 | **Heap corruption still open:** Next Event into Pipe Dream Freestyle. | implementation plan table, "Next Event to Pipe Dream Freestyle infinite loading ... first writer ... outstanding" | Infinite loading screen | Allocation bounds are checked at load time, and a no-fault soak of event transitions (restart, next event, quit) is a gate. |
| E9 | **Gameplay flags applied in the wrong order:** source PlayerBounce enabled the native bounce before the script dispatch. | implementation plan, "Mesa break-through response" | Riders bounced off breakable walls | Behaviour flags are derived from one IR behaviour definition, not set separately in two places. |
| E10 | **Imported forces kept running after the finish.** | implementation plan, "Arrival" | The finish presentation waited forever for the rider to stop | pc/ behaviours have a defined lifecycle: race start, finish, restart, quit. |
| E11 | **Script semantics flattened:** a child's Wait suspended its caller. | implementation plan, "Original Tricky Main7 dispatch ..." | Scripted sequences out of order | No general port of the Tricky script VM. A small typed behaviour set (PLAN §4.4), each behaviour tested. |
| E12 | **Verification by eye and by manual play only:** "No automated tests, replay, gate ... authorized for this wave". Many entries read "manual acceptance pending" or "unobserved". | implementation plan, "User-reported course bugs"; custom-tracks.md "No automated tests or replay gates are run" | Regressions can't be caught; "observed" isn't reproducible | Every milestone has headless gates: lockstep tick logs, scripted rides, frame dumps (PLAN §8). |
| E13 | **Open defects:** off-limit reset loops for humans and AI; the Tokyo groundmark; intermittent shortcut glass; Alaska river resets not firing. | implementation plan status table | Riders stuck in reset loops | Respawn is a first-class IR concept: recovery anchors plus reset volumes, with a headless "fall off and recover" test. |
| E14 | **Hand ports of large engine functions as hooks.** 38 hooks remain; 49 were found redundant and dropped by comparing RAM. | PLAN_STATUS.md "Hooks", "Dropped in this round (49 ...)" | Maintenance load; hooks shadow engine fixes | pc/ follows our layering rule: data first, then named PC_HOOKs, then guarded overrides (PORT_LAYER.md). No copies of engine functions. |
| E15 | **Unverified visual mappings:** material appearance flags, and surface "contact feel". | `build_tricky_world.py` `_material_payload` comment ("still needs an in-game comparison"); custom-tracks.md ("need visual/manual assessment") | Possible wrong alpha or blend, and wrong ride feel | The mapping tables carry a status column (verified / provisional). Frame-dump comparisons cover the visual ones. |

**Choices that are deliberate deviations, not errors.** We should decide these explicitly, not inherit them.

- The lightmap UV half-texel inset (custom-tracks.md, "maps patch UV2 endpoints to the first/last texel centers").
- Closing the sky's open upper rim with 32 generated triangles.
- Swapping Tricky pickups for retail SSX 3 objects.

## 4. Knowledge worth keeping (with credit)

All [R], to re-verify on the user's discs during our milestones:

- **Formats and layout:**
  - The Tricky container and member list, and the PBD header (counts and offsets, 0x1C0-byte patches).
  - The patch basis is the same descending power basis as SSX 3. Units are centimetres. The coefficients copy
    unchanged (custom-tracks.md). Our TERRAIN.md §3 describes the SSX 3 side.
- **Lightmaps:** Tricky's 8 x 8 lightmap tiles use local (v, u) axes, which match SSX 3's `TessUV2` without a
  transpose (measured mean border error 0.64 vs 12.49 levels).
- **Textures:**
  - 8-bit linear texels map to TexMan format 9, and pre-swizzled ones to format 10.
  - The 128-byte headers store their data offset at +0x10.
- **Surface mapping:**
  - Tricky's surface ids: 0 Reset, 1 StandardSnow, 3 PowderedSnow, 4 SlowPowderedSnow, 5 Ice, 9 Rock, 10 Wall,
    17 NoCollision, 18 ShowOffRampMetal.
  - Their proposed SSX 3 surfaces are in custom-tracks.md "Surface policy".
  - Terrain flag 0x40 is set when a section activates, and collision needs 0x41 (this agrees with our TERRAIN.md §2).
- **AI path keys:** the Tricky-to-SSX 3 key table (100 -> 100, 101 -> 111, 103 -> 102, 104 -> 101, 105 -> 110,
  300 -> 300); finish key 9 -> native 0; checkpoint key 11 -> native 18. Main race paths are 0-5, alternates 6-13,
  and there are six start lanes.
- **Freestyle timing:** the USA Tricky executable's course catalogue gives Garibaldi 120 s, Alaska 135 s and the
  other Showoff courses 90 s. The SOP time-gate bonuses are listed per course (tricky-mechanics-audit.md).
- **Inventories:**
  - Boost-family volumes: 42 at Tokyo, 18 at Merqury, 7 in Alaska.
  - 985 scripted-reset instances (MainType 13).
  - Movers, glass and Roller nodes per map (tricky-mechanics-audit.md).
- **Native details:**
  - The marker reader maps serialized types 0 / 1 to start / recovery 1 / 2.
  - Automatic recovery snaps to the nearest AI path, places the rider 200 cm above the ground and clamps the
    distance (implementation plan, "Recovered AI event conversion").
  - A velocity edit must re-prime the AirPredictor (custom-tracks.md).
- **Tokyo laps:** event 12 gives four passes (approach plus three circuits). OpenSlope's boost-volume research is
  cited for this.

## 5. Credit and licence

- **ssx3-decomp-more is MIT.** If we copy code, we keep its copyright notice. The plan copies **no code**: we
  reimplement in our own tools from the knowledge above and from the discs.
- We still credit it: in the fork README's credits and in the commit messages of the rounds that use a fact from
  it. This follows the same practice as memory "Rust recomp reference" and "peak3project fork: reuse with credit".
- **GlitcherOG/SSX-Library is GPL-3.0.** The reference uses it as its format reference. Its README says: "Any
  project that uses this codebase as a reference ... must credit it in that project's README". We read its OG and
  Tricky readers (`refs/ssx-library/`, list in FETCHED.txt), so the fork README must credit it.
- **Copying SSX-Library code would make that code GPL.** Decision D7 in PLAN.md.
- **Also cited by the reference:** swax/OpenSlope (boost volumes) and the Rust recomp (MIT; names are guesses).
