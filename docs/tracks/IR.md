<!-- Published copy of the working note tracks/IR.md (privacy-scrubbed and regenerated): do not edit it here. -->

# The Track IR, schema 1 (rounds T1A, T2A)

*Round T1A, 2026-12-05: step T1 of PLAN.md v2 (§3.2, §9), the SSX 3 side. Schema 1 covers **T1's kinds only**: the
manifest, patches, materials, textures (images and light pages), the sky, the start markers, provenance. Later kinds
(meshes, instances, collision, rails, paths, volumes, behaviours, fog, audio, cameras) arrive as minor versions
(1.1, 1.2, ...) without changing what is written here. The reader and writer are `tools/tracks/ir.py` in the fork; the
validator is `tools/tracks/validate.py` (§9 lists its checks per field). **[verified]** = checked on the user's SSX 3
disc this round; **[I]** = inference. Schema **1.1** (round T2A, §11) adds models, instances, collision and rails.*

## 0. Rules for every kind

- **A directory**: `manifest.json` plus the chunk files the manifest lists. Nothing else is read; a file the manifest
  does not list is an error.
- **Units** (PLAN §3.2): **centimetres, seconds, radians, Z up, right-handed** (x east, y north [I: SSX 3's own
  axes]). Texture coordinates are unitless (1.0 = one texture width). Colours are 8-bit with **the PS2 alpha scale:
  0x80 = 1.0** (values 0x81-0xFF are blend factors above 1; every PS2 game we import uses this scale; PC sources
  convert at the importer).
- **Floats** are IEEE float32 everywhere:
  - in binary chunks, as little-endian float32;
  - in JSON, as **8 lower-case hex digits of the raw bits** (`"3f800000"` = 1.0). `ir.canonical()` accepts a JSON
    number from an author and rounds it to float32 once (`struct.pack('<f')`), then writes the bits.
  - Every float must be finite (no NaN, no infinity). The raw bits are the canonical form, -0.0 included (a
    retail section must compile back to its own bits).
