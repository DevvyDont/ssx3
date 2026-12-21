<!-- Published copy of the working note tracks/COMPILER.md (privacy-scrubbed and regenerated): do not edit it here. -->

# The native compiler: Track IR -> an SSX 3 world (rounds T1A, T2A)

*Round T1A, 2026-12-05: step T1 of PLAN.md v2, the SSX 3 side. Fork 29fa9127, workspace 0099216. The tools are in the
fork's `tools/tracks/`: `ir.py`, `shape.py`, `validate.py`, `compile.py`, `importers/bam/bam.py`. The IR is
IR.md. **[verified]** = run this round on the user's discs; **[I]** = inference. Worlds, IRs, logs and frames stay
in `builds/x/tracks/t1a/` and scratch; this file shows hashes (first 16 hex digits) and short field examples only.*

```
python3 -I tools/tracks/importers/bam/bam.py --iso "SSX 3 (USA).iso" --out IR [--course ARA1 --sky ASKY] [--neutral]
python3 -I tools/tracks/validate.py IR
python3 -I tools/tracks/compile.py IR --out MOUNT [--name ENGINE] [--report R.json]    # MOUNT/DATA/WORLDS/<NAME>.BIG
python3 -I tools/tracks/importers/bam/bam.py gate --iso "SSX 3 (USA).iso" --ir IR --world MOUNT/DATA/WORLDS/<NAME>.BIG
python3 -I tools/tracks/ir.py info|hash|canon IR
```

## 1. The layout chosen

