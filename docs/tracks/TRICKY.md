<!-- Published copy of the working note tracks/TRICKY.md (privacy-scrubbed and regenerated): do not edit it here. -->

# SSX Tricky's world files and the Tricky importer (rounds T1B, T2B)

*Round T1B, 2026-12-05: step T1 of PLAN.md v2 (§9), the Tricky side. Decoders and the terrain importer; no fork src /
host / pc change. Fork HEAD 16ac5773, workspace 6fe4afe. **[verified]** = checked on the user's SSX Tricky (NTSC-U,
SLUS_203.26, VER 1.00) disc by the decoder this round, with the evidence given; **[I]** = inference. Every importer
fact comes from our own reading of the disc (D7): no reference code was copied or translated. The world data, the IR
and every image made from them stay in scratch or `builds/x/tricky/` (gitignored): this file describes the formats in
prose, with short field examples only.*

*Round T2B, 2026-12-05: step T2's Tricky side (section 9): the object formats (models, instances, rails, lights,
the sky's geometry, the SSF's collision, bodies and mode lists) and their mapping onto IR schema 1.1. Fork HEAD
a4f85b1d at delivery; the same tags and the same rule (D7: our own reading of the disc).*

The code is `tools/tracks/importers/tricky/` in the fork (standard library only):

```
python3 -I tools/tracks/importers/tricky/importer.py (--iso "SSX Tricky (USA).iso" | --disc DIR) [--world GARI] CMD
    info | check | survey | import -o DIR
python3 -I tools/tracks/importers/tricky/selftest.py        # synthetic data only
```

- Modules: `disc.py` (ISO 9660, read only), `cofb.py`, `refpack.py`, `ssh.py`, `pbd.py`, `aip.py`, `surfaces.py`
  (the total surface table), `importer.py` (the CLI and the IR builder); T2: `mesh.py` (model packets), `ssf.py`,
  `world_objects.py` (the 1.1 builder, its checks and its survey).
- `check` runs every claim tagged "check" below on the disc and exits 1 on a failure (33 checks, about 2 s; all
  pass). `survey` reads every world's PBD on the disc (the claims tagged "survey").
- `import` writes the IR (IR.md §10): 3,885 patches, 162 textures (121 images, 16 light pages, 25 sky images), 7
  starts (free ride + 6 lanes), and 17 `unsupported` entries. Two runs are byte-identical [verified: every file's
  sha256 equal].

## 1. The disc and the archive [verified, check]

- `SYSTEM.CNF`: BOOT2 `SLUS_203.26`, VER `1.00`. The importer refuses any other serial / VER.
- It reads one member, `DATA/MODELS/GARI.BIG` (4,382,471 bytes), and refuses a sha256 it does not know
  (`--any-revision` overrides it and adds an `unsupported` entry). The manifest records the member's path and sha256.
- **COFB** (EA's small BIG, big-endian): u16 `0xC0FB`; u16 header length counted from +4; u16 member count; then per
  member a u24 offset, a u24 size and a NUL-terminated name (`data/models/gari.pbd`). Members follow in table order at
  offsets aligned to 0x80, zero padded; the last member is not padded. **check:** the archive rebuilt from its
  members is byte-identical.
- **Every member is a whole RefPack stream** (flags 0x10, 3-byte size): 11 members, 4.4 MB packed, 10.7 MB unpacked.
  RefPack's four command forms are written out in `refpack.py`'s docstring. **check:** every decode ends exactly at
  the stream end with the header's size; our literal-only encoder round-trips each member.
- Garibaldi's members: `gari.ssh` (images), `gari_L.ssh` (light pages), `gari_sky.ssh`, `gari.pbd` (the world),
  `gari_sky.pbd` (the sky dome), `gari.ltg`, `gari.map` (editor text), `gari.ssf`, `gari.aip`, `gari.sop`, `gari.adl`.
  T1 reads the five in bold below: **pbd, ssh, _L.ssh, _sky.ssh, aip**, plus `gari_sky.pbd`'s header.

## 2. Textures: SHPS "G278" [verified, check]

- **The file** is SSX 3's shape container (TEXTURES.md §2): `SHPS`, the file length, the count, the creator `G278`,
  then (4-character name, offset) entries named `0000`, `0001`, ... Then the pad string `Buy ERTS` and zeros.
- **Each shape is a chain of three blocks:**
  - the image: PAL8 (type 2) in `gari.ssh` and `gari_sky.ssh`, RGB32 (type 5) in `gari_L.ssh`;
  - the palette (type 0x21, 256 x 1, 32-bit), for PAL8 only;
  - an empty long name (type 0x70, one 16-byte block).
- **Every header flags word is 0:** no swizzle (0x2000) and no mips. So the texels are linear and row-major, unlike
  SSX 3's world images (PAL8S / PAL4S, TEXTURES.md §4).
- **Padding:** after the table and after each shape but the last, `Buy ERTS` and zeros run up to the next p with
  (p + 16) % 0x80 == 0, so every pixel block starts 0x80-aligned. The file ends where the last chain ends.
  **check:** all three files rebuild byte-identical.
- **The palette is in index order, not GS CLUT order** (**check**). This is a difference from SSX 3.
  - Evidence: looked up directly, 119 of 121 images are smoother than with SSX 3's bit-3 / bit-4 swap (median 2.9x
    less neighbour difference, sky 25 of 25).
  - Signs and text read correctly by eye: "CHECK POINT", "CLIFF ICE GAP JUMP".
- **Alpha uses the PS2 scale:** image and sky palettes hold 0..0x80. The importer copies them unchanged into the IR
  (0x80 = 1.0, IR.md §0).
- **Counts:** `gari.ssh` has 121 images (102 at 128 x 128, 17 at 64 x 64, 2 at 32 x 32). `gari_L.ssh` has 16 light
  pages, all 128 x 128 RGB32. `gari_sky.ssh` has 25 images (16 at 128, 9 at 256).

## 3. The world: `gari.pbd`

### 3.1 Header and tables [verified, check]

The header is 0x88 bytes (little-endian):
- u32 magic `0x011B1500`;
- 15 u32 counts;
- 18 u32 offsets from the file start (0 = absent).

The names follow the Tricky decomp's `cCourseResolve_Common::Resolve*` symbols. The record sizes are proved by the
spans: each fixed-size table fills the bytes up to the next table, with fewer than 16 bytes of alignment left over.
**check:** Garibaldi's spans hold. **survey:** the header, the patches and the materials re-encode byte-identical
on all 12 Tricky PBDs (11 worlds and the front end).

| Table | Garibaldi count | Offset | Record | T1 |
|---|---|---|---|---|
| player starts | **0** | 0 | - | none on the disc: the starts come from the AIP (§5) |
| patches | 3,885 | 0x90 | 0x1C0 | **decoded, round trip** |
| instances | 3,393 | 0x1A8F50 | 0x100 | listed (T2) |
| particle instances | 10 | 0x27D050 | 0x70 | listed |
| materials | 125 | 0x27D4B0 | 0x48 | **decoded, round trip**; model materials, not used by patches |
| material blocks | 648 | 0x27F7D8 | variable (5,604 bytes) | listed; one per model |
| lights | 942 | 0x280DBC | 0x5C | listed (T2: baked into instance colour) |
| splines / segments | 169 / 542 | 0x296044 / 0x297AB0 | 0x28 / 0x80 | listed (T2 rails) |
| texture flipbooks | 16 | 0x2A89B0 | variable (216 bytes) | listed |
| models (pointers, data) | 648 | 0x2A8A88 / 0x2A94B0 | 4 / variable | listed (T2) |
| particle models (pointers, data) | 10 | 0x2C6B00 / 0x2C6B30 | 4 / variable | listed |
| camera pointers / cameras | 0 | 0 | - | - |
| hash table | - | 0x2C7A10 | 34,736 bytes | listed |
| mesh data (VIF packets) | - | 0x2D01C0 | 1,149,088 bytes | listed (T2) |

- Count 13 (`textures`) is 121 = `gari.ssh`'s shape count, but 0 in `gari_sky.pbd`, whose 25 sky images are reached
  through its 25 materials [I: the course's own texture count]. Count 15 is 0 in both (meaning unknown).
- `gari_sky.pbd` holds 25 materials, 1 material block, 1 model (928 bytes) and 12,480 bytes of mesh data.

### 3.2 The patch record (0x1C0) [verified, check]

| Off | Field | Notes |
|---|---|---|
| 0x000 | f32[4] lightmap rectangle: origin u, v; size u, v | size is always 0.0625 (1/16 of the page) **check** |
| 0x010 | 4 x f32[4] corner UVs (u, v, 1, 1) | corners in the order below; u, v in -3..3 |
| 0x050 | 16 x f32[4] power-basis coefficients (x, y, z, 1) | C[a][k] = entry 4a + k |
| 0x150 | f32[3] min, f32[3] max | bounding box (within 3 cm of the evaluated surface) |
| 0x168 | 4 x f32[4] corners (x, y, z, 1) | P(0,0), P(0,1), P(1,0), P(1,1) |
| 0x1A8 | i32 surface | 0-19 (§4) |
| 0x1AC | u32 flags | 0x29 on every patch; bit 31 too on exactly the surface-18 patches **check** |
| 0x1B0 | u16 texture, u16 light page | texture = a direct `gari.ssh` index (12..119); page 0-15 |
| 0x1B4 | i32 -1 | always |
| 0x1B8 | u32, u32 | 0x0012D974, 0x0041CA8A on every patch [I: editor leftovers] |

**The basis and the corners are SSX 3's.** Evaluating P(s, t) = sum C[a][k] t^(3-a) s^(3-k) (TERRAIN.md §3) at the
four corners reproduces the stored corners. The worst error is 0.023 cm over 3,885 patches (**check**). So
`patches.bin` takes the 16 xyz vectors unchanged, and C[3][3] = P(0, 0).

**The UV corners pair with the geometric corners** in the same order, as SSX 3's `m_fUV0` does.
- Test: on shared edges between patches with the same texture and non-integer UVs, the UVs agree up to an integer
  tiling offset in 66 cases (8 fail) with this pairing. A transposed pairing agrees in only 8 (88 fail).
- The renders below show carved tracks running on across patch borders.

**The texture is a direct image index, not a material index.**
- Read as image indices, the 16 most-used values are snow and ice.
- Read through the material table, they are loudspeaker art.

**Light pages:** 16 pages, each a 16 x 16 grid of 8 x 8-texel tiles.
- Each patch owns one tile: page = the high u16 at +0x1B0, tile origin = the rectangle's origin.
- Pages 0-14 are full (256 patches each); page 15 holds 45. 3,885 = 15 x 256 + 45.

### 3.3 Units and axes [verified]

- **Centimetres, Z up, the same frame as SSX 3's.**
  - The AIP's six start lanes stand 3 cm above StandardSnow patches (**check**, §5).
  - Garibaldi spans x -17,647..207,045, y -21,821..275,008, z -271,772..2,075: a 2.7 km drop over about 3.6 km.
  - Its patches span 37.6 m (median edge-to-edge extent) and at most 137 m. SSX 3's bounding radii are 7.5-37.6 m.
- The start faces -x with z falling 4.6 % [verified: the lanes' first path directions].
- **The importer converts no units:** cm in, cm out. The rider-scale check is the T1 descent gate.

### 3.4 Light pages into SSX 3's light pages

- **Format:** the same as SSX 3's, 128 x 128 RGB32 [verified]. Each page becomes one IR `lightmap` texture
  unchanged, and the IR rectangle carries the patch's tile.
- **Axes:** lightmap uv(s, t) = (u0 + du s, v0 + dv t), SSX 3's `fillPatchLightmapUVs` mapping [verified, check].
  - Test: sample both patches' tiles along each of the 6,843 shared edges. The mean RGB + alpha difference is 9.0
    with this mapping, against 61.3 (transposed), 37.5 (v flipped) and 42.7 (u flipped).
- **The half-texel inset [verified on the data; for the PCSX2 sign-off].**
  - Tricky bakes a tile's edge texels on the patch's edges: texel centres, not texel borders, lie on the patch
    border.
  - Drawn with bilinear sampling, SSX 3-style, the stored rectangle gives a 43.8 mean difference across shared
    edges; inset by half a texel on every side it gives 9.0.
  - So the importer writes origin + 0.5/128 and size - 1/128 (0.0625 becomes 0.0546875). The IR's meaning, "where
    to sample", stays neutral, and the compiler copies it.
  - This is the deviation REFERENCE_REVIEW.md lists; it is now a measured choice.
- **The blend [I, strong; for the PCSX2 sign-off].**
  - Our assumption: Tricky draws the light page the way SSX 3 does, `max(0, base - rgb) * a / 128` (TERRAIN.md §6),
    so the texels copy unchanged.
  - Tricky's GS setup for the pass was not found in its executable. The evidence is the data:
    - RGB holds small warm tints (max 63 / 46 / 9, mean 12.7 / 4.0 / 0.0). They are anti-correlated with alpha, as in
      SSX 3, so shade turns blue.
    - Alpha runs 76..255, mean 190. Unused tiles are (0, 0, 0, 255).
    - Garibaldi's patch-weighted base texture mean is 100. Under a / 128 its effective brightness is 100 x 190 / 128
      ≈ 148; SSX 3's ARA1 gives 226 x 89 / 128 ≈ 158. Under a / 255 Garibaldi would be about 75, half SSX 3's.
  - A render of the IR with SSX 3's formula (below) looks like Tricky's snow, neither burnt out nor dark.

## 4. Surfaces: Tricky 0-19 → the IR enum (SSX 3's `eSurfaceType`), for review

- **The survey** (`survey`) read the patch tables of all 12 PBDs on the disc [verified]. Values 0-13 and
  16-19 occur; 14 and 15 occur nowhere.
- **Garibaldi uses 9 values:** 0 (622 patches), 1 (650), 3 (1,321), 4 (390), 5 (258), 9 (540), 10 (38), 17 (6) and
  18 (60).
- **Names** in quotes are the community's enum (second-hand, PLAN §1.2). For the others, the evidence is the two
  textures most used on those patches, viewed by eye.
- **Flags:** Reset sets the IR flag `reset` and keeps `collide`. NoCollision sets `no_collision` and no `collide`
  (IR.md §2, coordinator ruling). Every other patch sets `collide`.
- **Status:** the table (`surfaces.py`) is total. Every row is **provisional**, apart from 14 and 15, which are
  `unseen`. Each row's Tricky value is kept in provenance (`src.surface`), so a revision needs no re-import.

| Tricky | Name / evidence | IR | Reason |
|---|---|---|---|
| 0 | "Reset": snow textures (Garibaldi's are off-course snow); 9 worlds | 0 snow_packed + `reset` | rides like the snow it looks like; the reset behaviour is T3's (PLAN §4.1, §4.5) |
| 1 | "StandardSnow": the groomed course; 11 worlds | 0 snow_packed | SSX 3's default snow |
| 2 | snow textures; Aloha, Merqury, Mesa, Snow | 1 snow_loose | an off-course snow variant [I] |
| 3 | "PowderedSnow" | 2 snow_powder | name |
| 4 | "SlowPowderedSnow" | 3 snow_deep_powder | the slower powder |
| 5 | "Ice" | 4 ice | name |
| 6 | streaky ice textures; Aloha, Snow, Untracked | 4 ice | textures |
| 7 | dark teal water / ice textures; Aloha only (39) | 5 water | textures [I] |
| 8 | snow textures; Mesa only (42) | 1 snow_loose | textures [I] |
| 9 | "Rock" | 7 rock | name |
| 10 | "Wall": cliff faces | 13 impassable | walls are not ridden [I: SSX 3's impassable semantics unchecked] |
| 11 | grey snow textures; Mesa only (11) | 0 snow_packed | textures [I] |
| 12 | yellow / checker metal; Pipedream only | 10 metal | textures |
| 13 | dark metal; Megaplex, Snow, Untracked | 10 metal | textures |
| 14, 15 | not on the disc | 0 snow_packed | unseen: kept total, never hit on retail data |
| 16 | sand / dirt textures; Aloha only (10) | 12 sand | textures |
| 17 | "NoCollision"; Alaska (74), Garibaldi (6) | 0 snow_packed + `no_collision` | the surface is never read |
| 18 | "ShowOffRampMetal": metal grating, signs; flag bit 31 | 10 metal | name |
| 19 | yellow metal grating; Elysium only (20) | 10 metal | textures |

**For review:**
- 10 → impassable or rock;
- 2 / 8 / 11 (unnamed snow variants);
- 7 → water;
- whether IR `sparkle` belongs on Tricky snow. The importer sets no sparkle: Tricky draws none as far as we know.

## 5. Starts: `gari.aip` [verified, check]

**Header (0x10):** u32 `0x0A0A0A0A`, u32 2 (groups), u32 0 and u32 45,840: the offsets of group A and group B,
counted from 0x10.

**Group A (the AI paths):**
- u32 path count (90) and u32 start count (6); then the start list, the path index of each race lane in lane order
  (0, 6, 12, 15, 16, 17).
- Then per path:
  - 7 u32 parameters, usually (2, 100, 4, 50, 101, 4, 1) [meaning unknown];
  - u32 point count and u32 event count;
  - f32[3] start position and f32[6] box;
  - per point, f32[4]: a unit direction and a length in cm;
  - per event, 16 bytes: i32 type (100, 101, 300, ...), i32 value, two f32 distances along the path [I].
- Group A ends exactly at group B's offset (**check**).

**Group B (the race lines) is kept raw** (13,832 bytes on Garibaldi). T3 decodes it. **check:** the file re-encodes
byte-identical, and so does `gari.sop` (32 paths, starts 0-5, the Showoff variant).

**The lanes:** six starts at x ≈ 6,677, z 993, y from -8,677 to -7,992 (about 137 cm apart). Each stands 3 cm above a
StandardSnow patch (**check**).
- The IR gets them as `lane` 0-5.
- **The free-ride start is lane 0** (path 0), facing its first direction (-0.999, 0.046, -0.045).
- Provenance names the source path (`tricky:GARI.AIP:path:0:start`).

## 6. The sky

- `gari_sky.ssh` gives 25 images. They become IR textures, listed in `sky.json` `textures` (T1).
- The dome is `gari_sky.pbd`'s one model: 25 materials, one object, 25 meshes, 248 vertices, in the same packet format
  as the course's models (section 9.2) [verified, check]. T2 imports it as an IR model with one section-1 instance
  (`geometry: instances`, IR.md §11.5), drawn unlit (colours 0x80). Round R4 (§15): colours 255, Tricky's sky light,
  and the world's clear colour above the band; PLAN §5.1's `close_sky_rim` is dropped.

## 7. What the importer writes (IR schema 1)

**Elements:**
- 3,885 patches: coef unchanged, the corner UVs unchanged, and the lightmap rectangle inset (§3.4). `texture` = the
  image index, `lightmap` = 121 + page, `shine` -1, and the surface and flags of §4.
- 162 textures in order: 121 `indexed8` images (256-entry palettes in index order, 0x80 alpha), 16 `rgba32` light
  pages, then 25 `indexed8` sky images. Each is named `gari.ssh:0000` etc.
- `materials` [] (the 125 PBD materials belong to models: T2).
- Starts: free ride + 6 lanes.

**Provenance:**
- patches: `src` = Tricky surface, texture, light page, shine -1, and the raw flag word;
- textures: the shape name and the shape type (2 / 5);
- starts: the source path index.

**T2 adds** (schema 1.1, section 9.5): 150 materials, 649 models (46,114 vertices), 3,341 instances (433,582
baked colours), 468 collision models (412 mesh, 56 octree), 531 collision records and 169 rails.

**`unsupported`** (T1's 17 entries; section 9.6 has T2's list):
- the AIP's paths and race lines (T3);
- the patch flag word (its meaning is unknown);
- the PBD's 14 other tables, materials included (each with its size);
- the sky dome.

**Checked by eye** (scratch renders through `tools/port/terrain_convert.py`'s rasterizer, with SSX 3's blend):
- the whole course from above: lightmapped snow, shaded gullies, the blue and red course markings, rock bands;
- a view from the start down the course: carved snow tracks across patch borders, an ice patch, a rock face, and no
  lightmap seams.

**Validated and compiled** (round T1A's in-progress `validate.py` and `compile.py`, from its scratch tree):
- The validator finds the IR clean: one `reset` summary line (622 patches), the `unsupported` list, and the
  budgets (course pool 13 of 96 blocks, sky 1 of 8, texture ids 162 of 1,500).
- The compiler writes `TRK_GARI.BIG` (5.6 MB) with location 22's row 0/44/-1.
- **The run did not reach the course.** The free ride through location 22 (Linux, hidden, `SSX3_DEV_TRACK=TRK_GARI`,
  the debug FE's free-ride descriptor) ends in SIGSEGV during the load, before race tick 0.
  - The same happens with a 130-patch subset of the IR, so it is not the size.
  - It happens on both T0C's and T1A's host builds.
  - **It also happens with T1A's own `bam` IR of retail ARA1**, compiled the same way. So the fault is in the compiled
    world or its load path, not in Tricky data.
  - T0C's repacked world, with the same run script, reaches race tick 0 at its start point. (It then faults at tick
    7, a separate problem with this round's run settings, not looked into.)

## 8. Open

**For the PCSX2 sign-off (user):**
- the half-texel inset (§3.4);
- the light-page blend (§3.4);
- the UV orientation of tiled textures, checked against Tricky's own frames.

**The next round:**
- With T1A's compiler loading (the ARA1 control first), compile `import`'s IR and free-ride it.
- Check the start (lane 0, 3 cm above StandardSnow), the descent gate, and frame dumps against the renders above and
  PCSX2.

**Other items:**
- Surfaces: the provisional rows of §4.
- The patch flag word 0x29 (bit 31: Showoff only, §19) and the PBD's count 15.
- The AIP path parameters and event semantics (T3); group B.
- The other worlds' lists of 6 start lanes (T6).
- `gari.adl` (Q5): not read. `.ltg`: read for its gem tails since importer 13 (§19). `.ssf`: section 9.3. `.map`:
  names only (section 9.5).

## 9. T2: the objects (round T2B)

`check` now runs 50 claims (all pass); `survey` adds every world's object round trips. Two `import` runs are
byte-identical, and the IR written through T2A's 1.1 `ir.py` equals the IR this importer writes on its own.

### 9.1 The PBD's object tables [verified, check; survey: all 23 PBDs re-encode]

- **Instance (0x100):**
  - +0x00 the world matrix: row vectors, translation in row 3. The rotation rows are unit length (no scale) and
    the last column is (0, 0, 0, 1) on all 3,393.
  - +0x40 the light directions: a 4 x 4 whose columns 0-2 are unit vectors towards up to three lights, in the
    model's space. Instance 500 (identity rotation) holds (0.556, -0.006, 0.831), the sun light's negated
    direction; rotated instances hold it rotated by the inverse.
  - +0x80 the light colours: rows 0-2 RGB (e.g. 316 / 287 / 261), row 3 the ambient RGB and 128.
  - +0xC0 the model; +0xC4 / +0xC8 the next and previous instance of a linked chain (-1 = none: 30 chains of 3-40
    pieces with consecutive models, about 8 m apart); +0xCC the world box; +0xF0 the model again; zeros.
- **Light (0x5C):** type (0, 1, 3), two flag words, colour (negative on 1-type "neglight" lights), direction,
  position, the box it reaches, a falloff, two ints.
  - The lights are already folded into each instance's matrices, so T2 does not read them.
- **Spline (0x28):** box, 0, the segment count, the first segment, -1. The segments are contiguous.
- **Segment (0x80):**
  - P(u) = r0 u^3 + r1 u^2 + r2 u + r3, rows (x, y, z, w) in cm.
  - **The inverse arc-length cubic u(d) with d in metres (E1):** |u(L) - 1| <= 0.26 with L in metres, 1.25e6 with L
    in cm (**check**). |u(0)| reaches 0.085.
  - Then the previous and next segment, the spline, the box, the length (cm, within 2.4e-5 of a 64-chord sum), the
    distance at the segment's start (cm), and a constant 0x0041CB0F.
  - Consecutive segments meet within 0.025 cm.
- **Material blocks:** per model, a u32 count and the material indices. **Texture flipbooks:** the same layout,
  with image indices (16 on Garibaldi).

### 9.2 Models and their packets [verified, check; survey: 9,411 packets on the disc re-encode]

- **The header (0x38):**
  - size; the object count; 0x38 (the object table); the model's index; two words (2-6, and 0 or 60.0f on
    animated models);
  - f32[3] **the vertex scale** (the half extent per axis: every model reaches int16 32,700+ on some axis);
  - the mesh count, then four counts [meaning unknown].
- **Objects (0x18 each):**
  - parent (-1 = root; parents come first) and three LOD offsets, counted from the entry (0 = no geometry). **The
    three are equal on every object on the disc**, so there are no LODs to import.
  - An animation offset (0 = none): 20 objects per world; decoded into the IR's node anims since round R2A2A (§17).
  - A local 4 x 4 offset (-1 = none, identity).
- **A LOD:** size, box, 0, the mesh count, a word (2, 4, 10, 12, 100, 384, ...), 44 (the offset of its offset
  table), self-relative offsets, 28-byte mesh records, then 0.
  - A mesh record holds 28, the index into the model's material block, the packet's length and its offset in the
    mesh data, and the packet-relative offsets of three shared quadwords.
- **The packet (`mesh.py`)** is a DMA chain for VU1 with REF addresses counted from the packet's start. Per batch:
  - **CNT:** STCYCL 1,1; UNPACK V4-32 of the GIF tag (NLOOP n, EOP, PRE, PRIM 0x5C, NREG 3: ST, RGBAQ, XYZF2) and
    (strips, 0, n, 0) to TOPS + 0xB (the first batch) or TOPS; UNPACK V2-8 of the strip lengths as (3 x length, 0).
  - **REF** to the shared STMOD 1 / STROW quadword (the next tag's upper half completes the row).
  - **CNT:** STMASK 0x50505050, then three masked UNPACKs at CL 3 / WL 1 into the vertex's three quadwords:
    - V2-16 texture coordinates, 4.12 (-8.0 .. 5.0 on Garibaldi);
    - V3-16 normals, 1.15 (unit: **check**);
    - V3-16 positions, int16 / 32768 x the scale.
  - **REF** to one of two 0xDEADBEEF tail quadwords (the first batch's or the later ones'). A RET ends the chain;
    then (0, 0, 0, STCYCL 1,1) and the three shared quadwords (on all 849 packets).
  - **The same layout as SSX 3's** (MODELS.md §4) except the third array: Tricky has per-vertex normals in every
    batch, with no colours, and lights per instance on VU1.
- **Garibaldi:** 648 models, 824 packets and 45,866 vertices, tiling the 1.1 MB of mesh data exactly (**check**).
- **Material flags:** 0x15008 on all 88 materials whose texture is opaque; 0x55008 (bit 0x40000) or 0x35008 (bit
  0x20000) on all 37 with alpha (foliage, crowds, glass, signs).

### 9.3 The SSF [verified, check; survey: all 12 SSFs re-encode byte-identical]

- **The header (0x4C):** 0x001E0200, 0x00101500, a build time (Unix seconds, 8 October 2001), then eight (count,
  offset) pairs:

  | Table | Garibaldi | Record | Content |
  |---|---|---|---|
  | slot sets | 78 | 7 x i32 | effect indices (-1 = empty) |
  | body index | 56 | (offset, size, count) | sphere bodies |
  | collision index | 412 | (offset, size, count) | collision models: count meshes (parts) back to back |
  | effects | 306 | (count, offset) | records in the effect stream |
  | events | 20 | (count, offset, char[16]) | named lists: CountDownStart, BreakLogo..., HideRace, RaceMode, ... |
  | collision records | 531 | 24 bytes | below |
  | instance words | 3,393 | i32 | each PBD instance's record |
  | rail words | 169 | i16, i16, i32 | per spline: (1, 1) or (-1, -2), and a Tricky surface (-1 = none) |

- **The effect stream:** (i32 type, i32 size) records that tile the area exactly. Garibaldi's types: 0, 2 (216
  bytes, 107 of them), 7, 8, 9, 13, 14, 17, 18, 21, 25.
- **A collision mesh:**
  - u32 triangles, u32 vertices, u32 pad (the zero bytes that align the vertices to 16);
  - i32[3] per triangle; f32[4] (x, y, z, 1) per vertex (cm, model space);
  - f32[4] per triangle: **the unit (b - a) x (c - a)** on all 6,092 faces (**check**). That is the outward normal,
    and it is the opposite of SSX 3's rule (IR.md §11.3: outward = (c - a) x (b - a)). The importer therefore re-winds
    every face to (a, c, b) (`world_objects.ssx3_face`; **check**: "SSX 3's (c - a) x (b - a) is the stored
    normal").
  - T2B copied the faces unchanged, on the mistaken reading that both rules agree, and every Garibaldi collision
    mesh was inside out:
    - under SSX 3's rule, 72 % of the faces pointed towards their mesh's centre, against 11 % on ARA1;
    - all 3 closed meshes had negative volume;
    - the rider passed into a rock and circled inside (COMPILER.md §7.6). Fixed in round T2C (importer version 3).
  - Up to 348 vertices per mesh on the disc (286 on Garibaldi).
- **A collision record (24 bytes):**
  - f32 bounce: 1e30 on trunks, fences, stands; 0 on leaves and pickups; 5.0 on crash bags.
  - f32 grip: 0.5; 0.6 on fences; 0.2 / 0.03 on a few.
  - u16 0, then u16 flags:
    - bit 0: drawn. ResetZone, FWTrigger and PhantomBox lack it.
    - bit 5: reports hits. Gems, boosts, reset zones and triggers have it.
    - bit 7: solid.
    - bits 12-13: unknown [I].
  - i32 -1.
  - u16 method: 0 none, 1 mesh, 2 box, 3 body. These are SSX 3's CR_ numbers (worldrecords.h).
  - u16 the collision model or body (0xFFFF = none), u16 the slot set, u16 0.
  - The fields match SSX 3's tCollideRecord and tCollideSurface (bounce, grip) [I: by meaning and values].
- **A sphere body is SSX 3's packed sphere octree** (T2A matched it field by field with tSphTreeInfo; IR.md §11.3).
  - Layout: u32 head, u32 size, u32 compressed, u32 depth (3 or 4), the root centre, the centre of mass, the
    inertia and its inverse (0x70 bytes); depth + 1 levels (radius, offset, index step); then head + size bytes of
    occupancy bits.
  - Some index entries hold several trees back to back (Megaplex, Merqury).
  - `compressed` is 0 on 3 Merqury trees and on Untracked's one tree, 1 on all others [verified, survey].

### 9.4 Mode lists [verified, check]

- RaceMode, ShowoffMode and FreerideMode hold records of three types:
  - type 21 (12 bytes) runs another event by index (Garibaldi: Race runs HideShowOff, Showoff runs HideRace,
    Freeride runs both);
  - type 7 (16 bytes) hides an instance: the instance, then an effect whose one record (0, 16, 5, 2) sets state 2;
  - type 25 (16 bytes) hides an instance. *(Wrong: it switches a spline, a rail, off (value 0) or on; round AK,
    49.1. The instances it seemed to hide show where they are drawn only: 49.3; all of them, rails in Tricky's
    modes: round AK2, section 50.)*
- No other types occur in the mode events on any world (**check**; Mesa, Pipe and Snow put types 7 / 25 in the mode
  events directly).
- **Garibaldi:**
  - Race hides 163 instances: rails, stands and signs of the Showoff course.
  - Showoff hides 5: the speed and trick boosts.
  - Freeride hides all 168.
  - So each of these instances is visible in one mode only [I: hide = not drawn and not collided; from the names].
- **The LTG** (read since importer 13, §19): a 23 x 31 grid of 100 m cells with 4 x 4 sub-cells; its header holds
  the world box, the centre, 10,000 cm and 2,500 cm. The SSF gives the per-mode lists above; the LTG's gem tails add
  the Showoff-only instances (§19).

### 9.5 The mapping onto IR 1.1 (for review)

| IR | From | Rule | Status |
|---|---|---|---|
| materials (150) | 125 course + 25 sky PBD materials | texture = the image's IR index; `blend` translucent when flag bit 0x40000, cutout when 0x20000, else opaque (Tricky's draw lists, 33); no clamp on the course's (round RG: the 25 sky materials clamp u and v, as SSX 3's skies do; RENDERER3D.md "RG results"), no reflect | one second texture (material 54) and 16 flipbooks unsupported |
| models (649) | 648 course + the sky's | one node per object (parent, local matrix or null); one part per mesh record (material = the block index; strips concatenated over the batches); vertices: position x scale (cm, node space), uv / 4096, normal / 32768 | verified layout; 20 animations dropped (drawn at rest) |
| instances (3,341) | PBD instances + the SSF record | matrix as stored, scale 1; model -1 when the record lacks bit 0; collision = the record's index; `modes` from section 9.4 (freeride / race / freestyle = Freeride / Race / Showoff) | 53 neither drawn nor solid are dropped (unsupported, by kind) |
| colours | each instance's matrices | ambient + sum over lights of max(0, n . d) x colour, clamped to 255, alpha 0x80; normals rotated by the node's matrix | [I] the VU1 formula; compare with PCSX2 |
| the sky instance | the sky model | section 1, identity, unlit (0x80) | |
| collision models (468) | 412 SSF meshes, then the 56 bodies | meshes split greedily at 256 vertices (5 parts split), faces re-wound (a, c, b) to SSX 3's rule (§9.3); bodies as `octree` trees | verified data; winding fixed in T2C |
| collision records (531) | SSF records, same index | method 1 + bit 7 = mesh (a part per mesh piece); 2 + bit 7 = box; 3 + bit 7 = spheres (the octree); otherwise none; part: surface -1, bounce, grip, wall = bit 7 and bounce > 0 | wall provisional; surfaces: Tricky has none per record |
| rails (169) | splines + segments + SSF rail words | grind = (1, 1); surface 13 → metal (10), 12 → wood (9), 5 → ice (4), 1 → snow (0); `inv` converted m → cm (i0 / 1e6, i1 / 1e4, i2 / 1e2), null where it misses E1's thresholds (3 segments); `modes` (below) | surfaces provisional: 12 is wood on rails (Elysium, Mesa, Snow, Untracked name it so), metal by texture on patches (section 4) |

**Rail modes.** A rail takes the OR of the modes of the mode-restricted instances whose box holds it (50 cm slack),
else 7.
- On Garibaldi this gives 46 of the 66 `Spline_RailMetalShowOff_*` showoff-only, and no other spline.
- **Name fallback:** the other 20 ShowOff splines lie inside no restricted instance. They take freestyle only from
  their name, marked `modes_from: name` in provenance.
- `.map` names are used for nothing else, apart from labelling the unsupported lists by kind.

**Bodies by use (Garibaldi):**
- **Water:** Mdl_Water_River x44 (bounce 1e30, flag 0x2000). A river is probably a reset or slow volume, not a wall
  (T3, PLAN §4.5).
- **Solid:** PathMarker x39, CrashBag x22 (bounce 5), WarningSign Jump / Ice / Cliff / Gap x28, Jumbotron bottom x8,
  SnowCat x4, Billboard x2, the stage areas and staging x3.

### 9.6 What stays `unsupported` (Garibaldi, T2)

- Animated objects (20; T5).
- Texture flipbooks (16).
- Material 54's second texture.
- The SSF's 306 effects, 20 events and 78 slot sets, by record type (T5).
- Trigger records (bit 7 clear, a method set): gems x79, boosts x5, LCD logos x10, firework triggers x23, reset
  zones x20 (no collision).
- 53 dropped instances: FWTrigger x23, broken LCD pieces x10 (the effect shows them), ResetZone x20 (T3 / T5).
- The 30 instance chains (kept in provenance).
- The lights (folded into the instances).
- Particles (10 instances, 10 models; T6).
- The name hash table.
- The LTG.

### 9.7 Open

- Compiled in round T2C (COMPILER.md §7.6): one world per mode, `TRK_GARI_F` (free ride, 168 instances left out) and
  `TRK_GARI_R` (race, 163 left out). Both ride headless on Linux and Windows.
- **The colour formula looks about 2x bright** [I, round T2C]. Garibaldi's baked colours average RGB 137 / 153 / 159,
  against 68 / 73 / 91 on ARA1's retail instances. 64.5 % of its vertices are above 0x80 (1.0), against 14 %, and
  13.3 % are clamped (a channel >= 248), against 0.6 %. Two readings remain, so it is not changed:
  - Tricky's VU1 halves its sum (then it is 2x bright);
  - Tricky's art is simply brighter (then it is right).
  The next comparison video should show lit objects in full sun: the stadium stands, the start gate, and the
  billboards along the first straight.
- For PCSX2 also: the flag word's bits 12-13 (cut-out versus translucent is Tricky's draw lists, 33).
- Rail handplants (Tricky has none in the data; since importer 30 a grind rail takes them by its SSX 3
  surface, as SSX 3's own rails: FREESTYLE.md 11.6), rail sparks by surface, and the slot sets (sounds and
  particles on hit).
- Whether bounce 0 with bit 7 (the leaves) should bump at all, and the river's behaviour (T3).

## 10. T3: the race data (round T3A, 2026-12-05)

*Importer 4 (`importers/tricky/race.py`), IR 1.2 (IR.md §12). Garibaldi, the user's disc, read only. **[verified]** =
decoded and re-encoded or measured this round; **[I]** = inference from the statistics below.*

### 10.1 The AIP's two groups [verified]

- **Group A, the AI paths** (90 on Garibaldi): SSX 3's serialized path (FORMAT §16) with 7 "params" that are the
  extras: (2, 100, 4, weight, 101, 4, reset). 100 = the path weight (0-100), 101 = IsResetPath (81 of 90 are 1). The
  start lanes (`aip.lanes`) are paths 0, 6, 12, 15, 16, 17.
- **Group B, the race line**: a header (1, the byte size after these two words, the path count, 0), then 14 serialized
  track paths with one extra, 0 = BaseDistanceLeft (f32). It re-encodes byte for byte. The main chain is paths 0 to 5
  (each starts within ~5 m of the previous one's end), the rest are branches. Path 5 carries 4 events of code 9 from
  distance 53,700, its BaseDistanceLeft: the finish, where the distance left reaches 0, as on SSX 3's ARA1.
- The importer sets every start's `ai_path` to its lane's group-A path and `track_path` to the nearest group-B start
  (0 for all on Garibaldi); `checkpoints` stay empty (Tricky has none).

### 10.2 The event codes: the evidence, per code

Group A (heights: the path's height above the IR's terrain under it, max of 3 samples per zone, cm: quartiles, max;
random points of the same paths for control: -331 / -137 / 61, max 8,676):

| Tricky code | Count (paths) | Argument | Span | Height | IR event | Status |
|---|---|---|---|---|---|---|
| -1 | 2 (2) | 0 | 0 | | `null` | verified: SSX 3's own null, the same form |
| 300 | 112 (65) | 0 | 0 (a point) | | `fork` | verified: SSX 3's 300, a point with argument 0 |
| 101 | 119 (40) | 0-120 | -1.4 to 66.8 m | -225 / -41 / 88, max 513 | `speed_zone` | [I] on the ground like the control; an argument in SSX 3's speed-zone range |
| 100 | 104 (72) | 184-471 | -23 to 42 m | -112 / 48 / 321, max 968 | `jump` (T4A: the argument converted, §11.2) | [I] the path rises up to ~3-10 m above the snow: a take-off and its air |
| 105 | 15 (4) | 0 | 0-100 m | -77 / 5,133 / 7,576, max 10,031 | `reset_zone_end` (T4A; T3A: `jump`) | [I] 50-100 m above the terrain: a gap the path flies over; a reset in it lands past it only as a reset zone (§11.3) |
| 102 | 1 (1) | 0 | 12 m | 97 | (dropped, listed) | one instance: not enough to map |

Group B: 9 (x4) = `finish` [verified: the distance left 0 at the main chain's end]; 300 (x5) = `fork` [verified].
Dropped and listed in `unsupported`, with their counts: -1 x2, 1 x8, 2 x4, 3 x4, 4 x4, 5, 6, 8, 11 x9, 13 x2, 17,
18 x2, 19 x2, 20 x3, 21 x2 (race-line markers SSX 3 does not need to run the race). The music codes among them (0,
1-6: zones 1-3, 8) go to the song packs' music markers instead (round MI5, MUSIC.md 9: the pack's MARKERS.INF, beside
its songs; the course is unchanged).

**The reference** (npiriou/ssx3-decomp-more; REFERENCE_REVIEW E2) passes Tricky's 101 and 103 through as SSX 3's 101
(disable reset) and 103 (railslide) and drops 104 / 105. Its table **differs** from the one above and was not used:
every row here comes from the measurements in this section.

### 10.3 Reset objects: rivers reset [verified]

The SSF's effect record type 13 is the reset (9 such effects on Garibaldi). The objects whose slot set reaches one:
- the 20 `Mdl_ResetZone_40x40` (trigger planes, 40 x 40 m, upright, some stacked 40 m apart, no solid bit);
- the 64 `Mdl_Crowdstand_S_Reset` (solid meshes);
- the 44 `Mdl_Water_River` (solid sphere bodies): **the rivers reset**, they do not slow;
- the 71 `Mdl_4x4_people(V)`: no collision method and no hit flag, so the effect cannot fire: dropped.
The 128 that can fire become reset volumes (IR.md §12, COMPILER.md §8.2): a mesh's model-space box through the
instance matrix (solid: +1 m, contact), a body's world box, a trigger at least 1.5 m thick (crossed within a tick).
The reset surface (surface 0, 622 patches) is the native patch flag instead.

## 11. T4: the AI data (round T4A, 2026-12-05)

*Fork 03b72c74 (src/ai/computer.cpp, src/path/aipath.cpp); Garibaldi's IR before (T3A) and after (importer 5);
retail Snow Jam's ARA1 IR as the reference. COMPILER.md §9 has the races.*

### 11.1 What SSX 3's AI reads [verified: the matched C]

- **A path's attributes** (`cComputer::scorePath`, the flag word at +0x38): bit 0 shortcut, bit 1 hard, bit 2 medium,
  bit 3 easy, bits 4-6 the speed rule (0 PS_SpeedLimit, 1 Match, 2 NoPref, 3 SpeedMinimum), bits 7-9 the speed (20-120
  km/h). `calculateDifficultyScore` gives (4 - the class bits set) x 33.3 and 0 when the rider's class bit is clear;
  a path scoring 0 there is unusable at a fork. The other terms (each / 22): nearness, the speed rule, how few other
  computers use the path, the difficulty score, a shortcut bonus, a random term. There is **no fork probability**:
  nothing in a path's record weights the choice except these bits. Retail ARA1: 46 (easy, medium, hard; NoPref) on
  most paths, then 44, 40, 34, 36; the speed rule always NoPref.
- **A jump's argument** (`cComputer::checkForJumpEvent`): the approach speed in km/h from bit 4 up; bits 3-0 toPipe,
  toRail, isSpin, isFlip. 300 cm before the zone the computer brakes when more than 5 km/h over the speed and crouches
  when under it. Retail ARA1's 103 jumps: the speed's quartiles 64 / 77 / 85 km/h.
- **A speed zone's argument**: km/h (x 27.78 to cm/s); in the zone the computer brakes when more than 5 km/h over and
  crouches when under. Retail ARA1: 30-170 km/h.
- **A reset's point** (`cAIPath::getResetPos`): lo = hi = the rider's path position + 50. A `jump` zone over it only
  raises hi (used when lo equals the rider's position: never in practice); a `reset_zone_start` lowers lo to the
  zone's start, a `reset_zone_end` raises it to the zone's end. So a reset is moved only by reset zones (ARA1: 15
  starts, 34 ends). Stuck recovery (`eAR_Stuck`) comes only from the wipeout's `updateStuck`.

### 11.2 Code 100: a jump speed [I]

T3A passed Tricky's argument (184-471) as it was: SSX 3 read 11-29 km/h with the pipe / rail / spin / flip bits spread
over all 16 values (no take-off in Tricky's data is that slow, and those bits are not a flag field there: they take all
16 values with no pattern). Read as km/h x 5 (km/h = argument x 0.2, the flags clear), the 104 jumps on Garibaldi give
37-94 km/h with quartiles 69 / 80 / 84 against retail ARA1's 64 / 77 / 85: the importer writes `round(argument x 0.2) <<
4`. The factor is a fit of the distributions, not a decoded unit (the AI paths are too coarse to measure a take-off's
speed from the geometry: a ballistic fit of the path over each zone gave no consistent ratio). With the old arguments a
computer braked toward 11-29 km/h before every take-off; the race pace barely changed (COMPILER.md §9.3).

### 11.3 Code 105: a gap is a reset zone [verified: a race]

15 zones on 4 paths, 0-100 m long, 50-100 m above the terrain (§10.2). As a `jump` (T3A) a reset in a gap lands at the
path's point inside it (§11.1); the passive human of seed 3 looped there for good (path 27, 174-264 m; path 26,
341-441 m): a reset, a fall into the pit, a reset patch, every 80 ticks. As `reset_zone_end` the reset lands at the
zone's end, past the gap, as retail does with its 34 such zones: the same run finishes with 0 resets. Seven of the 15
have no span (start = end) and change nothing.

### 11.4 Group A's weight (extra 100) [I]

Garibaldi: 50 x 82, 100 x 3 (paths 20, 66, 80), 25 x 2 (87, 88), 80 (57), 20 (60), 0 (62). The weight reads like a
fork probability; SSX 3 has none (§11.1). Kept as 46 (every class, NoPref) except **0: attributes 0x20** (no class
bit: unusable at a fork; the speed-rule bits 2 keep NoPref). Variants that map 100 to a shortcut or 20-25 to hard only
were not needed: with the 46 default the computers' distances behind the leader and the best computer's spread match
retail's under the same seeds (COMPILER.md §9.3); rider 1 leading the passive runs is the rubber band
(`cComputer::setupWarp`: levels 2-5 slow down when far ahead of the human, level 1 has no glue), which retail shows
too when its human is slow.

### 11.5 Code 101: speed zones kept [I]

119 zones, 0-120 km/h (median 105), on the ground (§10.2): kept as km/h. The two with argument 0 have no span.

## 12. T6: every course world (round T6A, part 1, 2026-12-05)

*Importer version 6; COMPILER.md §10 has the compiler side, the budgets and the gates. All 11 course BIGs of the
user's disc (ALASKA ALOHA ELYSIUM GARI MEGAPLE MERQUER MESA PIPE SNOW TRICK UNTRACK; SSXFE is the front end) import,
validate clean (0 inside-out closed meshes) and compile F / R / S. Every fix below is a rule on the data, no per-track
code.*

### 12.1 Importer gaps closed

- **Known worlds:** the 11 BIGs' sha256 and titles (importer.py `KNOWN`, `WORLDS`); the light-page member's name
  truncates the code to 6 letters (`elysiu_L.ssh`, `megapl_L.ssh`, `merque_L.ssh`, `untrac_L.ssh`).
- **Untextured materials:** texture 0xFFFF (Alaska, Aloha, Elysium, Snow, Mesa x3) becomes IR texture -1, drawn
  untextured. Elysium's finish door is one (grey in the frames).
- **Scaled instances:** 20 instances (Aloha, Elysium, Megaplex, Merqury, Pipedream) have rotation rows of non-unit
  length. A uniform scale becomes the instance's scale; a non-uniform one is baked into a copy of the model and of
  its collision mesh (normals by the inverse transpose), one copy per (model, scale, record).
- **Patch extent:** Alaska's and Elysium's largest patches span over 200 m (Elysium 254 m): the validator's bound is
  now 500 m.
- **Sphere trees with `compressed` 0** (three on Merqury, one on Untracked) are valid: the bits are read in place
  (`bxSphereTree::Load`).
- **Face orientation by the stored normal:** 98 % of Tricky's collision faces store (b - a) x (c - a) and are
  re-wound for SSX 3 as before (§9.3); 114 faces on Snowdream and 26 on Untracked (flood lights, snow blowers, bridge
  rails, a tree) store the opposite and keep their order (`oriented_face`). Every face's SSX 3 normal is now its stored
  normal; this replaces a closed-volume rule tried first.
- **The SSH writer:** no "Buy ERTS" pad before a shape whose header already ends on 0x80 (Aloha's light pages,
  Elysium's and the Trick Tutorial's textures): all 33 SSH files of the 11 worlds rebuild byte-identical.
- **Event modes from the data:** free ride and freestyle on every course, race where a race line reaches a finish
  (all 11).
- **A reset trigger around the start positions is left out:** Snowdream's `Mdl_Trigger_ResetStart` encloses the
  gate; as a reset volume it reset every rider every 41 ticks until it left (the "out of bounds" banner in the first
  frames). No other world has one. Its Tricky rule (likely a rider riding back into the gate) is T5.
- **`check`:** observations that held on Garibaldi but are not import preconditions print `note` on other worlds
  (lanes above the terrain, patch flag bit 31, scaled instances, broken next / prev chains); the face claims take
  the stored normal's sign.

### 12.2 The record's i32 is a surface [verified: values; I: meaning]

The collision record's word at +12 (read as -1 in §9.3) holds a Tricky surface on 1 % of mesh records, never on
other methods: 1, 3, 5, 9, 10, 12, 13. Examples: Mesablanca's bridge deck 12, Snowdream's wooden bridges and shrine
roof 5, Snowdream's 23 `Mdl_Rock_CliffWall` 10, Elysium's finish door 13, Megaplex 1 / 5 / 13 (62 pieces). It is read
with the rails' table where that has the value (12 wood, 13 metal, 5 ice, 1 snow), else with the patch table (3
powder, 9 rock, 10 impassable): `object_surface`.

### 12.3 Ridden pieces' surfaces

SSX 3's ground test skips object parts with no surface (COMPILER.md §10.1). A mesh record's pieces take, in order:
1. the record's surface word, on every piece of the mesh;
2. else, for a piece mostly facing up (half its area within 45 degrees of up): the surface of the grind rails over it
   at its instances (a rail point within 1 m of the piece's box, up to 3 m above), by vote;
3. else surface 0 (snow_packed): the fallback, counted.

| World | Record word | Rails | Fallback 0 |
|---|---|---|---|
| Alaska | 1 | 0 | 0 |
| Aloha | 10 | 0 | 3 |
| Elysium | 9 | 2 | 10 |
| Garibaldi | 0 | 2 | 8 |
| Megaplex | 62 | 0 | 17 |
| Merqury | 123 | 3 | 28 |
| Mesablanca | 4 | 2 | 3 |
| Pipedream | 0 | 0 | 0 |
| Snowdream | 27 | 1 | 3 |
| Trick Tutorial | 0 | 0 | 0 |
| Untracked | 1 | 0 | 0 |

The PBD materials carry no terrain type (their fields are texture, colour, blend flags and flipbooks on every world).

### 12.4 Per world: what lands in `unsupported`

Every world: the LTG member, the patch flag word, the PBD's hash table and lights, the SSF effects (T5) and the
race-line events with no SSX 3 mapping (TRICKY.md §10.2: 1 on Pipedream and the Trick Tutorial, 6-14 elsewhere).
Besides:

| World | Patches / models / instances | Also unsupported |
|---|---|---|
| Alaska | 3,449 / 217 / 1,433 | AI event 102; hidden instances; model animations; particles; triggers; an untextured material |
| Aloha | 2,871 / 688 / 1,803 | AI events; hidden instances; animations; particles; triggers; an untextured material |
| Elysium | 4,268 / 820 / 3,643 | AI events; hidden instances; animations; particles; triggers; an untextured material (the door) |
| Garibaldi | 3,885 / 649 / 3,341 | as T2-T4 (§9.6, §10.3) |
| Megaplex | 730 / 511 / 1,110 | AI events x3; instance chains; hidden instances; animations; triggers |
| Merqury | 2,731 / 1,486 / 4,227 | AI events; instance chains; hidden instances; animations; particles; triggers |
| Mesablanca | 2,448 / 1,056 / 2,976 | AI events; hidden instances; animations; triggers; 3 untextured materials |
| Pipedream | 2,332 / 179 / 497 | an AI event; hidden instances; animations; triggers |
| Snowdream | 1,653 / 1,467 / 3,178 | AI events; instance chains; hidden instances; animations; triggers; the start reset trigger; an untextured material |
| Trick Tutorial | 351 / 29 / 571 | (only the common list) |
| Untracked | 4,117 / 131 / 1,131 | AI events; hidden instances; animations; particles; triggers |

## 13. T5: the behaviours the courses need (round T5A, 2026-12-05)

*Importer version 7, IR 1.3 (`behaviours.json`, IR.md §13), compiler 7 (the behaviour member version 2, COMPILER.md
§11). What each node does was read from the game's own code on the user's disc (SLUS_203.26, read only) and from the
SSF data; below are the rules as observed (formula, units, record fields) with the evidence, not the code.*

### 13.1 The effect stream and the node types [verified: data + the ELF]

- An SSF effect is a list of records (i32 type, i32 size, payload). Type 0 constructs a node whose word +8 is the node
  type; 4 waits (f32 seconds); 7 applies effect E to instance I (two i32: I, E); 13 resets the rider (§10.3); 21 runs
  a race event; 25 hides an instance; 2 is a particle, 8 a sound.
- A slot set has 7 effect indices: entry 1 runs on a rider's hit (the object's record needs the hit-report flag 0x20
  and a collision method), entry 0 at the world's start (the checkpoint tops' TexFlip).
- The node types, from the replay-node factory's switch (0x18f8a8; its case tree compares the type word from
  0x18f8cc): 0 Roller, 2 Debounce, 6 Counter, 7 Boost, 8 Timer, 9 Rail, 10 UVScroll, 11 TexFlip, 12 Fence, 13 Flag,
  14 Cracked, 15 LapBoost, 16 RandomBoost, 17 CrowdBox, 18 ZBoost, 19 UVScrollTexFlip, 20 MeshAnim, 21 TrickTrigger,
  22 Particle, 23 Movie, 24 TubeEndBoost, 256 AnimObject, 257 AnimDelta, 258 AnimCombo, 259 AnimTexFlip, 1001 Script,
  1002 Splinepath, 1003 Emitter, 1004 CollideEmitter, 1005 RailMan, 1006 Restore. Each SSF subtype's payload size
  matches its class's record constructor.
- The port runs the boosts (7, 15, 18, 24), the doors' AnimObject (as hide + no collision, §13.3) and the lap counter
  (§13.4). The other hit nodes (Roller 0, Fence 12, Cracked 14, MeshAnim 20, Particle 22, the AnimObject of non-doors,
  ...: decoration, crowds, the Megaplex bumpers and flippers) go to `unsupported` per world with their counts.

### 13.2 The boosts: Alaska's ForceWind, Megaplex, Merqury [verified: the ELF; data]

- **Boost (7)**, record: +12 i32 mode (1 in every use), +16 f32 seconds (the node's life after a hit, x 60 frames),
  +20 f32 rate, +24 f32 target speed in m/s, +28 f32[3] a unit direction in world space. Its update (0x140688) acts on
  each rider whose sphere overlaps the object's box; the apply (0x140838) adds dir * gap * rate / 60 to the rider's
  velocity (cm/s) when gap = target * 100 - v . dir is positive: the speed along dir closes on the target at `rate`
  per second, and nothing else changes. Mode 1 acts only while overlapping (the seconds do not extend it).
- **LapBoost (15)**: +12 rate, +16 target (m/s), +20 dir (Megaplex: 5, 25, up). Per rider it also centres the rider in
  the tube, damps the velocity (x 0.95 / 0.92) and picks one of three exits (0 when the rider is under 10 m above the
  box's bottom) for the TubeEndBoost.
- **ZBoost (18)**: +12 rate, +16 target, +20 dir, +32 f32 target height (world z), +36 f32 snap (cm). A rider in the
  box is caught (a per-rider byte) and, while below the target height, has its horizontal velocity zeroed and the
  boost applied; within `snap` below the target it is put at the target height. Megaplex's `Mdl_Endboost_Z` (target 0,
  snap 400,000) therefore moves the rider from the tube's bottom (z about -44,000) to the top in one frame.
- **TubeEndBoost (24)**: a Boost (+12 .. +36) with three exit directions (+40, 3 x f32[3]) and speeds (+76, 3 x f32:
  27, 35, 35 m/s), chosen by LapBoost's exit.
- Users: Alaska's 7 `Mdl_ForceWind_5000-5006` (box objects, rate 3-4, 45 m/s, directions from (0.98, 0, 0.20) to
  (0.6, 0, 0.8): up the basin's wall); Megaplex's conveyor, tube, exhaust and air-shaft volumes and the tube stack
  `Mdl_Endboost_Lap` / `_Z` / `_End`; Merqury's sand boosts.
- The port (pc/tracks/race.cpp): the same formula per AI tick (SSX 3's AI tick is 60 Hz, as Tricky's frame, so the
  rate is unscaled). T5A tested the rider's position inside the box grown by 150 cm; T5C ported LapBoost's rules
  (RECON_MEGAPLEX.md (private notes) 1.2); **round R2E** ports which riders a node acts on and ZBoost's catch: §23.

### 13.3 Elysium's door [verified: data; the animation from the PBD]

- The door, `Mdl_Elys_Door_5000` (instance 3851; record 25, flags 0x10a1, collision by mesh), stands across the race
  line about 50 m before the finish. Ten `Mdl_Trigger_iristrigger` boxes (instances 3808, 3811, 3812, 3833, 3835-3838,
  3865, 3866; record 740, flags 0x20, box method) carry slot set 35, whose hit entry is effect 99: a type-7 record
  [3851, 100]. Effect 100 is one AnimObject node (256) on the door: it plays the door model's animation, whose four
  leaves slide and turn open over 1.33 s (keys 0, 0.50, 1.00, 1.33 s).
- The same chain opens Megaplex's `Mdl_PinballDoor00` and `Mdl_Door_SmallIRIS` doors; Megaplex's bumpers, ramps and
  flippers, Aloha's kicker, Merqury's globe and subway trains and Mesablanca's bridge and cart start AnimObjects the
  same way but are not doors.
- The port: a door (an AnimObject target with "door" in its editor name: the data has no other mark of an opening)
  is hidden and loses its collision when a rider enters any of its triggers. The opening animation is a follow-up
  (an AnimObject behaviour; the four leaves are objects of one model, not instances). R2A2A: the animation is in the
  IR now (§17.4: the leaves slide 14 m apart in 1.33 s and stay open); playing it needs a world script (WSCRIPT §7).

### 13.4 Megaplex's laps [verified: the ELF; data]

- Race line 1 holds code 12 (argument 4) at 39,316 cm, 36 m before the finish (code 9 at 42,928). The game's
  race-line event code is the file's + 1. At the race's start (0x117008) a rider's lap counter (rider + 276) is set to
  4 when the course is 8 (Megaplex) and a line holds the lap code. Each pass of the marker shows HUD message 13 with
  the counter ("FINAL LAP" when it is 2, else "%d LAPS TO GO" with counter - 1) and lowers the counter; the finish
  counts only at 0. So a race is the start section plus three laps, and the finish line is crossed four times.
- The course wraps through the tube: line 1 ends at its bottom (z -47,207); `Mdl_Endboost_Lap` lifts, `_Z` moves the
  rider to z 0 and `_End` throws it out at the top, where line 0 starts (distance left 136,175 against line 1's -1,667
  at its end): a lap is 137,842 cm.
- The port's lap gate (COMPILER.md §11): the distance left carries the laps still to ride; the finish event fires on
  the last lap only.
- At the tube's top `Mdl_Resetzone_ABC_4000` (a 126 x 92 m trigger plane at z 34, reset effect) holds the lift's target
  (z 0): in the port a lifted rider resets there, once per lap, and the reset puts it at the top course's start
  (AI path 15), where line 0 begins: what `_End`'s throw would do, 0.7 s slower. Whether Tricky's rider meets the
  plane (its sphere against a zero-thickness plane; the port's volume is THIN, 150 cm, each side) is open.

### 13.5 Snowdream's surface 4 [verified: data]

- Tricky's surface 4 ("SlowPowderedSnow") covers 1-4 % of the race lines' length; 3 (powder) covers up to 39 % (the
  Garibaldi line). The mapping 4 -> SSX 3's deep powder stays (surfaces.py): the data has nothing better.
- The passive human's stop is not the surface: race line 3 dips to z -1,173 m about 590-630 m along it and climbs 13 m
  to -1,160 m by 650-660 m, over surface-0 patches, 140 m before the finish. A rider with no input enters the dip
  slower than the climb needs (13 m needs 16 m/s with no losses) and rolls back and forth; with input it rides out.
  Tricky's course has the same rise; no reset or boost object is there.

### 13.6 Moving hazards [verified: data]

- Megaplex's `Mdl_Pinball_DoorRotating_0` runs an AnimObject from its start entry (it turns the whole race) and resets
  a rider who touches it. Without the motion it is a fixed object across the pinball section's line: T5A's first
  three-lap races reset every rider there 75 times. It is the only reset object of the 11 worlds animated from the
  start; its reset volume is left out (`unsupported`), its collision stays.
- The Megaplex pinball doors (`Mdl_PinballDoor00`) are solid reset objects too: their reset volumes are tied to the
  door's toggle (COMPILER.md §11.1) and stop once it opens.

## 14. T5B: Tricky's take-off, the start lanes, the dead-end AI paths (round T5B, 2026-12-05)

*Importer version 8. The runtime side is COMPILER.md §12, and the IR field is IR.md §14.*

### 14.1 The take-off rules [verified: the ELF (round R1A), scratch runs]

- **The source.** Tricky's take-off, 0x1284e0 in SLUS_203.26, has neither of SSX 3's penalties (RECON_U.md (private notes) §1.4.1).
  The importer writes `rider_rules {early_takeoff_damping: false, vertical_takeoff_loss: false}` for every Tricky
  world, with provenance id `tricky:SLUS_203.26:elf:0x1284e0`.
- **Not pipe-specific.** The rules apply to every take-off on every Tricky course, as in Tricky. Tricky's data has
  no pipe tag because its code has nothing a tag would switch off (§1.1 there).
- **Other differences R1A found, kept as SSX 3's.** Each was measured in Pipedream's last pipe (COMPILER.md §12.5):
  - no steep take-back: no change (it acts only off ground with n.z > 0.36, never at a vert);
  - no terminal-velocity cap: at most 0.2 m with unlimited boost;
  - the 0.9 steep-wall blend: at most 0.2 m without boost.

### 14.2 The start lanes [verified: data and runs]

- **Tricky holds its riders at the lanes** through the countdown. There they stand on the snow, or on nothing:
  Alaska's floating gate (RECON_U.md (private notes) §2.5).
- **The port keeps each lane's height** when it is more than SSX 3's 100 cm ground reach above the ground. The lanes
  measured: Alaska's lanes 0-2, 24.4-25.3 m up; every other lane of the 11 worlds, within 35 cm below to 1 cm above.
  The importer writes the lanes as before; the rule is pc/tracks' (COMPILER.md §12.3).

### 14.3 Dead-end AI paths [verified: data]

- **The rule** is SSX 3's path switch and scoring (COMPILER.md §12.4): a dead end is a path with no other path to take
  within 50 m of the point 7.96 m past its end, with more than 2 m left. The importer extends a dead end that stops
  before the finish:
  - along the race line, at the path's own offset;
  - to 9.96 m past the finish.
- **The worlds.**
  - Trick Tutorial: 6 dead ends, 41-51 m before the line, all extended.
  - Untracked: 4 dead ends 75-236 m off the race line (712-2,418 m before the finish). These are side paths, reported
    in `unsupported` and not extended. Its computers' stalls may start there.
  - The other 9 worlds: none.

## 15. The sky above the band (round R4, 2026-12-05)

*Importer version 9 (`importers/tricky/worldconf.py`, `world_objects.py`). The runtime side is COMPILER.md §14, and the
IR field is IR.md §15. The finding answers RECON_U.md (private notes) §3 (U4).*

### 15.1 What Tricky draws above the band [verified: SLUS_203.26, read statically]

Nothing: it clears the frame to a colour of each world's own, and the open band (RECON_U.md (private notes) §3: +19.7 degrees at the
top on 9 worlds) meets that colour at its top ring. The chain (addresses in SLUS_203.26, sha256 494f94e0...):

- **The table.** 0x257dc0 fills 13 records of 148 bytes, one per world in the order of the world-name table at
  0x332f28 (28-byte entries, the code name at +16). Straight-line stores and one loop; the colour is s32 R, G, B
  (0-255) at +72, +76, +80.
- **The game module.** Its set-up, 0x17e148, allocates the table (1,924 bytes = 13 x 148) and calls the filler; 0x17e5f0
  copies the current world's record +72..+80, divided by 255, to the module's +92 (an RGB of floats).
- **Gaining focus.** 0x180d08 passes +92 to the graphics manager's vtable slot +104 (0x1e8e20: x 255 into +5924). The
  manager is the 88-byte class whose constructor stores its vptr at +16 (0x393610).
- **The frame clear.** 0x1e4350 fills the frame with +5924, alpha 0x80, before the world draws.
- **Leaving.** 0x17ecf4 sets black again, as SSX 3's cGame::loseFocus does.

The 13 colours (the importer reads them from the user's own executable, running the filler on a fake table):

| World | Clear | World | Clear | World | Clear |
|---|---|---|---|---|---|
| gari | 52, 115, 195 | aloha | 3, 8, 188 | trick | 0, 0, 16 |
| snow | 7, 0, 38 | pipe | 0, 0, 0 | alaska | 165, 201, 236 |
| elysium | 48, 38, 130 | untrack | 54, 119, 196 | ssxfe | 0, 0, 0 |
| mesa | 47, 39, 126 | megaple | 6, 22, 98 | | |
| merquer | 49, 56, 106 | bigair | 0, 0, 0 | | |

The reference PCSX2 screenshot of Garibaldi's finish showed a flat blue of about 40, 110, 210 above the band (read by eye
from a compressed image); the table gives 52, 115, 195.

### 15.2 The sky's light [verified: SLUS_203.26; the band check below]

- The sky node's render, 0x1c79e8, builds its own light matrix with 0x1ce140 (3 light colours and an ambient, x 128):
  no directional light (the colour block on its stack is zeroed) and an ambient of **1.992** (0x3ffef9db, 0x1c7a78) in
  R, G and B, alpha 1.0. On the 0x80 scale that is 254.976: the sky's vertex colour is 255, about twice the texels.
  (0x1c7a88's 0.08 goes to two of the manager's calls as an argument [G: not needed here].)
- T2 drew the sky unlit (0x80), so the band was half as bright as Tricky's and met the clear colour with a seam.
- **Check on the data:** the band's top-ring texels x 1.992 against the world's clear colour (46 vertices each):

| World | Top-ring texels x 1.992 | Clear colour |
|---|---|---|
| gari | 52, 116, 195 | 52, 115, 195 |
| alaska | 163, 199, 235 | 165, 201, 236 |
| megaple | 4, 20, 100 | 6, 22, 98 |

  Tricky's artists painted each band's top row to fade into its world's colour under that light; the clear colour and
  the ambient are one design.

### 15.3 What the importer writes

- `sky.json` `clear_colour` [r, g, b] (0-255) from the world's record, provenance `sky_clear` (id
  `tricky:SLUS_203.26:elf:0x257dc0`, with the chain above as evidence). The executable joins the origin members
  (path, sha256).
- Another revision of SLUS_203.26 (the sha256 differs) gets no colour, an `unsupported` entry, and the frame stays
  black.
- The sky instance's colours are 255, 255, 255, 0x80 (`SKY_AMBIENT`, from §15.2), not 0x80.
- **The sun and lens flares stay SSX 3's** on imported tracks (the user, 2026-12-05: an SSX 3 improvement worth keeping).

### 15.4 The dark PEEL billboards [verified: data and scratch runs; resolved in R2A2A, below]

- **A Tricky billboard is two instances** at one place with one matrix, the frame and the art (Garibaldi, IR indices):
  - the frame, `Mdl_Billboard_Event1` (model 3, `gari.ssh:0004`, opaque): a back plate at local y 88.8..95.8, sides,
    top and legs, and no front face;
  - the art, `Mdl_Billboard_EABig_Top` (model 53): one quad at y -21 that closes the frame's front (normal -y),
    material 58 on `gari.ssh:0065` (v 0..0.5: the green PEEL half; u -1..-0.01), and a cutout logo strip (material
    59, `gari.ssh:0066`). Garibaldi has 23 art instances (model 53) and 32 frames; the finish's pair is 3202 / 3203.
  - `Mdl_Billboard_Ad_A` (model 52, one quad, `gari.ssh:0064`) on `Mdl_Billboard_Event2` (model 2) is the same pattern
    [I: whether it is dark too was not checked].
- **The port does not draw the art model at all.** The dark grey panel is the inside of Event1's back plate (texture
  4's dark columns, u 0.33..0.56).
  - With Event1 left out of Race, the whole billboard is gone: nothing at the art's place.
  - No PEEL-green pixel in a whole Garibaldi race (every 200th frame) nor in every 10th frame to race tick 1,300.
- **Ruled out** (a scratch IR edit each; the race frame at the same tick byte-identical to the unedited run's):
  - the texture: material 58 on texture 67 (the warning signs', drawn elsewhere);
  - the model's alpha flag: the logo made opaque (model flags 0, as Event1's);
  - the geometry above its origin: the instances moved up to the art's centre (z + 1,786), the vertices down as much.
- **What holds:** the instances are in the race's compiled list (report `instances_ir`); the model is built in the
  host's model cache (SSX3_GFX_STATS: 0 bad batches, 0 colour mismatches); its instance colours are 255.
- **Next (R2a):** follow model 53's instances through the game's draw (the world view's instance list, then
  RenderModel) with a host counter by resource id, to find where they drop out.
- **Resolved (R2A2A): the compiler hid them.** The art instances use SSF record 70: flags 0xa1 (drawn, solid),
  method 2, a box. The compiler gave every hint-free box record retail's default InitFlags 0x200000 (COMPILER.md
  §7: retail's box records are hidden triggers). The game builds an instance's m_iFlags as high | high >> 16 | 2
  (cWScriptCacheEntry::resolve) and the world view lists only instances with bits 0 and 1 set
  (FrustumIntersector::AddAllInstancesInside / Crossing), so InitFlags bit 16 is the draw bit, and model 53 never
  reached RenderModel: a host counter by model RID (scratch probe) counted 0 calls for models 52 and 53 in a whole
  race, 7,433 (model 53, m_iFlags 0x210023) and 12,684 (model 52) after the fix.
  - The fix (compiler 11): a hint-free box record under a drawn instance gets 0x210000 (retail's own drawn box
    records carry it). Retail round trips keep their `init` hints.
  - Not only the billboards: every Tricky prop drawn with a box record was missing, 4,845 instances on the 11
    courses (Elysium 865 and Mesablanca 919 tree trunks, Snowdream 718 branches, Untracked 618 leaves, Alaska 549
    crowds and rail supports, the trick-multiplier gems everywhere, Garibaldi 326 with the billboards' art, ...).
  - Garibaldi's race, before and after: the tick logs identical (15,344 lines), the art drawn (PEEL, Kikomota, the
    event screens, the finish jumbotron): review/r2a2a/gari_billboards_before_after*.png.
- The tall yellow block is U5's trick-multiplier snowflake (static, not animated): not looked at here.
## 16. T5C: Megaplex's lap tube (round T5C, 2026-12-05)

*Importer version 10. The runtime side is COMPILER.md §13, and the IR fields are IR.md §16. The rules are
RECON_MEGAPLEX.md (private notes) §1.*

### 16.1 Reset meshes [verified: data, runs]

- `reset_volumes` (race.py): an object with method 1 (mesh) now exports its collision mesh's triangles in world space
  (the instance matrix) and a reach (150 cm for a trigger, 100 for a solid object). Sphere bodies stay boxes.
- Megaplex's `Mdl_Resetzone_ABC_4000` (volume 22) keeps its hole: its 15 triangles lie 9.5 to 78 m from the
  LapBoost box's axis, and none covers the axis.

### 16.2 The tube's behaviours [verified: the ELF, data]

- **LapBoost** (node 15) gets `lap`: the instance's world box bottom (z), its centre's x / y and the instance
  matrix's x axis in the horizontal plane. That is what 0x140b90 reads for its radius, nudge and exit choice.
- **TubeEndBoost** (node 24) gets `exits`: the record's three directions (+40, normalised) and speeds (+76, m/s x 100).
  Megaplex: 27, 35 and 35 m/s.
- **The lap gate** gets `marker_left`: the lowest distance left (on the race line) of the code-12 events, the lap
  marker. Megaplex: 3,612 cm, 36 m before the finish.
- **ZBoost's snap** decides its shape: a snap reaching the box's bottom (the tube's 4 km) keeps the box; a snap of 0
  (the air shafts) keeps T5A's column.
- T5A's `hold` (the port's stand-in for the centring) is gone.

## 17. The PBD's model animations (round R2A2A, 2026-12-05)

*Importer 11: `tools/tracks/importers/tricky/anim.py` (`anim.py --iso ISO check`, `anim.py --iso ISO show WORLD
MODEL`). The format is from the data (every block on the disc); the playback was read from the game's code on the
user's disc (SLUS_203.26, read only) and is described here as rules, not code.*

### 17.1 The block [verified, check: 205 blocks on 165 models of the 11 courses decode and re-encode]

- An object whose word +0x10 is non-zero (§9.2) has a block at that offset, counted from the object's entry:
  - +0x00 f32[3] the rest translation (cm), +0x0C f32[3] the rest rotation (degrees);
  - +0x18 u32 the channel mask (bit i = channel i: 0-2 translation x, y, z; 3-5 rotation x, y, z), +0x1C the channel
    count (the mask's bits), +0x20 the channel table's offset (0x24, after the header);
  - the table: a u32 offset per channel; a channel: i32 the segment count, u32 8 (its segments follow), then segments
    of 6 f32: c0, c1, c2, c3, start, end (seconds). Offsets count from the block's start; zeros pad it.
- **SSX 3's tAnimRecord, field for field** (rest values, mask, count, channel table; segments (a, b, c, d, start,
  end): MODELS.md §2, objects.decode_anim).
- No block uses channels 6 and up. Masks: 0x20 (rz only) 117, 0x8 19, 0x4 15, 0x1 13, 0x10 10, 0x3 8, 0x38 7, others
  1-4 each. The skies have none.
- A channel's segments are contiguous. 18 channels start after 0 (one frame, 0.033 s), 13 end before the model's
  length, none after it.
- The model header's +0x14 (§9.2's "60.0f on animated models") is the animation's length in 30 fps frames: 0.5 s to
  10 s on the disc.

### 17.2 Tricky's playback [verified: SLUS_203.26]

- **AnimObject (256; constructor 0x198810), the record:**

| Off | Type | Meaning |
|---|---|---|
| +12 | u16 | play type: 0 once (completes at the end), 1 cycle (wraps), 2 oscillate (reflects), others hold at the end |
| +16 / +20 | f32 | start / end in 30 fps frames (start -1 = 0, end -1 = the header's length); / 30 = seconds |
| +24 | f32 | rate in frames per second: each 60 Hz frame the time advances rate / 30 / 60 s (30 = real time) |
| +28 | f32 | the top of a random rate (0 = none) |
| +32 | f32 | a delay in seconds (x 60 frames). The disc's records hold the integer 1 (a denormal): no delay |
| +36 | i32 | non-zero: a random start time |
| +40 | i32 | 4 plays backwards (the step negated); Megaplex has 3 everywhere |

- Signals (0x199850): 1 sets the delay (seconds x 60 frames), 4 sets the time (frames / 30) when inside start..end.
- **The update (0x199058):** the delay counts down first; then the time steps; past an end, once clamps and completes,
  cycle wraps by the overshoot, oscillate reflects and reverses; then each animated object's frame is evaluated at the
  time. SSX 3's cAnimObjectNode has the same types and the same / 30 (animobject.h).
- **The frame (0x1cb300):** per masked channel, the segment holding t (start <= t < end, else the next one or a
  search from the first) and its cubic ((c0 t + c1) t + c2) t + c3 at the **absolute** time, clamped to that
  segment's start..end: a channel holds its end values outside its segments. Unmasked channels keep the rest value.
- **The mesh frame (0x1cb498):** the matrix SSX 3's cMeshAnimFrame::update builds (translation 0-2; the X-Y-Z Euler
  matrix of minus channels 3-5, degrees to radians). It replaces the object's local matrix, times its parent's
  (0x199440), as SSX 3's makeAnimMats.
- **A quirk:** the frame's set-up (0x1cb0d8) stores the rest rotation x pi / 180 and the mesh frame converts it again,
  so an unanimated rotation channel turns by rest x pi / 180 degrees. Every such rest on the disc is below 4e-8
  degrees: invisible. The importer keeps the rule anyway.
- **The end of a once animation (0x13a980):** the node runs the object's slot-3 effect when it has one and stays,
  holding its last frame; otherwise it is deleted and the object's flags are restored [I: the object then draws at
  rest]. Elysium's door has an empty slot-3 effect: it stays open.

### 17.3 Into the IR (anim.py; IR.md §17)

- Node k = object k. `anim`: the rest translation; the rest rotation (an unanimated one x pi / 180, the quirk); the
  channels' segments verbatim (the mask's bits as the channel index). `anim_time` = header +0x14 / 30.
- Tricky's clamp in SSX 3's form: a channel starting after 0 gets a constant segment holding its start value from
  0, one ending before the model's length a constant segment holding its end value to the length (SSX 3's
  cAnimFrame::update evaluates the nearest segment unclamped).
- No animated model has a non-uniformly scaled instance (the compiler's scaled variants copy the anims as they are).

### 17.4 The checks (the data's keys, `anim.py show`; time in s: value)

| Model | Keys | What it does |
|---|---|---|
| Megaplex 292 `Mdl_DynAnim_PillarMiddle` (26) | tz 0: 0, 0.68: -902 cm, 9.36: -898, 9.94: -4, 9.98: +10, 10: +1.7 | once, rate 30, from the bumper buttons 0.2 s apart: the pillars (5.5 m barriers on their bases) **sink 9 m** in 0.68 s, stay down 8.7 s, come back up with a 10 cm bounce. R2A1's "rise" was a guess |
| Megaplex 57 `Mdl_PinballDoor00` | 8 leaves, tx / ty +-150 or +-250 cm diagonally out at 1.23, held to 8.84, back at 10 | the door opens for 8.8 s and closes again: the animation is the close rule (RECON_MEGAPLEX §2.3) |
| Megaplex 190 `Mdl_Door_SmallIRIS` | 6 blades, rz 0 -> 60 deg at 0.68, held to 9.36, 0 at 9.94 | the iris opens for 8.7 s |
| Megaplex 322 gem (and every gem model) | rz 0 -> 359.6 deg in one 2 s segment | its start entry: cycle at rate 45, a turn every 1.33 s |
| Elysium 605 `Mdl_Elys_Door` | leaves 3 / 4: tx +-1,408 cm in 0-0.5; leaves 1 / 2: tz +-1,413 cm in 0.5-1.0; length 1.33 | once; the empty slot-3 effect keeps it open |

### 17.5 The proof (scratch; Linux lockstep, autopilot race, 6 riders)

- R2A1's Megaplex with its 49 scripts (`wscript.py inject`) on this importer's IR: the pillar nodes' time runs to 9.1 s
  by race tick 1,800 (anim_time 10 s); the pillars sink: review/r2a2a/megaple_pillars_plain_vs_anim.png (plain
  and scripted frames 1,680-2,076).
- `SSX3_SYNCTEST=8` on it to race tick 2,400: 2,392 rollbacks, 0 failures. `classic_check.sh` on the build:
  identical (3,000 race ticks). The delivery changes no binary (tools only).
- Open: the scripts themselves (WSCRIPT §7: an importer of the node chains); an instance's box is its rest geometry's,
  so a moving part can be culled with it [I: not seen].

## 18. The effect chains as SSX 3 world scripts (round R2A2B, 2026-12-05)

*Importer 12: `tools/tracks/importers/tricky/scripts.py`. The IR chunk is IR.md §18, the compiler's side COMPILER.md
§15, the script format WSCRIPT.md. The rules were read from the game's code on the user's disc (SLUS_203.26, read
only) and are written here as rules, not code; each maps onto one of SSX 3's own nodes or modifiers.*

### 18.1 What runs a chain [verified: the ELF, data]

- An instance's SSF entry has effect slots: slot 0 runs when the world starts, slot 1 when a rider hits it. A hit on an
  object that has a node goes to the node's hit handler (0x13bd40) unless the node's virtual +100 says it is busy;
  without a node, a script node (type 1001) is made on the object from its slot-1 effect.
- Effect records (the record's first word): 0 make a node (+8 the node type, its fields after it), 3 a signal (i, f)
  to the current node, 4 wait f seconds, 5 a conditional wait, 7 apply effect E to instance I, 2 particles, 8 a
  sound, 13 a reset, 14 a pickup, 21 a race event, 25 hide. The node factory's jump table is at 0x36b7e0.
- The hit-only trigger boxes (Megaplex's buttons, Elysium's `Mdl_Trigger_iristrigger`) are undrawn instances whose
  collision record is a box and whose slot 1 reports hits.

### 18.2 The nodes and their SSX 3 counterparts [verified: the ELF]

- **TexFlip (11)**: ctor 0x142e90, vtable 0x36cf58, update 0x1430b8, signal 0x1433d8. Record: +12 the start frame
  (-1 random), +16 backwards, +20 fps, +24 the duration in s (x 60 frames; at the end the node's end virtual +176 runs
  with 1, 0x13a980), +28 the mode (0 sequence, 1 / 2 random slow / fast). -> `MakeObject` + `AddTexFlip` (Type =
  mode, StartId, Dir, Speed = fps); the duration -> a `MakeDebounce` Time on the same instance.
- **UVScroll (10)**: ctor 0x141ff0, set-up 0x1421a8, update 0x1422e0. Record: +12 the mode, +16 u and +20 v per 60 Hz
  frame (added at each update), +24 TimeOn, +28 TimeOff, +32 the duration in s. -> `MakeObject` + `AddUVScroll`
  (UScroll, VScroll, TimeOn, TimeOff) unchanged: SSX 3's modifier also adds them per tick.
- **AnimObject (256)**: ctor 0x198810, signal 0x199850. Record: +12 Type, +16 / +20 the from / to frame, +24 the speed,
  +28 the speed range (the same `AIrangernd` form as SSX 3's, 0x23d560), +32 below, +36 random start, +40 = 4
  reverse. -> `MakeAnimObject` field for field.
- **AnimDelta (257)**: ctor near 0x199d10, vtable 0x38c558, signal 0x199eb0 -> `MakeAnimDelta`. **AnimCombo (258)**:
  AnimObject's record and +44 from2, +48 to2, +52 rate2, +56 stop (13 words) -> `MakeAnimCombo`.
- **Debounce (2)**: +12 the time in s -> `MakeDebounce` Time. **State (5)**: +12 2 dead, 4 restore, 0 none ->
  `MakeDead` (SSX 3's Type 0 / 3 / 1).
- **Signals.** TexFlip: 1 speed, 2 frame = ceil(f) for 0 <= f < 9, 3 next frame (wraps to 1), 4 a flag; others go to
  the base signal 0x13aa48 (7 / 8 clear / set flag 0x800). SSX 3's cTexFlipModifier has the same three as 300 / 301 /
  302. AnimObject: 1 delay (x 60), 4 time (/ 30); AnimDelta also 2 = add f / 30 to its delta (SSX 3's 140). Mapped:
  `SIGNALS` in scripts.py.
- **+32 is not a delay.** The ctor stores it x 60 (frames) at the node's +24; a counter at +28 is loaded from it
  (0x198af8, 0x198f0c) and counted down by 0x199030, and the update applies no wait from it [I: a hit lockout]. On the
  disc it is the integer 1 (a denormal float) in all 290 animation-node records (256-258) of the 11 worlds.
  R2A1's first scripts read it as a start delay; a chain's start delays come only from its waits (record 4),
  which become SSX 3's `Signal` 100 (SetDelay, seconds).

### 18.3 The translation (scripts.py) [verified: Megaplex runs, COMPILER.md §15.4]

- A chain is walked with a clock: waits add to it, each make after a wait > 0 gets `Signal` 100 with the clock, an
  apply (7) recurses on its target with the same clock, signals map through the current node's type (or the target's
  slot-0 node), a hide becomes `HideInstance`. Particles and sounds are left out and counted (R2c); anything else
  leaves the chain out (`unsupported`, with the reason).
- Slot 0 chains become focus scripts (SSX 3 builds them when the rider nears the instance, as its own props do);
  slot 1 chains of trigger boxes become collide scripts of the (hidden) trigger. Equal bodies are shared.
- **Checks from the models.** An animation node needs a model with an animation (else Tricky's node has nothing to
  play: Megaplex's `Mdl_BigFanAnim_C` / `_D` and `Mdl_Pinball_DoorMain` have 0-frame blocks, 42 chains); a TexFlip
  needs a material with a flipbook and at most 8 materials (cTexFlipModifier's MaterialRecords[8]).
- **The flipbooks** (the PBD's counted lists) become each course material's `flip` (IR texture indices); frame 0 is
  the material's own texture in every world [verified: data].

### 18.4 Per world (importer 12) [verified: validate]

| World | Scripts | Bound instances | Hidden triggers | Main props |
|---|---|---|---|---|
| Megaplex | 86 | 277 | 76 | 113 chute rings, 48 bumper buttons, gems, iris / door / flipper / fan buttons |
| Aloha | 22 | 199 | 4 | gems, penguins, signs, fan blades, `Mdl_BarrierDynamic_SideToSide` (AnimCombo) |
| Garibaldi | 12 | 239 | 23 | gems, signs, scrolls |
| Alaska | 13 | 177 | 11 | |
| Elysium | 13 | 194 | 21 | gems, signs, the iris trigger -> `Mdl_Elys_Door_5000` |
| Merqury | 16 | 359 | 3 | |
| Mesa | 13 | 146 | 9 | |
| Pipe | 3 | 72 | 0 | |
| Snow | 14 | 129 | 9 | |
| Tricky | 2 | 8 | 0 | |
| Untracked | 1 | 3 | 0 | |

- The gems spin (their AnimObject cycle); which modes show them is R3's (RECON_MODES.md (private notes)), unchanged here.

### 18.5 What stays outside the scripts

- In pc/tracks (no SSX 3 script equivalent): Cracked, LapBoost, ZBoost, TubeEndBoost, the reset volumes. A door whose
  opening is now scripted keeps a toggle with the action `anim` (COMPILER.md §15.5): its reset volumes are off while
  its animation runs. All 6 doors with reset volumes (Megaplex's 3 `Mdl_PinballDoor00`, 3 `Mdl_Door_SmallIRIS`) end
  at rest (their 10 s blocks: open by 1.23 s / 0.68 s, closed again by 10 s); Elysium's door stays open (1.33 s) and
  has no reset volume [verified: data].
- Unsupported (counted per world): Flags (13), Movie (23), CrowdBox (17), MeshAnim, particles (2), sounds (8), resets
  (13), pickups (14), race events (21), record 17 / 18, State 2 after a wait (Elysium's 56 chains).
- **The crowd (U3).** Not a TexFlip: Garibaldi's `Mdl_4x4_people` has 16 materials whose flipbook is -1, and its node
  is CrowdBox (17: factory case 0x13cda0, a 0x104-byte node, ctor 0x145b28, set-up 0x145c00). It needs CROWD.SSH's 16
  images imported as textures and the material -> image rule of 0x145c00 (not read yet); if the node swaps images over
  time, a flip table per material, and a model of 16 materials is over AddTexFlip's 8 (split the model or pc/tracks).
- **Re-hits [I].** SSX 3 keeps a running AnimObject when a script asks for the same node type again (checkActiveNode:
  makeActive, no restart); Tricky's hit handler restarts its node. A button hit again within a pillar's 10 s does not
  restart the pillar in the port.
- **Out of focus.** SSX 3's cDebounceNode::loseFocus deletes the node; an AI rider hitting a trigger far from the
  camera can re-run its chain within its debounce (Megaplex: twice within 11-20 ticks). SSX 3's own triggers behave
  so; it is deterministic.

## 19. Per-mode objects: the LTG's gem tail, patch flag bit 31, rails (round R3, 2026-12-05)

*Importer 13 (IR 1.8, compiler 13; RECON_MODES.md (private notes) has the evidence from SLUS_203.26, §9 the plan, §10 the user's
decisions). Tricky shows its trick-multiplier gems and the yellow metal ramps in Showoff only; the port's `_R` and `_F`
worlds now leave them out.*

### 19.1 The LTG [verified: round trip and claims on all 11 courses and SSXFE]

- `ltg.py` decodes and re-encodes `<world>.ltg` byte for byte (its docstring has the layout). The cell record is 84
  bytes (RECON_MODES.md (private notes) §3.1 said 76: its +56 offset is the sub-cells', which start at +84). Each list kind is laid
  out sub-cell by sub-cell, kinds in order (patches, models, splines, lights inside, lights crossing, particle models);
  the cell's counts are the sums and its offsets the kinds' starts.
- The lists index the PBD: patches, instances, **segments** (not splines: Garibaldi's spline list reaches 541 of 542
  segments, 169 splines), lights and particle instances (`check` claims each range).
- A sub-cell's model list: its first `models` entries are drawn in every mode, the rest (the gem tail) in Showoff
  only. On every course the two parts are disjoint, list every PBD instance, and the tail is exactly the `Gem_*`
  instances (a `note` claim and the import's summary, `showoff_only_gem_names`; the rule is the LTG, not the names).

### 19.2 The rules (importer 13)

| Object | Rule | IR |
|---|---|---|
| An instance in a gem tail (not in any models part) | `modes &= 4` (freestyle) after the SSF's mode lists | instance `modes`; provenance `modes_from: ltg` |
| A patch with flag bit 31 | Showoff only (SLUS_203.26: the patch draw 0x2008f8 and the terrain query 0x25aff8 skip it outside game modes 3 / 5) | patch `modes` 4, every other patch 7 (IR 1.8) |
| A rail (spline) | rule A, the user's (RECON_MODES.md (private notes) §10): grindable where drawn. The box rule (§9.5) sees the gem tail's modes too | rail `modes`; provenance `modes_from: instances` |

- The patch flag word is 0x29 on every patch of the 11 courses, with or without bit 31 (`check` claims it); the
  `unsupported` entry for the word is gone and comes back per world only if another value appears.
- `check`'s old note "bit 31 <=> surface 18" is replaced: bit-31 patches are surface 18, and 19 on 20 of Elysium's.

### 19.3 Per world [verified: import, validate, compile]

| World | Gem tail (Showoff only) | Bit-31 patches | Rails Showoff-only (of them by name) | Importer 12 (by name) |
|---|---|---|---|---|
| Alaska | 76 | 4 | 41 (33) | 41 (33) |
| Aloha | 34 | 8 | 50 (16) | 50 (16) |
| Elysium | 77 | 64 | 70 (25) | 70 (25) |
| Garibaldi | 157 | 60 | 66 (20) | 66 (20) |
| Megaplex | 38 | 0 | 0 | 0 |
| Merqury | 332 | 4 | 76 (43) | 76 (76) |
| Mesa | 285 | 4 | 45 (24) | 45 (45) |
| Pipedream | 62 | 0 | 0 | 0 |
| Snowdream | 188 | 138 | 98 (13) | 98 (89) |
| Trick Tutorial, Untracked | 0 | 0 | 0 | 0 |

- **Rule A changes no rail's modes.** RECON_MODES.md (private notes) §6 counted 130 splines newly Showoff-only (Merqury 33, Mesa 21,
  Snowdream 76) against the box rule alone; the name fallback (§9.5, `Spline_RailMetal_?ShowOff_N`) had already made
  all 130 Showoff-only. They now take it from the gem tail's rail models (`modes_from` name -> instances); `rails.json`
  is byte-identical to importer 12's on all 11 courses. 174 rails keep the name as their evidence.
- No gem-tail instance is hidden in Showoff by the SSF, so none is dropped (instance counts as importer 12).

## 20. Hit effects: Cracked, MeshAnim, State, Counter (round R2B, 2026-12-05)

*Tricky's ELF (SLUS_203.26, read only); rules described with their addresses, no code transcribed. The node factory
0x13c5d0 (jump table 0x36b7e0) builds a chain's nodes: a current node of type 5 (dead) blocks any new one; the same
type while busy gets the busy virtual (+112); MeshAnim (20) is handed the old node. A node's contact is the script
node's +80 (the collide info) for Cracked always and for MeshAnim when +208 is set (a chain run by a hit), else none.*

### 20.1 The contact [verified: the ELF; SSX 3's matched C]

Tricky's rider-versus-static-objects test (site 0x125230 in 0x125088; the rider in $18, its velocity at +336) builds
the contact handed to the hit chain: +0 the position, +16 the normalised velocity (Direct), +32 the contact normal,
+48 the closing speed -(n . v), signed. With the rider in state 2 (rider +1060; [I] on the ground) the normal is first
flattened against the ground normal (rider +672), with no guard for a normal that flattens to nothing. Two other sites
fill the same struct: 0x10ea74 (+48 = |v|) and 0x1253ac (moving animated objects, +48 = n . v). This is SSX 3's
tCollideInfo {Pos, Direct, Reflect, Vel}, which cRider::checkObjectCollisions builds the same way, except that SSX 3
clamps Vel to >= 0, measures it against the object's own velocity and guards the flattening (a flattened normal
shorter than 0.001 becomes the ground normal).

### 20.2 Cracked (14) [verified: the ELF]

- **Constructor 0x145458** (696 bytes, type 14, vtable 0x36cbd8): +52 the lifetime in frames, trunc(record +12 x 60)
  (-1 s: none); +60 the strength, record +16; +56 the cooldown, 30. An embedded TexFlip at +64 (init 0x142ac8, set-up
  0x142af0 with start frame -1). It then calls the hit 0x145808 directly with the contact that made it: **the first
  contact always counts.** Object flags: &= ~2, |= 4.
- **Hit 0x145808**: with strength > 0, strength -= |(Direct . Normal) x Vel| x 0.036 (0x3d1374bd: cm/s to km/h), and
  the cooldown is set to 30. So the loss is (v . n)^2 / |v| x 0.036: the normal part of the speed, weighted by how
  square-on the hit is. **The hit virtual (+144, 0x1457e8)** calls it only while the cooldown is 0.
- **Update (+16, 0x1455a0)**: the cooldown counts down; the lifetime counts down and at 0 runs the end virtual (+176,
  0x1456c0) with 1; otherwise at strength <= 0 it runs slot 4 (0x25fe78(0x346488, obj, 4)): no slot, makeThisDead
  (0x13abf0); a slot, a script node (0x13b8c0, 240 bytes, mode 3, no contact) runs that chain: **the break**.
- **Signal (+192)**: 1 sets the lifetime to f x 60, 2 the strength to f. Serialisation (+64, 0x145888): 20 bytes from
  +44. Lose-focus (+184, 0x145740) and the end restore the flags and delete the node only when the lifetime >= 0.
- **The look: TexFlip set-frame 0x142c78 (start -1).** n = the first flipbook material's frame count; n < 3 gives
  frame 1, more a random 1..n-1. Megaplex's pane (IR model 94) has one material with a 2-frame flip [50, 69]: frame 1
  always (the cracked texture). SSX 3: `AddTexFlip` StartId 1, Speed 0 (cTexFlipModifier::update returns while
  Speed <= 0), so the frame stays.
- **On the disc:** only Megaplex's 20 `Mdl_Glass_Pane` (lifetime -1, strength 5 km/h). Slot 1: Cracked + sound 65.
  Slot 4: sound 64; State 2 on the pane; State 2 on its `Mdl_Glass_Surface` (solid, not drawn, 20 cm above the pane:
  the glass the rider rides on); MeshAnim (Type 0, Drag 0.05, Life 2 s, Disperse 800 / 800 / 900, VelScale 1) on its
  junk twin (`Mdl_Glass_JunkA-D`, not drawn, no collision).

### 20.3 MeshAnim (20) [verified: the ELF; SSX 3's matched C]

- **Constructor 0x1466b8** (1760 bytes, vtable 0x36c938). Record: +12 Type, +16 Drag, +20 Life in s (x 60 -> +52),
  +24 / +28 / +32 a start velocity in the instance's frame (turned by its matrix when non-zero), +36 / +40 / +44
  Disperse, +48 VelScale. InitVel = (Vel == 0 ? Direct x |Vel of the contact| : matrix x Vel) x VelScale. Object
  flags &= ~2, |= 4.
- **Init 0x146f40**: per mesh, a spin of (rand x 8 + 2) / 60 rad a frame (2-10 rad/s, mean 6) and a velocity InitVel /
  60 plus (+-Disperse.x rand, +-Disperse.y rand, +Disperse.z rand) / 60.
- **Update 0x147230**: gravity -16.333 a frame (-980 / 60) times the drag. At the end of its life: Type 1 stops drawing
  and keeps the node; other types run the base end (0x13a980: slot 3 if the object has one, else the flags restored
  and the node deleted: the twin hidden again). No fade.
- **SSX 3's cMeshAnimNode** (src/object/instanceman.cpp) is the same algorithm: InitVel = data Vel + Direct x |Vel| x
  VelScale; the spin AngVel x rand(0.5, 1) degrees a second; at its expire Type 0 makes the twin dead (hidden, no
  collision), Type 2 deletes the node, others stay. Mapped field for field (`MakeMeshAnim`), Type 0 -> 0 and 1 -> 1,
  AngVel 458.37 deg/s (8 rad/s: SSX 3's rand(0.5, 1) then gives Tricky's mean of 6 rad/s; the spread is 4-8 rad/s
  against Tricky's 2-10). FadeTime stays at its default (-1: none, as Tricky). A start velocity or a delayed MeshAnim
  is refused (none on the disc).

### 20.4 State (5) [verified: the ELF]

0x13ac88 (table 0x36b0d0): arg 0 deletes the node and restores the flags (upper half), bit 2 set; arg 1 runs the end
virtual with 1; arg 2 makes a DeadNode unless already dead; arg 3 as 2 plus flag 0x800; arg 4 a RestoreNode (type
1006), kept if dead or restoring. **DeadNode** (ctor 0x13af38, 44 bytes, type 5, vtable 0x36b2a8): flags &= ~0xf0,
&= ~2, |= 4 (| 0x804 with the arg); its update, end (+176), lose-focus (+184) and signal (+192) are empty stubs
(0x17dcf8, 0x13b6e8, 0x13b6e0, 0x13b6d8). **A dead pane stays dead for the event**: nothing removes a DeadNode (no
remover found [I]; the factory refuses any node on a dead object). The base lose-focus 0x13a928 restores the flags and
deletes the node; makeThisDead 0x13abf0 deletes the node and makes a DeadNode. SSX 3's `MakeDead` Type 0 (cDeadNode:
permanent, the dead bucket) and Type 3 (cRestoreNode) are the same pair (STATE_DEAD in scripts.py).

### 20.5 Counter (6) [verified: the ELF; SSX 3's matched C]

Constructor 0x13b0b8 (60 bytes): +52 the count left (record +12, u16), +54 the levels seen, +56 a lifetime (record +16
x 60; 0 on the disc). Signal 0x13b2f0: the level bit is 1 << (f - 1) for f = 1..10; signal 1 counts once per level,
2 counts in order (level 1, or the previous level's bit set), 3 always counts; a count takes 1 off while > 0. Update
0x13b178: at 0 it runs slot 4 (0x13d538), its output, then the end virtual with 0. SSX 3's cCounterNode is the same
(signals 500 / 501 / 502; at 0 it expires and runs the instance's expire script). No retail SSX 3 world script uses
`MakeCounter`. **Pipedream:** `Mdl_Target_Stands_1001` holds a Counter of 24 (slot 0, its focus); each of the 24
`Mdl_Target_Glass` (a drawn box, hit-reporting) runs, when hit: State 2 on itself, MeshAnim (Type 1, Drag 0.03, Life
5 s, Disperse 900 / 900 / 400) on its `Mdl_Target_Glass_Break` twin, and signal 3 level 1 to the stands. **The
output (the stands' slot 4) is the show:** sound 82, then the stands' fire emitters (`Mdl_FireEmitter_1..N`) lit one by
one 0.2 s apart (a particle record each). Sounds and particles are R2c's; until then the output script is empty and
nothing is bound to it, though the Counter counts.

### 20.6 In the port (importer 14; COMPILER.md §17) [verified: Linux lockstep runs]

- **What reaches the pane.** SSX 3's static-object test (cRider::objectIntersect, the rider's sphere tree) stays
  above the ground: in a Megaplex race the human rode over pane 19 for 98 ticks, 0-30 cm above its plane, and the test
  listed no hit at all (neither the glass surface nor the pane). Tricky's rider sphere (rider +1136) reaches the pane
  20 cm under its surface when a jump lands on it. The port takes the landing on the surface (cAirMotion::resolve's
  touchdown) as the pane's contact, with the air contact Tricky builds then (no flattening): the surface's normal
  (parallel to the pane's) and the closing speed. On the ground Tricky flattens the normal against the ground normal,
  so a rider sliding along a pane takes ~0 off it in both games (the port's one object-test contact on a pane: 0 km/h).
- **Measured** (Megaplex `_R`, autopilot human, seed 1): the human lands on pane 19 at 3.9 m/s closing, |dir . n|
  0.24: 3.40 km/h, strength 5 -> 1.60, the pane cracks; AI 2 lands on it later (2.72 km/h) and breaks it; AI 4 drops
  onto panes 6, 7 and 8 at 30 m/s (99-106 km/h) and breaks each at once. The broken pane and its surface are dead
  (no drawing, no collision): the rider falls through to the floor below, as in Tricky. 4 breaks per race.
- **Elsewhere** importer 14's MeshAnim and hit meshes reach five more worlds (the chains were refused before): Alaska's
  icicles (172 chains, their chunks), Aloha's pylons, fan blades, shortcut covers, tiki teeth, billboard lights,
  penguins (151), Merqury's road barriers, shatter windows, glass overpass panels and shield walls (187), Mesa's burnt
  branches, wooden fences and hole covers (73), Pipedream's targets (26). Hit-mesh records: Megaplex 20 `behaviour`
  (the panes) and 7 `script`, Merqury 33, Aloha 6, Alaska 4 `script` (their collide scripts run on a hit, flag 2).
- **Pipedream's targets [open].** The 24 `Mdl_Target_Glass` are flat boxes (17 cm) flush with the floor of the
  Showoff area, 36 m or more from any race path. A free ride warped onto each of them registers no hit (the Counter
  stays at 24, scratch diagnostic), even with the boxes raised 70 cm in a scratch IR: SSX 3's sphere test does not
  reach a floor-flush object, and a drawn box trigger may not report through it either. The scripts (each target:
  `MakeDead`, `MakeMeshAnim` on its twin, `Signal` 502 to the stands; the stands: `MakeCounter` 24) compile and round
  trip. Next: a floor contact for hit-only objects under the riding surface (Tricky's rider sphere reach, rider
  +1136, to read), and a look at the drawn box trigger's path.

## 22. Course sounds: the banks, script sounds, hit sounds (round R2C, 2026-12-05)

All read in SLUS_203.26 (described, not transcribed) and the disc's data, at convert time; nothing of the disc in git.
Importer 16 `sounds.py`, IR 1.11 `sounds.json` / `sounds.bin`, compiler 16 `sndmember.py`, host `pc/tracks/sounds.cpp`.

### 22.1 The banks [verified]

- `DATA/CONFIG/BANKS.INF` names each course's banks by key; 0x2113b0 maps the keys to bank slots: MAIN 0, BOARD 1,
  BANK 2 (the course bank), CROWD 3, TRICKY 5; SWAP banks are the one-patch loops. Sections match the world code as a
  prefix (MEGAPLEX / megaple, MERQUERY / merquer, UNTRACKED / untrack).
- The banks are in `DATA/AUDIO/AUDIO.BIG` (BIGF). **The format is EA's BNKl version 5, SSX 3's own**
  (`include/ealib/sballoc.h` BANKVER5): `BNKl`, u8 5, u8 0, u16 patches, u32 hdrsize, u32 spusize, u32 iopcpusize,
  then per patch a self-relative u32 offset to a `PT` header (or 0). A PT header: `PT`, u16 5, then (tag, length,
  big-endian value) to 0xFF; 0xFC / 0xFD / 0xFE are one-byte markers. Seen: 0x06 volume, 0x07 pan [I], 0x0B, 0x0E,
  0x11, 0x80 2, 0x82 channels, 0x84 rate (16 kHz), 0x85 samples, 0x86 / 0x87 loop, **0x88 / 0x89 the channels' sample
  offsets from the file start**, 0x8A. Tricky's course banks hold PS-ADPCM in the sound-memory section (spusize);
  SSX 3's retail world banks (world type 20, slots 0 / 1) hold MicroTalk-sized data in main memory (spusize 0).
- Course banks have 13-39 patches of up to 113; several patches share sample data (same 0x88).

### 22.2 Script sounds (effect record 8) [verified: 0x2165c8, 0x226dd8]

Bank 2's patch = the record's id, a one-shot voice at the object's matrix position, both 3D radii 30 m (SSX 3's
`cSSXAudio::WorldSound`: 300 m and a map to a maximum of 80), the closest camera, skipped while the object is in the
play history (counter + 50). Id 122 has a special case when a global state is 4 (Merqury, not ported). Uses on disc:
82 (10 courses), 83 (Mesa, Snowdream), 64 / 65 (Megaplex glass), 64 (Pipedream), 43 / 64 / 122 (Merqury); Mesa and
Snowdream wait up to 0.6 s and Merqury 2.71 s before some. SSX 3's scripts have no wait: the importer writes
`PlayAudio SoundId = patch | frames << 8` and the host queues the delayed ones.

### 22.3 Hit sounds: the ADL member [verified: 0x22a518 / 0x22a5f0, 0x216c50, 0x22d508, 0x22d8a8, 0x20d928]

- `<world>.adl`: u32 0, f32 1.0, u32 n, n x (u32 name hash, u32 offset), then records. The load resolves each hash
  through the PBD's hash table (its first sub-table: n_instances x (hash, instance index); the second is the lights')
  with a binary search (0x2550c8) and stores the entry at instance +244; unresolved hashes are skipped.
- A rider's object test (0x125268, 0x12572c, 0x1264dc, 0x10eac0; 0x13f5a0) calls 0x216c50: with an ADL entry, a
  camera within 40 m of the rider and the object not in the play history, the record's first word is a sound id ->
  0x22d508 -> 0x22d8a8 (bank, patch) -> a voice at the rider's position, volume = curve 2 of 0x20d928 (table
  0x343098: speeds 200 / 400 / 550 / 800 cm/s -> 33 / 70 / 100 / 127, linear between, clamped), default radii,
  history 50.
- **The id -> (bank, patch) rule (0x22d8a8, read whole in round R2C2; the importer decodes it from the ELF):** first
  0x22e388: ids 79-96, 103-147, 159-178, 183-185 (four `addiu / sltiu` ranges) and 102 (0x22e3f0) play **swap bank
  6, patch 0** (the one-patch loop banks, `Bird_Crows.bnk`, `Alleyway_1.bnk`, ... in AUDIO.BIG). Then the jump table
  0x3a1600 (ids 2..182) with bank 2 preset: 92 ids to a bank-2 patch (`addiu $2, k` to the common store), 58 -> bank
  2 **patch 0** (a store of $0: R2C's decode missed it), 97 / 98 / 99 -> **crowd bank 3**, patches 0 / 1 / 2; 100 /
  101 and any id outside 2..182 store no patch, and 0x22d508 then plays bank 2 with the patch word of its stack,
  whatever it holds: **id 0 is such an id** (the hit word of every emitter-only record) [I: a stray sound or none;
  the port plays nothing].
- **On the disc** the ADL hit words are bank-2 patches, 58 and 0 only: no course's hit sound is a crowd or swap id.
  The crowd and swap ids are the emitters' (below).
- **The emitter records [verified: data; I: the runtime, not read]:** after the hit word, u32 the emitter count, then
  per emitter u32 a type (0 a sphere, 1 an ellipsoid: 5 more words; **R2D's correction**: not a point and a line,
  see 22.8), u32 a sound id (97-99 crowds, 81 / 89 / 92 / 96 / 107 / 123 swap loops, 149 / 151 bank-2 patches 7 / 9),
  three f32 offsets (cm), f32 a radius (cm: 1,225-12,600) and **f32** a falloff class (1-3 on the
  disc). Lengths 36 (one point), 56 (one line), 64 (two points), 92 (three points); 1-10 records per
  course carry them, shared by up to hundreds of instances (Megaplex: 816 entries, 160 records). The code that plays
  them (presumably 0x22e1b8 / 0x22e2d0, which 0x22d508 calls when the instance changes, and the swap bank loader) is
  not read: not imported.
- **Script sound 122 (0x2165c8; R2D: see 22.9):** when the global at 0x32de88 is 4 and the id is 122 (Merqury), it is
  not a bank-2
  voice: a virtual of the audio object (vtable +104 / +108) is called with (2, 122) and its handle goes to the play
  history [I: a stream or a music cue]. Not ported: Merqury's 122 plays as bank-2 patch 122 is absent (the course bank
  has no patch 122: nothing plays).

### 22.4 The port (R2C, R2C2)

- **Not native:** a type-20 world resource must fit one 128 KB pool block, and a course's used patches are
  87-363 KB. The compiler writes `data/worlds/<w>.bnk` (the subset bank, Tricky's numbering kept) and `.snd` (the
  parameters and the hit sounds by compiled handle); pc/tracks attaches the bank to slot 8 (SSX 3's first track-bank
  slot) and plays through SSX 3's own voice push (`cSSXAudio::WorldSound`'s, hook `track_world_sound`) with Tricky's
  radius and no map to 80. Presentation only: no sound in a rollback's re-simulation.
- **Sound memory (R2C2):** SNDbankadd uploads the whole spusize or fails (-6), and a Megaplex race left 251,136 bytes
  of SPU2 RAM free, so R2C capped the section at 192 KB (Megaplex kept 7 of its 21 patches). Round R2C2 raised the
  host's SPU2 RAM to 4 MB (AUDIO.md, "SPU2 RAM"): the attach now finds 2,348,288 bytes free on Megaplex and **every
  course keeps its whole bank**: Alaska 220 KB, Aloha 243, Elysium 239, Garibaldi 229, Megaplex 329, Merqury 363, Mesa
  285, Pipedream 145, Snowdream 306, Tricky's Big Air (trick) 87, Untracked 123. The importer stops at 1.5 MB.
- **The crack sound (R2C2):** R2C's Megaplex race played no 65: R2B's hits.cpp ran the pane's collide script
  (MakeObject, AddTexFlip, PlayAudio 65) through `doOnCollideScript` on the instance the rider's hit named, and for
  those hits it is the pane's cover (the solid glass surface 20 cm over it), which has no collide script (header id
  -1); the compiler binds the script to the pane's carrier. hits.cpp now runs it on the carrier: the crack look and sound 65 play at each first hit (Megaplex: tick 6266 pane
  19, tick 7559 pane 6). A pane broken by its first hit plays 65 and its break's 64 is skipped by the play history (the
  same instance within 50 frames), as Tricky's shared history would [I: Tricky's order of the two effects].
- **The play history under rollback (R2C2):** R2C kept Tricky's history in cSSXAudio's (`PlayHistoryAdd` /
  `PlayHistoryExists`), which is game memory: a rollback restores it without the entries of the ticks it
  re-simulates (they play nothing), so a held contact played again after each rollback (Megaplex's sync test, K=8:
  351 hit sounds against the plain run's 104). pc/tracks/sounds.cpp now keeps the history itself (host memory, its
  clock the presented ticks): the plain run, the sync test (K=8) and the sync test with wrong inputs (WRONG=2) play
  the same 11 world and 101 hit sounds, in the same order, to the race's end (4 skipped by the history, 12 cracks).
- **Open:** the emitters (their runtime and the swap-bank loads; 22.3), id 122's stream, the crowd cheers (CROWD.INF).
  R2D ported the emitters and swap banks (22.8); R2I the crowd system and its cheers (31.1-31.2), id 122 and
  102 read (31.3-31.4).

### 22.5 Pipedream's targets and the show (round R2C2) [verified: Linux lockstep runs]

- The 24 `Mdl_Target_Glass` are box records (CR_Box, 8.6 x 11.8 m, 17 cm thick) lying flat at six heights
  (z -14,454 .. -20,004) of the Showoff area; 23 lie on its floor, 0x1b700 hangs 22.7 m over the floor under it (the
  teleport lands there), reached only through the air. SSX 3's box test (cWorldSphTree::IsBoxInt) exists but the
  rider's sphere tree stays above a surface and never reaches a box flush in it.
- **The port (pc/tracks/hits.cpp, `TouchBoxes`):** at the rider's collide point (hook track_rider_collide) every
  instance of the course section with a CR_Box record and a collide script is a hit-reporting box (the world's own
  data: Pipedream's 24 targets, and 2 more boxes, 0x15300 / 0x16d00); a rider inside its footprint whose tick path
  (position back along its velocity for one tick) comes within 40 cm of it along its thin axis runs its collide script
  through `doOnCollideScript`, while the box has no active node. The target's script makes it dead (MakeDead), so it
  fires once; the state is the game's own (rolled back with it).
- **The Counter and the show:** the stands' focus script makes the Counter (24); each target signals 502; at 0 the
  stands' expire script (Tricky's slot 4) plays **sound 82 at the stands** (47, 97601, -20576 in the port). Measured (the targets are
  Showoff objects: since T5F only the freestyle world has them, so the runs free-ride a scratch compile of Pipedream's
  freestyle objects): warped onto the 23 floor targets, the rider counts them (23 hits, the Counter at 1; frames in
  review/r2c2/); a scratch build with a 25 m
  reach (to pass 0x1b700) counts 24 and plays 82 [scratch diagnostic, not shipped]. A target hit before the stands
  have focus (a warp straight onto one) is lost, as the Counter does not exist yet; a rider coming from the course
  passes the stands first.
- **The fire emitters** (`Mdl_FireEmitter_1..N`, lit 0.2 s apart after 82) are particle records (effect type 2):
  not ported. They need the particle record decode (TRICKY.md 18: type 2 is dropped) and an SSX 3 particle system
  binding (`cParticleNode`, MakeParticle in the world scripts: none in SSX 3's retail scripts, R2A1's funcs list) or a
  pc/tracks emitter.

### 22.6 The crowds (U3): CrowdBox, read in R2C2, ported in R2D [verified: 0x145b28, 0x145c00, 0x145c88, 0x145e08, 0x145fc0, 0x1458e0]

- Ctor 0x145b28: node type 17; record +16 / +20 -> node +52 / +56 (rows, columns: 4 x 4 in the data), +60 = 0.
- Set-up 0x145c00: node +64 = 16; for the 16 cells, +132[k] = rand & 15 (a frame, 0-15) and +196[k] = rand & 3 (a
  variant, 0-3).
- Update 0x145c88 (every 5th frame): +60 (the excitement, 0-7) is 7 in some states, else 0, raised by riders within
  200 m (0x2213f8 + 4, & 7) [I: the state test]; then 0x145e08.
- Apply 0x145e08: each cell's frame advances by one; past 15 it wraps with a new variant (rand & 3), and with
  excitement e < 7 it may pause (rand & 0xFF below the table 0x31d478[e]: the frame becomes -(rand & 63)); then each
  of the rows x columns cells takes image (frame + cell) & 15 of its variant's table into the node's material k.
  **Correction (R2D):** the image table is at 0x31d378 (4 variants x 16 s32: [0..15], [0,1,2,3,2,1,0,7..15],
  [0..7,6,5,4,3,2,1,0,0], [0,0,0,0,0,1,2,3,4,5,6,5,4,3,2,1]); 0x31d478 is the pause table (7 s32: 256, 0, 50, 100,
  200, 100, 50). At excitement 0 nothing advances; a paused cell (frame < 0) shows its variant's image 0.
- So the 16 CROWD.SSH images are a 16-frame cheer, each of the model's 16 materials (the 4 x 4 people) playing it at
  its own phase, variant and pauses. Porting it needs: the importer to bring CROWD.SSH's 16 images into the world's
  textures, the crowd model's materials bound to them, and a pc/tracks animator that sets each material's image per
  instance every 5 frames from a host RNG (never the game's: rand at 0x23d4a8 is the simulation's). SSX 3's
  material is per model (shared by the instances), so a per-instance phase needs per-instance materials or the
  renderer's texture override: the next round's design question.
- **R2D's further reading:** the update's excitement is 7 when the race object's +28 is 1 [I: the state's meaning],
  else 0 and, for each rider with +1052 == 1 (the human) within 200 m (0x469c4000 cm at 0x145d00 / 0x145d04),
  (0x2213f8(crowd system, rider) + 4) & 7 (addiu 4 at 0x145dac, andi 7 at 0x145db0; the last such rider wins).
  0x2213f8 returns the crowd instance's +396: the cheer level + 1, or ~level for a boo, set by the crowd MIDI code
  (0x2203a8 / 0x220538, CROWD.INF). The draw (vtable 0x36ca18 slot 7, 0x145fc0) hands node +64 {16, material*[16]}
  to the renderer (vtable +684): cell k replaces the model's material k. The image loader 0x1458e0 reads
  data/textures/crowd.ssh (16 images cd00-cd15, 128 x 128 8-bit with alpha) into 16 72-byte material records at
  0x31d4b8 (+0 the texture, +64 flags 0x20001); every material of a model whose PBD word +0x10 has bit 0 takes a
  random one of them. Survey (11 courses): every crowd model has 16 materials, all its instances carry a CrowdBox
  with (0, rows, columns) = 2 x 8 or 4 x 4; Alaska 197, Aloha 110, Elysium 56, Garibaldi 71, Megaplex 50, Merqury 52,
  Mesa 42, Snowdream 52 instances; Pipedream, the tutorial and Untracked none.
- **The port (R2D):** the importer (tools/tracks/importers/tricky/crowds.py) adds CROWD.SSH's 16 images to the
  world's textures, binds material k of each crowd model to image frames[0][k] (the identity; blend cutout, no flip)
  and writes the crowds chunk (IR 1.12: the tables, period 5, range, offset 4, mask 7, the CrowdBox instances, all
  read from SLUS_203.26 and checked word by word). The compiler writes `<world>.crw` (COMPILER.md 20). At run time
  pc/tracks/crowds.cpp keeps the cells in host memory and a per-instance copy of the model's 16 materials; the
  renderer's RenderModel asks PcTracksCrowdMaterial for the block to draw (one host/gfx line); the texture ids are
  read off the loaded model's own materials. Its random draws are its own (xorshift, a fixed seed) and it advances
  on presented ticks only: presentation only, the state hash and classic untouched. **Not ported [I]:** the
  reaction term (CROWD.INF's cheer level: 0, so a human within 200 m gives 4) and the race state 7.

### 22.7 Checks (round R2C2, 2026-12-06; fork 5965386a + the round's patch)

| Check | Result |
|---|---|
| elf_check | the asm-only build's checksum OK; the hybrid build byte-identical |
| Imports / compiles (importer / compiler 16, IR 1.11) | all 11 worlds, F / R / S; one warning (Merqury S: 65 pool blocks, as before) |
| Autopilot races (_R, Linux -O2) | the human finishes on all 11 |
| Passive AI gate | Alaska, Elysium, Garibaldi, Megaplex, Merqury, Mesa, Pipedream, trick: 6 of 6; Aloha 5 of 6; Untracked 1 of 6 (the base build's run is tick-identical: HEAD's); Snowdream: no finish in 1,109 s (its spot) |
| Sync test (Megaplex, K=8, WRONG=0 / 2) | 0 failures; sounds identical to the plain run (above) |
| Windows -O2 = Linux | Megaplex's race: the 18,349 ticks the Windows run logged equal Linux's |
| classic_check | identical at -O0 and -O2 (3,000 race ticks) |
| wscript.py check | 44 files byte-identical, 0 failures |
| override / trap / odr / cc / determinism audit | 0 findings / 0 / -O0 clean, -O2 two new draft-test entries baselined (tools/port/odr_baseline_o2.txt) / 0 fatal / OK both |
| Voice logs (review/r2c2/README_r2c2.txt) | Megaplex (to race tick 6000): 8 world + 31 hit sounds, cracks 65 and breaks 64, voices keyed at 0x200000 and up; Mesa (to 8000): 30 world + 7 hit, 40 skipped by the history; no failed voice |
| Frames (review/r2c2/) | Pipedream's targets (23 hits), Megaplex's cracks |

### 22.8 The ambient emitters (round R2D, 2026-12-06) [verified: 0x22a6d8, 0x116774, 0x22b370, 0x22bc40, 0x22d260, 0x22d370, 0x22bf60, 0x22c5a0, 0x22c648, 0x22dc38, 0x22dc88; I: as marked]

- **Load:** 0x22a518 reads the ADL (0x22a5f0); 0x22a6d8 builds a spatial grid of the emitters ("AudioTGroups",
  0x22b008). Records: type 0 (28 bytes) a sphere: offset, radius +20, f32 class +24; type 1 (48 bytes) an ellipsoid:
  offset, radii +20 / +24 / +28, axis +32..40, f32 class +44; types 2 (48, a cone) and 3 (24, a constant 1.0) are
  absent from the disc.
- **Per frame:** 0x116774 calls 0x22b370(adl, camera position, view) for each camera (G = *(0x337C58), the count at
  (G+1840)+664; skipped while obj+1120 != 0). It tests the emitters of the camera's grid cell: a sphere gives x =
  distance / radius (inside below 1); an ellipsoid, with A the axis, C = unit(Z x A), B = A x C and radii (A, C, B),
  x = sum of (axis . d / radius)^2 (a zero radius adds nothing, inside below 1). The gain is falloff class c at x
  (0x22bc40, a 6-way switch at 0x3a0950): 0 1 - x^2; 1 1 - x / (1.5 - 0.5x); 2 1 - x; 3 u / (1.5 - 0.5u), u = 1 - x;
  4 (1 - x)^2; 5 1 up to 0.7, then (1 - x) / 0.3.
- **The table:** 0x22d260 (manager *(0x34370c), on at +17468) keeps 40 slots of 80 bytes (+0 used, +4 instance, +8
  emitter, +12 sound id, +16 gain, +32 position, +48 handle, +52 touched, +56 crowd, +60 view, +64 the swap request):
  found or allocated by (instance, emitter). At the frame's end 0x22d370 stops an untouched slot (0x22c5a0: a 0.25 s
  fade, lui 0x3e80) and frees it, and updates a touched one (0x22bf60).
- **0x22bf60:** a crowd id (97-99, 0x22c638) goes to the crowd system (0x2210e8 / 0x2212a0 / 0x21fc98): sources of
  one patch share a voice (a count at +224 / +232) [I: its volume rule, not read]. Otherwise it skips a slot whose
  (instance, emitter) another slot has (0x22dc88) or while a slot with a swap request of another id exists
  (0x22dc38: the one swap slot is busy); a swap id (bank 6) takes its bank name from 0x22c648's switch (ids 79-185,
  table 0x3a1430: "|data\audio\<Name>.bnk"), finds it in the name table (0x21a640) and loads it into the swap slot
  (0x21a548, asynchronous, evicting the last); it starts when loaded. The voice: volume gain x 127 (lui 0x42fe at
  0x22bfe0), at the emitter, default radii, on the slot's view; a playing slot takes the new volume each frame. Id
  102 picks its name by the rider (case 0x22c7cc): not ported.
- **On the disc:** types 0 and 1 only; Megaplex 139 emitters (130 course-bank: ids 149 / 151; 8 crowd; 1 swap),
  Garibaldi 56 (32 crowd, 24 swap over 12 banks), Merqury 102 (19 extra banks); Pipedream and the tutorial none.
  Merqury's id 134 has no name in 0x22c648 (its case stores none): not imported, listed.
- **The port (R2D):** sounds.py imports the emitters (IR 1.12 sounds.json `emitters`, `banks`, `ambient`; the crowd
  bank's used patches and each swap bank whole in sounds_banks.bin); the compiler writes the .snd version 2 and the
  `.cbk` / `.swp` members (COMPILER.md 20). pc/tracks/sounds.cpp runs 0x22b370 / 0x22d260 / 0x22bf60 per presented
  tick for every view: all emitters are tested [I: the grid is a speed-up; it lists every emitter overlapping a
  cell], the louder view keeps a slot, the course bank stays on slot 8, the crowd bank on slot 9 (SSX 3's second track
  bank slot), the swap banks one at a time on slot 27 (the last of cSSXAudio's 28; the script banks take 17-26). A
  swap waits until the slot's last voice has faded (the PS2 load's own delay) [I]; a crowd patch plays one voice at
  its loudest source's gain and position [I]; an ended voice is not restarted until its slot is freed [I].
- **Rollback (found and fixed in R2D):** pc/net/sndseam.cpp recorded every top-level sound call of a first-run frame,
  pc/tracks' too; their re-simulation skips pc/tracks, so the seam undid R2C2's hit and delayed script sounds (SNDstop)
  after each rollback. pc/tracks now calls the sound code in the seam's presentation scope (PcSndSeamPresentation:
  run in the presentation pool, not recorded) and on its own copy of BXrandom, so the game's draws are the same with
  and without rollback. The sound lines of normal, sync K=8 and sync K=8 WRONG=2 runs are identical (22.11).

### 22.9 Script sound 122 (Merqury) (round R2D) [verified: 0x216600, 0x29ba50; I: what plays]

**R2I (31.3):** the call plays the same patch 122 as a 2D voice; Merqury's course bank has patch 122, which the port
plays as a script sound.

0x2165c8 at 0x216604: when the word at 0x32de88 is 4 and the sound is 122, it calls the sound object's virtual at
vtable +104 / +108 (slot 12, GCC 2.9's thunk pair) with (2, 122) and puts the handle in the play history (+50). The
word is set by a world-script command (0x29ba50: a byte of the table at 0x3a8af0, then 0x2657a8). [I: a stream or
music cue; the object's class is not identified.] Not ported: there is no data for it on the course bank (patch 122
is absent), and the call is not read further.

### 22.10 Pipedream's target 0x1b700 (round R2D) [verified: 0x125088, 0x257810, 0x236830, 0x25b878; I: not run]

Tricky's rider-versus-object test (0x125088) builds its query from the rider's collision object at rider+1136
(0x257810 / 0x236830: its bounding box over the collision spheres) and runs the world query 0x25b878: a sphere-box
overlap with no extra reach. So 0x1b700, 22.7 m over the floor, counts in Tricky only when a rider flies through it,
as in the port (hits.cpp's 40 cm reach stays marked [I]). Left as it is.

### 22.11 Checks (round R2D, 2026-12-06; fork 3e258d2f + the round's patch)

| Check | Result |
|---|---|
| Imports / compiles | 11 worlds import (importer 17, IR 1.12), validate clean, compile in 3 modes (compiler 17); +16 texture ids where crowds |
| Autopilot races | 11 of 11 human finishes, the same race ticks as R2C2 |
| AI-only base | passive Megaplex / Garibaldi / Alaska tick-identical to R2C2's build (25,086 / 19,963 / 40,646 ticks) |
| Sync test K=8 WRONG=2 | Megaplex, Garibaldi: 0 failures to the race end; ticks = the passive run |
| Sounds normal / sync / wrong | to race tick 6000, the track sound lines identical in all three: Megaplex 8 ambient, 6 crowd, 4 world, 26 hit; Garibaldi 5 ambient (4 swap banks), 6 crowd, 60 world, 9 hit; no failed voice |
| Windows -O2 = Linux | Garibaldi 14,762 ticks |
| Classic | identical at -O0 and -O2 (3,000 race ticks) |
| Others | wscript check 0 failures (44 files); elf_check PASS; override 0, trap 0, odr baseline (O0 4/4, O2 5/9), cc 0 fatal, determinism audit OK both |
| Frames, voice logs | review/r2d/ (Garibaldi's stands, Linux and Windows; the sound and key-on lines) |

Seen, not R2D's: a second race after the results (the stop window) crashes in cSpinControl_isGrabPlaying (Megaplex
race tick 1798, Pipedream 2290), the same on R2C2's build.

## 23. The force objects as Tricky tests them (round R2E, 2026-12-06)

FREESTYLE.md §6.3's stall (a rider hanging beside Megaplex's twin air shaft) came from the port's force model, not
from the track. This section reads which riders Tricky's force nodes act on and how long ZBoost holds one.

### 23.1 Which riders a node acts on [verified: 0x140688, 0x141cd8, 0x140b90, 0x141af0, 0x14fe68, 0x13aad0]

- **The pairs.** A force node registers its object's world box (object +204 / +216; the PBD instance's box stands for
  it, as for LapBoost's frame [I]) with the game's sweep-and-prune manager ((G+1840)+48: 0x150818 / 0x14fa70 in
  the node's constructor, 0x141af0). After its own update each rider registers its body box (rider +1760 / +1776,
  0x126748 -> 0x14fe68). The manager keeps three sorted axes (0x14fec8) and links each overlapping pair into the
  node's list (node +112).
- **Boost (7)**, its update 0x140688 in mode 1: for each rider in its list, a query is built from the rider's body
  (0x257810 on rider +1136) and the collision manager tests it against the object (0x13aad0 -> 0x25bf48). The node
  applies (0x140838) when the returned depth is above 0. **TubeEndBoost (24)** runs Boost's update with its own apply
  (0x1418a8). **ZBoost (18)**, 0x141cd8, makes the same test to set its catch byte (§23.4).
- **LapBoost (15)**, 0x140b90, reads its list and nothing else: the two world boxes overlapping is the whole test.
- **The query** (0x25bf48) walks the object's collision nodes (their world matrices: the instance matrix times each
  node's), moves the rider's body into each node's own frame and dispatches on the object's collision method:
  box (2) to the body's box test (vtable +64: 0x257ba8 -> 0x238640), mesh (1) to its triangle tests (0x25d3d8: each
  triangle through vtable +40 or +48, one- or two-sided by the mesh's flag bit 0), sphere body (3) to 0x257af8. No
  force object on the disc has a sphere body.

### 23.2 The rider body [verified: 0x236050, 0x2361b0, 0x236758, 0x16aa98, the table at 0x331ea8]

- **Its sphere.** 0x236050 builds the body: a bounding sphere of radius **100 x the character's scale** and 18 joint
  spheres of 10-30 cm, all in the mask. The scale is the race setup's rider entry +96 (rider +1124 -> +96), copied
  from the character table (0x331ea8, 56-byte rows, +36) at 0x16aa98: Eddie 0.85, Kaori 0.70, Luther 1.00, Mac 0.75,
  Moby 0.87, Zoe 0.85, JP 0.90, Elise 0.95, Psymon 0.85, Seeiah 0.90, Brodi 0.98, Marisol 0.85. One branch
  (0x16abe0, a global flag) sets 0.8 instead [I: not identified]. The radius is therefore 70 to 100 cm.
- **Its centre.** Each rider update (0x126748) moves the joint spheres to their bones (0x2361b0, the skeleton's world
  matrices) and puts the sphere's centre midway between joint spheres 8 and 9 (bones 11 and 14) [I: the hips].
- **Its box.** 0x236758 starts at the sphere's centre and grows by every joint sphere +/- its radius. That box is
  the one the sweep-and-prune pairs.
- **SSX 3 has the same body.** cRiderSphereTree (include/intersect/riderspheretree.h) is the class grown to 20
  spheres and a bound bone. cRider::loadRider gives it the bounding radius 92 x cBECharacterInterface::getScale, and
  its GetBoundBox grows the same box. The two games share the scale's other uses too: Tricky's 75 - 100 x scale and
  90 x scale - 90 (0x11e9d8 / 0x11ea00) are SSX 3's cRider::getStartGateKneeOffset (75 - 90 x scale) and its
  neighbour.

### 23.3 The box test: faces only [verified: 0x238640, 0x23b6e8]

- **0x23b6e8** tests a sphere (centre c, radius r) against a box (min, max) in the box's own frame, in three passes,
  one per axis. A pass hits when c lies inside the box on the other two axes (inclusive) and within r of one of this
  axis's faces: depth = (c - min) + r and (max - c) + r, both at least 0, the smaller kept. The result is the least
  depth over the passes.
- **So the box is grown by r through its faces only.** A centre beyond an edge or a corner (outside on two or three
  axes) hits no pass: the reach is a cross of three slabs, neither the square box of T5A nor the rounded one T5F2
  tried. Boost and ZBoost then ask for a depth above 0.
- **0x238640** (the body's box test) first tests the bounding sphere. With the mask set, it then loops over the 18
  joint spheres, but each turn repeats the same bounding-sphere call and keeps the largest depth. The joint spheres
  never reach the box test.

### 23.4 ZBoost's catch [verified: 0x141cd8, 0x13a980, 0x13a9f8, 0x141af0]

- **Pass 1:** a rider in the node's list with a depth above 0 gets its catch byte (node +100 + the rider's index).
- **Pass 2:** for each caught rider (in race order):
  - at or above the target height, the byte is cleared;
  - within `snap` below it, z is set to the target;
  - otherwise the gap is taken from the whole velocity, the Boost rule adds dir x gap x rate / 60, and then x and y
    are zeroed.
- **A rider in a wipeout** (Tricky's motion state 5, rider +1060) first goes through 0x11cae8(rider, its position, its
  velocity, 0, rider +432, 0) [verified: 0x141e60 .. 0x141e94]. 0x11cae8 is Tricky's put-at (SSX 3's cRider::putAt
  is its descendant): it stores the position and the velocity, resets the rider's channels and pose, probes the
  ground 2 m up and down (a hit puts the rider on it), and with its last argument 0 calls 0x128ae8 and sets motion
  state 2 and control state 3 (0x11f610 / 0x11f608 write rider +1060 / +1064). Motion 2 / control 3 is the pair
  Tricky's ground motion sets when the rider leaves the ground (0x10d2bc, after 0x128ae8 reports no ground): the air
  [I: the names; 8 of the 18 motion-state writes set 2]. So ZBoost ends a wipeout and lifts the rider in the air.
  **Round T5F5's correction:** motion 2 is the ground, 1 the air (2's update 0x10a0d8 calls the ground's push
  0x109950; the rail's end sets 1 with control 16, the take-off; FREESTYLE.md 11.5): 0x11cae8 there puts the rider
  on its ground state, and the lift then raises it.
- **The catch outlives the box.** The byte is cleared only at the target height. The node deletes itself (0x13a980)
  in a frame that acted on no rider and whose object has no pair left (0x13a9f8). A new hit builds a new node with
  its bytes cleared (the constructor zeroes +100, 6 bytes). Nothing else writes the bytes: a caught rider who resets
  stays caught until it reaches the target height.

### 23.5 Megaplex's air shaft

- The stalled rider of FREESTYLE.md §6.3 sat at (-21,346, 24,070). That is 148 cm (x) and 126 cm (y) outside
  `Mdl_twinAirShaft_BOOST_0`'s box: a 920 cm cube, axis-aligned, method 2, ZBoost (target height -12,000, snap 0).
  No pass of 0x23b6e8 hits there, whatever the radius. **Tricky never catches a rider at that corner.**
- **Why the port hung the rider there.** The port's square-grown box (150 cm) and its column up to the target
  height held it. The rider rose to the target, fell back into the column, rose again, and never met `BOOST_4`'s
  outward push (that box is turned 40 degrees).
- **The tube.** Its LapBoost (`Mdl_Endboost_Lap_1000`, a mesh) acts on its pairs alone (the world box of the mesh).
  Its ZBoost and TubeEndBoost are boxes. Megaplex's other 13 mesh forces are the exhaust boosts; every other force on
  the disc is a box (Alaska 7, Megaplex 27, Merqury 18).

### 23.6 The port (round R2E: importer / compiler 19, IR 1.14, member version 8)

- **The data** (behaviours.py, IR.md §25, COMPILER.md §22). A force now carries:
  - `test`: `bounds` (LapBoost), `sphere_box` or `sphere_mesh`, from the object's method;
  - `world_box`: the PBD instance box;
  - its own box (no margin, no column);
  - a mesh force's `tris` (world space).

  The importer's FORCE_MARGIN and ZBoost column are gone; pickups keep their 150 cm (PICKUP_MARGIN, not R2E's).
- **The rider body** (pc/tracks/race.cpp `Body`). The sphere's centre is the rider's sphere tree's bound centre
  (cRiderSphereTree::boundCen, a body bone: 85-89 cm above the rider's position in the air, measured). The radius is
  Tricky's 100 x the character's scale (cBECharacterInterface::getScale, the call cRider::getStartGateKneeOffset
  makes). The body box is the bound centre grown by the tree's spheres (GetBoundBox's rule).
- **The tests.** `Acts` checks the body box against the world box. For a box force, `SphereBox` then runs 0x23b6e8's
  three passes; for a mesh force, `SphereMesh` asks for one triangle within the radius (both sides). LapBoost
  takes the box overlap alone. A member before version 8 keeps the old position-in-box test unchanged.
- **The catch.** A ZBoost catch is a bit per rider and ZBoost (`Force::catchBit`, at most 32 ZBoosts a world: Megaplex
  has 3), kept in the per-tick ring with LapBoost's state (`LapRider::caught`). The ring is copied from the previous
  tick, so a rollback's re-simulation reads the catches of the tick it replays; a restart or a new race starts with
  none. The boost then zeroes x and y after it, as 0x141cd8 does.
- **The wipeout** (`Unwipe`). A caught rider in MS_Wipeout is put back at its position with its velocity:
  cRider::putAt with no drop (anim 5, as the game's own calls), facing its heading, then the sequence SSX 3 uses
  to put a rider in the air (cRider::initAlways's drop-off: MS_Air, CS_NaturalAir, cRiderMetrix::evTakeoff). The
  velocity is restored and the air predictor relaunched. Without it SSX 3's wipeout motion ignores the boost: a
  caught rider fell through the shaft at gravity's rate (the scratch fixture, 23.7).
- **Not ported:** 0x11cae8's ground probe; the exact triangle test (the port uses the point-to-triangle distance,
  which is the same contact up to the boundary [I]); the body's 18 joint spheres in SSX 3's skeleton (the port reads
  SSX 3's tree: its bones, not Tricky's).

### 23.7 Checks (round R2E, 2026-12-06; fork 5642e396 + the round's patch)

| Check | Result |
|---|---|
| Imports / compiles | Megaplex, Alaska, Merqury import (importer 19, IR 1.14), validate clean, compile in 3 modes (compiler 19, member 8) |
| Megaplex Race (autopilot) | 18 LapBoost lifts before the race's end, one per rider and pass; 4 riders let through on their last pass |
| Passive (AI) gate | Megaplex 6 / 6 finish (AI 19,410-21,121, the passive human 24,034), Alaska 6 / 6, Merqury 6 / 6 |
| Air-shaft corner (scratch warp fixture) | dropped at the stalled spot: not caught there; falls, wipes out against the shaft, caught by `BOOST_0`'s face reach, taken out of the wipeout, rises to -12,000, let go, `BOOST_4` pushes it out; dropped inside the box: rises and is pushed out |
| Megaplex Freestyle / Free Ride | the four passes (3 lifts, through at counter 0) to the results (13,380 / 9,620 points) |
| Alaska, Merqury | Race: the human finishes P1; Free Ride: finishes (1,300 / 3,500 points) |
| Sync test K=8 WRONG=2 | Megaplex 0 failures to the race's end, ticks = the passive run; with the warp fixture (an Unwipe inside the windows) 0 failures |
| Windows -O2 = Linux | Megaplex Race 21,142 ticks |
| Classic | identical at -O0 and -O2 (3,000 race ticks) |
| Others | trap 0, odr baseline (O0 4/4, O2 5/9), override 0 findings, cc 0 fatal, determinism audit OK (Linux -O0 / -O2, win32) |
| Frames | review/r2e/ (the corner drop, Linux; its warp log) |

- **-O0 memory note.** The catches started as a bit per rider and force (128 forces): the Linux -O0 binary's .bss grew
  by 40 KB and its heap then reached the fixed game arena (0x1000000: "cannot map the game arena"), so the classic gate
  failed at -O0. With a bit per ZBoost the growth is 22 KB and it passes, but the -O0 binary now ends 402 KB below the
  arena (HEAD: 424 KB; 384 KB failed): a later round that grows the host's static data may hit it.
  *Round B1 (docs/port/BOOT.md, "Memory layout"):* the brk heap cannot reach the arena any more (its range is
  reserved before any constructor runs, fork d80a6c19), the arena starts at 0x01400000 (4 MB more room), and
  full_check fails a build whose image ends less than 2 MB below it (tools/port/layout_check.py).

## 24. Particle emitters: effect record 2 (round R2F, 2026-12-06)

The particle record (§18.5's "particles (2)") is now decoded and ported. This section covers what Tricky does
with it, the SSX 3 code it lines up with, and how the port fires and draws it. The sources are SLUS_203.26 (read
only, described rather than transcribed), the SSFs' effect records, the PBDs' instance matrices and
DATA/TEXTURES/PARTICLE.SSH.

### 24.1 The record and its three kinds [verified: 0x13bfe0, 0x13d130, 0x147cf8, 0x148560, 0x1fa108]

- The effect dispatcher 0x13bfe0 (jump table 0x36b630, 27 cases) sends case 2 to 0x13d130. 0x13d130 does nothing
  while the object's node is a dead State (node +20 == 5). Otherwise it reads the kind at record +8:
  - **0, Emitter.** A 400-byte node (constructor 0x147cf8, node type 1003, vtable 0x36c7f8). The emitter at
    node +32 is set up by 0x1d8490 from the instance's matrix and the parameters at record +12.
  - **2, CollideEmitter.** A 480-byte node (0x148560), built at the hit's contact, and only for a rider that
    0x148900 accepts. Only Untracked's `Tree_SnowGhost` uses it.
  - **1, SplinePath.** A 160-byte node (0x1fa108) that moves an object along a spline. It is **not a particle**:
    its 56-byte records sit on Merqury's `Subway_Train` and Snowdream's `Gondola_Chair`. It stays in
    scripts.py's DROPPED list.
- **The parameters** at +12 are SSX 3's `tParticleData` (include/render/particle.h, 0xD8 bytes) without its last
  three words (SizeFinal, NumFlipTextures, FlipTextureRate). That is 0xCC bytes, so an emitter record is 216 bytes.
  0x1d8490 sets the emitter up as SSX 3's `tParticleEmitter_setupEmitter` does:
  - The size is Size -/+ SizeR / 2, which is SSX 3's rule with SizeFinal = Size.
  - Life, the offsets and spreads through the matrix, the velocities, Damp, the colours (x 128) and the duration
    (below 0: endless) are the same.
  - Tricky's emitter struct lacks SizeFinalDelta and the two dummies (Damp +0x3C, Force +0x50).
  - [I] Tricky's VU1 particle program was not compared with SSX 3's.

### 24.2 Life and draw [verified: 0x147e60, 0x1d59f0, 0x1d5a30, 0x1d8bc8, 0x1caef8, 0x1c03e8]

- **Update (0x147e60).** The node is deleted when its instance's flags (+232) & 0x900 != 0x100, which means its
  instance left the world. An endless emitter steps through 0x1d5a30. A timed one runs 0x1d59f0, counts Duration
  down by 1/60 s a frame, and the node goes at 0.
- **Draw (0x1d8bc8).** No depth write and alpha test 0.08. The texture is entry TextureId of the table at
  `*(0x337c58) + 48`. The loader 0x1caef8 fills that table from `data/textures/particle.ssh` in the order of the
  names table at 0x33edf0 (38 entries x 12 bytes, the name at +0):
  `part snfl clod spry halo brk1 brk2 brk3 ndl1 ndl2 swd1 swd2 swp1 swp2 cnf1 cnf2 blb1 blb2 str1 str2 str3 nois
  strk tral ex06 ex07 ex08 ex09 lens blnk mip1 mip1 mip2 beam fog0 spec envr exlm`.
- **Blend.** The preset is 0x392cf8[BlendMode] = {5, 3, 2, 1, 4, 0, 6, 7}. 0x1c03e8 (jump table 0x390860) writes
  each preset as the GS ALPHA register:

  | Preset | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
  |---|---|---|---|---|---|---|---|---|---|
  | ALPHA | 0x2A | 0x6A | 0x89 | 0x44 | 0x46 | 0x48 | 0x81 | 0x42 | 0x49 |

  Presets 9 and 10 are 0x64 and 0x68 with FIX.
  - So BlendMode 0 is additive (0x48), 1 is alpha (0x44) and 4 is darken (0x46).
  - The disc uses BlendModes 0, 1 and 4 only, and textures part, clod, swd2, str1 and str2 only.
  - PARTICLE.SSH's shapes are mostly PAL8 64 x 64. Their palettes are in index order, not SSX 3's CLUT order.

### 24.3 Who fires them [verified: the importer's survey of the 11 SSFs]

- Gems (every world): two emitter records in the pickup chain, beside record 14.
- Scripted and hit effects: fireworks, cluster bombs, balloon animals, Megaplex's bumpers, Merqury's fire hydrant,
  highway and sewer dust, Mesa's bombs, flash pots, sparks and fire.
- Endless effects in slot 0 (fired when the instance starts): tiki torches, sconces, the kicker beacon, snow blowers,
  fire pots, flares, lanterns, wind debris, the exhaust fan, the twin air shaft and the helicopter's spray.
  Snowdream fires about 90 of these on its props.
- **Pipedream's show.** The stands' output chain (slot 4: the Counter's expire after the 24 targets, §22.5) holds
  sound 82 and 36 `FireEmitter` records, 0.2 s apart (delays 0, 12, 24, ... frames). Their instances are not in the
  IR, so each fire carries its PBD instance's matrix.
- **Not here.** The speed and trick boosts' particles are type-17 / 18 chains that the port does not run (R2E left
  them as they were). The PBDs' own particle instances and models (Alaska 27 / 17, Aloha 11 / 11, Elysium 59 / 19,
  Garibaldi 10 / 10, Merqury 9 / 9, Untracked 4 / 4; Tricky's resolve functions from 0x2534c8) are still listed as
  "not imported (... particles: T6)".

### 24.4 The port (importer / compiler 20, IR 1.15, round R2F)

- **The importer** (tools/tracks/importers/tricky/particles.py) keeps each distinct parameter block as an emitter
  and each (emitter, delay, place) as a fire. It reads PARTICLE.SSH at convert time (RGBA, PS2 alpha) and keeps only
  the images that are used. A chain that scripts.py emits as a world script carries its emitters as `PlayAudio` calls
  with SoundId = 0x40000000 | the fire (SSX 3's scripts have no wait, so the delay is the fire's own). Every other
  chain becomes an instance row:
  - `start` (slot 0)
  - `pickup` (slot 1 with record 14: a gem)
  - `hit` (slot 1)

  The unsupported list counts output chains that are not emitted and records on instances the IR leaves out (Mesa
  90, Snowdream 78, Untracked 3, Alaska 5, Megaplex 2, Merqury 2).
- **The compiler** writes `data/worlds/<world>.ptc` (FORMAT: COMPILER.md §23) with the emitters as full SSX 3
  `tParticleData`:
  - SizeFinal = Size
  - TextureId = the member's image
  - BlendMode = the host's GS alpha mode: add 7, alpha 5, darken 6
- **The host** (pc/tracks/particles.cpp) runs SSX 3's own static-emitter code (`tParticleEmitter` init /
  setupEmitter / step) and draws (not yet visible: 24.6) through the renderer's `RenderParticleEmitter`, as `cStaticEmitter::render1` does:
  a pushed draw state, ClipBoundBox culling, the texture and blend. It draws from hook `track_particles_render`
  (`cGame::render`, after SSX 3's own particles). The fires come from:
  - the world-sound hook (a script's marked `PlayAudio`)
  - `Pickups` in pc/tracks/race.cpp (a gem taken: one call)
  - hook `track_object_hits` (a rider's object hits; a hit row takes no new hit until its burst ends)
  - the start rows, when their instance's section is in the world

  An emitter ends when its duration runs out, or when its instance's section leaves the world (Tricky's 0x900 test).
  An endless (fire, instance) pair is started only once.
- **Presentation only.**
  - The emitters live in host memory.
  - Their nine random seeds come from the file's own xorshift. cStaticEmitter::setupEmitter's BXrand path
    (`randomize`, seed -1) is never called: the port calls setupEmitter with seed 0 and writes its seeds after.
  - They advance on presented ticks only (from PcTracksSoundsTick). A rollback's re-simulation fires nothing.
  - No game state reads them, so the state hash and the classic gate are unchanged.
- [I] The open choices:
  - A CollideEmitter fires at its instance, not at the hit's contact (Untracked's Tree_SnowGhost; counted in the
    unsupported list).
  - A scaled instance's matrix is used as stored.
  - A hit row's re-fire gate is its own burst's length.

### 24.5 Flags and Movie: listed, not ported (round R2F)

Particles took this round, so these two node types stay in the unsupported list. Counts are from RECON_U §2.1.
- **Flag (13):** a cloth or sprite flag animated per instance, on 5 courses (22 / 38 / 47 / 12 / ...: RECON_U §2.1
  table). SSX 3 has `flagnode.h` (include/object/), so the likely route is SSX 3's own flag node fed from the
  record [I].
- **Movie (23):** a billboard texture animation (`Mdl_Billboard_Ad_A`, 7 on Garibaldi; `Mdl_Finish_Screen`), one to
  eight per course. The likely route is a texture flipbook through SSX 3's TexFlip modifier [I].
- Neither has been read in the ELF yet. The record layouts and the node update functions are the next round's first
  step.

### 24.6 Checks (round R2F)

- Import, compile, validate: all 11 worlds (IR 1.15). Autopilot races: all 11 finish, no faults.
- Sync test (K = 8, WRONG = 2): Megaplex and Pipedream Freestyle, 0 failures over 6,000 ticks.
- Windows -O2 = Linux: identical tick logs (Megaplex race to tick 6,000). Classic: identical at -O0 and -O2.
- elf_check passes. trap 0, odr 0 outside the baseline, override 0 findings (86 hooks), cc 0 fatal, pun_check
  as at HEAD, determinism audit OK on both targets.
- Two lockstep runs, one firing gem 1's burst and one not, have identical tick logs (presentation only).
- **Firing is verified [scratch diagnostic runs on Pipedream and Snowdream]:**
  - the show's 36 fires start in order (0.2 s apart)
  - a gem's pickup rows start its two emitters at the gem
  - Snowdream's script-started endless emitters run (about 90), each ended when its section leaves
  - the emitters reach the draw (not culled)
- **Open: nothing reaches the screen yet** (settled by round R2G, §25.1: the draw was right, the test was not).
  The two lockstep runs' frames are identical; the renderer's sink clips
  every particle. The emitter's origin projects with w < 0 through the renderer's screen-world matrix at the hook
  point (`cGame::render`, after `cMultiParticleMan_render`), although the same emitter passes `ClipBoundBox` with
  `GetNetMatrix()` and the gem is on screen.
  Next steps:
  - check what SSX 3's own static emitters draw with at that point;
  - try the draw from the world's object pass, where `cStaticEmitter::render1` runs;
  - check whether 0x1d8490 rotates Force by the instance matrix. The data's gravity is (0, -1183, 0), along -y
    in a z-up world [I].

  The frames (review/r2f/) and the frame time with the show running wait on this.
- An observation outside this round [I]: a scratch warp that dropped rider 0 straight through a Pipedream gem's
  centre (air state) did not take the gem. The autopilot's Freestyle runs take none on Pipedream.

## 25. On screen, the gem catch, Flags and Movie (round R2G, 2026-12-06)

*SLUS_203.26 read only; rules described with their addresses, no code transcribed.*

### 25.1 The particles are on screen [verified: scratch diagnostic runs, frames]

- **The draw was right.** Moving every live emitter 15 m in front of the camera at the hook (a scratch diagnostic)
  draws them at once: additive sparks, darken smoke. At their own places they draw too: Snowdream's script-started
  fountains, Pipedream's show along the stands, a gem's burst. Frames: review/r2g/ (`pipe_gem_burst.png`,
  `pipe_show_0.png` / `_1.png`, `snow_fountain.png`).
- **Why R2F saw nothing.** Its burst diagnostic fired gem 1's rows 60 ticks after putting the rider near the gem. By
  then the rider had passed the gem, which lay behind the camera (w < 0). No gem was ever taken in a real run
  (§25.3), so no burst ever played. The show only fires after the 24 targets, which no autopilot run hits.
- **The force is in world space.** 0x1d8490 hands Force (record +120 .. +128, w 0) straight to the emitter's init
  (0x1d50b0, which stores it scaled at +80); nothing later in 0x1d8490 writes it. Only the offsets, the spreads and the
  velocities go through the instance matrix. So a gem burst's (0, -1,183, 0) pulls along -y in Tricky too, and the
  port (SSX 3's setupEmitter, the same rule) is faithful. The show's emitters pull along -z (0, 0, -1,333).
- [I] Tricky's VU1 particle program is still not compared with SSX 3's (the sprite size rule).
- Not captured: a hit-fired burst (Megaplex's bumpers, Merqury's hydrant). The autopilot race hits none; R2F's
  diagnostic runs fired them.

### 25.2 The frame time [open]

Not measured this round. The show only starts after the 24 targets, and only a diagnostic build starts it early, which
was built for Linux (the software back end). A Windows measurement with the perf overlay is still owed (PLAYTEST I4).

### 25.3 The gem catch [verified: 0x125088, 0x25b878, 0x25bf48, 0x13bd40, 0x198eb8, 0x13c5d0, 0x13ac88]

- **Why the port took no gem.** Every gem has a node: the AnimObject spin its start entry makes (§17). Like every
  SSX 3 node, it clears the record's bit 1 and sets bit 2 (m_iFlags; cDeadNode, cInstanceNode do the same). The
  port's pickup test asked for both drawn bits (3, cSSXApp's visOk). A spinning gem never has them, so since round
  R2A2A no gem was taken. Rider 0 put on gem 1's centre: inside its box, AnimObject node, flags 0x10105, not taken.
- **Tricky's test.** A gem is a static object with a hit effect. Each rider update, 0x125088 builds the rider's body
  query (rider +1136, as the forces: §23.2) and asks the static-object query 0x25b878. The query walks the objects
  with collide flag 0x20 whose world box (+204 / +216) overlaps the body box (strict compares). For each it runs
  0x25bf48, the per-object test the forces use (§23.1): a box object is the sphere against its box through a face
  (0x23b6e8). It returns the **first** object reached (depth >= 0) and its depth. 0x125088 then calls the hit
  handler 0x13bd40 with that object.
- **The node does not block it.** 0x13bd40 asks the object's node (virtual +100); AnimObject's returns 0 (0x13b7d0).
  The node's hit (+144: 0x198eb8) then runs the object's slot-1 chain in a new script node (240 bytes), with a
  cooldown (node +28 from +24).
- **The gem's death.** The chain's State node, argument 2, goes through the factory 0x13c5d0. An object whose node is
  not dead and not of the same type has its node deleted (its destructor, virtual +8). Then the State node is made
  (0x13ac88). So the spin ends and the dead state takes the object.
- **Every gem is a box object.** Collision method 2 on all 222 gems: Garibaldi 79, Snowdream 43, Megaplex 38,
  Pipedream 62. Their boxes are large; Pipedream's gem 1 has half extents 80 x 610 x 545 cm.
- The rider must also not be resetting and not have finished: the port's rule, kept.
- [I] Not modelled: 0x25b878 reports one object a frame (the first reached), so a gem touched in the same frame as
  another hit-reporting object may wait a frame. Depth exactly 0 counts in Tricky; the port's face test is strict
  (as for the forces).

### 25.4 Movie (23) [verified: 0x13cfe4, 0x148a70, 0x148b28, 0x148cc8, the disc]

- **The node.** 48 bytes, type 23, vtable 0x36c570. Its constructor marks the object as node-drawn (flags &= ~2, |= 4).
  Its init 0x148b28 reads a global word at 0x32de88 (0 to 12, jump table 0x36c4d0) and picks a name from the table at
  0x36c3d8 (24-byte rows): `data/video/j` + gari, snow, elysium, mesa, merquer, aloha, pipe, megaple, alaska, and
  `jumbo`. It appends `.sss` (0x36c4c8). Then 0x1fff30 opens that stream on the movie manager ((G+1840)+68), with
  the arguments 128, 64, 1, 15. The handle goes to node +44, and the destructor (0x148cc8 -> 0x200098) closes it.
  [I] The global is the course index; 1 and 15 are a loop flag and the frame rate.
- **The streams.** DATA/VIDEO/J<course>.SSS on the disc (about 1 MB each). They are `SSSF` chunks of 4,152 bytes:
  a 24-byte header, sixteen 16-bit colours and 4,096 bytes of 4-bit pixels, so one 128 x 64 frame a chunk. JPIPE
  holds 255 frames (17 s at 15 fps) [I: the colour format, the frame order].
- **So Movie is Tricky's jumbotron.** Each billboard (`Mdl_Billboard_Ad_A`, `Mdl_Finish_Screen`) plays the course's
  video on its screen. SSX 3 has no video texture (no movie manager in src/, plat/movie plays full-screen movies).
- **Not ported this round.** A faithful port needs: the SSS decoder at convert time (the colours checked), which
  texture of the billboard's model the manager replaces (0x1fff30 / the manager's draw, not yet read), and a host
  texture that changes 15 times a second. Until then the billboards keep their model's own texture.

### 25.5 Flag (13) [verified: 0x13cc2c, 0x144778, 0x144938]

- **The node.** 412 bytes, type 13, vtable 0x36ccb8 (update 0x144e48 and draw 0x145258 [I: from the slot order]).
  Its constructor fills two 15-entry tables with -1 and keeps the record at +72. Its set-up 0x144938 reads:
  - record +12, an int, to node +56;
  - +16 times 1/60, to +60;
  - +20, to +64 (-1.0 picks a value through the random call 0x23d4a8);
  - +24 times 60, truncated, to +52.

  It also marks the object node-drawn, takes a vertex buffer from the renderer (G+1828, slot 552) and copies the
  object's model (+192) into it.
- **So Tricky's flag waves the object's own mesh.** SSX 3's flags (cFlagNode / cFlagSet, include/object/flagset.h)
  are different: they build their own grid mesh from sine-wave parameters for a flag model.
- **Not ported this round.** The wave itself (0x144e48) has not been read. A faithful port moves the flag model's
  vertices by Tricky's rule on the host. SSX 3's flag set would only be an approximation, so it is not used.

### 25.6 The port (importer / compiler 22, IR 1.17, .beh version 11)

- **The importer** gives a box-object pickup Tricky's test, as R2E did for the forces. The box is the gem's own
  collision box with no margin, with `test` `sphere_box` and `world_box` (the PBD instance's box). A pickup of another
  method would keep the 150 cm box against the position and be listed unsupported; there is none on the disc.
- **The compiler** writes .beh version 11 (9 and 10 are round R4's). A pickup grows from 60 to 88 bytes: f32 world box
  [6] and u32 test.
- **pc/tracks/race.cpp `Pickups`:**
  - A gem can be taken while it is live: drawn (bit 0), and drawn either by the world (bit 1) or by a node that is not
    a dead node (bit 2).
  - A rider takes it when Acts (the forces' test: body box against world box, then the sphere against the box's
    faces) says so. A member before version 11 keeps the position test.
  - A dead gem's node is replaced by SSX 3's cInstanceNode::makeThisDead (a cDeadNode: game memory, in the rollback
    set), as Tricky's factory does, and its drawn and collide bits are cleared as before.
- **Heap.** The behaviour member's read buffer, the triangle and pickup tables (race.cpp) and the live-emitter pool
  (particles.cpp, 16-byte aligned by hand) are allocated at first use instead of being static. Each is over 64 KB
  (the coordinator's rule after round B1).

### 25.7 Checks (round R2G)

Fork 47fe02c8 (B1) plus the R2G patch; scratch builds.
- **Formats.** All 11 worlds imported (importer 22) and compiled (compiler 22); `validate` clean. The `_S` worlds'
  gems are written as IR 1.17 and .beh version 11.
- **Races.** Autopilot races on all 11 worlds reach their end (Linux -O2), with no crash.
- **The catch.** A diagnostic warp puts rider 0 through Pipedream's gem 1 at AI tick 600, and the gem is taken:
  `rider 0 took pickup 1 (x2) in motion state 4 ... trick multiplier 2`. The burst plays, and the gem is gone.
- **The sync test** (K = 8, WRONG = 2): Megaplex and Pipedream Freestyle to race tick 6000 had 0 failures. The warp
  run (a gem taken, its node replaced by a cDeadNode inside the rollback window) also had 0 failures.
- **Presentation only.** Two lockstep diagnostic runs of Pipedream Freestyle logged every tick
  (SSX3_TICK_LOG=1). Both move rider 0 the same way: to the stands, then through gem 1. One fires the show's 36 rows;
  the other fires none. Their tick logs are identical for all 1,525 race ticks of the run.
- **Hosts.** Windows -O2 equals Linux -O2 on Pipedream Freestyle: the tick log to race tick 4800 is identical. Classic
  -O0 and -O2 are identical to the reference (3000 race ticks).
- **Checks.** elf_check passes (checksum OK; the hybrid build is byte-identical). Also:
  - trap: 0;
  - odr: 0 outside the baseline;
  - override_check: 0 findings;
  - cc: 0 fatal;
  - pun_check: race.cpp and particles.cpp count the same as at 47fe02c8;
  - the determinism audit: OK on both targets;
  - layout_check: 6,700 KB of room on Linux and 6,580 KB on Windows, below the arena.
- **Frames**, checked by eye: review/r2g/.

## 26. Flags wave, the jumbotron plays, the boosts' particles, the solo results title (round R2H, 2026-12-06)

Importer / compiler 24, IR 1.19 (23 / 1.18 are round R4B's); the behaviour member is unchanged (version 11). All of
it is presentation: pc/tracks/screens.cpp and particles.cpp, run on presented ticks only, never in the tick state.

### 26.1 Flag (13): the wave [verified: 0x144938, 0x144e48, 0x144ec8, 0x145258, renderer slots 552 and 688]

- **The set-up (0x144938)**, after 25.5's reads:
  - record +12 (int) is the still end: 0 keeps column 0 still, 1 column 7;
  - +16 times 1/60 (0x3c888889) is the rate in cycles a frame; -1.0 picks (r x 1.5 + 0.5) / 60;
  - +20 is the amplitude; -1.0 picks (r x 45 + 5) / 60; it is then divided by node +400 (below);
  - +24 times 60, truncated, is the lifetime in frames (0: none);
  - node +68, the phase, is a random draw in [0, 1). r is 0x23d4a8's draw.
- **The grid.** Renderer slot 688 (0x1e2948) reads the model's first strip: 4 vertices, positions at packet +256
  (i16 x 0x38000100), texture coordinates at +144 (i16 / 4096). The x of each position is squeezed by 0.004
  (0x3b83126f); node +400 = max(model scale x, 1) x 250, +404 / +408 = the scale's y and z. The flag is then an
  8 x 2 grid: row A from P0 to P1, row B from P2 to P3, column i at i / 7 (0x3e124925), its texture coordinates the
  same way. Normals (1, 0, 0).
- **Each frame (0x144e48):** a lifetime counts down, and at 0 the node ends (vtable +176). Otherwise the phase grows by
  the rate and wraps at 1, and 0x144ec8 rebuilds the grid: column i (1..7) moves along the node's x by
  amp x (i / 8) x sin(-phase x 2 pi + i / 8 x 2 pi); the still end's column does not move (with end 1 the columns are
  taken in reverse).
- **The draw (0x145258):** culled by the world box, the matrix is the object's rows times (node +400, +404, +408), the
  material is the object's (+240), the light matrix the object's (+64).
- **SSX 3's cFlagSet is different** (its own grid from a flag model's parameters, other waves), so it is not used.
- **On the disc:** Elysium 22 flags, Megaplex 12, Mesa 38, Snowdream 47 (`Flg_*`). Each flag model has one object,
  LOD, mesh and a single 4-vertex strip. Every record: 1.5 Hz, no lifetime, no random pick; still end 1 (Mesa 0);
  amplitude 25 (Elysium, Mesa) or 40 (Megaplex, Snowdream).

### 26.2 Movie (23): the jumbotron [verified: 0x148d28, 0x1ff6f0, 0x1ff928, 0x1ffa88, 0x1fff30, 0x2c2318, 0x2c27c8]

- **The names.** 0x32de88's index picks a row of 0x36c3d8 (jump table 0x36c4d0): 0 gari, 1 snow, 2 elysium, 3 mesa,
  4 merquer, 5 aloha, 6 pipe, 8 megaple, 11 alaska; 7, 9, 10 and 12 name `jumbo`, which is not on the disc.
- **The stream.** 0x1fff30 shares one stream by name, loop flag and rate. Its material block (stream +164, built by
  0x1ff6f0) holds four entries that all point at one material: the stream's texture (+184 from +140), no second
  texture (+186..+190 = -1). The manager 0x1ffa88 decodes the next frame every 60 / 15 = 4 game frames and starts
  again at the end (the loop flag).
- **The draw (0x148d28)** draws the object's model with the stream's material block (0x2001c8): every material of the
  screen's model shows the video. Renderer slot 480 (0x1e9418) sets state bytes +21 / +23 to 3 [I: meaning unknown].
- **The frames are DXT1, not 4-bit** (correcting 25.4). Each 4,152-byte `SSSF` chunk holds an EA shape header (type
  0x60, 128 x 64) and 4,096 bytes of 4 x 4 blocks. 0x1ff928 -> 0x2c2318 picks the decoder by type (0x60 DXT1 to 16 bpp;
  0x61 DXT3, 0x62 DXT5 to 32 bpp); 0x2c2bf8 -> 0x2c27c8 decodes a block: if c1 < c0, c2 = (5 c0 + 3 c1) / 8 and c3 = (3
  c0 + 5 c1) / 8 per 565 field, else c2 = (c0 + c1) / 2 and c3 = 0 (transparent); c0 or c1 of 0 becomes 1 (so only c3 is
  clear); each colour but 0 is then written as the PS2's 5551 with the A bit set. Row y's indices are byte 4 + y, pixel
  x bits 2x.
- **Frame counts:** Garibaldi 264, Snowdream 254, Elysium 255, Mesa 261, Merqury 254, Aloha 253, Pipedream 255,
  Megaplex 255, Alaska 260 (17 s at 15 fps).
- **Which courses show one:** Aloha 1 screen (`Mdl_Finish_Screen`), Elysium 1, Garibaldi 8 (7 `Mdl_Billboard_Ad_A`
  and the finish screen), Megaplex 1 (`Mdl_Glass_JunkD_5000`), Merqury 1, Mesa 1, Snowdream 1. Alaska and Pipedream
  have a video and no screen; Tricky's tutorial and Untracked have neither.

### 26.3 The boosts' particles [verified: the importer's survey, 0x125088 -> 0x25b878]

- A speed boost's hit chain is record 17 (f32 5.0; Aloha 3.0), a trick boost's record 18 (15.0; Aloha 10.0), then
  nine particle records and State 2 (the boost ends). The boost is a trigger-only box object, so the port's collision
  never reports it, and R2F's "hit" rows for it never fired.
- **The port:** the importer writes those rows as event `boost` with the boost's box (Tricky's static-object test, as
  R2E's forces and R2G's gems: the collision box with no margin, `sphere_box`, the PBD instance's world box).
  pc/tracks/particles.cpp tests each rider not resetting and not finished on presented ticks: the body box (its
  sphere tree) against the world box, then the sphere (100 cm x the character's scale) against the box through a
  face. A hit fires the rows once a visit (State 2 ends the boost in Tricky).
- **Not ported:** the boosts' gameplay (records 17 / 18: the speed and the trick points) and State 2. They stay on the
  unsupported list.

### 26.4 The solo results title [verified: AMERICAN.LOC; src/fe/fepopupmisc.cpp]

- SSX 3's results overlay writes `track_event` as "<location> - <event>", the event kT_cmnSlopeCaps for a Freestyle.
  Tricky's own name for the mode is Showoff (its text bank: "SHOWOFF", "Showoff Results").
- pc/tracks/freestyle.cpp's `freestyle_results_medal` (after the line is set) writes "<track> - SHOWOFF" on a solo
  course. The jam keeps retail's screen.

### 26.5 The port (importer / compiler 24, IR 1.19)

- **The importer** (tools/tracks/importers/tricky/screens.py) does 0x144938's arithmetic in f32 at convert time: the
  grid, its texture coordinates, the draw matrix (the instance's rows times the draw scale), the colour, the rate and
  the amplitude. It decodes the course's video from the user's disc by 26.2's rule. A Flag or Movie node at t = 0 on
  the object's own start chain is taken; anything else is listed unsupported.
- **IR 1.19:** `screens.json` (flags, movies, the video's source, size, rate, frame count, loop) and `screens.bin`
  (the frames, 16-bit). Particle rows may have event `boost` and a `box`.
- **The compiler** writes `data/worlds/<world>.scn` (COMPILER.md 26) and .ptc version 2 (the boost rows' boxes). An
  instance outside the world's modes has no handle; its flag or screen is left out.
- **pc/tracks/screens.cpp:** a flag starts (a random phase from the file's own generator) when its instance is in
  the world, then steps each presented tick. The renderer's RenderModel draws its grid in place of the model
  (`PcTracksFlagMesh`: the model's first context, so its material, blend and depth rules). The video is a 128 x 64
  host texture, its texels changed every fourth presented tick while a screen is in the world. A screen is drawn with a
  copy of its material block whose textures are the video (`PcTracksMovieMaterial`, as the crowds' cells).
- **Memory:** the member is read to the heap (Megaplex 4.2 MB, most of it the video); the texture is 32 KB.

### 26.6 Checks (round R2H)

Fork d087aa34 (B2) plus the R2H patch; scratch builds.
- **Formats.** All 11 worlds imported (importer 24), compiled (compiler 24) and validated clean.
  - Flags and screens: Aloha 1 screen; Elysium 22 flags (20 outside Freestyle) and 1 screen; Garibaldi 8 screens (7
    outside Freestyle); Megaplex 12 + 1; Merqury 1 screen; Mesa 38 + 1; Snowdream 47 + 1.
  - Boosts, only in the `_R` worlds: Alaska 9, Aloha 4, Elysium 3, Garibaldi 5, Megaplex 4, Merqury 12, Mesa 6,
    Snowdream 4.
- **Sim ids.** They change on the 7 worlds with screens only because the unsupported list (part of the id) no longer
  lists the Flag / Movie chains; the tick logs below show the simulation unchanged.
- **Races.** Autopilot races on all 11 worlds reach their end (Linux -O2), with no crash.
- **Presentation only.** Each of the 11 races' tick logs equals R2G's (fork 8c2bbe8d, compiler 22's worlds) over
  their shared length (3,109 to 22,322 lines); so do Mesa's 2,455 race ticks with frames dumped, and Aloha's 9,399.
- **On screen** (review/r2h/): a Mesa banner drawn as the grid (5,424 pixels differ from R2G's frame, all in the
  banner; its colour is lit by Tricky's normal); Aloha's finish screen playing the video (R2G's frame shows the
  model's own texture there); a Megaplex speed boost's arrows around rider 0 (a scratch warp into the boost: `rider
  0 hit boost 0xde00`, its rows fired once); Pipedream's solo results "Pipedream - SHOWOFF".
- **The sync test** (K = 8, WRONG = 2): Megaplex and Pipedream Freestyle to race tick 6000 had 0 failures (Megaplex's
  12 flags and screen live).
- **Hosts.** Windows -O2 equals Linux -O2 on the Megaplex race (flags, the screen, the boosts loaded): the tick log to
  race tick 4800 is identical, and equal to R2G's Windows build. Classic -O0 and -O2 are identical to the reference
  (3000 race ticks).
- **Checks.** elf_check passes (checksum OK; the hybrid build is byte-identical; the patch has no src/ or include/
  change). Also:
  - trap: 0;
  - odr: 0 outside the baseline;
  - override_check: 0 findings (no hook added: the renderer calls are in host/gfx);
  - cc: 0 fatal;
  - pun_check: 430 sites, as at d087aa34;
  - the determinism audit: OK on both targets;
  - layout_check: 10,284 KB of room on Linux and 10,164 KB on Windows, below the arena.
- **Frame time** (Windows -O2, the Megaplex race to race tick 4800, `SSX3_PERF_LOG=5`, the medians of 6 to 7 log
  lines): CPU 1.67 ms and GPU 2.23 ms a picture, against R2G's 1.64 and 2.18 on the same race: within the noise. The
  video's cost is a 32 KB texture update every fourth tick.

## 27. Tricky's AI path rules: the event table, the jump word, the reset, the path switch (round R4, 2026-12-06)

*Read statically in SLUS_203.26 (the user's disc, read only); runs on Linux -O2 lockstep, Quick Play race, 1 human + 5
AI, seed 1 (COMPILER.md 24). Importer / compiler 25, IR 1.20 (IR.md 27; R4 used 21 / 1.16 before R2G and R2H landed).
**[verified]** = read in the code and checked in runs; **[I]** = inference.*

### 27.1 The event table [verified: 0x337e70]

Tricky's path loader maps a file code to its internal type through a table like SSX 3's kEventTypeToUID: at
0x337e70, -1, 0..23, 100..105, 300 give types 0..31. The AI's readers of the types:
- **100 = type 25, the jump** (0x1392a8, below; getResetPos raises its upper bound to the zone's end, as SSX 3's
  PE_Jump). T3A's mapping stands.
- **101 = type 26, the speed zone** (0x1393e0: 600 cm ahead, km/h x 27.78, the in-zone flag), as SSX 3's 111.
- **102 = type 27**: its only reader (0x139210, "an event of type 27 at the rider's position") has no caller and no
  pointer to it in the ELF: Tricky's AI never reads 102. Dropping it (`unsupported`) is Tricky's behaviour.
- **103 / 104 / 105 = types 28 / 29 / 30**: reset zone start / disable reset (0x196858, read by the reset request
  0x118f10) / reset zone end (getResetPos 0x196758), in SSX 3's order (100 / 101 / 102). T4A's 105 -> `reset_zone_end`
  is confirmed. No course's AI paths carry 103 or 104.

### 27.2 The jump word [verified: 0x1392a8, 0x137858, 0x139d58]

Tricky's checkForJumpEvent (0x1392a8) looks 300 cm ahead for a type-25 event and reads its argument as **km/h from
bit 2 up** (sra 2, x 27.78 to cm/s) and **bits 1 and 0** as two flags, which its jump setup (0x137858) passes to the
prewind setup 0x139d58 (a chance of a trick off the jump, by a rider stat) in the order SSX 3's
cComputer::jumpSetupCruise passes its bits 1 (isSpin) and 0 (isFlip) to setupPrewindState. T4A's factor 0.2 (a fit
of distributions, 11.2) read the speeds 20% low: the computers braked to 80% of Tricky's take-off speeds. The
importer now writes `((argument >> 2) << 4) | (argument & 3)` (bits 3-2, toPipe / toRail, clear: Tricky has none).
Untracked's 282 jumps: 31-118 km/h, quartiles 62 / 74 / 89; flags 0: 29, 1: 29, 2: 198, 3: 26. Aloha's 45: 35-99
km/h.

### 27.3 The reset [verified: 0x118f10, 0x118c08, 0x119220, 0x196758, 0x106a90, 0x11c9a0]

Every reset in Tricky goes through **0x118f10**, the request: three control states call it on a bit of their input
word (0x102124, 0x103394, 0x10557c; [I] the reset button), the rider's triggers (0x117198, 27.5) and an effect of type
13 (0x13bfd0). It:
- does nothing when a rider word (+1048) is not negative ([I] a reset under way) or the rider's AI path has a type-29
  (104) zone at its position (0x196858);
- takes a **lead** = the rider's speed (its velocity's length) x 0.800319 s (lui 0x3f4c / ori 0xe1bd), 0 when a
  character byte (+101) is negative ([I] not identified);
- the control (state 21 of the switch 0x11c9a0, 0x106a90) fades; at 0.8 it calls the switch with the lead and then
  the placement.

**The switch, 0x118c08 (lead):** a probe at the rider's AI path position + the lead (past the path's end: the end
point plus the last segment's direction times the overshoot); up to 6 reset paths near the probe (0x197f08: the
IsResetPath paths); a path whose point nearest the probe lies within 200 cm of its end is skipped, **for every rider**
(SSX 3: computers only); the score is |probe - near point|^2 + |probe - the path's point 800 cm on|^2, the lowest wins;
the rider's own path winning keeps it; the path position is measured at the probe. (SSX 3 skips the end for
computers only and aims 796 cm on.)
**The placement, 0x119220 -> getResetPos 0x196758:** both bounds start at the path position (SSX 3: + 50 cm); a jump
zone (25) over it raises the upper bound to its end, a reset zone start (28) lowers the lower bound, a reset zone end
(30) raises it; the upper bound wins when the lower one did not move. So in Tricky a reset inside a take-off's span
lands past the take-off; in SSX 3 (lower bound + 50 always moved) never.

SSX 3's reset (cResetControl::update, cRider::switchToResetPath) has no lead: it lands 50 cm ahead of the rider's
own path position. On Aloha (fork 5642e396) computer 5 reset 131 times: a reset on path 6 at 3,252 cm, inside a 105
zone (2,514-4,597), was put on path 9 at about 4,480 cm, among reset patches, and reset again. With the lead (a
computer at 20 m/s lands 16 m on) it lands past them: 1 reset.

### 27.4 The path switch [verified: 0x118830; I: the target's inputs]

Tricky's checkAIPathSwitch (0x118830, called at forks, path ends and strays as SSX 3's) has no scorePath: the probe is
the rider's position + 800 cm along its velocity; of up to 6 AI paths near it (the own path skipped when asked; one
within 200 cm of its end skipped), the score is |probe - the path's point 800 cm past its nearest point|^2 +
|rider - nearest point|^2, **less (100 - |weight - target|) x 23187.36** (lui 0x46b5 / ori 0x26b7, 0x118b0c) for a
computer; the weight is the path's at +56 (extra 100, default 50). SSX 3's computers score by cComputer::scorePath
instead: nearness, the difficulty bits, how few other computers use the path, and a random term. On Untracked (every
weight 50), with the jump decode alone, a computer looped about 6 resets at the end of path 45 (40,183 cm), a side
path that ends off the race line (14.3).
- The target is 50 (li s3, 50 at 0x11886c), and 50 again when rand() % 100 beats int(a rider value (a virtual call) x
  100) (0x1189a4-0x1189e0). Otherwise it is 0 or 100 by a mode word (rider + 1056: 0, 1, 2), a float at +28 (below
  0.1034 or 0.3118 -> 100) and the place (+272) **[I: the fields' meanings]** (0x1188dc-0x118994). Not ported: the
  port's target is 50 (a weight-50 path scores best; weights 0 and 100 alike).
- Humans (rider + 1052 set) skip the weight term: SSX 3's humans score the same way (796 cm ahead there).

### 27.5 The stuck rule and the human's reset [verified: 0x139ab8, 0x117198]

- **Computers (0x139ab8)** = SSX 3's cComputer::checkForReset: heading off by more than 60 degrees for 61 ticks, or
  wandering for 223 ticks (a mode word 0x32de8c of 0 clears the wander within 1,500 cm of the path, else 1,000 as SSX
  3's). Nothing to port.
- **Every rider (0x117198)**: an impact accumulator (decay 0.956, over 4.49), an accumulator in the air (decay 0.9783,
  over 12.0, below 833 cm/s), and 100 m below the world's lowest point. SSX 3 has two such accumulators
  (cRider::updateSplit3: mImpactAccum over 4.5, mImpactAccum2 over 5). **No timer resets a rider standing or
  circling on the ground**: Tricky's human leaves a bowl by steering or by the reset button.

### 27.6 Snowdream's bowl, Mesa's rail, Merqury's corridor (the runs; the IR's patches and paths)

- **Snowdream** (PLAYTEST_USER_1 G1): the input-less human ends in a bowl at (116,000, -121,400, -118,700), 571-655 m
  short, before and after this round: Tricky's own patches 25, 19 and 122 (surface 3, collide), the nearest reset
  patches 40-60 m off. The patches are Tricky's, re-encoded byte for byte (3.2), and Tricky has no ground-stuck reset
  for a human (27.5): a rider with no input stays there in Tricky as well. The 5 computers finish. Not a port defect.
- **Mesa** (new in the passive run, human only): the input-less human, placed differently by its second reset, hits
  a rail at (82,900, 31,000, -67,800) at 2,805 cm/s, wipes out and then railslides in place (m4, 350-450 cm/s, a few
  metres in 12,000 ticks) to the run's end. The 5 computers finish (12,713-19,511). A rail question for a rail round.
- **Merqury: not the corridor (round R4B).** With either rule on, 4 computers finish at 60-72k instead of <= 22.2k
  because **SSX 3's rubber band** holds them back for the passive human, which has stalled. A trace of every computer
  (every 30 ticks: position, velocity, AI path, motion and control state, the last object hit) shows riders 2-5
  slowing **along the whole course** from about race tick 8,400 (15, then 11, 8 and 6 cm a tick at 2,400 cm/s, on
  the ground, on their paths, no object hit), not in paths 27-36 alone; rider 1 runs at 35-47 cm a tick and finishes.
  cComputer::setupWarp (src/ai/computer.cpp) gives a computer whose glue level is SLOWDOWN (riders 2-5: level 1;
  rider 1: level 0) a time warp of 0.909 / (gap / mRubberBandAhead) when it leads its rival (the human) by more than
  mRubberBandAhead (50,000 cm here), lifted within 500 m of the finish: the human was 4,896 m from the finish from
  race tick 3,000 on, so the warp fell to about 0.17-0.3 (5-7 cm a tick), and the computers reached paths 27-36 as
  the gap peaked and crawled until the last 500 m. With the computers' glue level forced to 0 (a diagnostic switch,
  both rules on) they finish (27.8).
- **Why the human stalls:** the input-less human ends on IR surface 3 (deep powder; Tricky surface 4, the provisional
  'SlowPowderedSnow' row), 22-33 m off its AI path on a slope of 18-21 degrees, swinging 5-10 m across the slope
  (control state Bump) and never down it: at (3,000, 41,600, -22,500) with the reset rule or the path switch alone, at
  (-3,500, 35,500, -19,600) with both. The two rules only move it there: Tricky's lead puts its first reset (race tick
  758) 18 m further on, and Tricky's switch gives it other AI paths from race tick 1,800 (its reset placement and the
  stray checks follow its path). With SSX 3's rules the same seed's human gets past the spot and finishes (35,378).
  The rules themselves read as Tricky's (27.3, 27.4; the switch re-read in R4B: 0x118830's intersect is 0x197250,
  always flat, as the port's).

### 27.7 Results with both rules on (round R4; Linux -O2 lockstep, Quick Play race, seed 1, fork 47fe02c8)

Passive (no input), riders finished at the race's end, before (fork 0cf7465e, importer 19) and after:

| Course | Before | After | Notes |
|---|---|---|---|
| Aloha | 5 of 6 (computer 5: 131 resets) | 6 of 6 (computer 5: 1 reset) | the reset lead (27.3) |
| Untracked | 1 of 6 | 3 of 6 (+2 just after; one 428 m short) | 66 of 69 wipeouts in a diag run: landings |
| Merqury | 6 of 6 by 22,119 | 6 of 6 by 71,780 (stalls 55-86 s) | **regressed**, 27.6 |
| Alaska, Elysium, Garibaldi, Megaplex, Pipedream | 6 of 6 | 6 of 6 | |
| Mesa | 6 of 6 | the 5 computers finish; the human railslides in place | 27.6 |
| Snowdream | the 5 computers | the 5 computers | the human's bowl, 27.6 |
| trick | 5 of 6 | 5 of 6 | unchanged |

The runs on fork b4a5bd9a and 47fe02c8 are tick-identical (Aloha, 13,270 ticks). Autopilot human, seed 1: Merqury
P2 (17,822), Untracked P1 (13,836), Aloha P1 (8,715).

Checks (fork 47fe02c8 + the round's patch): sync test K=8 WRONG=2, Untracked to the race's end (18,966 ticks) and
Merqury to race tick 20,000 (33 windows, 20 resets inside): 0 failures, ticks = the plain runs; Windows -O2 = Linux
(Untracked autopilot, race ticks 0-7,999); classic identical at -O0 and -O2 (3,000 race ticks); elf_check (retail
sha1, the hybrid byte-identical); trap 0, odr 0 outside the baseline, override_check 0 findings (88 hooks), cc 0
fatal, pun_check as HEAD, the determinism audit OK (linux, win32). No frames: the fixed spots are the computers'
(the human's camera does not see them); Merqury's corridor stays open.

### 27.8 Round R4B: the rules held, the jump decode alone (Linux -O2 lockstep, Quick Play race, seed 1)

Importer 25 writes `reset_in_place` / `path_scoring` true (SSX 3's rules; the code, hooks and evidence stay), so only
the jump decode (27.2) acts. Passive race (no input), fork 8c2bbe8d without and with the round's patch, computers'
finishes (race ticks) and the human:

| Course | HEAD (importer 22) | R4B (importer 23 = 25's data) |
|---|---|---|
| Alaska | 20,199-27,296; human 37,082 | 19,348-37,609; the human stops 3,344 m short (4 computers then held back, 27.6) |
| Aloha | 8,644-12,150 (computer 5: 131 resets) | 9,290-12,150 (the same 131 resets: the reset lead is off) |
| Elysium | 21,661-36,849; human 36,849 | 20,367-37,618; human 37,618 |
| Garibaldi | 14,360-16,440; human 17,919 | 14,566-16,107; human 17,191 |
| Megaplex | 19,410-21,121; human 24,034 | 18,802-21,711; human 24,265 |
| Merqury | 18,329-22,119; human 35,378 | 17,985-22,159; human 35,378 |
| Mesa | 12,107-15,135; human 18,378 | 12,649-13,723; human 16,302 |
| Pipedream | 4,740-5,414; human 21,810 | 4,219-5,155; the human stops 638 m short |
| Snowdream | 10,129-12,732; human in its bowl | 9,532-12,256; human in its bowl |
| trick | 5 of 6 by 994 | 5 of 6 by 994 |
| Untracked | 1 of 6 by 15,866 (2 more after) | 3 of 6 by 15,782 (1 more after) |

The computers finish on every course, sooner except where the human stalls (Alaska). The input-less human's end is
chaotic (it rides only by gravity and collisions): two courses gain a stall, as Merqury's does with the rules on.
Autopilot human: Merqury P2 (18,222; HEAD P1 17,578), Untracked P2 (15,279; HEAD P1 13,753), Aloha P3 (9,837; HEAD P1
8,706): the computers are faster with Tricky's take-off speeds. Checks: sync test K=8 WRONG=2 on Untracked and Merqury
to the race's end, 0 failures, ticks = the plain runs (19,679 and 37,482 common); Windows -O2 = Linux (Untracked
autopilot, 4,800 ticks); classic identical at -O0 and -O2 (3,000 race ticks); elf_check OK (retail sha1, hybrid
byte-identical); trap 0, odr 0 outside the baseline, override_check 0 findings (89 hooks), cc 0 fatal, pun_check as
HEAD, the determinism audit OK.

Merqury with both rules on and the computers' glue level forced to 0 (a diagnostic switch, not in the patch): rider 1 at
17,626, riders 2-5 at 18,383-19,195 (with the glue: 60,289-71,780). Tricky's own catch-up was not located in this round
(no 0.909 constant, SSX 3's warp factor, in SLUS_203.26's code; its 1.1 sites not read): whether Tricky's computers
would also wait for a stalled human is open. Next: the rules on again once the passive gate measures the computers
without the human's stall (or with a racing human), and the human's deep-powder stall (Tricky surface 4, a provisional
row).

## 28. The speed and trick boosts' gameplay (round R5, 2026-12-06)

*Read statically in SLUS_203.26 (the user's disc, read only) and in SSX 3's matched C (src/); runs on Linux -O2
lockstep, Quick Play race, 1 human (the autopilot) + 5 AI, seed 1. Importer / compiler 26, IR 1.21 (IR.md 30),
behaviour member 12, .ptc 3 (COMPILER.md 27). **[verified]** = read in the code and checked in runs; **[I]** =
inference.*

### 28.1 The records [verified: 0x13c400, 0x13c424, 0x11e910, 0x11e930, 0x2340b8, 0x234308]

- The hit chain's dispatcher (0x13c3d8 onward) runs a record on the rider of the hit (context +232) with the record's
  f32 (+8):
  - **17, the speed boost** (0x11e910): rider +308 = max(itself, the value); then 0x2340b8 (the HUD at 0x343050:
    message 115 queued for a human rider, +1052 == 1).
  - **18, the trick boost** (0x11e930): rider +312 = max(itself, the value), +316 = 1; then 0x234308 (the HUD).
- No mode test, no rider-kind test: a computer takes a boost as a human does (only the HUD message is the human's).
- The values are seconds: Alaska, Elysium, Garibaldi, Megaplex, Merqury and Mesa 5 / 15; **Aloha and Snowdream 3 /
  10** (the importer's survey: 39 boosts, 21 speed and 18 trick... per world: Alaska 5 + 4, Aloha 2 + 2, Elysium 1 +
  2, Garibaldi 2 + 3, Megaplex 2 + 2, Merqury 7 + 5, Mesa 3 + 3, Snowdream 2 + 2).
- The chain then fires nine particle records and a State node of argument 2: the boost dies (§20.4, as a gem: hidden,
  no collision) for the rest of the event. So **a boost serves one rider, the first to reach it**, and has no
  per-rider cooldown.

### 28.2 What the timers do [verified: 0x117914, 0x1179a4, 0x109950, 0x100598, 0x11c6b0 -> 0x108368, 0x136190]

- **The countdown** (0x117914, in every rider's update): +308 and +312 lose 1/60 a frame, floored at 0.
- **Speed (+308):**
  - **The top speed** (0x1179a4): on the ground (motion state not 1), the cap's target is 3347.22 cm/s while +308 runs,
    else by the boost (+304) and its meter (+28): above 0.666 3347.22, above 0.334 3072.14, above 0 2932.43; none
    2788.84. The cap (+452) jumps up to its target and falls 3.47 a frame; a faster rider's velocity is scaled down
    to it. So a speed boost rides at the top speed of a boost with the meter above 2/3.
  - **The push** (0x109950, the ground's boost force): the boost term is max(+304, 5.5 x the path factor) while +308
    runs (the path factor: 1 within 30 degrees of the path heading, falling to 0 at 60), times (0.08 - |edge|)
    x (1053.45 x the slope's forward z + 2350.3).
  - The boost trail (0x136190: +304 or +308 running).
  - Not read by the boost button (0x11d058): the meter still burns.
- **Trick (+312, +316):**
  - The take-off (0x126f74 writes the stick's spin and flip rates into control state 16's object, rider +1856 +44 /
    +48; [I] the names): on entering state 16 (0x100598) both are x 1.6 while +312 runs, before their clamp (1.396).
  - **Leaving the air ends it:** the motion-state change (0x11c648) runs the old state's exit (table 0x366050); state
    1's (0x108368) zeroes +312 and +316. So a trick boost lasts until its time runs out or the rider leaves the air.
  - +316 lights the rider's glow (0x131b20, 0x135748: rider +23264's colour; presentation).
- **Who takes them:** Tricky's static-object test (0x125088) is called from the updates of motion states 1, 2 and 3
  only (0x1089f8 in 0x108378, 0x10ae80 in 0x10a0d8, 0x10c004 in 0x10b0d0: the air, the ground, a rail), never in a
  wipeout (5) or states 4 / 6. The same test takes gems and boosts. **[Corrected in 42.1 (round T5F15): states 5 (a wipeout) and 6 run it
  too (0x10c7dc, 0x110730) with the mask 0xfc3; only state 4 has none.]**

### 28.3 SSX 3's descendant [verified: src/ai/computer.cpp, rider.cpp, handplantcontrol.cpp, ai.cpp, ridermetrix.cpp]

SSX 3 kept the mechanism (no retail SSX 3 world uses it; cRider::flagEventWorld kinds 1 / 2 reach it):

Tricky's rule, then SSX 3's (same or not):
- **Taking a boost:** +308 = max(t, v) (0x11e910); +312 = max(t, v), +316 = 1 (0x11e930). SSX 3:
  mPowerUpBoostTimer / mPowerUpTrickTimer += v (cRider::flagEventSpeedBoost / flagEventTrickBoost; the icon sounds 0
  / 1, the announcer). **The add differs.**
- **The countdown:** 1/60 a frame (0x117914). SSX 3: cRider::updateBoost (mTimeScale / 60), the trick timer held at
  its last frame in the air. Same but the hold.
- **The push:** max(+304, 5.5 x the path factor) (0x109950). SSX 3: cGroundMotion::getBoostForce, max(0.17 x
  mBoostStrength, 5.5 x the path factor), 1052.77 / 2350. The rule is the same; SSX 3's path factor falls from 1 at
  0 to 0 at 90 degrees.
- **The top speed:** 3347.22 while +308 runs (0x1179a4). SSX 3: cRider::updateTerminalVelocity reads mBoostStrength
  only. **Not kept.**
- **The meter:** burns as usual. SSX 3: cRider::setupBoostWarp does not burn while mPowerUpBoostTimer runs. Differs.
- **The spin:** x 1.6 at the take-off (0x100598). SSX 3: cSpinControl::update x 2, predictSpinSec / FlipSec x 0.5.
  The factor differs.
- **The end of a trick boost:** leaving the air (0x108368). SSX 3: a landing that earns boost (cRider::flagEventLand);
  a wipeout or a reset ends both. Close.
- **Presentation:** the trail and the glow. SSX 3: cSpeedBoostFX, cTrickBoostFX, cAirStreamerFX. Same.

### 28.4 The port (round R5)

- **One test.** The boosts are pickups (behaviour `pickup`, `effect` speed_boost / trick_boost, IR 1.21): the
  importer's `_pickup` reads records 17 / 18 as it reads 14, with the box, the world box and `dead` from the State
  node. pc/tracks/race.cpp's Pickups takes them in the tick (hook tick_input, before cAI::update; also in a rollback's
  re-simulation) with R2G's test (the body box against the world box, the sphere against the box through a face).
  Their particle rows are now `pickup` rows fired by that hit (not in a re-simulation); R2H's second test on presented
  ticks (particles.cpp) and the .ptc's boxes are gone (.ptc version 3).
- **Who:** TakesPickups is Tricky's rule: a rider in MS_Ground, MS_Air or MS_Railslide (Tricky's 2, 1, 3), not past
  the finish. A rider in a wipeout, a reset (MS_Static) or SSX 3's own handplant (no Tricky state; [I]) takes no
  pickup. This also applies to the gems (before R5: any rider not resetting).
- **The effect:** SSX 3's own events, with Tricky's arithmetic: SpeedBoost / TrickBoost call cRider::flagEventSpeedBoost
  / flagEventTrickBoost with what max(t, v) adds (their sounds play; Tricky's HUD message is not shown), then store the
  timer as max(t, v) exactly. SSX 3's rider reads the timers by its own rules (§28.3: the push, the spin, the trail
  and glow, the countdown, the landing).
- **The top speed** (rider rule `powerup_keeps_top_speed` false, the rules word's 8; hook track_powerup_speed in
  cRider::updateTerminalVelocity): while mPowerUpBoostTimer runs, the boost row of SSX 3's top-speed table is the full
  bar's (3, mBoostStrength 1.0: the bar above 2/3), as Tricky's cap is its full meter's. SSX 3's smoothing, its air
  limit (3333.33) and its fakie rule stay.
- **Kept as SSX 3's (its own tuning of its own rider):** the add (only max is stored), the trick timer's hold in the
  air and its end on a landing that earns boost, the spin factor 2, the meter not burning during a speed boost, the
  path factor's shape.
- **The state:** the boost's instance record (dead after its hit: game memory, restored by cWorld::resetMap and a
  replay's restart) and the riders' timers (cRider fields) are in the rollback set. No per-rider visit state is needed
  (a boost dies on its first hit), so no ring.
- **The AI:** SSX 3's computers take boosts as Tricky's do. Whether Tricky's computers steer for them (the AI paths'
  weights near boosts) is round R4's / R4C's.

### 28.5 Checks (round R5)

- **Imports and races:** all 11 worlds import (IR 1.21), compile (33 worlds) and validate clean; the autopilot races
  end with no fault on all 11. Boosts taken: Alaska 7, Aloha 2, Merqury 4, ... (by humans and computers).
- **A speed boost against Tricky's rule** (scratch trace build; the same run with the effects off from the hit):
  - Aloha (3 s), computer 2 at AI tick 1245 on the ground, 2628 cm/s: its timer reads 2.95 three ticks later and 0
    at tick 1425 (180 ticks: 3 s at 1/60 a tick, as 0x117914). Its top speed goes from 2830-2943 to 3288-3328 (the
    full bar's row) and its speed is 20-130 cm/s higher for the 3 s (2951 against 2838 at its best).
  - Alaska (5 s), computer 3 at AI tick 5392: the timer 4.77 at 5406 (14 ticks), 0 at 5692; the top speed 2738-2917
    against 2366-2429 on the ground, its speed up to 370 cm/s higher.
- **A trick boost:** Merqury (15 s), computer 1 at AI tick 3128 before a jump: the timer runs in the air (14.63 to
  12.73), the jump's trick scores 4550 points against 3050 without (+1500: the faster spin, SSX 3's x 2), the bar
  0.88 against 0.73, and the timer ends at the landing (tick 3270; Tricky's 0x108368 ends it on leaving the air).
  Aloha (10 s), the autopilot human at 3716: the timer counts down on the ground and in the air (9.73 ... 7.73) and
  ends in the wipeout that follows the jump (3882, motion state 2; SSX 3 ends both timers in a wipeout).
- **One test, once:** R2H's particle bursts fire on the same hit (pickup rows); a dead boost is not taken again
  (none taken twice in 11 races; the replay repeats the same takes).
- **The passive AI gate** (the human without input; the computers' finish ticks summed, against fork 28d1c43e):
  Megaplex seed 1 identical (one trick boost taken). Aloha: seeds 3 and 5 identical (no boost taken), seed 2 -1.7%,
  seed 4 +1.1%, **seed 1 +5.9%** (all four computers 500-600 ticks later; 19 resets against 13). Merqury: seeds 1 /
  2 / 3 +1.9% / +0.4% / +0.1%, the winner earlier on seeds 1 and 2; resets 21 / 25 / 24 against 17 / 28 / 26. A
  boost's take changes every later tick, so the runs diverge (chaotic, as R4B's passive stalls); no systematic loss
  over the seeds, but Aloha's seed 1 is worse.
- **Rollback:** the sync test (K = 8, WRONG = 2) through the whole autopilot race on Aloha (2 boosts taken) and
  Merqury (4): no mismatch, and the tick logs equal the plain runs' (11,971 and 20,189 common ticks).
- **Windows -O2 = Linux** on Aloha's race to race tick 4800 (both boosts taken at the same ticks); classic identical at
  -O0 and -O2 (3000 race ticks); elf_check (the retail checksum; the hybrid byte-identical); trap, odr, override, cc,
  pun_check (as at the base) and the determinism audit clean; layout_check 10,284 KB of room (the box table gone).

## 29. Tricky's AI catch-up, deep powder, a racing human's gate (round R4C, 2026-12-06)

*Read statically in SLUS_203.26 (the user's disc, read only); runs on Linux -O2 lockstep, Quick Play race, 1 human + 5
AI, seed 1. Importer / compiler 27, IR 1.22 (IR.md 31), behaviour member 13 (COMPILER.md 28). **[verified]** = read
in the code; **[I]** = inference.*

### 29.1 Tricky has a catch-up: the time warp [verified: 0x1384b8, 0x13a0f0, 0x11cff0]

Tricky's computer getControlCmd (0x1384b8) is SSX 3's: it clears the command, calls its setupWarp (**0x13a0f0**) and
moves the rider's time scale (rider +300, the factor on the physics' 1/60 s step, as SSX 3's mTimeScale: 0x1083c8)
toward the result by at most **0.008446 a tick** (**0x11cff0**; SSX 3: 1/1200 = 0.000833), then switches on the
control state. R4B looked for SSX 3's 0.909 and found none because Tricky's rule has other constants:
- **The gap is measured in the world, not along the course.** rel = -(distance x cos(direction - heading)): the
  horizontal distance and direction from the computer to its rival come from a table the race manager fills every
  tick (**0x115a80**: rider +64 + 32 x other, XY length and atan2), the heading is the computer's AI path direction
  (**0x118090**: atan2 of the path's point 800 cm past the rider's path position minus that position, rider +880).
  So rel is how far the rival lies behind the computer along its line (negative: ahead of it).
- **The warp:** rel below the behind threshold k (rider +260, negative): ((rel - k) / k + 1) x **1.135985**; above
  the ahead threshold k2 (+264): **2.048727 / (rel - k2)**; else 1; then clamped to **0.700055 - 1.502260**. Past k2
  by 3 cm the slow-down is the clamp's 0.70: a leading computer runs at 70 % time, never SSX 3's 0.17.
- No rival (+256 = -1): 1.

### 29.2 The rivals and thresholds [verified: 0x115100, 0x113820, the tables; I: noted]

The race manager's update (0x113820) runs the table (0x115a80), then **0x115100**, which works on every 6th of its
ticks (+24 % 6), with 2 or more riders and a human (else the last values stand). It places the riders (by finish time,
else by progress, 0x1170d0) and then by the game mode (G+11004, G = 0x32b390; names at 0x347ff8: 0 PRACTICE_KNOCKDOWN,
1 PRACTICE_FREERIDE, 2 PRACTICE_RACE, 3 PRACTICE_SHOWOFF, 4 CIRCUIT_RACE, 5 CIRCUIT_SHOWOFF, 6 LESSON, 7
PRACTICE_TIMEDRACE, 8 DEMO, 9 TEST; "PRACTICE" is the single event):
- **0 (knockdown):** each rider's rival is the rider one place ahead (the leader's, the second), thresholds +/-517.34.
- **2 and 4 (races):** the computers, in place order, are dealt to the humans, in place order, in blocks of riders /
  humans (one human: all five on it). L = the race path's length (world +16 +56; 1 if not above 0) is the default
  for both thresholds (k2 = L, k = -L: never reached). Then for a computer in slot s (its rider index), with E and B
  the course's two values (below) and F, P the difficulty's:
  - **ahead of its human in place:** k2 = A[s] + B x F + (the human's best progress < E ? best x (1 - P) : 0);
  - **behind or level:** k = (best < E) ? -L : Bh[s] + B x F.
  The human's best progress is rider +888, the best of +884 (the race path's length less the distance left, 0x118300).
- **Other modes:** no rival.
Tables (cm, slot 0-5; slot 0 is the human's): PRACTICE_RACE behind Bh 0x365060 = -800.2, -1101.8, -1415.9, -1809.3,
-3506.8, -3912.0; ahead A 0x365078 = 6030.4, 5509.7, 5008.2, 5000.7, 4017.7, 1508.2; CIRCUIT_RACE 0x365090 / 0x3650a8 =
-1869.0 .. -4086.2 / 5014.8 .. 2022.4. Difficulty (PRACTICE_RACE: G+11028, the single event's selector 0x29b920,
texts 3272-3274; CIRCUIT_RACE: the low half of G+11020): 0: F = 0.6007, P = 1; 1: F = 0.4007, P = 0.5; 2: F = 0.3501,
P = 0 (CIRCUIT_RACE 0.6001 / 0.4 / 0.3505). The course (G+11000, the course table 0x332f28: 0 Garibaldi, 1 Snowdream,
2 Elysium Alps, 3 Mesablanca, 4 Merqury City, 5 Aloha Ice Jam, 6 Pipedream, 7 Untracked, 8 Tokyo Megaplex, 9 Big Air
Dome, 10 Trick Tutorial, 11 Alaska, 12 the front end) picks E and B (jump table 0x3650e0, cases 0x115624-0x115710):

| Course | E, early distance (cm) | B, offset (cm) |
|---|---|---|
| Garibaldi | 140,005.7 | 1,532.4 |
| Snowdream | 125,085.1 | 907.7 |
| Elysium Alps | 159,083.5 | 421.2 |
| Mesablanca | 138,040.5 | -504.2 |
| Merqury City | 142,028.9 | 503.5 |
| Aloha Ice Jam | 131,061.6 | 46.7 |
| Tokyo Megaplex | 40,011.4 | 0 |
| Alaska | 160,036.5 | 0 |
| Pipedream, Untracked, Big Air Dome, Trick Tutorial | 0 | 0 |

So a computer that leads its human is held to 70 % time once it is a few metres to tens of metres ahead along its
line (A + B x F: 15-63 m in a single event); in the first 1.3-1.6 km of most courses at harder settings it may lead by
up to the human's progress before that. One behind its human is sped up past 8-39 m behind, but not while the human
is in that early stretch. **A stalled human:** its computers keep their slow-down while they lead it by more than k2
in the world along their line; R4B's Merqury computers would have run at 0.70 time instead of 0.17-0.3.

**Also relative to the rival, not ported:**
- **The skill switch (0x13a220, every 60 game ticks):** a computer's skill scalar (+2156: the start timing 0x138628,
  the jump setups 0x1372f8 / 0x1375c8, the prewind 0x139d58, the stuck rule 0x139ab8) is its lower value (+2164)
  while it leads its rival in place, its higher (+2160) otherwise; the pairs come from the mode and difficulty
  (0x13a2b0). SSX 3's computers have no such scalar (mRiderDifficulty / mTrickDifficulty, their own uses): a later
  round.
- **The stuck rule's tail (0x139ab8, 0x139cf0-0x139d40):** in control states 19-20 it also asks isFarBehind (0x1399a8)
  and isFarAhead (0x139a30), Tricky's forms of SSX 3's (the same thresholds and gap). TRICKY.md 27.5 called 0x139ab8
  SSX 3's; this tail is not (SSX 3's isFarBehind / isFarAhead have no caller). Not ported.

### 29.3 Deep powder: Tricky's surface 4 [verified: the code paths; values open]

- **Tricky's physics read a row per surface** of 100 bytes ((G2->1840)->36 + 100 x the rider's surface +656, G2 =
  *0x337c58: 0x10a0e4 / 0x10a1a0; the ground motion 0x109878 takes +0 and +36 as its two drags). The rows are not in
  the ELF's data (a scan for 20 rows of 100 bytes finds none) and not in DATA/CONFIG/SNOW.INF (the snow sounds'
  script): they are loaded or built at run time, by code not located in this round. So Tricky's values for surfaces 3
  and 4 are not read.
- **Its code treats 3 and 4 as one class:** `surface - 3 < 2` at 0x10aa58, 0x126a8c, 0x12eda4 and 0x12f820, and the
  board spray (0x132648, jump table 0x369a60) gives both the same factor (0.01666; 1, 2, 8, 15, 16: 0.02856; ice 5:
  0.1998).
- **SSX 3's does the same with 2 and 3** (eST_Snow_Powder, eST_Snow_DeepPowder): `surface - 2 < 2` or the pair in
  src/camera/camera.cpp, src/ai/ai.cpp, src/seg/seg_14B10.cpp, src/ai/control/handplantcontrol.cpp and
  src/visualfx/boardtrailfx.cpp; their physics differ by their tSurfData rows (the loaded cSurfPropCache).
- **So the mapping 3 -> IR 2 (powder), 4 -> IR 3 (deep powder) keeps the pair and its order** (Tricky's second is the
  "Slow" one, a second-hand name; SSX 3's second the deep one): confirmed in form, the physics values open until
  Tricky's rows are read (a memory read in the reference PCSX2 of (G2->1840)->36 in a race would give them). Not changed:
  surfaces.py stays `provisional` for 3 and 4. The passive human's stall (27.6) is SSX 3's deep-powder row; with no
  input it does not leave the slope there in SSX 3's physics.

### 29.4 The port: Tricky's catch-up on imported tracks (pc/tracks/catchup.cpp)

A world whose manifest has `catch_up` (importer 27: every Tricky world; IR.md §31, COMPILER.md §28) runs Tricky's
rule through the hook `track_warp` in cComputer::getControlCmd, in place of SSX 3's
`updateTimeWarp(setupWarp())`; SSX 3's courses (no behaviour member, or no bit) are unchanged.
- **Every 6th AI tick** (tick_input): 0x115100's dealing and thresholds, with SSX 3's places (RaceRanking) for Tricky's,
  the rider's index for Tricky's slot, the human's track-path progress (its track path's BaseDistanceLeft, the distance
  left at the path's start, less MinDistanceLeft, at least 0) for +888, BaseDistanceLeft for L. SSX 3's game path picks
  the mode (single event: PRACTICE_RACE; world circuit: CIRCUIT_RACE; another event: no rival; multiplayer, which is SSX
  3's online path: SSX 3's rule, no warp, as Tricky has no online play); SSX 3's race difficulty (the profile's 0-2,
  cBENewPlayerInterface::getDifficultyLevel as updateRiderDifficulty asks it) stands for Tricky's single-event setting
  (0-2: both rank easy to hard) **[I: the pairing]**.
- **Every computer's command:** rel from the rival's and the computer's positions (XY) along the computer's AI path
  heading (its path position to the path's point 800 cm on; the two points meeting: heading 0, as 0x118214); the
  warp, the clamp and the 0.008446 step on mTimeScale. rel is computed as the dot product with the unit heading
  (Tricky: the length x the cosine of the angle difference; equal but for rounding; no libm call, so both hosts agree).
- **[I] Differences in timing:** Tricky's race manager fills the distance table each tick before or after its riders'
  commands (not settled); the port measures at the command. Tricky's 6-tick phase is its race manager's tick count;
  the port's is the AI tick.
- **Not ported:** the skill switch and the stuck rule's tail (29.2); mode 0 (knockdown: SSX 3 has no such event).

### 29.5 The racing human's gate: the rules stay held

Fork b28c571e (R5's boosts on) + this round, Linux -O2 lockstep, Quick Play race (race_s1: 1 human + 5 AI, seed 1),
**the autopilot human** (SSX3_TRACK_AUTOPILOT: a racing human), to the race's end + 3 s (the race ends at the human's
finish, so a computer behind it has no time). Worlds: **aa** the rules held, SSX 3's rubber band (catch_up dropped);
**ab** the rules held, Tricky's catch-up (importer 27's default); **ac** both rules on (reset_in_place / path_scoring
false) and the catch-up. Human: place and race tick; computers: those finished by then (first-last).

| Course | aa: human; computers | ab: human; computers | ac: human; computers |
|---|---|---|---|
| Alaska | P1 18,763; 19,161 | P1 18,763; - | P2 18,893; 18,759-18,960 |
| Aloha | P1 9,139; 9,452 | P1 9,139; 9,381-9,452 | P1 8,484; - |
| Elysium | P1 19,997; - | P1 19,879; 19,986 | **no finish** (2,789 m left); 23,444-26,061 |
| Garibaldi | P1 14,023; 14,339 | P1 14,023; 14,339 | P1 14,032; - |
| Megaplex | P2 17,187; 16,440 | P3 17,192; 16,747-17,294 | P1 16,401; 16,414-16,722 |
| Merqury | P2 17,842; 17,530-18,040 | **no finish** (710 m left); 18,178-19,454 | P3 18,041; 17,485-18,244 |
| Mesa | P1 12,051; 12,093-12,411 | P5 13,027; 12,721-12,906 | P4 12,775; 12,566-13,058 |
| Pipedream | P2 5,034; 4,495-5,280 | P5 5,034; 4,667-5,293 | P4 5,694; 4,341-5,804 |
| Snowdream | P1 9,560; - | P1 9,560; - | P2 10,063; 9,649 |
| Trick Tutorial | P3 955; 932-1,001 | the same | the same |
| Untracked | P2 15,279; 15,065-15,435 | P2 13,347; 13,274-13,523 | P2 13,452; 13,445-13,580 |

- **The rules (ac against ab) fail the gate on Elysium:** the human takes another line from about race tick 8,000
  and from 10,860 is in a railslide (motion state 4, MS_Railslide) that swings back and forth through a rail's low
  point at (120.9k, 70.1k, -113.4k) and settles there: 915,000 ticks in MS_Railslide at 15-64 cm/s, to the run's
  limit. SSX 3's railslide step (cRailslideMotion::step) has no low-speed exit; a player jumps off, the autopilot does
  not. **This is the passive run's Mesa railslide in place (27.6)**: one rail trap, met by whichever line reaches
  such a rail; the rules only change the line. With one rule each the human finishes (reset only: P2 20,103; path
  switch only: P1 21,085). Also worse with both on: Alaska (P2, +130 ticks), Pipedream (+660 ticks, 11 s), Snowdream
  (P2, +503), Untracked (+105), Garibaldi (+9; its computer outside the window). Better: Aloha, Megaplex, Merqury
  (the human finishes, the computers 17,485-18,244, inside 22.2k), Mesa. **So the rules stay at SSX 3's** (importer
  27, `RIDER_RULES` true), with Tricky's jump decode and its catch-up on. A rail round: Tricky's own railslide exit
  (its rail step) against SSX 3's.
- **The catch-up's default run on Merqury (ab):** the human is deflected into PLAYTEST_USER_1 G1's walled pit at
  (62.3k, 249.0k, -193.8k), 710 m short, and rides in it at 10-12 m/s to the run's limit (R3's seed-1 run met the same
  pit without the catch-up). The computers finish at 18,178-19,454. Not the catch-up's fault but its consequence: the
  race around the human differs (contacts, the line); G1 stays a geometry question (is the pit in Tricky, with a way
  out?).
- **Tricky's catch-up (ab) against SSX 3's rubber band (aa):** the computers race the human more closely: more of
  them ahead of it on Megaplex, Mesa and Pipedream (a leading computer slows to no less than 0.70 time, not to SSX
  3's crawl); the human's time rises on Mesa (+976 ticks) **[I: the computers near it; contacts not counted]** and
  falls on Untracked (-1,932) and Elysium (-118); Merqury: the pit (above).
- **The passive gate (a separate figure; R4B's input-less human), held (pb) and on (pc), both with the catch-up,
  LIMIT 240 s:** every computer finishes on every course in both (4 of 5 where the race ends at the human's finish:
  Aloha and Untracked held, Untracked on), none waiting at SSX 3's crawl (R4B: 60-72k on Merqury); the fifth computer
  at 7,173 (Pipedream) to 31,137 (Elysium) held, 5,744 to 28,456 on; faults 0. **Merqury:** 21,686-23,764 held,
  21,441-24,591 on: above R4B's 22.2k (SSX 3's glue off, 17.6k-19.2k) because a computer leading the stalled human
  runs at 0.70 time, which is Tricky's rule. The passive human finishes on 5 courses held (Aloha, Elysium, Megaplex,
  the Trick Tutorial, Untracked) and 2 on (the Trick Tutorial, Untracked).

### 29.6 Do Tricky's computers steer for boosts? (R5's question)

- **Not in the path score:** Tricky's AI path switch (0x118830, 27.4) scores a path by distance and its weight
  (record extra 100, 0-100) against a target of 50, or 0 / 100 by a mode word, a rider value and the place (not
  ported); no term reads a pickup or a boost. Its computers take a boost that lies on their line (R5's pickups test).
- **The weights:** most paths are 50; the rest are 20 / 80 pairs, 100, 0 or 25 / 75 (Alaska 22 of 105, Aloha 26 of
  85, Elysium 50 of 195, Garibaldi 8 of 90, Megaplex 11 of 73, Merqury 20 of 152, Mesa 7 of 68, Snowdream 5 of 43,
  Pipedream none). Whether the 100s and 80s are the boosts' lines is not measured (the boosts' world positions
  against the paths: a later round).
- **In the port:** the weights act only with path_scoring false (Tricky's switch, held, 29.5) and with the target 50
  only; with the rules held, SSX 3's cComputer::scorePath picks the paths and nothing steers for boosts. Nothing is
  added for it in this round.

## 30. Tricky's rail spheres, its stuck rule's end, Merqury's sewer wall; the held rules on (round R4D, 2026-12-06)

Fork 2d587247 (R4C) + this round's patch. The traps of 29.5 (Elysium's rail, Mesa's passive railslide) and
PLAYTEST_USER_1 G1 (Merqury's walled pit), from Tricky's code and data (SLUS_203.26).

### 30.1 Tricky's railslide has no low-speed exit [verified: 0x10b0d0, 0x100908, 0x10bf6c]

- Tricky's rail step (0x10b0d0, motion state 3) and its railslide control (0x100908, control state 15, entered only
  from the rail landing 0x125cb8) test no speed, slope or timer. The rider leaves the rail when the spline or the
  board test fails (0x10bf6c: motion state 1, control state 16) or by a jump. A Tricky rider can stand on a rail as
  SSX 3's can: **nothing to port as an exit.**

### 30.2 Where the port differs: the rail's object spheres [verified: 0x10c000, 0x125088, 0x126250; the runs]

- **Elysium's trap** (a diagnostic build's prints): the autopilot human descends a rail and at (120.9k, 70.1k,
  -113.4k) cRider_checkObjectCollisions, run from cRailslideMotion::resolve with sphere mask 22, turns its velocity
  (1,092, 438, -892 to -521, -215, 478) off the rail's own model (Tricky instance 2457, model 63, solid mesh 89); it
  rides back up, down again, and swings there without coming to rest.
- **Tricky's rail step's tail (0x10c000):** `li v0,3` to rider +1172 (the sphere tree at +1136, its mask at +36), then
  the object test (0x125088) and the terrain test (0x126250), then -1. SSX 3's cRailslideMotion::resolve has the same
  three steps with 22 for the objects and 3 for the terrain. Tricky's other masks: the ground 3 (0x31d300), the air
  0xfc3 (0x31d310); SSX 3's ground 3. So 3 is the board's spheres in both games, and **Tricky meets objects on a rail
  with the board only**, SSX 3 with its body spheres. **[Corrected in 42.1 (round T5F15): the air tests with -1 (every
  joint); 0x31d310's 0xfc3 is the wipeout's (states 5, 6). Mask 3 is joints 0 and 1, the upper back and the head in
  Tricky (lowerspine and head in SSX 3's tree): on a rail both games meet objects with the back and head, not the
  board. The hook below is unchanged: it gives SSX 3's rail the same two spheres.]**
- Tricky's object test does not turn the contact normal to the rail's up vector (it projects it on the ground normal
  in motion state 2 only); SSX 3 does in MS_Railslide. A diagnostic run without SSX 3's turn changed nothing on
  Elysium (the human finished later, 2 resets): not ported.
- **The port:** rider rule `rail_body_spheres` false (IR 1.23, importer 28; the rules word's bit 17, behaviour member
  14; COMPILER.md 29): hook `track_rail_spheres` after SSX 3's `sphMask = 22` sets 3 (pc/tracks/race.cpp). SSX 3's
  courses and an uber grind keep 22.
- **What it does at the trap** (diagnostic build, rules on + the catch-up): the human still stops at the spot (1,407
  to 366 cm/s in 10 ticks at race tick 11,260) and swings at 4-300 cm/s, but now comes to rest (55.6 cm/s) and is
  reset at 11,479, 3.5 s later, after which it finishes (P1, 20,517). **[I: the reset is SSX 3's own (the impact
  accumulator of cRider::updateSplit3 is the likely trigger: no port rule starts a reset); not traced.]**
- **Mesa's passive railslide (27.6; R4C's pc, the rules on) is another trap:** the input-less human slides back and
  forth through a rail's low point at (82.6k, 32.1k, -67.9k) with no object contact, and stays there with Tricky's
  spheres too (2,258 m short, tick for tick R4C's pc). Tricky's rail has no exit for it either (30.1) **[I: an
  input-less rider would stay on that rail in Tricky as well; not run in Tricky]**; a player jumps off. With the
  rules held (the default) the passive human misses that rail and finishes (R4C's pb and this round's p0 alike).

### 30.3 The stuck rule's end (0x139ab8) [verified: 0x139ab8-0x139d54, 0x1399a8, 0x139a30]

- **For whom:** computers only (0x139ab8 is the computer's; a human has no timer reset in Tricky, 27.5).
- **After how long:** the heading count (+2200) as SSX 3's: 61 ticks more than 60 degrees off; the wander count
  (+2196): more than 222 when the skill scalar (+2156) is 1.0, else count x scalar / 31.41 (0x41fb4969) more than
  222. In motion state 3 (the rail) any heading count resets at once and in the air (motion state 1) an air time
  (rider +22524) over 30 s does, as SSX 3's.
- **The end (0x139cf0-0x139d40):** in control states 19-20 the reset is (stuck or isFarBehind) and not isFarAhead,
  with no target test (isFarBehind 0x1399a8 / isFarAhead 0x139a30: the rival's distance along the computer's heading,
  rider +256's slot of the table at +64, against +260 / +264, R4C's thresholds); in the other states stuck and no
  target (+2192 < 0). SSX 3: stuck, and in a state other than CS_Wipeout also no target.
- **Not ported:** Tricky's control states 19 and 20 have no SSX 3 counterpart found (its control-state setter
  0x11c7d8, through 0x11f608, is called with the constants 1-4, 14, 16 and 21 only), and the skill scalar is not
  ported (29.2). For the traps nothing changes: they are the human's, and Tricky has no reset for a stalled human.

### 30.4 Merqury's G1 pit: the sewer's brick wall [verified: the SSF chain, 0x1466b8; the runs]

- **The pit** at (62.3k, 249.0k, -193.8k) is closed by Mdl_BrickWall_Sewer (instance 3819, solid drawn mesh 938).
  In Tricky the wall breaks: its trigger (instance 3817, an undrawn hit mesh; record 292, slot 372) runs effect 870:
  State 2 (dead) on itself, sound 43, State 2 on the wall (3819), MeshAnim (type 0, velocity 200, -200, 100, VelScale
  1) on the wall's debris twin (3818), particles on 3816. A rider who reaches the wall rides through.
- **The port's difference:** the importer left out a MeshAnim with a start velocity, so the trigger's chain was
  refused, the trigger not emitted and the wall stayed solid.
- **Tricky's MeshAnim (0x1466b8):** a nonzero velocity becomes the start velocity turned by the target's matrix (rows
  0-2 of obj +40) and scaled by VelScale, with no contact term; SSX 3's MakeMeshAnim starts at the data's Vel (world)
  plus the contact's direction x |speed| x VelScale. **Importer 28** writes the turned, scaled vector into
  VelX / VelY / VelZ and VelScale 0 (scripts.py). Merqury gains 3 scripts (54 to 57) and 4 bindings (401 to 405); the
  other chain with a record 5 (instance 4212, a conditional wait) stays refused.
- **The run** (R4C's build, this import, the rules held): the autopilot human rides through the pit's place at race
  tick 15,200 and on, and finishes (P6, 19,251; R4C's default: 710 m short).

### 30.5 The racing human's gate: the reset and path rules stay held

Fork 2d587247 + this round, Linux -O2 lockstep, race_s1 (1 human + 5 AI, seed 1), the autopilot human, to the race's
end + 3 s, as 29.5. Worlds of importer 28 (Tricky's rail spheres, the sewer wall, the catch-up): **a0** the rules
held (the default); **a1** both rules on (reset_in_place / path_scoring false).

| Course | a0: human; computers by then | a1: human; computers by then |
|---|---|---|
| Alaska | P1 18,763; - | P2 18,893; 18,759-18,960 |
| Aloha | P1 9,139; 9,381-9,452 | P1 8,484; - |
| Elysium | P1 19,879; 19,986 | **P1 20,517**; - |
| Garibaldi | P1 14,023; 14,339 | P1 14,032; - |
| Megaplex | P3 17,192; 16,747-17,294 | P1 16,401; 16,414-16,722 |
| Merqury | **P6 19,251**; 18,183-19,161 | P3 18,041; 17,485-18,244 |
| Mesa | P5 13,027; 12,721-12,906 | P4 12,775; 12,566-13,058 |
| Pipedream | P5 5,034; 4,667-5,293 | P4 5,694; 4,341-5,804 |
| Snowdream | P1 9,560; - | P2 10,063; 9,649 |
| Trick Tutorial | P3 955; 932-1,001 | the same |
| Untracked | P2 13,347; 13,274-13,523 | P2 13,452; 13,445-13,580 |

- **a0 is R4C's ab tick for tick** (the tick logs agree to a0's end) on every course but Merqury, which parts at race
  tick 15,2xx, where the human meets the sewer wall and now rides through (P6, R4C: 710 m short). **a1 is R4C's ac
  tick for tick** on every course but Elysium, where Tricky's rail spheres let the human come to rest and SSX 3's reset
  free it (30.2): it finishes (R4C: 2,789 m short). Tricky's rail spheres change nothing else in either set.
- **The gate fails as in 29.5:** with both rules on the human is slower on Alaska (P2, +130 ticks), Elysium (+638),
  Garibaldi (+9), Pipedream (+660, though P4), Snowdream (P2, +503) and Untracked (+105); faster on Aloha, Megaplex,
  Merqury and Mesa. **The rules stay at SSX 3's** (importer 28, `RIDER_RULES` true). One seed and one autopilot
  decide this; the traps that held them are gone, so a later round can gate them on more seeds or real play.
- **Tricky's skill switch (0x13a220):** not ported (29.2: SSX 3's computers have no skill scalar to switch).
- **The passive runs (LIMIT 400 s):** the default (p0) is R4C's pb on Elysium (P5, 31,116) and Mesa (finishes,
  16,302); the rules on (p1) are R4C's pc (Elysium 1,124 m short, Mesa's rail 2,258 m short, 30.2).
- **Checks:** importer 28 imports, compiles (F / R / S) and validates all 11 worlds (its race members byte-identical
  to the gated a0 worlds); the sync test (K=8, WRONG=2) agrees with the plain runs on Untracked (17,300 ticks, rules
  on) and Merqury (20,123 rules on; 21,030 the default, through the wall); Windows -O2 = Linux on Untracked (4,800
  ticks), Merqury (16,000, the wall) and Elysium with the rules on (12,000, the rail); classic -O0 = -O2 (3,000 race
  ticks); elf_check (checksum, hybrid byte-identical); trap 0, odr in its baseline, override 92 hooks 0 findings, cc
  0 fatal, pun_check as HEAD, the determinism audit 0 findings, layout as R4C.

## 31. The crowd's reaction, sound ids 122 and 102, pc/tracks' statics on the heap (round R2I, 2026-12-06)

All read in SLUS_203.26 and the disc's data (read only); nothing of the disc in git. Importer 29; IR 1.23 and
compiler 28 unchanged (the `.cbk` member carries three more patches); pc/tracks/sounds.cpp, crowds.cpp.

### 31.1 Tricky's crowd system is SSX 3's cCrowdSys [verified]

- **The same class:** Tricky's crowd instances are 400 bytes with the current cheer at +396 (0x2213f8: index below
  +14120, base +14124), SSX 3's `cCrowdInstance` is 0x190 with `mCurrentCheer` at 0x18C (sound/crowdsys.h). The
  system-level methods are 0x221068 PlayTrickCheer(level, view), 0x221088 PlayFallCheer, 0x2210a8
  RequestAnticipation, 0x2210c8 CancelAnticipation, 0x2210e8 OpenObjectOpts, 0x2212a0 AddObject(patch), 0x221000
  SetObjectLoudness, 0x220f98 RemoveObject; the instance methods 0x21fc98 AddObject, 0x2203a8 PlayTrickCheer,
  0x220538 PlayFallCheer, 0x2206e0 CancelAnticipation; 0x2209c8 is cCrowdSys::Init.
- **CROWD.INF is byte-identical** on both discs (1,235 bytes): GLOBAL names TRICK1-3 `Cheer10/20/30.eam`, FALL1-3
  `Ahh10/20/30.eam`, ANTICIPATE1-3 `Anticipation10/20/30.eam`, ATTACK 1.0, DECAY 4.0, MAXBEND 32.0; the course
  sections are empty. The nine `.eam` files in AUDIO.BIG are byte-identical too (44-56 bytes: `MIDx`, 1, then a
  program change and notes). Their programs are 0x12 (Cheer), 0x10 (Ahh), 0x11 (Anticipation): the crowd banks'
  only patches past the three loops are 16, 17, 18 on both discs (Tricky's `Crowd.bnk` 597,552 bytes at 32 kHz,
  SSX 3's 445,552 at 16 kHz).
- **The cheer bank:** Tricky's 0x2113b0 calls Init(CROWD.INF, the course section, the views, **3**) (`li t0, 3` at
  0x21166c): the CROWD key's slot. SSX 3's cSSXAudio::InGameLoad gives 5, its own CROWD slot.
- **Who asks for a cheer:** 0x217d50 (Tricky's land sound) is SSX 3's cSSXAudio::Land: view 0 in a replay, else the
  view of a human rider (+1052 == 1, view +56); for the view's focus rider (0x20ed20) a gain <= 0 cancels the
  anticipation, below 0.25 TRICK 0, below 0.65 TRICK 1, else TRICK 2 (lui 0x3e80, 0x3f266666 at 0x217de8 / 0x217e18).
  0x2181e8 is the fall's (FALL 0-2), 0x2153e0 / 0x2175b4 the anticipation's (SSX 3's LiftWithAirTime: over 2 s of
  air). On an imported track these are SSX 3's own calls from SSX 3's riders: the same rule, nothing to port.
- **A cheer needs crowd objects:** cCrowdInstance::PlayTrickCheer returns when the instance has none
  (mNumCrowdObjects 0; Tricky's 0x2203a8 the same). In Tricky the objects are the ADL's crowd emitters (ids 97-99,
  22.8): 0x22bf60's crowd path (0x22c638) opens the options (0x2210e8), sets the volume gain x 127, the volume class,
  the position (the slot's +32, positional, external volume, no close-on-end), the view (+60), then AddObject(the
  patch) (0x2212a0 -> 0x21fc98 on the view's instance); a touched slot sets the loudness (0x221000); a freed one
  removes it with the 0.25 s fade (0x22c5a0 -> 0x220f98). SSX 3's world triggers do the same
  (cWorldTriggerInstance_Update / Stop).
- **The reaction:** CrowdBox's update (0x145c88) takes 0x2213f8(gpCrowdSys, rider +56) for the last human rider
  within 200 m: (cheer + 4) & 7. cheer is 0 (none), level + 1 (a trick or anticipation cheer), ~level (a fall's), so
  a quiet crowd gives 4, a cheer 5-7, a groan 3-1 (pause table 22.6: 200 / 100 / 50 at 4-6, 0 at 1). SSX 3's own 2D
  crowd reads the same value (cCrowdMan2d::spawnMarkers: cCrowdSys_GetCurrentCheer(gSSXAudio, 0)).

### 31.2 The port (round R2I)

- **Importer 29 (sounds.py `cheer_patches`):** a course with crowd emitters keeps, besides their loops, the patches
  CROWD.INF's GLOBAL cheers play (each `.eam`'s first event, a program change, checked); `li t0, 3` at 0x21166c is
  checked. Megaplex / Garibaldi's `.cbk`: patches 0, 1, 2, 16, 17, 18 (the whole bank, 597,552 bytes).
- **pc/tracks/sounds.cpp:** R2D's per-patch crowd voices [I] are gone. A crowd emitter's slot is a crowd object of
  gSSXAudio's own cCrowdSys, made as 0x22bf60 makes it (CrowdObject: OpenObjectOpts, the volume, SSX 3's world-sound
  volume class 5 as R2D's other ambient voices, the slot's position, its view, AddObject(patch); SetObjectLoudness
  while touched; RemoveObject(handle, 0.25) when freed). While the crowd bank is attached to slot 9 every crowd
  instance's cheer bank (mCrowdBank, which Init set to 5) is 9 (CheerBank); the world's clear stops a cheer of ours
  and puts 5 back, as does round T5F5's purge before the game's audio goes (PcTracksSoundsPurge removes the crowd
  objects, then detaches the banks). So the ambient loops, their averaging, and the TRICK / FALL / ANTICIPATE cheers
  that SSX 3's rider code asks for are EA's own code playing Tricky's crowd bank.
- **pc/tracks/crowds.cpp:** the excitement is (PcTracksSoundsCheer(view) + 4) & 7 for the last local human rider
  within range: every rider of the race (cAI::Riders, as Tricky's +196 list), not R2D's two player slots, which
  also counted a computer in slot 1. The cheer is read once an update, in the sound seam's presentation scope.
- **Rollback:** the crowd system is sound memory, outside the rollback set (pc/net/sndseam.cpp). The objects are
  made in the presentation scope on presented ticks; Land's cheer calls are the game's, recorded with their frames
  and not repeated by a re-simulation. A cheer draws BXrandom (tCrowdEventData_GetRandomSample), as on SSX 3's own
  courses: the presentation generator, which the simulation never reads (pc/net/rollback.cpp, N0A5).
- **Checked (R2I):** the crowd members load with the course's sound member on both start paths (PcTracksRaceLoad ->
  PcTracksSoundsLoad, from the dev selector and from Track Packs' PcPacksStart). Megaplex / Garibaldi: 8 / 9 crowd
  objects by race tick 6000, the crowd bank on slot 9; the sound and crowd log lines of a plain run and a sync-test
  run (K=8, WRONG=2) are the same (handles and addresses aside). A scratch build asking view 0's crowd for a cheer every
  240 ticks (not shipped): the asks that found crowd objects played (a TRICK 0 at tick 240: current cheer 1, a voice
  keyed on at once; a FALL 1 at 480: -2, cleared at 485 when an emitter's last object went, as RemoveObject does); the
  others found none [I: the autopilot past the stands; the instance returns at mNumCrowdObjects 0]. Audio captured
  (SSX3_AUDIO=wav) at Megaplex's and Merqury's crowds.
  Started from Track Packs (PcPacksStart, on fork f389ba47), Megaplex and Merqury Race with the autopilot: 31 / 23
  crowd objects, the bank on slot 9, the race over (18,080 / 18,121), no fault, and a cheer of SSX 3's own (current
  cheer 3, TRICK 2) at the finish's crowd (race ticks 18,265 / 18,305, over 410 ticks later).
- **Not ported [not identified]:** CrowdBox's 7 for every crowd while the race object's word +28 is 1 (0x145cdc;
  the race object is *(*(0x337c58) + 1840) + 28, returned by a cGameModule virtual at 0x1db1a8). The word takes 1,
  3, 4, 5 and 6 at the sites read (0x117cbc: 3 and up but 5; 0x134454: 4; 0x1ae3fc: 3, with a 1/60 s clock; 0x1c7400:
  1, a 300 m draw distance), but its writer is a virtual not traced: the state's meaning is open.

### 31.3 Sound id 122 (Merqury) [verified: 0x216604, 0x20eaf0, 0x29ba50, 0x18ded8]

- **Correction (22.3 / 22.9):** Merqury's course bank `merqurycity1.bnk` has patch 122 (123 patches); the port has
  played 122 as a script sound since R2C (sounds.json scripts `{122: 1}`).
- 0x2165c8's special case calls the audio object's vtable slot +104 / +108 (vptr at +4, vtable 0x39f200): 0x20eaf0,
  an SFX_Begin push (delay 100 / 90 / 50) with bank a1 = 2, patch a2 = 122 and no position, then 0x20c948 (SFX_End):
  **a 2D voice of the same patch** instead of the positional one, when the word 0x32de88 is 4.
- The word is 0 at boot (0x18ded8, a static initializer) and written only by 0x29ba50, a virtual (vtable entry
  0x3b2e6c) that stores the byte of the table 0x3a8af0 ({0, 1, 2, 3, 4, 8, 5, 11, 7, 6}) its object's +60 -> +320
  -> +0 indexes, next to the front end's data (`mdl_medal_01`, `FEGari1`) [I: a front-end mode]. Its class is not
  identified, so when 122 is 2D in a race is open: the port keeps the positional voice (Tricky's whenever the word
  is not 4). Not ported.

### 31.4 Sound id 102, the rider's chant [verified: 0x22c7cc, 0x22dce0; not ported]

- 0x22c648's case 102 picks the swap bank by the view's focus rider (the view's rider at +164 + 128 x view of
  *(*(0x337c58) + 1840), checked against 0x20ed20): with its word +272 below 2, a random one of the character's
  chant banks (table +4 + 1,280 x (rider +1124)->+56 + 64 x k, count +16644 of the ambient manager *(0x34370c));
  2 or 3: 50 % that, 50 % a generic one (+15364 + 64 x k, count +16648); 4 and up: a generic one. The random draws are
  the audio object's virtual +32 / +36 [I: its generator].
- The tables are filled at load by 0x22dce0 from an INF's `CHARCHANTBANKS` / `GENCHANTBANKS` sections (`COUNT`, then
  per character `MOBY%d`, `ELISE%d`, `KAORI%d`, `JP%d`, `ZOE%d`, ...; strings at 0x3a18d8..0x3a1938).
- **Not ported:** the rider word +272 (a race place [I]) is not identified, and the chants are Tricky's riders'
  (an SSX 3 rider with no Tricky namesake has none). 1-4 emitters a course (Alaska 3, Aloha 3, Elysium 4, Garibaldi
  2, Megaplex 1, Merqury 3, Mesa 2, Snowdream 2) stay listed as unsupported.

### 31.5 pc/tracks' statics over 64 KB on the heap

B2's rule (docs/port/BOOT.md, "Memory layout"); none is in the rollback set (pc/ objects link between the data
marks; pc/tracks keeps its own per-tick rings) and none is freed, so the addresses the sound code holds (a voice's or
a crowd object's position) stay inside the static `Sounds`.

| Buffer | Was | Now |
|---|---|---|
| sounds.cpp `sSnd.hits` (16,384 hit handles), `sSnd.em` (1,024 emitters) | 268 KB in `sSnd` | malloc'd, first load |
| sounds.cpp `PcTracksSoundsLoad::buf` (the `.snd` member) | 180 KB | malloc'd at the first load |
| hits.cpp `sHits.ring` (Cracked's per-tick state) | 132 KB in `sHits` | calloc'd at the first pane |
| results.cpp `Save::text` | 80 KB | malloc'd at the first save |
| race.cpp `sRace.vol` (512 reset volumes) | 38 KB of `sRace`'s 87 | malloc'd with the other tables |

The emitter tables stay over a world's clear; hits.cpp's ring is calloc'd in PcTracksHitsAdd, race.cpp's table in
Tables; results.cpp's written length is now clamped to the buffer.

Left static (each under 64 KB): race.cpp `sRace` 49 KB, `sAutopilotRing` 26 KB; results.cpp `sRec` 52 KB;
freestyle.cpp 41 KB, crowds.cpp 32 KB, packs.cpp 33 KB in all.

## 32. Pipedream's snowflakes, poles and cut-out panes: Tricky's tests (round T5F6, 2026-12-06)

### 32.1 A turning pickup [verified: the ELF]
- **Narrow phase:** the per-object test 0x25bf48 tests each part of an object against the rider with the part's live
  matrix: 0x1998d0 reads the node's frames (node +96, 208-byte frames, matrix at +144). A snowflake's object 1 (an
  AnimObject, type 256) turns about z, so its box turns with it: 160 x 1,220 x 1,090 cm (Pipedream's large ones)
  is thin along x at rest and wide along x a quarter turn later.
- **Broad phase:** the static-object query 0x25b878 pairs the rider with an object by a box; for an object whose node
  type has bit 8 (an animated one) 0x25bc00 uses a cube: the min / max of the box's offsets from the position on every
  axis, so the pairing holds in any pose. The importer writes it as `spin_box` (IR.md 34).
- **The rider's body:** the body query's vtable 0x3a77d8 (constructor 0x257810): +24 the radius (0x257c50), +40 the
  one-sided triangle test 0x257988 -> 0x237480 (when +752 is set; 0x125088 sets it), +48 the two-sided 0x257a50 ->
  0x237d50, +56 the sphere body 0x257af8, +64 the box 0x257ba8. A mesh LOD's +28 bit 0 picks one- or two-sided.
- **The port:** pc/tracks/race.cpp builds the part's oriented box from cInstanceNode::getAnimMat (SSX 3's copy of the
  same node frames; the compiled hierarchy is the IR's nodes, one for one) and runs the same sphere-through-a-face test
  (`Acts`) with it.

### 32.2 The poles (`Mdl_Target_Stands`) [verified: the ELF, the SSF record]
- Their record (flags 0xa1) has the query bit 0x20 and the solid bit 0x80, so the rider's static query lists them and
  the solid response 0x125a00 runs (bounce 1e30, grip 0.5: a wall). The mesh's faces are one-sided (LOD +28 bit 0
  clear: 0x237480), facing out of the five posts (53 x 44 cm) and the top bar. **Tricky gives them collision**; a rider
  meets them only from outside. The port keeps the record (SSX 3's wall response, its 20-sphere tree against Tricky's
  one body sphere): no change, the evidence goes to the user.

### 32.3 The cut-out panes and the glass targets [verified: the SSF records; the port's runs]
- `Mdl_Crotch_Target` x2 and the 24 `Mdl_Target_Glass` are box records without the solid bit (hit-reporting only):
  Tricky's rider passes through, and the hit runs slot 1 (the break model swaps in, its junk flies).
- The port stopped riders 90 cm before a cut-out pane: SSX 3's box test read the trigger's surface by model node
  (COMPILER.md 31). Fixed in the compiler; the rider passes and the pane breaks through SSX 3's own flag-2 hit path.

## 33. Tricky's draw lists and the shatter twins (round T5F6B, 2026-12-06)

### 33.1 The draw lists [verified: the ELF]
- The model draw (0x1e1f70) files each mesh by its PBD material's flags word (+64) at 0x1e2660: 0x40000 into list 2
  with a depth key (drawn after the others, sorted), else 0x20000 into list 1 (alpha-tested), else list 0 (opaque).
  0x40000 is tested first. Every texture with alpha has one of the two bits (9.5).
- The importer (32) writes 0x40000 as `translucent` (SSX 3's sorted 0x40000 list) and 0x20000 as `cutout`; both were
  `cutout` before. Materials (course and sky), translucent / cut-out / opaque:

| World | Materials | Translucent | Cut-out | Opaque |
|---|---|---|---|---|
| Alaska | 131 | 40 | 20 | 71 |
| Aloha | 196 | 36 | 51 | 109 |
| Elysium | 139 | 32 | 19 | 88 |
| Garibaldi | 150 | 34 | 35 | 81 |
| Megaplex | 133 | 23 | 18 | 92 |
| Merqury | 243 | 49 | 18 | 176 |
| Mesa | 154 | 37 | 19 | 98 |
| Pipedream | 61 | 17 | 0 | 44 |
| Snowdream | 134 | 36 | 19 | 79 |
| Tricky | 39 | 3 | 0 | 36 |
| Untracked | 40 | 4 | 0 | 36 |

### 33.2 The shatter twins stay undrawn [verified: the port's frames]
- Pipedream's 24 glass targets (model 14: a sheet at z 0, two frame bars) each sit on a twin of model 15 (24 shard
  meshes, most at z 0), and its 2 cut-out panes on model 19's: hidden instances that only their MeshAnim node draws,
  after a hit (20.6, 32.3). Both sheet and shards are 0x40000 materials.
- The port drew every twin from the start until compiler 32 (COMPILER.md 32): the shards over the intact sheet, in its
  plane, were the glass flicker (FREESTYLE.md 12.6). Megaplex has 20 such twins, Merqury 35, Mesa 39.

## 34. Glass that breaks on a hit: the user's shortcut gates (round T5F8, 2026-12-06)

A play-test finding (M4): the glass on the shortcut gates does not break on a collision. They did not name a
course. Tricky's objects that break on a hit, from the SSF (records, collide chains; read only, scratch `dump.py`):

| world | objects | Tricky's record | collide chain | in the port |
|---|---|---|---|---|
| Merqury | `Building_cheatWindow` x8 (pairs: a building's and the glass overpass's two ends), `GlassOverpass_Middle_FB` / `_TR` x8, `MallGlassSolid` x2, `ParlamentShatterWindow` x2, `Skylight_Break`, `shieldWallGlass_A/B/C` x12 | 0x21 (drawn, hits), mesh | MakeDead + MakeMeshAnim on the `*_Junk` twin | a hit-mesh trigger (flag 2): SSX 3's collide script |
| Aloha | `Barrier_ShortcutCover` x16, `Barrier_ShortcutCoverLarge` x8: three round covers of 8 wedges, at (-3826, -32060, 14234), (5551, 33167, -33230), (20580, -3587, 41767) | 0x1021, mesh | MakeMeshAnim on the wedge itself (no MakeDead) | a hit-mesh trigger (flag 2) |
| Megaplex | `Glass_Pane` x20 | 0x1021, mesh | Cracked | pc/tracks/hits.cpp (section 20) |
| Elysium | `HalfPipeThing_Glass{A,B,C}whole` x56 | 0xa1 (drawn, hits, solid), mesh | a wait of 0.05 s, then State 2 and MeshAnim type 1 on the `Glass{A,B,C}` twin | **refused** by the importer (a State node and a MeshAnim at 0.05 s): solid, never breaks |
| Snowdream | `FenceWooden_Break1-5` | 0x1021, mesh | (wood) | a hit-mesh trigger |

**Checked** (Linux -O2 lockstep, `warp`, a scratch log of `cRider::CollideIntersectInfo` in
PcHook_track_rider_collide):
- Merqury: a warp at `cheatWindow_2` (-4089 57800 -31600) hits it at AI tick 642 and its collide script runs; the
  overpass's ends (`cheatWindow_0` / `_1`, warp -4021 101500 -58400) at ticks 1036 and 1384. The break itself (the
  pane dead, the twin's shards) was not checked by frame.
- Aloha: two warps beside the large cover (20580, -3587, 41767) did not carry the rider through its plane (the ground
  rises in front of it and the autopilot turns back): no hit, nothing settled.

**Open:**
- Which gates the user means. Aloha's round covers are the likeliest (shortcut gates).
- Then a ridden line through that gate, with the hit log, the frames, and the cover's twin.
- Elysium's chain needs a delayed State / MeshAnim (Tricky's 0.05 s), mapped from the data, not dropped.

## 35. The sorted list on the 11 worlds (round T5F7, 2026-12-06)

Importer / compiler 32 (fork ea3b25e9; 33.1, COMPILER.md 32) checked on every world by frames, on both back ends.
No code change.

### 35.1 Before / after frames [verified: lockstep frames, the software back end and D3D11]
- **Method.** One build (fork 777764ca, -O2; Linux and Windows), each world's autopilot race (`SSX3_RACE` quick race,
  `SSX3_DEV_TRACK`) once with importer / compiler 31 worlds (fork 17839ad0's tools) and once with 32 (777764ca's;
  17839ad0..ea3b25e9 changes only tools/tracks), a frame every 120 pad frames to the race's end: 1,255 pairs on Linux
  (640 x 448), 1,244 on Windows (D3D11, 1920 x 1080, compared at half size). Per pair the pixels that changed by more
  than 24 (any channel), and the dump's draw records (its sidecar) by texture and state. The tick logs of each world's
  two runs are identical over their common length on both hosts (the change only draws); race-over ticks are R2I's,
  the same on both hosts.
- **What moved.** Records of a 0x40000 material went from state 00b5c195 (alpha-sort 1, AREF 0x5C) to 00b14196
  (alpha-sort 2 with the object's depth key, AREF 0x14); no texture stopped being drawn. Records fewer (the shatter
  twins and hidden hit meshes, compiler 32): Megaplex 51,296 -> 40,526 over its Linux frames, Merqury 42,089 ->
  39,163, Mesa 27,895 -> 25,938, Pipedream 8,587 -> 4,447; the other 7 worlds the same counts.

| World | Pairs L / W | Over 1 % L / W | Most L / W | What changes |
|---|---|---|---|---|
| Alaska | 167 / 164 | 6 / 6 | 8.4 / 6.3 % | tree and sign edges; **the ice cave's curtain (textures 168, 192, 62, 77; race ticks ~15,500-16,300): holes with straight edges (35.2)** |
| Aloha | 81 / 83 | 5 / 7 | 3.8 / 7.0 % | the ice sheets and the tube's glass: their cut-out pattern gone, smooth |
| Elysium | 176 / 172 | 1 / 2 | 9.8 / 9.3 % | the crowd stands and palms: edges; D3D11: the stadium roof hides the sun's glow (35.3) |
| Garibaldi | 124 / 124 | 0 / 1 | 0.9 / 1.1 % | tree edges |
| Megaplex | 151 / 150 | 28 / 27 | 27.3 / 23.8 % | the hidden hit meshes (texture 78: a brown sheet across the first hall) and the twins over the glass tube gone: intended; D3D11: the green glass hides the sun (35.3) |
| Merqury | 168 / 168 | 16 / 11 | 28.8 / 30.8 % | the glass roofs: twins and the hit mesh gone, the panes blend over what is under them: intended |
| Mesa | 117 / 116 | 3 / 6 | 9.7 / 8.8 % | twins gone; a palm's edge dims the sun's flare (35.3) |
| Pipedream | 46 / 49 | 11 / 8 | 31.4 / 27.4 % | the glass towers and sheets blend over what is behind them; twins gone; the sun's flare hidden behind the towers (35.3) |
| Snowdream | 85 / 86 | 1 / 0 | 1.0 / 0.8 % | mesh fences, edges |
| Tricky | 20 / 14 | 0 / 0 | 0.7 / 0.2 % | forest edges |
| Untracked | 120 / 118 | 3 / 1 | 1.8 / 1.7 % | tree edges |

L: Linux, the software back end; W: Windows, D3D11 (frames after the race's end differ in number, not in content).
"Edges": a texture's soft border (alpha 21-92 on the 0x80 scale) now writes depth and is drawn in depth order; the
change is a few pixels wide. The two back ends agree frame by frame, except where D3D11's wider view holds the sun
(35.3). Contact sheets: review/t5f7/t5f7_sheet_d3d11.jpg and t5f7_sheet_software.jpg (before | after, one region
per world), alaska_curtain_*.jpg, sun_flare_d3d11.jpg.

### 35.2 Alaska's ice curtain: holes, as Tricky's own state draws them [verified: frames, the ELF]
- The curtain in the ice cave is several overlapping instances of one model (record a300, texture 168) and of
  textures 192 / 62 / 77, all 0x40000. In SSX 3's 0x40000 state a pixel with alpha over 0x14 writes depth (TEST
  GREATER 0x14, AFAIL FB_ONLY, ZMSK off: host/gfx/pcgraphicsman.cpp StateFromDrawState). The instances are sorted by
  their origins (the same depth key as Tricky's, 0x1e2680: the object matrix's row 3), which are not where their
  sheets are: a sheet drawn first writes depth, and the parts of a later sheet behind it fail the depth test. With
  importer 31 (cut-out, AREF 0x5C) the ice's pixels (alpha mostly under 0x5C) wrote no depth and every layer showed.
  Frames 15840 and 16320 of the race: the curtain smooth before, cut by straight-edged holes after, on both back ends.
  Every 4th frame over 15840-16080: the frame-to-frame change that is not smooth is the same before and after (1.23 M
  against 1.22 M pixels): the holes move with the camera; no sorting pops were measured.
- **Tricky's list 2 writes depth too** (35.4): its lists only order the draws; each mesh keeps the GS state that was
  current when it was filed, and the course is filed under the default state (depth writes on, alpha test GREATER
  0x0A). So Tricky's sorted sheets cut each other the same way, with a lower threshold (alpha over 0x0A writes depth,
  0x0A or less is not drawn at all). Not changed: the holes follow Tricky's rule (memory track-mechanics-from-data).
  The user's look at Tricky's ice cave: PLAYTEST_USER_1 O1.

### 35.3 The sun's flare behind glass [verified: frames, both back ends]
- SSX 3's lens flare reads depth at the sun (cLensFxMan::sampleZBuffer through the host's Z-sample hook). Pipedream's
  glass towers (0x40000) now write depth where their alpha is over 0x14, so the sun behind a tower no longer flares
  (frames 1080-1800 of its race); Mesa's palms dim it a little. On D3D11 (16:9, the sun in view more often) the same
  for Megaplex's green glass (frames 2040, 7320) and Elysium's stadium roof (12360). SSX 3's own 0x40000 materials
  hide the sun the same way, and Tricky's list 2 writes depth too (35.4). Tricky has no such flare (the sun and flares
  are SSX 3's, kept by the user's decision, 15). For the user: PLAYTEST_USER_1 O2.

### 35.4 Tricky's draw state and its lists [verified: the ELF, SLUS_203.26]
- **The state record.** The renderer (vtable 0x393610, its pointer at +16) keeps the current draw state at +1136,
  set through its virtuals: +448 depth mask (0x1e94e8, byte 17), +456 Z test, alpha test, AREF (0x1e9478: bytes 18 /
  19, half 6 = the float x 128), +440 all of a state block (0x1e9508), +480 blend (bytes 21 / 23), +488 list and depth
  key (0x1e93e8: byte 14, half 4), +496 texture (half 8). The model draw (0x1e1f70, virtual +680) sets only the
  primitive (byte 16 = 5), the blend (3), the texture and the list (33.1): never the depth mask or the tests.
- **Filing and flushing.** A changed record is copied into the deferred draw manager (renderer +1152; 0x1c4d68), and
  each draw node keeps those 24 bytes (0x1c4500). The sort key (0x1c7088) is the only use of the list: 1023 for list
  0, 1022 for list 1, the depth key for list 2. The flush (0x1c4fe0) applies each node's own state (0x1c5368): ZBUF
  from byte 17 (0x1c0560: ZMSK when 1), TEST from bytes 18 / 19 and the AREF (0x1c05d8: ATE on, ATST ALWAYS for 0,
  LESS for 1, GREATER for 2; ZTST GEQUAL for 1, GREATER for 0, ALWAYS otherwise; AFAIL KEEP). No per-list override.
- **The course's state.** Every pass that changes the state restores ZMSK 0, Z test GREATER (or GEQUAL), ATST
  GREATER, AREF 0.08 x 128 = 0x0A (e.g. 0x14bd28, 0x199814, and 0x1c7bdc after a ZMSK 1, Z test ALWAYS pass at
  0x1c79e8); one model pass (0x199320, an instance flag 2) lowers the AREF to 1. The instance draws that call the
  model draw (0x1426d0-0x148d28) change none of it. So every list of the course writes depth where alpha is over 0x0A.
- **Against the port's states.** Tricky: one state for all three lists (AREF 0x0A, AFAIL KEEP). The port (importer
  32): SSX 3's states, cut-out AREF 0x5C and translucent AREF 0x14, AFAIL FB_ONLY (a pixel under AREF still draws,
  without depth). Matching Tricky's thresholds would need a compiled state word per list (SSX 3's draw state has the
  Z mask and AREF bits): not done, the user's call (O1).

### 35.5 The smooth look by default, Tricky's as a setting (round T5F13) [verified: frames, both back ends]
- **The user** (PLAYTEST_USER_1 O1), shown 35.2's before / after crop and sending Tricky's own frame (PCSX2, the
  curtain cut the same way): the smooth look (importer 31's, no depth from the ice) looks better. Decision (main, the
  user's standing best-judgment rule): the smooth look is the PC default for imported tracks, Tricky's exact state one
  setting away.
- **The change** (fork: pc/tracks/look.cpp, host/gfx/pcgraphicsman.cpp RenderModel, host/plat/settings.c): setting
  `track_translucency` ([quality]; docs/port/SETTINGS.md). While an imported track holds location 22, each context
  of a 0x40000 material (Tricky's list 2; not the presets, the flag-8 models or a fading instance's two passes) is
  filed with a copy of its state words whose AREF comes from the setting; the sort (alpha-sort 2, the origin's depth
  key) is unchanged. **smooth** (default): AREF 0x5C, AFAIL FB_ONLY: a pixel writes depth only where its alpha is over
  0x5C (SSX 3's cut-out threshold, and the depth rule of importer 31); fainter pixels are blended without depth.
  **tricky**: 35.4's state, AREF 0x0A with AFAIL KEEP (a pixel at 0x0A or under is not drawn; addMeshRecord takes the
  KEEP from a flag RenderModel sets around the context). SSX 3's own tracks keep SSX 3's 0x40000 state (AREF 0x14,
  FB_ONLY) whatever the setting. No importer, compiler or IR change; presentation only.
- **Why 0x5C.** The textures' alpha (the IR's palettes, 0x80 opaque): the curtain's 168 has 87 % of its texels at
  0x0B-0x5C (192: 52 %); Alaska's ice spires and cliffs (31-34, 177) have none there (51-66 % at 0x5D-0x7E, the rest
  0x7F and over). So 0x5C leaves the curtain's sheets without depth while the spires keep theirs.
- **Tried and rejected** (scratch probes, Linux frames):
  - no depth writes at all (the Z mask on the same contexts): the curtain is smooth, but the spires lose their own
    depth and show their far faces over the near ones (race frame 18480; 476,000 changed pixels over the race against
    the smooth look's, 98 of 168 frames): review/t5f13/alaska_nodepth_18480_software.jpg;
  - AREF 0x7F (depth only from opaque texels): the same for the spires (their texels are under 0x7F), and the sun's
    flare shines through Megaplex's near-opaque pieces (frame 7200): rejected_aref7f_software.jpg;
  - Tricky's state with each mesh sorted by its box centre instead of its origin: the curtain's holes unchanged
    (frame 16320): its layers overlap inside one sort key, so no draw order removes them:
    rejected_boxsort_16320_software.jpg.
- **What the smooth look costs.** Aloha's glass tube (frame 5280) shows importer 31's jagged pattern again: the near
  face hides the far one in places and not in others, as where a texture's alpha crosses 0x5C (inferred from the
  pattern; the tube's texture not identified) (aloha_tube_5280_software.jpg); `tricky` draws it as one even sheet.
  The sun's flare shines through the glass again where its alpha is 0x5C or under (35.3 reversed: Pipedream's
  towers, Megaplex's green glass, Elysium's roof, Mesa's palms), as with importer 31. Neither is the shatter twins'
  flicker (33.2: those stay undrawn, compiler 32).
- **Frames** (fork 9a3c997b + the change, -O2; each world's autopilot quick race twice, smooth and tricky, a frame
  every 120 pad frames to the race's end; Linux the software back end at 640 x 448, Windows D3D11 at 1920 x 1080
  compared at half size; changed: a pixel over 24 in any channel). Tick logs identical between the two looks on
  every world and host, race-over ticks the same (presentation only).

| World | Frames L / W | Changed L / W | Over 1 % L / W | Most L / W | What `tricky` changes against `smooth` |
|---|---|---|---|---|---|
| Alaska | 167 / 163 | 61 / 52 | 6 / 6 | 11.7 / 9.1 % | the ice-cave curtain cut by straight-edged holes (race frames ~15,600-16,320) |
| Aloha | 87 / 84 | 50 / 40 | 3 / 4 | 1.5 / 1.5 % | the glass tube one even sheet (smooth: the jagged pattern); ice-sheet edges |
| Elysium | 170 / 174 | 129 / 131 | 2 / 2 | 9.8 / 9.2 % | the crowd stands' edges; D3D11: the roof hides the sun's glow |
| Garibaldi | 129 / 124 | 116 / 114 | 0 / 1 | 0.8 / 1.1 % | tree edges |
| Megaplex | 150 / 152 | 115 / 120 | 11 / 9 | 16.4 / 21.1 % | the green glass hides the sun's flare and glow |
| Merqury | 165 / 168 | 85 / 83 | 9 / 7 | 28.8 / 30.8 % | the glass roofs: one layer instead of every layer blended over the beams |
| Mesa | 113 / 116 | 88 / 90 | 1 / 4 | 10.5 / 9.8 % | a palm dims the sun's flare |
| Pipedream | 51 / 49 | 31 / 32 | 10 / 8 | 31.4 / 26.8 % | the glass towers hide the sun's flare (frames 1,080-1,800, 4,800) |
| Snowdream | 88 / 87 | 68 / 58 | 0 / 0 | 0.3 / 0.4 % | stand and fence edges |
| Tricky | 21 / 15 | 10 / 8 | 0 / 0 | 0.4 / 0.1 % | forest edges |
| Untracked | 121 / 119 | 79 / 79 | 4 / 2 | 2.0 / 1.9 % | tree edges |

L: Linux, the software back end (640 x 448); W: Windows, D3D11. The two back ends agree. The user's uncapped-fps
profile (the render thread, MSAA 4x) on D3D11: Alaska's curtain the same both ways, its tick log the plain run's.
Crops: review/t5f13/ (alaska_curtain_d3d11_vs_tricky.jpg: smooth, tricky and the user's Tricky frame;
alaska_curtain_software.jpg with HEAD; t5f13_sheet_software.jpg / t5f13_sheet_d3d11.jpg: each world's most changed
region, smooth left).

## 36. The jumbotrons' slats, the flare smoke's alpha, the lights' LensFX (round R2J, 2026-12-06)

*Importer 35; the compiler, the IR and the members unchanged. The play-test (PLAYTEST_USER_1.md (private notes) M): the
slatted billboards at Garibaldi's start show the wrong part of their ads, and Snowdream's flares lack their glow and
have a bugged smoke. Presentation only: the races' tick logs are unchanged.*

### 36.1 The jumbotrons' slats: UVScroll mode 2 [verified: the ELF, data, scratch runs]
- Garibaldi's slatted boards are `Mdl_Jumbotron_GariTop` (models 34 / 150, 8 instances): a flat board of 8 panels
  whose UVs alternate the texture's halves (`gari.ssh:0046`, 128 x 128: 16-texel columns interleave two ads). Their
  slot-0 chain is one UVScroll node (effect 113): mode 2, u -1/240 a frame, TimeOn 0.5 s, TimeOff 1.5 s.
- Tricky's UVScroll update (0x1422e0) is SSX 3's `cUVScrollModifier::update` with the same phases (29 scroll ticks
  per on phase in both). Its modes 1 and 2 turn the scroll round each time an on phase ends (1 with an ease), as SSX
  3's Types 6 (EasedPingPong) and 2 (PingPong) do; mode 0 scrolls one way.
- scripts.py accepted mode 2 but dropped it, so `AddUVScrollFunc`'s default Type 5 (one way) ran: each 2 s cycle slid
  the slats a column further, and the boards showed two ads cut together ("up | jacked", "TA | KIKOMO": the play-test
  screenshots). Importer 35 writes mode 2 as `AddUVScroll` Type 2 (scripts.py `UVSCROLL_TYPE`); mode 0 keeps the
  default. Garibaldi's scripts.json differs by that key only.
- Mode 2 is on 7 courses (effects: Aloha 229, Elysium 112, Garibaldi 113, Merqury 735, Mesa 67, Pipedream 15,
  Snowdream 62), all with the same parameters. Mode 1 is on none; UVScrollTexFlip (19) is on none.
- Checked: Garibaldi's start before / after (review/r2j/): the green board reads "TA | K..." before, the whole
  ad after; the blue one swaps between its two ads and back.
- [I] Thin lines of the other ad at the slats' edges: an on phase moves 29 / 240 of the texture (15.47 of a column's
  16 texels), in both games.

### 36.2 The flare smoke: Tricky's particle program clamps the alpha [verified: the ELF, data, scratch runs]
- Snowdream's `Mdl_Flare` (model 26, 43 instances) has one slot-0 chain (effect 107): an endless emitter, image
  `clod`, BlendMode 4 (darken, GS 0x46: Cd (1 - As)), 100 particles, NumBlur 5, size 40 +- 40, life 0.65 +- 1.2,
  velocity (0, 200, 0) in the instance's frame, force (0, 0, 800). Its colour corners (A, R, G, B): start (0.08, 0.9,
  0.9, 0.9), end (0, 0, 0, 0.9), random 0 (0.1, 0.2, 0.2, 0.1), random 1 zero.
- `setColour` sets C0 = start - 1.5 (random 0 + random 1), and the programs add random 0 x r (r in [1, 2)) and Ct x
  age. The alpha (x 128) is so 3.8 .. 16.6 at birth and falls by 8.2 a second: for part of each particle's life it
  is below 0.
- **Tricky's static particle program** (SLUS_203.26 `.vutext`, about 0x31c200): the colour goes through MAXx.xyzw with
  vf0.x (0x31c500), MINIi.xyzw with I = 255 (0x31c520) and FTOI0 (0x31c540): all four channels, the alpha too, are
  clamped to 0..255. SSX 3's program 0x0 clamps RGB only (VU1.md 9): a negative alpha wraps in the RGBAQ byte to about
  250, As about 2, and the darken blend writes black. That was the port's black blobs over every flare.
- The port (host/gfx/particles.cpp): `GfxSetParticleAlphaClamp`, set by pc/tracks/particles.cpp around its draws,
  clamps the alpha as Tricky's program does, for every Tricky emitter on every course (the rule is the program's, not
  the emitter's); it is kept with the draw for the uncapped frame rate's pictures (`sPtFxHead`). SSX 3's own emitters
  are drawn as before.
- Checked: Snowdream's start before / after (review/r2j/): black blobs before, a faint grey smoke after, as in
  the user's Tricky video (7-9 s), where the smoke is barely visible.

### 36.3 The flares' glow: Tricky's LensFX on lights [verified: the ELF, data; not ported]
- The video's pink star and soft pink glow at each flare are not particles. Tricky's world has a LensFX node
  (`cLensFXObjNode` / `cPS2LensFXObjNode`: constructors 0x1cbbc8 / 0x1ea4d0, a 13,248-byte node allocated as
  "LensFX" by 0x1ea408, made by the world's set-up at 0x17ebb8 and kept at its +60).
- Each frame its update (0x1cbe20) runs the gather 0x2006e8. That walks the light lists of the camera's LTG cells
  (19.1). A light (PBD record, 0x5C bytes) whose flag word (+4) has 0x10, 0x20 or 0x40 is passed on when it passes the
  view test and its view depth is below the current world record's +92 (the 13 x 148-byte table, worldconf.py). The add
  (0x1cc088) keeps up to 10 per view, replacing the farthest.
- The world record's +60 / +64 / +68 are read scaled by the node's +0x2FD8 in the update [I: sizes].
- [I] The sprites are PARTICLE.SSH's `lens` (256 x 256: a ring, a soft glow, an 8-ray star), the only image with
  such a star.
- Not read: the per-entry work 0x1cc190 (sprites, sizes, colours, fade, any occlusion test) and the PS2 draw
  0x1ea520.
- Lights with the bits: Snowdream 122 (0x20 116, 0x10 6: the `SD_pt_*flare` lights, colour 100, 10, 37, and lamps),
  Merqury 182, Mesa 113, Megaplex 60, Aloha 42, Elysium 33, Untracked 9; Garibaldi, Alaska and Pipedream none.
- The port imports no lights (they are baked into the lightmaps), so the glow is missing on those 7 courses. This is
  not the sun's lens flare, which stays SSX 3's (15.3).
- Next: read 0x1cc190 / 0x1ea520. Then the IR (the flagged lights, the world record's LensFX words), the compiler and
  a pc/tracks draw.

## 37. Steps after a wait, solid objects that report hits, Aloha's covers (rounds T5F9 / T5F10, 2026-12-06)

*Importer 38, compiler 38, IR 1.30 (IR.md 38, COMPILER.md 35); the behaviour member, pc/ and host/ unchanged.
Round T5F9 numbered this 36 / 36 / 1.28; round T5F10 rebased it onto R2K (§38) and fixed the covers (37.5).*

### 37.1 A hit chain's steps after a wait

- **Tricky:** a slot chain's record 4 waits (seconds); the records after it run then (§18). SSX 3's world scripts
  have no wait: a timed step comes from a node. The importer refused such chains (§34: Elysium's glass).
- **The mapping** (scripts.delayed): the steps before the wait stay in the collide script; a `MakeDebounce` on the
  chain's owner holds the wait (Time = the wait; Type = the owner's state after it: Tricky's State 2 -> 0 (dead),
  3 -> 3 (restore), none -> 1 (the node deleted)); the steps after the wait are the owner's expire script.
  cDebounceNode counts Time x the tick rate down and at 0 calls expire(1), which runs the instance's expire script
  instead of its own end when one is bound (debouncenode.cpp, cObjectInterface_runExpireScript in menu.cpp). The node
  is game memory: rollback restores it, a replay runs it again. No host code.
- A State on the owner at 0 s moves after the wait (a node made at the hit would end the Debounce); a Signal to a
  node made at the same time is sent with the make (an AnimDelta's start delay, Signal 100, counts on its own).
- **Still refused:** steps after two different waits; a Cracked node or a Counter in the chain; another node made on
  the owner meanwhile; a State on the owner's drawn or solid instance at 0 s.
- **Emitted now** (refused before):
  - Elysium's `HalfPipeThing_Glass{A,B,C}whole` x56: after 0.05 s, State 2 and MeshAnim type 1 on the
    `Glass{A,B,C}` twin.
  - Merqury's `Trigger_Highway`: after 0.1 s, State 2. `trigger_globe`: after 2.71 s, State 4 on itself and the
    sign, and a MeshAnim on the junk.
  - Mesa's `Trigger_Fireworks_5001`: the fireworks fire and the AnimDeltas run at the hit. After 3.56 s it hides
    instances 87 / 88 (`4x4_peopleV_1004`, `MetalStage_1000`), which this import does not emit [I: not checked why],
    so its expire chain is left out ("a target not emitted"). The Debounce's Type 0 makes the trigger dead, as the
    chain's MakeDead would.
  - Mesa's `Cart_trigger` stays refused (node 0). The other refusals are unchanged (scratch refused.py).

### 37.2 Solid objects whose hits run a chain

- Tricky's rider test on a solid record with the hit bit (0x20) stops the rider and runs the slot-1 chain. SSX 3's
  cRider::checkObjectCollisions keeps a contact for the collide dispatch only from a triangle with surface flag 2
  (flag 1 is a wall: doObjectCollision). The importer gave solid records only their walls and ride surfaces, so
  their collide scripts never ran.
- IR 1.30 `report` on a collide record: the importer sets it on a solid record whose instance's hit chain
  translates (scripts.reporters); the compiler adds flag 2 beside each wall and ride surface (objmap REPORT_FLAG).
- Per world: Garibaldi 39 (`PathMarker`), Snowdream 14 (balloons), Elysium 56 (the glass), Mesa 39 (fences, hole
  covers), Merqury 4 (3 gargoyles, `Trigger_Highway`), Megaplex 6 (spinners, bumpers), Aloha 75 (pylons),
  Untracked 34 (`SnowGhost`). Alaska, Pipedream and the trick world have none: their compiled files are
  byte-identical to importer 35's.

### 37.3 The expire script on the hit carrier

- A carried instance (COMPILER.md 10.1) compiles to a drawn instance and a carrier with the record. The collide
  script and its owner's MakeDebounce are on the carrier, but the expire script was bound to the drawn instance. The
  carrier's Debounce found no script and ended Type 0 (dead): the collision went, the pane stayed, the twin never
  ran (scratch log: no MeshAnim node after the break).
- Compiler 38 binds the expire script where the Debounce is (the carrier) when the collide script makes one on its
  own instance. Its `MakeDead self` still reaches both halves. Merqury's globe trigger (no drawn half) now has its
  expire script too.

### 37.4 Checked (round T5F9; Linux -O2 lockstep, the autopilot race route; scratch logs)

- **Elysium:** r0 hits a pane at AI tick 17128. The Debounce runs 3 ticks; at 17131 the pane is dead and its twin's
  MeshAnim runs. More breaks follow at 17610, 17648 (r4), 17796 and later. Frames:
  review/t5f9/elysium_glass_0208{12,18,24,36}.png (whole, shattering, a shard, gone; software back end).
- The race is unchanged up to race tick 17520, then differs (the riders pass broken glass): intended.
- **Sync test** (K=8, WRONG=2) across the breaks to race tick 17880: 30 reports, 0 failures; its tick log is the
  plain run's.
- **Replay** across the breaks: the same over 311 ticks.
- **Windows = Linux:** the tick logs match.
- **The other courses' autopilot races** are identical to importer 35's: Garibaldi, Snowdream, Mesa, Merqury,
  Megaplex, Untracked and Aloha. No autopilot contact with a reporter changes a line.

### 37.5 Aloha's shortcut covers: the collision where the glass is (M4; round T5F10)

- **The covers** (§34) are vertical discs of 8 wedges (`Barrier_ShortcutCover` x16, `Barrier_ShortcutCoverLarge`
  x8). There is one instance per wedge; all 8 sit at the disc's centre, each rotated. Each wedge's model draws its mesh
  in node 2 (nodes 0-1 are identity), whose matrix moves it by (0.12, 98.97, -237.62) cm, (0, 140, -336) on the large
  ones. Its SSF collision mesh has node 2's local bounds (0..23, -99..222, -216..238).
- **Tricky's rule [verified: 0x25bf48, the ELF]:** the per-object test (§23.1) walks the object's model nodes: the
  table at object +192, its count at +4 and 24-byte records from +8 (parent +0, LOD 0 +4, the animated flag +16,
  the matrix +20; none is the identity at 0x346440). A node's matrix is its own (an animated one's frame: 0x1998d0)
  times its parent's, then times the instance's (object +0). Each node with a LOD 0 takes the next collision part
  (a counter at sp+1752): a mesh part (the record's mesh table, 20-byte entries, tested by 0x25d3d8) or a sphere body
  (336-byte entries, vtable +56). The part is tested in that node's frame, so part k sits where the model's k-th mesh
  node draws.
- **The fault:** a carrier (COMPILER.md 10.1) gave every part an identity node. The engine also tests part k in its
  model's k-th mesh node's frame (intersect_instanceIntersect), so a carried part sat in the instance's frame: about
  2.6 m from the glass. In T5F9's race the autopilot rider 3 passed 162 cm under one so placed.
- **The fix (compiler 38, COMPILER.md 35.2):** carrier node k takes the drawn model's k-th mesh node's matrix, its
  parents' composed in. On the 11 worlds every drawn instance with mesh collision has as many SSF parts as mesh nodes
  (the importer splits a part only in single-node models), so the pairing is one to one.
- **What moves:** Aloha's 24 cover wedges (3 discs), Merqury's 3 stone gargoyles (`Gargoyle_StoneAnim_Break`, 21
  sphere-body parts each, up to 6 m from the instance) and one Megaplex pinball bumper (5 cm). T5F9's other
  off-identity instances (Aloha's fan blades, Megaplex's iris doors, Snowdream's snow blowers) keep their own record
  and are unchanged. The other 8 worlds compile byte-identical.

### 37.6 Checked (round T5F10; Linux -O2 lockstep unless named; scratch logs)

- **The rebase:** the 11 worlds import, compile and validate (R2K's `.lfx` member present). Alaska and Pipedream
  compile byte-identical to fork 68d96278's tools; the trick world stays at IR 1.29 (a lens chunk, no reporter).
- **Elysium** (T5F9's gates again, on the merged tools): the pane breaks; frames
  review/t5f10/elysium_glass_0208{08,14,20,32}.png (whole, shattering, gone). The sync test (K=8, WRONG=2) to
  race tick 18120: 30 reports, 0 failures, its tick log the plain run's. The replay: the same over 291 ticks, past
  the break. **Windows = Linux** (hidden, D3D11): 303 tick lines to race tick 18120, all equal.
- **A rider through a cover:** in Aloha's autopilot race, rider 3 follows AI path 67 through the cover at (5551,
  33167, -33230). With the fix it meets two of its wedges at AI ticks 8270-8290 (a scratch log of
  `CollideIntersectInfo.Inst` in PcHook_track_rider_collide); before the fix it met none. The collide script (a
  MakeMeshAnim on the wedge, §34) then runs. The covers are hit-only records, so the riders pass through and the
  race's tick log is unchanged (1,055 lines every 10 ticks).
- **Not seen by frame:** the camera follows rider 0, which never comes within 15 m of a cover. Warps onto path 67's
  ledge land on the ground 12-15 m below it (the teleport finds the terrain, not the ledge). From a warp onto path
  26 (-2444, -31732, 15295), the autopilot rides up the bank beside the cover and turns back 1 m before its plane,
  as T5F8 saw at the large cover; review/t5f10/aloha_cover_approach_007437.png shows the disc there.
- **Nothing else moves:** Merqury's and Megaplex's autopilot races before and after the fix have the same tick
  logs (303 and 302 lines) and the same rider collide log; no rider touches the gargoyles or that bumper.

## 38. The lights' LensFX: the ring, the glow and the star (round R2K, 2026-12-06)

*Importer 37, compiler 37, IR 1.29 (the lens chunk, IR.md 37), a new world member `.lfx` 1 (COMPILER.md 34);
pc/tracks/lens.cpp. Presentation only: the races' tick logs are unchanged. Ends 36.3 (the user's Snowdream flares,
PLAYTEST_USER_1.md (private notes) N and Q).*

### 38.1 Tricky's code [verified: the ELF]
- **The node.** `cLensFXObjNode` (0x1cbbc8; PS2 subclass 0x1ea4d0, vtables 0x391bd8 / 0x393ea8). Its update 0x1cbe20
  runs once per view and frame. It copies the world record's +60 / +64 / +68 (the sprites' alphas), +36 and +16, each
  times the node's +0x2FD8 (1.0: its setter 0x1cdfc0 has no callers). Then it runs the gather 0x2006e8, the sun's flare
  0x1cd040 (SSX 3 keeps its own sun, 15.3) and the per-entry work 0x1cc190 on a double buffer (node +12, entries at
  +448 + buffer x 4,160 + view x 2,080 + entry x 208).
- **The gather (0x2006e8).** It walks the camera's visible LTG cells (world +60, up to 162) and their visible sub-cells
  (the cell's +54 mask). Each sub-cell's light list is +44 (count) / +64. A light passes when its flag word (+4) has
  0x10, 0x20 or 0x40, the graphics manager's clip test (vtable 624) keeps it, and its view depth (the view matrix,
  vtable 248) is below the world record's +92. The add 0x1cc088 keeps 10 per view (`slti 10` at 0x1cc0ac). A full list
  gives its farthest entry to a strictly nearer light.
- **The entry (0x1cc190).** The type selects a world radius r and a pull p (lui / ori constants):

  | flag | r (cm) | p (cm) | sites |
  |---|---|---|---|
  | 0x10 | 100.74 | 300 | 0x1cc420 / 424, 0x1cc42c |
  | 0x20 | 200.08 | 500 | 0x1cc43c / 440, 0x1cc448 |
  | 0x40 | 500 | 800 | 0x1cc458, 0x1cc460 |

  - The light's screen point (vtable 632). The depth sample is a 16 x 8 rectangle around it (0x1cc2d8 / 0x1cc2e4), and a
    copy clamped inside the view: x to 0 .. vp.x + vp.w - 16, y to 0 .. **vp.x** + vp.h - 8 (Tricky adds the view's
    x to the y bound; full-screen views have x 0, so it is the same there).
  - The sample's depth: the screen z of the light moved p towards the camera (minus the view matrix's third column x
    p).
  - k: nx, ny = the screen point in -1 .. 1 units of the view; k = (sqrt 2 - sqrt(nx^2 + ny^2)) x 0.70710; k^4 grows
    the glow and the star towards the view's centre.
  - The sprites, quarters of the texture:

    | sprite | quarter | half size | alpha |
    |---|---|---|---|
    | the ring | top left | r | record +60 |
    | the glow | top right | r (record +52 + 1.0096 k^4) (0x1cc7c8) | record +64 |
    | the star | bottom left | r (record +56 + 1.2522 k^4) (0x1ccbc8) | record +68 |

    The star is turned by -nx x pi/2. Its corners are C +- A +- B, and its v axis runs towards the view's -y.
  - The colour: the light's colour (+16 .. +24) times its +8 (1.0 in every world), normalised as a vector.
  - The fade: 1, or (max - z) / (max / 2) beyond half the record's +92.
- **The draw (the frame callback 0x1cdc80).** Per entry, the depth test 0x1ea520 reads the clamped rectangle from the
  depth buffer and counts the pixels inside the unclamped one that lie behind the sample's depth. All 128 inside:
  visible / 128; else max((visible - 64) / 64, 0). This is SSX 3's own halo rule (cLensFxMan's zSample). Then 0x1ea990
  sets the state: ZTST ALWAYS, ZMSK 1, ALPHA 0x48 (Cs x As + Cd: additive). 0x1eab90 draws the ring and the glow as GS
  sprites (PRIM 0x156) and the star as a 4-vertex strip (0x154). Colour x 128; alpha 128 x the record's alpha x the
  fade x the visibility.
- **The texture.** The node's +12224 is the particle texture table's +112 (0x1caef8 fills it; names at 0x33EDF0):
  index 28, PARTICLE.SSH's `lens` (256 x 256). The ring is top left, the soft glow top right, the 8-ray star bottom
  left; the bottom right is empty.
- **The world records** (worldconf.run_filler; the others: Mesa, Megaplex, Elysium, Untracked, TRICK):

  | world | +52 | +56 | +60 | +64 | +68 | +92 |
  |---|---|---|---|---|---|---|
  | Snowdream | 3.0097 | 0.5672 | 0.046 | 0.2593 | 0.8188 | 20,000 |
  | Merqury | 1.8837 | 0.4044 | 0.013 | 0.2134 | 0.3202 | 10,000 |
  | Aloha | 1.739 | 1.1424 | 0.1852 | 0.1306 | 0.4272 | 10,000 |
  | the others | 1.739 | 1.137 | 0.151 | 0.296 | 0.525 | 10,000 |

- **The lights** (the flag bits are single bits; +8 is 1.0 everywhere): 576 in 8 worlds.

  | world | lights | 0x10 | 0x20 | 0x40 |
  |---|---|---|---|---|
  | Snowdream | 122 | 6 | 116 | 0 |
  | Merqury | 182 | 80 | 102 | 0 |
  | Mesa | 113 | 23 | 75 | 15 |
  | Megaplex | 60 | 0 | 0 | 60 |
  | Aloha | 42 | 42 | 0 | 0 |
  | Elysium | 33 | 0 | 0 | 33 |
  | Untracked | 9 | 0 | 9 | 0 |
  | TRICK | 15 | 0 | 12 | 3 |

  Garibaldi, Alaska and Pipedream have none. R2J's count (561, 7 courses) left out TRICK's 15. Snowdream's flares
  are pink (100, 33.8, 40.7), its lamps orange (4,700, 2,679, 1,645). Aloha's 19 lights of colour (0.1, 0, 0)
  normalise to full red.

### 38.2 The port [verified: the code, scratch runs]
- **The import (importer 37: importers/tricky/lensfx.py).** It reads the constants above from the code at their sites
  (each `lui` / `ori` / `slti` / `li` checked) and the world record from the table (worldconf.py). It needs the known
  executable (sha256); another one gets an `unsupported` entry and no chunk. It checks that the image table's entry 28
  is `lens`. It writes the IR's lens chunk (IR.md 37) with the flagged lights: position, type, colour x +8.
- **The member (compiler 37: `data/worlds/<world>.lfx`, ptcmember.lens_member).** "PCTL" 1: the types, the sprites
  (texel rectangles, alpha, base, gain, turn), the lights (the colour normalised at compile time) and the RGBA8 image
  (PS2 alpha, converted by the texture loader as the particles' images are).
- **The draw (pc/tracks/lens.cpp; hook `track_lens_render`, cGame::render after SSX 3's light halos, per view).**
  - It runs on SSX 3's own lens machinery. cLensFxMan::beginDrawFrame gives the halos' state (additive mode 7, no depth
    write, layer 7). The hook then sets what cLightHalo::Render sets for a sampled halo (no depth test, no alpha test,
    AREF 20) and the `lens` texture.
  - The depth read is cLensFxMan::sampleZBuffer (the renderer's zSample, the halos' rule). Each (view, light) has its
    own host cHalo, which keys the read; the answer comes a frame or more late, and the last one is kept meanwhile
    (as SSX 3's halos do).
  - The sprites are DrawSprite / DrawRotatedSprite at the light, so they are re-projected between ticks at an uncapped
    frame rate. v is flipped (Tricky's v runs towards the view's -y). The star's turn sign follows the screen's y
    direction (the projection of the view's +y), so it turns as Tricky's does.
  - The gather tests every flagged light (the clip test and the view depth) instead of walking the LTG's visible
    sub-cells: the same lights pass [I: the sub-cell walk is a coarse pre-pass of the same clip test]. It keeps
    Tricky's 10 per view with its replacement rule.
  - The y clamp's quirk is kept.
- Presentation only: host memory, nothing read back by the game, no random numbers; the hook draws nothing in a world
  without the member (SSX 3's worlds, Garibaldi, Alaska, Pipedream).

### 38.3 Measured [verified: scratch runs]
- **All 11 worlds** import, compile and validate. 8 have the chunk and the member: Snowdream 122, Merqury 182, Mesa
  113, Megaplex 60, Aloha 42, Elysium 33, Untracked 9, TRICK 15. Garibaldi, Alaska and Pipedream are unchanged
  (schema 1.24).
- **Snowdream** (the race of PLAYTEST_USER_1 N, frames 600-720; review/r2k/): each flare at the crest shows a
  pink star and a soft glow, as on the Tricky side of the play-test video (9 s), on both back ends. Before the change
  there were none.
- **Uncapped** (the user's settings: fps uncapped, interpolated pictures): 8 consecutive pictures (pad frames
  641-654) keep both stars in place and lit, with no flicker.
- **The other worlds** (Windows, frames picked where lights are on screen): Megaplex's lamps carry large blue-white
  stars, Mesa's lamp posts white stars, Aloha's arch red stars (the near-black lights, 38.1), Untracked's markers
  coloured glows, TRICK's finish posts red stars, and Elysium and Merqury their lamps. Sprites drawn per race (the
  log): Merqury 55,941, Megaplex 38,076, Mesa 30,315, Aloha 14,310, Elysium 6,966, Untracked 5,775, TRICK 4,599.
- **Tick logs** are unchanged: before = after on Snowdream (240 lines), Windows = Linux. The classic gate is
  identical at -O2 and -O0, and the PS2 build is byte-identical (elf_check).
- **The Linux software back end renders only the dumped frames** (SSX3_FRAME_EVERY), so a depth read is answered
  only on those. A Linux dump's visibility is that of the previous dump (60 frames earlier), and a run without dumps
  draws no lens sprites. SSX 3's own halos behave the same way there. Windows renders every frame; use it, or
  consecutive dumps (SSX3_FRAME_RANGES), to judge visibility.

### 38.4 Open
- The gather's broad phase (the LTG's visible sub-cells) is not ported; the clip test and the depth limit give the
  same lights [I].
- Whether Aloha's 19 near-black lights show red stars in Tricky (38.1: the code normalises the colour) is unchecked
  against footage: PLAYTEST_USER_1 Q3.
- The star's turn and the glow's size are checked against one video moment (Snowdream, 9 s) only.

## 39. The shortcut gates' glass and Snowdream's balloons (round T5F11, 2026-12-06)

*Importer 39, compiler 39; IR stays 1.30 (no schema change: IR.md 39, COMPILER.md 36); the behaviour member, pc/,
host/ and src/ unchanged. The play-test videos: the red and blue gates on Aloha (the glass never broke), Snowdream's sky
balloons (not popped in the port; Tricky pops them). PLAYTEST_USER_1 R.*

### 39.1 The gates: a chain's event record (21) [verified: the ELF, data]

- **What they are:** `Mdl_Lcd_ScreenLogo_N` (blue) and `Mdl_Lcd_ScreenLogoRed_N` (red): a box trigger record (flags
  0x1021: drawn, hit-reporting, not solid), with a hidden twin `Mdl_Lcd_ScreenLogoBroken(Red)_N` (§33), the scan
  line `Mdl_Lcdscan_N` and the frame `Mdl_LcdLeg*_N` (a solid mesh) at the same place. 43 on 7 courses: Alaska 3,
  Aloha 9, Elysium 7, Gari 10, Merqury 4, Mesa 5, Snowdream 5. Pipedream's 8 `Mdl_Wall_P_Trigger` work the same way
  (their event `BreakWall_N`: a sound, the wall dead, its break twin's MeshAnim).
- **Their hit chain** (slot 1) is one record 21 with an event index. The effect dispatcher 0x13bfe0 (jump table
  0x36b630, 27 cases) takes record 21 at 0x13c448: it makes a new 240-byte script node (0x13bc78: mode 3, type 1001,
  the same object +232 and the same contact) running the event's records and runs it at once (0x13be78); a negative
  index is skipped. The event table is 0x260e68's: the SSF header +48, 24-byte entries (name `BreakLogo<N>` and the
  record range). The node runs beside the chain that made it: its waits hold only its own records.
- **BreakLogo<N>'s records:** applies (7) of State 4 on the logo and the scan line and of MeshAnim type 1 on the
  broken twin (Drag 0.03, Life 2, Disperse 900 / 900 / 400, VelScale 1, an angular speed): the logo restores later
  (cRestoreNode), the twin shows and its pieces fly.
- **Why the port never broke them:** scripts.translate refused record 21 ("record 21" in the unsupported list since
  §18), so no collide script was emitted and the twins were left out ("not emitted"). §34's table (rounds T5F8 to
  T5F10) missed them: it listed the objects whose chains break them directly (Elysium's half-pipe panes, Aloha's
  covers, ...), not chains that go through an event. Those fixes stay (the user agreed).
- **The fix (importer 39, scripts.event):** a record 21 inlines the event's records at the chain's clock t: an apply
  runs its effect on its target (the usual path), a wait adds to the event's own clock, a nested 21 recurses (depth
  8, each event once per object); anything else fails the chain as before. Each gate's collide script is now
  MakeDead(logo, 3) + MakeMeshAnim(twin, 1, ...) + MakeDead(scan, 3), and the twins are emitted (hidden until then).
  The 43 gates and Pipedream's 8 walls translate; no "record 21" stays in any unsupported list.

### 39.2 The balloons: a box record's hit on a two-node model [verified: the ELF, data, runs]

- **What they are:** `Mdl_BalloonAnimal_{Ian,Kit,Gat}Anim_N`, 14 on Snowdream (records 181, 182, 204: box, flags
  0x10a1: drawn, hit-reporting, solid). Their models have 2 nodes; the mesh is in node 1. The hit chain: particles
  (emitters 2 and 3: the burst), a sound (patch 83), State 2 on itself at 0 s (dead: the balloon goes).
- **Cause 1, the hit never reported:** SSX 3 takes a box part's surface by the model node's index
  (intersect_instanceIntersect: Mesh = node i, GetPart(record, i)). The compiler wrote one surface, so node 1 read
  past it and the contact had no flag 2: no collide script. Fix (compiler 39, objmap.record_from_ir): a box record
  with one surface gets it on every model node (COMPILER.md 36).
- **Cause 2, Tricky never stops a rider on them:** the rider's object test 0x125088 asks the query (0x25b878), runs
  the object's hit handler 0x13bd40 first, and only then reads object +232 & 0x80 (solid) to call the solid response
  0x125a00. State 2's node (DeadNode 0x13af38) and State 4's (RestoreNode ctor 0x13aff8: flags &= ~0xf0, &= ~2, |= 4)
  clear the solid bit as they are made, so an object whose hit chain makes it dead or restoring at 0 s is gone
  before the test would stop the rider. The port kept the wall and bounced the rider (rider 1: 2148 -> 1295 cm/s, a
  wipeout). Fix (importer 39): scripts.reporters returns {instance: passes}, passes = a MakeDead Type 0 / 3 on itself
  in the chain's immediate calls; world_objects drops the walls of a record whose users all pass (`wall: false`, the
  hit still reported: IR 1.30 `report`).
- **Records that pass:** Snowdream's 14 balloons; Mesa's 25 fences and 14 hole covers (wood covers over holes:
  §37.2's solid reporters; their junk twin's MeshAnim), which now let a rider through as Tricky does.
- **Other records the box fix reaches** (more than one model node): Alaska's 2 fans (record 96, 7 nodes), Aloha's 40
  pylons (record 47, 2 nodes), Merqury's train (record 257, 5 nodes) and 4 users of record 367 (train, sewer gates):
  their nodes past 0 now have the record's surface.

### 39.3 Checked (round T5F11; Linux -O2 lockstep autopilot races unless named; scratch logs)

- **The 11 courses** import, compile and validate (rc 0; Merqury's S pool warning as before). Megaplex, the trick
  course and Untracked compile byte-identical to fork 9a3c997b's tools.
- **A red gate:** Aloha, rider 0 (the camera's) through `Lcd_ScreenLogoRed_2000` at race tick 1590: the logo goes and
  red pieces fly. review/t5f11/aloha_redgate_0020{64,76,82,94}.png (before, at the hit, the pieces, after).
  Riders 2 and 4 break blue gates 2003 and 2002 in the same race (a scratch log of the rider's contacts).
- **A blue gate:** Snowdream, rider 0 through `Lcd_ScreenLogo_3000` at race tick 5550:
  review/t5f11/snow_bluegate_0060{30,45,60}.png. The rider jumps into the gate's frame there (a solid mesh)
  and wipes out, as before the fix (the same ticks): only the glass is new.
- **A balloon:** Snowdream, rider 1 hits `BalloonAnimal_IanAnim_1000` at race tick ~2825 off the kicker: the hit
  sound, both bursts at the balloon, and the rider flies on (2148 -> 2234 -> 3333 cm/s, in the air) as in the user's
  Tricky video (through it at 52 -> 51 mph). Before: no pop, a bounce and a wipeout. Not seen by frame: the camera's
  rider passes 20 m from it on 3 seeds and every balloon at 18 m or more; warps onto rider 1's line leave it 16-20 m
  off (the autopilot steers back); the spectate test's presses (SSX3_NET_SPECTATE_TEST) do not reach the pad under
  the autopilot.
- **Sync test** (SSX3_SYNCTEST=8, WRONG=2) on Snowdream to race tick 5700, across the pop and the blue gate: 0
  failures over 5,871 rollbacks; the tick log equals the plain run's. **The replay** behind the results repeats the
  race over 752 tick lines (race ticks 10-7,520), the pop and the gate's sounds and bursts included.
- **Windows = Linux** (hidden, D3D11): Aloha 200 tick lines (past the red gate), Snowdream 300 (past the pop), equal.
- **The other races** (to race tick 6000, before vs after the fix): Alaska, Elysium (a rider through a gate), Gari,
  Merqury and Pipedream unchanged. Mesa parts at race tick 4830: rider 5, already wiping out, falls through
  `HoleCoverWood_3000` instead of bouncing off it, and rides on. Aloha's race equals the baseline's to 4000 (the
  gates are triggers); Snowdream's parts only at rider 1's balloon.
- **Code gates:** the patch has no C / C++ change (tools/tracks only). On its code: elf_check byte-identical,
  the classic gate identical at -O2 (3,000 ticks), trap_check 0; -O0 not rebuilt (nothing compiled changed).

### 39.4 Open
- The balloon's pop not seen by frame (above); the user's retry: PLAYTEST_USER_1 R2.
- The gate logo's return: State 4 (cRestoreNode) brings it back when its restore condition holds; Tricky's timing of
  that is not compared against footage.

## 40. The dynamic ramps riders went through (round T5F12, 2026-12-06)

*Compiler 40; importer 39, IR 1.30 (no schema change: IR.md 40, COMPILER.md 37); the behaviour member, pc/, host/
and src/ unchanged. The play-test video: Aloha's striped kicker at a tunnel's exit; the rider goes into it (the camera
inside its geometry) and is knocked past it. PLAYTEST_USER_1 S.*

### 40.1 The objects [verified: data]

- **Aloha's kicker** `Mdl_BarrierDynamic_KickerAnimated` (PBD instance 662): SSF record 26, a mesh (method 1, model
  1), flags 0x10a1 (drawn, queried 0x20, solid 0x80, bit 12), surface word 1, bounce 1e30, grip 0.5. Its model has
  2 nodes: node 0 a bare transform, the mesh (a wedge 1115 x 562 cm, its top at z 6 in the node's frame) in node 1,
  whose animation turns it about y (channel 4, 0 to 1 s, `anim_time` 1 s) to 20 degrees: the ramp tilts up. Its
  trigger `Mdl_Trigger_BarrierDynamic_KickerAnimated` (679: record 27, a box, flags 0x20) starts it.
- **Aloha's side-to-side barriers** `Mdl_BarrierDynamic_SideToSide` (5; record 168: a sphere body, flags 0x10a1,
  word -1, grip 0.001) on `Mdl_BarrierDynamic_Track_SideToSide`: walls, their body in node 1.
- **The same layout elsewhere** (a script-animated instance with its own record, the mesh or body not in node 0):
  Elysium's `Mdl_DynKicker_Event1` x 3 (records 96 / 17: mesh, words 13 / 12, node 1), Megaplex's `Mdl_Ramp_BEntrance`
  x 2 (197: word 1), `Mdl_Ramp_Fan` (5: word 1), `Mdl_SpinnerAnim_A` x 3, `Mdl_Pinball_DoorRotating`,
  `Mdl_PinballDoor00` x 3 and `Mdl_Door_SmallIRIS` x 3 (nodes 1-9 / 1-7), the flippers x 4 and
  `Mdl_DynAnim_PillarMiddle` x 25 (bodies), Merqury's `Mdl_Subway_TrainLeft` (body, nodes 1-4); Aloha's fan blades,
  sailboats and yachts.
- **Pipedream:** no such object. Its SSF records with collision are the side walls, billboards, checkpoints, the
  jumbotrons and targets (word -1); `Mdl_RailNNN` and `Mdl_RailMetal_Polygonal` are drawn only (0x1001, method 0: the
  rider grinds their splines); its only animated models are the gems. Its metal is patches (surface metal, 325 of
  2,332, all with the collide bit). No object of Pipedream matches the user's words: the spot is asked (S).

### 40.2 What Tricky's rider rides [verified: the ELF]

- **Ground:** the rider's terrain test 0x126250 asks the terrain query 0x25aff8: the patches, then the objects whose
  record has the query bit 0x20 and a surface word (!= -1), each collision part k tested by 0x25bf48 in the frame of
  the model's k-th mesh node times the instance, animated nodes at their live matrices. The kicker is ground at its
  live tilt: the rider rides up it and leaves its lip.
- **Walls:** the object test 0x125088 asks the static-object query 0x25b878 (bit 0x20, word == -1) and rebounds off
  a solid one (0x125a00: bounce, grip, the closing term at least 55.56). The barriers are walls; the kicker (a word)
  never is.
- **The box:** the PBD instance box of the kicker is [14948, -19927, 29519] - [16071, -18686, 30364], the union of
  its poses (its top at rest is 30308): the broad phase covers the raised ramp.

### 40.3 Why the port let riders through and bumped them [verified: code, runs]

- intersect_instanceIntersect (src/intersect/worldsphtree.cpp) tests collide mesh k in the k-th mesh node's animated
  frame, but takes the part's surface, wall and report bits by the node's index i (GetPart(record, i); the hit's
  Mesh = i, read again by cRider::doObjectCollision's Surfaces[Mesh] and checkObjectCollisions' TriFlags). The record
  had one surface (collide mesh 0), so node 1 read the word past it: the next record's header. The ground test
  (mode 2: defined surfaces only) mostly skipped the ramp, and the stray bits made walls or reports at random.
- A scratch log (the kicker's node matrix and the riders' positions in its frame, in PcHook_track_rider_collide):
  before the fix rider 1 crossed the raised ramp at z -10 to -484 in its frame (inside the wedge, under its top at 6);
  with it, rider 1 rides its top at z 3 to 7 (race ticks 2312-2320, 2310 to 2241 cm/s) and leaves it at 2321 (2456
  cm/s, airborne).
- The rest box (from the model at rest) ended 56 cm under the raised lip; Tricky's covers the poses.

### 40.4 Checked (round T5F12; Linux -O2 lockstep unless named; scratch logs)

- **The 11 worlds** import, compile (three modes) and validate with the patch, as with fork 895074ab's tools. Race
  files that change: COMPILER.md 37.
- **Aloha's kicker, ridden** (seed 3: the autopilot's human takes the kicker's line; frames in software, cropped:
  review/t5f12/aloha_kicker_{fix,head}_race26{10,20,30,40}.png, about those race ticks, beside the play-test
  video's frames user_video_{1.5,2.5,3.5}s.png). With the fix rider 0 rides up the striped ramp, z 30348 / 30326 /
  30345 at race ticks 2600 / 2610 / 2620 (2509 / 2446 / 2413 cm/s, on the ground), leaves the lip at 2630 (30365,
  2382 cm/s, airborne) and is 30369 at 2640. With 895074ab's world the same rider sinks into it (30238 / 30093 /
  29895 at 2610 / 2620 / 2630, 2521 to 2636 cm/s): the camera goes inside the ramp, as in the play-test video.
- **Elysium's kicker, ridden** (`Mdl_DynKicker_Event1`, seed 1, rider 0): z 4473 at race tick 490, 4621 at 500 (on
  the ramp, 2277 cm/s), airborne at 510 (4774) to 4991 at 530; before, 4446 at 500 under it.
  Frames: review/t5f12/elysium_kicker_fix_race{480,490,500,510}.png (the striped ramp, ridden and left).
- **The other races** (seed 1, to race tick 6000, the tick logs against 895074ab's worlds): Alaska, Mesa, Merqury,
  Snowdream and Untracked identical. Aloha from race tick 2190: rider 5 rides up the kicker (30316 against 30281 at
  2190; 30335 on the ground against 30171 in the air at 2200). Elysium from 490: rider 0 over its kicker (above).
  Megaplex from 950: rider 1 at `Mdl_Ramp_BEntrance` rides on (2168 cm/s, on the ground) where it wiped out before
  (178 cm/s, motion state 2): the user's bump.
- **The sync test** (`SSX3_SYNCTEST=8`, `SSX3_SYNCTEST_WRONG=2`), Aloha seed 3 to race tick 2700, across the kicker:
  0 failures over 2,871 rollbacks (957 wrong predictions); the tick log equals the plain run's (270 lines).
- **The replay:** Elysium seed 1 raced to its end (race over at race tick 20856, rider 0 first); the results'
  replay's 2,027 tick lines (race ticks 10 to 20260) equal the race's, the kicker at 490-530 included.
- **Windows = Linux** (hidden, D3D11), Aloha seed 3 to race tick 2700: the 270 tick lines equal, across the kicker.
- **Not run** (no C/C++ change): classic -O0 / -O2, elf_check, trap / odr / override / cc / pun_check, the
  determinism audit, layout_check.

### 40.5 Open

- **The wall bit on records with a surface word:** the importer gives a solid mesh record with bounce > 0 a wall
  as well as its surface (Aloha's kicker, Elysium's and Megaplex's ramps, Mesablanca's bridge). Tricky's object test
  never takes such a record (40.2: word == -1 only), so it never rebounds a rider off it; the port's
  checkObjectCollisions could, at a ramp's side. No bump was seen after the fix; not changed.
- **Pipedream's ramps:** none in Tricky's data (40.1); the user's spot is asked (PLAYTEST_USER_1 S).
- **The autopilot on Aloha (seed 1):** the human rider stops making progress at (21600, -2450, 39100) from race
  tick ~1990 and rides there until the time-out, before this round's change too (fork 9a3c997b's and 895074ab's
  worlds), so the race never ends; the computers finish. Seed 3 was used for the kicker.

## 41. The camera in Tokyo Megaplex's lap tube (round T5F14, 2026-12-06)

The user (PLAYTEST_USER_1 T): across the tube's lift the port's camera jumped within one frame and then followed the rider rigidly, where Tricky's "catches up" fast; after a jump into the tube the camera "floats" above the rider,
out of view, until the landing. Without a jump the follow was fine.

### 41.1 Tricky's camera [verified: the ELF, SLUS_203.26; the play-test videos]
- The race camera is cBxCamera (RTTI `9cBxCamera`, vtable 0x3830a8), driven by the camera module cCamControl
  (0x1784d0; update 0x177078). Its race programs are named camera scripts from DATA/CAMERA/*.CML ("chase ..."; the
  name table at 0x336608). Each frame 0x174888 runs the script: 0x16e900 builds the eye it wants, 0x1722e8 the
  angles from that wanted pose, and 0x174238 applies them.
- **The eye eases:** 0x174238 sets eye = 0.8 * eye + 0.2 * wanted every frame (cam +1244). There is no distance cap
  and no cut on a large move. The angles step by wrap(wanted - angle) / f21 (cam +1228) toward the wanted pose's,
  so the look follows the wanted pose, not the lagging eye.
- **The tube's objects do not touch the camera.** LapBoost (0x140b90) writes the rider's velocity (+336 / +340) and
  its own tables; ZBoost (0x141cd8) writes z alone (+328); TubeEndBoost (0x1418a8) the exit byte (+428). None calls
  the camera.
- **The videos (60 fps):** in both cases the rider vanishes on the snap frame and the eye flies up the tube, rings
  passing, for about 16 frames (0.8^16 = 0.03: 12 m of 441 m left), out of the top opening. The rider is then in view,
  small, and grows for about 0.5 s (0.8^30: 0.5 m). During the lift the camera stays below the rider, looking up the
  tube, the rider centred; the same after a jump into it.
- **Tricks in the tube:** none of the three objects stores a trick, state or score field (above), so Tricky's code
  has no rule against tricking while lifted. The user's Tricky run shows no trick and no score change in the tube;
  Tricky also adds trick points only on landing. The port is not changed here.

### 41.2 Why the port cut and floated [verified: runs, camera state logged each tick]
- **The cut:** SSX 3's chase camera (cDEFAULT_3ChaseAlgorithm, type 61) is rigid: Position = CamTargetPos -
  direction * LastDist each frame. The ZBoost moves the rider 44,090 units in one tick, and the eye moves with it:
  the eye stays 3.4 m below the rider (P z -44,463 to -257 in one tick). The frame pacer then counts it as a cut.
- **The float:** a jump starts SSX 3's jump camera. cLookAtChaseAlgorithm::updateAirCam builds the full-air curves 14
  frames after take-off, scaled by a ramp of the jump's vertical speed (300 .. 500). They lift the eye up to +1,131
  and the look-at point up to +849 units times the amplitude over 4 s of air, scaled by the eye's distance / 300. That
  shape suits a jump's arc. A jump into the tube keeps the rider airborne and rising for about 3 s, so the eye rose
  past it. Scripted run (Cross released at the tube's lip, AI tick 1362): the eye went from 4.1 m below the rider at
  the snap to 2.7 m above it at AI tick 1640, with full-air deltas +280 (eye) and +210 (look-at). Frames:
  review/t5f14/jump_exit_before_top_after_bottom.png (top: before). The trick score and the trick's smoke
  also cover the top centre, where the rider is while the lift carries it.
- Only Megaplex has a snap box (the ZBoost `Mdl_Endboost_Z`); the other imported tracks have no tube.

### 41.3 The change (pc/tracks/tubecam.cpp; presentation only)
- **The catch-up:** race.cpp's Forces reports the snap's move (first runs only). The frames drawn after it show the
  camera's eye at -move * 0.8^n from the camera's own (n: ticks since the snap), with the same look. This is Tricky's
  0x174238 for this move. It ends below 1 unit (48 ticks for Megaplex's 441 m). The eye is stood in for only while
  a frame is drawn (hooks game_render_views / game_render_top, as pc/net/prerace.cpp's wait camera does); the
  camera's own state is untouched. The pacer gets the leap (GfxPaceViewLeap, sGfxDrawList::mViewLeap), so
  interpolated pictures carry the flight instead of cutting.
- **The swoop:** while a tube force holds a rider (LapBoost lifting, the ZBoost's catch, TubeEndBoost), the chase
  cameras that follow it end the jump swoop as a landing does (hook tick_end): the flags stop, the deltas fade
  by 0.93 a frame, and no new curves are built. SSX 3's tracks are untouched (no snap box, no tube force).
- `SSX3_TUBE_CAMERA=0` restores the old camera (a test switch). No importer, compiler or IR change.

### 41.4 Checked (round T5F14; Linux -O2 lockstep, Megaplex race, unless named)
- **Frames** (software back end, every 3rd tick from the snap; Tricky's videos at 60 fps every 3rd frame above):
  review/t5f14/jump_tricky_top_port_bottom.png (Cross released at the lip) and
  nojump_tricky_top_port_bottom.png (the autopilot's line). Both now fly up the tube for about 16 ticks, rings
  passing, out of the top opening, with the rider centred and growing, as in Tricky. The catch-up ends after 48 ticks.
  The jump's exit: the eye stays 3.4 m to 0.6 m below the rider to the top (before: 2.7 m above it, the rider out of
  view; jump_exit_before_top_after_bottom.png).
- **Presentation only:** the jump run's tick logs equal the build without the change (3,700 race ticks, the lift, the
  snaps and the swoop's end included); the autopilot race equals 94b3e2c3's to race tick 1500 (6 snaps). The camera's
  update runs after the frame's ticks; the eye swap is undone before the next.
- **Sync test** (`SSX3_SYNCTEST=8`, `SSX3_SYNCTEST_WRONG=2`) across the tube to race tick 1500: 0 mismatches, and its
  tick log equals the plain run's.
- **Windows = Linux:** the Windows -O2 build's tick log of the autopilot race equals Linux's to race tick 1500,
  the catch-up logged the same.
- **Uncapped** (the user's settings: fps uncapped, interpolated pictures; Windows, hidden, real time): in the pacer's
  30-tick window holding the snap, 17 pictures a tick and 0 view cuts (the flight interpolated); with
  `SSX3_TUBE_CAMERA=0`, 2 cuts there.
- **Code gates:** classic identical at -O2 and -O0 (3,000 race ticks); elf_check byte-identical (no src/ change);
  trap_check 0 (-O2, -O0, win32); odr within its baseline; override_check 0 findings; cc_check 0 fatal; pun_check
  counts as 94b3e2c3; the determinism audit OK (0 findings); layout_check run (static data listed, no finding).
- **Not run:** the replay. A Megaplex race to its end is long, and the last lap skips the tube (RECON_MEGAPLEX.md (private notes) 1.2), so the end's
  replay has no snap. Forces runs the same in a replay, so its catch-up is drawn there too.

### 41.5 Open
- The trick score text and the trick's smoke sit at the top centre, where the rider is while the lift carries it.
  That is SSX 3's HUD; the user's own run will show whether it still hides the rider.

## 42. Reset objects: Tricky's body test, the grindable crowd stands, the ResetZone walls (round T5F15, 2026-12-06)

Fork 2d075ace + this round's patch. PLAYTEST_USER_1 U: on Elysium the port resets a rider grinding a crowd stand's
top rail ("OFF LIMITS"), where Tricky lets the rider grind it; the user also met out-of-bounds zones at random-looking places.

### 42.1 Tricky's rule [verified: 0x125088, 0x25b878, 0x25bf48, 0x11c770, 0x2361b0, 0x237480, 0x237d50, 0x25c420]

- **One query for every static object:** a reset object is a static object whose slot set runs effect 13. Each
  rider update 0x125088 builds a query (0x257810) from the rider's sphere tree (rider +1136) and walks the static
  objects with collide flag 0x20 whose world box (+204 / +216) overlaps the body's box, strictly (0x25b878). Per
  object, 0x25bf48 tests each model node that has a LOD 0 against the object's next collision part, in that node's
  frame (37.5); the first object reached (depth >= 0) goes to the hit handler (0x13bd40: slot 1's chain, effect 13,
  the reset request 0x118f10). The same query takes gems and boosts (25.3).
- **Which spheres, by motion state** (rider +1060, the switch 0x11c770, table 0x366090). The mask is the tree's +36
  (rider +1172):

  | Tricky state | Update | Object test | Mask |
  |---|---|---|---|
  | 1 (air) | 0x108378 | 0x1089f8 | -1: every joint |
  | 2 (ground) | 0x10a0d8 | 0x10ae80 | -1 (the terrain test 0x126250 before it runs with 3, 0x31d300) |
  | 3 (rail) | 0x10b0d0 | 0x10c004 | 3, set in the call's delay slot (0x10c008) |
  | 4 | 0x10afe0 | none | - |
  | 5 (wipeout) | 0x10c2f0 | 0x10c7dc | 0xfc3 (0x31d310) |
  | 6 | 0x1102c8 | 0x110730 | 0xfc3 |

- **The body** (built by 0x236050, placed by 0x2361b0): a bounding sphere at the midpoint of the thighs (joints 8, 9),
  radius 100 x the character's scale (+32), and 18 joint spheres from +48 (stride 32, radius at +16): 0 upper back
  25 cm, 1 head 20, 2 / 3 biceps 15, 4 / 5 forearms 15, 6 / 7 hands 10, 8 / 9 thighs 25, 10 / 11 calves 20, 12 / 13
  feet 30, 14-17 the board: 20 cm spheres at the feet's midpoint +/- 70 and +/- 45 cm along the line between the
  feet. The bones by name from DATA/CHAR/MDLPS2.BIG's skeletons (upper_back, head, l_bicep ... r_foot).
- **A mesh part** (method 1): one-sided (0x237480) or two-sided (0x237d50) by the node's LOD 0 word +28 bit 0
  (0x25c4e4: vtable +40 or +48). One-sided: the bounding sphere's centre 0 <= d <= R in front of the triangle's plane
  with its projection inside (the VU0 program at 0x23b6b0, tolerance 1e-4), or a vertex or edge within R; then, with
  a mask, a joint of the mask with d < r (no lower bound: behind the plane counts) and its projection inside, or a
  vertex or edge within r. Two-sided: |d| <= R, the normal turned towards the centre.
- **A box part** (method 2): the node's LOD 0 box (lo +4, hi +16) in the node's frame (0x25c420); 0x257ba8 ->
  0x238640 -> 0x23b6e8 tests the bounding sphere against its faces only (no joint pass). Elysium's ResetZone1 boxes
  are zero-thickness 20 x 20 m walls (x 0, y -994..1006, z 0..2000), most of them yawed.
- **On a rail (mask 3) only the upper back and the head meet objects.** A rider grinding a rail beside or over a
  reset mesh resets only when its back or head reaches the mesh (within 25 / 20 cm).
- **Corrections:** 28.2 says the test never runs in a wipeout or states 4 / 6: states 5 and 6 test with 0xfc3 (the
  back, head, hands, thighs and calves); only state 4 has none. 30.2 says mask 3 is the board's spheres: it is joints
  0 and 1 in both games (Tricky's upper back and head; SSX 3's tree spheres 0 lowerspine and 1 head), so R4D's hook
  (3 for SSX 3's own rail object test) stands as it is: the same spheres.

### 42.2 Why the port reset the grinding rider

- The importer made each reset object one volume tested with the rider's position: a mesh as its triangles within a
  reach (150 cm for a trigger, 100 for a solid object), a box object as the PBD instance's axis-aligned world box (at
  least 150 cm each side), all parts in the instance's frame.
- **Elysium's crowd stands** (`Mdl_Crowdstand_S_Reset` 40, `_C_Reset` 14; flags 0x21: drawn and hit, not solid): six
  one-sided triangles each, the sloped seating, normals up (0.8-0.95). The stands' top rails run 66-130 cm from them
  (rail 138: 70 cm above), so a grinding rider's position was within the 150 cm reach: reset. In Tricky the grinding
  rider's back and head are 155-222 cm from the seating: no hit. 38 grind rails lie within the old reach of 28 S
  stands, 6 of 2 C stands. Snowdream's stands are the same objects (S 22, two-sided there; C 6, Cu 6, Su 18): 29
  of them reach 33 grind rails.
- **Elysium's ResetZone walls** (`Mdl_ResetZone1` 201, `Mdl_ResetZone_Elysium` 1; box method): the axis-aligned box
  of a yawed 20 m wall reached a median 4.2 m and up to 14.4 m off the wall (`Mdl_ResetZone1_1197`: its box held
  rails 29, 45 and 46; three computers reset there in the autopilot race). These are the user's out-of-bounds zones at random-looking places.
- Megaplex's `Mdl_Door_SmallIRIS` (3): 7 parts, 6 of them in non-identity node frames, were placed in the instance's
  frame.

### 42.3 The port (importer 42, IR 1.32, compiler 42, behaviour member 16; COMPILER.md 38, IR.md 41)

- **The importer** gives a mesh or box reset object Tricky's test: `test` sphere_mesh (each part's triangles through
  its model node's frame, wound to the part's stored normal, `sided` 1 or 2 from the LOD flag) or sphere_box (one
  volume per model node with a LOD 0: its LOD box as an oriented box, `obox`, a plane's half extent 0); `centre` /
  `axes` become the instance's world box, the query's pairing box.
- **pc/tracks/race.cpp** builds Tricky's body from SSX 3's rider each AI tick (TrickyBodyOf): SSX 3's 10 tree spheres
  (cRider::loadRider: lowerspine, head, biceps, forearms, thighs, shins) at Tricky's joints 0-5 and 8-11 with
  Tricky's radii, the hands and feet from the skeleton (LHandSkelIndex, RHandSkelIndex, the legs' FootSkelIndex),
  the four board spheres from the feet, the bounding sphere at the thighs' midpoint (100 x the character's scale),
  and the body's box. The joints by SSX 3's motion state (TrickyJoints): MS_Ground / MS_Air every joint,
  MS_Railslide and MS_Handplant 3 **[I: a handplant is on a rail or lip; no Tricky state matches it]**, MS_Wipeout
  0xfc3, the rest none. TrickyTouches: the strict box overlap, then TriHit (42.1's mesh rule) or BoxHit (the
  bounding sphere against the oriented box's faces).
- **Unchanged:** the sphere bodies (Alaska's rivers 11, Garibaldi's 44, Merqury's zone boxes 31 and
  `Mdl_Subway_TrainLeft`): their packed octrees are not decoded, so they keep the position test in the instance's
  box. Snowdream's `Mdl_Trigger_ResetStart` is still held by the start filter (the filter tests the new volumes
  within 150 cm, as before).

### 42.4 The volumes, by course (scratch audit: the old IR against the new; the old test against the rails' points)

| Course | Objects (count) | Was | Now |
|---|---|---|---|
| Elysium | crowd stands S 40, C 14 | triangles, 150 cm reach; 30 reach 44 grind rails | one-sided body test |
| Elysium | ResetZone1 201, ResetZone_Elysium 1 | axis-aligned boxes (up to 14.4 m off the wall) | the wall |
| Snowdream | crowd stands S 22, C 6, Cu 6, Su 18 | triangles, 150 cm; 29 reach 33 rails | body test (S two-sided) |
| Aloha | ResetZone planes 171 | triangles, 150 cm | two-sided body test |
| Garibaldi | crowd stands 64 (solid), ResetZone_40x40 20 | triangles, 100 / 150 cm | one-sided body test |
| Megaplex | reset zones 41, pinball doors 3, iris doors 3 | triangles, 150 / 100 cm | body test; iris parts placed |
| Mesa | crowd stands 28, tree backs 174 (solid) | triangles, 100 cm | body test |
| Merqury | 11 meshes; `Mdl_Subway_TrainRignt` (a box) | triangles, 100 cm; a box | body test; 4 boxes (4 nodes) |
| Untracked | Proxy_ResetThing 1 | triangles, 150 cm | two-sided body test |
| Alaska, Garibaldi, Merqury | rivers 11 / 44, zone boxes 31, TrainLeft | the instance's box | unchanged (bodies) |

Pipedream and the trick course have no reset objects.

### 42.5 Checked (round T5F15; Linux -O2 lockstep, fork 2d075ace + the patch, unless named; scratch logs)

- **The 11 courses** import (importer 42), validate clean and compile (compiler 42) in all three modes.
- **The user's stand** (Elysium, the stands by the "Jacked Up" billboard, rails 135 -> 134 -> 133 -> 132; the
  user's OFF LIMITS frame shows the same spot): rider 0 put on rail 135 at AI tick 600 (a scratch diagnostic; no
  input) grinds the four rails end to end, AI ticks 610-1390 (280 m, 14,910 points), and lands: no reset. With HEAD's
  world the same warp resets at once (volume 16, the stand's seating; motion state 1). Frames:
  review/t5f15/elysium_stand_rail_your_videos_top_port_bottom.png (the play-test videos on top: the port's OFF
  LIMITS, Tricky's grind; below: HEAD's world, then the fix), elysium_stand_rail_after_001010 .. 001610.png and
  elysium_stand_rail_before_000970.png.
- **The far stands** (rails 292 -> 284, 270 m): grinds AI ticks 605-1300, with no input and with the autopilot; HEAD's
  world resets it within 10 ticks of the warp (volume 245).
- **The real resets still fire** (the same diagnostic, the rider flown into the object at 15 m/s from 4 m):
  `Mdl_ResetZone1_1145` (Elysium's wall: reset at 3.2 m, volume 14, in the air), `Mdl_Crowdstand_S_Reset_1010`
  (Elysium's seating from above: volume 0), `Mdl_Resetzone_ABC_4000` (Megaplex's tube-top ring from above, off the
  hole: reset at z -30, volume 22). The rivers: Alaska's autopilot race has the same 8 river resets as with HEAD's
  world (riders 0-5 at volumes 2, 5 and 7, on the ground, in the air and in wipeouts). Megaplex's lifted riders still
  pass the ring's hole (no volume 22 reset in either race).
- **The autopilot races** (seed 1, 6 riders, to race tick 12000 or the end; HEAD's worlds against the new):
  - Alaska, Garibaldi, Merqury, Mesa, Snowdream, Untracked, Pipedream and the trick course: the same tick logs and
    resets.
  - Elysium from race tick 4800: with HEAD's world `Mdl_ResetZone1_1197`'s box (the widest: 14.4 m off its wall)
    reset riders 4 (twice) and 1 near (61k, 42k, -46.8k); now none.
  - Aloha from race tick 337: riders 3, 1 and 0 still reset at the start's reset planes, 6, 4 and 7 ticks later (when
    the body touches the plane, not 1.5 m before); the race diverges from there (4 resets in HEAD's run, 5 now; a
    different order of finish).
  - Megaplex from race tick 1050: rider 1's reset at `Mdl_Resetzone_A_1014` comes 4 ticks later (1053 against 1049);
    the race diverges from there (11 resets in HEAD's run, 17 now, all at the reset zones and the doors). Of the
    meshes only the iris doors' triangles moved (up to 10.9 m: their parts in their nodes' frames).
- **The sync test** (SSX3_SYNCTEST=8, SSX3_SYNCTEST_WRONG=2) on Elysium across the user's stand (the warp, then the
  autopilot): passed, 0 failures over 1,561 rollbacks; its tick log equals the plain run's (139 lines, race ticks
  0-1380; rider 0 on the rail from race tick ~430 to ~1200, no reset).
- **The replay** (fork fe2bcf28 + the patch): Elysium raced to its end across the user's stand (the warp, then the
  autopilot; rider 0 first at race tick 14594 with 0 resets; race over after 15181): the results' replay repeats the
  race's 1,460 tick lines (race ticks 0-14590), the grind included (the scratch warp re-applies at its AI tick in the
  replay's re-simulation).
- **Windows = Linux** (hidden, D3D11, on fork 2d075ace + the patch): Elysium's autopilot race to race tick 6000,
  601 tick lines equal.
- **Checks:** on fork fe2bcf28 + the patch, classic_check identical at -O2 and -O0 (3,000 race ticks) and
  `tools/elf_check.sh` on the patched tree (checksum OK, the hybrid byte-identical). On fork 2d075ace + the patch
  (the builds before the rebase onto N10, which touches no pc/tracks or tools/tracks file): trap_check 0 (Linux
  -O2 / -O0, Windows); odr_check 0 outside the baseline; override_check 0 findings (26 overrides, 102 hooks);
  cc_check 0 fatal; pun_check the same counts as fork 2d075ace's; the determinism audit OK (linux, win32);
  layout_check: the image and static data as before (pc_tracks_race.cpp's static data grows 4 bytes; the volumes
  are on the heap, 128 bytes each).

### 42.6 Open

- The sphere bodies (rivers, Merqury's zones): Tricky tests the bounding sphere against the body's packed octree,
  not decoded. In the old audit 5 Alaska river boxes hold points of rails 32-36 (rails 0.1-2.6 m inside the boxes'
  tops): whether Tricky resets a rider grinding them is not known.
- The query returns the first object it reaches; the port tests every volume (a rider in two at once resets once
  either way).
- The pickups' boxes still use the model's scale, not the LOD box (25.3).

## 43. The autopilot's jumps on Tricky's courses (round TF2, 2026-12-12)

- The input bot (the development autopilot, the server's bot for an absent human) now holds the jump through an
  imported course's AI path jump zones (Tricky's event 100), as SSX 3's computers do (OG.md 28.1). Tricky's
  compiled worlds are unchanged (11 worlds, file by file); only the bot's riding changes. Tokyo Megaplex's race:
  rider 0 P2 at race tick 16,068, the lap markers counted.

## 44. Start lanes and board effects on moving objects (round TS, 2026-12-12)

The user's 0.7.0 play-test: on Pipedream every rider started from the same gate (an online Showoff, two humans),
and on Tokyo Megaplex the moving metal ramps and the grate at the end of the lap tube laid the board trail and snow.

### 44.1 Tricky's start lanes [verified: SLUS_203.26]

- **The rule** (0x1112f4..0x111394, after every rider is made): `s4 = (6 - n) / 2`, n the race manager's rider count
  (+136: humans, then computers, counted at 0x110d88 / 0x110e88); rider i takes lane `i + s4`: 0x197ef8 (gPaths
  0x337fb8) returns the lane's path record (`*(paths + 20 + 4 * lane)`: the .aip / .sop start list, 0x198518, as
  aip.py's `lanes` lists them), 0x118068 stores its paths (rider +22432 / +22436) and the rider init 0x116ab8 puts the
  rider at the lane path's start (+12) along its direction (0x197738) by the knee offset (0x11ea00), putAt 0x11cae8.
  So a race of 6 rides lanes 0-5, a 1v1 lanes 2 and 3, a lone rider lane 2. 0x14d898 (a restart) puts rider 0 on
  lane 0. SSX 3's cRider::initPath gives rider i start point i: the same for 6 riders, not for fewer.
- **Pipedream's data:** its 6 lanes (AIP and SOP alike: start list 0, 3, 6, 9, 12, 15) sit on two spots, x = 158
  (lanes 0, 1, 3) and x = 16 (lanes 2, 4, 5), between its two start gate models (x 16 and 299). Tricky only ever
  started 1 or 2 riders there (Showoff and free ride), on lanes 2 and 3: the two spots. The port's 1v1 took lanes 0
  and 1: one spot.
- **The port** (rider rule `start_lane_by_index` false, IR 53; compiler 56's BEH_RULE_START_CENTRED;
  pc/tracks/race.cpp PcTracksStartLane through hook freeroam_spawn, before the Jam and gate rows): rider i of n takes
  the type-1 start point `i + (6 - n) / 2` with its paths, n = cBENewRaceInterface_newRace's iNumberRiders. A race's
  humans are placed before its computers are added (the count then holds the humans only), so once every rider
  exists those placed for another count take their lane again. The free ride keeps its own row (FREERIDE.md).
- **Checked:** Pipedream's Slopestyle Jam of 2: r0 (16, -1), r1 (158, 2) at race tick 0 (before: both at x 158, 4 cm
  apart); its 6-rider race: every rider's tick-0 position as before (lanes 0-5); tools/online/track_check.sh's Jam
  of 2 on Pipedream (a converted pack, server and client): lanes 2 and 3, 624 hashes checked, 0 bad, PASS.

| Course | Race: 2 riders before / after (cm) | Slopestyle: 2 before / after | 3-5 riders after | 6 riders (unchanged) |
|---|---|---|---|---|
| Alaska | 140 / 6891 | 135 / 6585 | 133-140 | 133 / 135 |
| Aloha Ice Jam | 138 / 137 | 140 / 140 | 135-137 | 137 / 135 |
| Elysium Alps | 140 / 140 | 143 / 140 | 127-138 | 127 / 135 |
| Garibaldi | 140 / 133 | 141 / 141 | 133-136 | 133 / 134 |
| Tokyo Megaplex | 140 / 139 | 142 / 143 | 135-137 | 137 / 135 |
| Merqury City | 140 / 140 | 147 / 140 | 133-134 | 133 / 133 |
| Mesablanca | 137 / 140 | 140 / 137 | 134-137 | 134 / 137 |
| Pipedream | 4 / 142 | 4 / 142 | 1 | 1 / 1 |
| Snowdream | 139 / 140 | 140 / 138 | 127-140 | 135 / 127 |
| Trick Tutorial | 267 / 653 | 267 / 653 | 180-187 | 180 / 180 |
| Untracked | 257 / 113 | 448 / 107 | race 22-113, slope 0-107 | 22 / 0 |

  The closest pair of the riders' start points, horizontal (py: sweep_starts). Alaska's lanes are two groups of 3,
  69 m apart: a 1v1 there starts one rider at each, as in Tricky. Pipedream (3-6 riders) and Untracked's Slopestyle
  (lanes 0, 3 and 5 on one point) have fewer spots than riders in their data: Jam riders are ghosts there; neither
  course has an online Race (MODES_ONLINE.md 23). SSX (2000)'s courses keep rider i on lane i (OG.md 29).

### 44.2 Board effects on objects [verified: the contact; values open]

- **Tricky's object contact** (0x25bf48, its tail 0x25c5a0; the query walks the hit model's object entries, 24 bytes,
  s5 += 24 at 0x25c614): a record with no surface (-1) gives contact type 1 and the rider surface 10 (0x10c934: type
  1 or 3 -> 10); a record with a surface gives type 2 when the hit object is animated (its entry's +16, the animation
  offset), else type 0, and the rider takes the record's surface. Patches give type 0 (0x25b5e4).
- **Type 2 turns the board effects off:** the board spray (0x132648: off for contact types 2 and 3, 0x132704) and the
  two board effect steps that read the surface's 100-byte row (0x12e008 -> 0x12c7e0, 0x12e0e8 -> 0x12ccc8; they
  return at once in type 2, 0x12e040 / 0x12e138). The surface still drives the physics and the sounds.
- **The port** (rider rule `moving_ground_board_fx` false; BEH_RULE_MOVING_GROUND_NO_FX; hooks track_ground_fx in
  cGroundMotion::setupGroundVectors / cRailslideMotion::step and board_fx_off in cBoardTrailFX::shouldPlow,
  cBoardWakeFX::update, cDynamicSprayFX::update): a ground hit with a ride surface on an animated mesh (it passes
  cAnimNode::updateIntersectInfo, hook anim_ground_still) lays no trail, wake or spray. Presentation only: the rider's
  surface, physics, sound and state hash are unchanged. The port counts every mesh of an animated model; Tricky only
  its animated objects.
- **The objects it touches** (solid, with a surface, animated): Tokyo Megaplex's Mdl_Ramp_Fan (the moving ramp) and
  the 2 Mdl_Ramp_BEntrance, Aloha's Mdl_BarrierDynamic_KickerAnimated, Elysium's 4 event kickers (Mdl_DynKicker_Event1)
  and Mdl_Elys_Door. The animated solids with no surface (type 1: Tricky's surface 10, no spray) that the importer
  gives its ride surface 0 (12.3: Megaplex's Mdl_PinballDoor00 and Mdl_Door_SmallIRIS) lose the effects too.
- **Checked:** a Tokyo Megaplex race (the autopilot, rider 0, and 5 computers): rider 1 rode onto a moving object
  (surface 0) near race tick 5,340, its board effects off, and back on as it left (the log's `[tracks] rider 1: onto
  a moving object`). Before / after frames of the fan ramp are still to take (the rider must be steered onto it).
- **Not changed, from the data:** Megaplex's Mdl_EndFan_Grating (the lap tube's end grate, 4 records), Mdl_Ramp_A,
  the pinball dividers and objects carry surface 1 (packed snow) and are still: type 0, Tricky's packed-snow spray
  (0.02856) applies, so the port's trail there follows Tricky's data. Whether Tricky's trail step draws on an object
  at all is open (0x12c7e0's row values are built at run time, 29.3).

### 44.3 The surface sweep (every imported course)

| Source surface | SSX 3 surface | SSX 3 trail | Tricky spray | Courses | Note |
|---|---|---|---|---|---|
| Tricky 0 (reset) / 1 / 11 | packed snow | yes | 0: no, 1: yes, 11: no | all | 0 is the reset snow, 11 grey snow (Mesa) |
| Tricky 2 / 8 | loose snow | yes | yes | Aloha, Merqury, Mesa, Snowdream | |
| Tricky 3 / 4 | powder / deep powder | yes | yes | all but Pipedream | |
| Tricky 5 / 6 | ice | no | 5: yes (0.1998), 6: no | all | |
| Tricky 7 | water | yes | no | Aloha (39 patches) | open |
| Tricky 9 | rock | no | no | 6 courses | |
| Tricky 10 ("Wall") | impassable | yes (powder depth) | no | 9 courses, 3,232 patches | open: the course walls |
| Tricky 12 / 13 / 18 / 19 | metal | no | no | Pipedream, Megaplex, Snowdream, all | |
| Tricky 16 | sand | yes | yes (0.02856) | Aloha (10) | |
| Object word 1 / 3 / 5 / 9 / 10 / 12 / 13 | as the patches | as above | as above | | moving ones: 44.2 |
| Object word -1, mostly up | packed snow (RIDE_SURFACE, 12.3) | yes | (Tricky: surface 10, no spray) | | open |
| SSX 2000 10 / 11 / 12 / 13 / 14 | impassable / rock / wood / metal / glass | 10 only | | all | OG.md 29 |

  The open rows lay a trail in the port where Tricky has no spray; Tricky's trail values per surface are not read
  (29.3), so they stay as they are until they are (a memory read of (G2->1840)->36 in the reference PCSX2).

## 45. Tokyo Megaplex: a wipeout in the lap tube, catches after resets, the meter, pads, buttons (MX, 2026-12-12)

The user's 0.7.0 play-test (an online Free Ride; the video stays in the user's backup). Proofs: review/mx/
(items1_2_logs.txt, item3_meter_before_after.png), Linux -O2 lockstep runs on the release converter's pack.

### 45.1 A wipeout in the tube [verified: 0x140b90, 0x140e98 .. 0x140edc; src/ai/motion/wipeoutmotion.cpp]

- **Cause.** SSX 3's wipeout in the air (cWipeoutMotion, WipeoutMotionState kWMS_Air) flies its air predictor's arc;
  cRider::applyBoost relaunches the predictor in MS_Air only, so a force's velocity change on a tumbling rider was lost
  at its next step. A rider that bailed before or in the tube hovered 2-3 m over its bottom until it recovered
  (2.7 s in the scripted bail); a bail during the lift dropped it back. ZBoost's snap moved a tumbling rider to the top
  and the predictor put it back below every tick (62 snaps in 1.5 s).
- **Tricky** copies a wiped-out rider's damped velocity into its wipeout body every frame (LapBoost, rider +23264's
  +1456 / +1488) before the lift adds to it, so the lift carries a tumbling rider.
- **Fix (pc/tracks/race.cpp WipeoutBody):** every force's velocity change (Impulse) and ZBoost's snap relaunch the
  wipeout's predictor from the rider's position and velocity, as cWipeoutMotion::throwRider does in the air; on the
  ground the wipeout's step already integrated the velocity. A bail before the tube is lifted and snapped to the top
  at once, and the tube's end pushes it out as a riding rider. Applied to every force, not LapBoost alone: with
  LapBoost alone a tumbling rider left at the top fell back down the tube, and a falling rider that the tube's ZBoost
  caught was snapped back to z 0 every tick for good. [I] whether Tricky's Boost / TubeEndBoost move its wipeout body.
- **Shared:** a tumbling rider in the air inside any force box now feels it (Alaska 7 forces, Merqury 18, Megaplex
  42). Autopilot races: Alaska and Merqury tick for tick as before; on Megaplex AI rider 3 takes another line from
  race tick 4,200 (the pinball rooms) and the order changes; rider 0 still finishes at race tick 16,068 with the four
  passes counted.

### 45.2 A ZBoost catch outlived a reset

- **Cause.** A version-8 ZBoost catches a rider (LapRider::caught) until it reaches the target height, as Tricky's
  (0x141cd8 clears the byte only there; 0x141c80 / 0x141f98 do not). Tricky's reset fades 0.8 s with the rider's
  motion running, so the lift goes on and lets go; SSX 3's reset (motion state 3) holds the rider and the forces skip
  it, so the catch outlived the reset: the twinAirShaft ZBoosts (snap 0, target -120 m) pushed a reset rider straight
  up with no horizontal speed (90 ticks in the scripted run), and the tube's ZBoost (snap 4 km, target 0) would hold a
  rider placed below 0 at z 0 for good.
- **Fix:** a resetting rider's catches end (EndCatches, which logs the reset ending its ZBoost catches); pc/net's Free
  Ride respawn (the next run from the gate) clears the rider's forces state (PcTracksRiderPlaced). Simulation state in
  the track page: rolled back with it.

### 45.3 The online Free Ride ran no laps

- LapsOn() had the standalone Free Ride but not pc/net's (PcNetFreeRideOn): an online Free Ride counted its finish
  line at the first pass and its next run put the rider on the gate 3 s later (the jump back to the start a play test showed).
  Tricky runs its laps in free ride (FREERIDE.md 5); the online one now does (the descriptor run: the marker 4 -> 3 ->
  2 -> 1 and three lifts in 200 s, no finish).

### 45.4 The course meter: COMPILER.md 52

### 45.5 The speed pads' sound (open)

- The ADL gives patch 53 to 6 of the conveyor pairs (Base and DoubleGreen at (-35628, -15108), (-31905, -17370),
  (-36782, -12855), (-34802, -14292), (-28827, -19167), (-10352, -16389)); the others and the Boost volumes have none.
  Tricky plays it from its object test (0x125088: every joint of the body in the ground state, the board's four 20 cm
  spheres among them). The port's hit sounds come from SSX 3's static-object test only, which stays above the ground,
  and SSX 3's ground probe meets the floor under those pads, not the pad (a scripted drop on the (-28827, -19167) pad:
  the probe reported no instance there). A hook on the ground probe's instance (tried, not landed) gave other
  objects' sounds (the tube's entrance ramp, patch 18) but never 53. Open: a Tricky-style body test against the pads'
  collision.

### 45.6 The buttons' press look (open)

- 76 collide scripts (one per button trigger) run, as the doors and pillars they work show: the trigger's Debounce,
  MakeObject + AddTexFlip (StartId 0, 3.5 fps) and Signal 301 (frame 1) on the face (Mdl_Button_BEntrance), its 1 s
  Debounce. The faces' material has a 2-frame flipbook (textures 50, 69). Not checked at run time: whether the flip
  shows (the face's modifier, its material count, the drawn record).

### 45.7 Gates (fork 265d69c4 + MX's 2 commits; Linux -O2 lockstep unless noted)

- Megaplex race (autopilot, the release converter's pack): rider 0 finishes at race tick 16,068, the four passes
  counted; Alaska and Merqury races tick for tick as before; Tricky's other compiled worlds byte-identical
  (COMPILER.md 52). Rebased onto round TS (078d06d0): only compile.py's version comment met; the builds again below.
- elf_check byte-identical; fmt / override / trap / ODR clean; pun_check 91 283 55 0 1; Linux -O2 / -O0 and win32
  link; classic race identical at -O0 and -O2 (3,000 race ticks); net self-test PASSED; sync test on Megaplex (K 8,
  wrong guesses every 2nd rollback, to race tick 8,100: 12 lifts) 0 failures over 9,000 rollbacks.
- tools/online/track_check.sh on Megaplex (Linux server + client, UDP): the race 804 hashes, 0 bad, PASS; the free
  ride 299 hashes, 0 bad, PASS, both riders counting the lap markers (4 -> 3 -> 2) with no finish at the first pass.

## 46. Tokyo Megaplex: the speed pads' sound, the buttons' press (MX2, 2026-12-12)

The two items round MX left open (45.5, 45.6; the user's 0.7.0 play-test). Proofs: review/mx2/ (item1_pad_sounds.txt,
item2_button_before_after.png), Linux -O2 lockstep runs on my conversion of the user's disc, before (0.7.0's code and
converter) and after.

### 46.1 The speed pads' sound [verified: 0x25b878, 0x13bd40, 0x216c50; the boost nodes 0x140688 .. 0x1418a8]

- **Corrects 45.5.** Tricky's object query (0x25b878) takes only objects with collide flag 0x20 (+232) and a
  collision part. The conveyor models (Mdl_Conveyor_Base: flags 0x1, no collision; Mdl_Conveyor_DoubleGreen: 0x2001,
  no collision) have neither, so their ADL entries (id 20 -> patch 53, 6 pairs) never play. Every world has such dead
  entries (hits on objects without collision: Megaplex 259, Aloha 602, Snow 558, Merqury 469, ...).
- **The pads' sound is the boost volumes'.** The 15 Mdl_Conveyor_BOOST_Volume objects (flags 0x1020: 0x20, not drawn;
  a box; their Boost nodes push to 60 m/s at rate 3) carry ADL id 43 -> bank 2 patch 51, the 2 Mdl_Tube_BOOST_Volume
  objects id 26 -> patch 83. The query reaches them as any object, and the hit handler (0x13bd40: not solid) calls
  0x216c50, the hit sound of 22.3 (a camera within 40 m of the rider, the volume not in the 50-frame play history,
  curve 2's volume over the rider's speed, at the rider). The boost nodes' code calls no sound (Boost's update and
  apply 0x140688 / 0x140838, ZBoost 0x141cd8, LapBoost 0x140b90, TubeEndBoost 0x1418a8).
- The other boosts play nothing in Tricky or the port: Megaplex's twinAirShaft ZBoosts (2 with id 0, which names no
  patch: 22.3), its Exaust boosts and Endboost Lap / Z / End (no ADL entry). Elsewhere: Merqury City's
  Mdl_Trigger_Boost (one, id 26 -> its bank's patch 83, now played); Alaska's Mdl_ForceWind (one, id 0).
- The importer dropped these hits, counting them as sounds on instances the IR leaves out (the volumes are force
  behaviours, not instances). Now they are sounds.json's `force_hits` (IR 1.47, IR.md 54; the patches kept in the bank
  subset), the .snd's version 4 (COMPILER.md 53), and pc/tracks/race.cpp's ForceSounds: when a force with a hit sound
  reaches a rider (the force's own test, Acts: the same body box and sphere as Tricky's query, depth > 0 against its >=
  0) in a motion state whose update makes the object test (TrickyJoints), sounds.cpp plays it by the object hits' rule
  (PcTracksSoundsForce; the play history keyed per volume, shared by the riders). Presentation only.
- [I] Tricky's query hands the handler only the first object it reaches: an object listed before a volume would take
  that tick's sound there; the port plays every volume reached (each with its own history).
- Proof: rider 0 dropped onto Mdl_Conveyor_BOOST_Volume_0 (force 12) at AI tick 400: after, patch 51 at volume 127 on
  the boost's first tick (the speed 1,248 -> 2,515 cm/s in two ticks), before nothing; the autopilot race to race tick
  8,400: after, Mdl_Tube_BOOST_Volume_1 (force 7) patch 83 once, before neither. The rider's trace and both races'
  tick logs (Megaplex, Merqury City) are identical before and after.

### 46.2 The buttons' press [verified: 0x142e90, 0x1430b8, 0x1433d8, 0x13a980; src: checkActiveNode, transferFromOld]

- **Tricky's data.** Each button trigger's hit chain (slot 1) runs on its face (Mdl_Button_BEntrance_*: model 176,
  material 89, flipbook textures 102 green and 103 red; **corrects 45.6's 50 / 69**, the glass panes') a TexFlip node
  (start 0, forward, 3.5 fps, a duration of 0.5 s; 1.0 s for TrigButton_BEntrance_1, the Flipper buttons and
  IRIS_0 / 2) and signal 2 (frame ceil(1.0) = 1). The node (0x1430b8) steps the frame every 60 / 3.5 frames and
  wraps to 0; when its duration runs out, 0x13a980 restores the object's flags and deletes it, and the face draws its
  own material (frame 0). A press shows red for ~17 frames, then green (a 1 s one: red, green, red, green). Nothing
  animates: the face's model has no animation; the doors and pillars move by their own AnimObject effects.
- **The cause.** The port ran the chain (MakeObject + AddTexFlip + Signal 301 on the face, then MakeDebounce for the
  duration), but SSX 3's MakeDebounce on an instance whose node is of another kind replaces that node:
  checkActiveNode(ATYPE_DEBOUNCE) builds a cDebounceNode, whose transferFromOld takes over only the effect links and
  deletes the old node with its flip. At run time (a diagnostic copy) the face held a debounce node (type 0) from the
  press to its end, 29 ticks later, and never changed.
- **The fix (Tricky importer 44).** A TexFlip with a duration is MakeDebounce (that time) + AddTexFlip on it. The
  debounce node is a cMoveNode: cMoveNode::update runs its modifier block (the flip's update), cDebounceNode::signal
  passes the signal on to it, cMoveNode::render draws through the flip's material block, and its expiry (type 1)
  deletes it with no new node, so the face draws its own material again. Only Megaplex's button chains have a TexFlip
  with a duration (77 records); an unused effect in six worlds (fps 0, 7 s) is referenced by nothing.
- Data quirks kept, as in Tricky: TrigButton_BEntrance_1 (by the start conveyors) flips face 1030's face, 366 m away,
  not its own; its own faces (1036, 1037) and face 1003 (a duplicate at IRIS_1042's) are never flipped.
- Proof: rider 0 dropped on BEntrance_1030 at AI tick 400: before, green throughout; after, red from the press for 17
  frames, then green. The doors' path and the simulation are unchanged (the tick logs identical).

### 46.3 Changed files and gates

- Tricky pack (before against after, file by file): TRK_MEGAPLE_F / _R / _S (.snd 15,632 -> 15,780 bytes: version 4,
  17 force hits; .bnk 360,016 -> 382,432: patches 51 and 83 added; .ssb: the button scripts) and TRK_MERQUER_F / _R /
  _S (.snd + 20 bytes: one force hit; .bnk 395,840 -> 418,176: patch 83 added), and the manifest; the other 9 worlds
  byte-identical. SSX (2000)'s pack: every world byte-identical (the manifest's converter hash alone).
- Gates (fork a2cdf7e3 + MX2's 2 commits; Linux -O2 lockstep unless noted): elf_check byte-identical; fmt /
  override / trap / ODR clean; pun_check 91 283 55 0 1; Linux -O2 / -O0 and win32 link; classic race identical at -O0
  and -O2 (3,000 race ticks); net self-test PASSED; the Tricky importer's self-test ok. Sync tests on Megaplex (K 8,
  wrong guesses every 2nd rollback, to race tick 2,400; a diagnostic copy whose warp runs in the re-simulations too):
  over the button press (the face's flip frame 1 from AI tick 418 to 435, then 0; the node gone at 447) and over three
  conveyor pads (patch 51 once each, no replay in the re-simulations), 0 failures over ~3,000 rollbacks each.
  tools/online/track_check.sh on Megaplex (Linux server + client, UDP): the race 804 hashes, 0 bad, PASS.

## 47. Crash bags, start lights, the start stands, the grates (round TK, 2026-12-14)

The user's 0.7.2 play-test: fork issues #65 (the yellow crash bags do not move), #58 (Tokyo Megaplex's start lights
do not follow the countdown), #64 (Garibaldi's start stands and its left DANGER sign look wrong) and #60 (snow trails on
Megaplex's metal grates and the ramp by the tube).

### 47.1 The crash bags roll: Tricky's Roller [verified: 0x13d6c0, 0x18f8a8, 0x125088, 0x13bd40, 0x125a00, 0x125b70]

- **Tricky's data.** The yellow prism bumpers are `Mdl_Barricade_CrashBagA` (Garibaldi, 22 in the data, 4 of them
  hidden in Race) and `Mdl_CrashBag_Event` / `Mdl_CrashBag` (Snowdream, Elysium, Mesa, Megaplex): record bounce 5.0
  (20.0 on Snowdream), grip 0.2, flags 0x10A1, a body; their hit chain (slot entry 1) is one node 0, Roller, with
  (+12 mass 5.0 / 20.0, +16 elasticity 0.4 / 0.3, +24..+32 zero).
- **Tricky's Roller** (factory 0x18f8a8 case 0, 848 bytes, vtable 0x36d790; init 0x13d6c0) is SSX 2000's (OG.md 21.3):
  +12 the mass (its inverse kept in the rigid body), +16 the elasticity (node +208), the +24..+32 vector zero (no model
  of its own). Its rider test (0x125088) runs the hit chain (0x13bd40) first and the solid response (0x125a00) only
  if the object is still solid then; a node whose shouldRebound (vtable +84) is false takes the soft branch (0x125b70):
  k = 1 / (rider mass / bounce + 1), the rebound sqrt(max(0, (vn k)^2 - (1 - grip) k)) - vn k. SSX 3's
  cRider::doObjectCollision has the same soft branch (rider mass 100).
- **The cause.** The importer left Tricky's own Rollers unmapped (only SSX 2000's adapted form opted in), so a bag was
  a static wall: the rider wiped out against it and it never moved.
- **Tricky after the first hit [verified: 0x13d6c0, 0x125290..0x125708, 0x13f448, 0x17dda0].** The hit chain makes
  the Roller, whose init moves the instance out of the static collision (flags &= ~0x22, |= 0x45: SSX 3's own bits,
  0x20 a static box, 0x40 an active node). The first contact still takes the solid response (0x125a00), in the soft
  branch: shouldRebound (vtable +84, 0x17dda0) is the node's kind, 0 for a Roller. Every later contact goes through
  the rider test's second loop (0x125290): a node of kind 0 is met by its own intersection (0x2394a8 on the node's
  sphere at +336), an impulse on the Roller's body (0x154338, the masses and inertia) and 0x13f448 (the node's wake
  and the hit sound, 0x216c50); the rider is only read (its velocity at +336), never written. A rolling bag goes its
  way and the riders pass it. [unverified] The first contact's soft branch also calls a rider virtual (vtable +108,
  f12 = the impact x 0.0012) not identified here, so whether Tricky's rider wipes out on that first contact is not
  settled; SSX 3's response to it is a bump on the ground and no wipeout in the air (the proof below).
- **What SSX 3 did with the first fix [verified, diag trace].** SSX 3 keeps a rolling body solid: the bag touched
  the rider every tick, each contact added about 1 to mImpactAccum (cRider::reactToCollision) and cRider::updateSplit3
  reset the rider once it passed 4.5 (cRider::checkForReset(self, 0, 2), eAR_Stuck). Garibaldi, rider 0 dropped onto
  bags 2000-2002 at 1,300 cm/s: mImpactAccum 1.00 (tick 77), 1.89 (CS_Wipeout, tick 78) .. 4.74 (tick 88), CS_Reset
  at tick 89. Riding into the bags on the ground it peaks at 2.75 (a bump, no reset).
- **The fix (Tricky importer 47, IR 1.51, compiler 62, behaviour v25).** scripts' `roller` opt-in on Tricky too:
  such a chain is a collide script MakeObject + AddRoller (Mass, Elast from the record; cRollerModifier's constructor
  gives the first kick); rider rules `response_before_hit_script` false (0x125088's order, COMPILER.md 47) and
  `roller_solid_to_rider` false: the rules word's kRuleRollerPasses, with which hook object_hit clears a rolling
  instance's collision bits (kInstCollides 0x60) once its first contact took its response (a move node whose
  transform modifier reports kTransform_Roller). Counts (bound instances): Garibaldi 24, Elysium 43, Mesa 70,
  Snowdream 149 (116 of them its pylons), Merqury 264, Alaska 15, Trick Tutorial 10, Megaplex 2. Merqury's 103
  chains with a Roller among other records (the cans with lids, a Roller on another instance) stay out.
- Proof (final/shots 65v2, Garibaldi): dropped onto the bags, the old fix wipes the rider out ("RECOVER") and resets
  it; the new one sends the bag flying and the rider rides on (no wipeout, mImpactAccum 0); riding into them on the
  ground, both bags fly up and the rider takes a bump (CS_Bump, mImpactAccum 1.25) and rides on.
- **Not ported [verified, kept as SSX 3's]:** Tricky's body constants differ from SSX 3's cRollerModifier: the tree's
  inverse MOI x 0.075 (SSX 3 x 0.5), contact elasticity 0 (0.1), friction 0.5 (0.4); stop speed 277.78 the same.
  Tricky's later contacts push a rolling bag again (0x125290's impulse); here a rider passes it without a push.
- **Determinism.** The roller and the cleared bits live in game memory (cMemMan "RollerModifier", the instance's
  flags), which the whole-state rollback snapshots; the hook runs from the rider's own collision test.
- Earlier proof (final/shots 65, before any fix): the static bag stops the rider (a wipeout); with the Rollers the
  bag tumbles away.

### 47.2 The start lights follow SSX 3's countdown [verified: 0x113520, 0x113600, 0x13c07c; src: cGFGateState]

- **Tricky's data.** Seven worlds (Aloha, Elysium, Garibaldi, Megaplex, Merqury, Mesa, Snowdream) carry
  `Mdl_StartLights_1000` (drawn only, no slot; Megaplex: model 174, one material, flipbook textures 96-100: off, red,
  yellow, yellow, green). The event CountDownStart applies to it: a TexFlip node (start 0, no speed, sequence, 7 s),
  then after 1.0, 0.5, 0.5, 0.5 s the frames 1, 2, 3, 4 (record 9: record 3's signal with no owner test, the
  dispatcher's case 9 = 0x13c07c). Tricky's countdown (0x113520: StartCountdown runs the event StartCountDown, whose
  record 21 runs CountDownStart; timer -300, +2.0 a frame in 0x113600, EndCountdown at 0) lasts 2.5 s with a beep
  every 0.5 s: the frames land on its last three beeps and GO. Alaska's CountDownStart has waits alone.
- **The cause.** The event is run by no slot, so the importer never emitted it (TRICKY.md 46.2's unused effect (fps
  0, 7 s)): the lights stayed dark.
- **SSX 3's hooks.** cGFGateState::gainFocus (with beep 3) runs the location's world-script function
  StartlightBegin and cGFGateState::update at the countdown's zero StartgateOpen (cWScriptMan::isFunc / runFunc on
  the location's world section; no retail section defines StartlightBegin). Beeps every 60 ticks: 3 s.
- **The fix (Tricky importer 46, IR 1.49, compiler 60).** `scripts.countdown` maps the event beat for beat onto SSX
  3's: StartlightBegin = MakeDebounce (3 s + the node's 4.5 s after GO) + AddTexFlip (sequence, StartId 1, one frame
  a second); StartgateOpen = Signal 301 (frame 4) + Signal 300 (speed 0). The frames: 1 on "3", 2 on "2", 3 on "1",
  4 at GO, held 4.5 s, then the face's own material (frame 0), as in Tricky. It refuses (unsupported, with the
  reason) a countdown that is not one frame a beat ending at GO. Game memory only (a node and its modifier).
- Proof (final/shots 58, Megaplex race, frames every 5): before, the lamps dark through the countdown; after, red on
  "3", red + yellow on "2", red + yellow + yellow on "1" (the camera turns away at GO). The node appears at AI tick 0.
- **Online [verified, loopback lobby race on Megaplex, final/shots 58_..._online]:** the net race goes through the
  same cGFGateState (pc/net/race.cpp: the pre-race, then kGFSM_Gate), so the scripts run there too: the lights' node
  appears at AI tick 0 of the countdown and goes at tick 450 on the server and the client alike, the lamps step with
  the beats and show green at GO. Nothing to fix. From about tick 720 the lights hold a node again, on both machines
  alike [unverified cause: likely Tricky's collide script effect 25 (on IR instance 240), whose MakeDead takes 43
  start-area instances, the lights among them].
- **SSX 2000's Megaplex** is round OM's (OG.md 30.4): its lights run on IR 1.48's `countdown` behaviour (steps run
  at 180 / 120 / 60 / 0 ticks left, the last frame held). Tricky's take SSX 3's own named functions instead: the
  flipbook steps on its own modifier and ends with its Debounce, as Tricky's 7 s node does. Either form could carry
  both packs (one mechanism) if the coordinator prefers.

### 47.3 Garibaldi's start stands and left sign: Tricky's Race list [verified: 0x112550, 0x13af38, 0x2004f8]

- **What the port shows.** The left DANGER sign (`Mdl_WarningSign_Cliff_1001`) stands without its frame and arm; at
  the start some stand tiers are purple seat rows with no structure or crowd.
- **Tricky's data.** The frame and arm are a separate object, `Mdl_DirectionalSignStand` (model 43); the left sign's
  (instance 126) is in RaceMode's hide list (TRICKY.md 9.4). So are the stands' `Mdl_Crowdstand_Su_1001`,
  `Mdl_4x4_people_1001` (and 1002 / 1003, 1008-1010) while their `Mdl_Crowdstand_S_Reset` (the seat block, a reset
  object: slot 28, record 13) is not: e.g. at (-6774, -7518) only the seat block stays in Race.
- **Tricky's code.** 0x112550 runs RaceMode in game modes 0, 2, 4, 7, 9 (FreerideMode in 1, 6, 8; ShowoffMode in 3,
  5; jump table 0x364530). The list's State 2 is DeadNode (0x13af38: flags &= ~0xf0, &= ~2, |= 4); the object draw
  (0x2004f8) needs flags & 3 == 3; the restore that sets bit 2 (0x25edf0: the flag word's halves copied, | 0x102) is
  called from the world load (0x17e9b8, 0x263e2c) [I: before the mode event]. So in Tricky's race these objects are
  not drawn either: no texture id, palette, blend or translucency (T5F13)
  error was found, and the modes are from T2 (not a regression).
- *Round AK (49.1): the stands and the sign stand are type-25 numbers, which switch rails: Tricky's Race shows
  them. They are solid, so they stay hidden while 49.3's hold stands (the user decides).* *Round AK2 (section 50):
  shown, solid, in every mode.*
- **Open:** a PS2 view of Garibaldi's start in a Race would settle whether the user's reference differs (a Showoff,
  the port's Slopestyle, shows the full stands and the sign's stand).

### 47.4 Megaplex's grates and ramp: open [verified: 0x12c7e0, 0x12ccc8; I: the trail]

- `Mdl_EndFan_Grating`, `Mdl_Ramp_A`, `Mdl_Ramp_BEntrance`, `Mdl_Ramp_Fan`, the pinball dividers, objects and tunnel
  cover carry surface word 1 (packed snow on the patches); every one of Megaplex's word-1 objects is metal-looking,
  while its other metal objects carry 13 and the glass 5. The objects with no word (-1: walls, wedges, Tube_PlatformC)
  get the importer's packed-snow fallback (12.3) where Tricky gives surface 10.
- Tricky's two board-effect steps (0x12c7e0, 0x12ccc8) are spray emitters (rand 0x23d4a8, emit 0x12c190): off in
  contact type 2 and when the surface row's +88 is below 0.02; no trail code was found. Whether Tricky's word 1 on
  an object means snow, and what Tricky shows on these objects, needs the rows ((G2->1840)->36 + 100 x surface, +88)
  read in the reference PCSX2, or a PS2 view of the grate: not changed (TODO.md (private notes)).

### 47.5 Changed files and gates

- Fork: the lights landed first (fork 65f0c940: importer 46, scripts.py `countdown`; ir.py 1.49, validate.py
  `functions`, compile.py 60: name_hash, the global script). The Rollers follow as one commit: importer 47 (the
  `roller` opt-in, rules `response_before_hit_script` and `roller_solid_to_rider` false), ir.py 1.51, compile.py 62
  (behaviour v25, BEH_RULE_ROLLER_PASSES), pc/tracks/race.cpp (kRuleRollerPasses: hook object_hit), and
  tools/online/track_check.sh --autopilot (the client's rider by the input bot; its pad script then has no changes,
  as a scripted pad replaces the device pad).
- Packs: every Tricky world changes (the rules word, version 25); the seven with start lights gain the global
  script; the Roller worlds gain their scripts. SSX (2000)'s worlds keep their version and rules (by the code: the
  bit and version 25 come only with the rule).
- Gates (the Rollers' commit on fork 3d28569f): elf_check byte-identical; Linux -O2 / -O0 and win32 link; override 0
  findings, fmt 0 SHORT, pun 91 283 55 0 1, offset 55 0, trap 0 / 0, ODR within the baselines; classic identical at
  -O0 and -O2; net_selftest; the Tricky selftest; all 11 courses convert; sync tests over Garibaldi's bags (8 ticks, a
  wrong input every 2nd rollback; dropped onto them and ridden into them): 0 failures. track_check (race, loopback,
  0 bad hashes): Megaplex, Elysium, Garibaldi and Snowdream pass, the last three with --autopilot (Snowdream's
  client finishes at race tick 14,842; its fixed ride, which the static bags used to stop and reset further down,
  now passes the rolling bags and circles in a flat dip beside the finish).

## 48. Megaplex's end grate rides as metal; Free Ride's sky on imported courses (round TRK, 2026-12-15)

The user's 0.8.1 play-test: fork issue #90 (Tokyo Megaplex's tube grate still lays the board trail; it must behave
like SSX 3's metal: no trail, no snow spray) and fork issue #91 (Pipedream has no sky).

### 48.1 The grating: cut-out objects with Tricky's default word ride as metal [verified: data; I: the rule]

- **Why it trailed.** No round had changed it: TS (44.2) and TK (47.4) left `Mdl_EndFan_Grating` on its data. Its 4
  SSF records (Megaplex 274, 275, 276, 281; instances 560-562 and 624) carry surface word 1 (StandardSnow), flags
  0xa1, bounce 1e30, grip 0.5, no animation, so Tricky's contact gives type 0 and rider surface 1, and the importer
  gave packed snow (SSX 3 trails on it). Its model draws one material (12: megaple.ssh shape 0044, a diamond grate,
  flags 0x35008: cut-out). The snow patches under the tube (257, 260, 267, 268) sit at the grate's height.
- **Tricky's trail [verified: 0x132648, jump table 0x369a60; thunk 0x135158].** The board step called the spray in
  44.2 is the trail: a ring of 64-byte ribbon segments laid while rider +1060 is 2, 5 or 6 and the contact type is
  not 2 or 3, its step by the rider surface: 1, 2, 8, 15, 16 -> 0.02856; 3, 4 -> 0.01666; 5 -> 0.1998; every other
  surface none. So by Tricky's literal data the grate trails too: word 1 on an object is the editor's default
  (Merqury's glass ramps and pointed metal fences carry it as well), not a statement that it is snow.
- **The rule (importer 48, world_objects.py `GRATING_WORD`).** A ridden object whose drawn materials are all cut-out
  (Tricky's alpha-tested list: an open mesh) and whose record names word 1 rides as metal (IR 10). The source for
  metal is SSX (2000)'s Megaplex, the same lap tube: its `endfangrating_` rides surface 13 (METAL, OG.md 23.2), where
  its other tube parts say otherwise (dynrampfan 5, pinballcover 10, endtubefakeramp 1, endtubewall 9). On the disc
  the rule matches Megaplex's 4 grate records and nothing else: the only other cut-out ridden object is Snowdream's
  Bridge_Wood (word 5, unchanged). The IR diff of all 11 worlds: those 4 records, surface 0 -> 10; Megaplex's ride
  stats `record 62, grating 4, fallback 17`.
- **Left as they are (reported only):** the translucent ridden objects with word 1 (Megaplex's 2 Pinball_DividerWall;
  Merqury's Glass_Ramp, Glass_RampSolid, Fence_PointyMetal, FenceMerquerSecB, Dome_Breaking0) and Megaplex's other
  metal-looking word-1 objects (Ramp_A, Ramp_BEntrance, Ramp_Fan, the pinball parts): solid surfaces, no open mesh, so
  not gratings by this rule; the moving ones already lose their board effects (44.2). TODO.md (private notes) keeps them.
- **Packs:** the converter's version changes (its sources' hash), so every player's game and the box convert both
  packs again; only TRK_MEGAPLE's content hash changes (the other 10 Tricky courses and the 9 SSX (2000) ones are
  byte-identical), so Megaplex's boards see a new course hash.

### 48.2 Free Ride on an imported course drew no sky [verified: runs]

- **What a play test showed.** Pipedream's sky is its sky model (178: a band of windows from -20 to +20 degrees, a band of
  light strips below it, a black cap) over the clear colour, black (0, 0, 0: Tricky's world table, 15). Without the
  model the arena's whole sky is black; on a course whose clear colour is near its sky the loss is harder to see.
- **Not SUN, not RG.** The race and Slopestyle worlds draw the sky's 15 parts at main as at release 0.7.2 (Linux race
  frames at the same ticks: identical but for the sun), on D3D11 at native and uncapped frame rates alike (the render
  thread's pictures carry the band). The model's UVs lie within 0 to 1, so RG's clamp cannot erase it.
- **The cause: round MW's per-rider sky (fork 0b071d82, 2026-12-09; every release since v0.4.1).** In a free ride
  (PcNetFreeRideOn) `PcHook_sky_swap` swallows the game's sky swap and `PcHook_sky_view` points the sky box at the
  sky of the location the shown rider is in; it accepted locations 0-21 only, so on location 22 (every Track Packs
  course) the sky box was never pointed at the course's sky section: 0 sky parts drawn, in 0.7.2 as now. Every
  imported course's Free Ride world lost its sky this way; Pipedream shows it most.
- **The fix (pc/net/freeride.cpp, presentation only).** `PcHook_sky_view` takes location 22 too (the location map's
  last row: the imported course's world and its sky section). The log's `[freeroam] the sky shown: rider 0's,
  location 22's (world section 1, was -1)`; the simulation never reads the sky box (MW), so online hashes and the
  converter are unchanged.
- **Checked on the 20 pack courses** (Linux -O2; the course's thumbnail eye looking along its camera's yaw, pitched up
  15 degrees, fov 75, held): the Free Ride world before the fix shows no sky (no `sky shown` line) and only the clear
  colour; after it, every course logs its sky and draws what its race world draws at the same camera (Pipedream's
  windows, Garibaldi's, Elysium's, Mesa's and Alaska's mountains, Merqury's city; SSX (2000)'s Aloha, Elysium, Mesa
  and Untracked bands; the indoor and night courses differ little). Untracked of SSX (2000) has only a Free Ride
  world, so its sky was missing everywhere (TODO.md (private notes)'s black-sky item: that part). The race worlds' frame 900
  (autopilot) at release 0.7.2 (its build, its converter) and at main with the fix: identical on all 20.

### 48.3 Changed files and gates

- Fork: tools/tracks/importers/tricky/world_objects.py and importer.py (importer 48: the grating rule);
  pc/net/freeride.cpp (`PcHook_sky_view`: location 22).
- Packs: the converter's version changes (both packs convert again); only TRK_MEGAPLE's content hash changes.
- Gates: elf_check byte-identical; fmt 0 SHORT, override 0 findings, pun 91 283 55 0 1, trap 0 / 0, ODR within the
  baselines; the determinism audit OK on both binaries at -O0 and -O2; Linux and win32 link at -O0 and -O2; the
  converter selftest 9 of 9, the Tricky and SSX (2000) importer selftests; all 11 Tricky courses convert. Megaplex
  (its ride changes): the sync test (Linux -O2, K = 8, `SSX3_SYNCTEST_WRONG=2`, the autopilot race to its end at
  race tick 18,825, across the grate on its last lap) 0 failures over 18,411 rollbacks; track_check (race,
  loopback) PASS, 865 hashes checked, 0 bad. Not run: classic and net_selftest (no game code the simulation reads
  changed). The sky's fix on D3D11 too: Pipedream's Free Ride panorama draws its windows.
- Frames (D3D11, the autopilot race's lap across the grate): before, the trail's white ribbon over the grate; after,
  none. Kept on the developer's PC (rule 1).

## 49. The start gates: the mode events' record 25 switches a rail, not an instance (round AK, 2026-12-17)

### 49.1 What a play test showed; the cause [verified: SLUS_203.26, the disc's 11 worlds]

- **What a play test showed.** On Alaska the riders of lanes 0-2 stand on a bare metal grate, with no gate as in Tricky.
- **Alaska's two gates.** Lanes 0-2 hang from a helicopter: `HangingStartGate_1000` (instance 59, model 24: the frame
  and its grate floor), `Machine_HeliAanim_1001` (64), two `Cylindar_Trigger` (65, 66: hit volumes whose chains fire
  the fireworks), `StartGate_1000` (67, model 56: four posts, the yellow bars and glass; drawn, no collision) and
  `InvisiblePlane_1001` (68: a solid floor, never drawn). Lanes 3-5: the same set (227, 230-233, 244), shown in
  every mode. The importer hid 64-68 in Race and Free Ride: RaceMode and FreerideMode list those numbers in type-25
  records, which 9.4 read as "hides an instance".
- **Tricky's code.** The effect dispatcher 0x13bfe0 (jump table 0x36b630, 27 cases): case 7 (0x13c2e4) applies an
  effect to an instance found through 0x254a28 (the PBD's table 2, 256-byte records: the instances); case 25
  (0x13c528) calls 0x149030 (record +8: an index, +12: a value), which adds the pair to a 128-entry list in a
  552-byte manager allocated with the tag "RailMan" (0x36c508; global 0x32d4b0, vtable 0x36c510; its destructor
  0x148f70 copies the flag words' high half back to the low half). 0x148ed8 sets or clears bit 0 of word +24 of the
  record 0x2609b0 (0x346488, index) returns through 0x254b20: the PBD's table 7 (count at header +32, offset at +92),
  40-byte records: the splines (the rails).
- **On the disc.** Every world's type-25 indices are below its spline count (Alaska 7-81 of 84, Garibaldi and
  Merqury up to 168 of 169); no world has more than 128; the mode events' values are 0 (a rail off). The only
  type 25 in an effect chain is Mesa's effect 221 (value 1: splines 88 and 87 on, 3.56 s after its hit).
- **So** the importer hid in Race and Free Ride whichever instances share a number with a rail the mode turns off:
  on 7 courses (Alaska, Aloha, Elysium, Garibaldi, Merqury, Mesa, Snowdream); Megaplex, Pipedream, Trick Tutorial
  and Untracked have no type 25 in their mode events. 9.4's "type 25 hides an instance" is wrong. This also answers
  47.3: Garibaldi's stands (`Crowdstand_Su`, `Crowdstand_S`, the crowds) and the left sign's
  `DirectionalSignStand_1006` (126) are type-25 numbers: Tricky's Race shows them, as the reference PCSX2 reference did.

### 49.2 What Tricky's start does

- The lanes 0-2 gate shows the hanging frame and grate floor, the posts with their yellow bars, and the helicopter
  above. No node animates either gate (no AnimObject / MeshAnim chain on 59, 67, 227 or 244; HideStartGate runs only
  from NoCountDown), and the bars take no hits (record flags: drawn only): at GO the riders pass through the bars;
  nothing opens. The lanes 3-5 gate was already shown and does the same.
- The frames (Linux, a 6-rider race and a 2-rider race on Alaska, rider 0 at lanes 0-2; kept on the developer's PC,
  rule 1): before, the grate alone; after, the bars in front of the riders and the helicopter overhead; at GO the
  riders ride through the bars.

### 49.3 What changed (importer 49), and what is held for the user

*Resolved (round AK2, importer 50, section 50): the user had the held objects shown and the rails given Tricky's
modes, the boards kept; Mesa's effect 221 switches its rails with SSX 3's own `Rail`.*

- **ssf.mode_lists**: per mode, the instances (type 7), the splines switched off and on (type 25), the rest;
  `mode_hidden` is its instances. `check`: the mode events hold only 7, 25 and 21, and every 25 names a spline.
- **Shown now** (drawn only, nothing a rider can touch): Alaska's gate bars (67), helicopter (64), Prepbench,
  StageArea_Start, Staging_flags and Staging_support; Aloha's event flags (7) and crowd banners (2); Elysium's long
  flags (2) and crowds (4); Garibaldi's crowds (6), Prepbench, Radiotower and a firework cylinder; Merqury's start roof
  (`RoofTopStart`, 3), `StartGate_CoverNocollison`, staging, crowd scaffolds and seats, crowds (26 in all);
  Mesa's crowd 87 (hidden in every mode before, so not in the IR at all); Snowdream's 2D trees (20), support wires
  (5) and a crowd.
- **Held** (`world_objects.HOLD_SPLINE_MISREAD`): the instances the old reading hid that a rider can touch (solid,
  taking hits, or with collision) stay hidden in Race and Free Ride: showing them changes the races. Alaska 35
  (crowds `2x8_people` and `AlaskaCrowd_*` with their hit flag, billboards, rocks, `MediaPenthouse`, the cylinder
  triggers 65 / 66 and `InvisiblePlane_1001` under the lanes 0-2 gate), Aloha 25, Elysium 58, Garibaldi 56 (47.3's
  stands, crash bags, path markers, billboards, trees, the sign stand 126), Merqury 48 (`Fnc_MerquerSecA` fences,
  trees), Mesa 45 (trees, speakers, stands), Snowdream 66 (trees, chain-link fences, pylons, flood lights). The rails
  keep the modes the old reading's boxes gave them; by Tricky's own type-25 lists they differ on Elysium (rails 21,
  228, 234, 235), Merqury (154), Mesa (87, 88) and Snowdream (223, 268-272). **For the user:** showing the held
  objects and giving the rails Tricky's modes is a simulation change (the races differ: new boards, or a decision on
  the records).
- **scripts**: Tricky's 25 in a chain (Mesa's effect 221) stays a timed later step (`RailSwitch`: the owner's
  Debounce, as emitted before) whose expire chain is never emitted (SSX 3's scripts cannot switch a rail; before,
  it read as a HideInstance of instances 88 and 87, never emitted either: its target was not in the IR).
- **The IR**: Alaska, Aloha, Elysium, Garibaldi, Merqury and Snowdream: instances.bin (the modes), provenance and the
  manifest; Mesa also colors.bin, crowds.json and scripts.json (instance 87 now in the IR: the instances after it
  shift by one); the other 4 worlds byte-identical. The packs: those 7 courses' _F and _R worlds change (Mesa's _S
  too); the 4 other Tricky courses and SSX (2000)'s 9 are byte-identical (SSX (2000)'s importer reads its own mode
  bit, OG.md 21.1).

### 49.4 The boards (LEADERBOARDS.md 14.5)

- The content hashes of the 7 courses change, which would have made new, empty boards and put the old ones on
  `current` false. The user: the fix does not change the tracks, so the records stay. The converter's `BOARDS_KEPT`
  lists each of the 7 new conversions with the 0.9.1 conversion's hash; the manifest's `board` carries it, and the
  hub names the boards by it (Alaska stays `race-tricky-4998085f849b` and `slopestyle-tricky-4998085f849b`).
- Online: a member with the old conversion still "needs an update" and the lobby's same-conversion rule is
  unchanged (the descriptor's track line holds the content hash): the two conversions draw differently and their
  worlds' bytes differ, and the race's snapshots and desync recovery assume one world, so they never race together.

### 49.5 Changed files and gates

- Fork: tools/tracks/importers/tricky/ssf.py, world_objects.py, scripts.py, importer.py (49), selftest.py;
  tools/tracks/convert_pack.py (`BOARDS_KEPT`, the manifest's `board`), tools/tracks/selftest.py (9, 9b);
  tools/online/hub_stub.py (the kept boards; the packs self-test's `keep:` checks). No game code changes.
- Gates: compare_runs (Linux -O2, 6 riders, autopilot) 0.9.1's pack against this round's: identical to race tick 6000
  on all 7 courses (6,185 ticks, 64 field groups), and Mesa's Slopestyle world (1 AI) to race tick 200 (its
  autopilot run ends at 226); importer `check` 0 failures on the 11 worlds; the converter
  selftest 11 of 11, the Tricky selftest (the mode records) and the SSX (2000) selftest; all 11 Tricky and 9 SSX
  (2000) courses convert (SSX (2000)'s hashes unchanged); the hub's `--self-test` (packs: OK; without the kept
  boards its 3 `keep:` checks fail); the hub on the real manifests: the same 29 pack board ids before and after, all
  current; the sync test on the new Alaska (Linux -O2, K = 8, `SSX3_SYNCTEST_WRONG=2`, 6 riders, autopilot, to race
  tick 2,400) 0 failures over 2,571 rollbacks. Not run: elf_check, the C++ gates, classic, net_selftest, track_check
  (no game code changed; the races are unchanged).
- Frames (kept on the developer's PC, rule 1): Alaska's 6-rider and 2-rider starts before and after on Linux, the
  6-rider start on D3D11 (Windows, after the fail-closed check that the user's game was not running): the bars in
  front of lanes 0-2 after, riders through them at GO. The other 6 courses' starts (Linux): Merqury's start roof,
  Garibaldi's and Elysium's crowds behind the gate, Mesa's and Snowdream's smaller changes; Aloha's flags are not in
  the start's view.

## 50. The held objects shown, the rails in Tricky's modes (round AK2, 2026-12-17)

The user (2026-12-17): show what 49.3 held and give the rails Tricky's own modes; the 7 courses keep their boards
though the ride changes (the records are casual; LEADERBOARDS.md 14.5); Tricky rails stay handplant-able (importer
30, FREESTYLE.md 11.6).

### 50.1 The rules (importer 50)

- **Instances** take their modes from Tricky's data alone: the mode events' type 7 (hide an instance) and the LTG's
  gem tail (section 19). `HOLD_SPLINE_MISREAD`, 49.3's box test and the rail-name fallback (`SHOWOFF_RAIL`) are gone.
  Of 49.3's 333 held instances, 310 are now in every mode; 23 stay Showoff only by Tricky's own data (type 7: Aloha 2,
  Elysium 14; the gem tail: Elysium 1, Garibaldi 1, Merqury 2, Snowdream 3). 5 instances the old reading hid in every
  mode join the IR: Elysium's 3 `Rail_Metal` and a `RailSupport` (Showoff only: type 7 hides them in Race and Free
  Ride) and Mesa's `MetalStage` (every mode).
- **Rails** (`world_objects.rail_modes`): modes 7, less each mode whose type 25 switches the rail off, plus each mode
  whose type 25 switches it on. A rail off in every mode that an effect chain switches on (`ssf.chain_rails`) is in
  every mode's world and starts off; off in every mode and never switched on: inactive (as before); off in some modes
  only and switched on by a chain: refused (none on the disc). `check` claims the type-25 records of the effect chains
  name splines and fit that rule.
- **Mesa's effect 221** (`Mdl_Trigger_Fireworks_5001`, Tricky instance 2168; the flash pots, two evergreens fall,
  `MakeDebounce` 3.56 s, then splines 88 and 87 on): SSX 3 has the world-script function itself: `Rail(SplineId, Cmd)`
  (gLunoCFunctions[35], RailFunc, src/seg/seg_1FBE38.cpp) calls cRailManNode_addRail (src/object/multiparticle.cpp):
  SSX 3's RailMan keeps the switched-off rails (128 slots) and takes their segments out of the rail space; Cmd 1 puts
  them back; off on an off rail and on on an on rail do nothing. The node is a cSortObjNode on the game heap (the
  rollback set). scripts.py emits Tricky's chain record 25 as `Rail` with `{"rail": k}` (IR 1.42; 49.3's never-emitted
  `RailSwitch` step is gone). The start: Tricky's mode event switches 87 and 88 off when the mode starts; the importer
  (`rail_start`) adds a script `Rail Cmd 0` on both and a countdown behaviour (IR 1.48: one step, `left` 180, so it
  runs on every countdown tick) on the trigger, the instance whose chain switches them on (in every mode).
- **Compiler 67** (COMPILER.md 62): a call of a function with no `InstId` field (`Rail`) is emitted once, on the
  bound instance (compiler 66 aimed it at the owner's drawn handle, and Mesa's trigger is not drawn: dropped).
  Only Mesa's worlds change by it (the 7 new IRs compiled by 66 and 67: the other 6 byte-identical).
- **Verified at run time** (a scratch build logging cRailManNode_addRail, not delivered; Mesa's Race, Linux -O2, 6
  riders, autopilot): Rail off on both on each of the 180 countdown ticks, on at race tick ~9,950 (3.56 s after an AI
  rider hit the trigger, the flash pots fired), and nothing switches them off again during the race. The results'
  replay runs the countdown again (the rails off again on its own RailMan, as the race was).
- **Free Ride** has no countdown (FREERIDE.md): there 87 and 88 are on from the start (Tricky: off until the
  trigger). TODO.

### 50.2 What a rider now meets in Race and Free Ride

In Slopestyle (the `_S` worlds) only Elysium's 4 new Showoff-only rail pieces, Mesa's `MetalStage` and its rails'
start (off until the trigger), and Snowdream's rail 223 (gone) change.

- **Alaska** (35): solid crowds (`AlaskaCrowd_Standing` x4, `_StandingStack` x5), billboards x4, rocks x4,
  `MediaPenthouse`, `Speakers_OnPole`, `InvisiblePlane_1001` under the lanes 0-2 gate; hit-taking `2x8_people` x13 and
  the two `Cylindar_Trigger` (the fireworks).
- **Aloha** (23): crowds x8 (solid), `Barrier_RibSupport` x2, a billboard, a sign stand, `FanBase`, flag poles x2,
  pylons x5, `TunnelGlass2005`, gap warning signs x2.
- **Elysium** (43, plus the 4 Showoff-only ones): crowd stands and covers x7 with 3 hit-taking `_Reset` twins, flag
  poles x2, the jumbotron (2 parts), a pylon, a boulder, a speaker structure, trees x23, a jump warning sign, a sign
  stand, `Trigger_landingtrigger3` (hit-taking).
- **Garibaldi** (55): 47.3's start stands (`Crowdstand_S` x4, `_S_Reset` x5, `_Su` x2, `_Sut`, `_C_Reset`, the
  verandas x7) and the left sign's `DirectionalSignStand_1006`; crash bags x4, path markers x2, billboards x8,
  `MediaTower_Tall`, `Radiotower_PhantomBox`, rocks x3, speakers x2, trees x13.
- **Merqury** (46): `Fnc_MerquerSecA` fences x25, big trees x16 (trunks and branches), a building corner, a sign
  stand and sign, `LightStructure_BigYellowX`, a speaker pole.
- **Mesa** (46): crowd stands x7, `MetalStage`, `SpeakerBox_Large` x9, evergreens x21, `Treeback` x7; the fallen-tree
  rails 87 and 88 now start off and come on after the fireworks trigger (50.1).
- **Snowdream** (63): chain-link fences x15, trees x19 trunks (solid) with their branches x17 (hit-taking), pylons x3,
  flood lights (2 parts x2), flag poles x2, a firework cylinder, a crowd stand, a speaker pole.

### 50.3 The rails (grind rails per mode world, 0.9.2 -> importer 50)

| Course | Free Ride | Race | Slopestyle | Changed |
|---|---|---|---|---|
| Elysium | 226 -> 227 | 227 -> 227 | 289 | 21: Showoff -> every mode; 228: Race + Showoff -> Showoff |
| Merqury | 90 -> 91 | 90 -> 91 | 166 | 154 (`Spline_RailMetalShowOff_5000`): Showoff -> every mode |
| Snowdream | 192 -> 198 | 192 -> 198 | 290 -> 289 | 268-272, 277: Showoff -> every mode; 223: every mode -> Free Ride + Race |
| Mesa | 55 | 55 | 100 | 87, 88: every mode, start off (50.1) |

The other 7 courses' rails are unchanged. Every changed rail is metal and takes handplants (importer 30's
`HANDPLANT_SURFACES`, untouched); the only grind rails without handplants are still Mesa's 87 and 88 (snow_packed, as
importer 30 left them). A scripted handplant on a newly-on rail was not practical: the autopilot rides the race lines
and never handplants (FREESTYLE.md 11.6 saw none either); the flags were checked in the IR instead.

### 50.4 The rides (Linux -O2, offline, AI 6-rider Races with the autopilot, the tick log every 10)

0.9.2's pack (importer 49) against importer 50's, the same descriptor and seed; rider 0 the autopilot.

| Course | Race | Rider 0's time (0.9.2 -> 50) |
|---|---|---|
| Alaska | differs from race tick 0 (the start, below) | 18,559 -> 18,971 |
| Aloha, Garibaldi, Mesa, Snowdream | identical: all 6 riders at every 10th tick to the race's end (the shown objects are off their lines; Mesa's rails come on at race tick ~9,950 where no rider passes) | 9,501; 14,268; 12,193; 9,655 |
| Elysium | differs from race tick ~500 by 1-2 cm (riders 14-16 m from `Pylon_1002`), then the race goes its own way | 19,457 -> 20,661 |
| Merqury | differs from race tick 350 by millimetres (rider 1 on a rail 2 m from a new `Fnc_MerquerSecA` fence) | 17,312 -> 17,389 |

- **No rider stuck or through an object:** no stall (3 s under 2 m/s, not static) before a rider's finish on any of
  the 7, except Mesa's rider 5 at race tick 7,030, identical in 0.9.2's ride (12 m from a tree). Wipeouts that start
  within 15 m of a changed solid object: Merqury 2 and Elysium 1, the same ones in 0.9.2's rides (rider 1 falls off
  a rail by the fences at race tick 450 and is riding again 2 s later). The motion states within 15 m of the
  changed objects (ana.py over the tick log; on the 4 identical courses the same counts as 0.9.2's) are mostly
  ground and air, with rail slides by Merqury's fences.
- **Alaska's start:** before, the lanes 0-2 riders (0-2) stood 3-4 cm above the gate's grate floor (z 7,786-7,787)
  and dropped at GO; now they stand on `InvisiblePlane_1001` (z 7,783, as lanes 3-5 stand on theirs at 7,784) and
  slide off its edge about 10 ticks after GO, the same profile as lanes 3-5 (rider 1 at race tick 20: z 7,763, 632
  cm/s; rider 3 at 30: 7,759, 644 cm/s). The two `Cylindar_Trigger`s now fire their fireworks at the start (3 emitter
  fires, as the lanes 3-5 pair's 3). Frames: the start looks as before (the plane is never drawn); riders ride
  through the bars at GO.
- **Garibaldi's start** (frames, rider 0's camera and three held cameras from above the gate): the seat rows and
  verandas that floated stand on their stands now; the media tower, billboards and radio tower show; the riders' GO
  is identical.
- **Slopestyle:** the offline descriptor's Slopestyle ends when the autopilot lets go of its pad at race tick 405 on
  every course, 0.9.2's packs too (AK saw it on Mesa): not this round's. The Jam over the loopback (below) rides
  Mesa's, Elysium's and Snowdream's `_S` worlds to the finish instead.
- **Online:** the sync test (Linux -O2, K = 8, `SSX3_SYNCTEST_WRONG=2`, 6 riders, the autopilot) on Mesa to race
  tick 10,300 (past the trigger and the rails' Rail on): 0 failures over 10,471 rollbacks; on Alaska to 2,400: 0 over
  2,571. tools/online/track_check.sh `--autopilot` (server + one client, plain UDP, lat 40 / jitter 10): Mesa's Race
  PASS (655 hashes, 0 bad; all 6 across; the trigger fired on both), Mesa's Jam PASS (2 heats, ended complete, 937
  hashes, 0 bad), Snowdream's Jam PASS (rider 0 finished heat 2, 81,331 points; 970 hashes, 0 bad), Elysium's
  Jam PASS (1,288 hashes, 0 bad; the autopilot's run is out of time after checkpoint 2: a 1-heat Jam rides
  identically on 0.9.2's pack and this one, every 10th tick, so its line, not this round). Different conversions never race together: the descriptor's track line
  holds the content hash, unchanged rule (49.4).

### 50.5 The boards (LEADERBOARDS.md 14.5)

BOARDS_KEPT gains a second line per course, importer 50's conversion -> the same 0.9.1 board ("the user, 2026-12-17:
kept though the ride changes"); AK's lines stay. The hub on the real manifests (0.9.2's packs against these): the same
29 pack board ids, all `current`, no second board; `--self-test` exit 0.

### 50.6 Changed files and gates

- Fork: tools/tracks/importers/tricky/ssf.py, world_objects.py, scripts.py, importer.py (50), selftest.py;
  tools/tracks/compile.py (67); tools/tracks/convert_pack.py (`BOARDS_KEPT`). No game code changes.
- Gates: the Tricky selftest (rail_modes, chain_rails); the converter selftest 11 of 11; validate.py on the 11 new
  IRs; importer `check` 0 failures on the 11 worlds (the new claim: 2 chain switches, 2 rails start off on Mesa, 0
  elsewhere); all 11 Tricky courses convert (Megaplex, Pipedream, Trick Tutorial and Untracked byte-identical to
  0.9.2's) and SSX (2000)'s 9 byte-identical; check_pack ok; compiler 66 against 67 on the new IRs (only Mesa
  differs); net_selftest PASSED; the rides, sync tests and loopbacks above. Not run: elf_check, the C++ gates, the
  classic race (no game code changed).

## 51. The fans' effects: the emitters of objects the IR leaves out, the ambient voices' level (round PF1, 2026-12-21)

The user (2026-12-21, for 0.9.10): Alaska's fan ramp has no fog; Megaplex's fan grates beside the green pipe, on both
sides of the underground pipe, have neither their air gusts nor their sound; the mega tube's fan sound is not heard
after the tube shoots the rider through (the user: the mini fans' sound). The boards carry over (memory: pack fixes
keep boards), so the simulation must not change.

### 51.1 What Tricky has there [verified: ALASKA / MEGAPLE .SSF, .ADL, .PBD; 0x22b370]

- **Alaska's fan ramp.** `Mdl_WindDebrisEmitter_5000` (PBD instance 787, at (244010, 129980, -244831): undrawn, left
  out of the IR) has a slot-0 start chain (effect 112) of two endless emitters, both additive: 1000 small streaks
  (6 blur) and 500 clouds 4 m wide (image 2, white, alpha 0.1 to 0), both blown along +x at about 64 m/s and lifted
  (force (5300, 0, 10000)), up the ramp the fans blow the riders up: the fog. `Mdl_ForceWind_5003` (791, a force
  volume, left out) carries an ambient sphere: id 107 (the swap bank Tunnel1.bnk, a loop), radius 186.5 m, centred
  at (249095, 129980, -236321) (the volume's position plus the record's offset), class 0.
- **Megaplex's twin air shaft.** `Mdl_twinAirShaft_BOOST_5` (1013, at (-21303, 17366, -13533)) and `_0` (1212, at
  (-21954, 24656, -13488)) are the ZBoost volumes of the two green shafts beside the underground pipe (23.5), each
  over a round fan grate; as forces they are not instances, so the IR leaves them out. Each has a slot-0 endless
  emitter (effect 376: 150 streaks of 10 cm, 10 blur, 0.3 s, from 10 m under the grate straight up at 100 m/s,
  white, alpha 0.15) and an ambient ellipsoid of id 151 (course patch 9, the mini fans' loop), class 2, radii
  15.5 x 20 x 91 m and 15.5 x 9.25 x 83.25 m (the long one up the shaft).
- **The mega tube.** `Mdl_FanGrating_Top_1005` (619, in the IR) has an ambient sphere of id 151 (patch 9, the 13
  `Mdl_Exaust_Fan` mini fans' sound, as the user said), radius 101.75 m, at (278, -7127, 4838) above the tube's exit.
  It has been imported since R2D and its voice starts as the tube's snap brings the camera in (the log: gain 0.49),
  but it was silent (51.2).
- 0x22b370 tests no object flag: an emitter plays whatever its object is (drawn, hidden or a volume). A start chain
  of an undrawn object fires as any other (section 24's Pipedream show and SSX (2000)'s undrawn objects already fire
  at their PBD matrices: IR 1.38's `world` rows).

### 51.2 The ambient voice's level [verified: 0x22bf60, 0x22c3ac, 0x22c498..0x22c4f0]

- 0x22b370 calls 0x22d260 with t1 = 1 for a sphere and an ellipsoid: the slot's +20 = 1 (a positional slot). For
  such a slot 0x22bf60 sets, on the play options before the play (0x20c948): +120[inst] = 1 (0x22c4e0: the external
  volume), +40[inst] = the slot's position (0x22c4ec) and +124[inst] = 0 (0x22c4f0: no close at the end). The volume
  is the gain x 127 (0x22c3ac); the monitor does not fade it with the distance, the position only pans. 22.8's
  "default radii" missed this.
- The port's PlayIn kept SSX 3's default, mExternalVol 0, so cBankMonitorInstance::Update3D faded the voice over 30 m
  (Dist2Vol(mBaseVol, distance, 30 m)): an emitter was heard only where the camera came within 30 m of its centre,
  whatever its own radius. The tube top's sphere is 102 m wide around a point the camera never comes that close to:
  never heard.
- sounds.cpp now starts every ambient voice with mExternalVol 1 and mCloseOnEnd 0 (Update -> PlayIn), as its crowd
  objects already did (R2I). The tube top's voice on the SPU2 (Megaplex Race, Linux, SSX3_AUDIO_LOG, its key-on just
  after the snap): vol 0/0 before, 27/30 after. Every Tricky course's ambient loops (Megaplex 139, Garibaldi 56,
  Merqury 102, ...) now play at Tricky's level, the falloff's gain x 127 x the SFX volume, where 0.9.9 faded them out
  past 30 m: louder than before away from an emitter's centre.

### 51.3 The port (importer 51, IR 1.55, compiler 68)

- **sounds.py:** an ambient emitter of an object the IR leaves out is imported with `at` (the object's PBD position)
  in place of `instance` (IR 1.55, IR.md 62). The compiler writes it with handle 0xFFFFFFFF and its world position
  (at + offset) as the offset, in every mode's world (COMPILER.md 63); sounds.cpp places such an emitter there (no
  instance to follow: all of them are static volumes). R2D's "N ambient emitters on an instance the IR leaves out"
  line is gone.
- **particles.py:** a left-out object's start chain (slot 0) fires its emitters as `world` rows at the object's PBD
  matrix (IR 1.38's rows: fired once at the first presented tick, pc/tracks/particles.cpp `worldLit`), unless a mode
  event hides the object (none of these) or the emitter is applied to an IR instance (counted as before). The hit
  chains of left-out objects stay unsupported (51.6).
- **What changes** (importer 50 against 51 on the 11 worlds): Alaska (2 world rows, 1 placed emitter: the fog and
  the wind; Tunnel1.bnk joins its banks), Megaplex (2 + 2: the air shafts), Mesa (1 placed emitter:
  `Mdl_Waterfall_Event_7002`'s id 89, RiverSmall.bnk, a 83 m sphere), Untracked (3 world rows: the helicopters'
  `Mdl_Emitter_HeliSpray` at the start and at the end). Only particles.json, sounds.json and (Alaska) sounds_banks.bin
  change; the other 7 IRs are byte-identical. The compiled worlds' simulation is the same: compile.py's sim id hashes
  the manifest's unsupported list, whose "left out" lines went; with 0.9.9's list put back, the sim ids of the 3 mode
  worlds of all 4 courses are identical, and so are the behaviour members.

### 51.4 Checks

- **The simulation:** compare_runs (Linux -O0, offline, 6 riders with the autopilot; Untracked: Slopestyle, 1 AI),
  fork main's exe and pack against this round's: identical on all 64 field groups at every tick of the race and of
  the results' replay that follows it, as far as both runs went (Alaska 31,610 ticks, the race to 19,558 and its
  replay; Megaplex 29,271, to 18,587; Mesa 22,194, to 12,780; Untracked 19,768); the tick logs identical. A saved
  replay: a Megaplex Race's input log, kept by fork main's race server on 0.9.9's conversion (a track_check
  loopback, the autopilot), plays in this round's viewer on the new conversion (its `board` the log's hash): 750
  state hashes and 750 motion hashes compared, 0 differ (MATCH).
- **Frames** (Linux, kept on the developer's PC, rule 1): Alaska's ramp from the rider's camera at race tick ~17,300
  (the clouds over the fan ramp after, none before); Megaplex's shafts from a held camera inside each shaft (the
  streaks rising over the grate after) and from the rider's camera at race tick ~2,800; the tube top's spot has
  nothing to draw.
- **The sound log** (SSX3_TRACK_SOUND_LOG): the placed emitters' voices start at their positions (Alaska's wind at
  (249095, 129980, -236321) as the camera enters the ramp's 186 m sphere; Megaplex's `_0` shaft at (-21954, 24656,
  -13488)); the tube top's as before, now audible (51.2).
- **Gates:** the Tricky and SSX (2000) selftests, the converter selftest (14 of 14); validate on the 11 new IRs;
  importer `check` 0 failures on the 11 worlds; the final conversion (converter 17a5fda7) has the tested hashes and
  `check ok`; SSX (2000)'s 9 hashes unchanged; the sync test (Linux -O0, K = 8, WRONG = 2, 6 riders, the autopilot) on
  Alaska to race tick 17,700 (past the fan ramp) 0 failures over 17,871 rollbacks and on Megaplex to 3,400 (past the
  shafts) 0 over 3,571; the track_check loopback on Megaplex's Race (the autopilot) PASS, 750 hashes 0 bad over 1,326
  rollbacks; the classic race identical at -O0 and -O2; net_selftest PASSED; elf_check byte-identical (the plain
  build's checksum and the hybrid build; a private WINEPREFIX: the shared one's wineserver dropped a compile twice
  while other rounds built); the determinism audit (both targets, -O0 and -O2), trap, ODR, fmt, override, pun, abi and
  offset at their baselines; the win32 and Linux builds link.

### 51.5 The boards (LEADERBOARDS.md 14.5)

BOARDS_KEPT gains a line for each of the 4 courses, importer 51's conversion -> the board its 0.9.9 conversion keeps
(Alaska's and Mesa's 0.9.1 boards, as AK and AK2; Megaplex's and Untracked's own 0.9.9 hashes): the ride is
unchanged (51.4). The hub on the real manifests (0.9.9's packs against these): the same 29 pack board ids, all
`current`, no second board. A saved replay keeps playing in the game's viewer when the log's hash is the board's
own (Megaplex, Untracked); Alaska's and Mesa's replays saved on 0.9.2-0.9.9 (on AK2's conversions, which themselves
kept 0.9.1's boards) do not: the viewer maps only the board's own hash (REPLAYS.md 3.1, PcNetTrackBoardKept).
*(Round RH1, REPLAYS.md 18: fixed. REPLAYS_KEPT gives each of the 4 conversions its 0.9.9 conversion's hash (the
manifest's `replays`, this section's proof); the viewer, the Replays tab and the race server's re-run take it, and
the board opens no replay. 0.9.9's real replays of Alaska, Mesa and Megaplex play MATCH on importer 51's
conversions; Untracked's Slopestyle replays meet round GS1's start, a build change: REPLAYS.md 18.)*

### 51.6 Not done

- Alaska's `Mdl_ForceWind_5000` hit chain (effect 102: a Boost node and three applies) fires red fireworks on
  `Mdl_FireworkCylindar_Red_5003` / `_5004` / `_5005` at the ramp's top when a rider takes the wind: a left-out
  object's hit chain, like the hit-only triggers' fireworks of Mesa, Snowdream and Merqury (section 24). Not ported:
  the rule of a force's hit re-firing is unread.
- Id 102, the rider's chant (31.4); Alaska's 3, Mesa's 2 and Megaplex's 1 emitter of it stay out.

### 51.7 Changed files

- Fork: tools/tracks/importers/tricky/importer.py (51), particles.py, sounds.py; tools/tracks/ir.py (1.55),
  validate.py; tools/tracks/sndmember.py, compile.py (68); tools/tracks/convert_pack.py (`BOARDS_KEPT`);
  pc/tracks/sounds.cpp (placed emitters; the ambient voices' external volume).

## 52. A reset that leads back to itself: Aloha Ice Jam's log (round DR1, 2026-12-22)

**What was seen.** The race server's input bot looped through resets near the top of Aloha Ice Jam (round BC1b), about 5
of 18 bots in the sweep of MODES_ONLINE.md 30.4; computers too (27.8: 131 resets of one).

**The cause is the course's reset, not the bot.** The AI paths cross a gap on a log there (at about x 21,600, y -2,500,
z 40,450). A rider who falls beside it is reset by SSX 3's rule, in place on its AI path: over the gap, 10 m above its
floor. The put-down finds the floor, a steep slope into the reset surface 4 m further down, and 0.7 s later the rider is
reset to the same place. 36 pads tried there (twelve directions with and without the tuck, jumps at five rates, boost):
none gets out. **So a player who falls there is trapped as well**, and holds the race for everyone.

SSX Tricky lands a reset ahead (27: the speed x 0.8 s along the path, past a take-off's span); that rule is held for
every course (30.5: slower on some).

**The fix (pc/tracks/aipath.cpp).** From a rider's third automatic reset in a row, each within 10 m and 10 s of the one
before, the reset lands ahead by Tricky's own placement, 8 m at the least, further with each more. Every other reset is
as before. On both packs' courses, for players, computers and the bot. The rows sit in the track's simulation page
(sim.h, a new part at its end, all 0 without the rule: the hashes of other races are unchanged).

- **Online** it rides on the descriptor (`reset_loops 1`, added by the race server beside a `track` line), so a log
  made before re-runs its resets. Offline it is always on.
- **Measured:** the 5 trapped bots of 18 all get out at the third reset (3-4 s) and finish (150-166 s, the others'
  times); the sync test over a loop: 0 failures of 14,421 rollbacks.
- Not looked for: other places a player can fall to that the bots of the sweep did not reach.