- **Canonical JSON**: UTF-8, `sort_keys`, separators `(",", ":")`, ASCII only, one trailing newline; integers only
  (floats as above); lists keep their order (element order is meaningful: it is the element's index).
- **Binary chunks**: a 32-byte header, then `count` records of `record_size` bytes, little endian, no padding after the
  last record:

  | Off | Type | Field |
  |---|---|---|
  | 0x00 | char[4] | magic `TIR1` |
  | 0x04 | char[12] | the kind, ASCII, NUL-padded (`patches`, `blob`, `native_patch`, ...) |
  | 0x10 | u16, u16 | the kind's record version (1), 0 |
  | 0x14 | u32 | record size (1 for a blob) |
  | 0x18 | u32 | count (bytes for a blob) |
  | 0x1C | u32 | 0 |

- **References** are element indices (0-based) into another kind's list; -1 = none. No names are looked up.
- **No timestamps, absolute paths, host names or dict-order dependence** anywhere. Two importer runs on the same
  disc give byte-identical files (a gate).
- **The IR hash** = sha256 of the canonical `manifest.json` bytes (which carry every chunk's sha256). It is the cache
  key only, never the track's identity (PLAN §6; the sim id is the compiler's, over the compiled blocks).

## 1. The manifest (`manifest.json`)

| Field | Type | Meaning / range | Validator |
|---|---|---|---|
| `schema` | string | `"1.0.0"`, or `"1.1.0"` when any §11 chunk is present (semver; a reader accepts major 1, any minor) | major = 1 |
| `slug` | string | the stable id: `[a-z0-9-]{1,40}`, e.g. `tricky-garibaldi` | pattern |
| `engine` | string | the engine name: `[A-Za-z0-9_]{1,15}`, not a retail world (`BAM`) and not a retail location's `bigfileName` | pattern, the deny list |
| `title` | string | the display title, printable ASCII, 1-31 chars | length, charset |
| `origin` | object | `game` (`ssx3` \| `tricky` \| `og` \| `custom`), `serial` (e.g. `SLUS_203.26`, or `""`), `ver` (the disc's `SYSTEM.CNF` VER, or `""`), `members`: [{`path` (disc path, upper case, `/`-separated), `sha256`}] sorted by path, of every source member read | present, sorted |
| `importer` | object | `name` (`bam`, `tricky`, ...), `version` (integer, bumped when its output changes) | present |
| `license` | string | `user-disc-derived`, or an SPDX id / author licence for custom tracks | present |
| `event` | object | `kind`: `race` \| `slopestyle` \| `bigair` \| `halfpipe` (which retail section the course is named after: T0.md §8.3); `modes`: subset of [`freeride`, `race`, `freestyle`] (T1: `["freeride"]`) | enums |
| `event_scripts` | string | `none` \| `native` \| `behaviours` (T1: `none`) | enum |
| `peak` | int | 0-2: the SSX 3 peak whose banks, ambience and default sky the track borrows (location `segmentID`) | range |
| `chunks` | list | [{`name` (file name, `[a-z0-9_/]+\.(bin\|json)`), `kind`, `class` (`sim` \| `render` \| `meta`), `sha256`, `size`}] sorted by name | each file exists, hash and size match, no unlisted file |
| `unsupported` | list | [{`source` (a provenance id), `what` (text)}] sorted: what the importer read but could not map; the validator prints it; it enters the sim id (PLAN §6) | sorted, strings |

The chunk names of schema 1 and their kinds:

| File | Kind | Class | Required |
|---|---|---|---|
| `patches.bin` | patches | sim | yes (>= 1 patch) |
| `textures.json` + `textures.bin` | textures (+ its blob) | render | yes |
| `materials.json` | materials | render | yes (may be an empty list) |
| `sky.json` | sky | render | yes |
| `markers.json` | markers | sim | yes |
| `provenance.json` | provenance | meta | yes |
| `native/*` | native hints (§8) | the class of the kind they annotate | no |

## 2. Patches (`patches.bin`, kind `patches`, record version 1, 0x104 bytes)

A bicubic patch of terrain in **power basis**:

    P(s, t) = sum over a, k in 0..3 of  C[a][k] * t^(3-a) * s^(3-k),      s, t in [0, 1]

so `C[3][3]` = P(0, 0), and the corners are P(0,0), P(0,1), P(1,0), P(1,1) in that order (**s steps down the rows, t
along them**: TERRAIN.md §3). This is SSX 3's own basis and order (m_fBm[a][k].xyz), and SSX Tricky's [T1B confirms].

| Off | Type | Field | Units / range | Validator |
|---|---|---|---|---|
| 0x000 | f32[4][4][3] | `coef` C[a][k] = (x, y, z) | cm; the surface inside the world bounds (§9) | finite; |P| < 2^24 cm at the 4 x 4 grid; the patch's extent <= 200 m |
| 0x0C0 | f32[4][2] | `uv`: the base texture's (u, v) at the corners, same order as the corners; bilinear in between | texture widths; tiling allowed, \|uv\| <= 64 | finite, range |
| 0x0E0 | f32[4] | `lm`: the lightmap rectangle in its light page: origin (u0, v0), size (du, dv); lightmap uv(s, t) = (u0 + du s, v0 + dv t) | 0..1 of the page | finite; inside [0, 1] |
| 0x0F0 | i32 | `texture`: the base texture | a `textures` index, role `image` | resolves, role |
| 0x0F4 | i32 | `lightmap`: the light page, -1 = none | a `textures` index, role `lightmap` | resolves, role |
| 0x0F8 | i32 | `shine`: the environment (shine) texture, -1 = none | a `textures` index, role `image` | resolves, role |
| 0x0FC | u16 | `surface` | the IR surface enum (§2.1) | in the enum |
| 0x0FE | u16 | `flags` | bit 0 `collide`; 1 `clamp_u`; 2 `clamp_v`; 3 `sparkle` (snow glints); 4 `reset` (contact resets the rider); 5 `no_collision` (the rider passes through); others 0 | no unknown bits; **exactly one of `collide` and `no_collision`** |
| 0x100 | u8, u8[3] | `modes` (schema 1.8, §19): bit 0 freeride, 1 race, 2 freestyle; then 3 zero bytes. Before 1.8 the word is 0 (every mode) | | 1-7 from 1.8, the zero bytes 0; 0 before 1.8 |

- A patch draws its base texture, then its light page (multiplicative, baked lighting), then the shine layer when
  `shine` >= 0. There is no vertex colour and no normal in the IR: lighting is the light page.
- `clamp_u` / `clamp_v` clamp the base texture's u / v (else it wraps).
- **Collision is explicit**: every patch sets exactly one of `collide` and `no_collision`, so a missing bit is never a
  silent default. SSX 3 has the flag: `no_collision` compiles to a patch without m_sSurfaceFlags bit 0x01 (the
  terrain tests skip it), `collide` to one with it.
- **`reset`** marks a reset-on-contact patch (Tricky's surface 0 "Reset": PLAN §4.1); the patch keeps the surface the
  importer gives it (a snow surface, not `rock_wipeout`). **SSX 3 has the flag** (round T3A; the earlier text here
  said it had none, which was wrong): a patch's m_sSurfaceFlags bit 0x02 resets a rider on contact, on the ground and
  in the air (`cRider::checkForReset`, eAutoReset 1; retail ARA1 has 475 such patches). The mapping, both ways:
  - bam: a patch with m_sSurfaceFlags & 0x02 imports with `reset`; the native record keeps the word (the gate compares
    it byte for byte);
  - the compiler: `reset` sets 0x02 (with native hints: `(sflags & ~3) | collide | 2`; without: `8 | collide | 2`),
    and a patch without `reset` has 0x02 clear;
  - Tricky: surface 0 "Reset" imports as `reset` (Garibaldi: 622 patches).
  The validator's summary line: `reset on N patches (m_sSurfaceFlags 0x02: contact resets the rider)`.

### 2.1 The IR surface enum (codes, names, SSX 3 mapping: verified, identity)

| Code | Name | | Code | Name | | Code | Name |
|---|---|---|---|---|---|---|---|
| 0 | snow_packed (the default) | | 7 | rock | | 14 | black_ice |
| 1 | snow_loose | | 8 | gravel | | 15 | grass |
| 2 | snow_powder | | 9 | wood | | 16 | pavement |
| 3 | snow_deep_powder | | 10 | metal | | 17 | concrete |
| 4 | ice | | 11 | glass | | 18 | rock_wipeout (a wipeout here resets the rider) |
| 5 | water | | 12 | sand | | | |
| 6 | slush | | 13 | impassable | | | |

These are SSX 3's `eSurfaceType` values (include/ai/rider.h, On Tour's names), so the SSX 3 mapping is the identity
[verified: the fork's header]. ARA1 uses 0, 1, 2, 3, 4, 5, 7, 9, 10, 13; the mountain also 8, 17, 18 [verified].
Another game's importer maps its own surfaces through a **total table with a status column** (PLAN §3.7 rule 2); an
unmapped value is an error with the source id, never a default.

## 3. Textures (`textures.json` + `textures.bin`, kind `textures`)

`textures.json` = `{"textures": [ ... ]}`, one object per texture, in index order:

| Field | Type | Meaning / range | Validator |
|---|---|---|---|
| `role` | string | `image` (base, shine and material textures) \| `lightmap` (a light page) | enum; a lightmap is `rgba32` |
| `format` | string | `indexed4` \| `indexed8` \| `rgba32` | enum |
| `width`, `height` | int | powers of two, 8-1024 (lightmaps: SSX 3's are 128 x 128) | pow2, range |
| `levels` | list | one {`offset`, `size`} per mip level into `textures.bin`, level 0 first, each level half the previous (>= 1 texel); at most 7 levels | sizes, in bounds, no overlap |
| `palette` | object or null | {`offset`, `count`}: `count` RGBA entries (4 bytes each, alpha 0x80 = 1.0) in **logical index order**; 1-16 for `indexed4`, 1-256 for `indexed8`; null for `rgba32` | present iff indexed; in bounds |
| `name` | string | optional, the source's texture name (ASCII, <= 31) | charset |

Texel data in `textures.bin` (a `blob` chunk), per level, **row-major, top row first, unswizzled**:
- `indexed4` / `indexed8`: **one byte per texel**, the palette index (indexed4: 0-15). The validator checks every
  index < the palette's `count`.
- `rgba32`: 4 bytes per texel, R, G, B, A (A on the 0x80 scale).

The blob is the concatenation of every texture's palette and levels in texture order (palette first); offsets are
from the blob's start (after its 32-byte header).

## 4. Materials (`materials.json`, kind `materials`)

`{"materials": [ ... ]}`. T1 emits them (SSX 3 world models use them from T2 on); in T1 only the sky uses them.

| Field | Type | Meaning | Validator |
|---|---|---|---|
| `texture` | int | the first texture (a `textures` index, role `image`) | resolves |
| `texture2` | int | the second pass's texture, -1 = none | resolves |
| `clamp_u`, `clamp_v` | bool | clamp the texture's u / v | |
| `blend` | string | `opaque` \| `cutout` (alpha-tested) \| `translucent` (depth-sorted) | enum |
| `reflect` | bool | the second pass is a view-dependent reflection | needs `texture2` |

## 5. The sky (`sky.json`, kind `sky`)

| Field | Type | Meaning | Validator |
|---|---|---|---|
| `textures` | list of int | the textures the sky draws (`image`), ascending | resolve |
| `materials` | list of int | the materials of the sky's geometry, in the geometry's order | resolve |
| `geometry` | string | `none` \| `native` (the SSX 3 blocks in `native/sky.bin`, §8.4); 1.1 adds `instances` (the section-1 instances) and `dome` (§11.5) | `native` needs the chunk; `instances` needs a section-1 instance |

A track with `geometry: none` gets a sky section with its materials and textures but nothing drawn (T1's terrain-only
playable).

## 6. Markers (`markers.json`, kind `markers`)

`{"starts": [ ... ]}`, in order; each start is {`kind`, `index`, `pos`, `dir`}:

| Field | Type | Meaning | Validator |
|---|---|---|---|
| `kind` | string | `freeride` (where a free-ride rider is put: exactly one), `lane` (a race start lane), `spawn` (another session point, e.g. a challenge start) | enum; exactly one `freeride` |
| `index` | int | `lane`: 0-5 (the rider slot); `spawn`: the source's own number (>= 0, not 1: SSX 3's session point 1 is free ride's); `freeride`: 0 | unique per kind |
| `pos` | f32[3] (hex) | cm; the rider is dropped onto the ground below it | finite; inside the patches' box, plus 50 m above |
| `dir` | f32[3] (hex) | the facing direction (need not be unit length) | finite, non-zero |

T1 needs only `freeride`; a race (T3) needs 6 `lane`s. Schema 1.2 (§12) adds two optional ints to a start,
`ai_path` and `track_path`: the race chunk's paths the rider starts on (the start point record's last two words).

## 7. Provenance (`provenance.json`, kind `provenance`)

`{"patches": [...], "textures": [...], "materials": [...], "starts": [...]}`: one entry per element, in element
order. An entry is `{"id": ..., "src": {...}}`:
- `id`: a string `<importer>:<member>:<what>` (e.g. `bam:ARA1:patch:1234`, `tricky:GARI.PBD:patch:57`). Errors and
  the `unsupported` list name these ids.
- `src`: **the element's source-game values** for every field that went through a mapping, as integers or strings
  (never floats), so a mapping can be revised from the IR without re-importing (coordinator's rule, T1A):
  - patches: `surface` (the source's surface value), `texture`, `lightmap` and `shine` (the source's texture /
    lightmap ids, -1 = none), and `flags` (the source's raw flag word) when the importer maps flags;
  - textures: `id` (the source's texture id or name), `format` (the source's pixel format code);
  - materials: `id`, `flags` (the source's raw flags); starts: `id` (the source's marker id / type).

  An importer may add more keys; it may not leave out a mapped field.

Provenance is class `meta`: it does not reach the compiled world, the sim id or the full id.

### 7.1 Fields that are SSX 3-shaped by choice

Schema 1 takes four conventions from SSX 3 on purpose (D8: SSX 3 physics; every source we import so far is a PS2
EA game with the same conventions [I]). They are stated here so they are not mistaken for neutral facts:
- **the surface enum** (§2.1) = SSX 3's `eSurfaceType`; other games map into it, with their own value kept in
  provenance;
- **the power-basis order** of `coef` (§2): `C[a][k]` multiplies t^(3-a) s^(3-k), SSX 3's m_fBm layout; a source
  with Bezier control points or another order converts at the importer;
- **the alpha scale 0x80 = 1.0** (§0) of palettes and rgba32 texels.
- **spawn number 1 is reserved** (§6): SSX 3 keeps type-2 session point 1 for free ride; an importer renumbers a
  source spawn 1.

A later schema may replace any of them with a neutral form plus a converter; provenance keeps the source values that
such a change needs.

## 8. The `native` namespace (SSX 3 hints)

Files under `native/` carry what is **SSX 3-specific and not yet neutral**, so the neutral kinds do not drift towards
SSX 3's shapes. The compiler uses a hint when it is present and **derives the field otherwise**; a hint never
changes a neutral field's meaning. Importers of other games leave `native/` out (T1B: no native files). The `bam`
importer writes them, so that a retail section compiles back to its own blocks (the round-trip gate).

### 8.1 `native/patches.bin` (kind `native_patch`, 0x70 bytes per patch, same order as `patches.bin`)

| Off | Field | Derived when absent |
|---|---|---|
| 0x00 | u8[8] the record's +0x000 (`m_iIntersect`, disc bytes; a tool leftover) | zeros |
| 0x08 | u16 `m_sSurfaceFlags` whole (bits beyond `collide`: 0x2, 0x8, 0x10, 0x20 unknown) | 0x9 if collide, else 0x8 [I: the commonest forms] |
| 0x0A | u16 0 | |
| 0x0C | f32[4] the bounding sphere (centre, radius) | the compiler's sphere (COMPILER.md) |
| 0x1C | f32[3], f32[3] the box min, max | the box of the evaluated 10 x 10 grid |
| 0x34 | f32[12] the four corners | the evaluated corners |
| 0x64 | u8[10] the record's +0x1A6..+0x1AF (`m_sCacheRecord` -1s and the tail) | `ff` x 6, then zeros |
| 0x6E | u16 0 | |

### 8.2 `native/textures.json` (one object per texture, same order)

`store` (`swizzled` \| `linear`: the SHAPE's pixel layout; derived: `swizzled` for indexed, `linear` for rgba32),
`centerx`, `centery` (the SHAPE header's LOD words; derived 0, 0 / 32767 for rgba32 images), `palette_stored` (the
palette block's physical entry count; derived from `count`), `palette_extra` (hex: bytes of stored CLUT positions
beyond the used entries; derived zeros).

### 8.3 `native/materials.json` (one object per material)

`flags` (the record's +0x0C word whole), `word4`, `word8` (+0x04, +0x08: 0x0000FFFF and 0 on the disc), `flip` (hex:
the texture-flip offset word and table, or `""`). Derived: the flags from the neutral fields (COMPILER.md), the words
as on the disc.

### 8.4 `native/sky.bin` (kind `native_sky`) + `native/sky.json`

The sky's SSX 3 model, instance and light blocks, raw (`sky.bin` is a blob; `sky.json` lists each block's type, its
RID index within the section, offset and size). The compiler re-targets the section-relative ids at fixed sites:
model +0x00 (RID) and its material list (+0x0C: count, RIDs); instance +0x78 (RID), +0x7D (section), +0x7E (hull),
+0x80 (model RID). The material RIDs index `sky.materials`.

### 8.5 `native/markers.json`

Per start: `ai_path`, `track_path` (the path indices the path file stored), only meaningful once paths exist (T3).

## 9. What the validator checks (schema 1)

1. The manifest: every field above; the chunk table matches the directory byte for byte (sha256, size); no extra file.
2. Every float finite; the canonical form (re-canonicalising changes no byte).
3. Every reference resolves with the right role; enums total; flags without unknown bits; exactly one of
   `collide` / `no_collision` per patch; `reset` counted in a summary line (not an error); the race chunk (§12.4).
4. Bounds: patches evaluated on a 4 x 4 grid inside +-2^24 cm (167 km) and each patch's extent <= 200 m; uv / lm
   ranges; starts inside the course's box (+ 50 m up).
5. Identifiers: slug, engine (and its deny list), title.
6. Markers: exactly one `freeride`; lanes unique, 0-5.
7. **Budgets with the D14 limits** (from the compiled layout, the same numbers as the budget report, COMPILER.md):
   - every section resource <= its pool's block (128 KB; 16 KB in the sky section);
   - the course section's pool blocks <= 96 (the host's 128 KB pool; warn above 64), the sky's <= 8;
   - bound texture ids: images + light pages <= 1,500 (the PS2's bound range; D14: the host raises it when a track
     needs more, FORMAT.md §8);
   - RID index < 0x8000 per type; blocks per page <= 0xFFFF; sections <= 64.
8. The event kind against the course section's BE id (T0.md §8.3).

## 10. What T1B (the Tricky importer) fills

- `manifest.json`: every field; `origin.game` `tricky`, the members read with their sha256; `event.kind` `race` for
  Garibaldi; `modes` `["freeride"]`; `event_scripts` `none`.
- `patches.bin`: every Tricky patch, converted at the importer boundary to cm, Z up and SSX 3's corner order; `uv`,
  `lm`, `texture`, `lightmap` (-1 when the patch has none), `shine` -1 unless Tricky has an equivalent; `surface`
  through its total table (Tricky's 20 values); `flags`: `collide` or `no_collision` on every patch, `reset` on
  Tricky's Reset patches (with a snow surface), the clamps if Tricky has them, `sparkle` on snow if wanted.
- `textures.json` / `.bin`: unswizzled texels, logical palettes, 0x80 alpha; lightmaps as `rgba32` with role
  `lightmap` (SSX 3's light pages are 128 x 128 rgba32 holding many patches' rectangles; the compiler does not
  repack pages).
- `materials.json`: `[]` is fine for T1.
- `sky.json`: the sky's textures, `materials` `[]`, `geometry` `none`.
- `markers.json`: one `freeride` start (Tricky's free-ride / player start), lanes optional.
- `provenance.json`: the id and the source values (§7) of every element; `unsupported` for anything read but
  not mapped.
- No `native/` files.

`python3 -I tools/tracks/validate.py <ir>` checks it; `python3 -I tools/tracks/ir.py canon <ir>` rewrites a
hand-edited directory in canonical form.

## 11. Schema 1.1: objects (round T2A)

*Round T2A, 2026-12-05: step T2 of PLAN.md v2, the SSX 3 side. Schema **1.1.0** adds models, instances, collision,
rails and sky geometry. A 1.0 directory is a valid 1.1 directory (every new chunk is optional; absent = an empty
list). Readers accept major 1, any minor; the manifest says `"1.1.0"` when any 1.1 chunk is present. The formats
behind it are FORMAT.md §12-§15.*

### 11.0 The new chunks

| File | Kind | Class | Holds |
|---|---|---|---|
| `models.json` | models | render | the models: node hierarchy, parts (material + strips), animations (§11.1) |
| `vertices.bin` | vertices (record version 1, 32 bytes) | render | the models' vertices (§11.1) |
| `instances.bin` | instances (record version 1, 0x58 bytes) | sim | placed models (§11.2) |
| `colors.bin` | colors (record version 1, 4 bytes) | render | the instances' baked vertex colours (§11.2) |
| `collision.json` | collision | sim | collision models and collision records (§11.3) |
| `cvertices.bin` | cvertices (record version 1, 12 bytes) | sim | collision vertices: f32[3] cm |
| `cfaces.bin` | cfaces (record version 1, 6 bytes) | sim | collision triangles: u16[3], indices into the mesh's own vertices |
| `rails.json` | rails | sim | rails and plain splines (§11.4) |
| `native/models.json`, `native/instances.json`, `native/collision.json`, `native/rails.json` | native_* | as the kind | SSX 3 hints (§11.6) |

Element order is meaningful (it is the index), as in §0. References are indices, -1 = none.

### 11.1 Models (`models.json` + `vertices.bin`)

`{"models": [ ... ]}`. A model is a hierarchy of nodes; a node may carry geometry (parts) and an animation.

| Field | Type | Meaning | Validator |
|---|---|---|---|
| `materials` | list of int | the model's material list: `materials` indices (IR §4). Parts index this list | resolve; 1-255 entries |
| `nodes` | list | the hierarchy, parents before children (below) | >= 1 node; a parent's index < the node's |
| `anim_time` | f32 (hex) | seconds: the default animation end time (0 = none) | finite, >= 0 |

A node: `parent` (int, -1 = root), `matrix` (null = identity, or 16 hex f32: the node's local 4 x 4 matrix, **row
vectors**, translation in the last row, cm; a child's model-space matrix = local x parent's), `anim` (null or an
animation, below), `parts` (list; empty = a pure transform node).

A part (one draw of one material): `material` (int: an index into the model's `materials`), `first` (the first
vertex in `vertices.bin`), `strips` (list of strip lengths, each >= 3; the part's vertices are `first` ..
`first + sum(strips) - 1`, in strip order). A strip of n vertices is n - 2 triangles (v[i], v[i+1], v[i+2]); the
winding alternates as in any triangle strip; triangles are drawn two-sided [I: SSX 3's world models are]. Vertices are
not shared between strips (a strip repeats what it needs).

`vertices.bin` (32 bytes per vertex): `pos` f32[3] (cm, in the node's space), `uv` f32[2] (texture widths, |uv| <= 8,
inclusive: SSX 3 and Tricky store 4.12 fixed point, -8.0 included), `normal` f32[3] (unit length, or (0, 0, 0) = none). The validator checks: finite;
the parts' vertex ranges inside the chunk and not overlapping; every vertex used by exactly one part.

An animation (`anim`): `translation`, `rotation` (f32[3] hex each: the node's rest values, cm / degrees: §17),
`channels` (list of channels in SSX 3's channel order: index 0-8 [I: tx, ty, tz, rx, ry, rz, sx, sy, sz]; null = a
channel the node does not animate). A channel is a list of segments `{"start", "end", "coef"}`: seconds, and the cubic
`v(t) = ((c0 t + c1) t + c2) t + c3` (t the animation's own time in seconds, not counted from `start`: §17). SSX 3's
channel numbering is a choice made here (§7.1); another game converts at its importer.

### 11.2 Instances (`instances.bin` + `colors.bin`)

`instances.bin`, 0x58 bytes per instance:

| Off | Type | Field | Units / range | Validator |
|---|---|---|---|---|
| 0x00 | f32[16] | `matrix`: the world transform, row vectors (translation in the last row), **without** the scale | cm; the rotation rows unit length within 1e-3 | finite; inside the world bounds (§9) |
| 0x40 | f32 | `scale`: uniform | > 0 (ARA1: 0.22-8.7) | finite, (0, 100] |
| 0x44 | i32 | `model`; -1 = a collision-only instance (§11.3) | a `models` index | resolves; -1 needs `collision` >= 0 |
| 0x48 | i32 | `colors`: the first of the instance's baked colours in `colors.bin`, -1 = lit by the normals | one colour per vertex of the model, in the model's vertex order (nodes, parts, strips) | in bounds; the model has normals when -1 |
| 0x4C | i32 | `collision`: a collision record (§11.3), -1 = none (no collision) | | resolves |
| 0x50 | u8 | `section`: 0 = the course, 1 = the sky (drawn around the camera, §11.5) | | 0-1 |
| 0x51 | u8 | `flags`: bit 0 `deform` (the mesh matrices deform: SSX 3 render flag 1) | | no unknown bits |
| 0x52 | u8 | `modes`: bit 0 freeride, 1 race, 2 freestyle; 7 = always | | non-zero, <= 7 |
| 0x53 | u8, u32 | 0 | | 0 |

`colors.bin`: RGBA, 4 bytes per vertex, the PS2 scale (0x80 = 1.0). SSX 3 stores RGBA 5551: the compiler keeps the
top 5 bits of R, G, B and maps A to 0 / 0x80 (A >= 0x40).

**Modes** (round T2C). SSX 3 hides an object per event only through a world script (HideInstanceFunc puts a
cHideNode on the instance: include/object/hidenode.h), which T2 worlds do not carry. So a world serves a set of event
modes (`compile.py --modes`, default `event.modes`): an instance whose `modes` share no bit with them is left out, as
rails are. A track whose objects differ by mode compiles one world per mode (COMPILER.md §7.6). The validator prints
`mode-masked instances: N`.

### 11.3 Collision (`collision.json` + `cvertices.bin` + `cfaces.bin`)

`{"models": [...], "records": [...]}`.

A **collision model** is `{"kind": "mesh", "meshes": [...]}`, `{"kind": "spheres", "bodies": [...]}` or
`{"kind": "octree", "trees": [...]}`. Each mesh, body or tree is a **part**: it gets its own surface and its own hit
report.
- A mesh is `{"first": v, "count": n, "faces": f, "nfaces": m}`: n vertices from `cvertices.bin[v]`, m triangles from
  `cfaces.bin[f]` with indices 0..n-1 into those vertices. Limits (SSX 3's u8 face indices): n <= 256, m <= 65535; a
  larger mesh is the importer's to split. Face normals and the 10-face boxes are derived: SSX 3's normal is the unit
  cross product (c - a) x (b - a) [verified: all 8,959 of ARA1's faces, to 1e-4]; a hint keeps retail's bits.
- **Winding (the one rule; round T2C): a face (a, b, c)'s outward normal is (c - a) x (b - a)**, the side the rider
  is pushed to. Seen from outside, a, b, c run clockwise in the right-handed, Z-up frame; a closed mesh's signed volume,
  the sum of a . (c x b) / 6 over its faces, is positive.
  - It is what SSX 3 derives and what the bam importer round-trips unchanged [verified: ARA1's 123 closed collision
    meshes all have positive volume].
  - A source with the other rule re-winds each face to (a, c, b) at the importer. SSX Tricky stores (b - a) x (c - a)
    (TRICKY.md §9.3). Its faces copied unchanged were inside out: a rider who met a rock passed into it and circled
    inside (COMPILER.md §7.6).
  - The compiler's sphere meshes (`spheres` bodies) follow the rule (objmap.py re-winds its icosphere).
  - The validator warns on a closed mesh with negative volume (every edge, by vertex position, in exactly two faces)
    and counts the open meshes it cannot judge.
  - Patches carry no winding: a patch's up side is dP/dt x dP/ds (§2's s and t) on 95.0 % of ARA1's and 95.2 % of
    Garibaldi's patches (the rest are walls and overhangs), so Tricky's patches need no flip. Model triangles are
    drawn two-sided, and their normals are per vertex, not derived from the winding.
- A body is `{"spheres": [[cx, cy, cz, r], ...]}`: 1-256 spheres, 4 hex f32 each (cm), in the model's space. A body
  is solid: the union of its spheres.
- A tree is a **packed sphere octree**, the format SSX 3 (type 12 method 3, CR_SphereTree: 4 of ARA1's 285 collide
  models) and SSX Tricky (the SSF's sphere bodies: 56 on Garibaldi) share field for field [verified on both discs,
  FORMAT.md §13]. Its fields: `depth` (int, 0-7), `compressed` (int, 1 on both discs), `center` (3 hex f32: the root
  sphere's centre, cm, model space), `mass_center` (3), `inertia` (9: a 3 x 3 matrix, row major), `inv_inertia` (9: its
  inverse), `levels` (depth + 1 entries `[radius, offset, index]`: two hex f32 in cm, then an int; level l's spheres
  have that radius, sit `offset` from their parent's centre along the eight diagonal axes, and number their children
  `(i + 1) * index + parent`; level 0 is `[r, 0, 1]`), `head` and `size` (ints: the tree's first two words; `head`
  is 2-4 on the discs), `bits` (hex: the `head` + `size` bytes after the levels: the run-length-coded
  child-occupancy bytes [I: which of them are padding is not known]). A tree's length is 0x70 + 12 (depth + 1) +
  head + size [verified: all 13 trees of ARA1 and the 56 of Garibaldi's SSF end exactly there]. The root sphere
  (`center`, `levels[0][0]`) bounds the tree. The compiler writes a tree as it is (method 3); the validator checks the
  lengths, `compressed` = 1, level 0's form and radii decreasing level by level.
- **How the compiler maps spheres.** SSX 3 has no list-of-spheres collision: 1.1 turns every sphere of a body into a
  coarse mesh (an icosphere of 42 vertices and 80 faces, its vertices on the sphere) and prints `spheres as meshes: N
  spheres in M bodies`. A body becomes one collide mesh, or several when it passes 256 vertices (6 spheres per mesh);
  each copy keeps the part's surface. An `octree` needs no conversion.

A collision-only object (a source's standalone collision body) is an instance with `model` -1 and a `collision`
record: the compiler gives it an empty SSX 3 model (one node, nothing drawn).

A **collision record** says how one or more instances collide:

| Field | Type | Meaning | Validator |
|---|---|---|---|
| `method` | string | `none` (no collision), `mesh` (the model's triangles), `box` (the instance's bounding box only), `spheres` (the model's sphere bodies, or its octree trees) | enum; `model` >= 0 iff mesh / spheres |
| `model` | int | the collision model, -1 for none / box | resolves; `mesh` needs kind mesh, `spheres` kind spheres or octree |
| `parts` | list | one per part of the model (`none` / `box`: 1); more are allowed and not read (retail keeps leftovers: up to 17 on `none` records, 11 for 10 trees once; FORMAT.md §15.2): `{"surface", "bounce", "grip", "wall"}` | count >= the model's meshes, bodies or trees (`none` / `box`: >= 1) |

A part: `surface` (int, the IR surface enum §2.1, or -1 = none: the rider keeps the last one), `bounce` (f32 hex: 0 =
the rider only bumps; above 0 the rebound strength; SSX 3's "never" is 1e30 [I]), `grip` (f32 hex, 0-1: scales the
rebound), `wall` (bool: with a bounce, the hit is a wall and wins over other hits). Collision is in the instance's
model space (the instance's matrix and scale apply).

### 11.4 Rails (`rails.json`)

`{"rails": [ ... ]}`: every spline of the course, grindable or not.

| Field | Type | Meaning | Validator |
|---|---|---|---|
| `grind` | bool | a rider can grind it (SSX 3 spline flag 1) | |
| `handplant` | bool | a rider can handplant on it (flag 2) | |
| `surface` | int | the IR surface enum (rails: 9 wood, 10 metal), -1 = none | enum |
| `modes` | int | bit 0 freeride, 1 race, 2 freestyle; 7 = always (the default) | non-zero, <= 7 |
| `active` | bool | the initial state; `false` = a rail a behaviour switches on (T5). The compiler emits an inactive rail with `grind` / `handplant` cleared until then (one summary line) | |
| `segments` | list | >= 1 cubic segment, in order along the rail (below) | |

A segment: `coef` (12 hex f32: c0, c1, c2, c3 as (x, y, z) each; **P(u) = c0 u^3 + c1 u^2 + c2 u + c3**, u in [0, 1],
cm), `length` (f32 hex: the arc length in **cm**), `inv` (4 hex f32: **u(d) = ((i0 d + i1) d + i2) d + i3**, d = the
distance in **cm** from the segment's start: the inverse arc-length cubic). The rail's distance at a segment's start
is the sum of the earlier lengths (derived).

`inv` may be null **per segment**: the compiler then fits that segment's cubic (least squares over 33 points of the
curve; COMPILER.md §7), and the validator checks the fit.

**Modes.** SSX 3 has no per-mode rail sets in its world data [I: spline flags only carry grind / handplant]. The
compiler emits a rail when its `modes` share a bit with the manifest's `event.modes` (one compiled world per event
kind), leaves the others out and prints `rails left out by mode: N`.

**E1 (the validator)**, on the given or the fitted `inv` of every segment: an error when |u(0)| > 0.05, |u(length) -
1| > 0.3 or u is not increasing on [0, length] (17 points); `length` within 2 % of the curve's arc length (a 64-chord
sum) plus 1 cm; positions inside the world bounds; consecutive segments meet within 1 cm. One summary line counts the
segments whose |u(length) - 1| > 0.01. Retail's own fits are loose on short segments [verified, ARA1's 777 segments:
|u(0)| <= 0.03, |u(length) - 1| <= 0.27, above 0.01 on 6, all shorter than 70 cm; lengths within 1.5e-5 of the arc;
gaps <= 2e-5 cm], while the reference's unit error (E1) put u(length) near 1e2-1e6. A source that authors the
inverse cubic in metres converts at its importer (i0 / 1e6, i1 / 1e4, i2 / 1e2), or leaves `inv` null.

### 11.5 Sky geometry (`sky.json`, schema 1.1)

`geometry` gains two values:
- `instances`: the sky is the instances with `section` 1 (their models' materials are listed in `sky.materials`);
- `dome`: the compiler generates a camera-centred dome from `dome` = `{"material": m, "radius": hex (cm), "rings":
  int, "segments": int, "uv": "panorama"}`; `panorama`: u = azimuth / 2 pi (one wrap), v = 0 at the zenith, 1 at the
  horizon. The material is one of `sky.materials`.

`none` and `native` keep their 1.0 meaning (`native` = §8.4's raw blocks). SSX 3 draws the sky's model with identity
rotation at the camera (cSkyBox::render), so a sky's coordinates are relative to the eye.

### 11.6 Native hints (SSX 3) for the new kinds

As §8: derived when absent; never change a neutral field's meaning. Their contents are listed with the compiler's
derivations in COMPILER.md §7 (vertex scales and strip batching of models, model / context flag words, instance bounds
and leftover words, collision normals / boxes / init flags / sphere trees, spline boxes and leftover words, the
world-script tables when `event_scripts` is `native`).

### 11.6b Provenance (1.1)

`provenance.json` gains `models`, `instances`, `collision` (one entry per collision model) and `rails`, one entry per
element as in §7; `collision_records` (one per record) is optional. The bam importer's `src` keys: models and
instances `id` (the source RID index; instances also `model`, `render_flags`), collision `id` and `method`, records
`method` and per-surface `flags` / `surface` as comma-separated text, rails `flags` and `surface`.

### 11.7 What the validator adds (1.1)

References (model -> materials, instance -> model / colours / record, record -> model, parts count), the vertex and
face ranges, the limits above, E1 on every rail segment, instance positions inside the world bounds, the budgets with
the new blocks (§9.7: per-resource <= the pool block, so one model's block <= 128 KB), and the summary lines
(`mode-masked instances`, `inactive rails`).

## 12. Schema 1.2: the race (round T3A)

*Round T3A, 2026-12-05 (PLAN §4.3-4.5). Schema `1.2.0` when the IR has `race.json`; an IR without one stays 1.1 / 1.0
and compiles as before (the synthetic path file of T1, start points only).*

### 12.1 `race.json` (kind `race`, class sim)

```
{"ai_paths": [path...], "track_paths": [path...], "checkpoints": [{"distance_left": hex, "time_bonus": int}...],
 "reset_volumes": [{"centre": hex[3], "axes": [hex[3] x 3], "delay": hex, "source": str}...], "rules": {"laps": 1}}
path = {"start": hex[3], "nodes": [[dx, dy, rise, length] hex...], "events": [[name, arg, from hex, to hex]...],
        AI: "reset": 0 / 1, "weight": -1 or 0-100; track: "distance_left": hex}
```

- A path is SSX 3's own (FORMAT §16): (dx, dy) a unit horizontal direction, `rise` per cm of it, `length` the
  horizontal length; the box is derived (the compiler recomputes it). Event names are the IR's enum, total both ways
  with SSX 3's codes (FORMAT §16: `null`, `finish`, `lap`, `start`, `shortcut`, `shortcut_out`, `nearly_done`,
  `out_of_gate`, `tunnel`, `halfway`, `end`, `chapter`, `reset_zone_start`, `disable_reset`, `reset_zone_end`,
  `railslide`, `jump`, `speed_zone`, `user_fork`, `board_press`, `fork`); an importer maps its source's codes through
  an explicit table and lists the rest in `unsupported` (TRICKY.md §10.2).
- AI path `reset` = IsResetPath (a reset may put a rider on it), `weight` = PathAttributes (-1: SSX 3's default 46);
  track path `distance_left` = BaseDistanceLeft. The finish is a `finish` event where the distance left reaches 0.
- `checkpoints`: at most 6, each distance left > 0 (a 0 ends the game's list); none is valid (Tricky has none).
- `reset_volumes`: oriented boxes (centre, three half-extent vectors, cm). A rider inside one resets (pc/tracks,
  COMPILER.md §8). Only for what SSX 3 has no native form of: a reset patch is the patch flag (§2), never a volume.
  `delay` must be 0 (the validator and compiler refuse others); `source` is the provenance id.
- `rules`: `laps` 1 (SSX 3 races are point to point).

### 12.2 `native/race.json` (bam)

`header` (the file's first word), `ai_attributes` (each AI path's extra 100, as read), `radar` and `camera` (types 21
and 17, hex). With it the compiler gives back the retail bytes: the bam gate compares the path file, the radar and the
camera (ARA1: identical).

### 12.3 Compiling

`race.json` becomes the section's type-14 path file (AI and track paths, the checkpoints padded to 6, a start point
per `markers.json` start: lane -> UID 0, arg = lane; freeride -> UID 1, arg 1; spawn -> UID 1, arg = index; their
`ai_path` / `track_path`, default 0), a type-21 radar (native, else built from lane 0's chain: FORMAT §18), the
native camera when there is one, and the behaviour member for the reset volumes (COMPILER.md §8). All of it is in the
sim id.

### 12.4 The validator (`check_race`)

Hex floats finite; nodes (a unit x / y direction within 1e-3, length >= 0); event names in the enum; AI `reset` 0 / 1
and `weight` -1..100; `distance_left` >= 0; checkpoints <= 6 and > 0; reset volumes well formed with delay 0; starts'
`ai_path` / `track_path` resolve. An event offering `race` needs lanes 0-5, a track path with a `finish`, an AI path
with `reset` 1, and at least one path of each kind (the load faults without them). Info lines: the counts, and events
that end before they start (Garibaldi: 3, kept as the source has them).

## 13. Schema 1.3: behaviours (round T5A)

*Round T5A, 2026-12-05 (PLAN §4.5). Schema `1.3.0` when the IR has `behaviours.json`; an IR without one stays 1.2 or
lower and compiles as before. Written by the Tricky importer (version 7; TRICKY.md §13 has the source rules).*

### 13.1 `behaviours.json` (kind `behaviours`, class sim)

```
{"behaviours": [b...]}      in the importer's order (forces and toggles by source instance, the lap gate last)
force:    {"kind": "force", "centre": [hex x3], "axes": [[hex x3] x3], "dir": [hex x3], "target": hex, "rate": hex,
           "flat": bool, "hold": bool, "z_target": hex | null, "snap": hex, "source": str, "instance": str}
toggle:   {"kind": "toggle", "actions": ["hide", "no_collision"], "instances": [instance id...],
           "triggers": [{"centre", "axes", "instance"}...], "source": str}
lap_gate: {"kind": "lap_gate", "passes": int, "source": str}
```

- **force**: an oriented box (centre, three half-extent vectors, cm, world space). A rider inside gains
  `dir * (target - v . dir) * rate / 60` per 60 Hz tick when that gap is positive: `target` in cm/s along the unit
  `dir`, `rate` per second. With `z_target` (a lift): it acts only below that height (world z), `flat` zeroes the
  horizontal velocity first, and within `snap` cm below the target the rider is moved to it. `hold` (LapBoost) also
  damps the horizontal velocity by 0.92 a tick and pulls the rider to the box's vertical axis at `rate`.
- **toggle**: when a rider enters any trigger box, the actions apply to the instances (provenance ids of `instances`
  in this IR): `hide` (not drawn), `no_collision`. Permanent until the world resets (a restart).
- **lap_gate**: the race's finish line counts on the `passes`-th pass only (the earlier passes are laps). One per IR;
  the lap's length comes from the track paths (COMPILER.md §11).

### 13.2 The validator (`check_behaviours`)

Boxes well formed; a force's `dir` a unit vector within 1e-3, `target` >= 0, `rate` > 0, `snap` >= 0, `flat` and
`hold` bools, `z_target` a hex float or null; a toggle's actions from the two names, its instances resolving to the
IR's instance provenance, at least one trigger box; at most one lap gate, `passes` >= 2, and a race chunk with track
paths. Info line: the count per kind.

## 14. Schema 1.4: rider rules (round T5B)

*Round T5B, 2026-12-05 (RECON_U.md (private notes) §1.4). Schema `1.4.0` when the manifest has `rider_rules`; an IR without it keeps
its schema and compiles as before. Written by the Tricky importer (version 8) for every Tricky world.*

### 14.1 `rider_rules` (manifest field)

| Key | Type | Meaning | Absent |
|---|---|---|---|
| `early_takeoff_damping` | bool | `false`: the source game does not damp a take-off made soon after a landing (SSX 3: x 0.694 within 0.54 s, rising to 1 by 1.35 s, off its superpipes) | `true`, SSX 3's rule |
| `vertical_takeoff_loss` | bool | `false`: a take-off from a vertical wall keeps its speed (SSX 3: x 0.8 unless the patch has flag 0x20) | `true`, SSX 3's rule |

- A rule names what the source game's code does, for every course of that game. It is not a per-spot tag.
- **The evidence goes in provenance.** `provenance.json` gets `rider_rules`, one entry per key:
  `{id, src: {rule, evidence}}`. The Tricky importer's id is `tricky:SLUS_203.26:elf:0x1284e0`, Tricky's form of
  `cRider::applyJumpPop` (RECON_U.md (private notes) §1.4.1).
- **The compiler** (COMPILER.md §12.1):
  - `vertical_takeoff_loss: false` sets SSX 3's own flag 0x20 on every patch;
  - `early_takeoff_damping: false` sets the behaviour member's rules bit, which pc/tracks applies at the take-off.
- **The validator** (`check_manifest`, `check_provenance`): the keys are from the list, the values are bools, and each
  key has its provenance entry with a non-empty `evidence`.
- **Not rules:** the pop's size, the 0.95 steep-wall blend, the steep take-back and the terminal-velocity cap. Tricky
  differs in each (RECON_U.md (private notes) §1.4.1), but none changes the heights in Pipedream's last pipe by more than 0.2 m
  (COMPILER.md §12.5). They stay SSX 3's character physics until a measurement shows a difference.

## 15. Schema 1.5: the sky's clear colour (round R4)

*Round R4, 2026-12-05 (TRICKY.md §15, RECON_U.md (private notes) §3). Schema `1.5.0` when `sky.json` has `clear_colour`; an IR
without it keeps its schema and compiles as before. Written by the Tricky importer (version 9) for every Tricky world
whose SLUS_203.26 is the known revision, and by the OG importer (version 27, OG.md 36) for the SSX (2000) courses
whose colour is not black (black is the absent value).*

### 15.1 `clear_colour` (`sky.json` field)

| Key | Type | Meaning | Absent |
|---|---|---|---|
| `clear_colour` | [r, g, b], ints 0-255 | the colour the source game clears the frame to before it draws the world; an open sky band meets it at its top | black, SSX 3's clear |

- It is the source game's own value, never one picked by eye. Provenance: `provenance.json` `sky_clear`, exactly one
  entry `{id, src: {world, evidence}}`; the Tricky importer's id is `tricky:SLUS_203.26:elf:0x257dc0`.
- When the value comes from a file outside the world's own members (Tricky: the executable), that file joins the
  origin members with its sha256, so the IR hash follows it.
- **The validator** (`check_sky`): three ints 0-255, and the one provenance entry with a non-empty `evidence`.
- **The compiler** (COMPILER.md §14) writes it to the world big's sky member; it is render-only (the full id changes,
  the sim id does not).
- **The sky's vertex colours** are ordinary instance colours: the Tricky importer writes 255 (its sky node's ambient
  of 1.992, TRICKY.md §15.2), not the 0x80 of T2; the OG importer 0x80 (SSX (2000)'s sky light, an ambient of 1.0:
  OG.md 36.2).
## 16. Schema 1.6: mesh reset volumes, LapBoost and TubeEndBoost, the lap marker (round T5C)

*Round T5C, 2026-12-05 (RECON_MEGAPLEX.md (private notes) §1). Schema `1.6.0` when a reset volume has `tris` or a force has `lap` or
`exits`, or the lap gate has `marker_left`; an IR without them keeps its schema and compiles as before. Written by the
Tricky importer (version 10) for every Tricky world with reset objects or the Megaplex tube.*

### 16.1 `race.json`: a mesh reset volume

| Key | Type | Meaning |
|---|---|---|
| `tris` | list of 9 hex f32 | the collision mesh's triangles, world space (cm) |
| `reach` | hex f32 | the distance (cm) within which a rider's position touches a triangle: the stand-in for the rider's sphere, 150 for a trigger, 100 for a solid object (as the boxes' THIN and SOLID_MARGIN before) |

- The volume's box (`centre`, `axes`) is then the triangles' extent on the instance's axes grown by `reach`: the
  broad phase. A rider touches the volume when it is inside the box and within `reach` of a triangle.
- Why: Tricky's hit tests the rider against the mesh. Megaplex's `Mdl_Resetzone_ABC_4000` is a ring with a 10-11 m
  hole over the lap tube's axis; its box covered the hole (RECON_MEGAPLEX.md (private notes) §1.1).
- Box volumes (sphere bodies: the rivers) are unchanged. The importer's start filter (a volume around the start
  positions is left out) uses the same test.

### 16.2 `behaviours.json`: a force's `lap` and `exits`; the lap gate's `marker_left`

| Key | Where | Type | Meaning |
|---|---|---|---|
| `lap` | force (LapBoost, node 15) | {`bottom`: hex f32, `centre`: 2 hex f32, `side`: 2 hex f32} | the object's world box bottom (z), its centre's x / y, and the instance matrix's x axis in the horizontal plane (unit): what 0x140b90 reads for its radius, its nudge and its exit choice |
| `exits` | force (TubeEndBoost, node 24) | 3 x {`dir`: 3 hex f32 (unit), `speed`: hex f32 (cm/s)} | the record's three exits (+40, +76); the runtime takes the one LapBoost picked |
| `marker_left` | lap gate | hex f32 | the lap marker's distance left on its race line (cm; Megaplex 3,612: 36 m before the finish) |

- `hold` (schema 1.3: the port's stand-in for LapBoost's centring) is gone; a force has `lap`, `exits` or neither.
- A ZBoost whose snap reaches its box's bottom keeps its box (no column up to the target height): every rider it
  catches is put at the target on the frame of the catch (0x141cd8), so the catch keeps no state.
- **The validator:** `tris` non-empty, 9 floats each, `reach` > 0; `lap` with a unit `side`; three `exits` with unit
  directions and speeds >= 0; not both on one force; `marker_left` a float.

## 17. The anim channels' meaning, and Tricky's (round R2A2A)

No schema change (1.6); importer 11 fills `anim` for Tricky (TRICKY.md §17). What §11.1 left [I], now from the code:

- **Time:** SSX 3's cAnimFrame::update evaluates a segment's cubic at the animation's time itself (not t - `start`);
  a time outside every segment takes the nearest one (cAnimChannel_nextSegment: the last when past the end), unclamped.
- **Units:** cMeshAnimFrame::update builds the node's matrix from channels 0-2 (translation, cm) and the X-Y-Z Euler
  matrix of minus channels 3-5 in **degrees**; the rest values fill the channels a mask leaves out (setAnimRecord).
  Channels 6 and up are not read by a mesh frame. The matrix replaces the node's `matrix` while an animation node runs
  (cAnimNode::makeAnimMats).
- **`anim_time`:** seconds; an AnimObject whose ToTime is -1 plays to it (FromTime / ToTime are 30 fps frames / 30).
- **Tricky:** its blocks are this record field for field and its mesh frame the same matrix; the importer copies the
  segments and writes Tricky's two other rules as data: a channel's end values held outside its segments (constant
  segments from 0 and to the length) and an unanimated rotation's rest x pi / 180 (Tricky converts it twice).

## 18. Schema 1.7: world scripts, hidden triggers, flip tables (round R2A2B)

`ir.py` writes 1.7.0 when an IR has a scripts chunk, a hidden instance, a trigger record or a material `flip` (else
the older version, so older IRs stay byte-identical). Importer 12 fills them for Tricky (TRICKY.md §18); the compiler
is COMPILER.md §15.

- **`scripts.json`** (chunk class `sim`: it changes how the world plays):
  `{"scripts": [{"calls": [[FUNC, {FIELD: VALUE}]], "source": STR}], "bindings": [{"instance": N, "focus": K,
  "collide": K}]}`. FUNC is one of SSX 3's script C functions by name (tools/tracks/wscript.py `CFUNCS`), FIELD one of
  its keyword fields; a float field's value is its float32 bits as a hex string, an int field an int, and `InstId` is
  `"self"` (the bound instance), `-1` (the script's current instance) or `{"instance": N}` (an IR instance). A binding
  names a script for the instance's focus event (SSX 3 runs it when the instance enters a rider's focus) and / or its
  collide event (when a rider hits it). Each script is a straight list of calls: no branches, no locals.
- **Hidden instances.** `IF_HIDDEN` (2) in an instance's flags: it keeps its model (the box test of SSX 3's triggers
  runs against the render model's mesh-node boxes) but is not drawn. It must have a model and a trigger record.
- **Trigger records.** A collision record with `"trigger": true` (method `box` only): SSX 3's box trigger, hit-only
  (nothing blocks the rider; the hit runs the instance's collide script).
- **Material `flip`.** A list of 1 to 64 image texture references: the texture-flip frames of the material (frame 0
  its own texture), which SSX 3's AddTexFlip steps through.
- `validate.py` checks the functions, fields and value types against wscript.py's table, the references and the
  bindings, and prints `scripts: N scripts, N calls, N bound instances, N hidden triggers`.
- Behaviours: a toggle may have `"actions": ["anim"]` and no trigger boxes (COMPILER.md §15.5).

## 19. Schema 1.8: patch modes (round R3)

`ir.py` writes 1.8.0 when a patch has `modes` (a non-zero byte at +0x100), else the older version, so older IRs (and
every retail one: the bam importer writes 0) stay byte-identical. Importer 13 fills it for Tricky (TRICKY.md §19).

- **A patch's `modes`** (the u8 at +0x100, the 3 bytes after it 0): bit 0 freeride, 1 race, 2 freestyle, as an
  instance's (§11.2). Tricky's patch flag bit 31 gives 4 (freestyle: Showoff only), every other patch 7. `ir.py`'s
  `patch_modes(p)` reads 0 (an IR before 1.8) as 7.
- **The compiler** (COMPILER.md §16) leaves out a patch whose `modes` share no bit with the world's, as it does
  instances and rails; the others keep their order (compiled patch k = IR patch `patches_ir[k]` in the report).
- **The validator:** 1-7 in a 1.8 IR, 0 before it (a 1.7 IR with a non-zero word is an error); it prints
  `mode-masked patches: N`.
- **Instances and rails** keep their 1.1 `modes`; importer 13 also restricts Tricky's gem tail (TRICKY.md §19), and
  a rail inside a mode-restricted instance's box takes its modes (§11.4, TRICKY.md §9.5), the gem tail included.

## 20. Schema 1.9: hit meshes, shatter twins, expire scripts, Cracked (round R2B)

`ir.py` writes 1.9.0 when any of these is present, else the older version (older IRs stay byte-identical). Importer
14 fills them for Tricky's hit effects (TRICKY.md §20).

- **A mesh record's `hits`** (`ir.RECORD_HITS`): `"script"`, its surfaces report hits to the instance's collide
  script (SSX 3's flag 2, as retail's box triggers: cRider::checkObjectCollisions caches the contact and
  cRider::updateSplit10 runs the script); `"behaviour"`, its hits go to pc/tracks (a pc/tracks behaviour names the
  instance; the surfaces report nothing themselves). Either way: no wall, no ride surface (type -1), bounce 0. Tricky's
  hit-reporting meshes that are not solid (icicles, glass, fan blades) take one when their hit chain translates.
- **A hidden instance** (flag `hidden`, §18) may now hold a hit mesh or no record at all: a hit-only mesh that is not
  drawn (Megaplex's `Mdl_Glass_SurfaceBottom`), or a **shatter twin**, a MeshAnim's target (`*_Junk*`, `*_Break`),
  which Tricky keeps undrawn and without collision until its node draws it. The validator wants a model and a box,
  mesh or no record.
- **A binding's `expire`** (`ir.SCRIPT_EVENTS`: focus, collide, expire): the script SSX 3 runs when the instance's node
  expires (cCounterNode at 0) and pc/tracks runs at a Cracked pane's break. Tricky's slot 4 (its output), for an
  instance whose own chains make a Cracked node or a Counter.
- **A behaviour `cracked`** `{instance, covers, strength, source}`: a provenance id with a mesh record of hits
  `"behaviour"`, at most one cover (the solid instance its break removes, whose landings stand for its contacts;
  TRICKY.md §20.6) and the strength (km/h of impact, a float word > 0). Compiled into the behaviour member
  (COMPILER.md §17).
- **Scripts** also take `MakeMeshAnim` and `MakeCounter` (wscript.py's fields), and `Signal` 500-502 (a Counter's).

## 21. Schema 1.10: Showoff's race, the pickups (round T5F)

`ir.py` writes 1.10.0 when `race_freestyle.json` or a `pickup` behaviour is present, else the older version (older
IRs stay byte-identical). Importer 15 fills both for Tricky (FREESTYLE.md).

- **`race_freestyle.json`** (chunk class `sim`): the race the freestyle world runs, in `race.json`'s form (track paths,
  AI paths, reset volumes, checkpoints, rules), with its own `starts` (six lanes: `index`, `track_path`, `pos` and
  `dir` as hex f32 words). Tricky's world loader reads `<world>.sop` in place of the AIP in Showoff (0x25F0B4), so
  the paths, lanes and race-line events are the SOP's. `checkpoints` are Showoff's time gates (SOP race-line event
  11: `distance_left`, `time_bonus` in seconds); `rules.time_limit` is Showoff's clock (1/100 s, 0 none: untimed);
  `rules.lap_marker` the SOP's lap marker (event 12) where it has one. The validator runs `race.json`'s checks on the
  chunk with its lanes in place of the IR's starts (`check_race_freestyle`).
- **A `pickup` behaviour**: `instance` (the drawn object), `centre` / `axes` (its box: the object's box plus
  `FORCE_MARGIN`, as a force's), `value` (hex f32: the trick multiplier), `dead` (the hit makes the object dead:
  hidden, no collision), `source` (the hit effect). Tricky's trick-multiplier gems (effect record 14).

## 22. Schema 1.11: the sounds chunk (rounds R2C / R2C2, importer 16)

- `sounds.bin`: an EA BNKl version 5 bank (header, the patch offset table, `PT` patches, the PS-ADPCM samples in the
  sound-memory section; no IOP section), the source bank's patches the world uses, its numbering kept.
- `sounds.json`: `bank` (the source bank's name), `patches` (the patch numbers kept), `world` {`radius` (f32 hex,
  m), `history` (frames)}, `hit` {`camera_range` (f32 hex, m), `history`, `speeds` [4] (cm/s), `volumes` [4]},
  `scripts` {sound id: record count}, `hits` [{`instance` (provenance id), `patch`}].
- Script sounds are in scripts.json as `PlayAudio` calls (SoundId = patch | frames << 8). validate.py checks that the
  bank is a BNKl version 5 bank whose sizes add up, that its patches are the ones listed, and that every hit names an
  IR instance and a listed patch.
- The source's sounds are read from the user's disc at convert time: the IR is the user's, never committed.

## 23. Schema 1.12: the crowds chunk, the ambient emitters (round R2D, importer 17)

Written when `crowds.json` or `sounds_banks.bin` is present (else 1.11 or older, unchanged).
- **crowds.json** (kind `crowds`, class render; TRICKY.md 22.6): `textures` (16 IR image texture indices: CROWD.SSH's
  cd00-cd15), `frames` (4 x 16 image indices), `pause` (7 thresholds over rand & 0xFF), `period` (frames between
  updates), `range` (f32 hex, cm), `offset`, `mask` (the excitement's (reaction + offset) & mask), `materials` (the
  crowd models' material indices, bound to `textures[frames[0][k]]`, blend cutout), `instances` ([{instance, rows,
  cols}], rows x cols = 16). Validator: 16 image textures, the table shapes, the instances known.
- **sounds.json** gains `emitters` ([{instance, type 0 sphere / 1 ellipsoid, sound {bank course / crowd / swap, patch,
  swap (the swap bank's index), id (Tricky's sound id)}, offset, radii, axis (f32 hex x 3 each, cm), class 0-5}]),
  `banks` ([{role crowd / swap, name, offset, size, patches}] into sounds_banks.bin) and `ambient` ({slots 40, fade,
  scale}: f32 hex, from the ELF). Validator: each bank a BNKl version 5 bank with the listed patches, at most one
  crowd bank, every emitter's instance, bank and patch known.
- **sounds_banks.bin** (kind `blob`, class audio): the crowd bank's used patches (a subset, Tricky's numbering kept)
  and each swap bank whole (one patch, its samples in main memory), 16-byte aligned.

## 24. Schema 1.13: Showoff's medal thresholds (round T5F4, importer 18)

`ir.py` writes 1.13.0 when `race_freestyle.json`'s rules have `medals` (before 1.12's test: a crowd course with medals
is 1.13), else the older version (older IRs stay byte-identical). Importer 18 fills it for Tricky (FREESTYLE.md 7.2,
8.2).

- **`race_freestyle.json` `rules.medals`**: `[gold, silver, bronze]`, the least score (points, ints) of each medal in
  Showoff, gold >= silver >= bronze > 0 (the validator, `check_race_freestyle`). Tricky's medal routine (SLUS_203.26
  0x16baa8, run by 0x114024 in game modes 3 / 5) gives the first medal whose value the score reaches; the values are
  the row of the table at 0x335370 for the course (8 rows: course, gold, silver, bronze; found by 0x16ba60), and for
  Pipedream (course 6) three constants in the routine's code (score > 799,999 / 499,999 / 249,999: carried as
  800,000 / 500,000 / 250,000). `worldconf.showoff_medals` reads both from the user's executable (sha256 checked;
  the code's `li` / `lui` / `ori` words checked before their immediates are read). A course with neither (Untracked,
  the Trick Tutorial) has no `medals`: Tricky's lookup would give it the last row (Alaska's) by its fallback, and the
  port runs Untracked as SSX 3's jam (FREESTYLE.md 7.3). Provenance: `freestyle_medals` (the table's or the routine's
  site, the evidence).

## 25. Schema 1.14: the forces as Tricky tests them (round R2E, importer 19)

Written when a force carries `test` (else 1.13 or older, unchanged). TRICKY.md 23.
- **behaviours.json**, a `force` (Boost, LapBoost, ZBoost, TubeEndBoost) gains:
  - `test`: `sphere_box` (the object's collision method 2), `sphere_mesh` (method 1) or `bounds` (LapBoost: the
    world boxes alone). A force of another method is not written (none on the disc: TRICKY.md 23.1);
  - `world_box`: 6 f32 hex (min, max), the PBD instance's box, which stands for the object's world box in Tricky's
    sweep-and-prune;
  - `tris` (a `sphere_mesh` force only): the object's mesh in world space, 9 f32 hex per triangle (the instance matrix
    applied in double precision, as for the reset volumes' meshes).

  The force's own box is the object's box with no margin: importer 18's `FORCE_MARGIN` (150 cm, square) and
  ZBoost's column up to the target height are gone. The pickups keep their 150 cm (`PICKUP_MARGIN`).
- Validator: `test` one of the three, `bounds` exactly for a LapBoost force; `world_box` min <= max; `tris` (at least
  one) exactly for `sphere_mesh`.

## 26. Schema 1.15: the particles chunk (round R2F, importer 20)

Written when the importer finds emitter records (every Tricky world). Otherwise the schema is 1.14 or older,
unchanged. See TRICKY.md 24.
- **particles.json** (render) holds:
  - `images`: {name, width, height, offset, size} into particles.bin.
  - `emitters`: {data: the 0xCC parameter bytes as hex (SSX 3's tParticleData without SizeFinal and the flipbook),
    image, blend: one of add / alpha / darken / modulate / subtract / opaque / none / inverse / brighten, source}.
  - `fires`: {emitter, delay in 60 Hz frames, optional `at` (16 f32 hex: the PBD matrix of an instance the IR leaves
    out), optional `target` (an IR instance id)}.
  - `instances`: {instance, event: start / pickup / hit, fire}.
- **particles.bin** (render) holds the used PARTICLE.SSH images as RGBA8 with PS2 alpha.
- **behaviours.json's scripts** may carry `PlayAudio` calls whose SoundId has bit 0x40000000. Such a call is fire
  (SoundId & 0x3FFFFFFF), not a sound.
- **Validator:**
  - images lie inside the blob;
  - each emitter has 0xCC bytes, a valid image and a known blend;
  - each fire has a valid emitter, delay, `at` and `target`;
  - each row has a known instance, event and fire;
  - every marked PlayAudio names a fire.

## 27. Schema 1.20: rider_rules reset_in_place and path_scoring (rounds R4 / R4B, importer 25)

`manifest.rider_rules` (1.4) gains two bools, each SSX 3's rule when absent (true):
- `reset_in_place` (false: a reset lands ahead along the rider's AI path by its speed x 0.8 s, on the source's reset
  path and point; Tricky 0x118f10 / 0x118c08 / 0x196758, TRICKY.md §27.3);
- `path_scoring` (false: the AI path switch scores by distance and, for a computer, the path's weight, instead of
  cComputer::scorePath; Tricky 0x118830, TRICKY.md §27.4).

`ir.py` writes 1.20.0 when the manifest's `rider_rules` has either key (before 1.19's), else the older version (older
IRs stay byte-identical; 1.16 and 1.18 are unused: round R4's numbers before R2G and R2H landed). Importer 25 writes
both keys for every Tricky world **held true** (SSX 3's rules; round R4B: Merqury's passive race, TRICKY.md §27.6), with
the evidence in the provenance (`rider_rules`: `elf:0x118f10`, `elf:0x118830`), and decodes the jump events' argument
(TRICKY.md §27.2): the IR's `jump` events hold SSX 3's jump word (km/h << 4 | the two trick bits), as before in form.

## 28. Schema 1.17: the pickups as Tricky tests them (round R2G, importer 22)

Written when a pickup carries `test` (else 1.15 or older, unchanged). TRICKY.md 25.3.
- **behaviours.json**, a `pickup` of a box object (collision method 2: every gem on the disc) gains:
  - `test`: `sphere_box`, Tricky's static-object hit: the rider's body box overlaps `world_box`, and its sphere
    reaches the box (`centre` / `axes`) through a face;
  - `world_box`: 6 f32 hex (min, max), the PBD instance's box.

  Its `centre` / `axes` are now the gem's own collision box, with no margin. A pickup of another method keeps importer
  15's box grown by `PICKUP_MARGIN` (150 cm), has no `test`, and is listed unsupported.
- Validator: `test` is `sphere_box` and `world_box` has min <= max.

## 29. Schema 1.19: the screens chunk and the boosts' rows (round R2H, importer 24)

Written when the IR has a screens chunk or a boost row (else 1.17 or older, unchanged; 1.18 unused).
TRICKY.md 26.
- **screens.json** (render): `flags`, `movies`, `video`.
  - A flag: `instance`, `source`, `end` (0: column 0 still, 1: column 7), `rate` (f32 hex, cycles a 60 Hz frame; null:
    Tricky's random pick), `amp` (f32 hex, node space, already divided by `draw_x`; null: the random pick), `draw_x`
    (f32 hex, the node's x scale, 0x144938's max(scale x, 1) x 250), `life` (60 Hz frames, 0 none), `rows` (2 x 8
    points, 24 f32 hex each: the grid in the node's space), `uvs` (2 x 16 f32 hex), `matrix` (16 f32 hex, row vectors:
    the instance's rows times the draw scale), `rgba` (8 hex digits, the vertex colour baked for the normal (1, 0, 0)).
  - A movie: `instance`, `source`. Its model has at most 4 materials (the stream's block holds four).
  - `video` (null without a movie): `source` (the disc path), `width` 128, `height` 64, `rate` 15, `frames`, `loop`.
- **screens.bin** (render): the video's frames, `frames` x 128 x 64 u16 (the PS2's 5551, A bit set; 0 transparent),
  decoded at convert time from the user's disc. Never in git (it is game data).
- **particles.json**: an `instances` row may have event `boost` (a type-17 / 18 hit chain's emitters) and a `box`:
  `centre`, `axes`, `test` `sphere_box`, `world_box` (6 f32 hex), as R2G's pickups (§28).
- Validator: grid and texture-coordinate sizes, `end` 0 or 1, `life` >= 0, the colour, a movie's instance in the IR,
  the video 128 x 64 with `frames` matching screens.bin; a boost row's box.

## 30. Schema 1.21: the speed and trick boosts as pickups (round R5, importer 26)

Written when a pickup has an `effect` or the manifest's rider_rules has `powerup_keeps_top_speed` (else 1.20 or older,
unchanged). TRICKY.md 28.
- **behaviours.json:** a `pickup` may have `effect`: `trick_multiplier` (the gem, record 14; also when absent),
  `speed_boost` (record 17) or `trick_boost` (record 18). For a boost, `value` is the time in s (5 / 15; Aloha and
  Snowdream 3 / 10); `dead`, `centre`, `axes`, `test` and `world_box` as a gem's (§28).
- **The manifest's rider_rules:** `powerup_keeps_top_speed` (bool; true, SSX 3's rule, when absent): false rides a
  speed power-up at a full boost's top speed (Tricky's 0x1179a4).
- **particles.json:** a boost's emitters are `pickup` rows (fired by the pickup's hit). §29's `boost` rows with a
  `box` stay valid in an older IR, but compiler 26 refuses them (reimport).
- Validator: `effect` among the three.

## 31. Schema 1.22: manifest catch_up, the source game's AI catch-up (round R4C, importer 27)

`manifest.catch_up` (optional): `{"rule": "tricky", "early": f32 hex, "offset": f32 hex}`. Present, the computers' time
warp follows the source game's catch-up instead of SSX 3's rubber band (cComputer::setupWarp); `rule` names the rule
(`ir.CATCHUP_RULES`: Tricky's only), `early` and `offset` are the course's two values (cm): the human's best progress
below `early` changes the thresholds, `offset` x a difficulty factor is added to them (TRICKY.md §29.2). Absent: SSX
3's rubber band. `validate.py` checks the keys, the rule and the two floats (`early` >= 0).

`ir.py` writes 1.22.0 when the manifest has `catch_up` (before 1.21's), else the older version (older IRs stay
byte-identical). Importer 27 writes it for every Tricky world from the course's index (the course
table 0x332f28, `COURSE`) and 0x115100's cases (`CATCHUP`; 0, 0 for Pipedream, Untracked and the Trick Tutorial),
with the site in the provenance (`catch_up`: `elf:0x115100`, the course and the jump table 0x3650e0).

## 32. Schema 1.23: rider rule rail_body_spheres (round R4D, importer 28)

`manifest.rider_rules.rail_body_spheres` (bool, optional; §14's rules): true or absent, SSX 3's railslide tests world
objects with the rider's body spheres (sphere mask 22, cRailslideMotion::resolve); false, with the board spheres its
terrain test uses (mask 3), as Tricky's rail step does for both tests (0x10c000; TRICKY.md §30.2). `validate.py`
checks it with the other rules (`ir.RIDER_RULES`).

`ir.py` writes 1.23.0 when rider_rules has `rail_body_spheres` (before 1.22's), else the older version (older IRs stay
byte-identical). Importer 28 writes it false for every Tricky world, with the site in the provenance
(`elf:0x10c000`); reset_in_place and path_scoring (§27) stay true, held (TRICKY.md §30.5).
Importer 28 also emits a MeshAnim with a start velocity (TRICKY.md §30.4): the script's MakeMeshAnim carries `VelX`,
`VelY`, `VelZ` (the velocity turned by the target's matrix, x VelScale) and `VelScale` 0 (no schema change: the call's
arguments are the wscript's own).

## 33. No schema change: the crowd bank keeps the cheer patches (round R2I, importer 29)

The sounds chunk is unchanged (1.23). With importer 29 a course with crowd emitters lists, in its crowd bank entry
(`banks`, role `crowd`), the patches CROWD.INF's GLOBAL cheers play as well as the emitters' loops (TRICKY.md 31.2:
each `.eam`'s program change, 16 / 17 / 18 on the disc), and the bank in `sounds_banks.bin` carries them; the
provenance's sounds entry lists them as `cheers`. A runtime reads them through the crowd system, not by id.

## 34. Schema 1.24: a pickup's box on its animated part (round T5F6, importer 31)

A `pickup` behaviour whose instance's model has an animated node (Tricky's AnimObject: a snowflake's object 1 turns
about z, a turn per 2 s) adds three members; without them the record is 1.23's:

- `part` (int): the model node whose live matrix carries the box (Tricky's part index of its per-object test).
- `part_box` (6 x hex f32): that part's box, min / max, in the node's own frame.
- `spin_box` (6 x hex f32): the world cube Tricky pairs riders with while the part turns (its broad phase, 0x25bc00:
  an animated object's box is the min / max of its box's offsets about the position, every axis, so any turn fits).

The schema is written as 1.24.0 when any pickup has `part`. validate.py checks the node index against the model, both
boxes ordered (min <= max) and the world box inside the spin box. TRICKY.md 32.

## 35. No schema change: blend by Tricky's draw lists (round T5F6B, importer 32)

The Tricky importer writes a material with flag 0x40000 as `translucent` (Tricky's depth-sorted list 2) and 0x20000
as `cutout` (list 1); both were `cutout` (TRICKY.md 33.1). `hidden` keeps its meaning (not drawn): from compiler 32 it
holds for a shatter twin too (COMPILER.md 32). IR 1.24 is unchanged.

## 37. Schema 1.29: the lens chunk (round R2K, importer 37)

An optional render chunk, `lens.json` with its blob `lens.bin`: Tricky's per-light LensFX (TRICKY.md 38). Without it
the IR is as before, and so is its schema.

- `types`: one entry per light type, `flag` (0x10 / 0x20 / 0x40), `radius` and `pull` (hex f32, cm).
- `sprites` (1 to 4): `quarter` ([x, y] halves of the image), `alpha`, `base`, `gain` (hex f32; half size = radius x
  (base + gain x k^4)) and `spin` (bool: turned by the screen x).
- `per_view` (1 to 32), `sample` ([w, h] pixels, 1 to 64), `max_depth` (hex f32, the view depth limit).
- `image`: `name`, `width`, `height`; `lens.bin` holds its RGBA8 pixels (PS2 alpha 0 .. 0x80), w x h x 4 bytes.
- `lights`: `source`, `type` (one of the types' flags), `pos` (3 x hex f32) and `colour` (3 x hex f32, the light's
  colour times its +8; the member normalises it).

The schema is written as 1.29.0 when the chunk is present. validate.py (`check_lens`) checks the blob's size, the
types (unique flags, finite radius > 0), the sprites, the limits and every light's type and values.

## 38. Schema 1.30: a collide record's `report` (rounds T5F9 / T5F10, importer 38)

- `report` (bool, optional) on a mesh, box or spheres record: hits on its walls and ride surfaces also run the
  instance's collide script (SSX 3's surface flag 2 beside the wall bit; COMPILER.md 35.1).
- The Tricky importer writes it for solid objects whose hit chain translates (TRICKY.md 37.2).
- validate_obj.py reports an error unless it is `true`. The schema is written as 1.30.0 when any record has it; such
  an IR may hold 1.29's lens chunk too.
- 1.25-1.27 belong to other rounds. 1.28 was this change's number in round T5F9, before round T5F10 rebased it after
  R2K's 1.29; it is not written.
- validate.py's race-chunk check reads the schema as numbers (>= 1.2): its old prefix test missed 1.30.
- No schema change for:
  - a hit chain's steps after a wait: a MakeDebounce in the collide script plus the owner's expire binding (TRICKY.md
    37.1);
  - the carriers' places: the IR's model nodes already hold the matrices (COMPILER.md 35.2).

## 39. No schema change: importer 39 (round T5F11)

- The IR stays 1.30. The brief's 1.31 is not written (round T5F12's ramps take 1.32).
- A chain's event record (21): its records go into the instance's collide script like any other step (TRICKY.md
  39.1).
- A record whose users' hit chains clear their solid bit at once: its parts have `wall: false` and keep `report`
  (TRICKY.md 39.2).
- A box record's one surface on each model node is the compiler's (COMPILER.md 36).

## 40. No schema change: compiler 40 (round T5F12)

- The IR stays 1.30 and the importer at 39; the brief's 1.32 is not written. An animated instance's record in its
  model's node order and its box over its animation's poses are the compiler's, from the IR's own models, `anim`
  channels and `anim_time` (COMPILER.md 37, TRICKY.md 40).

## 41. Schema 1.32: a reset volume's `test` (round T5F15, importer 42)

- `test` (string, optional) on a race chunk reset volume: `position` (the default: the rider's position inside the
  box, and within `reach` of a triangle when `tris` is present), `sphere_mesh` or `sphere_box` (Tricky's static-object
  test with its rider body; TRICKY.md 42).
  - `sphere_mesh`: `tris` (9 floats each, world space, wound so that (b - a) x (c - a) is the front's normal) and
    `sided` (1: one-sided, the front only; 2: two-sided); no `reach`.
  - `sphere_box`: `obox` {`centre` (3), `axes` (3 unit vectors), `half` (3, >= 0: a plane's thickness may be 0)};
    no `tris`.
  - Both: `centre` / `axes` are the object's world box (axis-aligned), the pairing box.
- validate.py checks those forms. The schema is written as 1.32.0 when any volume has `test`; such an IR may hold
  1.30's `report` and 1.29's lens chunk too. 1.31 is not written (it was reserved for round T5F14, which made no
  schema change).
- The Tricky importer writes `test` for every reset object of method 1 (mesh) or 2 (box); sphere bodies (method 3)
  stay `position`.

## 42. Schema 1.33: a force's `random`, rider rule `reset_nearest_path` (round T7D, OG importer 4)

- `random` (3 hex floats, a unit vector, optional) on a force: SSX (2000)'s RandomBoost (OG.md 15.3). At a rider's
  first contact its direction is drawn per axis between `dir` and `random` and normalised; the draw holds while the
  rider stays in contact. Not with `lap`, `exits` or `z_target` (validate.py).
- `reset_nearest_path` (rider_rules, boolean; SSX 3's rule is true, absent): false = a reset keeps the rider's own AI
  path at its own path position, moved past a jump zone or to a reset zone's end / start (SSX 2000's 0x1071f0); not
  with `reset_in_place` false (Tricky's lead and path switch). Evidence in provenance as every rule (14.1).
- `ir.py` writes 1.33.0 when either is present, else the older version (the Tricky IRs stay byte-identical).

## 43. Schema 1.34: rider rule `reset_from_rest` (round T7E, OG importer 5)

- `reset_from_rest` (rider_rules, boolean; SSX 3's rule is true, absent): false = a reset rider resumes at 833.33
  cm/s (30 km/h) along its AI path's horizontal direction at its path position, its vertical speed kept (SSX 2000's
  0x1071f0, gp-32432; OG.md 16.3). Evidence in provenance as every rule (14.1).
- No schema change for SSX 2000's animated meshes (OG.md 16.1): a model with an animated mesh has one node per mesh,
  each with its `matrix` (the rest pose) and its `anim` (11.1, 1.7's form); its start chains are the scripts chunk
  (18) through Tricky's translation.
- `ir.py` writes 1.34.0 when the rule is present, else the older version (the Tricky IRs stay byte-identical).

## 44. Schema 1.35: a toggle's `delay` and `script` (round T7F, OG importer 6)

- `delay` (a toggle, optional; f32 seconds as hex, 0 < delay <= 600, not on an `anim` toggle): the group's actions
  apply that long after its first hit, not at once (SSX 2000's effect player sleeping in a wait record before its
  State 2; OG.md 17.1). The runtime counts it as SSX 2000 does (f32 countdown of 1/60 s a tick: 121 ticks for 2.0).
- `script` (a toggle, optional; an index into scripts.json's `scripts`): a script run once when the group starts (its
  first hit), as SSX 2000's apply record runs the applied effect at once (OG.md 17.2). It is not bound to an instance;
  its calls name their instances (`{"instance": N}`).
- `ir.py` writes 1.35.0 when a toggle has either, else the older version (every Tricky IR and 7 of the 9 OG IRs stay
  byte-identical); `validate.py` checks both.

## 45. Schema 1.36: sounds' `box_hits` and the world `vanish` (round T7H, OG importer 9)

- **`world.vanish`** (sounds.json, optional; f32 m as hex): the world sounds' second distance, SSX 3's `mVanish`
  (the Dist2Vol fall-off range). With `radius` 0 there is no cut-off (SSX 2000's record 7: one distance, 100 m;
  OG.md 19.2). Without it, `radius` serves both, as before.
- **`box_hits`** (sounds.json, optional; sorted by owner, at, patch). Each entry has:
  - `owner`: the hit object's provenance id;
  - `at`: the instance the sound plays at;
  - `patch`: a patch of the course bank;
  - `once` (bool) and `frames` (0..36,000, the Debounce hold-back; not both);
  - `pos` (3 hex: where it plays);
  - `centre` and `axes` (3 x 3 hex): the trigger box, where a point is inside when |d . a| <= a . a for each axis.

  A rider entering the box plays the sound by SSX 2000's rules (OG.md 19.2).
- `ir.py` writes 1.36.0 when either is present. Every Tricky IR stays byte-identical. `validate.py` checks the
  patch against the bank, the bounds and the hex vectors.

## 46. Schema 1.37: a toggle trigger's `speed_min` / `speed_max` (round T7H, OG importer 10)

- **`speed_min` / `speed_max`** (a toggle's trigger box, optional; f32 cm/s as hex, 0 < speed < 100,000; not on an
  `anim` toggle): a rider meets the trigger only at that speed or faster / slower, measured as the length of its
  velocity. This is SSX 2000's speed test (record 4, OG.md 19.4); Mesa's rolling pipes use `speed_min` 2,083.33
  (75 km/h).
- `ir.py` writes 1.37.0 when a trigger has either (Mesa and Merquery). Every Tricky IR stays byte-identical.
  `validate.py` checks the range.

## 47. Schema 1.38: particles' `boxes`, `tests` and `snowfall` (round T7P, OG importers 11 and 13)

- **`boxes`** (particles.json, optional): SSX 2000's hit-only triggers (no IR instance) whose hit chains start
  emitters. Each has `owner` (the trigger's provenance id), `centre` and `axes` (3 / 3 x 3 hex: a point is inside
  when |d . a| <= a . a for each axis, as `box_hits`), `once` (the chain makes its owner dead or holds a pickup) and
  `name`.
- **Box rows**: an `instances` row with `event` `box`, `box` (an index) and no `instance`. Its fire names a `target`
  or carries `at` (never the box: a trigger has no handle). An optional `test` indexes `tests`.
- **World rows**: an `instances` row with `event` `world` and only a `fire` (which carries `at`): the start chain's
  emitters of an object the IR leaves out (undrawn, no collision: Snow Dream's `snowspray`), fired once at the
  world's start.
- **`tests`** (optional): SSX 2000's record 4 (OG.md 19.4), one draw per hit for the rows that share it: `kind`
  `speed` (the entering rider's speed) or `random` (a draw in 0..1), `flags` 0 (it fails when the value < the
  measure) or 1 (when the measure < the value; a speed's value in km/h), `value` (hex f32).
- **`snowfall`** (optional): SSX 2000's SnowFallMan (OG.md 22.2): `image`, `blend`, `chance`, `density` (base,
  range), `per_cm3`, `cell` (cm), `cells` (each way), `fade` (cells), `fall` (cm/s, z), `size_a` / `size_b` (base,
  range: half sizes in world cm), `alpha` (1.0 = 0x80), `colour` (RGB), `min_riders_off` and `source`.
- `ir.py` writes 1.38.0 when `boxes`, a `snowfall` or a `world` row is present (every OG course but Warm Up).
  Every Tricky IR stays byte-identical. `validate.py` checks the indices, the hex vectors and the snowfall's ranges.

## 48. Schema 1.41: sky.json's `draw_distance` and `patch_pool` (round T7N, OG importer 14)

- **`draw_distance`** (optional; f32 cm as hex, 10,000 to 1,000,000): the camera's far plane on this track, in place
  of SSX 3's 300 m (the painter's, the algorithms' and MaxFar). SSX 2000's is the in-race far: the course record's
  +0x60, never under 300 m (Pipe Dream, Untracked, Warm Up 400 m; the others 300 m; OG.md 20.9).
  - Provenance `sky_draw`: one {id, src: {evidence, ...}}. OG's src names the course, the record's store and the
    `.sdata` words.
- **`patch_pool`** (optional; int 1 to 65,535): the patches a view draws at most, any LOD, in place of SSX 3's
  per-list caps (900 / 220 / 50 / 75). SSX 2000's is 2,048 (one 0xC000-byte pool of 24-byte records; OG.md 20.9).
  - Provenance `sky_pool`: one {id, src: {evidence, ...}}.
- `ir.py` writes 1.41.0 when sky.json has either key (all 9 OG tracks). Tricky's IRs have neither and stay
  byte-identical. `validate.py` checks the ranges and the provenance.

## 49. Schema 1.42: script args name IR rails; rider rule `response_before_hit_script` (round T7Q, OG importer 16)

- **`{"rail": k}`** (scripts.json, a call's `SplineId`): IR rail k, in place of a compiled id. The compiler writes the
  rail's compiled spline (section 0, its index among the rails the world's modes keep). A call whose rail the world
  leaves out is dropped (counted with the scripts' dropped calls).
  - SSX 2000's SplinePath (record 1, kind 1) becomes `MakeObject` + `AddMultiSpline` (OG.md 24.2). OG's IR rail k is
    the .wdx's spline k (ogobjects writes every spline, grind or not).
  - `validate.py`: the value is exactly {"rail": int} with 0 <= k < the IR's rail count.
- **`rider_rules.response_before_hit_script`** (bool; absent: SSX 3's true): false runs a solid object's collide
  script before the rider's response to the contact, and a soft contact (the node's shouldRebound false: a Roller)
  reacts with the soft rebound's normal speed (0), not the closing speed. SSX 2000's 0x10f6cc / 0x110cb0 (OG.md 24.3).
  The behaviour member's rule BEH_RULE_HIT_SCRIPT_FIRST (COMPILER.md 47).
- `ir.py` writes 1.42.0 when a call names a rail or the rule is present (all 9 OG tracks). Tricky's IRs have neither
  and stay byte-identical.

## 50. Schema 1.43: TrickTrigger boxes and box sounds (round T7T, OG importer 18)

- **`boxes[i].trick`** (particles.json): `{"points": int, "hold": int}` makes the box SSX 2000's TrickTrigger (OG.md
  26.1): a rider in it who lands with `points` more than on entering sets off its fires, then the box holds `hold`
  frames. Never with `once`.
- **`sounds`** (particles.json): `{"patch", "delay", "at"}` (a course-bank patch, frames after the hit, the point as
  3 hex floats). A box row may name `sound` (an index into `sounds`) in place of `fire`, with the row's `test`.
- `validate.py`: `trick` holds the two ints and the box is not `once`; a sound's patch is one of sounds.json's
  patches, its delay < 65,536 and its point 3 hex floats; a row has `fire` or `sound`.
- `ir.py` writes 1.43.0 when particles.json has `sounds` or a box has `trick` (6 of the 9 OG courses). Tricky's IRs
  have neither and stay byte-identical.

## 51. Schema 1.44: rider rule `ground_motion` (round TF, OG importer 19)

- `manifest.json`'s `rider_rules` may hold `ground_motion: false`: a rider's ground contact with an animated mesh
  carries none of the mesh's motion. SSX 2000's contact record (0x21f528..0x21f5d0) holds the type, normal, point,
  instance, surface and id, no velocity; SSX 3 adds the mesh's velocity and spin to the hit
  (cAnimNode::updateIntersectInfo) and rides the rider relative to it (cGroundMotion::setupGroundVectors). The OG
  importer writes it on all 9 courses (provenance `og:SLUS_200.95:elf:0x21f528`).
- `ir.py` writes 1.44.0 when the rule is present. Tricky's IRs do not have it and stay byte-identical.

## 52. Schema 1.45: a hit record's wall parts (round TF2, OG importer 20)

- A `collision.records` entry with `hits: "behaviour"` (IR 1.9) may have parts with `wall: true`, their `bounce` and
  `grip` set: the part is a wall while the object lives, and its hits still go to pc/tracks. SSX 2000's solid Cracked
  panes (Elysium's `dividerglass`) use it: OG answers every contact with such a pane with the hard solid response,
  the breaking one too (OG.md 28.2). Hit parts without `wall` stay bare contacts.
- `ir.py` writes 1.45.0 when one such part exists (Elysium only on the disc). Tricky's hit parts never set `wall`:
  its IRs stay byte-identical.

## 53. Schema 1.46: rider rules `start_lane_by_index` and `moving_ground_board_fx` (round TS, Tricky importer 43)

- `start_lane_by_index` (bool, true when absent): false = rider i of n riders starts on the start list's entry
  i + (6 - n) / 2 with its paths (Tricky's 0x1112f4: a 1v1 on lanes 2 and 3), not SSX 3's start point i. The lanes are
  the `lane` starts in their order (markers.json for a race, race_freestyle.json for a freestyle world).
- `moving_ground_board_fx` (bool, true when absent): false = a ground contact with a ride surface on an animated
  object lays no board trail, wake or spray (Tricky's contact type 2, 0x25c5a0; its spray 0x132704); the surface keeps
  its physics and sound.
- The Tricky importer sets both false on every world, with their evidence in provenance.json's rider_rules;
  `ir.py` writes 1.46.0 when either is present. SSX (2000)'s importer sets neither (OG.md 29).

## 54. Schema 1.47: sounds.json's `force_hits` (round MX2, Tricky importer 44)

- `force_hits` (list, absent when empty): `{"instance": the IR id of a force behaviour's source instance (its
  `instance`), "patch": a patch of the course bank}`, sorted by the source instance. The source game plays the patch
  as a hit sound when a rider's object test reaches the volume (Tricky's boost volumes: 0x25b878 -> 0x13bd40 ->
  0x216c50; TRICKY.md 46.1), by the hits' rules (the `hit` object: camera range, history, volume curve). The patches
  are in the bank subset like the hits'.
- validate.py checks that each names a force behaviour and a patch of the bank, one entry per behaviour. `ir.py`
  writes 1.47.0 when the list is present: the Tricky importer fills it on Tokyo Megaplex (17) and Merqury City (1).

## 55. Schema 1.48: a toggle's `rearm`, a toggle with no actions, the `countdown` behaviour (round OM, OG importer 21)

- A toggle may have `actions` `[]` when it has a `script`: the group only runs its start script (SSX 2000's buttons:
  OG.md 30.3). `rearm` (hex f32 s, 0 < rearm <= 600; not on an anim or delayed toggle): a hit starts the group again
  once that many seconds have passed since its last start (the button's Debounce); without it a group starts once.
- `countdown` (at most one): `{"kind": "countdown", "steps": [{"left": AI ticks 0..180, "script": an index into
  scripts.json}], "instance": the IR id the scripts run on, "source"}`. While SSX 3's countdown runs, the step with the
  least `left` at or over the countdown's ticks left runs its script (unbound, its calls naming their instances); the
  step with `left` 0 runs on the tick the gate opens (SSX 2000's start lights: OG.md 30.4).
- validate.py checks both; `ir.py` writes 1.48.0 when a toggle has `rearm` or no actions or a countdown is present:
  the OG importer writes them on Aloha, Elysium, Megaplex, Mesa and Snow Dream.

## 56. Schema 1.49: scripts.json's `functions` (round TK, Tricky importer 46)

- `functions` (list, absent when empty): `{"name": one of SCRIPT_FUNCTIONS, "script": an index into scripts}`, each
  name once. A global world-script function the game runs by name: `StartlightBegin` at the countdown's start (with
  its first beep, 3 s before GO) and `StartgateOpen` at GO (SSX 3's cGFGateState). Its calls name their instances
  (`{"instance": N}`, never `self`): no instance is bound.
- validate.py checks the schema (1.49 or later), the names, the indices and the instances. `ir.py` writes 1.49.0
  when the list is present: the Tricky importer fills it from the CountDownStart event on the seven worlds with start
  lights (TRICKY.md 47.2).
- Importer 47 maps Tricky's own Rollers (scripts' `roller`) and sets rider rule `response_before_hit_script`
  false (IR 1.42) on every Tricky world (TRICKY.md 47.1); neither needs a schema change.

## 57. Schema 1.50: a countdown step after the gate (round OM2, OG importer 23)

- A `countdown` step's `left` may be below 0: -600..-1, the race ticks after the gate from which the step holds
  (`left` -270: 270 ticks after the go). While the race runs, the step with the least `left` whose ticks have passed
  runs its script on every tick (idempotent, as the countdown's own steps). SSX (2000)'s start lights go off 4.5 s
  after the green (OG.md 31.5): Aloha, Elysium, Megaplex, Merqury, Mesa and Snow Dream.
- validate.py takes -600..180 on 1.50 (0..180 before); `ir.py` writes 1.50.0 when a countdown step has `left` < 0.
- Round OM2's own-hit animations (OG.md 31.4) add no field: their records' `report` (IR 1.30) and collide scripts.

## 58. Schema 1.51: rider rule `roller_solid_to_rider` (round TK, Tricky importer 47)

- `rider_rules.roller_solid_to_rider` (bool; absent: SSX 3's true): false takes an object out of the riders'
  collision once it rolls (a collide script's AddRoller): its first contact keeps its response, the next ones pass,
  as Tricky's Roller does (0x13d6c0, 0x125290; TRICKY.md 47.1). `ir.py` writes 1.51.0 when the key is present; the
  Tricky importer writes it false on every world, with `response_before_hit_script` false.

## 59. Schema 1.52: the crowdboxes chunk (round OM3, OG importer 24)

- `crowdboxes.json` (class `render`): `placers`, each SSX (2000)'s CrowdBox placer (OG.md 32): `placer` its
  instance id (not an IR instance: OG never draws the placer's own model), `matrix` (16 floats, row vectors), `min` /
  `max` (its box: the stands' view test), `row` (the row step, cm: the node's f32 x 100), and `levels`: three lists
  (OG's level 2, level 1, any other level: rows of 4 one-person, 2 two-person and 1 four-person models) of at most 4
  records, each `weight` (the cumulative pick weight of 1000) and `frames` (9 instance ids: the base pose, then 8
  frames of one sequence). Floats are float32 bit patterns in hex, as `crowds.json`'s.
- validate.py: the matrix, box and row step, three levels of at most 4 records, one record at least, 9 frames that
  are IR instances with a model whose parts each have their own material in part order (a frame's meshes are its
  materials: the draw textures mesh 2k and 2k + 1 from slot k's flipbook picks). `ir.py` writes 1.52.0 when the
  chunk is present: Aloha, Elysium, Megaplex, Merqury, Mesa and Snow Dream.
## 60. Schema 1.53: crowdboxes `cars` (round OM4, OG importer 25)

- `crowdboxes.json` gets `cars` (OG.md 33): each SSX (2000)'s leader-following SplinePath (sequence 3) with an
  AnimTexFlip: `car` the owner's instance id (its IR instances, the model's split parts, are IF_HIDDEN: drawn only by
  pc/tracks), `rail` (the IR rail its spline is), `orient` (OG's 0-3), `copies`, `speed` (m/s), `heading` (rad),
  `lead` (cm ahead of the leader) and `gain` (the gap's share a frame), `anim` (`type`, `from`, `to`, `rate`: the
  AnimObject) and `flip` (`start`, below 0 a random frame; `fps`). Floats are float32 bit patterns in hex. A chunk may
  now hold cars without placers.
- validate.py: the owner has IR instances with a model, the rail exists, orientation 0-3, 1-8 copies, the anim type
  0-2. `ir.py` writes 1.53.0 when there are cars: Megaplex only (`octocar_00`).

## 61. Schema 1.54: the `nodes` behaviour, toggles' `ops` (round OM5, OG importer 26)

- A behaviour of kind `nodes` (at most one; OG.md 34): `nodes`, up to 48 effect nodes the simulation runs, each with
  `node` (`counter`: `count` 0..32767, `life` frames, 0 or below none; `boost`: `mode` 0 / 1, `life` frames, `alive`
  (there from the start: its own hit's Boost); `delta` / `anim`: `from`, `to`, `step` (frames, float32 hex; from <
  to, 0 < step) and `once` (true); `timer`: `life`), `instance` (the id its looks run on) and ops `slot3` (its death)
  and, for a Counter, `slot4` (its full count).
- An op is a list: `["make", node, script]`, `["signal", node, signal, arg, script]` (a Counter takes 1-3, a Boost 1,
  an AnimDelta 2; arg float32 hex), `["stop", node, 0 | 1]`, `["arm", trigger]` (a toggle's trigger instance id),
  `["script", script, instance]`, `["wait", seconds, ops]` (the ops after the seconds; non-empty). `script` is an
  index into scripts.json's scripts (unbound, compiled with the toggles' scripts) or null; a script's node or
  instance must resolve to an IR instance.
- A toggle may carry `ops` (one trigger, no actions, script or delay) and, with them, `rearm` -1: armed again only by
  an `arm` op. A force may carry `node`: the index of its Boost (a plain force; each Boost exactly one force).
- validate.py checks the above; `ir.py` writes 1.54.0 when a `nodes` behaviour is there: Megaplex only.

## 62. Schema 1.55: a sounds emitter placed with `at` (round PF1, Tricky importer 51)

- sounds.json's `emitters` may carry `at` (3 float32 hex: a world position, cm) in place of `instance`: the ambient
  emitter of an object the IR leaves out (Tricky's ADL entries on undrawn objects and force volumes: Megaplex's air
  shafts, Alaska's fan-ramp wind, Mesa's waterfall event; TRICKY.md 51). `offset`, `radii`, `axis`, `type`, `class`
  and `sound` are as before; `offset` is from `at`.
- validate.py: an emitter has an IR `instance` or, without one, `at`.
- `ir.py` writes 1.55.0 when an emitter has `at`: Alaska, Megaplex and Mesa. Importer 51's other addition, a left-out
  object's start chain as `world` particle rows, is IR 1.38's (section 47) and needs no schema of its own.