| Part | What the compiler writes | Why |
|---|---|---|
| The big | BIGF with two members, `data/worlds/<name>.sdb` and `.ssb`, trailer `L231`, sector-aligned (repack.py's writer) | the ELF names only these two (T0.md §8) |
| Sections | 0 = the course, named after a retail event section of the event's kind (race ARA1, slopestyle ASS1, big air ABA1, half pipe BHP1; `--course` picks another of the kind); 1 = the sky (ASKY .. ESKY, default ASKY: the 16 KB pool) | T0.md §8.3: the course's BE id must be < 22 (the path file) and sets ground behaviour |
| BSP / hulls | one node and one hull per section: the node's box is the course's patch box (zero for the sky), no children, no tree hull; hull *i* = page *i* = section *i*'s global page | the retail one-node form (ASKY, TRANSP); nothing streams |
| Shared textures | images numbered 0..N-1 and light pages 0..M-1 in IR order (bound ids: images 0..N-1, light pages N..N+M-1); the header's m_iTable[9] = N, [10] = M; each stored in the global page of every section that uses it | resident by construction (T0.md §8.6): the pages lock with their sections |
| RIDs | dense from 0 per (section, type), in IR order | FORMAT.md §5 |
| Page order | images, light pages, then retail's type order (0, 6, 7, 2, 3, 4, 5, 1, 8, 12, 11, 13, 15, 17, 20, 14, 16, 18, 21, 22) | retail's |
| Header | cookie `00 38 00 01`; checksum = the first word of a sha256 over the world's non-script blocks | deterministic, specific to the world; the type-16 rule below |
| Envelope | 0x8000-byte CBXS / CEND chunks, one literal-only RefPack stream each, 32,368 decompressed bytes per chunk (repack.py's `encode_page`) | E3; far below the 0x14000 decompress buffer |

**Blocks per section (schema 1).**
- Course: materials (type 0) not listed by the sky, every patch (1), the path file (14, RID 0), the world-script
  block (16) in the skies' form (92 zero bytes: dropped by its cookie, so no checksum is needed and none is carried).
- Sky: the sky's materials; with `geometry: native` the sky's model, instance and lights (2, 3, 6) re-targeted (IR.md
  §8.4); the type-16 zero form.
- Not emitted: 13, 15, 18, 20, 22 (T0c's strip tests: absent is safe one at a time; T1's worlds ride without all of
  them, §4) and every T2+ type. `sdb.py check` passes on the output except its retail rule "every section has 1 x 13,
  3 x 14, ...", by design.

**The patch record** (0x1B0, TERRAIN.md §2) from IR.md §2: `m_iFlags` = 0x29 (base + lightmap layers) | 0x1A9 and
0x600000 with a shine texture | 0x80000 / 0x100000 clamps | 0x800000 sparkle; `m_sSurfaceFlags` bit 0x01 = collide
(the rest from the native hint, else 0x8); `m_SMap` = (0, section, the section's global hull); the light-page id is
stored raw (resolve adds m_iNumImages). Derived when the IR has no hints, **as EA's tool did** [verified on ARA1]:
- the box = the box of the 16 **Bezier control points** (the power basis converted per axis: c0, c0 + c1/3,
  c0 + 2c1/3 + c2/3, c0 + c1 + c2 + c3): bit-identical to retail on 1,772 of ARA1's 1,913 patches;
- the sphere = the box's centre and the distance to the farthest control point (the whole sphere bit-identical on
  218: the radius's rounding differs);
- the corners P(0,0), P(0,1), P(1,0), P(1,1) (bit-identical on 1,890);
- every derived field within 1 cm of retail on 1,912 of 1,913.

**Materials** (0x14 + the flip tail): tex0 / tex1 the compiled image ids; flags derived as 0x10001 | 0x20000 cutout |
0x40000 translucent | 0x80000 / 0x100000 clamps | 0x200030 reflect, or the hint's word.

**Textures** (`shape.py`): bare SHAPE records (TEXTURES.md §2): the 16-byte header, +0x10 = 0x80, levels from +0x80
(max(bytes, 256) each), indexed textures **swizzled** (INDEX8S / INDEX4S: the GS PSMT8 / PSMT4 layouts as
cTextureMan_buildPixelUpload uploads them), then the palette block in CLUT order (an 8-bit CLUT's index bits 3 / 4
swapped) holding the used entries' highest position + 1 rounded up to 4. All 1,411 of BAM's images and light pages
decode and re-encode byte-identical [verified]; 5 need a hint (four 16 x 16 INDEX4S images whose levels are 128
bytes, not 256, and half of whose texels the upload never writes; one palette block longer than the rule).

**The path file (type 14).** The header word `iiii`; **one AI path and one track path**, 100 m straight from the
free-ride start along its direction; no checkpoints; the start points (FORMAT.md §7: lane -> type 1 arg = lane,
freeride -> type 2 arg 1, spawn -> type 2 arg = index), each on path 0.
- Why two paths [verified, this round's bisection, §4]: with no AI path or no track path, the engine faults while
  loading. With one of each, free ride and race run.
- The cPath layout, read off ARA1's file this round [verified: a walk of its 129 AI paths and 8 track paths ends
  exactly at the checkpoint count, and the start table follows]: a count of tagged extras (code, size, bytes: AI
  paths carry codes 100 and 101, track paths code 0 with a float), the node and event counts, three vectors (ARA1's
  first AI path: the start, a far point, the start again), 16-byte nodes (a direction, then a distance along the path
  [I]), 16-byte events. The meanings are F3's to settle; T3 replaces the synthetic paths with the track's own.

## 2. The budget report

`compile.py` prints it, and `--report` writes it as JSON. The validator applies the same numbers as errors and
warnings.
- Per section: the decompressed page size and its chunks, blocks, pool blocks (cSectionBlockAllocator simulated:
  MRU first, first fit, `offset + pad + size < block`, 16-byte alignment [I]), and the largest resource against the
  pool's block (128 KB; 16 KB for skies).
- For the world: the bound texture ids against 1,500 (D14: the host raises it when a track needs more; FORMAT.md
  §8), and the heap (the shared textures + the path file) against the 48 MB game heap.

| World (row) | Course page | Pool (128 KB) | Sky page | Pool (16 KB) | Texture ids | Heap |
|---|---|---|---|---|---|---|
| T1SJ: ARA1 + ASKY via the bam IR (0/44/-1) | 3.74 MB, 116 chunks | 7 of 96 | 0.35 MB, 11 | 1 of 8 | 191 (144 + 47) | 3.2 MB |
| T1GARI: T1B's Garibaldi IR (0/44/-1) | 4.66 MB, 144 chunks | 13 of 96 | 0.88 MB, 28 | 1 of 8 | 162 (146 + 16) | 3.8 MB |

The host's pool line agrees [verified]: 128 KB 89 free of 96 (T1SJ), 83 of 96 (Garibaldi), 16 KB 7 of 8; **0
section and 0 shared stream blocks after race tick 1**, so the worlds are fully resident (PLAN §6.3). T0C's repack
streamed 61 shared (texture) blocks in free ride (T0.md).

## 3. Identity

- **sim id** = sha256 of: `SSX3TRACKID\0`, the sim-ABI version (`SIM_ABI` = 1 in compile.py until the exe carries its
  own, T8) and 0; then every block **except** types 4, 5, 6, 7, 9, 10, 13, 20 (particles, lights, textures, audio),
  sorted by (section name, type, RID), each as the name (16 bytes), type, RID index, size, the decompressed bytes; a
  word 0 (no sidecar sim sections in schema 1); the manifest's `unsupported` list, canonical.
- **full id**: the same with the render types (a shared texture stored in two pages counts once).
- The IR hash is the cache key only (IR.md §0).
- **Cross-OS** (the coordinator's option: the converter itself on both OSes; no install). The Windows side already
  has Python 3.14.0 (`%LOCALAPPDATA%\Programs\Python\Python314`; the `py` launcher finds no 3.12). The Linux side
  runs 3.12.3. Both import from the same disc and compile. The result is **byte-identical** on both: the IRs, the
  bigs and the reports (sim id, full id) of T1SJ, the neutral T1SN, and T1GARI from T1B's IR [verified].
  - The derived-field path (T1SN, Garibaldi: float64 + `sqrt` only) is covered too.
  - The tick logs agree as well: Windows = Linux through location 22 (§4).

| | IR hash | big sha256 | sim id | full id |
|---|---|---|---|---|
| T1SJ (bam, hints) | 41739e7fc5fa378c | 30c5d00fff373d68 | 1578ef0c36ab942a | 5cbc110897340b25 |
| T1SN (bam, `--neutral`) | b27f5cf12c0fe119 | 379e1cd0e0eaa2fe | f7a55f4466ca6928 | 1f7e04e4c376c7a2 |
| T1GARI (T1B's ir1) | 556f7e48a8f62ad6 | a9221e2994e7de6a | bcfa97aaccacb926 | 4e9dc4825ee22193 |

## 4. Gates (fork 29fa9127; Linux = `bl`, Windows = `bw` host builds of that rev in scratch)

| Gate | Result |
|---|---|
| ARA1 terrain -> IR -> native (`bam.py gate`) | **PASS**: 1,913 patches, 139 materials, 144 images, 47 light pages, the sky's model, instance and 2 lights, the start records: each compiled block equals retail's byte for byte once the re-targeted ids are mapped (RIDs; a patch's m_SMap and texture ids; a material's texture ids; the sky's section byte and hull) |
| Validator | clean on T1SJ, T1SN and T1B's Garibaldi (`reset on 622 patches: behaviour not implemented (T3)`) |
| Byte-reproducible | two runs of the importer: identical IRs (every file); two compiles: identical big and report; the same on Windows (§3) |
| Round trip with our decoders (scratch `rt.py`) | `model_convert.World` + `terrain_convert.all_patches` + `tex_convert.decode_shape` read the compiled T1SN and T1GARI as they read retail. They give back the IR: coefficients, uvs, lightmap rectangles, surfaces, texture refs and the collide bit of every patch, the corners within 1 cm of the IR's evaluation, every texture level's RGBA (388 levels) **PASS** both |
| Free ride through 22, Linux (`SSX3_RACE` free-ride descriptor, row 0/44/-1, lockstep, stick forward 3,000 ticks) | T1SJ, T1SN, T1GARI: **no fault, 3,000 race ticks**. Start = the IR's freeride start dropped to the ground. Garibaldi descends 430 m (z 993 -> -42,117). T1SJ's tick log = T1SN's: the derived bounds and the missing sky do not reach the simulation |
| Straight-line descent, Garibaldi (Linux, stick forward, 36,000 ticks) | the rider stays on the snow from the start (z 993) to the bottom of the terrain (z -271,800, tick 17,155). It then runs off the terrain's lower edge, and the game puts it back at the start. The second descent stops against the terrain at tick 28,053 (speed 0), and the game resets it. No fall-through: z stays inside the patches' box until the edge. No reset loop: 2 resets in 36,000 ticks, no fault |
| The same on Windows (hidden, lockstep, software back end) | T1SJ and T1GARI: **tick log = Linux's** (3,000 ticks) |
| Race through 22, Linux (the classic debug-FE route, T1GARI) | no fault to race tick 3,000. The 6 riders start on T1B's 6 lanes and the human descends. The AI riders stay near the gate, since the synthetic AI path is 100 m long (T4) |
| Frames (software back end) | T1SJ: ARA1's lit terrain under the ASKY dome. T1SN: the same terrain with a black sky. Garibaldi: its canyon terrain, lightmapped, under a black sky (no sky geometry in T1) |

**The load fault** (the coordinator's report: every compiled world faulted before race tick 0). It was bisected with
scratch variants of T1SJ, each run 3 s:
- retail ARA1's type-14 block alone fixes it;
- a synthetic path file with 1 AI path + 1 track path rides;
- 0 + 1 and 1 + 0 fault.

The missing 13 / 15 / 18 / 20 / 22 blocks and the one-node layout are not involved. One combination does fault and
stays open: retail 14 + retail 16 (with the retail checksum) + TRANSP's minimal 13 / 15 / 18 / 20 / 22 together. The
compiler emits none of them.

## 5. Try it (the user; PLAN T1's sign-off against PCSX2)

1. Build with your Tricky disc configured once:
   `SSX3_ISO=/mnt/c/.../SSX\ 3\ \(USA\).iso SSX3_TRICKY_ISO=~/ssx/builds/SSX\ Tricky\ \(USA\).iso \
   tools/port/play.sh --build-only` (the Tricky image in `builds/`, or a `/mnt/c/...` path).
   - It converts Garibaldi into `builds/x/tracks/gari/` (gitignored; redone when the converter changes) and writes
     `play\ssx3_track.bat`.
   - Without `SSX3_TRICKY_ISO` the launcher is written only if the world is already there. The one command is
     `importer.py --iso <Tricky> --world GARI import -o builds/x/tracks/gari/ir`, then once per mode (round T2C,
     §7.6) `compile.py builds/x/tracks/gari/ir --out builds/x/tracks/gari/mount --name TRK_GARI_F --modes freeride
     --report builds/x/tracks/gari/report_F.json`, and the same with `TRK_GARI_R`, `race` and `report_R.json`.
   - The game picks `TRK_GARI_F` for a free ride and `TRK_GARI_R` for a race. If a world is missing or broken, the
     game stops and the .bat shows the reason (`[tracks] FATAL: ...`). It never runs retail Snow Jam instead.
2. Start `\\wsl.localhost\ssx\home\<user>\ssx\play\ssx3_track.bat`. It logs to `%TEMP%\ssx3_play`, then copies the log to
   `play\ssx3_track.log`, like the other launchers.
3. In the front end, pick **Snow Jam** (Peak 1). Every Snow Jam event loads Garibaldi through location 22:
   - **Free Ride** first, if the menu offers it on Snow Jam;
   - then **Race**, which ran without a fault in the headless test.
   - The headless tests used the debug FE's route and a free-ride descriptor; the real FE's menus were not driven
     this round.
4. **What to expect** (T1's terrain-only list; since T2 the objects, rails, collision and the sky dome are in: §7):
   - No objects, trees, rails, signs or collision models (T2), and no sky dome (a black sky).
   - AI riders stand near the gate in a race (no AI paths, T3 / T4).
   - Reset patches do not reset yet (622, T3).
   - Records go to `pc/tracks.txt` (T0b's isolation), not to Snow Jam's.
5. **Compare against your PCSX2 Tricky screenshots** of the same spots:
   - **lightmap brightness**: shadows, light pools, and the overall level of the snow;
   - **texture orientation**: snow and rock textures not mirrored or rotated; tiling direction along slopes;
   - **seams**: no cracks or steps between neighbouring patches, no missing patches, no texture jumps at patch
     borders.
   - Note anything odd with where it is (the HUD's position / the frame), so the importer or compiler can be checked
     there.

**Signed off (user, 2026-12-05):** two comparison videos (port vs PCSX2 Tricky, ridden in step) ; the verdict: solid, for the terrain alone. Frames sampled every 4-6 s: geometry, texture orientation and lightmap placement match, no seams; the port is a little brighter and bluer in places, to recheck with the sky and fog (T6).

## 6. What T2 adds, and open items

- **T2 (models, instances, collision, rails): done in round T2A (§7).** Schema 1.1 adds the kinds `models`,
  `instances`, `collision` and `rails`. The compiler emits types 2, 3, 8 and 12 and a script-less type 16. The sky
  becomes neutral instances, and T2B's Garibaldi carries a dome.
- **F3 / T3:** real paths (AI, track, checkpoints) replace the synthetic pair; type 16 with scripts, or behaviours;
  `reset` patches; 13 / 15 / 18 / 21 when a track wants audio, painted light, anchors or the HUD bar.
- **Open:**
  - the fault of retail 16 + TRANSP's minimal tables together (§4);
  - the meaning of the cPath extras, vectors and node words (F3);
  - the sphere's radius rounding (218 of 1,913 bit-identical; all within 1 cm);
  - the exe's own sim-ABI constant (T8);
  - `SIM_ABI` stands in for it until then.

## 7. T2: objects (round T2A)

*Round T2A, 2026-12-05: fork a4f85b1d, workspace fe0a0e9. New in `tools/tracks/`:
- `objects.py`: the type 2 / 3 / 8 / 12 / 16 codecs (FORMAT.md §12-§15);
- `objmap.py`: IR 1.1 to and from the decoded blocks;
- `validate_obj.py`: the 1.1 checks.

Extended: `ir.py` (schema 1.1), `importers/bam` (VERSION 2; `--terrain-only` keeps T1's output),
`compile.py` (COMPILER_VERSION 2) and `validate.py`. Host builds of a4f85b1d in scratch (`bl`, -O0).*

```
python3 -I tools/tracks/objects.py --iso "SSX 3 (USA).iso" check     # every object block of BAM round-trips
```

### 7.1 What the compiler emits

- **Course section** (its global page):
  - the models used by section-0 instances, plus unused ones;
  - one empty model (one node, nothing drawn) when an instance is collision-only (`model` -1);
  - the instances;
  - the collide models: `mesh` as method 1; `octree` as method 3; `spheres` as method 1 icosphere meshes (42
    vertices, 80 faces each; 6 spheres per mesh; summary line `spheres as meshes: N spheres in M bodies`);
  - the splines whose `modes` share a bit with `event.modes` (summary line `rails left out by mode: N`);
  - **type 16 without scripts**: the collide records, a handle per instance, the spline data. A shared method-0
    record is added for instances without collision.
  - The type-16 checksum (+0xC) is computed over every other block before type 16 is finalised.
- **Sky section** (the 16 KB pool): the models and instances of section 1 (IR `sky.geometry: instances`), or a dome
  generated from `sky.dome`. The sky's lights stay native blocks (IR.md §8.4).
- **Instances**:
  - an instance is emitted when its `modes` share a bit with the world's modes (`--modes`, default `event.modes`;
    round T2C, §7.6). The summary line is `N instances (M left out by mode of K mode-masked)`;
  - an inactive rail is emitted without its grind / handplant bits (T5).
- **Budgets**, per section: one model's block must fit its pool block (128 KB / 16 KB).

| World | Course page | Pool (128 KB) | Largest | Sky page | Texture ids | Heap |
|---|---|---|---|---|---|---|
| T2SJ (bam, hints) | 7.63 MB, 236 chunks, 6,698 blocks | 36 of 96 | 51,008 | 0.35 MB | 191 | 3.2 MB |
| T2SN (bam, `--neutral`) | 7.68 MB, 238 chunks | 37 of 96 | 51,008 | 0.35 MB | 191 | 3.2 MB |
| TRK_GARI (T2B's IR 1.1) | 9.59 MB, 297 chunks, 8,709 blocks | 51 of 96 | 36,096 | 0.90 MB | 162 | 3.8 MB |

TRK_GARI: 650 models, 3,341 instances (168 mode-masked), 468 collide models, 103 splines (66 rails left out by
mode: freestyle-only).

### 7.2 Derivations (what native hints override)

- **Models**:
  - The vertex scale is the per-axis max |position| of the model's vertices (rounded to f32).
  - Batches are greedy (at most 60 vertices, 3 strips; a longer strip is split with a 2-vertex overlap).
  - The node box is the batch vertices' box.
  - Context flags: bit 0 for alpha (cutout / translucent), bit 1 for a reflection. The model flags are its
    contexts' OR & 0xB.
  - The mesh flag is 0.
  - The no-mesh / no-anim words are **0** (all BAM, FORMAT.md §12). The first derived build wrote -1 there, and
    every derived world (T2SN, Garibaldi) segfaulted on load [verified, fixed].
  - Hints: `scale`, `flags`, and per node `box`, `mflags` and per context `flags` and `batches`.
- **Instances**:
  - The sphere and box come from the model's vertices under the instance's matrix and scale.
  - Words 0-3, 34, 35, 37 and 39 are 0. The light cache is 0xFFFF; render flags bit 0 = `deform`. The DMA offset is
    0xA0.
  - The colours are converted to 5551 in the model's vertex order.
  - Hints: `sphere`, `box`, and leftover `words`.
- **Collision**:
  - Face normals: the unit (c - a) x (b - a). Boxes: one per 10 faces.
  - InitFlags per method: none 0x10000, mesh 0x210000, box 0x200000, spheres / octree 0x210000. Compiler 11 (R2A2A):
    a hint-free box record that a drawn instance uses gets 0x210000. Bit 16 becomes the instance's m_iFlags bit 0,
    and the world view lists only instances with bits 0 and 1 set (TRICKY.md §15.4).
  - Surface Flags bit 0 = `wall`. Stype = `surface`.
  - Hints: the 97 normals that differ; per record `init`, `script` and leftover surfaces.
- **Rails**:
  - The segment box is the Bezier control-point box.
  - The spline box is the union of its segments' boxes.
  - `distance` is the cumulative length. prev / next / parent are the chain inside the rail.
  - A null `inv` is fitted by constrained least squares through u(0) = 0 and u(L) = 1, falling back to linear when
    not increasing.
  - Hints: isect leftovers, the tail, the 43 spline boxes, head words.

### 7.3 Gates [verified]

| Gate | Result |
|---|---|
| Codecs | `objects.py check`: every object block of BAM decodes and re-encodes byte-identical (10,644 models, 41,113 instances, 2,659 splines, 4,616 collide models, 44 world-script files) |
| ARA1 objects -> IR 1.1 -> native (`bam.py gate`) | **PASS**. Each compiled block equals retail's once ids are re-targeted (RIDs' section bytes; an instance's section / hull; script ids -1): 964 models, 3,053 instances (colours included), 171 splines, 285 collide models, type 16's collide tables (1,027 records, 3,052 handles) and spline data, 2 sky lights. T1's kinds are unchanged: 1,913 patches, 139 materials, 191 textures |
| Validator | clean on T2SJ, T2SN and T2B's Garibaldi. Info lines: 30 records with leftover parts; 6 / 58 loose inverse fits; 168 mode-masked instances (Garibaldi) |
| Byte-reproducible | two imports give identical IRs; two compiles give identical bigs and reports |
| T1 unchanged | `bam.py --terrain-only` + the T2 compiler give T1SJ's big, sim id and full id (30c5d00fff373d68, 1578ef0c36ab942a, 5cbc110897340b25) |
| Windows Python 3.14 = Linux 3.12.3 | identical IRs (T2SJ, T2SN), bigs and reports (T2SJ, T2SN, TRK_GARI) |

| | IR hash | big sha256 | sim id | full id |
|---|---|---|---|---|
| T2SJ (bam, hints) | 4dafa50e7b8d0bdc | 713ad820b7a3b889 | 54c841e4d5c7550e | de4ea3ec3252ec66 |
| T2SN (bam, `--neutral`) | 3d824a951d57a5b1 | 51bde17e4eedf2cc | 3547d65a9e4a8f5f | c5cad34f34ffe128 |
| TRK_GARI (T2B's ir1) | ca53669412c8caba | 9489785180cf8aa5 | b12e807e18a0fabd | 57ba9e7b1562cc0a |

### 7.4 Scenarios (headless, Linux, free ride through location 22, lockstep, stick forward)

The free-ride descriptor and row 0/44/-1 are T1's. A warp is the console's `warp` at pad frame 700
(SSX3_CONSOLE_SCRIPT); transport adds 200 cm along the rider's front. MS_Railslide is `m4` in the tick log.

**Check that the world loaded.** A mount that is missing or failed silently runs retail ARA1. The run scripts count
the world's file reads (SSX3_FILE_LOG).

| Scenario | Result [verified] |
|---|---|
| Rail grind, Snow Jam (T2SJ) | warp to (-171333, 38104, -276218): the rider lands on rail 0 (`bam:ARA1:spline:0`, 4 segments, ~39 m) at race tick 407 and stays in MS_Railslide for 126 ticks, 14-104 cm from the curve. Control: T1SJ (no rails), the same warp: no m4 |
| Rail grind, Garibaldi (TRK_GARI) | warp to (1561, 450, -2081): attaches at tick 402 on rails 0 / 1 (`tricky:GARI.PBD:spline:0/1`), runs on through rails 2 and 4: 238 ticks of m4 |
| Wall, Snow Jam | free ride: at tick 477 the rider hits instance 2667 (`bam:ARA1:instance:2667`; record 921, a wall). Speed drops from 2,117 to 370 and it wipes out (m2). A/B: the same IR with that instance's collision -1 is identical to tick 476, then rides on at 2,115. T2SN (derived fields) gives the same tick log as T2SJ for 600 ticks |
| Object, Garibaldi | at tick 328 instance 97 (`tricky:GARI.PBD:instance:98`, a wall-surfaced mesh) pushes the rider up (z 221 -> 275 in 2 ticks). A/B without its collision: T1's line, to the hundredth. **Round T2C:** the push-up came from the inside-out faces (§7.6). Instance 98 is a chain-link fence (Fnc_FenceChainLink_NoLogo_1026). Re-wound, it deflects the rider: speed 1,780 -> 1,476, sliding along it |
| Sky | Snow Jam: ASKY's dome as neutral instances. Garibaldi: T2B's dome, drawn (blue above the start stands). On the start frame 11,063 pixels stay black against 28,093 without the dome |
| No fault | T2SJ, T2SN, TRK_GARI: 3,000 race ticks each, every block resident |

Frames (software back end) are in scratch: the Snow Jam grind on a blue rail with trees and the mountain backdrop; the
Garibaldi grind; the Garibaldi start gate.

### 7.5 Findings for T2B and open items

- **Garibaldi, stick forward.** From tick ~450 the rider circles inside the box of `tricky:GARI.PBD:instance:91`
  (model 14, record 65, a wall mesh about 14 x 14 m, z 352-1002) at 140-760 cm/s until tick 3,000. **Solved in
  round T2C (§7.6):** the importer had turned every collision face inside out.
- **T2B's review items** were not judged from frames this round: colour brightness, glass as cutout, leaves bumping.
  The start-gate frames look plausible.
- **The model bit 0 and mesh flag**: their readers (MODELS.md §10) are not found; they are hints.
- **Per-mode rails and instances**: the compiler filters rails by `event.modes` (the coordinator's rule) and keeps
  every instance. Whether SSX 3 can switch objects per mode was not searched this round (T5). **Round T2C (§7.6):**
  instances are filtered as well, with one world per mode.

### 7.6 Round T2C: per-mode worlds, the loud selector, the inside-out collision (2026-12-05)

*Fork fdcbad88 + the T2C patch, workspace 0afcfc0. Changed:
- `compile.py` (`--modes`, COMPILER_VERSION 3);
- `importers/tricky` (`ssx3_face`, version 3);
- `validate_obj.py` (the winding check);
- `pc/tracks/devtrack.cpp`, and `host/plat/overlay.{h,c}` (`PlatOverlayReadPath`);
- play.sh's track block.
Host build: win32 + Linux, -O2, in scratch.*

**Per-mode worlds.** SSX 3 hides an object per event only through a world script (HideInstanceFunc, cHideNode), and
a T2 world carries none. So `compile.py --modes freeride|race|freestyle` (a comma list; default `event.modes`) leaves
out the instances and rails outside the modes. The report gains `modes`, plus `instances_ir`: compiled instance k =
IR instance `instances_ir[k]`, written when any instance is left out.

| World (Garibaldi, IR bca67223ee5d26f8) | Instances (left out) | Splines | big sha256 | sim id | full id |
|---|---|---|---|---|---|
| `TRK_GARI_F` (`--modes freeride`) | 3,173 (168) | 103 | 0fe7fdb1f0f4f848 | e931013fa68f46f8 | d3600426cfb05507 |
| `TRK_GARI_R` (`--modes race`) | 3,178 (163) | 103 | 62896d9f2a33484c | 9734a3516dbe4963 | 557af36f1ff7e6a6 |
| (`--modes freestyle`) | 3,336 (5) | 169 | | | |

The counts are TRICKY.md §9.4's.

**The selector** (`SSX3_DEV_TRACK=TRK_GARI`, T0.md §3):
- At the game module's start, the event's game mode picks a world:
  - `<name>_F` for free ride and the two challenges;
  - `<name>_R` for race;
  - `<name>_S` for slopestyle, big air and half pipe;
  - otherwise `<name>` itself.
- It never falls back to retail Snow Jam. Each of these stops the game with `[tracks] FATAL: ...` as the log's last
  line:
  - a bad name, row, RACES or FILE;
  - no mount serving any of the worlds;
  - a big that is not BIGF, or that lacks `data/worlds/<world>.sdb` / `.ssb` within the file (read at boot through
    `PlatOverlayReadPath`; no file-log line);
  - an event whose mode has no world.
- `play\ssx3_track.bat` then prints the line and waits for a key.

**The trap: every Tricky collision mesh was inside out.**
- The cause: Tricky stores the outward normal (b - a) x (c - a), SSX 3 derives (c - a) x (b - a) (IR.md §11.3), and
  T2B copied the faces.
- The importer now re-winds them (a, c, b).
- The trapping object, `tricky:GARI.PBD:instance:91`, is **Mdl_Rock_SmallRock3_2**:
  - a 14 x 14 m rock, 6.5 m tall, at (-4002, -5456, 505);
  - about 110 m down from the start along -x, left of the fall line, just after the stadium exit;
  - all 54 of its faces pointed inward;
  - in PCSX2 it is a solid rock that turns the rider away.
- It was not a mode-hidden object (modes 7), a box or a trigger.

| Gate | Result [verified] |
|---|---|
| Orientation (SSX 3's normal against the mesh centre) | ARA1 89 % of faces outward. Garibaldi before 28 %, after 72 % (open meshes make this a statistic) |
| Validator winding check (closed meshes, signed volume) | bam ARA1 123 closed, 0 inside out (173 open). Garibaldi before: 3 closed, **3 inside out** (models 39, 59, 60). After: 0 (414 open) |
| A/B on the rock (instance 97's collision removed in both, so the line reaches the rock) | before: in at tick ~430, then circling 1-6 m from its centre to tick 900. After: bounces off at tick ~415 (1,439 -> 796 cm/s) and rides away |
| Free ride, stick forward, 3,000 ticks (`TRK_GARI`, all instances) | diverges from T2A's at tick 328 (the fence deflects), then rides to (17483, 36694, -42276) (z -423 m) by tick 2,999 |
| Selector, Linux -O2 | fatal at boot, 0 ticks: empty mount, missing mount folder, an 8 KB zero big, a big whose members are named for another world. Fatal at the game start: only `_F` mounted and a race. Picks: free ride -> `_F`, race -> `_R` (324 reads of that big), plain `TRK_GARI` -> both |
| Windows -O2 (hidden, D3D11, lockstep, `TRK_GARI_F`, free ride, 3,000 ticks) | **tick log identical to Linux -O2's**. File log: Linux's 1,031 lines are Windows' first. The fatal case stops the same way, with no crash dump. The .bat's FATAL display tested through cmd.exe |
| T2A's worlds with the new compiler | T2SJ, T2SN, T1SJ: the same bigs (713ad820b7a3b889, 51bde17e4eedf2cc, 30c5d00fff373d68) and ids; `bam.py gate` PASS |
| Reproducible; Windows Python 3.14 | two imports and two compiles (F, R) identical; Windows: IR, bigs and reports identical (and T2SJ, T1SJ) |
| Tricky `check`, `selftest` | all claims ok (one new: the re-wound faces); selftest ok |
| Host | trap_check 0 (Linux, Windows); cc_check 0 fatal; override_check 0 findings (32 hooks); odr_check 0 new; determinism audit 0 (both); classic_check identical (3,000 ticks, -O2) |

**Frames and the review items** (D3D11, scratch: `t2c/runs/winfr_frames`, `wspots_f`, `wgate_f`):
- The free ride passes the stadium structures, snow-laden trees and a lit jump:
  - the leaves draw as cutout with no fringe;
  - the start-area pillars are not blown out.
- Frames after a console warp face the ground or the sky (the camera does not settle in a few frames), so these are
  not comparison frames.
- Brightness: the baked colours average 2x ARA1's (TRICKY.md §9.7). Not changed without a PCSX2 frame of lit objects.
- Glass as cutout and leaves' collision (bounce 0, solid) were not seen in these frames.
- **For the user's next comparison video:**
  - the start gate and stands in full sun (object brightness);
  - the rock about 110 m below the start, on the left (it should turn the rider away);
  - a ride through foliage (do leaves stop the rider in PCSX2?);
  - any glass (stadium, jumbotron);
  - the icy cave (ice floor near (28666, 58040, -58336), roof 15 m up);
  - the chevron-marked turns (the chevron strips' patches cluster at (17445, 23426), (16374, 56787) and
    (30672, 78914)).

## 8. T3: the race (round T3A, 2026-12-05)

*Fork 25af6b44 + the T3A patch; workspace 6650fca. IR 1.2 (IR.md §12), FORMAT §16-18, TRICKY.md §10. COMPILER_VERSION
4, bam importer 3, Tricky importer 4.*

### 8.1 What the compiler emits for `race.json`

- **Type 14** (the section's path file): `paths.path_file` then `paths.encode_paths`. The boxes are derived; the
  checkpoints are padded to 6; one start point per `markers.json` start (IR.md §12.3). An IR without `race.json`
  keeps T1's synthetic file (start points only).
- **Type 21** (the radar): native (bam), else built from lane 0's chain of track paths (FORMAT §18).
- **Type 17** (camera triggers): native only.
- **The reset patch flag** (0x02, IR.md §2) for every `reset` patch.
- **The behaviour member** `data/worlds/<name>.beh`, next to the .sdb / .ssb, when there are reset volumes:
  little-endian, "PCTB", u32 version 1, u32 count, then per volume 12 f32 (centre[3], axis[3][3], half extents in
  cm). It is in the sim id (the sidecar part of the hash). pc/tracks/race.cpp reads it when the dev selector picks the
  world; a malformed one stops the game.

### 8.2 Native mechanisms first; what is a pc/ behaviour, and why

| Source behaviour | Chosen | Why |
|---|---|---|
| Tricky reset surface (surface 0, 622 Garibaldi patches) | **native**: patch flag 0x02 | SSX 3's own reset-on-contact (`checkForReset`, eAutoReset 1); retail ARA1 uses it (475 patches) |
| Reset objects: the rivers (44, sphere bodies), the reset crowd stands (64, meshes), the ResetZone planes (20, triggers with no collision) | **pc/ behaviour**: reset volumes | No native form: SSX 3's surface table has no reset surface (IsResetSurface is 0 in all 19 rows of the loaded table, read in a scratch run), so a collide record cannot carry one; a type-16 record's only other hook is its world script (InstanceScriptId), and T2 worlds carry no scripts (FORMAT §15). A trigger with no collision has no SSX 3 form at all without a script |
| The 4x4 crowds (71) with the reset effect | dropped | No collision method and no hit report: the effect can never fire in Tricky either |
| Finish, forks, AI paths, track paths | **native**: the path file | SSX 3's own race logic (FORMAT §16) |

**The behaviour and online play.** It is part of the simulation and keeps no state: each AI tick (hook tick_input,
before cAI::update, also on every tick a rollback re-simulates) it reads the riders' positions and motion states and
calls the game's own `cRider::checkForReset(0, eAR_Scripted)` for a rider inside a volume (float32 dot products only).
A rider already resetting (motion state 3) or past the finish is left alone. Its log line and the reset counter skip
re-simulated ticks. The record writer (results.cpp) skips them too: the sync test re-simulated the finish and wrote
5 records before the fix, 1 after.

### 8.3 The development autopilot (a test switch)

`SSX3_TRACK_AUTOPILOT=1` (pc/tracks/race.cpp): in a descriptor race (`SSX3_RACE`) the local human's device pad comes
from pc/net's input bot (`PcNetGlueBot`: the stick toward the AI path ahead, tuck, a jump when slow), so a headless run
rides a whole course. Off by default; it is read only from the environment and runs only in the tick_input hook, never
in a retail path. The test descriptor: Quick Play (`path 1`), race (`mode 0`), Snow Jam (`location 0`), 1 human,
`ai 0` (the game still fills the field with 5 AI riders). A Multi Play descriptor (`path 2`) with one human faults in
the retail `cGMMPRaceHandler::raceFinish` (it reads `iNumberAI + 2` riders): a descriptor error, not a track bug.

### 8.4 Gates [verified]

| Gate | Result |
|---|---|
| bam gate, ARA1 (IR 1.2, native hints) | **PASS**: every emitted block equals retail's, now with the path file, the radar and the camera (1 each) |
| paths.py check | types 14 (50 round trip, 97 empty), 17 (20), 21 (11): byte-identical; the IR round trip of all 50 path files too |
| Garibaldi race, Linux -O2 (TRK_GARI_R through 22, autopilot, lockstep) | start to the finish to the results (game flow 3): rider 0 P1 at race tick 14,996 (race over at 15,583); the 5 AI riders follow Tricky's AI paths down the whole course (all near the line at rider 0's finish); 1 reset by a volume (AI rider 4, a crowd stand); no fault |
| The same on Windows -O2 (hidden, null audio, scratch save) | **tick log identical to Linux's** (14,990 race ticks) |
| Save diff (P9's seed card) | mc0 byte-identical to the seed; only `pc/tracks.txt` (`record dev.TRK_GARI 0 0 0 0 2 14996 P1`) and settings.ini are new |
| Soak: 3 races in one process (race, results, the FE, the next race; Next Event / Go To Map stay hidden: T0B2) | no fault; 3 identical results; location 22 restored after each; mc0 identical |
| E13 off course: a warp into a ResetZone (race tick 813) | reset by volume 45 at tick 814, back on the course at tick 854 (in the air), on the ground at 902 (1.5 s); no further reset; rider 0 still finishes P1 |
| Sync test K=8, WRONG=2, the Garibaldi race to the finish | **0 failures** (25 windows); ticks identical to the plain sync run |
| trap_check (both) / cc_check / override_check / odr_check / determinism audit / classic_check | 0 / 0 fatal / 0 findings (26 overrides, 32 hooks) / 0 new (the same 2 src debug-menu clashes outside the -O2 baseline as fork HEAD's build) / 0 findings (linux, win32) / identical (3,000 ticks) |

**Retail Snow Jam through bam vs retail** (Quick Play race, autopilot, Linux):
- T3SJ (bam IR 1.2) through 22 differs from tick 0: the starts lie ~15 cm apart. Location 22's own fileName loses
  ARA1's event data (scripts and tables keyed by it); with `SSX3_DEV_TRACK_FILE=ARA1` the starts are retail's.
- With it, the tick log equals retail's for race ticks 0-611. Tick 612: AI rider 3 touches instances 2547 / 2629,
  whose collide records name world scripts (56328, 56072). T2 worlds carry no scripts, so they act as plain walls. An
  A/B with their collision off is identical to retail through tick 979; the next difference (tick 980) is of the same
  kind. The race-over tick equals retail's (11,712) with them off.
- The BAM copy through 22 (t0_devcopy, the same settings) equals retail exactly, so location 22 itself changes nothing.
- Sync test on T3SJ through 22: 0 failures. Through location 22 the rollback logs "BXrandom diverged" in the
  re-simulated finish frames (T3SJ 7, Garibaldi 5, retail 0); BXrandom is outside the hash. For the online rounds.

**Event scripts** (`event_scripts: none`). Retail's ARA1 bank is not needed for a race to run: the Garibaldi and T3SJ
races go from the start to the results without one. What it changes, measured: the starts by ~15 cm, and the 4
"casts" on the race's stream. An imported track starts its riders exactly on its lanes.

### 8.5 Ids (this round's worlds, scratch)

| World | sim id | full id | big sha256 |
|---|---|---|---|
| TRK_GARI_F | 7a60d560f62d3099 | 0685723786c8804c | 610649ff4ffabc14 |
| TRK_GARI_R | a8489d7f312f211b | f7065c8eedb58944 | 8cd615bd68d3bbc9 |
| T3SJ (bam, IR 1.2) | c74e47e353c89d10 | 1d76e04e8a6166c9 | f9d4c06e6b53bff8 |

Every T2 id changes (§7.3's table): COMPILER_VERSION 4, the race chunk and the radar; a Tricky world also gains the
reset flag and the behaviour member.

### 8.6 Open

- A restart from the pause menu was not driven on the imported race (the descriptor route has no pause script; T0B2's
  restart gate through 22 stands, and the volumes stay loaded across a restart since the game module stays).
- Tricky's race-line events with no mapping (TRICKY.md §10.2) and the AI code 102 are dropped and listed.
- Reset delay (a volume that waits) is refused until a source needs it.
- The finish camera / podium for imported tracks (type 17 / 18) and the HUD's checkpoints (Tricky has none).

## 9. T4: AI on imported tracks (round T4A, 2026-12-05)

*Fork 03b72c74 + the T4A patch; workspace 84dfda6. COMPILER_VERSION 5, Tricky importer 5 (TRICKY.md §11). Worlds and
runs in scratch ($S/t4a); the user's discs read only.*

### 9.1 What changed

- **The importer** (TRICKY.md §11): Tricky code 100 becomes a `jump` whose argument is SSX 3's jump word (the approach
  speed in km/h from bit 4 up, the pipe / rail / spin / flip bits clear); T3A passed Tricky's raw argument, which
  `cComputer::checkForJumpEvent` read as 11-29 km/h with random pipe and rail bits. Code 105 (a gap) becomes
  `reset_zone_end` over its span instead of `jump`.
- **The compiler** (`paths.ai_attributes`): an AI path with no native attributes takes 46 (easy, medium and hard; no
  speed rule), as before, except a source weight of 0: 0x20, no difficulty bit, so `cComputer::scorePath` never
  picks it at a fork (Garibaldi: path 62). A bam IR keeps its native attributes (the ARA1 gate is unchanged).
- **pc/tracks/stats.cpp** (test switches, read from the environment only): `SSX3_TRACK_RACE_STATS=1` logs every
  rider's finish (race tick, place), resets (where, and the AI path and position it is put back at), wipeouts and
  longest stall (by its position: a rider held against a wall keeps a velocity), with summaries at the race's end,
  when the computers have finished and when every rider has. It reads the riders only and skips re-simulated ticks;
  it works on retail races too. `SSX3_TRACK_AI_DIFFICULTY=0..2` sets the difficulty level the computers read (profile
  0's character, `cBENewPlayerInterface::setDifficultyLevel`): scratch saves only.

### 9.2 The location-22 AI branches (fork 03b72c74)

| Site | What it does | At location 22 |
|---|---|---|
| computer.cpp:252 `updateRiderDifficulty` | +25% trick difficulty at ERA5, +10% at CRA3 / DRA4 | neither: the default |
| computer.cpp:287 `setAttributeLevels` | stat level 7 / 4 / 1 by the location's peak (`segmentID`) | the host event's peak (Snow Jam: 0, level 1), as retail Snow Jam |
| computer.cpp:1430 `flagEventPathEvent` | the finish counts in race modes or at listed locations | race mode: counts (22 is not listed and needs not be) |
| rider.cpp:697 `initAlways` | the world-circuit first-time drop-off at ABC1 | never |
| rider.cpp:717 `initAlways` | free ride / time / points challenge start point by location | default: start 1 of type 2 (the IR's free-ride start); a race uses the gates |
| rider.cpp:5463 `GetNISEndPosition` | an NIS end point by the section manager's location | default (2, 1); imported tracks run no NIS scripts |

`locationID` of record 22 stays 22 (pc/tracks/location.cpp copies names, peak, type, script id and difficulty only),
so every branch above takes its default. No change to location 22 (T0.md unchanged).

### 9.3 The measurements (Linux -O2, lockstep, Quick Play race, 1 human + 5 AI, seeds 1-3)

**The rubber band decides the passive scenario.** `cComputer::setupWarp` slows a computer that leads its human by
more than `mRubberBandAhead` (325-475 m) when its glue level is AI_GLUE_SLOWDOWN, which levels 2-5 have; level 1 (AI
index 1, `setIndividualRiderDifficulty`) has AI_GLUE_NONE. With a slow human every computer but rider 1 is held back,
so rider 1 leads by 16-27 s. A passive human (no input) is slower on Garibaldi than on Snow Jam (it finishes about
45 s after the first computer, against 13-22 s), so the band engages there and rider 1 led all three Garibaldi runs;
with the human braking the whole race the same happens on retail Snow Jam (rider 1 or 5 first, the others held). The
fair comparison of the AI is therefore the autopilot (the human ahead: no band slows anyone).

| Scenario | Garibaldi (T4A world) | Retail Snow Jam |
|---|---|---|
| Autopilot human P1, difficulty 1: the computers' distance behind the line at the race's end | best 140 / 16 / 169 m, last 669 / 466 / 510 m | best 32 / 269 / AI won, last 540 / 612 / 661 m |
| The same, difficulty 0 and 2 (seeds 1-2) | last 456-564 m (0), 231-553 m (2) | last 578-618 m (0), 515-581 m (2) |
| The best computer (7 autopilot runs) | rider 1 x4, 2 x2, 3 x1 | rider 2 x5, 1 x2 |
| Passive human: the first computer, the spread to the last | rider 1; 23.6 / 39.1 / 22.7 s (the band) | rider 4; 11.3 / 2.3 / 14.2 s |
| Computer resets in a race (max per rider), autopilot / passive | 2-3 / 2-7 | 1-2 / 7-9 |
| Longest computer stall (position < 3 m/s), autopilot / passive | 1.1 s / 1.1 s | 1.9 s / 3.6 s |
| The human braking the whole race (seeds 1-3): the leading computers | held by the band in place: stalls of 22-92 s early on (race ticks 1,100-2,900), 0-7 resets; the first finishes at ~15,300, the last +695-748 s | held by the band, and reset in place every 200 ticks (one spot, the same AI path position): 190-315 resets per computer; they finish at ~64,000-72,000 within 2-140 s |
| A rider stuck for good | none (the T3A world: the passive human, seed 3, looped at (135339, 199306, -209248)) | none |

**The gate and its window.** With the human leading, every computer is within 1.25 times retail's worst distance behind
the line (661 m: the window is retail's own spread under the same autopilot and seeds, plus a margin for Garibaldi's
1.33 times longer course): Garibaldi's worst is 669 m. No computer stalls more than 5 s (retail's worst 3.6 s) and none
loops in resets (at most 7 in a race, spread over the course). The T3A world (old jump arguments) gave last-computer
distances of 441-581 m: the jump fix changes the feel near take-offs (no braking to 11-29 km/h, no spurious pipe or rail
jumps), not the pace. These hold with the human racing or riding passively; a human braking the whole race lets the band
hold the leading computers on both tracks (Garibaldi freezes them, retail resets them in place): the game's design, not
the import.

**The trapped spot** (135339, 199306, -209248) was a reset loop, not a missed reset: the rider resets,
`switchToResetPath` puts it at its AI path's point 50 cm ahead, which on path 27 lies inside a Tricky 105 gap (the path
60 m above the snow); `putAt` drops it into the pit, a reset patch resets it again, every 80 ticks for good (a second
loop on path 26, param 42,532). T3A mapped 105 to `jump` assuming `cAIPath_getResetPos` lands past a jump; it does not
(the jump only raises the upper bound, which is used when the lower one equals the rider's position, never in practice).
A `reset_zone_end` raises the lower bound to the zone's end, as retail ARA1 uses it (34 such events): the reset lands
past the gap. With the T4A world the passive human of seed 3 finishes with 0 resets.

### 9.4 Gates [verified]

| Gate | Result |
|---|---|
| Two lockstep runs, Garibaldi race (autopilot, seed 1) | identical (14,728 race ticks) |
| Windows -O2 (hidden, null audio, scratch save) vs Linux | tick log identical (14,700 race ticks) |
| Sync test K=8, WRONG=2, Garibaldi to the race's end | 0 failures |
| Online loopback (tools/online/loopback_race.sh, a scratch copy with `--server-env` for the mount; dedicated server + 2 clients, 2 humans + 4 AI, 65 ms simulated latency) on TRK_GARI_R | all 3 exit 0; user 753 hashes, 0 bad; bot 753, 0 bad; both humans crossed the finish; sound seam on |
| A pause-menu restart (pad script: Start, Restart, Yes, Continue; then no input), against a fresh race with no input (seed 1) | no fault; the restarted race starts at the fresh race's exact positions and runs to the results: all 6 finish, the human last in both (fresh: AI 15,303-16,721, human 16,944; restarted: AI 15,484-17,167, human 17,994). Not tick-identical from race tick 2 (an AI's speed): the race's seeds are drawn once per load (one "[race] seeds" line) and a restart continues the streams, as retail does (retail Snow Jam's restart differs from its fresh start at race tick 0: the riders' start points 15 cm apart) |
| Quit to the FE and race again | the pause menu's Quit (Yes) returns to the game's FE with location 22 restored; START there rides on (ABC1, 3,000+ ticks, as retail's same script), no fault. A second race through 22 after the FE (an SSX3_RACE list of two) is **tick-identical to a fresh start** (16,091 race ticks, the same results) |
| trap_check (both) / cc_check / override_check / odr_check / determinism audit / classic_check -O0, -O2 | 0 / 0 fatal / 0 findings (26 overrides, 34 hooks) / 0 new (the same 2 src debug-menu clashes) / 0 findings / identical (3,000 ticks) |

**"BXrandom diverged" through location 22 (T3A's open item): not track-specific.** It comes from the results gate
(pc/net/rollback.cpp `GateBegin`) and the sync test's stand-in confirmed tick (AI tick - K): a first run holds the
pending kGFSM_Finishline until its tick is confirmed (about K frames); a re-simulation of those frames runs with the
newer confirmed tick and releases it at once ("game state 4 -> 5 ... re-simulated; not in its first run"), so state
5's update and render draw BXrand in frames whose first runs did not. Retail Snow Jam with K=8 alone: 7 diverged, 8
early releases; with WRONG=2 0, because there the release frame's rollback is a wrong re-simulation, which is not
checked. Garibaldi: 7 (K=8), 5 or 7 (WRONG=2). Every run: 0 hash failures (presentation only; rand.bx is outside
the hash). The fix belongs to pc/net (ROLLBACK.md §12.2's check; round N3A).

### 9.5 Open

- Tricky's weights 20-100 have no SSX 3 form (no fork probability): kept as 46; Tricky 101 (speed zones, km/h) kept.
- A difficulty test switch only through the profile (scratch saves); the ranked AI difficulty per imported track is
  a manifest matter for later (PLAN §4.4).

## 10. T6: every Tricky course world (round T6A, part 1, 2026-12-05)

*Fork 399b6286 + the T6A patch; workspace 1087a81. COMPILER_VERSION 6, Tricky importer 6 (TRICKY.md §12). Worlds,
runs, frames and contact sheets in scratch ($S/t6a); the user's discs read only. T6A changes no C++: the runs use
T4A's Linux and Windows -O2 builds (fork f36f2a93's host, the same pc/tracks).*

### 10.1 Collision carriers [verified: the engine's code, A/B races]

How SSX 3 tests an instance against its collide record (`intersect_instanceIntersect`,
src/intersect/worldsphtree.cpp):
- it walks the nodes of the instance's **render model**, skips the nodes without a mesh, and pairs the k-th node that
  has one with collide mesh (or sphere tree) k of the record (`tPolyModelList::getMeshPolyModel(k)`, no bounds
  check);
- it moves the query into that node's space (the bone matrix, 1 / the model's scale) and tests mesh k only when the
  query is inside that node mesh's box (`IsInBoxTransformed`, `m_fvMin` / `m_fvMax`);
- the ground test (`cOverlapList::terrainIntersect`, mode SurfaceParts) skips every part whose surface is
  `eST_Undefined`; the wall test (`staticObjectIntersect`, PlainParts) takes all parts.

So an imported instance collided only by accident:
- a collision-only instance (IR model -1) shared an empty model (one node, no mesh): it never collided. Mesablanca's
  bridge deck (`Mdl_bridgesurface_3000`) let every rider through; 25-34 resets per rider at the bridge;
- a drawn model with more mesh nodes than its collide model has meshes reads past them (an A/B that gave the deck a
  real model rode it, then faulted);
- a drawn model's node boxes, not the collision's, gated the test.

**The carrier** (compile.py `emit_objects`, objmap.py `carrier_model` / `carrier_boxes`): for each collide model used
by an imported course instance (no native hints) with a mesh or sphere record, one model of one identity node per
collide mesh (or tree), each with an empty mesh (no contexts: nothing is drawn) whose box is that mesh's + 25 cm
(`CARRIER_MARGIN`). A collision-only instance uses it as its model. A drawn instance keeps its model with no collision
(the none record) and gets a **twin**: an instance of the carrier at the same place with the record. Box and none
records keep the shared empty model. Retail worlds carry native hints and are untouched: ARA1 through the T6A compiler
gives the same big as through HEAD's, and `bam.py gate` passes.

A ridden piece also needs a surface, or the ground test skips it (TRICKY.md §12.3): with the carriers alone the rider
on Mesablanca's deck bumped along at 800-1,000 cm/s (m1); with the deck's surface it rides at 2,300-2,500.

### 10.2 The worlds (compiled F / R / S: free ride, race, freestyle)

| World | Title | Big F / R / S (MB) | Pool blocks (of 96) | Texture ids (of 1,500) | Heap (MB) | Carriers / twins (R) |
|---|---|---|---|---|---|---|
| GARI | Garibaldi | 11.1 / 11.1 / 11.3 | 55 | 162 | 3.9 | 466 / 2,682 |
| ALASKA | Alaska | 9.4 / 9.4 / 9.6 | 32 | 233 | 5.3 | 53 / 548 |
| ALOHA | Aloha Ice Jam | 9.3 / 9.3 / 9.5 | 42 | 215 | 3.8 | 206 / 755 |
| ELYSIUM | Elysium Alps | 11.6 / 11.6 / 11.8 | 60 | 150 | 3.6 | 554 / 2,269 |
| MEGAPLE | Tokyo Megaplex | 5.8 / 5.8 / 5.8 | 20 | 148 | 3.1 | 277 / 464 |
| MERQUER | Merqury City | 11.7 / 11.7 / 11.9 | 64 | 235 | 3.2 | 1,081 / 3,147 |
| MESA | Mesablanca | 10.1 / 10.1 / 10.2 | 51 | 164 | 3.4 | 684 / 1,639 |
| PIPE | Pipedream | 5.1 / 5.1 / 5.1 | 22 | 108 | 2.2 | 14 / 161 |
| SNOW | Snowdream | 8.0 / 8.0 / 8.0 | 38 | 165 | 2.9 | 801 / 1,739 |
| TRICK | Trick Tutorial | 2.5 / 2.5 / 2.5 | 7 | 55 | 1.5 | 27 / 562 |
| UNTRACK | Untracked | 6.2 / 6.2 / 6.2 | 26 | 75 | 2.7 | 46 / 502 |

Every world fits T0C's pools (96 x 128 KB) and the 1,500 texture ids: no host limit was raised (D14 not needed). The
largest patch extent, Elysium's 254 m, needed the validator's bound raised from 200 m to 500 m (a tool limit, not an
engine one: patches are evaluated in place). The freestyle worlds carry Showoff's objects; its events wait for T5.

**Try it:** `tools/port/play.sh` with `SSX3_TRICKY_ISO` set converts every course into `builds/x/tracks/<code>/`
(when missing or older than the converter) and writes `play\ssx3_tracks.bat`: a numbered menu of the courses, then
the game with `SSX3_DEV_TRACK=TRK_<CODE>`; pick a Snow Jam event in the FE. `ssx3_track.bat` stays Garibaldi.

### 10.3 Gates [verified] (Linux -O2 lockstep unless noted; Quick Play race, 1 human + 5 AI, seed 1)

| Gate | Result |
|---|---|
| Import, validate, compile (11 worlds x F / R / S) | all exit 0; the validator clean on all 11, 0 inside-out closed meshes; importer `selftest` ok; all 33 SSH files rebuild byte-identical |
| Free ride, stick forward, 7,500 ticks | no fault on all 11 |
| Race, autopilot human, to the results | the human finishes on 9: Garibaldi 14,724 race ticks, Snowdream 10,828, Aloha 9,061, Megaplex 1,100 (one lap), Merqury 18,148, Mesablanca 12,751, Pipedream 5,385, Trick Tutorial 1,840, Untracked 15,514. Not on Alaska and Elysium (§10.4) |
| AI (the passive runs: no input, `SSX3_TRACK_RACE_STATS`) | all 5 computers finish on 8 worlds; on Untracked and the Trick Tutorial the passive human finishes first and ends the race (Untracked: 3 computers in; the Trick Tutorial's 30-40 m short); longest stall 3.5 s (Mesablanca), at most 13 resets a rider (Elysium). Alaska: 4 of 5 by race tick 280,247 with up to 502 resets each, a reset loop in the last basin (§10.4) |
| Passive human (no permanent trap) | finishes on 8; trapped on Alaska (the basin), Elysium (the door) and Snowdream: it stops in a deep-powder dip (Tricky 4, SlowPowderedSnow) 140 m before the finish. The same with T4A's compiler (no carriers) and without the fallback surfaces: a world matter (§10.4) |
| Windows -O2 (hidden, D3D11, lockstep, null audio) = Linux | tick logs identical on Megaplex (1,104 lines), Aloha (9,065), Untracked (15,518) and Snowdream (10,832, frame dumps on) |
| Garibaldi regression | the fence at tick 328 deflects (1,767 -> 1,477 cm/s; T2C 1,780 -> 1,476); the rock A/B (fence collision removed) bounces at tick 415 (1,415 -> 804; T2C 1,439 -> 796) and rides away; grinds: T2C's warp no longer meets a rail (the free ride's heading at tick 400 changed in T3; T4A's world gives the same 0), a warp along today's heading grinds rails 0 / 1 for 158 / 153 ticks on both T4A's and T6A's worlds; the passive race = T4A's (AI 15,303-16,721, human 16,944); the autopilot race 14,724 as T4A. The stick-forward free ride now wipes out on the radio tower's phantom box at tick 1,226 (a collision-only instance, solid in Tricky), where T4A's world let it through |
| Sync test K=8, WRONG=2, Garibaldi to the race's end | 0 failures (24 windows); ticks identical to the plain run |
| Online loopback (T4A's loopback copy, `--server-env` etc. for the mount; server + 2 clients, 65 ms) on TRK_GARI_R | all 3 exit 0; user 753 hashes, 0 bad; bot 753, 0 bad; both humans finish |
| Retail ARA1 | `bam.py gate` PASS; the big equals HEAD's compiler output byte for byte (full id 1d76e04e8a6166c9) |
| Host checks | not run: T6A changes no C++ |

### 10.4 Open, and the frames for the user's review

- **Alaska:** the race line ends in a basin before the finish; Tricky's `Mdl_ForceWind_5000-5003` triggers (4 boxes
  stepping 35 m up the last climb) push riders out. Without them the human slides back and forth for good and the
  computers loop through resets on AI path 97. ForceWind is a T5 behaviour (PLAN: force); no reset volume is missing.
- **Elysium:** `Mdl_Elys_Door_5000` (a frame and four leaves, closed in the model, no animation in the data, record
  surface 13) stands across the line 50 m before the finish; the human stops at it, the computers pass by their
  stall resets. Tricky opens it somehow (not in the decoded data): T5.
- **Megaplex** finishes after one lap (18 s): Tricky's laps (lap gate, teleport) are T5.
- **Snowdream's passive trap** above: Tricky 4 maps to SSX 3's deep powder (provisional, surfaces.py); a human
  rides out. Whether 4 should be powder is a part 2 / T5 question.
- **The frames** (Windows D3D11, autopilot race, 1920 x 1080; scratch `t6a/frames/<world>/raw`, one contact sheet
  per world `t6a/frames/<world>/<world>_sheet.png`, made by `tools/tracks/contact_sheet.py`) show every world drawn
  and lit with its HUD. What looks wrong, for the review:
  - red blotches on the snow: Garibaldi (frames 3,600, 7,200), Mesablanca (6,400), the pipe walls of Pipedream
    (2,800); maybe their art, to compare with PCSX2;
  - Elysium's door drawn flat grey (its material has no texture, 0xFFFF) and closed;
  - a strong sun bloom over the start gates of Aloha, Merqury and Untracked;
  - warm pink / orange snow on Elysium and Snowdream (their dusk lighting?), a very dark passage on Aloha (7,700);
  - Untracked's six riders start bunched on one metal grate.

## 11. T5: behaviours (round T5A, 2026-12-05)

*Compiler version 7, importer 7, IR 1.3 (IR.md §13); the Tricky rules in TRICKY.md §13. Approved by the coordinator:
the boosts (every box that uses one), the doors, the lap gate with its state in game memory, deep powder kept.*

### 11.1 The behaviour member, version 2

`data/worlds/<name>.beh` is still written only when the world has something for it (now: reset volumes or
behaviours; every Tricky world has reset volumes except Pipedream and the Trick Tutorial). Little-endian:

| Part | Layout |
|---|---|
| Header (32 bytes) | "PCTB", u32 2, u32 counts of reset volumes, forces, toggle triggers, toggle targets, u32 lap passes (0: none), f32 lap length (cm) |
| Reset volume (52) | f32 centre[3], axis[3][3] (half-extent vectors, cm), u32 the toggle group whose opening turns it off (0xFFFFFFFF: none) |
| Force (80) | a box (48), f32 dir[3], target (cm/s), rate (1/s), u32 flags (1 flat, 2 a target height, 4 hold), f32 target height, snap (cm) |
| Toggle trigger (52) | a box, u32 group |
| Toggle target (12) | u32 handle (index << 8 \| section: the world cache's instance table), u32 group, u32 actions (1 hide, 2 no collision) |

- A reset volume whose source object is a toggle's target (Megaplex's pinball doors reset on contact) carries that
  toggle's group; the runtime skips it once the group is open (every target's action bits clear), so an opened door's
  reset goes with its collision.
- A toggle's IR instances become every compiled instance made from them: the drawn instance and its collision carrier
  (§10.1). Elysium's door: course instances 3,310 (drawn) and 5,615 (carrier). A door that a mode leaves out is
  dropped with its triggers.
- The lap length is the jump in distance left where the course wraps: from the end of the track path whose end has
  the least distance left to the start of the one with the most (Megaplex: line 1's end, -1,667, to line 0's start,
  136,175: 137,842 cm).
- pc/tracks still reads version 1 (T3A-T6A worlds); the sim id covers the member as before, so every world with
  one has a new id with compiler 7 (Garibaldi's member is the same volumes behind the new header).

### 11.2 The runtime (pc/tracks/race.cpp)

Per AI tick, in hook `tick_input` before `cAI::update` (re-simulated ticks too), after the lap call-out's timer:
the toggles, then per rider in the AI's order the forces and the reset volumes. All of it is float32 arithmetic on
the riders' fields and the world's instance records: no state outside the rollback set.

- **Forces:** the rider's position inside the box (grown by 150 cm in the importer: Tricky tests the rider's sphere).
  The change goes through `cRider::applyBoost` (the game's impulse; it relaunches the air predictor of a rider in the
  air: a plain velocity write moved a rider on the ground but not one in the air, round T5A's first Megaplex run).
  A ZBoost (flags 2) acts below its height only; within the snap it moves the rider with `cRider::transport` (the
  game's teleport, the `warp` command's) and gives back its velocity. The hold (flag 4, LapBoost) damps the horizontal
  velocity by 0.92 a tick (Tricky's constant) and pulls it to the box's axis at the box's rate: the port's stand-in
  for Tricky's centring, which keeps the rider in the tube's column (without it the first rider rose 52 m and drifted
  out of the column before the lift's top).
- **Toggles:** a rider inside a trigger box clears the targets' state bits (`m_iFlags &= ~0x63`: 3 drawn,
  0x20 / 0x40 collides) through the world cache's instance table. The instance records are the state; `cWorld::resetMap`
  restores them on a restart.
- **The lap gate** (hooks `track_path_init` in `cRider::initPath` and `track_path_dist` in
  `cRider_checkTrackPathEvents`, host-only `PC_HOOK` lines; elf_check byte-identical): the distance left the game
  measures on the rider's track path gets `laps * length` added, where `laps` (0 .. passes - 1) is the whole number
  nearest to (MinDistanceLeft - the measured distance) / length; at the start both fields get (passes - 1) laps.
  MinDistanceLeft is a rider field, so the count needs no state of its own, and it drops by one where the course wraps
  (the measured distance jumps by a lap when the game moves the rider from line 1 to line 0). Everything that reads
  the distance left counts laps: the race position (`cAI::UpdateRankingPlacement`), the AI's catch-up, the results'
  estimates (`cRider::estimateFinishTick`, from TotalPathDistance, which `cAI::RefreshGroupAI` takes from it). The
  game's path events convert distances to path positions with the path's own base, so with a lap still to ride they
  fall before the path's start: the finish fires on the last lap only, and the native finish event stays.
- **Call-outs:** when a rider's count drops, a log line; for player 1 the overlay's notice ("3 LAPS TO GO", "2 LAPS TO
  GO", "FINAL LAP": Tricky's texts) for 3 s, cleared only if no other notice replaced it. Presentation only, not on
  re-simulated ticks. SSX 3 has no lap HUD; its position HUD and results count laps through the distance.

### 11.3 Gates [verified] (Linux -O2 lockstep unless noted; Quick Play race, 1 human + 5 AI, seed 1)

The worlds: importer 7, compiler 7 (behaviours: Alaska 7, Elysium 1, Megaplex 49, Merqury 18, the others none).

| Gate | Result |
|---|---|
| Autopilot human, all 11 | finishes all 11: Megaplex 17,004 (3 laps, 1st), Alaska 19,260, Elysium 21,057 (the door opens at 20,596), Merqury 18,148; the other 7 tick logs identical to round T6A's |
| Passive human (no input) | finishes 10 of 11 (Megaplex 24,142, Alaska 36,807, Elysium 32,589, Merqury 32,165); Snowdream stops at the 13 m climb (TRICKY.md §13.5: a passive rider cannot climb it in Tricky either), dropped from this gate |
| The 5 computers (first .. last AI finish, race ticks) | Megaplex 16,941 .. 20,541 (60 s; resets at most 9, the longest stall 3.0 s), Alaska 21,206 .. 27,551 (106 s; 9), Elysium 22,233 .. 28,010 (96 s; 7), Merqury 18,310 .. 22,051 (62 s; 5), Aloha 9,414 .. 11,056, Garibaldi 15,303 .. 16,721, Mesablanca 13,461 .. 17,061, Pipedream 4,413 .. 5,745, Snowdream 11,876 .. 12,885; Untracked (a braking human, so the race runs on) 16,139 .. 43,680 (stalls up to 31 s); **Trick Tutorial: none** (§11.4) |
| Windows -O2 (hidden, D3D11) = Linux | autopilot tick logs identical: Megaplex (17,008 lines), Alaska (19,264), Elysium (21,061) |
| Sync test (`SSX3_SYNCTEST=8`, `WRONG=2`), passive human | 0 failures on Megaplex, Alaska, Elysium, Merqury, Garibaldi (28 .. 61 windows each), and each tick log equals the plain run's through the race's end |
| Online loopback (Windows, server + user + bot, 65 ms; 2 humans + 4 AI) | **0 bad hashes**: Megaplex 980 checked per client, both humans finish the 3 laps (race ticks 26,997 / 29,281; 18 lap call-outs on each client); Alaska 2,197 (20 min; the 4 computers finish 20,966 .. 22,785, the bot's human 43,330; the user's rider, scripted input for its first 20,100 ticks and none after, still 3,345 m out when stopped: §11.4); Garibaldi 753 (= T6A), both humans finish |
| Garibaldi regression | the fence (tick 328), the rock A/B bounce (415) and the free ride: tick logs = T6A's; rails 0 / 1 grind 158 / 153 ticks (= T6A); race and passive tick logs = T6A's; sync test above |
| Free ride 7,500 ticks | Megaplex, Elysium, Alaska, Merqury: 0 faults |
| Checks | trap_check 0 / 0; cc_check 0 fatal; override_check 0 (36 hooks); odr 0 new; determinism audit OK; classic_check identical at -O0 and -O2 (3,000 race ticks); elf_check OK (hybrid byte-identical) |

The autopilot's sync test also has 0 failures, but its tick log drifts from the plain run's (Megaplex from tick
1,607): the input bot keeps its counters outside the rollback set (pc/net/netglue.cpp `sBot`) and writes the pad on
re-simulated ticks too. The test driver's, not the behaviours': the passive runs match exactly.

### 11.4 Open

- **Trick Tutorial's computers never finish** (round T6A's data too: no behaviours there, tick logs unchanged). Its
  6 AI paths end 42 .. 53 m short of the finish line with no path after them; SSX 3 resets a computer that rides more
  than 10 m from its path for 223 ticks (`cComputer::checkForReset`) and puts it back at its path's end, so it loops.
  The fix belongs in the importer: extend an AI path that ends short of the finish along the race line past it
  (it changes the other worlds' dead ends too, 22 .. 38 m on Garibaldi and Aloha: rerun their gates).
- **Alaska online, the user's scripted rider** (no input after 20,100 ticks) had not finished after 20 minutes;
  its place was not logged (offline, a rider with no input at all finishes at 36,807). Hashes all good.
- **Untracked's computers are slow to finish** (stalls up to 31 s, round T6A's data): not looked at.
- **Megaplex's tube top:** each rider resets about 5 times at `Resetzone_ABC_4000`, the plane over the tube's top
  start (Tricky's data: it respawns the rider at the top start; TRICKY.md §13.4).
- **The doors' opening** (an AnimObject, 1.33 s): the 4 leaves are one model's objects, not instances, so the door
  vanishes in one tick. A follow-up: an AnimObject behaviour. The door targets are picked by "door" in the editor
  name (Elysium 1, Megaplex 6); other AnimObject targets are not run.
- **LapBoost's centring** is the port's stand-in (the hold); **TubeEndBoost** uses exit 1 of 3 (TRICKY.md §13.2).
- **Other node types** (Roller, Fence, MeshAnim, ...): counted in each IR's unsupported list.
- **Solo Freestyle (D11): not started.** It needs: the `_S` world entered in a Showoff event from the selector, the
  AI count 0 at `cGameModeMan_initGameMode`'s `iNumberAI`, the event's end (Tricky's Showoff time limit or finish),
  the trick and speed boosts of Showoff mode (forces like these, from the `_S` IR), and the score on the results
  screen.

## 12. T5: Tricky's take-off, location 22's music, start lanes in the air, dead-end AI paths (round T5B, 2026-12-05)

*The user's findings U1, U8 and U9 (PLAYTEST_USER_1.md (private notes); RECON_U.md (private notes) §1, §2.5, §4) and Trick Tutorial's computers
(§11.4). Each rule comes from the source game's code or data, or from SSX 3's own constants, as cited. The src lines are
host-only PC_HOOKs (pc/hooks.tsv); the PS2 build is unchanged (`tools/elf_check.sh` byte-identical).*

### 12.1 U1: Tricky's take-off rules (IR 1.4 `rider_rules`)

Tricky's form of `cRider::applyJumpPop` (SLUS_203.26 0x1284e0) returns after the take-off event. Neither of SSX 3's
later penalties exists in it (RECON_U.md (private notes) §1.4.1). The Tricky importer writes `rider_rules: {early_takeoff_damping:
false, vertical_takeoff_loss: false}` for every Tricky world, with that evidence in provenance (IR.md §14). Each rule
takes SSX 3's own form:
- **No vertical-take-off loss.** This is world data. The compiler sets SSX 3's patch flag 0x20 on every patch
  (`PATCH_NO_VERTICAL_LOSS`; 0x9 becomes 0x29, as on the retail superpipes BHP1 / CHP2 / EHP3). `applyJumpPop` already
  skips its x 0.8 on such a patch. Every patch, because Tricky has no steepness test: SSX 3 tests the contact point's
  normal, not the patch's.
- **No early take-off damping.** The behaviour member's version 3 adds a rules word to the header (`<4s8I`; bit 0
  `BEH_RULE_NO_TAKEOFF_DAMPING`). A world with rules and nothing else still gets a member: Pipedream's is the header
  only. Hook `takeoff_damping` (`PC_HOOK_HANDLED` in `applyJumpPop`'s damping test, after SSX 3's own half-pipe course
  test) returns 1 while such a track holds location 22 (pc/tracks/race.cpp). Versions 1 and 2 are still read (rules 0).
- **Not carried over** (§12.5's measurement): the steep take-back, the terminal-velocity cap and Tricky's 0.9
  steep-wall blend each changed the pipe's apexes by at most 0.2 m.
- `COMPILER_VERSION` is 8. T5A listed 7 but left the value at 6.

### 12.2 U8: location 22's music (pc/tracks/music.cpp)

- **The problem.** The radio treats location 22 as a hub (`>= 17`). `StartLocationMusic` plays the peak theme of
  peak bit None, which falls through to Peak 3's `sphub3.mus`, and `GetSongCategory` gives category 4, which has no
  songs.
- **Hook `track_music_location`** (in `StartLocationMusic` after it copies the location record, and in
  `GetSongCategory` after it reads the location). While a track holds 22, the location is answered as the host
  event's location (`PcTracksHostLocation`, the event the track was entered from). A Snow Jam race host gives
  category 0, the EA Trax race songs, and no peak theme.
- **Hook `track_music_peak`** (the mountain radio's ambience). The ambience is that of the host's peak bit.
- **Unchanged.** The DJ's location lines keep location 22's own peak bit (None), so none play. The playlist and the
  request line are SSX 3's own.

### 12.3 U9: start lanes in the air (hook `track_start`, pc/tracks/race.cpp)

- **The hook.** It runs in `cRider::initPath`, just after `putAt` drops the rider from its lane to the ground below.
  - While a track holds 22, a lane whose start lies more than `kAirStart` = 100 cm above that ground is put back at
    its own height: the same `putAt`, with no drop.
  - 100 cm is SSX 3's own reach below a rider: `cGroundMotion::setupGroundVectors` probes from 100 below to 200
    above. A rider standing higher has no ground in SSX 3's sense.
- **The hold and the drop are SSX 3's.**
  - The gate holds the rider (MS_Static) through the countdown.
  - `cGateControl::doGateLaunch` switches it to the ground state with the launch speed. With no ground there it falls,
    and the gate leaves in natural air.
  - This is Tricky's behaviour: the riders are held at the lanes during the countdown and fall through the gate's
    floor at "go" (RECON_U.md (private notes) §2.5).
- **The lanes, measured** (the hook's log, every lane of the 11 worlds):
  - Alaska's lanes 0-2 are 2,436-2,527 cm above the slope, so they start in the air.
  - All other lanes are within 35 cm below to 1 cm above the ground: Elysium -35, Trick Tutorial -6, Untracked -5,
    Mesablanca -4, Snowdream -2..1, the rest 0.
  - Alaska's lanes 3-5 (the gate `_1001`) also read 0. `putAt`'s ray meets a surface at the lane's own height there.
    The IR gives both gate instances collision model 37, a mesh. RECON_U.md (private notes) §2.5 read their record as no collision:
    open.
  - All six Alaska riders hold at 77.8 m until race tick 20, then fall. Lanes 0-2 leave the gate in the air; lanes
    3-5 launch off that surface's edge. They land near 46 m at race tick 132.

### 12.4 Trick Tutorial's AI: dead-end paths extended (importer, race.py `extend_dead_ends`)

**The rule** (SSX 3's own constants):
- **No next path.** At its path's end a computer looks for another AI path. A candidate needs more than 200 cm left
  past its nearest point to the probe, 796 cm ahead (`cRider::updateAIPath`, `checkAIPathSwitch`,
  `calculateAheadDist`). It must also lie within 5,000 cm of that probe (`cComputer::scorePath`).
- **The extension.** A path with no such next path that ends before the finish is extended:
  - along the race line it ends by, at its own side offset and height offset;
  - through the main chain;
  - to 996 cm past the finish (the look-ahead plus the end margin, so the aim point and the switch window stay on the
    path through the line);
  - straight on along the line's last direction where the race line stops sooner.
- **Off the race line.** A dead end more than 5,000 cm off the race line is a side path. It is left alone and goes to
  `unsupported`.
- **Provenance.** Each extended path's entry gets `src: {extended_cm, reason}`.

**The data:**
- **Trick Tutorial.** All 6 paths are dead ends 41-51 m before the line. They are extended by 50.8-60.7 m and now end
  996 cm past it, 3.7-17.3 m to the side. The race line itself ends 7 cm past the finish.
- **Nine other worlds have no dead end before the finish** by this rule (Untracked's are side paths, below), so
  no other world's AI paths change.
- **Untracked's 4 dead ends** (712, 725, 1,766 and 2,418 m before the finish) lie 75-236 m off the race line. They
  are reported, not extended: a candidate for its stalls.

### 12.5 Gates [verified] (Linux -O2 lockstep unless noted; Quick Play race, 1 human + 5 AI, seed 1)

| Gate | Result |
|---|---|
| Pipedream's last pipe, R1A's bot, unlimited boost (apex above the lip per air, m) | T5A: 32.7 44.2 65.1 44.2 64.7 44.3 33.1 (the middle tier on every other air). **T5B: 65.3 65.0 65.1 64.8 65.2 64.9**: above the top tier (50-61 m) on every air off the verts, as R1A's mode (c) |
| The same without boost | T5A 4.2-8.1; **T5B 7.7-13.5** (R1A's (c) to the decimetre) |
| Each other Tricky difference on top of T5B (scratch toggles) | no steep take-back: identical (both); no terminal-velocity cap: <= 0.2 m (boost; the cap bit at 4,000 on the y-1,027 m wall); blend 0.9: <= 0.2 m (no boost). None carried over |
| Autopilot race, all 11 worlds | the human finishes on all 11 (Alaska 19,437; Trick Tutorial 1,033, where all 6 now finish by race tick 1,046) |
| Passive race (the AI gate) | all 6 finish on Alaska, Elysium, Garibaldi, Megaplex, Merqury, Mesablanca, Pipedream and the Trick Tutorial (computers 971-1,046: they no longer loop). **Aloha: 4 of 5 computers**: rider 3 loops on a reset trap (12.6). Untracked: 2 of 5 before the passive human finishes; with the human braking all 5 finish (16,187-38,220), longest stall 31.5 s (T5A: 31.5 s). Snowdream: not run (its climb, §11.4) |
| Alaska's start | the six riders hold at 77.8 m (MS_Static) until race tick 20, fall at the launch, land near 46 m at race tick 132 and race to the finish |
| Music (the file log's MUSIC.BIG reads, by member) | Garibaldi, Pipedream, Alaska and the Trick Tutorial play `irobot` (an EA Trax race song) with its loop set `irloops0`. T5A's Garibaldi played `sphub3` 736 times |
| Windows -O2 = Linux | Pipedream, Alaska, the Trick Tutorial: tick logs identical |
| Sync test (K=8, WRONG=2), passive | Pipedream, Alaska: 0 failures; the tick logs equal the plain passive runs through the race |
| Online loopback, Pipedream (server + user + bot, 6 min) | 632 hashes each client, 0 bad; both humans finished |
| T5A's Aloha world on the T5B build | tick log identical to T5A's passive run: the new hooks change nothing without the rules (music, start and damping hooks included) |
| Garibaldi regression | the fence (tick 328: 1,767 -> 1,477 cm/s), the rock A/B bounce (415: 1,415 -> 804), the free ride and the rail grinds (0 / 1: 158 / 153 ticks): tick logs identical to T5A's. The race and the passive race diverge from T5A's at race tick 1,645 / 1,739 (a take-off under the new rules); the human finishes, and in the passive race all 6 finish (15,341-18,764) |
| Retail | classic_check identical at -O2 and -O0; the bam gate on ARA1 PASS; a retail superpipe event (location 11, mode 3, 1 human, scripted jumps: 408 airborne ticks) has the same tick log on the T5A and T5B builds (2,376 lines, to the event's end) |
| Checks | trap_check 0 / 0; cc_check 0 fatal; override_check 0 findings (40 hooks); odr_check: the same 2 entries outside the baseline as T5A's build; the determinism audit OK; `tools/elf_check.sh` on the patched tree: byte-identical |

### 12.6 Open

- **Aloha's reset trap.**
  - With Tricky's no-damping rule, computer 3 takes a different line and is reset at race tick 1,658. From then on it
    loops, 114 resets:
    - each reset puts it on AI path 9 near 50 m;
    - it falls about 1.6 m to a slope;
    - it slides back into reset patches (IR patches 1531, 1532 and 1535, flag `reset`).
  - The trap is in the data with or without the rule. T5A's world on this build reproduces T5A's run exactly. A run
    with only the 0x20 rule has all computers finish.
  - The fix belongs with the reset placement (SSX 3's `cAIPath::getResetPos` on Tricky's paths, or Tricky's own
    reset rule), not with the take-off.
- **Alaska's gate `_1001`.** It meets `putAt`'s ray (lanes 3-5 read 0 cm), although RECON_U.md (private notes) §2.5 read its record as
  no collision. Check whether the gates' collision carriers should exist.
- **Untracked's stalls** (31.5 s): 4 side paths end as dead ends 75-236 m off the race line (§12.4).
- **The doors' opening animation** (§11.4): not started this round.

## 13. T5C: Megaplex's lap tube by Tricky's rules (round T5C, 2026-12-05)

*The user's Megaplex findings M2a-M2d (PLAYTEST_USER_1.md (private notes)) with the rules of RECON_MEGAPLEX.md (private notes) §1. Every rule is
Tricky's code or data, as cited; nothing is tuned to make the tube work. IR 1.6 (IR.md §16), importer and compiler
version 10, behaviour member version 4. No src change: the lap texts are drawn from host/gfx's UI traversal.*

### 13.1 Reset triggers are tested as meshes (importer race.py, pc/tracks/race.cpp)

- A trigger or solid object with a collision mesh (method 1) now carries its world-space triangles (`tris`) and a
  `reach`. The box stays as the broad phase: the triangles' extent on the instance's axes, grown by the reach.
- pc/tracks resets a rider when its position is inside the box **and** within the reach of a triangle (the closest
  point on the triangle, Ericson's test). The importer's start filter uses the same test.
- The reach is the old box margin: 150 cm for a trigger (THIN), 100 cm for a solid object. Tricky tests the rider's
  collision sphere (rider +1136); that shape is built from the skeleton (0x2361b0: midpoints of bone pairs) and its
  radii are not decoded [I: the 150 cm stand-in].
- Megaplex: 47 volumes, all meshes, 403 triangles. Aloha 171 / 171 (342), Garibaldi 84 of 128 (424), Mesablanca 202
  (1,172), Elysium 54 of 256, Snowdream 52, Merqury 11 of 44, Untracked 1; Alaska's 11 are boxes; Pipedream and the
  Trick Tutorial have none. pc/tracks holds up to 4,096 triangles.

### 13.2 ZBoost writes z only (0x141cd8)

- A caught rider within the snap of the target (`z_target - z < snap`) gets `mPosition.z` and `mMatrix` row 3's z set
  to the target. x, y, the velocity and the motion state stay. There is no camera call: the chase camera follows as it
  does any move. `cRider::applyBoost` with a zero impulse re-seeds the air predictor in MS_Air, as T5A's boosts.
- `cRider::transport` (a ground snap, MS_Ground and a camera cut) is no longer used.
- The compiler keeps the box of a ZBoost whose snap reaches its bottom (the tube's: 4 km): the catch is one frame.
  The column up to the target (§11) stays for the air shafts (snap 0).

### 13.3 LapBoost and TubeEndBoost (0x140b90, 0x1418a8)

Per rider in a LapBoost box, each AI tick (pc/tracks `LapBoost`):
1. **The lap gate:** a rider whose Tricky lap counter is 0 is not lifted. The counter (rider +276) starts at the
   passes (4 on Megaplex) and drops at each pass of the lap marker (code-12 event, 36 m before the finish). The port
   reads it from `MinDistanceLeft` (which track_path_dist gives the laps still to ride):
   `floor((MinDistanceLeft - marker) / lap length) + 1`. The marker lies 10.5 m from the tube's axis and the finish
   26 m past it, so a rider on its last pass rides through the tube's bottom to the finish.
2. **The exit choice** while not lifting: 0 when at most 10 m above the box's bottom, else 1 / 2 by the side of the
   box's centre along the object's x axis (`lap.side`).
3. A rider in MS_Wipeout (Tricky's motion state 5, set by 0x11d828 with control 19) has its horizontal velocity
   x 0.95. Tricky's state 6 (0x105bc0: control 18, the "RaceStarted2" event) has no identified SSX 3 counterpart: not
   applied.
4. **The entry radius:** no lift farther than 10 m from the box's vertical axis. The first lifted tick nudges the
   rider 20 cm towards the axis and 10 cm up.
5. **Lifting:** the horizontal velocity x 0.92 a tick, then Boost's rule along the force's direction.

TubeEndBoost applies Boost's rule with the exit LapBoost chose: direction and speed from its record (+40, +76; IR
`exits`). The lifting flag and the exit are kept per rider in a ring of 256 AI ticks (tick t reads tick t-1's entry),
so a re-simulated tick reads them as the first run did; pc/tracks stops with a fatal error if the rollback window
reaches 256 ticks.

### 13.4 The lap texts (pc/tracks/race.cpp, host/gfx/uigroups.cpp)

- **Tricky's rule** (RECON_MEGAPLEX.md (private notes) §1.3): at the lap marker, when the counter drops from at least 2, for 2.5 s:
  "3 LAPS TO GO", "2 LAPS TO GO", "FINAL LAP". Nothing at the last pass (1 -> 0).
- **SSX 3's draw:** the HUD's mission-success pop-out. onRender2D's case 0x3A draws "MISSION SUCCESS" with HUD element
  0x3A through `renderText`: the scale grows from 0.4 to 1 and the alpha fades over the last 0.4 of its time. The lap
  text uses the same element, curve, font and `renderText`, stretched over Tricky's 2.5 s, per split-screen panel (a
  panel's own rider; the second panel reflected as the HUD does).
- Why not the state itself: its string is fixed (.rodata 0x46EC18), one state serves both panels, and the rider
  metrix's HUD FX 27 starts it from the simulation.
- **Not `renderExplodeText`:** its only caller draws HUD FX 0x25 / 0x27 / 0x28 (the points' characters flying apart,
  from element 0x13 / 0xD / 0xE to element 0x14), which `cRiderMetrix::losePoints` adds when a wipeout throws points
  away (ridermetrix.cpp). It is the lost-points effect, not a mission text.
- **Where:** host/gfx replaces `cUIStateStack::render2D` on PC (host/replaced_functions.txt), so a src hook there would
  never run. The host traversal calls `PcTracksHudRender(state)` after each state's onRender2D, while the draws are
  still noted as that state's: the text anchors as the HUD does.
- Presentation only: the texts are set on first-run ticks only (`PcRollbackResimulating`), aged in AI ticks, and read
  nothing back into the simulation.

### 13.5 Gates [verified] (fork 92fb7ee6 + T5C; Linux -O2 lockstep unless noted; Quick Play race, 1 human + 5 AI)

| Gate | Result |
|---|---|
| Megaplex's tube, autopilot race | Volume 22 (the ring with the hole) resets 1 rider, against T5B's 21 (below). 18 lifts, 18 ZBoost moves, 0 resets in the tube. The human's teleport (race tick 1,078 -> 1,079) keeps x, y, the speed (2,327 cm/s) and MS_Air; the camera follows (review/t5c/tube_top_after_teleport.png) |
| The last lap | at the 4th pass of the marker (counter 1 -> 0) LapBoost lets the rider through, and it finishes: the human at race tick 17,751 (T5B 17,606, with its centring hold). Passive run: all 6 riders let through, all 6 finish |
| Lap texts | "3 LAPS TO GO", "2 LAPS TO GO", "FINAL LAP" at the marker (race ticks 998, 6,167, 11,890 for the human), nothing at the 4th pass; the pop-out in review/t5c/ (contact sheets of each, Windows -O2 D3D11 frames) |
| Autopilot race, all 11 worlds | the human finishes on all 11 (tick logs and finish ticks as before the rebase) |
| Passive race (the AI gate) | all 6 finish on 10 worlds, **Aloha included** (T5B: computer 3's 114-reset loop; now 7 resets, P1). Untracked: 3 of 6, tick log identical to T5B's (its stalls: §12.6) |
| Windows -O2 = Linux | Megaplex (17,755 lines), Aloha (9,686): tick logs identical |
| Sync test (K=8, WRONG=2), Megaplex passive | 0 failures; the tick log equals the plain passive run through the race (25,423 lines; only the post-race line differs, as before) |
| Online loopback, Megaplex (server + user + bot, 8 min) | 869 hashes each client, 0 bad; both humans' lap counters drop 4 -> 3 -> 2 -> 1 (their texts) and both are let through at 0. Each client draws its own panel's rider |
| Garibaldi regression | the free ride (fence at 328: 1,767 -> 1,477 cm/s), the rock (415: 1,415 -> 804) and the grind warp: tick logs identical to T5B's |
| Retail | classic_check identical at -O2 and -O0; `tools/elf_check.sh` on the patched tree: checksum OK, the hybrid byte-identical |
| Checks | trap_check 0 / 0; cc_check 0 fatal; override_check 0 findings (44 hooks, none added); odr_check: the same 2 entries outside the baseline as T5B; the determinism audit OK |

### 13.6 Open

- **The rider's collision radius.** One computer (rider 1, race tick 1,524) is lifted at the 10 m edge, comes up
  9.2 m from the ZBoost axis and 1.4 m from the ring, inside the 150 cm reach, and is reset. Whether Tricky resets it
  depends on its rider sphere (rider +1136, built from bones in 0x2361b0), not decoded.
- **The computers at the tube's bottom.** With Tricky's 10 m radius, a computer that circles the bottom outside it
  waits until its path brings it in (rider 1: 6.7 s on its first pass). Tricky's AI may steer for the axis; SSX 3's
  follows the imported AI paths.
- **Tricky's motion state 6** (0x105bc0, control 18) is not mapped; LapBoost's 0.95 for it is not applied.
- The lap texts' frames are from the f2ab0c75 build (the text code is the same on 92fb7ee6; R4 changes the sky).

## 14. R4: the sky's clear colour (round R4, 2026-12-05)

*Compiler version 9. The IR field is IR.md §15; the evidence is TRICKY.md §15. (§13 is round T5C's.)*

### 14.1 The sky member

- `compile.py` `sky_member(ir)`: with `sky.json` `clear_colour`, the world big gets `data/worlds/<world>.sky`, 16
  bytes, little-endian: `"PCTS"`, u32 version 1, u32 flags (1: the clear colour), u8 r, g, b, 0. Without one, no
  member (SSX 3's black).
- `ids()`: the member is hashed into the full (render) id only. The sim id, the `.sdb`, `.ssb` and `.beh` are
  byte-identical to compiler 8's for the same IR [verified: Garibaldi, Alaska, Megaplex].
- The report gets `sky_clear`.

### 14.2 The runtime (pc/tracks/sky.cpp, host only)

- `PcTracksSkyLoad(world, path)`: read once, when the dev selector picks the world (pc/tracks/devtrack.cpp, beside the
  behaviour member). No member: black, logged. A malformed one stops the game (HostFatal), as the behaviour member does.
- **Hook `track_clear_colour`** (include/pc_hook.h, pc/hooks.tsv): in `cGame::render` (src/main/ssxapp.cpp) and
  `cGame_renderVideo` (src/main/game.cpp, a scripted scene's frame, after its black), just before `DrawFrame`. While a
  track holds location 22 (`PcTracksActive`), it calls `GrMan->SetScreenClearColour(rgb / 255)`. The host's
  `DrawFrame` reads the colour then (x 255, alpha 0x80, as the PS2's clear and Tricky's 0x1e4350). Load screens and
  `cGame::loseFocus` set black again, as Tricky's module does on leaving.
- SSX (2000)'s courses use the same member and hook since OG importer 27 (OG.md 36): their own colours, from
  SLUS_200.95's course records.
- Render only: no game state, so lockstep, prediction and re-simulation are unaffected. On the PS2 build the hook is
  `((void)0)` (tools/elf_check.sh byte-identical). Retail locations and the classic route: no track holds location
  22; the frame stays black.

### 14.3 Checks [verified: scratch runs, build f2ab0c75 + R4]

- Garibaldi, Alaska, Megaplex races (autopilot, lockstep): tick logs identical to before; above the band the frame is
  the world's colour instead of black; with the sky lit at 255 the band meets it within 2-6 levels (Garibaldi's band
  top 50, 112, 189 against 52, 115, 195; texture filtering) instead of half as bright.
- Retail: Snow Jam on the classic route, the unpatched f2ab0c75 build against R4's: 9 frames byte-identical, the
  common 1,875 tick lines identical.
- Gates: classic -O2 / -O0 identical (3,000 race ticks); trap_check 0 (both); cc_check 0 fatal (win32 -O2);
  override_check 0 findings (44 hooks); odr_check 0 outside the baselines; determinism audit 0 (linux, win32);
  tools/elf_check.sh byte-identical (asm-only checksum and the hybrid build).

### 14.4 The Track Packs path (2026-12-06, fork f389ba47)

- The user's Garibaldi from the Track Packs menu showed SSX 3's black above the band: `PcTracksSkyLoad` was called
  only by the dev selector (devtrack.cpp), and `PcPacksStart` (pc/tracks/packs.cpp) loaded the race member alone,
  so the hook had no colour to set. `PcPacksStart` now loads the sky member too. Lesson for every round: a per-world
  member loads on both paths, and gates start at least one course from the Track Packs menu (the user's path), not
  only through SSX3_DEV_TRACK.

## 15. R2A2B: world scripts from the IR (round R2A2B, 2026-12-05)

*Compiler version 12; IR 1.7 (IR.md §18); the importer's side TRICKY.md §18; the script format WSCRIPT.md.*

### 15.1 The type-16 file (`world_scripts`)

- The collide tables, handles and splines are encoded as before; with a scripts chunk the file is decoded into
  wscript.py's `WFile` and `asm_file` adds the rows, the per-instance bindings (`bind-instance`, as retail's records
  that share a model but not a binding) and the script texts, in retail order (WSCRIPT.md §1). Without one, the file is
  byte-identical to compiler 11's.
- **Handles.** Each IR instance has its drawn compiled instance D(n) and the one carrying its record H(n) (its collision
  carrier, §10.1, when it has one). Focus scripts are bound to D(n), collide scripts to H(n). A call's `InstId` names
  D(target), except a `MakeDebounce` on a collide script's own instance, which goes to H(n) (the instance the hits
  test). When that handle is the bound one the field is left out (SSX 3's -1, the current instance), else section |
  index << 8. A call on an instance the world leaves out (another mode's) is dropped (`dropped_calls`). Equal texts
  and equal rows are shared. The report gets `scripts` (scripts, rows, bound, dropped_calls).
- **Ids** are resolved after the instance order, so the type-16 block is in the sim id (§ids: every non-image block).

### 15.2 Triggers, hidden instances, flip tables

- A trigger record (`"trigger": true`) becomes retail's box trigger: method 2, init 0x200000, no collide model, one
  surface (0, 0, 0xFFFF0002) (`objmap.record_from_ir`, `TRIGGER_SURFACE`). A hidden instance keeps its model, but its
  record is left out of the drawn set (no 0x10000 bit): SSX 3 tests the box against the model's mesh-node boxes. From
  compiler 32 a hidden instance's none record has no drawn bit either (§32).
- A material with `flip` gets +0x10 = 0 and a table after its 0x14-byte record: the count, then one int per frame
  whose low half is the texture id (cChunkResolve::resolveMaterial points +0x10 at it; cTexFlipModifier reads it).

### 15.3 Animated instances carry their own collision

- SSX 3 tests collide part k against the k-th model node with a mesh, in that node's animated space
  (intersect_instanceIntersect, getInstAnimMats), so collision follows an animation only when the drawn instance
  carries the record. An instance that a script animates gets no carrier twin when its mesh nodes pair one to one
  with its collide meshes (or sphere trees) and each node's box holds its part's box (a tree's root sphere centre),
  5 cm of slack (`own_collision`; the report's count). Race worlds: Megaplex 45 (pillars, doors, flippers, bumpers),
  Aloha 13, Elysium 4.
  Otherwise the twin stays (static collision) and is counted.

### 15.4 The runtime: Megaplex [verified: probe build, scratch only]

- With R2A1's probe (`SSX3_WSCRIPT_LOG`, a per-instance AnimObject log), the human's first button hit (race tick
  1,813) runs its collide script: the trigger's 3 s Debounce, the face's TexFlip and signal 301, its 0.5 s Debounce,
  then the 4 pillars' AnimObject with `Signal` 100 delays 0.2 / 0.4 / 0.6 / 0.8 s. The 4th pillar waits 48 ticks,
  plays 0 -> 10 s (sink in 0.68 s, hold, rise) and holds its last frame. The 113 chute rings' focus script scrolls v
  by 0.1 a tick. Frames: review/r2a2b/m1_*.png (the pillars up, sunk, the rider over a sunk pillar; the rings).
- Elysium: `Mdl_Trigger_iristrigger`'s hit opens `Mdl_Elys_Door_5000` (1.33 s, held open): elysium_door_*.png.
- Over a passive race 965 script runs, 172 of them collide chains (AI riders hit buttons too).

### 15.5 Doors: the `anim` toggle (pc/tracks/race.cpp)

- A Tricky door whose hit chain is now a script keeps its T5A toggle with the action `anim` and no trigger boxes (the
  importer's `behaviours.build(..., scripted)`): the hide / no-collision actions are gone; the door's reset volumes are
  off while its active node is an AnimObject / AnimDelta / AnimCombo that has not completed (`Animating`; SSX 3's own
  nodes, in the rollback set). The compiler writes action bit 4 (`BEH_ANIM`) for the drawn instance only. The .beh
  layout is unchanged (version 4); a build without the bit reads 4 as no action (always open).
- The rule holds for the data: every door with reset volumes ends its animation at rest (TRICKY.md §18.5).

### 15.6 Gates [verified] (fork 738e30a8 + R2A2B; Linux -O2 lockstep unless noted; Quick Play race, 1 human + 5 AI)

| Gate | Result |
|---|---|
| Autopilot race, all 11 worlds | the human finishes on all 11. Megaplex (19,396, P4), Aloha (9,655) and Elysium (21,540) change (the scripts move things); the other 8 tick logs equal T5C's |
| Passive race (the AI gate) | all 6 finish on 10 worlds: Megaplex 22,883 (T5C 25,420), Aloha 11,171 (11,884), Elysium 30,484 (32,097); the other 7 equal T5C's. Untracked: 3 of 6, as T5C; in the autopilot race its stalls are T5C's (computer 5: 12.5 s from race tick 4,701) |
| Windows -O2 = Linux | Megaplex (19,400 lines), Elysium (21,544): tick logs identical |
| Sync test (K=8, WRONG=2), Megaplex passive | 0 failures; the tick log equals the plain passive run through the race. On the probe build the scripts ran 8,275 times (1,610 collide chains) against 965 (172) without rollback: triggers fire inside re-simulated windows, same ticks |
| Online loopback, Megaplex (server + user + bot, 9 min) | 876 hashes each client, 0 bad; 2 finishes |
| Garibaldi regression | the grind warp, the free ride (fence at 328) and the rock: output identical to T5C's |
| Retail | classic_check identical at -O2 and -O0 (3,000 race ticks); `tools/elf_check.sh`: checksum OK, the hybrid byte-identical; `wscript.py check`: retail's 44 files round trip (4,000 scripts); every compiled world's file round trips |
| Checks | trap_check 0 / 0; cc_check 0 fatal; override_check 0 findings (44 hooks, none added); odr_check 0 outside the baseline; the determinism audit OK on both |
| Cost (Megaplex, Linux -O2, `SSX3_PERF_LOG=5`, race ticks 0-12,000, 2 runs each) | frame 0.30 -> 0.31 ms, CPU 0.13 -> 0.16 ms a picture (focus scripts, modifiers, the anim nodes) |

### 15.7 Open

- Frames of the button face's flip, the pinball / iris doors and the gems' spin were not captured close up (the
  autopilot's camera); the probe log shows their nodes running.
- `MakeDebounce` on a hidden trigger out of focus: SSX 3 deletes the node (cDebounceNode::loseFocus), so an AI far
  from the camera can re-run a chain within 3 s (TRICKY.md §18.5).
- The crowd (CrowdBox, TRICKY.md §18.5), Flags, Movie billboards, MeshAnim breakables, sounds and particles: R2b / R2c.

## 16. R3: Tricky's per-mode objects (round R3, 2026-12-05)

*Compiler version 13; IR 1.8 (IR.md §19); importer 13 (TRICKY.md §19); the evidence and the user's decisions
RECON_MODES.md (private notes) §9-§11. Tricky's trick-multiplier gems and yellow metal ramps are Showoff only: `_R` and `_F` leave
them out, `_S` keeps them.*

### 16.1 What changed

- **Patches by mode.** `plan()` keeps a patch when its modes (`ir.patch_modes`: an IR 1.7 patch serves every mode)
  share a bit with the world's. The kept patches are numbered densely, as every RID is (§2); the per-patch arrays
  (normals, lightmap pages) follow the IR index. When a patch is left out the report carries `patches_ir` (compiled
  patch -> IR patch) and the compile prints `patches left out by mode: N (of M mode-masked)`. SSX 3's world scripts
  cannot hide a patch (RECON_MODES.md (private notes) §8), hence a world per mode, as for the instances (§7.6).
- **Instances and rails:** no compiler change. The importer now gives the gem tail `modes` 4 and rails their modes by
  rule A (TRICKY.md §19.2); the compiler's mode filter (§7.6) leaves them out.
- **World scripts:** as §15.2: a binding to a left-out instance is dropped, and a script left with no binding and no
  call. The 36 compiled script files (every world and mode) decode and re-encode with `wscript.py`, 0 references to a
  missing instance or script.

### 16.2 Per world [verified: compile + a count against RECON_MODES.md (private notes) §5 / §7]

What each world leaves out (IR instances; the PBD-level counts equal RECON_MODES.md (private notes) §7, the patches §5).
`_S` leaves out the Race-only boosts; its BIGs are byte-identical to round R2A2B's on all 11 courses.

| World | Instances out _R / _S / _F | Patches out _R, _F | Rails out _R, _F | Script bindings _R / _S / _F |
|---|---|---|---|---|
| Alaska | 352 / 9 / 361 | 4 | 41 | 98 / 168 / 89 |
| Aloha | 177 / 4 / 181 | 8 | 50 | 163 / 195 / 159 |
| Elysium | 328 / 68 / 396 | 64 | 70 (6 in _S) | 115 / 190 / 111 |
| Garibaldi | 319 / 5 / 324 | 60 | 66 | 160 / 234 / 155 |
| Megaplex | 38 / 4 / 42 | 0 | 0 | 239 / 273 / 235 |
| Merqury | 404 / 12 / 416 | 4 | 76 | 284 / 347 / 272 |
| Mesa | 330 / 6 / 336 | 4 | 45 | 84 / 140 / 78 |
| Pipedream | 62 / 0 / 63 | 0 | 0 | 10 / 72 / 10 |
| Snowdream | 286 / 15 / 290 | 138 | 98 | 86 / 123 / 82 |
| Trick Tutorial, Untracked | 0 | 0 | 0 | 8, 3 (every mode) |

### 16.3 Gates [verified] (fork 9c3c139a + R3; Linux -O2 lockstep unless noted; Quick Play race, 1 human + 5 AI)

| Gate | Result |
|---|---|
| Autopilot race `_R`, all 11 worlds | the human finishes on 10 with the usual seed: Alaska P1 19,693, Aloha P5 10,169, Elysium P1 19,998, Garibaldi P1 14,622, Megaplex P4 19,396, Mesa P5 14,196, Pipedream P5 5,233, Snowdream P1 9,615 (R2A2B's human stalled 4.7 s on bit-31 patches 806-809 there), Trick P3 987, Untracked P1 15,514. Megaplex, Pipedream, Trick and Untracked tick logs equal R2A2B's |
| Merqury `_R` | seed 1: the human is deflected at the glass ramp / highway seam into the walled pit at (62.3-62.9k, 248.7-249.3k, -193.7k) and circles, 700 m out (the 5 AI finish). Seeds 2 and 3: the human finishes (P1 18,625; P6 23,516). The pit predates R3: the geometry there is unchanged, and R2A2B's passive run put AI 5 in it for 952 ticks; the runs part at tick 1,076, where R2A2B's AI hit the (now Showoff-only) `Gem_RailSupport` |
| Passive race (the AI gate) | the 5 AI finish on 10 worlds; all 6 on 9: Alaska 29,103 (R2A2B 25,373), Aloha 11,054 (11,171), Elysium 34,776 (30,484), Garibaldi 17,384 (18,764), Megaplex 22,883 (=), Merqury 68,936 (27,102: the input-less human in the pit above), Mesa 18,885 (20,979), Pipedream 5,745 (=), Trick 1,046 (=). Snowdream: the 5 AI by 12,073; the input-less human circles 533 m out (R2A2B's spent 843 ticks at the same spot). Untracked: 3 of 6 at 16,438, as before |
| Windows -O2 = Linux | Garibaldi `_R` autopilot: 14,626 tick lines identical |
| Sync test (K=8, WRONG=2), Garibaldi `_R` passive | 0 failures; the tick log equals the plain passive run through the race |
| Garibaldi regression | the grind warp, the free ride (fence at 328) and the rock: output identical to R2A2B's |
| Retail | classic_check identical at -O2 and -O0 (3,000 race ticks); `tools/elf_check.sh`: checksum OK, the hybrid byte-identical; `wscript.py check`: retail's 44 files round trip |
| Checks | trap_check 0 / 0; cc_check 0 fatal; override_check 0 findings; odr_check 0 outside the baseline; the determinism audit OK on both |
| Frames | `review/r3/`: Garibaldi `_R` against a race world with the Showoff objects (`--modes freestyle` under the `_R` name, scratch) at 0:31 (a bit-31 ramp, a multiplier), 0:44 and 2:35 (a bit-31 ramp with a snowflake); Megaplex 2:56 (the multipliers gone in `_R`, the frames otherwise equal); Snowdream `_S`'s gem line at 0:07 |

### 16.4 Open

- Merqury's pit (above) and Snowdream's passive human: course spots an input-less or autopilot rider can circle in;
  not R3's (the geometry is unchanged), worth a look in a geometry round.
- No PCSX2 frame of a bit-31 ramp in Race against Showoff (RECON_MODES.md (private notes) §10); the port's frames are in
  `review/r3/`.
- Picking a gem up and its multiplier (RECON_MODES.md (private notes) §3.4) is the pick-up round's (T5); the gems spin (§15).

## 17. R2B: Tricky's hit effects (round R2B, 2026-12-05)

*Compiler version 14; IR 1.9 (IR.md §20); importer 14 (TRICKY.md §20); behaviour member version 5; pc/tracks/hits.cpp
with three host-only hooks. Megaplex's glass panes crack and break by Tricky's rule; the shatter twins fly; Pipedream's
24 targets count to their stands' Counter.*

### 17.1 What changed in the compiler

- **Hit meshes** (`hits`): `objmap.record_from_ir` writes every surface word as `TRIGGER_SURFACE` (0xFFFF0002, flag 2:
  the collide script runs) for `"script"` and `CONTACT_SURFACE` (0xFFFF0000, flag 0) for `"behaviour"`. Flag 0 still
  lists the hit in cRider::objectIntersect (pc/tracks reads it); no wall bit (no rebound), type -1 (no ride surface,
  the ground probe skips it). An imported hit mesh is carried as any mesh record (§10).
- **Expire bindings** go to the drawn instance (`drawn_of`), as focus ones: a Counter's node sits there, and
  pc/tracks runs a Cracked pane's expire on its drawn instance. Rows are keyed by (focus, collide, expire).
- **`MakeDead` names both** the target's drawn instance and its collision carrier when they differ, and the carrier
  alone for an undrawn solid (Megaplex's glass surface): Tricky's DeadNode clears the object's collision with its
  drawing, and SSX 3's cDeadNode does the same per instance (flags 0x20 / 0x40 and bit 1 cleared).
- **The behaviour member, version 5:** the header gains a 12th word, the count of Cracked panes, and the member ends
  with one 16-byte entry each: u32 the drawn instance's handle, u32 the handle that takes its hits (its carrier), u32
  its cover's carrier (0xFFFFFFFF none), f32 the strength (km/h). pc/tracks/race.cpp reads 1-5.

### 17.2 The runtime (pc/tracks/hits.cpp) [verified: Linux lockstep runs]

SSX 3 has no node with a strength; that, and nothing else, lives in pc/tracks. The crack look and the break are the
world's own SSX 3 scripts, bound to the pane by the compiler.
- **The contacts.** Hook `track_object_hits` (cRider::objectIntersect, after the static-object test) keeps each hit
  on a pane's carrier (the game itself keeps one hit, walls first), built as cRider::checkObjectCollisions builds its
  tCollideInfo (the normal flattened against the ground normal on the ground). Hook `track_rider_touchdown`
  (cAirMotion::resolve, a touchdown) keeps a landing on a pane's **cover**, the solid glass 20 cm above it: SSX 3's
  sphere test stays above the ground and never reaches the pane (logged: no object hit at all while a rider rides over
  a pane), where Tricky's rider sphere reaches it when a jump lands. The touchdown contact is the air one (no
  flattening, as Tricky's off the ground): the cover's normal (parallel to the pane's), the closing speed into it.
  Riding along the glass costs nothing, in Tricky too: on the ground the flattened normal is about 0.
- **The rule** (TRICKY.md §20.2), at hook `track_rider_collide` (cRider::updateSplit10, before the game's own collide
  dispatch, rider by rider): the first contact always counts and runs the pane's collide script (`MakeObject` +
  `AddTexFlip` StartId 1, Speed 0: the cracked frame) through cWScriptMan::doOnCollideScript, as SSX 3 would for a
  hit it passed on; a contact outside the 30-tick cooldown takes |Direct . Reflect| x Vel x 0.036 off the strength
  and restarts the cooldown; at <= 0 cWScriptMan::doOnExpireScript runs the pane's expire script: `MakeDead` on the
  pane, its carrier and its cover's carrier, `MakeMeshAnim` on its junk twin. Tricky breaks on the next update
  (0x1455a0); the port in the same tick.
- **Determinism and rollback.** The strength, the cooldown and the cracked / broken bits are kept per AI tick in a
  256-entry ring (race.cpp's LapBoost pattern): tick t's entry starts from tick t - 1's, so a re-simulated tick starts
  from what the tick before it had; the hooks read only the simulation (positions, velocities, the game's own tests);
  the scripts' nodes are game memory. A rollback deeper than the ring is fatal. Log: `SSX3_TRACK_HIT_LOG=1` prints each
  contact (|dir . n|, the closing speed, the loss, the strength before and after) and each break; a summary line when
  the world is left.

### 17.3 The checks (the round's patch on forks 36c2cf94, 2f57eb74 and 7138c96b; scratch, Linux lockstep unless named)

| Gate | Result |
|---|---|
| Megaplex glass | `_R` autopilot, seed 1, `SSX3_TRACK_HIT_LOG=1`: the human lands on pane 19 (3.40 km/h, 5 -> 1.60: cracked); AI 4 lands on pane 6 at 30 m/s (98.74 km/h: broken), AI 2 breaks pane 19 (2.72 km/h, 1.60 -> -1.12), AI 4 panes 7 and 8 (101.3, 105.8 km/h). AI 5 later drops through pane 6's plane (its hole). Frames: review/r2b/ (pane 19 before and after the human's landing, 1:41) |
| Pipedream's Counter | open (TRICKY.md §20.6): no hit reaches the floor-flush targets; the Counter stays at 24 (scratch diagnostic) |
| Autopilot race `_R`, all 11 worlds | the human finishes on 10 with seed 1: Alaska P1 19,693, Aloha P5 10,579 (R3 10,169: its pylons, fans and covers now break), Elysium P1 19,998, Garibaldi P1 14,622, Megaplex P3 19,369 (R3 P4 19,396: the glass), Mesa P5 14,196, Pipedream P5 5,233, Snowdream P1 9,615, Trick P3 987, Untracked P1 15,514. Merqury seed 1: the known pit (62.9k, 249.0k, -193.6k), the 5 AI finish; seeds 2 and 3: P1 18,625 and P6 23,516 (as R3) |
| Passive race (the AI gate) | all 6 finish on 9 worlds: Alaska 29,103, Aloha 13,739 (the 5 AI by 10,144; R3 10,730), Elysium 34,776, Garibaldi 17,384, Megaplex 22,883 (2 panes broken), Merqury 68,936, Mesa 18,885, Pipedream 5,745, Trick 1,046; Untracked 3 of 6 (known); Snowdream: the 5 AI by 12,073 (= R3), the input-less human circles (known) |
| Sync test (K=8, WRONG=2), Megaplex `_R` passive | 0 failures (5,000 ticks re-simulated per 600 frames, through the race); panes 19 and 12 break inside re-simulated windows; the tick log equals the plain passive run (26,579 lines) |
| Online loopback, Megaplex `_R` (Windows -O2, fork 7138c96b) | server + user + bot at 65 ms: 980 hashes checked on each client, 0 bad; the server and both clients break panes 9 (AI tick 6,460) and 19 (13,419) alike |
| Windows -O2 = Linux | Megaplex `_R` autopilot: 20,091 tick lines identical, the same 4 breaks. The three bases give the same Megaplex tick log (23,360 lines) |
| Garibaldi regression | the grind warp, the free ride (fence at 328) and the rock: output identical to R3's |
| Retail | classic_check identical at -O2 and -O0 (3,000 race ticks); `tools/elf_check.sh`: checksum OK, the hybrid byte-identical; `wscript.py check`: retail's 44 files and the 33 compiled worlds round trip |
| Checks | trap_check 0 / 0; cc_check 0 fatal; override_check 0 findings (59 hooks); odr_check 0 outside the baseline; the determinism audit OK on both |

### 17.4 Open

- Pipedream's targets (TRICKY.md §20.6): a floor contact for hit-only objects under the riding surface, and why a
  drawn box trigger raised into the sphere test reported nothing.
- Tricky's rider sphere (rider +1136) is not read: the port takes only landings on a pane's cover as its contacts. A
  pane hit from the side or from below (no cover between) still goes through the object test.
- Merqury `_S` compiles with 65 pool blocks (above 64 of the host's 96: a warning): the shatter twins add instances.
- A restart: SSX 3's own handling of dead instances applies (the ring starts whole at AI tick 0) [not run].

## 18. T5F: Showoff's race and the gems (round T5F, 2026-12-05)

*Compiler version 15; IR 1.10 (IR.md §21); importer 15 (FREESTYLE.md); behaviour member version 6.*

- **The freestyle world's view** (`mode_view`): a world compiled for `freestyle` alone, from an IR with
  `race_freestyle`, takes that chunk's paths, AI paths, reset volumes and lanes (its six lanes replace the IR's lane
  starts; the IR's other starts are kept on lane 0's SOP paths: Alaska's free-ride start names AIP path 99,
  which the SOP does not have), its lap marker as the lap gate's, and its clock. Any other world (and any
  IR without the chunk) compiles as before: `_R` and `_F` change only in the behaviour member's version and header.
- **Checkpoints on a lap course** repeat once a pass, a lap length apart: the distance left the runtime measures
  counts the laps still to ride (pc/tracks `track_path_dist`), and Tricky's gate is a race-line event, met on every
  pass. Megaplex: 4 passes x 1 gate = 4 checkpoints; more than 6 (SSX 3's CheckpointList) is an error.
- **The behaviour member, version 6:** the header gains two words (13 in all): the count of pickups and Showoff's
  clock (1/100 s, 0 none). The member ends with one 60-byte entry per pickup: the box (12 words, as a reset volume's),
  u32 the drawn instance's handle, f32 the multiplier, u32 flags (1: the hit makes it dead). A pickup whose instance
  is not in the world (the gems are in the Showoff tail of the LTG: `_S` only) is left out.

## 19. R2C / R2C2: the sound members (compiler 16, 2026-12-05)

`tools/tracks/sndmember.py`, written when the IR has a sounds chunk (IR.md 22):
- `data/worlds/<w>.bnk`: the IR's `sounds.bin` as it is, an EA BNKl version 5 bank (SSX 3's own format, SNDbankadd),
  the course bank's patches the world plays, Tricky's numbering kept. Not a type-20 world resource (one must fit a
  128 KB pool block): pc/tracks/sounds.cpp attaches it to bank slot 8 while the world is played.
- `data/worlds/<w>.snd` (little-endian): `PCTS`, u32 version 1, u32 the hit count; f32 the script sounds' 3D radius
  (m), u32 their play-history frames, f32 the hit sounds' camera range (m), u32 their history frames; s32 speeds[4]
  (cm/s) and s32 volumes[4] (0-127) of the hit volume curve; then per hit u32 the compiled instance handle (index << 8
  | section) and u32 the bank patch, sorted by handle (every handle of the IR instance: its drawn instance and its
  collision carrier).
- Script sounds compile as SSX 3 `PlayAudio` calls (WSCRIPT.md 10). Sizes: 87-363 KB per course (TRICKY.md 22.4).

## 20. R2D: the crowds and the ambient sounds (compiler 17, 2026-12-06)

- `data/worlds/<world>.snd` **version 2** (sndmember.py): after version 1's header, u32 the emitter count, f32 the
  fade (s), f32 the gain -> volume scale, u32 the slots; after the hits, 52 bytes per emitter: u32 the drawn
  instance's handle, u8 type / bank (0 course, 1 crowd, 2 swap) / swap index / class, u32 patch, u32 Tricky's id,
  f32[3] offset, radii, axis. pc/tracks refuses version 1 (recompile).
- `<world>.cbk`: the crowd bank (BNKl v5), attached to bank slot 9. `<world>.swp`: "PCSW", u32 version 1, u32 count,
  per bank u32 offset, u32 size, char[32] name, then the banks; one at a time on slot 27.
- `<world>.crw` ("PCTC", version 1; sndmember.py crowd_member): u32 count, period, f32 range, offset, mask, s32
  pause[7], s16 the 16 images' compiled texture ids, u8 frames[4][16]; then per handle of each crowd instance u32
  the handle, u16 rows, u16 columns. The world's materials carry the binding (no runtime texture lookup by name).
- Sizes: the crowd images add 16 texture ids and ~280 KB to a crowd course's ARA1 page (Merqury's Showoff world kept
  its pre-existing 65-block warning).

## 21. T5F4: Showoff's medals in the behaviour member (compiler 18, 2026-12-06)

*Compiler version 18; IR 1.13 (IR.md §24); importer 18 (FREESTYLE.md 8); behaviour member version 7.*

- **The behaviour member, version 7:** the header gains three words (16 in all, 68 bytes): Showoff's medals' least
  scores, gold, silver and bronze (points; 0 0 0 none). `mode_view` takes them from `race_freestyle`'s
  `rules.medals` for the freestyle world; every other world writes 0 0 0. Every world's member changes only in its
  version and header (the `_R` / `_F` worlds included); the runtime (pc/tracks/race.cpp) reads versions 1-7 and
  checks gold >= silver >= bronze > 0 when gold is set. `PcTracksShowoffMedals` hands them to pc/tracks/freestyle.cpp.

## 22. R2E: the forces' test (compiler 19, 2026-12-06)

- `data/worlds/<world>.beh` **version 8** (BEH_VERSION; 7 is T5F4's): a force record grows from 128 to 160
  bytes: after the extra words, f32[6] the world box (min, max), u32 the test (0 the rider's position in the box: an
  IR before 1.14; 1 sphere vs box; 2 sphere vs mesh; 3 the world boxes alone) and u32 its triangle count. A mesh
  force's triangles follow the volumes' in the triangle block; the header's triangle count covers both.
- pc/tracks/race.cpp reads versions 1 to 8 (a force before version 8 keeps the position test) and refuses a member
  whose force triangles don't add up (the count is non-zero exactly for test 2, and the forces' and the volumes'
  triangles fill the block).
- Sizes: Megaplex's 14 mesh forces add 316 triangles (11 KB) to the block; the other courses only grow their force
  records (Alaska 7, Megaplex 42, Merqury 18 forces, 32 bytes each).

## 23. R2F: the particle member (compiler 20, 2026-12-06)

- **`data/worlds/<world>.ptc`** (tools/tracks/ptcmember.py; written when the IR has a particles chunk) is
  little-endian and laid out as follows:
  - **Header:** "PCTP", u32 version 1, then u32 counts of images, emitters, fires and rows, then u32 the script mark
    (0x40000000).
  - **Images, 20 bytes each:** char[8] name, u16 width, u16 height, u32 offset, u32 size.
  - **Emitters, 0xD8 bytes each:** SSX 3's `tParticleData`. The IR's 0xCC bytes, then SizeFinal = Size and an empty
    flipbook. TextureId is the member's image and BlendMode the host's GS alpha mode (add 7, alpha 5, darken 6, ...).
  - **Fires, 76 bytes each:** u16 emitter, u16 delay in 60 Hz frames, u32 the target's compiled handle (0xFFFFFFFF
    means the firing instance), u32 has-matrix, f32[16] the matrix.
  - **Rows, 8 bytes each, sorted by handle:** u32 handle, u16 event (0 start, 1 pickup, 2 hit), u16 fire. Every
    compiled handle of an IR instance gets its own row.
  - **Pixels:** RGBA8 with PS2 alpha.
- **The scripts.** A chain's emitter records become `PlayAudio` calls with SoundId = 0x40000000 | the fire
  (wscript op 37 pushes it as a 32-bit int). pc/tracks/sounds.cpp hands them to pc/tracks/particles.cpp before
  any sound handling.
- **Render only.** The member is not part of the simulation id. pc/tracks/particles.cpp stops the game (HostFatal)
  on a malformed member and does nothing for a world without one.
- **Sizes:** 16 KB (Tricky) to 93 KB (Snowdream, 5 images). The images are most of it: 16 KB per 64 x 64 image.
  Alaska 62, Aloha 76, Elysium 58, Garibaldi 58, Megaplex 56, Merqury 58, Mesa 59, Pipedream 22 and Untracked 17 KB.

## 24. R4: Tricky's AI path rules in the rules word, the paths' weights (compiler 25, rounds R4 / R4B, 2026-12-06)

*Compiler version 25; IR 1.20 (IR.md §27); importer 25 (TRICKY.md §27); behaviour member version unchanged (the rules
word, version 3 on, gains two bits).*

- **The rules word:** bit 2 `BEH_RULE_RESET_AHEAD` when the manifest's `rider_rules.reset_in_place` is false, bit 4
  `BEH_RULE_PATH_WEIGHTS` when `rider_rules.path_scoring` is false (bit 1 stays `NO_TAKEOFF_DAMPING`). The runtime
  (pc/tracks/race.cpp) accepts bits 1, 2 and 4 (`PcTracksResetAhead`, `PcTracksPathWeights`); any other bit is fatal,
  as before. An older member (no new bits) runs SSX 3's rules.
- **The AI paths' weights:** with `path_scoring` false, each AI path's attributes word carries the source's weight
  (0-100) in bits 16-23 (`paths.AI_ATTR_WEIGHT_SHIFT`); SSX 3's code reads bits 0-9 only (cComputer::scorePath), and
  pc/tracks/aipath.cpp reads the weight. Without the rule the word is as before.
- **The hooks (pc/tracks/aipath.cpp):** `track_reset_begin` (cResetControl::gainFocus: the reset's lead, the rider's
  speed x 0.8003 s, kept per AI tick so a rollback re-simulates it), `track_reset_path` (cRider::switchToResetPath,
  handled: Tricky's reset path and point) and `track_path_switch` (cRider::checkAIPathSwitch, handled: Tricky's
  switch). Each returns 0 (SSX 3's code runs) unless the picked world's rules word has its bit; classic and SSX 3's own
  courses never set it.
- Importer 25 holds both rules true (round R4B, TRICKY.md §27.6): every Tricky world's rules word and paths are as
  before; its type-14 member changes by the jump words alone (Tricky's km/h decode). A world whose IR sets either rule
  false gets the bits and the weights as above.

## 25. R2G: the pickups' test (compiler 22, 2026-12-06)

- `data/worlds/<world>.beh` **version 11** (BEH_VERSION; 9 and 10 are round R4's): a pickup record grows from 60 to
  88 bytes. After the flags come f32[6] the world box (min, max) and u32 the test (BEH_TESTS: 0 the rider's position
  in the box, an IR before 1.17; 1 the sphere against the box).
- pc/tracks/race.cpp reads versions 1 to 11: a pickup before version 11 keeps the position test, and a test other
  than 0 or 1 is refused.
- Sizes: 28 bytes more per gem (Garibaldi 79, Snowdream 43, Megaplex 38, Pipedream 62 in their `_S` worlds).

## 26. R2H: the screens member, .ptc version 2 (compiler 24, 2026-12-06)

- **`data/worlds/<world>.scn`** (tools/tracks/ptcmember.py `screens_member`; written when the IR has a screens chunk
  with a compiled handle), little-endian:
  - **Header, 28 bytes:** "PCTV", u32 version 1, u32 counts of flags, screens and video frames, u32 the frame period
    (60 / rate = 4), u32 loop.
  - **Flags, 416 bytes each, sorted by handle:** u32 handle, i32 the still end, i32 the lifetime (60 Hz frames),
    u32 random bits (1: the rate, 2: the amplitude), f32 rate, f32 amplitude, f32 draw x, u8[4] RGBA (0x80 = 1.0),
    f32[16] the draw matrix, f32 rows[2][8][3], f32 uvs[2][8][2].
  - **Screens, 4 bytes each, sorted:** u32 handle.
  - **Frames:** 128 x 64 u16 each (5551).
- An instance outside the world's modes has no handle; its flag or screen is left out (Elysium's 2 flags and Garibaldi's
  billboard that exist in Freestyle only). A world with none left writes no member.
- **`.ptc` version 2:** the header grows to 32 bytes (u32 the box count after the mark); rows may have event 3
  (boost); after the rows, 76 bytes per boost handle: u32 handle, f32 centre[3], axes[3][3], world box[6].
- **Render only.** Neither member is part of the simulation id; the sim ids equal compiler 22's.
- **Sizes:** the video is most of it: 2.1 MB per 128 frames; Megaplex's member 4.18 MB, Garibaldi's 4.33 MB.

## 27. R5: the boosts as pickups, the top-speed rule, .ptc version 3 (compiler 26, 2026-12-06)

- **The behaviour member's version 12:** a pickup's flags word (its 60th byte, after the value) adds 2 (Tricky's speed
  boost, record 17) and 4 (the trick boost, record 18); the value is then the time in s. Neither: the gem's
  multiplier. The rules word adds 8 (`powerup_keeps_top_speed` false: hook track_powerup_speed). The record sizes are
  version 11's (88 bytes a pickup). pc/tracks/race.cpp refuses unknown flags, both effects at once, a value not > 0,
  and rule 8 in a member before version 12.
- **`.ptc` version 3:** version 2 without the boxes (the header's last word is 0); rows have event 0 start, 1 pickup
  or 2 hit. A boost's rows are pickup rows. An IR 1.19 / 1.20 `boost` row stops the compiler (reimport).
- **The pickups per world** (the `_R` and `_F` worlds; the gems are in `_S` and `_F`): Alaska 9 boosts, Aloha 4,
  Elysium 3, Garibaldi 5, Megaplex 4, Merqury 12, Mesa 6, Snowdream 4.
- **Sim ids** change on the 8 worlds with boosts (the member is simulation data) and on every Tricky world (the rules
  word's 8).

## 28. R4C: Tricky's catch-up in the behaviour member (compiler 27, behaviour member 13, 2026-12-06)

*Compiler version 27; IR 1.22 (IR.md §31); importer 27 (TRICKY.md §29); behaviour member version 13 (on round R5's
12).*

- **The rules word:** bit 16 `BEH_RULE_CATCHUP` when the manifest has `catch_up` (bit 8 is R5's). The runtime accepts
  bits 1, 2, 4, 8 and 16 (`PcTracksCatchup`); any other bit, or bit 16 in a member before 13, is fatal.
- **Version 13's header:** after version 7's medals, f32 the catch-up's early distance and f32 its offset (cm; 0 0
  without `catch_up`): `BEH_HEADER` `<4s18I`, 76 bytes. pc/tracks/race.cpp reads versions 1-13 (a member before 13:
  no catch-up values, so a world compiled before this round keeps SSX 3's rubber band).
- **The hook (pc/tracks/catchup.cpp):** `track_warp` (cComputer::getControlCmd, in place of
  `updateTimeWarp(setupWarp())`; nonzero: handled): Tricky's setupWarp and its time-scale step. The rivals and
  thresholds are set every 6th AI tick from `tick_input` (PcTracksTickInput) and kept by tick in a ring of 64 updates
  (384 ticks; deeper rollback is fatal, as the reset leads' ring), so re-simulated ticks read their own. SSX 3's game
  path picks Tricky's mode (world circuit: CIRCUIT_RACE's tables; single event: PRACTICE_RACE's; another event: no
  rival; multiplayer: SSX 3's rule, no warp), SSX 3's race difficulty (0-2) Tricky's. The warp uses +, -, x, / and a
  square root only (no libm): the same on both hosts.

## 29. R4D: Tricky's rail spheres in the behaviour member (compiler 28, behaviour member 14, 2026-12-06)

*Compiler version 28; IR 1.23 (IR.md §32); importer 28 (TRICKY.md §30); behaviour member version 14 (on round R4C's
13).*

- **The rules word:** bit 17 (`BEH_RULE_RAIL_BOARD_SPHERES`, 0x20000) when rider_rules has `rail_body_spheres` false
  (bits 5-16 left free). The runtime accepts bits 1, 2, 4, 8, 16 and 0x20000; any other bit, or 0x20000 in a member
  before 14, is fatal. Version 14 adds no header data: pc/tracks/race.cpp reads versions 1-14.
- **The hook (pc/tracks/race.cpp):** `track_rail_spheres` (cRailslideMotion::resolve, a statement after SSX 3's
  `sphMask = 22` for cRider_checkObjectCollisions, outside an uber grind): with the bit, the rider's sphere mask is 3
  for the object test, as for the terrain test after it. No state: the mask is set and reset inside the step, so
  rollback and the classic gate see nothing new.
- **The reset and path rules stay held:** importer 28's worlds carry reset_in_place / path_scoring true (bits 2 and 4
  clear; TRICKY.md §30.5).

## 30. R2I: no compiler change (2026-12-06)

*Compiler 28, IR 1.23, behaviour member 14 unchanged; importer 29 (TRICKY.md §31).* The `.cbk` member is written as
before from the IR's crowd bank; with importer 29 it holds the cheer patches too (Megaplex, Garibaldi: patches 0-2
and 16-18, 597,552 bytes, the whole bank). pc/tracks/sounds.cpp plays it through SSX 3's crowd system
(cCrowdSys: crowd objects for the crowd emitters, the instances' cheer bank on slot 9; TRICKY.md 31.2).

## 31. T5F6: compiler 31, behaviour member 15, box triggers' surfaces per node (2026-12-06)

*Compiler 31 (29 / 30 left unused), IR 1.24, behaviour member 15, importer 31.*

- **`.beh` 15:** each pickup adds i32 `part` (-1 none), then 12 x f32: the part box (min, max; node frame) and the
  spin box (min, max; world): 140 bytes a pickup. pc/tracks/race.cpp (`SpinWhere`) builds the box from the node's
  live matrix (cInstanceNode::getAnimMat) each tick and tests the rider with it; the spin box is logged and kept for
  the broad phase. A world without the members writes `part` -1 and the old box is used.
- **Box triggers:** intersect_instanceIntersect reads a CR_Box record's surface by the model's **node** index, not by
  mesh count (src/intersect/worldsphtree.cpp: `GetPart(def, i)` for bone i). A trigger record had one surface, so an
  instance whose model is a root plus a mesh (Pipedream's cut-out panes and glass targets: node 1) read past it, found
  a surface type other than -1 and was tested as a ride surface (cOverlapList_terrainIntersect): a solid wall, and
  never a hit in cRider::objectIntersect. The record now has one trigger surface (0, 0, flags 2, type -1) per node of
  the largest model among its instances (`bones`, objmap.record_from_ir). The rider passes through, and SSX 3's own
  flag-2 path (cRider::checkObjectCollisions caches the hit, the collide script runs) breaks the pane.
- **Measured:** in Pipedream the 2 cut-out records and the 24 target records get 2 surfaces each (their models are a
  root and the glass). An A/B with the pane's record removed: the rider passes y 90,700 at x -2,400 as it does with the
  fix; without either it stops 90 cm before the pane (at 40 km/h; FREESTYLE.md 12.2).

## 32. T5F6B: compiler 32, a hidden instance is never drawn (2026-12-06)

*Compiler 32, importer 32; IR 1.24 and behaviour member 15 unchanged.*

- **The bug.** `record_from_ir` ORs the drawn bit (InitFlags bit 16) in for a drawn user, but the none, mesh and
  spheres defaults (`INIT_DEFAULT`) carry it already, so only box triggers came out undrawn. A shatter twin (IR 1.9: a
  hidden instance, a MeshAnim's target) has a none record or none at all: SSX 3's world view drew it from the start.
- **The fix.** A none record that only hidden instances with a model use drops bit 16 (`undrawn`), and a hidden
  instance without a record (its collision carried, or none) takes a second none record without it
  (`hidden_none_handle`). A record with collision keeps its bits: the carrier that tests a hidden hit mesh is as before.
  cMeshAnimNode::render draws its instance whatever m_iFlags holds, so a twin still shows when its node runs.
- **Measured:** undrawn now: Pipedream 26 twins (models 15 and 19), Megaplex 20 twins and the drawn halves of its 7
  carried hit meshes, Merqury 35 and 1, Mesa 39; the other 7 worlds have only box triggers hidden (unchanged). The
  glass flicker ends (FREESTYLE.md 12.6); a cut-out pane still breaks into flying shards (frames).

## 34. R2K: compiler 37, the lens member (2026-12-06)

*Compiler 37 (33 to 36 are other rounds'), importer 37, IR 1.29; the other members unchanged.*

- **`data/worlds/<world>.lfx` 1** (ptcmember.lens_member), from the IR's lens chunk; a world without the chunk has no
  member. All little-endian:
  - the header (44 bytes): "PCTL", the version, the counts of types / sprites / lights, the image's width and height,
    the entries per view, the sample's width and height (u32 each), the depth limit (f32);
  - a type (12 bytes): the flag (u32), the radius and the pull (f32);
  - a sprite (24 bytes): u, v, w, h in texels (u16; a quarter of the image), alpha, base, gain (f32), turn (u32);
  - a light (28 bytes): the type's flag (u32), the position (3 f32), the colour normalised (3 f32; zero stays zero);
  - then the image, RGBA8, w x h x 4 bytes.
- pc/tracks/lens.cpp reads it (PcTracksLensLoad, from PcTracksSoundsLoad) and stops the game on a malformed one
  (HostFatal: recompile the track).

## 35. T5F9 / T5F10: compiler 38, reported hits, the expire script, the carriers' nodes (2026-12-06)

*Importer 38, IR 1.30; the behaviour member unchanged. Round T5F9 numbered this compiler 36, importer 36 and IR 1.28;
round T5F10 rebased it onto R2K's 37 / 1.29 (§34), so 36 and 1.28 are not used.*

### 35.1 Hits reported on solid records; the expire binding (T5F9)

- **`report`** (IR 1.30): objmap.record_from_ir ORs REPORT_FLAG (0x2) into each surface word: wall bit | 2 |
  surface << 16. cRider::checkObjectCollisions then caches the contact for the collide dispatch and still stops the
  rider at the wall (TRICKY.md 37.2).
- **The expire binding:** world_scripts binds an expire script to the hit carrier, not the drawn instance, when the
  binding's collide script makes a MakeDebounce on its own instance (that Debounce is on the carrier, §10.1; TRICKY.md
  37.3).
- **Measured, race files:**
  - Elysium: 360 -> 304 bound instances (the 56 panes' expire scripts moved to their carriers).
  - Merqury: 333 -> 332 bound, 60 -> 61 scripts (the globe trigger's expire script is bound now).
  - Mesa: unchanged.
- Alaska, Pipedream and the trick world compile byte-identical (no reporter, no delayed chain).

### 35.2 A carrier's nodes at its drawn model's mesh nodes (T5F10)

- **The fault:** a carrier (§10.1) had one identity node per collide part. The engine tests part k in the frame of
  its model's k-th mesh node (intersect_instanceIntersect), so a carried part sat in the instance's frame. Tricky
  tests it in the frame of the drawn model's k-th mesh node (TRICKY.md 37.5): where that node has a matrix, the
  collision sat away from what is drawn (Aloha's shortcut covers: about 2.6 m).
- **The rule** (objmap.carrier_mats): carrier node k takes the drawn model's k-th mesh node's matrix with its parents'
  composed in (row vectors: node x parent; a chain with one matrix keeps that node's words). A model with one mesh
  node places every part (the importer splits a part only there); other counts keep identity nodes. Carriers are
  keyed by collide model and these matrices; an all-identity set keeps the old carrier, so a world without such
  nodes compiles byte-identical.
- **Measured** (the three modes' files of the 11 worlds):
  - Aloha: the 24 shortcut-cover wedges (3 discs) are placed.
  - Merqury: the 3 stone gargoyles (`Gargoyle_StoneAnim_Break`, 21 sphere-body parts each, up to 6 m from the
    instance) are placed.
  - Megaplex: one pinball bumper (2 parts, 5 cm) is placed.
  - The other 8 worlds are byte-identical. Instances that keep their own record (an animated one whose nodes hold its
    parts: Aloha's fan blades, Megaplex's iris doors and 2 bumpers, Snowdream's snow blowers) already used their
    nodes.
- **validate.py:** the race-chunk check compares the schema as numbers (>= 1.2); its prefix test ("1.2") missed
  1.30.

## 36. T5F11: compiler 39, a box record's surface on every model node (2026-12-06)

*Importer 39, IR 1.30; the behaviour member unchanged (TRICKY.md 39).*

- **The cause:** SSX 3's instance intersect takes a box part's surface by the model node's index
  (intersect_instanceIntersect: Mesh = node i, GetPart(record, i)). The compiler wrote one surface per box record, so
  a hit on node 1 or later read past it: no wall, no flag 2, no collide script. Snowdream's balloons (2 nodes, the
  mesh in node 1) never reported their hits.
- **The fix** (objmap.record_from_ir): a box record with one surface writes it once per model node (`bones`, the
  record's most nodes over its users), as the trigger branch already did.
- **Records reached:** Snowdream 181, 182, 204 (14 balloons), Aloha 47 (40 pylons), Alaska 96 (2 fans, 7 nodes),
  Merqury 257 (a train, 5 nodes) and 367 (4 users). The race files of Alaska, Aloha, Merqury and Snowdream change;
  with importer 39's scripts and twins, every course's but Megaplex's, the trick course's and Untracked's (those are
  byte-identical to compiler 38's).

## 37. T5F12: compiler 40, an animated instance's own record in node order, its box over its poses (2026-12-06)

*Importer 39, IR 1.30 (no schema change: IR.md 40); the behaviour member, pc/, host/ and src/ unchanged (TRICKY.md
40).*

- **The cause:** an animated instance that keeps its own record (own_collision, 15.3: Aloha's kicker and side-to-side
  barriers, Elysium's three kickers, Megaplex's ramps, doors, spinner, flippers and pillars, Merqury's train) is
  tested part by part in its animated nodes' frames. intersect_instanceIntersect pairs collide mesh k with the k-th
  model node that has a mesh, but reads the part's surface, flags, bounce and grip by the node's own index i
  (GetPart(record, i), the hit's Mesh = i; cRider::doObjectCollision's Surfaces[Mesh]; checkObjectCollisions'
  TriFlags). The records list one surface per collide mesh, so a model whose node 0 is a bare transform (the mesh in
  node 1) read past its record: the next record's header as a surface. No ride surface (the ground test skipped the
  ramp: riders rode through it) and stray wall or report bits (the bumps). 36's box fix is the same rule for boxes.
- **The fix (compile.emit_objects, node_record):** such an instance's record is copied once per (record, mesh-node
  layout) with one surface per model node: the collide mesh's on its node, `(0, 0, 0xFFFF0000)` (no flags, no
  surface; never read) on a bare node. Records whose mesh nodes are 0 .. n-1 stay as they are. Made: Aloha 6,
  Elysium 3, Megaplex 9, Merqury 1 (Snowdream's 4 animated instances have their mesh in node 0).
- **The box (objmap.anim_poses, model_bounds(poses), instance_from_ir):** a script-animated instance's box and
  sphere now hold every pose of its model's animation (each 30 fps frame to `anim_time`, the segments' ends
  included; a node's matrix as cMeshAnimFrame::update builds it, IR.md 17). Tricky's PBD instance box is that union
  (Aloha's kicker: max z 30364 raised, 30308 at rest), and SSX 3's ground test (cOverlapList::terrainIntersect, flag
  0x20) tests an own-collision instance against the stored box first: the raised kicker's lip was outside it.
- **Summary line:** `compile: own collision: N animated instances, M records in node order; K animated models'
  boxes hold their poses` (when N > 0).
- **Race files that change:** Alaska, Aloha, Elysium, Megaplex, Merqury, Mesa, Snowdream and Untracked (every mode),
  Garibaldi and Pipedream Slopestyle (their animated gems' boxes); the trick course and the other modes keep their
  sim ids.

## 38. T5F15: compiler 42, the behaviour member 16: a reset volume's test (2026-12-06)

*Importer 42, IR 1.32 (IR.md 41); pc/tracks/race.cpp reads it (TRICKY.md 42). Compiler 41 and IR 1.31 are not
written (numbers reserved for round T5F14, which changed neither).*

- **The member (`.beh`, version 16):** each reset volume record grows from 15 to 32 words (60 to 128 bytes): after
  the box (12), the group, the reach and the triangle count come u32 the test (0 the rider's position, as before; 1
  Tricky's bounding sphere against the oriented box; 2 Tricky's body against the triangles), u32 the sides (1 or 2
  for a mesh, 0 otherwise) and 15 f32 for `obox` (centre, three unit axes, three half extents; zeros for a mesh). A
  sphere test's box is the instance's world box (Tricky's pairing box), not the test's shape; its reach is 0.
- **The reader** takes members 1-16 (older members: every volume the position test). It refuses (HostFatal) an
  unknown test, a mesh test without triangles, with a reach or with sides other than 1 / 2, and a box test with
  triangles, a reach or a negative half extent (validate.py checks the axes are unit vectors).
  The load line is unchanged; the reset line names the motion state the test ran in: `rider R in reset volume K at
  (x, y, z): reset (motion state M)`.
- **Race files that change:** all 33 (11 courses x 3 modes; the member's version and record size at least). The
  reset volumes themselves change on Aloha, Elysium, Garibaldi, Megaplex, Merqury, Mesa, Snowdream and Untracked;
  Alaska keeps its rivers' position test; Pipedream and the trick course have no reset volumes.

## 39. T7D: compiler 43, the behaviour member 17: RandomBoost, the own-path reset (2026-12-07)

*OG importer 4, IR 1.33 (IR.md 42); pc/tracks/race.cpp and aipath.cpp read it (OG.md 15.3).*

- **The member (`.beh`, version 17)** only where its features are used (else version 16, byte for byte): a force's
  flag BEH_RANDOM (16) with its second direction in extra[0..2]; the rules word's BEH_RULE_RESET_OWN_PATH (1 << 18,
  rider_rules reset_nearest_path false).
- **The reader** takes members 1-17; it refuses BEH_RANDOM before 17 or with a lap, tube-end or snap flag, the own-path
  bit before 17 or with Tricky's reset-ahead bit. The draw is a pure function of the AI tick, rider, force and axis
  (an integer hash: rollback and online re-simulate it), logged as `rider R: RandomBoost K draws (x, y, z)`.
- **Limits raised** (memory pc-raise-hardware-limits): toggle triggers and targets 128 / 64 -> 512 (SSX 2000's Mesa
  45 / 90, Untracked 145 / 290).
- **Race files that change:** the 9 OG worlds only (the Tricky and SSX 3 members are unchanged: version 16).

## 40. T7E: compiler 44, the rules word's BEH_RULE_RESET_MOVING (2026-12-07)

*OG importer 5, IR 1.34 (IR.md 43); pc/tracks/aipath.cpp reads it through hook `track_reset_end` (OG.md 16.3).*

- **The member (`.beh`, version 17 where used):** the rules word's BEH_RULE_RESET_MOVING (1 << 19; rider_rules
  reset_from_rest false). The reader refuses it before version 17; PcTracksResetMoving() reports it.
- **The hook** `track_reset_end` (src/ai/ai.cpp cResetControl::update, host-only, as the reset hands the rider to
  natural air; registry pc/hooks.tsv): on such a world the rider's horizontal velocity becomes 833.33 cm/s along
  cPath_getPathHeading at its path position (z kept). Any other world returns at once.
- **Animated models:** no compiler change: SSX 2000's per-mesh nodes (rest matrix + anim) take the existing paths
  (the node tree, own_collision and carrier_mats putting collide part k at node k, the pose boxes).
- **Race files that change:** the 9 OG worlds (scripts, nodes, the rules bit); Tricky's and SSX 3's: unchanged.

## 41. T7F: compiler 45, the behaviour member 18 (a toggle's delay and start script) (2026-12-07)

*OG importer 6, IR 1.35 (IR.md 44); pc/tracks/race.cpp (OG.md 17).*

- **Start scripts:** each toggle's `script` is emitted into section 0's world scripts unbound (no instance row), its
  calls with explicit `InstId=0:handle` (the drawn instance of their target); `script_targets` counts their animation
  targets, so an iris-like target keeps its own record and its box over its poses (§37). stats `toggle_scripts` maps
  the IR index to the compiled one.
- **The member (`.beh`, version 18 only where a toggle has a delay or a script):** each toggle target adds f32 the
  delay (s; 0 at once) and u32 the start script's id (index << 8 | section 0; 0xFFFFFFFF none): 20 bytes. A world
  without either stays version 16 / 17, byte for byte: Elysium and Merquery are version 18; the other 7 OG worlds'
  BIGs and Tricky's Elysium, Megaplex and Garibaldi compile byte-identical to compiler 44.
- **The runtime** (race.cpp): a group's targets must agree on both (else HostFatal); a delayed group's first-hit AI
  tick lives in a per-tick ring (kDelayRing 256 ticks, on the heap, checked against PcRollbackRingTicks: the rollback
  re-simulation starts each tick from the tick before's entry, as hits.cpp's); the actions apply on the tick the
  delay ends (DelayTicks: SSX 2000's f32 countdown); the start script runs once through cWScriptMan::runScript1 on
  the group's first target, at a delayed group's first hit or when an at-once group's actions first change a record.
  At most 32 delayed groups a world (kMaxDelayed; OG's Elysium 1, Merquery 1).

## 42. T7H: compiler 46, the .snd member's version 3 (SSX 2000's box hits) (2026-12-07)

*OG importer 9, IR 1.36 (IR.md 45); pc/tracks/sounds.cpp (OG.md 19.2).*

- **The member** (`.snd`, version 3 only where the sounds chunk has `box_hits` or a world `vanish`):
  - after version 2's header: u32 the box-hit count and f32 the vanish (m);
  - after the emitters, per box hit (72 bytes): f32[3] the play position, f32[3] the trigger box's centre, f32[9] its
    half-axes, u32 the patch, u32 once, u32 the Debounce frames.

  Tricky's worlds stay version 2, byte for byte (Garibaldi's and Merqury City's F / R / S equal compiler 45's).
- **The bank** (`.bnk`) is the importer's version-5 conversion of OG's version-4 bank, attached to slot 8 as
  Tricky's is.
- **The runtime:** at most 4,096 box hits a world (kMaxBox; Elysium 1,660). BoxTick runs at each AI tick's end (the
  tick_end hook) and is presentation only.

## 43. T7H: compiler 47, the behaviour member 19 (a toggle trigger's speed test) (2026-12-07)

*OG importer 10, IR 1.37 (IR.md 46); pc/tracks/race.cpp (OG.md 19.4).*

- **The member** (`.beh`, version 19 only where a trigger has a speed test): each toggle trigger adds f32 the least
  and greatest speed (cm/s; 0 none), making it 60 bytes, and its targets take version 18's 20-byte form. Only
  Mesa's and Merquery's worlds are version 19. The other OG worlds and Tricky's Garibaldi and Merqury City compile
  byte-identical to compiler 46.
- **The runtime:** SpeedOk measures the rider's |mVelocity| against the trigger's speeds. Delayed groups are now
  limited to 256 a world (kMaxDelayed, up from 32: Mesa's 138 pipes).

## 44. T7P: compilers 48 and 50, the .ptc member's version 4 (boxes, tests, world fires, snowfall) (2026-12-07)

*OG importers 11 and 13 (compiler 50 adds the world fires, T7P 2), IR 1.38 (IR.md 47); pc/tracks/particles.cpp,
pc/tracks/snowfall.cpp (OG.md 22).*

- **The member** (`.ptc`, version 4 only where the IR has `boxes`, a `snowfall` or `world` rows): the header's last
  word is the box count, and after the rows come the boxes (56 bytes: centre, axes, the first box fire, the count,
  `once`), the box fires (u16 the fire, u16 the test or 0xFFFF), the tests (8 bytes), the world fires (u32 the count,
  then u16 the fire and u16 0 each) and a snowfall flag with its 72-byte block (ptcmember.py's docstring). A
  version-4 member may have no emitters (a snowfall alone).
- Instance rows are unchanged; box rows never enter the handle-sorted row table.
- Tricky's Garibaldi and Merqury City compile byte-identical to compiler 47 (their members stay version 3).
- **The runtime:** a rider entering a box (inside now, not last tick; riders 0-5) fires its box fires on presented
  ticks when the box is not busy (its fires' length; a `once` box once), each behind its test, drawn once per hit
  from particles.cpp's own generator. The world fires start on the first presented tick. The snowfall steps 1/60 s a
  presented tick and draws through RenderSnowBoxFlakes from hook track_particles_render.

## 45. T7I: compiler 49, an AddRoller target keeps its own collision (2026-12-07)

*OG importer 12 (OG.md 21.3); no IR change (IR 1.30 `report`, 1.7 scripts).*

- **Why.** A roller (`AddRoller`: SSX 3's cRollerModifier) moves its instance as a rigid body, from the sphere tree
  the hit gave it (the script's intersect info: centre of mass, inertia). With the collision on a carrier twin
  (§10.1) the twin would stay where it was while the drawn instance falls, and each collide script would name its
  drawn instance by handle: Warm Up's 2,084 pole guides made 2,085 distinct scripts, a 290,972-byte world-script
  file that no 128 KB pool block holds.
- **The rule** (`ROLL_CALLS`, `script_targets(ir, calls)`): an instance that an `AddRoller` names keeps its record on
  its drawn instance when `own_collision` holds (its mesh nodes pair one to one with its collide parts), as a
  script-animated instance does (§15.3); the report counts them in `own_collision` and `rollers`. Warm Up: 2,084, one
  shared collide script, a 35,536-byte largest resource.
- Worlds with no AddRoller compile byte-identical to compiler 48 (Tricky's 11 worlds: every mounted file the same).

## 46. T7N: compiler 51, the sky member's version 2 (the draw distance, the patch pool) (2026-12-07)

*OG importer 14, IR 1.41 (IR.md 48); pc/tracks/sky.cpp, host/gfx/nullfactories.cpp (OG.md 20.9).*

- **The member** (`.sky`, version 2 only when the IR's sky has `draw_distance` or `patch_pool`): version 1's 16 bytes
  (flags gain 2: the draw distance, 4: the pool), then f32 the draw distance (cm; 0 without flag 2) and u32 the pool
  (0 without flag 4): 24 bytes.
  - Worlds with neither keep version 1 (with a clear colour) or no member, byte for byte. That covers Tricky's.
- **The runtime:**
  - PcTracksSkyLoad reads versions 1 and 2. A draw distance or pool out of range is fatal (recompile).
  - The hook track_draw_distance sets the camera's far from the draw distance (OG.md 20.9).
  - PcTracksPatchPool gives cNullBezierMan::AddPatch the pool: a view's four lists together hold up to the pool,
    with no per-list cap.
  - All of this only while a track holds location 22.

## 47. T7Q: compiler 52, rails in scripts, the spline copies' pool, the behaviour member's version 20 (2026-12-07)

*OG importer 16, IR 1.42 (IR.md 49); pc/tracks/pools.cpp, pc/tracks/race.cpp; hooks instance_pool, object_hit
(OG.md 24.2, 24.3).*

- **Rails in scripts.** `world_scripts` writes an IR 1.42 `{"rail": k}` as `0:<spline>`, the rail's compiled index
  (`rail_of`, built where the rails are emitted). A call naming a rail the world's modes leave out is dropped.
- **The instance pool.** SSX 3's cInstanceMan holds 64 records (cGame::load's `cInstanceMan(0x80, 0x40)`). An
  AddSpline takes 1 and an AddMultiSpline NumModels, and cInstanceMan::allocInstance has no empty check: past 64 it
  writes through a null record.
  - The compiler counts the spline copies its scripts can take: each binding's scripts once, and the toggles' start
    scripts once. A world over HOST_INSTANCES (256) is a CompileError ("the scripts' spline modifiers take N instance
    records; the host's pool holds 256"). The report's `scripts.spline_copies` gives the count (Snow Dream: 80).
  - The hook instance_pool (cGame::load, after the manager is made) makes it again, in place, with kHostInstances
    (256) while an imported track holds location 22: 45 KB of game heap. SSX 3's own tracks keep their 64 and their
    heap layout.
  - The hook calls the constructor by its g++ 2.9 label `__12cInstanceManii`, the first pc/ call of such a label.
    tools/port/host_win32.py's ir_fix kept every host label that starts with '_' verbatim (the mingw headers'), so the
    Windows link missed it. Labels `__<digit>` and `_$_<digit>` are now fixed as in the game's units.
- **The behaviour member, version 20.** Version 19's layout (a world with the rule writes the speed and delay fields
  even when it has none) and the rules word's BEH_RULE_HIT_SCRIPT_FIRST (1 << 20). Worlds without the rule keep
  versions 16-19 byte for byte. That covers Tricky's.
- **The runtime (object_hit,** cRider_checkObjectCollisions, after the contact is kept as the rider's collide info,
  before doObjectCollision**):** only with the rule.
  - An object with no node runs its collide script now, with the arguments cRider::updateSplit10 would give it later
    in the tick. That call then finds the node and sends onCollide.
  - A soft contact (a node whose shouldRebound is false) gets the reaction's normal speed 0, so it bumps instead of
    wiping the rider out. The node's kick keeps the closing speed: it reads the rider's own copy.
  - Game memory only: rollback re-simulates it.

## 48. T7T: compiler 53, the .ptc member's version 5, the behaviour member's version 21 (2026-12-07)

*OG importer 18, IR 1.43 (IR.md 50); pc/tracks/particles.cpp, sounds.cpp, race.cpp, hits.cpp (OG.md 26).*

- **The .ptc member, version 5**, when the IR has box sounds or a TrickTrigger box (else version 3 / 4 as before):
  - each box 68 bytes: version 4's 56, then u16 first sound, u16 sound count, u32 points, u32 hold; flags bit 1 =
    once (as before), bit 2 = TrickTrigger;
  - after the box fires: the box sounds (u16 sound, u16 test or 0xFFFF), then u32 sound count and the sounds (u16
    patch, u16 delay, f32 at[3]); then the tests, the world fires and the snowfall as in version 4.
- **The behaviour member, version 21** (rules bit BEH_RULE_PASS_CHECKPOINTS, 1 << 21): a lap world whose gates
  over all passes are more than cPathSys::CheckpointList's 6 (SSX 2000's Megaplex Slopestyle: 2 gates x 4 passes)
  keeps the last pass's gates in the path file; pc/tracks flags the earlier passes' (OG.md 26.4). A single pass over
  6 is still a CompileError. Version 21 is written only with the bit: other worlds keep versions 16-20 byte for byte.

## 49. TF: compiler 54, posed hidden collision, the behaviour member's version 22 (2026-12-11)

- **A hidden instance with its own collision** (an IR instance with IF_HIDDEN whose record is script-animated: SSX
  2000's undrawn solids of animated models, OG.md 27.1) gets a copy of its record without InitFlags' drawn bit
  (`hidden_record`; stats `hidden_own_records`): its model places and moves the collision, nothing is drawn, the
  collide bits stay. Mesa: 1 (`bridgesurface_00`), Megaplex: 5 arch door walls and 3 pillar proxies' carriers.
- **The behaviour member's version 22**: version 19's layout with the rules word's BEH_RULE_STILL_GROUND (1 << 22;
  rider rule `ground_motion` false, IR 51): pc/tracks' hook anim_ground_still leaves a ground hit (a part with a ride
  surface) on an animated mesh without the mesh's velocity and spin. Written only where the rule is set (the 9 OG
  courses); other worlds keep their version.
- Tricky's 11 worlds compile byte-identical through compiler 54 (F / R / S mounts compared file by file).

## 50. TF2: compiler 55, a hit record's wall parts (2026-12-12)

- **A hit record's wall parts** (IR 52): a `hits: "behaviour"` part with `wall` compiles to the surface
  (bounce, grip, CONTACT_SURFACE | 1): cRider::objectIntersect prefers it as a wall and doObjectCollision answers the
  contact, while pc/tracks' Cracked still reads the hit. Other hit parts keep (0, 0, CONTACT_SURFACE) or the script
  form. Elysium's 5 pane records (40 panes) carry them.
- Tricky's 11 worlds compile byte-identical through compiler 55 (F / R / S mounts compared file by file).

## 51. TS: compiler 56, the behaviour member's version 23 (2026-12-12)

- **The rules word's two new bits** (IR 53): BEH_RULE_START_CENTRED (1 << 23; rider rule `start_lane_by_index`
  false: pc/tracks PcTracksStartLane puts rider i of n on the type-1 start point i + (6 - n) / 2, Tricky's 0x1112f4)
  and BEH_RULE_MOVING_GROUND_NO_FX (1 << 24; `moving_ground_board_fx` false: hooks track_ground_fx / board_fx_off, no
  board trail, wake or spray on a ride surface of an animated mesh, Tricky's contact type 2). Either makes the member
  version 23 with version 19's layout; pc/tracks accepts both bits from version 23 (kBehVersion 23).
- **Compiled worlds before / after** (the 11 Tricky worlds' F / R / S BIGs, member by member): only the `.beh` member
  changes in each, its version 16 -> 23 and its rules word 0x20019 -> 0x1820019; Elysium (+8 bytes) and Tokyo Megaplex
  (+48) grow by version 19's toggle trigger and target fields (their speed range and delay, 0 / none). Every other
  member is byte-identical. SSX (2000)'s 9 tracks compile byte-identical (no rule set).

## 52. MX: compiler 57, a lap course's radar counts every pass (2026-12-12)

- The HUD's percentage is the radar's course length minus the rider's distance left (cHUDRadar::updateRadarRider),
  and on a lap course the distance left carries the laps still to ride (pc/tracks track_path_init / track_path_dist).
  The radar's length was the start path's alone (Megaplex 42,928 cm), so the meter read 0 % until the last pass.
- A lap course's radar (`paths.build_radar(..., passes, lap, lap_chain, start)`) starts at the riders' start
  (`paths.start_left`: lane 0 on its track path, or the nearest path when lane 0 lies more than 5 m across it, as the
  first tick's switch and round TF's track_path_init) and repeats the lap's nodes (the chain from the top path) a lap
  length on for each further pass; its length = the start's distance left + (passes - 1) x the lap. Nodes before the
  start keep distances below 0 (the node walk needs the first at 0 or below). Tricky's Megaplex: 439,131 cm (start
  25,605 + 3 x 137,842; freestyle 455,832); SSX 2000's Megaplex: 448,310 (start 19,343 on line 1 + 3 x 142,989).
- Proof (review/mx/item3_meter_before_after.png, frames every 1,200): 0 % to the last pass, then 45 % before; 3, 8,
  18, 27, 36, 42, 51, 61, 67, 73, 80, 90, 95 % after.
- Changed files: Tokyo Megaplex's _F / _R / _S and SSX 2000's Megaplex _F / _R / _S (their .ssb and .sdb: the race
  blocks) and both packs' manifests (the worlds' hashes, the converter's). Tricky's other 10 worlds and SSX 2000's
  other 8 are byte-identical (the release converter, file by file).

## 53. MX2: compiler 58, the sound member's version 4 (2026-12-12)

- `sndmember.py` writes the .snd's version 4 for a sounds chunk with `force_hits` (IR 1.47): version 3's layout (the
  box-hit count and the world vanish after the header), then after the box hits u32 the force-hit count and per hit
  u32 the force's index in the behaviour member (its place among the IR's force behaviours, the order
  behaviour_member writes them in) and u32 the patch, sorted by index. Every other world keeps version 2 / 3 byte for
  byte.
- pc/tracks/sounds.cpp reads versions 2-4; race.cpp's ForceSounds asks for force hit i when its force reaches a rider
  in a motion state with Tricky's object test (TRICKY.md 46.1).
- Changed files: Tokyo Megaplex's _F / _R / _S (.snd: 17 force hits; .bnk: patches 51 and 83; .ssb: the importer's
  button scripts, TRICKY.md 46.2) and Merqury City's _F / _R / _S (.snd: 1 force hit; .bnk: patch 83), and the pack's
  manifest. Tricky's other 9 worlds and every SSX 2000 world are byte-identical (my conversion, file by file).

## 54. OM: compiler 59, the behaviour member's version 24 (2026-12-13)

- A world with a toggle `rearm` or a `countdown` (IR 1.48) gets the behaviour member's version 24: version 23's layout,
  each toggle target adds f32 its group's rearm (s; 0 once), and the member ends with u32 the countdown's step count
  and per step i32 the ticks left, u32 the compiled script id (index << 8, section 0) and u32 the handle of the
  instance it runs on. The countdown's scripts are emitted unbound with the toggles' start scripts (toggle_scripts).
  Every other world keeps its version byte for byte.
- pc/tracks/race.cpp reads versions 1-24: a rearmed group takes a DelayTick slot (its last start, rollback state) and
  its triggers start it again once its rearm has passed (Toggles); Countdown runs the steps (OG.md 30.4).

## 55. TK: compiler 60, IR 1.49's global functions (2026-12-14)

- `world_scripts` writes IR 1.49's `functions` (IR.md 56) as one global script of section 0 (`global 0:K`): its
  function 0 stores function i + 1 in the section's global table under the name's hash (`loadfn`, `loadx`, `tset r0`,
  as retail's global scripts do; `name_hash` is SSX 3's GetHashValue32, src/hashvalue.cpp), and each function's
  calls name their drawn instances (no bound instance). cWScriptMan::runGlobalScripts runs function 0 at the
  location's start; cGFGateState runs StartlightBegin and StartgateOpen by name (isFunc / runFunc). The report's
  `functions` lists them.
- Changed files: the seven Tricky worlds with start lights (Aloha, Elysium, Garibaldi, Megaplex, Merqury, Mesa,
  Snowdream; their .ssb), with the importer's other round-TK changes (TRICKY.md 47) on every Tricky world. A world
  without `functions` is unchanged by the compiler.

## 56. OM2: compiler 61, the behaviour member's version 26 (2026-12-14)

- A world with a countdown step after the gate (IR 1.50, `left` < 0) gets the behaviour member's version 26: version
  24's layout, a step's i32 ticks left may be -600..-1 (race ticks after the gate). Every other world keeps its
  version byte for byte (22, 23 or 24 as before).
- pc/tracks/race.cpp reads versions 1-26 (no world takes 25): Countdown, after the gate (AIS_Race), takes the step of
  the least `left` whose ticks (the AI's EventTimerTick) have passed and runs its script on every tick (OG.md 31.5).

## 57. TK: compiler 62, the behaviour member's version 25 (2026-12-14)

- The rules word's BEH_RULE_ROLLER_PASSES (1 << 25) from IR 1.51's `roller_solid_to_rider` false; a member with the
  bit is version 25, with version 24's layout (the targets' rearm, the countdown's steps; a member with a step after
  the gate stays version 26, which allows the rule). pc/tracks/race.cpp reads
  versions 1-26 (kRuleRollerPasses from 25): hook object_hit clears a rolling instance's kInstCollides after
  its first contact's response (TRICKY.md 47.1). Every Tricky world changes (its rules word); other worlds keep
  their version byte for byte.

## 58. OM3: compiler 63, the crowd stand member (2026-12-14)

- A world whose IR has `crowdboxes` (IR 1.52) gets `data/worlds/<world>.ogc` (tools/tracks/ptcmember.py
  crowdbox_member): "PCTO", u32 version 1, u32 the placers, u32 the records; per placer (104 bytes) f32[16] its
  matrix, f32 its box min[3] / max[3], f32 the row step (cm), u16 the first record and u16 the count of each of its
  three lists; per record (40 bytes) f32 the cumulative weight and u32[9] the frames' compiled handles (0xFFFFFFFF:
  not in this world). A render member: the sim id leaves it out; the online content hash (the whole BIG) changes.
- pc/tracks/ogcrowds.cpp reads it (from PcTracksSoundsLoad), steps the entries on presented ticks and draws them from
  the new hook track_models_render (cGame::render, after the world's models, per view) as copies of the library
  instances' records at the entries' matrices with their own material blocks (OG.md 32).
## 59. OM4: compiler 64, the crowd member's version 2 (2026-12-14)

- The `.ogc` member (COMPILER.md 58) goes to version 2: the head gets u32 the cars (20 bytes); after the records,
  per car (68 bytes) u32[4] its parts' compiled handles (0xFFFFFFFF: none), u32 the spline id (the rail's compiled
  spline << 8), f32 the speed (m/s), heading (rad), lead (cm) and gain, u32 the orientation, copies and AnimObject
  type, f32 its from, to and rate, i32 the TexFlip's start and f32 its fps. A car whose rail is not in the world is
  left out. pc/tracks/ogcrowds.cpp reads versions 1 and 2 (OG.md 33.2).
- Megaplex's member now exists for its car and stands; the online content hash changes with it, the sim id with the
  octocar's instances hidden.

## 60. OM5: compiler 65, the behaviour member's version 27 (2026-12-14)

- Version 27 (a world with a `nodes` behaviour; IR.md 61): version 24's layout (a toggle target's rearm may be -1:
  armed again only by an op), then after the countdown's steps the effect nodes' trailer: u32 the node, op and
  group-op counts; per node (52 bytes) u32 its kind (1 Counter, 2 Boost, 3 AnimDelta, 4 AnimObject, 5 timer), u32
  the handle its looks run on (0xFFFFFFFF none), i32 a Counter's count or a Boost's mode, i32 the life (frames), f32
  an animation's from, to and step, u32 flags (1 there from the start, 2 play-once), i32 a Boost's force (-1 none),
  u32 the first op and count of its slot 3 and of its slot 4; per op (24 bytes) u32 the type (1 make, 2 signal, 3
  stop, 4 arm, 5 script, 6 wait), i32 the node (-1 none), i32 a, i32 b, f32 c, u32 the look's compiled script id
  (index << 8, 0xFFFFFFFF none): signal a = the signal and c its argument, stop a = 0 / 1, arm a = the toggle group,
  script a = the handle it runs on, wait a / b = its ops and c the seconds; per group (12 bytes) u32 the toggle
  group, its first op and op count. An op on an instance not in the mode's world is left out.
- toggle_scripts takes the ops' looks: Megaplex's scripts 162 -> 177 (its looks replace the 8 buttons' start scripts).
- pc/tracks/race.cpp reads versions 1 to 27 (machines.cpp the trailer: OG.md 34.2). Megaplex's members change (its
  online content hash with them); the other 8 courses' members stay as they were.

## 61. MB: compiler 66, an animated part split over several collide meshes (2026-12-14)

- **own_split** (round MB, fork issue #79; OG.md 35): own_collision (15.3) pairs an animated instance's mesh nodes
  with its collide meshes one to one. An importer splits a source part over 256 vertices into consecutive meshes (SSX
  2000's .wfx parts; Tricky's single-node models), so a one-mesh model whose part was split had fewer mesh nodes than
  collide meshes and fell back to a carrier twin: its collision stayed at the rest pose while the model moved. Now an
  animated (or rolled) instance whose model has one mesh node and whose record has n > 1 collide meshes, each inside
  that node's box (OWN_MARGIN; a tree's centre), keeps its own record on **split_model**: the model with n - 1 copies
  of the mesh node right after it (its parent, matrix and animation; an empty mesh with no contexts, nothing drawn,
  boxed on collide mesh k + CARRIER_MARGIN as a carrier node), later nodes' parents renumbered. The engine pairs the
  k-th mesh node with collide mesh k and tests it in that node's animated frame (intersect_instanceIntersect,
  getInstAnimMats); cAnimNode::makeAnimMats poses each copy as the node, and each copy's own animation gives it the
  node's velocity too (updateMeshVelocity gives none to a non-animated child). The record gets one surface per node
  (node_record), the hidden ones no drawn bit (hidden_record). At most 24 nodes (SPLIT_NODES_MAX: the intersect's
  matrix stack). One split model per (model, collide model), its index after the course models in the carriers'
  sequence.
- The report: `own_split` (instances), `split_models`, and `anim_static`: the animated instances whose collision still
  stays where it starts (none on the 20 courses).
- SSX (2000)'s Megaplex (the 3 pillar proxies) and Merqury (its 3 gargoyles) change; every other world of the 20
  courses (all modes) is byte-identical to compiler 65's.

## 62. AK2: compiler 67, a script call of no instance (2026-12-17)

- **world_scripts** (round AK2, TRICKY.md 50.1): a call of a function whose fields have no `InstId` (SSX 3's
  `Rail(SplineId, Cmd)`, gLunoCFunctions[35]) names no instance: it is emitted once, on the script's bound instance,
  with no `InstId` token. Compiler 66 aimed every call at its target's drawn handle (`InstId` "self": the owner), so a
  `Rail` on an undrawn owner (Mesa's fireworks trigger) was dropped. The rail operand stays IR 1.42's (`{"rail": k}`
  -> the compiled spline; a call whose rail the world leaves out is still dropped).
- Only Mesa's worlds change (importer 50's IRs of the 7 changed courses compiled by 66 and 67: the other 6
  byte-identical, all three modes); every other course of the 20 is byte-identical.

## 63. PF1: compiler 68, placed ambient emitters (2026-12-21)

- **sndmember.py** (round PF1, TRICKY.md 51): an emitter with IR 1.55's `at` is written with handle 0xFFFFFFFF
  (`NO_HANDLE`) and its world position as the offset (`at` + `offset`, added in float32 as Tricky adds the object's
  position), in every mode's world (no instance to leave out). The .snd's layout and version stay; pc/tracks/sounds.cpp
  reads handle 0xFFFFFFFF as a placed emitter whose offset is its position.
- **.ptc:** importer 51's `world` rows (Alaska, Megaplex, Untracked) are the version 4 world fires of compiler 50
  (section 44), unchanged.
- An IR without `at` compiles as before: the 7 Tricky courses importer 51 leaves alone and SSX (2000)'s 9 keep their
  content hashes.
