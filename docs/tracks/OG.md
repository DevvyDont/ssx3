<!-- Published copy of the working note tracks/OG.md (privacy-scrubbed and regenerated): do not edit it here. -->

# SSX (2000)'s track files and the OG importer (round T7A)

*Round T7A, 2026-12-07: PLAN.md step T7, the start. The disc, the formats mapped against Tricky's (TRICKY.md), the
mechanics inventory from the data, and a first slice: `importers/og` writes the IR for a track's terrain, light pages,
sky images and starts, the existing compiler builds it, and the port free-rides it. Fork HEAD b6aad437, workspace
ae6f292. Tags as in TRICKY.md: **[verified]** = checked on the user's SSX (2000) disc (NTSC-U, SLUS_200.95, VER 1.00)
by our decoder, with the evidence; **[ELF]** = read in SLUS_200.95 at the address given; **[I]** = inference. No
reference code was copied (PLAN D7): SSX-Library's OG readers (GlitcherOG/SSX-Library, credited in the fork's
docs/notes/README.md) were read only to know where to look; every layout below was checked on the disc and, where
marked, in the executable. Disc data, IRs and frames stay in `builds/` (gitignored) or scratch.*

The code is `tools/tracks/importers/og/` in the fork (standard library only):

```
python3 -I tools/tracks/importers/og/importer.py (--image "SSX (USA).bin" | --disc DIR) [--track SNOW] CMD
    info | check | survey | import -o DIR
python3 -I tools/tracks/importers/og/selftest.py        # synthetic data only
```

Modules: `disc.py` (the raw MODE2/2352 image, a 2048 ISO or an extracted folder), `bigf.py`, `shps.py` (OG's SHPS
layout; the blocks are read by Tricky's `ssh.py`), `wdx.py`, `wdf.py`, `ogaip.py`, `ogsurfaces.py`, `importer.py`.
Tricky's `refpack.py` and `ssh.py` are shared (the importer appends `importers/tricky` to its path).

## 1. The disc [verified]

- `SSX (USA).bin` is one MODE2/2352 track: 2048 user bytes at +24 of each sector. `disc.py` reads it in place; the
  extraction (round T7A, scratch script) put the 128 files in `builds/ssx2000/` with `MANIFEST.txt` (sha256, size,
  LBA per file).
- `SYSTEM.CNF`: BOOT2 `SLUS_200.95`, VER `1.00`. The executable's sha256 is `899a586a...`; the importer refuses any
  other serial / VER, and a track archive whose sha256 it does not know (`--any-revision` overrides, named in
  `unsupported`).
- **Tracks:** `DATA/MODELS/<BIG>.BIG`, one per track: ALOHA (aloha_ice_jam), ELYSIUM (elysium_alps), MEGAPLEX
  (tokyo_megaplex), MERQUERY (merquery_city), MESA (mesablanca), PIPE (pipedream), SNOW (snowdream), UNTRACK
  (untracked), WARMUP (warmup). The front end's world is `DATA/FEART/TRACK/BXFE3D.*` (loose files, not a BIG).
- **Titles** [ELF: the track table's strings, file 0x1b06c0..]: Snow Dream, Mesa Blanca, Pipe Dream, Tokyo Megaplex,
  Elysium Alps, Aloha Ice Jam, Merquery City, Untracked. The table also names two tracks that are not on the disc,
  "Ramstein Blitzschlag" and "Big Air Dome". ~~Warmup has no entry there~~ Round T7C: it is entry 10, "Warm Up"
  (0x2c4648, in .sdata; §14.1), so the importer's "Warmup" differs from the game's (Q-OG4).
- Other per-track data on the disc: cameras `DATA/CAMERA/<8 letters>.CAM / .CM2`, audio `DATA/AUDIO/*.BIG`, music
  `DATA/CONFIG/MUSIC.INF` + `MUSICMAP.INF`; not read this round.

## 2. The archive: BIGF [verified, check]

- `BIGF`, a u32 size field, u32 BE member count, u32 BE header length, then per member u32 BE offset, u32 BE size and
  a NUL-terminated name (`data/models/snowdream.aip`). 11 members per track; the first at 0x200 (0x180 on Warmup),
  members 0x80-aligned with zero padding; the last ends at the file's end.
- The size field matches neither the file size nor anything else read (`0x0BC13600` LE on Snow, file 3,588,869):
  kept raw, unused by the importer [I: an exporter leftover].
- **Every member is one whole RefPack stream** (check). Members: `.aip .map .wfx .wds .wdx .wdf .wdr`, `l.ssh`
  (light pages), `.ssh`, `_sky.mdr`, `_sky.ssh`.
- **Check:** the archive rebuilt from its table and members is byte-identical (all 9).
- **Against Tricky:** Tricky's tracks are COFB (`0xC0FB`, u24 fields); OG's are EA's plain BIGF. **changed**.

## 3. Textures: SHPS "GIMX" [verified, check]

- The shape blocks are Tricky's (TRICKY.md §2): PAL8 images (type 2) with a 0x21 palette (256 x 1, 32-bit), RGB32
  light pages (type 5, 128 x 128), every flags word 0 (linear texels, no mips). Tricky's `ssh.read` reads all 27 OG
  files.
- **Palettes are in index order**, as Tricky's: looked up directly, 36 of 38 (Snow) and 39 of 40 (Pipe) images are
  smoother than with the CLUT bit-3 / bit-4 swap.
- **Layout differences (changed):** the creator is `GIMX` (Tricky: `G278`); names are not unique (`obj `, `plr `,
  `lmap`), so shapes go by index; no 0x70 long-name block; an odd table (16 + 8n bytes, n odd) is followed by
  `Buy ERTS`; shapes follow each other with no padding. `shps.write` reproduces all 27 files byte for byte (check).
- Sizes: 8-256 px images (most 128 or 64); light pages always 128 x 128.

## 4. The world index `.wdx` [verified, check; ELF 0x221eb0-0x221f1c]

The world loader (0x221a30..0x2220b8: it formats `|data/models/%s.wdx` ... `%sl.ssh` at rodata 0x2bdfc0..0x2be0a0,
loads each, and sets the table pointers) gives the layout, and every track's file closes on it exactly:

| Off | Field | Snow Dream | ELF |
|---|---|---|---|
| 0x00 | f32 version, f32, i32 revision | 9.71, 0.03, 11 | 0x221eb4: compared with 9.71 |
| 0x0C | f32[3] min, f32[3] max (cm) | (-20000, -150000, -108165) .. (136200, 44185, -3391) | |
| 0x24 | i32 cell size, rows, columns | 10000, 16, 20 | 0x221ec4 / 0x221ebc |
| 0x30 | i32 models, materials, effect slots, splines | 1506, 188, 5, 86 | 0x221ecc / 0x221ee0 / 0x221ed8 |
| 0x40 | u16 x 4; 0x42 = the sub-grid side | 25, **4**, 8, 0xFFFF | 0x221fa4: side squared per cell |
| 0x48 | models: (u32 .wdr offset, u32 size) | 1,506 | 0x222060: the offset becomes a pointer |
| | grid: rows x columns (u32 .wdf offset, u32 size) | 320 cells, 114 used | 0x221f88: size 0 = empty |
| | 20-byte records (count at 0x38) | 5 | 0x221f00 |
| | materials: u32 flags, u16 texture, u16, u32 colour | 188 | 0x221f0c (12 bytes) |
| | splines: 52 bytes | 86 | |

- **Materials:** the texture is a `.ssh` shape index (every track: max = shapes - 1); flags 64 / 97 / 72 / 81 /
  105; the u16 is 0xFFFF but on a few (small numbers [I: a flipbook]); the colour is 0x80808080. **new** (Tricky's
  patches name an image directly).
- Check: re-encodes byte-identical on all 9 and on BXFE3D.WDX.

## 5. The world chunks `.wdf` [verified, check; ELF 0x21b4f0, 0x21e398-0x21e46c]

### 5.1 The chunk

Each used grid cell's chunk (0x21b4f0 sets the cell's pointers from it):

| Off | Field |
|---|---|
| 0x00 | f32[3] centre, f32[3] min, f32[3] max (the cell's box) |
| 0x24 | i16 instances, patches, lights, spline segments, list entries, i16 -1 |
| 0x30 | side x side sub-cells of 48 bytes (+14: the first list entry of its patches, 0x21e398) |
| | the list: entries x (u16, u16); the second u16 is a patch index in the chunk (0x21e3c0) |
| | zeros to the next 16-byte boundary of the chunk (0x21b528: `(x + 63) & -16`) |
| | instances x 0x110, patches x 0x1C0, spline segments x 0x80, lights x 0x58 |

- The grid's size is only tested against 0 (0x221f88). It is the chunk's length rounded to 16 bytes, either way when
  the length is an odd multiple of 8 (a chunk with an odd light count), so the gap to the next chunk (zeros) is kept
  raw. **Check:** the chunks tile each file; rebuilt (headers, raw tables, re-encoded patches, gaps) all 9 are
  byte-identical.
- Light records are 0x58: u32 2, colours, a unit direction, a position, a box, 1.0, 1, 1e-4, 0 [verified: data; the
  fields' use not read]. Tricky's are 0x5C.
- **Against Tricky:** Tricky's PBD keeps one flat table per kind plus the LTG grid; OG keeps the tables per grid cell
  with the sub-cell lists inside. **changed** (the importer flattens it).

### 5.2 The patch (0x1C0)

| Off | Field | Against Tricky's (TRICKY.md §3.2) |
|---|---|---|
| 0x000 | f32[4] light rectangle (u, v, du, dv); du = dv = 1/16 (check) | same |
| 0x010 | 4 x f32[4] corner UVs (u, v, 1, 1) | same |
| 0x050 | 16 x f32[4] power-basis coefficients | **same basis**: the corners evaluate within 0.016 cm (check, all 9) |
| 0x150 | 4 x f32[4] corners P(0,0), P(0,1), P(1,0), P(1,1) | moved (Tricky: 0x168, after the box) |
| 0x190 | f32[4] min, f32[4] max | moved, 4 wide [ELF 0x21e3f0-0x21e46c: the collision walk's box test] |
| 0x1B0 | u32 material (a .wdx material) | changed (Tricky: u16 direct image) |
| 0x1B4 | u32 light page (a `l.ssh` shape) | widened |
| 0x1B8 | u32 surface | Tricky's +0x1A8; 17 skipped by the collision walk [ELF 0x21e3d8] |
| 0x1BC | u32 0xFFFFFFFF (check) | |

- Units and axes: cm, Z up (the lanes stand on the patches, §6; Snow Dream drops 1 km over 1.9 km).
- **The light pages pair with (s, t) as Tricky's and SSX 3's do, with the half-texel inset** [verified: the seam
  test of TRICKY.md §3.4 on OG's shared edges]: Snow Dream mean difference 39.7 stored, **5.2 inset**, 55.4 / 63.8
  transposed; Warmup 35.6 / **5.0**. So the importer writes Tricky's inset.
- Light pages look like Tricky's: small warm RGB (Snow mean 48 / 19 / 0) anti-correlated with alpha (68..255), so
  the port uses Tricky's / SSX 3's subtractive blend [I; for the PCSX2 sign-off].

## 6. Paths and starts `.aip` [verified, check]

| Off | Field |
|---|---|
| 0x00 | u32 race lines, u32 AI paths, u32 (0; 4 on Untracked) |
| 0x0C | u32[8] the start list: an AI path per lane (8 lanes on every track) |
| 0x2C | the race lines, then the AI paths, one record form: |
| | u32 / f32 word, u32 points, u32 events, f32[3] start, f32[6] box |
| | points x f32[4] (unit direction, length cm); events x (i32 type, i32 value, f32 from, f32 to) |

- The word: on a race line an f32, the distance to the finish [verified on Snow: line k's = line k-1's minus line
  k-1's length, 279,046 -> 184,366 -> 88,910]; on an AI path a small u32 (50 and 100 most often) [I: Tricky's AI
  path parameter].
- **Check:** all 9 close exactly and re-encode byte-identical.
- **The lanes:** about 1-2 m apart at the gate. Heights above the terrain (check, cm): within 5 on Aloha, Elysium,
  Megaplex, Merquery, Pipe, Snow, Warmup; Mesa 9-22; Untracked's lanes 0-1 stand 5.5 m up and 2-3 sit 0.3-0.4 m
  under the patches [I: on a start structure, an instance not imported yet]. The game drops the rider to the
  ground (`lane start -1 cm above the ground` on Snow).
- **Against Tricky (changed):** Tricky's .aip has a 0x0A0A0A0A header, two groups, 7 u32 parameters per path, and its
  race lines in group B; OG has one record form and 8 lanes (Tricky 6). The importer uses lanes 0-5 (Q-OG2).
- Event types on the disc (counts on all 9; meanings **not read yet**): race lines 1, 9, 10, 11, 12, 13, 14, 17, 19,
  22 (Warmup 12 x 22); AI paths 0, 12-19 (19 and 14 most). Tricky's group A codes are 100+; OG's are 0-22.

## 7. Surfaces [verified: data; one row ELF]

The survey of 33,740 patches finds 0-13, 16 and 17. The single-track values sit where Tricky's do: 12 yellow metal on
Pipe Dream only, 13 dark metal on Megaplex only, 16 sand on Aloha only (10 patches, as in Tricky), 7 dark teal on
Aloha. So `ogsurfaces.py` takes Tricky's rows (provisional, the same evidence standard), with two differences:
- **0** (Tricky's "Reset", 3,496 OG patches): imported as plain snow with **no reset**, because OG's reset was not
  found in the executable yet (`unsupported`). A free ride is the conservative case.
- **11**: brown textures on Elysium, Merquery, Mesa (919) -> rock (Tricky's 11 is grey snow on Mesa).
- **17**: no collision [ELF 0x21e3d8, the patch walk skips it] -> `no_collision`.
- The collision hit copies the surface word to the hit record +52 (0x21e570); the rider's use of it is next (T7B).

## 8. Naming OG's functions (method and table)

- **Method:** (1) strings OG's code formats or prints, found by address (lui / addiu pairs; a scratch `xref.py`);
  (2) the record strides and field offsets each function uses, against the data; (3) refs/ssxdvd's names where a
  Tricky function shares strings or structure.
- **Result for (3): no names carried.** ssxdvd names about 300 symbols, nearly all `cCourseResolve_Common::Resolve*`
  for Tricky's PBD, a format OG does not have. Tricky's ELF keeps some of OG's strings (`data/models/%s.big`,
  `SphereTrees`, `CircFIFOBuff`) but not the WD* ones (`WDR-128-align`, `%sl.ssh`, `SoundBoxes`): the WD* loaders were
  replaced. Our names are descriptive, by behaviour:

| SLUS_200.95 | Our name | Evidence | Confidence |
|---|---|---|---|
| 0x221a30 | og_LoadWorld | formats the 9 member paths, loads .wdx / .wdf / .wdr, the version test, the table pointers | high |
| 0x21b4f0 | og_InitCell | sets a cell's sub-cell, list, instance, patch, segment, light pointers from the chunk counts | high |
| 0x21e3c4 (in 0x21e2xx) | og_CollidePatches | walks a sub-cell's patch list, skips surface 17, box test, writes the hit | high (the loop) |
| 0x21a870 | og_FixupModel | called per model with the .wdr pointer | medium |
| 0x237128 | og_LoadFile | returns a member's buffer (called for each member) | medium |
| 0x25b630 | sprintf | format string + args | high |

## 9. The mechanics inventory (from the data; behaviours not yet read in the code)

The `.map` (Cold Fusion's text, "Format (9.71) PS2 (0.03) Revision (11)", exported Jul 2000) names every instance in
order (its count = the .wdf's instances on all 9). Names are the editor's, so they say **what exists, not how it
behaves**; the behaviour is the `.wfx`'s (effect slots, collision, effect records) and the instance's fields, which
T7B reads. Per track (name x count):

| Track | Interactables and dynamic objects by name | Race data |
|---|---|---|
| Aloha Ice Jam | resetzone 294, ssxbreakable (posts, junk) 21, bonusspeed 5, bonustrick 4, Checkpoint 4, alohafalls 4, HeliAH01 3, triggertopdissapear | 4 lines, 83 AI |
| Elysium Alps | resetzone 137, iristrigger 10, Checkpoint 8, ssxbreakable 13, bonustrick 3, bonusspeed 2, landingtrigger 9, looplandtrigger 3 | 8 lines, 185 AI |
| Tokyo Megaplex | bigfan 45 + fantrimming 6, resetzone 23, ssxbreakable 18, ArchDoor 5 + ArchDoorWall 5, endtubewall 4, Checkpoint 4, boost 19 | 4 lines, 96 AI |
| Merquery City | resetzone 72, carmust*anim 30, busanim 10, sandboost 11, ssxbreakable 35, Checkpoint 6, bonusspeed 5 | 6 lines, 199 AI |
| Mesa Blanca | ssxbreakable 19, Checkpoint 7, resetZone 6, bonusspeed 4, bonustrick 3, triggerfireworks 6, waterfall 5, finishline 2 | 11 lines, 179 AI |
| Pipe Dream | circuitdomewindows 6, resetzone 2, Checkpoint 2, secrettrigger 2 + secretdoor 1 | 3 lines, 40 AI |
| Snow Dream | Ftrigger 11, ssxbreakable 18, snowspray 5, bonusspeed 4, Checkpoint 4, bonustrick 2 | 8 lines, 159 AI |
| Untracked | helisprayflat 2, helispraydown 1, heliCH01 2 | 7 lines, 71 AI |
| Warmup | circuitdomewindows 6, triggerWall 6, resetzone 2 | 5 lines, 0 AI |

What maps where (the plan, each to be confirmed in SLUS_200.95 before it is ported, per track-mechanics-from-data):
- reset zones -> the IR's reset volumes (Tricky's path, TRICKY.md §10.3);
- breakables -> Tricky's Cracked / hit effects (TRICKY.md §20), if OG's effect records are the same kinds;
- bonusspeed / bonustrick -> OG's pick-up icons (OG-only: Tricky has none by these names; Q-OG3);
- Megaplex's fans, boost, end tube, doors -> Tricky's boosts / doors (TRICKY.md §13), whose Tricky Megaplex is the
  same course grown;
- animated cars, buses, helicopters, waterfalls, fireworks -> node animations / particles (TRICKY.md §17, §24);
- checkpoints, the finish line, laps (Megaplex) -> the race chunk (TRICKY.md §10, §13.4), from the .aip events once
  their codes are read.

**The `.wfx`** [verified: the header and the table spans close on all 9]: f32 1.01, f32, then (count, offset) x 4:
effect slots (7 i32 each: effect indices or -1, Tricky's slot sets), two tables of 12-byte (offset, size, count)
entries (collision groups and models [I]), and the effect table. The effect records are **not** Tricky's SSF form
(i32 type, i32 size): the first decode attempt fails on every track. T7B decodes them with the ELF's reader.

## 10. The first slice [verified]

**What it writes** (IR schema 1; `importer.py import`): every patch (coefficients, corner UVs, the inset light
rectangle, the material's texture, the light page, the surface of §7), the textures (images, light pages, sky
images), the starts (free ride = lane 0, lanes 0-5), `unsupported` for everything else (instances, lights, spline
segments, .wdr / .wds / .wfx / .map / sky model, materials' flags, the .aip's paths, surface 0's reset). Provenance:
cell, patch, surface, material, its flags and u16, texture, light page; shapes; the lane's AI path.

**Checks:**

| Check | Result |
|---|---|
| `check` (13 claims) | all 9 tracks pass |
| `selftest.py` (synthetic) | 6 of 6 |
| Byte-reproducible | two imports (from the .bin and from the extracted folder) give identical IRs; two compiles identical big and report |
| Validator | clean on all 9 (budgets: course pool 4-18 of 96 blocks, texture ids 57-281 of 1,500) |
| Compiler | all 9 compile `_F` (free ride) with no change to `compile.py`; Snow sim id `8585d224...` |
| Free ride, Snow Dream, Linux (lockstep, stick forward, 215,700 ticks) | loads `OG_SNOW_F` through location 22; starts on lane 0 (-1 cm above the ground); 20 full descents from z -25,712 to the bottom (-105,769) in about 10,800 ticks each, each ending off the terrain's lower edge and put back at the start, as T1's Garibaldi; **no fall-through** (the rider's z checked against the patches under it at every logged tick of two descents); no fault |
| The same, Windows (hidden, lockstep) | tick log = Linux's (ticks 0-3,000) |
| The other 8 tracks | import, validate and compile clean; 7 free-ride 9,000 ticks with no fault, Pipe Dream faults (§10.1) |
| Frames (software back end) | SSX 3's rider on Snow Dream's lit terrain (snow, course markings, ridges); a black sky (no dome yet) |

### 10.1 The other tracks (Linux, lockstep, stick forward from pad frame 700, 9,000 race ticks)

| Track | Result |
|---|---|
| Elysium Alps, Megaplex, Warmup, Untracked | no fault; they descend (Elysium z 1,000 -> -104,804; Warmup -> -149,904; Untracked -> -111,489, its lane-0 rider dropped from 5.4 m: §6) |
| Merquery City, Mesa Blanca | no fault; 4 and 1 resets to the start (off the terrain's edge [I]) |
| Aloha Ice Jam | no fault, but at tick 1,800 the rider leaves the patches at (-735, 7,885) over a hole in the terrain and stays airborne in it to the end: **the ground there is not a patch** [verified: no patch under it]. Round T7B: not an object either, but the course's edge with a reset zone over it (§13.1) |
| **Pipe Dream** | **SIGSEGV between race ticks 1,460 and 1,470**, every run (deterministic), the rider at (-45, 33,493, -15,462) in the air moving -y after a bounce. Not the 74 duplicated patches (below): with them removed the fault is the same. **Found and fixed in round T7B (§13.1)** |

**Duplicated patches:** Pipe Dream has 74 pairs of patches with the same geometry and material but different light
tiles, Megaplex 4 (3 of them with another material and UVs). They are imported as they are (OG draws both [I]).

## 11. What the next T7 rounds need

1. **T7B, objects:** the .wdr models (strips; "WDR-128-align"; the fixup at 0x21a870), the instance record (0x110),
   the .wfx collision models, the splines (rails), the sky model (.mdr), the materials' flags. Then the effect
   records (§9) from their reader in SLUS_200.95.
2. **T7C, race:** the .aip event codes (the race code that reads them), checkpoints, the finish, OG's reset (surface 0
   and the reset zones) and its rule, the 8 lanes vs 6, laps on Megaplex.
3. **T7D, behaviours:** per track, the inventory of §9 read in the code and mapped onto Tricky's ported behaviours;
   OG-only ones (bonus icons) as new typed behaviours.
4. Registration: Track Packs' SSX 2000 tab (FE.md), track names (Q-OG4), the PCSX2 sign-off of the terrain.

## 12. Questions for the user

- **Q-OG1** OG's look: the port draws OG's light pages with SSX 3's blend (as Tricky's). Compare against PCSX2
  screenshots of Snow Dream (a few spots), as you did for Garibaldi?
- **Q-OG2** OG has 8 start lanes; SSX 3 races 6. Use OG's first six lanes (the importer's default)?
- **Q-OG3** OG's bonus icons (bonusspeed / bonustrick): keep them as OG's own pick-ups (speed / trick boost) rather
  than Tricky's or SSX 3's equivalents?
- **Q-OG4** Names: the menu titles from the game (Snow Dream, Mesa Blanca, Pipe Dream, Tokyo Megaplex, Elysium Alps,
  Aloha Ice Jam, Merquery City, Untracked) and "Warmup" for the warm-up track (it has no title in the executable)?

## 13. Round T7B: Pipe Dream's crash, Aloha's hole, the objects (2026-12-07)

*Brief tools/.harness/port/BRIEF_T7B.md; fork 2b3efdb3 + the round's patch, workspace d1282bf. Tags as above.
SSX-Library's WDR / WFX handlers (credited) were read only as pointers; every layout below was checked on the disc and,
where an address is given, in SLUS_200.95 (a scratch disassembly, not kept).*

### 13.1 Pipe Dream's crash and Aloha's hole [verified: runs]

- **The fault** (an LD_PRELOAD SIGSEGV reporter, rebuilt in scratch as BOOT.md describes, and llvm-symbolizer):
  `cGame_renderFogVolumes` -> `cNullFogParticleMan::addFogInstance` -> `cPCGraphicsMan::fogAdd` read a bad fog
  volume. The world has no fog volumes: `FrustumIntersector::numfogvolumesinside` held a patch pointer.
- **The cause:** `FrustumIntersector` (src/main/ssxapp.cpp) files each patch of a crossing cell in `patchesinside`
  (2,048 entries) or `patchescrossing` (512) by VU0 0xDB8's guard-band test, with no bounds check. The PS2's band is
  the GS's 2,048-pixel window (about 3 view widths); the host has no guard band and stands the view in for it (the
  constructor's `#ifdef HOST` block), so there "crossing" is every box across a screen edge. **OG's Pipe Dream is a
  closed tube** (patches up to 200 m above the floor and 300 m wide): looking down it, 553 patches straddle the
  screen's edges. The list ran into `lastpatch` and `numfogvolumesinside`, and the fog pass read patch
  records as fog volumes. A scratch count (debug patch, not kept), the view as the band: OG's open courses peak at
  126 crossing (Snow Dream), 32 (Megaplex).
- **The fix (fork):** hook `track_guard_band` in that host block; while an imported track holds location 22,
  `pc/tracks/frustum.cpp` makes the band the PS2's (the net matrix's clip x and y columns scaled by w / gw and h / gh:
  host/gfx/nullgraphicsman.cpp's mGuardView). SSX 3's own tracks keep the host's stand-in (classic unchanged).
  Which list a box lands in changes nothing drawn on the host (the patch clip flag is unused; RenderModel drops the
  band retest). **Result:** Pipe Dream peaks at 133 crossing / 805 inside, and rides 9,000+ ticks with no fault.
  **Round GB1 (2026-12-07, port/RENDERER3D.md "GB1 results"):** the host's lists are now 4 times retail's and every
  append is bounded (a full list logs once and files nothing more; nothing writes past it). The PS2's band for every
  track was measured and rejected (it changes SSX 3's own frames: foliage at the picture's edges). Imported tracks
  keep this band; with the view as the band Pipe Dream would need 765 crossing patches of the host's 2,048.
- **Aloha's hole:** the rider leaves patch (cell 49, 9) over its lower edge at (-735, 7,885); past it there is no
  patch at any height and no solid instance under the rider (crowdpodX_100's collision mesh is above it: faces at
  z 53,782 .. 56,539 cm). Over the drop sits `resetzone_03` (hit-only, collision mesh 81). So the hole is the
  course's edge, which OG guards with a reset zone; the stick-forward rider rides straight off it (no .aip lane
  passes within ~19 m of it), falls, and SSX 3's fall rule puts it back on the edge every ~125 ticks. It rides once the
  reset zones (T7C) and a steering autopilot over the AI paths are in.

### 13.2 Models `.wdr` and the sky `_sky.mdr` [verified, check; ELF 0x21a870, 0x21a950, 0x21a998]

| Off | Model | Mesh record (0x40) |
|---|---|---|
| 0x00 | u32 meshes, u32 0, u32 size (the next model), f32 anim time (0; 30-60 on animated) | f32[3] min, f32[3] max |
| 0x10 | f32[3] the vertex scale, u32 | (0x18) u32 0, u32 the animation block's offset (0xDEADBEEF = none) |
| 0x20 | u32, u32[meshes] mesh offsets (0x24; made pointers) | u32, u32 the material (.wdx), i32 -1, u32 the packet length |
| 0x30 | | u32 0xDEADBEEF (the packet address goes here), u32[3] the shared quadwords (length - 48 / 32 / 16) |

- The packet starts at the first 128-byte boundary after the mesh record (0x21a9b0, "WDR-128-align") and is
  **Tricky's VU1 chain** (TRICKY.md 9.2): `importers/tricky/mesh.py` decodes the 9,656 course meshes' packets of the
  9 tracks (and the skies') and re-encodes them byte-identical; the models tile each .wdr.
- The sky's .mdr is one model of that form, then u32 0, u32 count and count materials in the .wdx's form.
- **Animated meshes** (147 on the disc, the anim block at +0x1C): drawn at rest (`unsupported`).
- Models over 4,096 vertices are split by mesh into several IR models (Megaplex's model 217: 6,346 vertices compiled
  to 144,560 bytes, over SSX 3's 128 KB block).

### 13.3 The instance (0x110) [verified, check: all 29,155 re-encode; ELF as given]

| Off | Field |
|---|---|
| 0x00 | f32[16] world matrix (rows unit length on all); 0x40 light directions (cols 0-2); 0x80 light colours, ambient (row 3): Tricky's layout, baked per vertex as Tricky's |
| 0xC0 | u16 cell, u16 index (its own TGId / TGIndex in the .map), i32 next, i32 previous (chains), i32 the model |
| 0xD0 | f32[3] min, f32[3] max (the placed model's box: 97-100 % within 1 cm of the transformed vertices) |
| 0xE8 | u16 live flags (0 on disc; 0x122230 copies the flags and sets bit 1), u16 flags: bit 0 drawn, 5 hits, 7 solid (0x10f6d8) |
| 0xEC | f32 bounce (0x10fe9c: 0 = bump), u16 method (0 none, 1 mesh, 2 box, 3 sphere body), u16 collision model, u16 sphere body, u16 the solid's hit sound (§23.1), f32 grip (0x10feb4), u16 slot set, u16 the ride surface (0xFFFF: none, a solid; §23.1) |
| 0x100 | i32 0, -1, -1, -1 |

- Method 3 names a .wfx sphere body (its max = bodies - 1 on every track); the collision-model field is 0xFFFF
  there. Names say which (solid ones): barrels (2,271), ball markers, barricades, rail poles, trees.
- One Mesa instance (`jumboflake5_9999`) has non-finite light words: drawn unlit.

### 13.4 `.wfx` [verified, check: all 9 re-encode]

Header f32 1.01, f32, (count, offset) x 4: slot sets (7 i32), the sphere-body index and the collision-model index
((offset, size, count): Tricky's SSF octrees and meshes, read by `importers/tricky/ssf.py`), the effect table
((record count, offset into the stream)). **The stored face normal is SSX 3's (c - a) x (b - a) on most faces**
(the opposite of Tricky's): faces are oriented by it (`oriented_face`); validate: of 251 closed meshes, 4 come out
inside out (Aloha 1, Megaplex 3: open item).

### 13.5 Materials and rails [verified: data; check]

- **Material flags:** bit 0 = the texture has alpha (all 271 with it, none without); bit 4 = cut-out (the texture's
  alpha binary), bit 5 = translucent (intermediate alpha); bit 6 on all; bit 3 unknown. -> `blend`.
- **Spline (52 bytes, .wdx):** f32[6] box, 3 zeros, i16 (1, 1) = grindable / (0, 0), i32 segments, (u16 cell, u16
  first index in that chunk), i16 surface (13 metal, 12 wood, 1 snow on (0, 0)), u16 0xFFFF.
- **Segment (0x80, .wdf):** rows r0..r3 (P(u) = r0 u^3 + r1 u^2 + r2 u + r3, cm), **the inverse arc-length cubic in
  cm** (Tricky's is in metres), (u16 cell, u16 index) previous and next, u16 spline, u16, f32[6] box, f32 length,
  f32 distance at its start, -1. Splines cross cells through the links; all 3,813 segments reached, joins within
  0.001 cm.

### 13.6 Effect records [verified: data; ELF 0x123098]

- **The form is (u16 type, u16 size)**, not Tricky's (i32, i32): the records tile every effect's span on all 9.
- **The reader:** 0x123098 switches on the record's i16 type through an 18-entry jump table at 0x2a8d90. Handlers:
  0 -> 0x1234c8, 1 -> 0x123fb8, 2 / 3 / 4 / 8 / 9 / 10 inline, 5 -> 0x10abb0, 6 -> 0x2237f8, 7 -> 0x1fe810,
  11 -> 0x1feaf8, 12 -> 0x107070, 13 -> 0x10ac10, 14 -> 0x10aec0, 15 -> 0x10ae08, 16 -> 0x10ae78 + 0x1f1c00,
  17 -> 0x10ae98 + 0x1f1e28 (0, 1, 7, 11 act on the effect owner's +0xE4 object, 12-17 on its +0xE8).
  **What each does is not read yet (T7D).**

| Track | Records by type (count) |
|---|---|
| Aloha | 0:227 1:134 2:9 3:55 4:35 6:218 7:72 8:11 12:2 16:1 17:1 |
| Elysium | 0:323 1:258 2:3 3:92 4:59 6:259 7:242 8:11 12:2 13:3 16:1 17:1 |
| Megaplex | 0:573 1:109 2:51 3:37 4:17 6:380 7:294 8:26 9:10 12:7 13:3 16:1 17:1 |
| Merquery | 0:277 1:150 2:7 3:37 4:13 6:331 7:81 8:207 12:3 13:3 16:1 17:1 |
| Mesa | 0:187 1:187 2:13 3:71 4:44 6:192 7:127 12:1 13:3 16:1 17:1 |
| Pipe | 0:20 1:16 3:4 6:11 7:10 12:1 13:3 |
| Snow | 0:80 1:170 2:2 3:59 4:35 6:115 7:87 8:10 13:3 16:1 17:1 |
| Untracked | 0:332 1:10 6:163 7:167 |
| Warmup | 0:3 12:1 |

### 13.7 Into the IR (importer 2) and the checks

- Materials: the .wdx's, then the sky's; models: one root node, a part per mesh; instances: drawn ones with their
  model and baked colours, solid ones with a record (mesh / box / spheres; bounce, grip, wall = bounce > 0;
  up-facing pieces ride as Tricky's ride surfaces: replaced by OG's own tag in round T7R, §23); hit-only and
  invisible ones (reset zones, triggers) in `unsupported` for T7C / T7D; rails with their surfaces (13 metal, 12
  wood) and handplants; the sky as a section-1 instance, unlit (OG's own sky light: 36.2).
- **Checks:** `check` 23 claims pass on all 9; the selftest passes; two imports (from the .bin and the folder) and
  two compiles of Snow Dream byte-identical; all 9 validate clean and compile (128 KB pool 27-71 of 96 blocks;
  Elysium warns above 64); override_check 0 findings.
- **Rides** (Linux, lockstep, stick forward, 9,000+ ticks, objects on): **no fault on any of the 9**. With objects
  solid, the unsteered rider now stops against walls it rode through before: Elysium's crowd scaffold, Megaplex's
  barriers and railings, Mesa's stands and finish line, Merquery; Aloha loops at its edge (13.1). Riding to the bottom
  needs the AI paths and a steering autopilot (T7C).
- **Windows = Linux:** with the objects, the tick logs (race ticks 0-3,000) of Pipe Dream and Snow Dream are
  identical on the two hosts; Pipe Dream passes tick 1,465 on Windows too.
- **Frames** (Linux software back end, frames 2,700 / 5,400 / 8,100 of each ride; a contact sheet in scratch, not
  kept in git): every track draws its objects and its sky (Snow Dream's night sky, Untracked's mountains, Aloha's
  sea); on Pipe Dream the unsteered rider lands on a rail and grinds it ("50/50 Rail"), Merquery scores a trick
  off its objects. **Open:** large untextured dark blocks on Snow Dream, Pipe Dream and Megaplex (a drawn proxy
  or a material / bake miss, not read yet).
- **Not done this round:** the effect kinds' meanings, the animated meshes, the reset zones, the 4 inside-out
  closed meshes, the dark blocks.

## 14. Round T7C: the race (AI paths, race lines, checkpoints, the finish, laps, reset objects), the autopilot (2026-12-07)

*Brief tools/.harness/port/BRIEF_T7C.md; fork e2d77588 + the round's patch (importer 3), workspace c1752a4. Tags as
above. Every address below is SLUS_200.95, read in a scratch disassembly (not kept). The code is
`importers/og/ograce.py`; the IR is schema 1.2's race chunk plus 1.3's lap gate (IR.md §12-13), no new IR fields.*

### 14.1 The path system [verified: ELF, data]

- **The loader** 0x19c230 (called from the world loader, 0x2220dc) fills the path system at 0x28acf8: the race lines
  (+0, +4: 60-byte records, vtable 0x2b5200), the AI paths (+8, +12: vtable 0x2b5218), **+16 = the race line every
  rider starts on: the header's third word** (0 on 8 tracks, 4 on Untracked: OG.md §6 called it unknown), +20..+48 the
  8 lanes' AI paths. A path's word goes to its +56 (0x19c08c).
- **The points are SSX 3's node form** (a unit horizontal direction, the rise per cm, the horizontal length): the
  horizontal part of every point on the 9 tracks has length 1 within 1e-4 and the walked vertices stay in each path's
  box; distances along a path are horizontal, as SSX 3's. So the nodes pass to the IR as they are.
- **The course table** (0x27e140, 24 bytes an entry: the index, the title, two names, a word, a name): 0 Snow Dream, 1
  Mesa Blanca, 2 Ramstein Blitzschlag, 3 Pipe Dream, 4 Tokyo Megaplex, 5 Elysium Alps, 6 Aloha Ice Jam, 7 Big Air
  Dome, 8 Merquery City, 9 Untracked, **10 "Warm Up"** (§1 corrected). The importer keeps the index (`COURSE`).

### 14.2 The event codes [verified: ELF; counts: data]

AI paths (read by the computer through the AI path's vtable, its position at rider +688 / +692):

| OG code | Reader | Meaning | IR event |
|---|---|---|---|
| 14 | 0x120cf0 (300 cm ahead) | a jump: km/h = argument >> 2 (x 27.78 cm/s, gp-30160), bits 1-0 two flags: **Tricky's code 100, the same reader** (TRICKY.md §27.2) | `jump`, Tricky's conversion (`race._jump_arg`) |
| 15 | 0x19c0b0 (the reset point), 0x19c170 | a reset zone: a reset inside one lands at its end (argument 0) or its start (any other); argument 69: the reset request 0x107070 refuses a reset inside it | `reset_zone_end` / `reset_zone_start` / `disable_reset` (69) |
| 16 | 0x120e48 (600 cm ahead) | a speed zone, the argument in km/h (x 27.78): Tricky's 101 | `speed_zone` |
| 19 | 0x19be68 | a fork: a code-19 event between the last and the new path position makes the computer re-pick its path (0x106640-0x1066e4), as SSX 3's PE_Fork in cRider::updateAIPath | `fork` |
| 0, 12, 13, 17, 18 | not read | Snow 2 / 7 / 0 / 6 / 2; 0x120c70 tests for an 18 but its use was not followed | listed in `unsupported` |

- **The path word on an AI path is the path's weight:** the path switch 0x106ca0 (up to 6 near paths, 0x19c4f0; the
  200 cm end skip; the point 800 cm on) scores (100 - |word - target|) with the target 50 or 100: Tricky's 0x118830,
  the same rule (TRICKY.md §27.4). IR `weight` = the word (0-100 on all 9). The compiler's T4A rule maps weight 0 to
  "no difficulty bit" (never picked at a fork by SSX 3's computers); 25 of Snow Dream's 159 paths have 0.
- `reset` = 1 on every path: OG's placement uses the rider's own path, any path (§14.3).

Race lines (the rider's handler 0x107798, reached through the race line's event walk 0x1069d8, vtable +8):

| OG code | Handler | Meaning | Into the port |
|---|---|---|---|
| 10 | 0x10781c -> 0x10a1b8 | the finish, when the rider's laps left (+160) is 0; it sits where the distance left is 0 on all 9 | `finish` |
| 13 | 0x107840 -> 0x136e58 | the lap marker: lowers the laps left and shows HUD message 13 ("FINAL LAP" at 2, else "%d LAPS TO GO", 0x1bc308) | Megaplex's lap gate (below) |
| 12 | 0x10788c -> 0x10aca8 | a checkpoint: in the timed modes (game mode word 0x27ba88 = 3 or 5) it counts and adds the argument in seconds to the clock; in modes 2 / 4 it shows the rider's place | `checkpoints` (distance left, the argument as time_bonus; parallel lines' gates within 5 m merged as Tricky's, the largest argument). In SSX 3's race the base handler ignores them; slopestyle would add the time |
| 19 | 0x19bf68 -> 0x19be68 | a fork, as on the AI paths | `fork` |
| 1-9 | 0x107920 -> 0x207088 -> 0x228138 | the song's event code - 1, queued when a viewed rider enters it (0x1880f0) (MUSIC.md 9) | listed; the song packs' music markers (round MI5, MUSIC.md 9) |
| 11 | 0x1079e4 -> 0x1f30f0 | flag words to 0x1f2d00 by the rider's character [I: a speech cue] | listed |
| 22 | 0x1077d0 -> 0x130e40 | read only when the race object's +44 is set: Warmup's 12 events, arguments 1-12 [I: the warm-up's prompts] | listed |
| 14, 17 | none found | Mesa holds 17 x 16 | listed |

The game's race-line code is Tricky's file code + 1 (TRICKY.md §13.4: Tricky's file 9 / 11 / 12 = OG's 10 / 12 / 13).

**Laps** [verified: 0x1054d8-0x10553c]: at the race's start a rider's laps left is **4 on course 4 (Megaplex) when a
race line holds a code-13 event**, else 0: Tricky's rule. The importer writes the lap gate (`passes` 4, `marker_left`
= the marker's distance left, 20,847 cm; provenance `og:SLUS_200.95:elf:0x1054d8`). OG's Megaplex lap: race line 0
runs from the start (z -738) down to z -31,331; line 1 on down to the tube's bottom (z -47,200) and up its shaft (one
near-vertical node) to z 4,712; line 3 drops from there through the hole back to the bottom, where the finish is
(code 10 at distance left 0, z -47,204). The marker (20,847 cm left) is on line 1's way up the shaft.

### 14.3 Resets [verified: ELF; Mesa: a run]

- **The request 0x107070** (rider, argument): nothing when the rider has finished (+840 >= 0) or stands in a code-15
  zone of argument 69 (0x19c170); with 2+ riders in game mode 0 it takes the others' mean distance left (0x107348: not
  a race mode here); else motion state 23 with the argument (101.46, gp-32500) stored at the controller's +2140 [the
  argument's use was not followed].
- **Its callers:** the effect record type 12 (0x12340c, on the effect owner's +0xE8 rider), two stuck accumulators of
  the rider (+612: the motion against the rider's direction, 0x110134, at 4.49; +640: 0x110d40, at 12.0; both decaying
  each frame, 0x106060-0x1060dc), and 15 control-state sites on the input word's bit 0x100 [I: the reset button].
- **Surface 0: no reset.** No reader of the hit record's surface word (+52, 0x21e570) calls the request, and none of
  its callers tests a surface. Surface 0 stays snow (§7), now with that evidence.
- **The placement 0x1071f0:** the rider's own AI path at its own position (+692; no lead, no +50 cm), moved by
  0x19c0b0 (inside a jump zone: to its end; a code-15 zone: its end or start), heading along the path, at 833 cm/s
  (gp-32432) along it. **The port keeps SSX 3's placement** (the nearest reset path, +50 cm, the jump zone ignored).
  That differs where a jump spans a gap: on Mesa Blanca AI path 87 jumps the river (19,597-20,235) where
  `resetzone_9000` sits; SSX 3 lands the rider in the river again (the human reset 10 times there, AI riders 3 and 5
  too, before drifting out). Porting OG's placement is a rider rule as Tricky's R4 (`reset_in_place` false) without
  the lead: proposed for T7D (Q-OG6).
- **The reset objects:** a rider's hit runs **slot 1** of the instance's slot set (the collision 0x10f6cc -> 0x122e10
  -> 0x222970(.., 1): slots[+0xFC] x 28 + 4). An instance that reports hits (bit 5), has a collision method and whose
  slot 1 is an effect with a type-12 record is a reset volume (Tricky's position test, IR 1.2 / 1.6): a mesh's
  triangles through the matrix (reach 150 cm for a trigger, 100 solid), a box object's mesh boxes, a sphere body's
  world box. Per track: Aloha 294 (`resetzone2` 251, `resetzone` 43), Elysium 162 (137 zones, 25 `BillboardVertF`
  boxes), Megaplex 30 (23 zones, the tube top `toptubesurface`, `endholecover`, two `fakebackdropsolid`, two
  `glassbillboardH`, `AdHC`), Merquery 77 (72 zones, `subway` 3, `subwaycap` 2), Mesa 7, Pipe 2, Warmup 2, Snow and
  Untracked 0. None holds a start lane. Aloha's edge (§13.1) is `resetzone_03`: reset there as in OG.

### 14.4 Box collision per mesh (T7B's method 2 corrected) [verified: ELF, a run]

The collision walk 0x21ed5c tests a method-2 instance against **each mesh record's box** of its .wdr model (0x21ef98:
the model's mesh pointers; 0x21f3f4: min +0, max +0xC, model space), not one box. T7B imported the instance's world
box, which closed Merquery's road: `Overpass1_00` is a gantry (two 16 cm posts and a bar 13-16 m up) whose world box
spans the road; every rider stopped there. ogobjects.py now builds one closed collision mesh per model from its mesh
boxes (a part per mesh, faces outward, the ride rule as for meshes). Box reset objects use the same boxes.

### 14.5 The autopilot

The existing test switch `SSX3_TRACK_AUTOPILOT=1` (pc/tracks/race.cpp -> pc/net's input bot `PcNetGlueBot`: the stick
toward the rider's AI path look-ahead point `IntersectPos`, tuck, a jump when slow, the fall line when stuck) is the
steering autopilot: with OG's AI paths in the IR it follows each track's own paths. **The 5 computers are SSX 3's own
AI on the converted paths** (PLAN T4): they finish on every track but Megaplex. No new autopilot code: the bot lives
in pc/net (round OM1a's area) and was not changed.

### 14.6 Runs (Linux -O2, lockstep, Quick Play race descriptor, 1 human on the autopilot + 5 AI, seed 1)

| Track | Human | Computers | Resets (by a volume) | Result |
|---|---|---|---|---|
| Snow Dream | P1 at race tick 8,955 | rider 1 at 9,066 | 6 (0) | results, P1 gold |
| Pipe Dream | P2 at 5,559 | 2 finished by then | 11 (0) | results, P1 silver |
| Untracked | P1 at 14,958 (starts on race line 4) | | 19 (0) | results, P1 gold |
| Elysium Alps | P1 at 20,235 | | 19 (1) | results, P1 gold |
| Mesa Blanca | P3 at 15,133 | first at 14,296 | 40 (10: the river, §14.3) | results, P1 bronze |
| Aloha Ice Jam | P6 at 28,759 | all 5 (first 12,236) | 52 (4) | results, no medal |
| Warmup | P5 at 13,329 | 4 (first 12,777) | 0 | results, no medal |
| Merquery City | **stuck** at the glass ramp (about (-18,500, 87,000, -39,570)): AI path 10 climbs `glassramp_0` there (z -39,592 -> -38,722, a jump at 16,139-17,442); every rider circles at the ramp's foot; the human on the autopilot keeps moving, so no stall reset, and circles to the limit | all 5 finish (21,865-37,248), each after 1,000-1,800 ticks at the ramp and SSX 3's off-path resets, which put them on the ramp's upper part | 40 (3) | stopped at the limit (§14.7) |
| Tokyo Megaplex | all 6 riders circle at the tube's bottom (z -47,200) | none | 40 (1) | stopped: the shaft's lift is the fans' effect (T7D) |

No fault on any track. **Two runs identical:** Snow Dream and Pipe Dream raced twice on Linux give identical tick
logs (race ticks 0-8,700 and 0-5,400, 6 riders); **Windows = Linux:** the same two races on the Windows build
(hidden, lockstep) give the same logs and the same finishes (8,955 P1, 5,559 P2). Rebased onto fork 48405f27 (OM1a): classic
-O0 / -O2 identical; Snow (the same tick log) and Elysium (P1 at 20,235) race as before.

**Free ride** (the free-ride descriptor, the autopilot, 900 s): Aloha, Elysium, Pipe, Snow, Untracked and Warmup ride to
the finish's height (within 5 m of its z) with no fault. Mesa Blanca loops in the river: `resetzone_9000` resets the
rider 3,273 times, SSX 3's placement putting it back inside AI path 87's jump span each time (§14.3; in the race the
human got out after 10, its path changing). Megaplex stops at the tube's bottom and Merquery at the glass ramp, as in
the race.

### 14.7 Open, and questions for the user

- **Megaplex's lap** needs the shaft's lift (the fans' effect records: T7D); until then no rider finishes there. The lap
  gate itself is in the world (4 passes, the marker 20,847 cm before the finish).
- **Merquery's glass ramp**: riders cannot climb `glassramp_0` from its foot; the computers pass only after SSX 3's
  off-path resets. To read with the ramps' collision (`glassramp*` / `glassrampSolid*`) in T7D.
- **Not ported:** OG's reset placement (§14.3), the 15:69 no-reset zones (SSX 3 has no caller of
  cAIPath_isResetPermitted), the checkpoints' time (SSX 3's race ignores it), music / speech / warm-up cues.
- **Q-OG6** OG puts a reset rider back on its own path past any jump zone (Mesa's river), at 30 km/h; SSX 3 uses the
  nearest reset path, 50 cm on, from rest. Mesa's free ride needs OG's rule: port it for OG's tracks in T7D (a rider
  rule beside Tricky's R4 `reset_in_place`, without Tricky's lead and path switch)?
- **Q-OG7** The game names the warm-up course "Warm Up" (course 10): use that title (Q-OG4 assumed it had none)?

## 15. Round T7D: the behaviours (effect records), Megaplex's lap, OG's reset placement (2026-12-07)

Importer 4 (`importers/og/ogbehaviours.py`), IR 1.33 (IR.md 42), compiler 43 / behaviour member 17 (COMPILER.md 39),
pc/tracks race.cpp (RandomBoost, the own-path rule) and aipath.cpp (OG's placement). Every rule below is from
SLUS_200.95's code or the disc's data; [I] marks an inference.

**Main's decisions (best judgment, quoted from the brief; the user may change them):**
- "Q-OG6: OG's tracks get OG's reset placement (the rider back on its own path, past any jump zone, at 30 km/h) as a
  rider rule beside Tricky's (OG.md §14, the `reset_in_place` false path), from OG's code."
- "Q-OG7: the warm-up track is titled "Warm Up", as the game names it."
- "Q-OG3 (unanswered): OG's bonus icons (bonusspeed / bonustrick) stay OG's own pick-ups with OG's rules, as new
  typed behaviours."
- "Q-OG2 (unanswered): OG's first six start lanes."

### 15.1 The effect player [verified: ELF]

- An effect runs in a 240-byte player: +224 the effect (its +4 the record stream), +60 the read offset, +228 the
  owner instance, +232 the rider, +64 the wait time. The reader 0x123098 runs records until one returns 0 (a wait).
- **Slot sets** (7 effects per set, the instance's +0xFC): entry 0 runs when the world starts, entry 1 on a rider's hit
  (0x10f6cc -> 0x122e10 -> 0x222970(.., 1)); then the solid response (0x10fe48) runs only if the instance's live
  flag 0x80 is still set (a chain that kills its object lets the rider through). Entries 2-6: signals from nodes (a
  TrickTrigger's slot 4: Merquery's fireworks) [I: not all read].
- An instance holds one node (+0x100). A new type-0 node of the same type restarts it (vtable+112); another type
  destroys the old one (vtable+8, a1 = 3).

### 15.2 The 18 record kinds [verified: ELF; users: data]

OG's record = (u16 type, u16 size, payload); a type-0 node's fields are Tricky's (TRICKY.md 13.2) 4 bytes earlier.

| Type | Handler | What it does | Users (data) | In the port |
|---|---|---|---|---|
| 0 | 0x1234c8 | a node on the owner (i32 +4 the node type, table below) | every track | forces, State 2 (below) |
| 1 | 0x123fb8 | particles: Emitter (400 B, 0x12e908), SplinePath (176 B), Script (240 B) by +4 | crowds, torches, chimneys, jumboflakes, bonus icons | listed |
| 2 / 8 | 0x123130 | a signal to the owner's node (vtable+196: i32 +4, f32 +8); 8 skips the owner check | crowds, Megaplex's barrier pads / buttons, gates, dumpsters, Merquery's cars | listed |
| 3 | inline | wait f32 +4 s (the player sleeps) | many chains | records after it not run |
| 4 | inline | a speed test (+4, flags +8, f32 +12 km/h vs the rider's speed): the effect ends when it fails | Mesa's rolling pipes, Merquery's sewer wall | records after it not run |
| 5 | 0x10abb0 | Showoff time add (modes 3 / 5) | none on the disc | - |
| 6 | 0x2237f8 / 0x123304 | effect +12 on instance (u16 cell +4, u16 index +8), the same rider | glass, fences, icicles, breakables, triggers | its dead toggles |
| 7 | 0x1fe810 | a sound on the owner [I] | trees, leaves, fences, tubes | listed |
| 9 | inline | the owner's node vtable+176(0 / 1 by +4): start / stop [I] | Megaplex's buttons, conveyors | listed |
| 10 | inline | the owner's node vtable+184 when +4 == 0: stop [I] | - | listed |
| 11 | 0x1feaf8 | sound stop [I] | - | listed |
| 12 | 0x107070 | reset the rider (+644 = 1; gp-29976) | the reset objects | T7C's reset volumes |
| 13 | 0x10ac10 | the trick multiplier: in Showoff, a rider in the air or on a rail (+844 1 / 3) raises it to f32 +4 (0x136ec8; x2 / x3 / x5) | jumboflakes (5) | pickup `trick_multiplier` (Tricky's gem) |
| 14 / 15 | 0x10aec0 / 0x10ae08 | clock adds | none | - |
| 16 | 0x10ae78 | speed power-up: +172 = max(+172, f32 +4 s) | bonusspeed (3 s) | pickup `speed_boost` |
| 17 | 0x10ae98 | trick power-up: +176 = max(.., +4 s), +180 = 1 | bonustrick (10 s) | pickup `trick_boost` |

Node types (type 0; the allocator 0x2107c8's names, size, init; Tricky's numbering): 0 Roller (848, 0x1243d0),
2 Debounce (48, 0x126a10), 5 State (0x122488: 0 reset the flags, 1 start the node, **2 DeadNode** 0x1226c0: the live
flags' hit, solid and shown bits cleared, 3 another state), 6 Counter, **7 Boost** (256, 0x127240), 8 Timer, 9 Rail,
10 UVScroll, 11 TexFlip, 12 Fence (880), 13 Flag, 14 Cracked (112), **15 LapBoost** (256, 0x1276f8), **16
RandomBoost** (400, 0x127e20), 17 CrowdBox, **18 ZBoost** (256, 0x128270), 19 UVScrollTexFlip, 20 cMeshAnim (1920),
21 TrickTrigger (216), 22 Particle (416), 256 AnimObject (104, 0x19cc48), 257 [Tricky: AnimDelta] (108), 258
AnimCombo (136), 259 AnimTexFlip (176).

### 15.3 What is implemented [verified: runs]

- **Forces** (the port's Boost rule, IR 1.13-1.16), from each hit-reporting instance's slot-1 chain:
  - Boost (7): +8 i16 mode, +12 s, +16 rate, +20 m/s, +24 dir. The update 0x127440 adds dir x (target - v.dir) x
    rate / 60 to a rider in contact (0x1223c8 -> 0x21ed18: the object's own collision). Mode 0 never dies and acts on
    every contact unless a signal 1 paused it; mode 1 lives for its seconds or while in contact: both = the port's
    force on contact. Megaplex: tubeboostA / B / C, fanlift, fanboostA; Merquery: sandboost x 14.
  - LapBoost (15): +8 rate, +12 m/s, +16 dir (Megaplex endboostspecial: 5, 40 m/s, up). The update 0x127918 is
    Tricky's (box pairs, x 0.95 in a wipeout, 1,000 cm from the axis, the 20 cm / 10 cm first nudge, x 0.92), with no
    exit table; a rider whose laps left are 0 at its arrival goes through (+88[k] < 0). gp-29900 0.95, -29896 0.92.
  - ZBoost (18): +8 rate, +12 m/s, +16 dir, +28 the target height; no snap field: 0x128450 snaps a caught rider within
    40,000 cm (gp-29868, 0x2c1b44) to the target, else unwipes it, boosts it and zeroes vx / vy (Megaplex endboostA).
  - RandomBoost (16): a Boost with a second direction +36 (`random`, IR 1.33). At a rider's first contact 0x127f80
    draws each axis between the two (half difference over 0.005, gp-29880; OG's 0x210a00) and normalises; the draw
    holds while in contact (0x1281b8). The port draws from a hash of the AI tick, rider, force and axis (deterministic
    for rollback and online) in place of OG's generator. Megaplex endboostend (60 m/s, two up-forward directions).
- **Pickups:** records 13 / 16 / 17 on the IR's instances with a box test (Tricky's sphere against the box): jumboflake
  (trick multiplier 5, Showoff only), bonusspeed 3 s, bonustrick 10 s; dead when the chain holds State 2.
  `powerup_keeps_top_speed` false: 0x105ebc gives a running speed power-up the full boost's top speed (3,347.2 cm/s,
  gp-32536) and the default is 2,930.6 (Tricky's rule).
- **Dead toggles** (hide + no collision): the hit chain's State 2 on its own drawn / solid instance (breakables,
  icicles and their chunks, Mesa's fences, Merquery's breakable building walls) or, through record 6 (u16 cell +4,
  u16 index +8), on another instance: Pipe Dream's secret door (`secrettrigger1` -> `secretdoor1`), Megaplex's glass
  panes, Merquery's `highwaytrigger` -> `highwaygood`, Aloha's `triggertopdissapear` -> the start area (its floor,
  buildA / buildB, the control room, the fire pots). The trigger is the object's collision box grown by 100 cm (the
  rider sphere [I: OG's own sphere]). Only records before a wait / speed test count (Mesa's 138 rolling pipes break 2 s
  after a hit over 75 km/h: listed). Per track: Aloha 12, Elysium 49, Megaplex 13, Merquery 17, Mesa 45, Pipe 8, Snow
  5, Untracked 145 (pc/tracks' trigger and target limits raised to 512). **Not ported:** the debris: each broken
  object's `...junk` twin (undrawn, flags 0) gets a cMeshAnim node (20; 1920 bytes, init 0x12d4f8; e.g. f32 (0,
  0.09, 3.0, 0, 0.1, 0) [I: pieces thrown for 3 s]) through record 6 (419 such records; none of their models has an
  anim block): the port only hides the whole object.
- **Megaplex's lap is the end tube, not the fans:** endboostspecial (LapBoost) lifts a rider up the shaft at about
  (0, -6,500), endboostA (ZBoost) catches it, endboostend (RandomBoost) throws it out at the top; toptubesurface's
  reset is the shaft's top. The fans (fanlift / fanboostA at about (-12,500, 20,000)) are a mid-course feature.
- **OG's reset placement** (`reset_nearest_path` false, IR 1.33; rules bit 1 << 18): 0x1071f0 keeps the rider's own
  AI path at its own path position (+692; no lead, no path search, no 50 cm), 0x19c0b0 moves it past a jump zone or
  to a reset zone's end / start (= Tricky's getResetPos, `TrickyResetPos`). **Not ported:** its start speed (833 cm/s,
  gp-32432, along the path): SSX 3's reset ends in the air with its own boost (cResetControl::update); a new hook
  after putAt would be a src change.
- **Warm Up** is the warm-up course's title (the course table's entry 10, 0x2c4648).

### 15.4 Animated meshes [verified: ELF 0x21a950, 0x21aa08; data. The player: not read]

- 147 meshes on 8 tracks (Aloha 16, Elysium 19, Megaplex 49, Merquery 32, Mesa 13, Pipe 4, Snow 9, Untracked 5) on
  1,450 instances. The model's f32 +0x0C is the animation's length in frames (30-120).
- The block (mesh +0x1C, relative to the mesh; 0xDEADBEEF none; 0x21a950 makes it a pointer, 0x21aa08 its tracks'):
  +0 f32[16] a rest matrix, +64 i16 [I: the vertex batch or node it drives], +66 i16 the track count, +68 u32 the
  track table's offset: (u32 key count, u32 offset) per track, 32-byte keys: f32[4] a value [I: an axis-angle or
  quaternion for a rotation track, a vector for a translation], f32 [I: a blend or scale], f32 the key's frame (the
  last = the model's length), 2 x 0.
- Who plays them: AnimObject (256) in the start entry on 381 instances (helicopters, fans, arch doors: `(30001, -1,
  -1, speed, 0, 1, 0)`), AnimDelta (257) on 58, AnimCombo (258) on 18; 726 instances have no slot set (Megaplex's
  buttons, spinners, `dynrampconveyor`; Aloha's `DynKicker`) [I: the block plays on its own]. The evaluator's
  allocation (1,728 bytes, 0x21aa98, from 0x186ec8) was found, not read.
- **Not ported** this round (drawn at rest, as T7B): the next round's (T7E) first item, with Tricky's model
  animation (T5F12: the animated instance's box over its poses) as the likely target form.

### 15.5 Runs (Linux -O0, lockstep, 1 human on the autopilot + 5 AI, seed 1)

| Track | Race: the human finishes (race tick, place), resets | Free ride (autopilot): the finish's height from tick |
|---|---|---|
| Aloha | 11,415, P2; 33 (10 breakables and the start area hidden) | 13,200 |
| Elysium | 21,250, P1; 16 (8 toggles) | 19,500 |
| Megaplex | 27,881, P4 (4 of 6 finish; the AI 24,442 first); 43 | the start is at the tube's bottom (one lift, then circles: below) |
| Merquery | 20,111, P1; 42 (4 toggles) | not reached: circles in the subway (below) |
| Mesa | 13,608, P1; 19 | 12,900 (3 resets; T7C: 3,273 in the river) |
| Pipe | 5,559, P2; 6 | 5,100 |
| Snow | 8,957, P1; 5 | 8,400 |
| Untracked | 14,958, P1; 17 | 14,700 |
| Warmup | 13,329, P5 (5 of 6 finish); 0 | 12,600 |

- **Megaplex's laps:** every rider's counter goes 4 -> 3 -> 2 -> 1 -> 0 at the marker; LapBoost lifts it up the shaft
  3 times (17 lifts in the race), ZBoost catches it, RandomBoost throws it out (18 draws, each different), and on the
  last pass `Tricky's lap counter 0: LapBoost lets it through` to the finish.
- **Merquery's glass ramp:** `glassramp_0` is a curved kicker (every face up, nz 0.71-0.99, rising 9.5 m, grip 0.5);
  the autopilot reaches its foot slowed by the gate's right post (`eventturnstructureR_01`) and cannot climb it under
  about 13.7 m/s. SSX 3's stall reset then puts it, by OG's rule, on its own AI path 10 past the jump zone (16,139 -
  17,442 cm; the reset at race tick 8,497 moves it from 16,270 to 17,456 cm): OG's own answer. No moving ramp, boost
  or missing force is involved. **Corrected (round T7R, §23):** the ramp was not ridable in the port: OG tags it as
  ground (its +0xFE ride surface, 14 = glass), the importer guessed a wall with no ride surface; the speed was not the
  cause.
- **The free-ride stalls** (not behaviours: no force or toggle within 60 m [I: the autopilot's path in free ride]):
  Megaplex after its first lift circles at (-4,500, 10,000, -5,250) by the rail-slide walls (path 9 at 10,374);
  Merquery after the ramp circles in the subway at (55,100, 133,200, -97,660); the race's autopilot passes both
  (Merquery's through reset volume 70). For the next round.
- **Determinism:** two Linux runs give the same tick log on Megaplex (93 lines, the RandomBoost draws included) and
  Mesa (46); Windows (D3D11 build) = Linux on both; the fork's new HEAD (94acd3e7, GB1's frustum lists) = the old
  base's runs.

- **Frames** (Linux software back end, scratch only, not in git): `crops/megaplex_lift_7830.png` (the rider rides up
  the shaft's tube at 75 mph), `megaplex_lift_7920.png` (thrown out over the top by RandomBoost; the camera jumps from
  z -40,780 to 641 between frames 7,830 and 7,860: ZBoost's snap to its target height), `aloha_breakable_5250.png`
  (the rider meets `ssxbreakable_2003`, the SSX panel, hidden on the hit: `trigger 0 (rider 0)`).
- **Gates:** both selftests; two imports and two compiles identical on all 9; validate; the Tricky importer and
  compiler give the same IR and files (Garibaldi, Megaplex, Elysium, Aloha); classic -O0 / -O2 identical (3,000 ticks);
  elf_check OK; trap 0, odr 0 new, override 0 findings, cc 0 fatal, layout OK (race.cpp +26 KB static); src and
  host unchanged (pun_check's scope).

### 15.6 Open, and questions for the user

- **Not ported:** the animated meshes (15.4), the debris (cMeshAnim on each `...junk` twin), particles (record 1),
  sounds (7, 11), signals (2, 8, 9, 10: Megaplex's buttons and conveyors, the fan pause, the cars), everything after a
  wait or a speed test (Mesa's rolling pipes at 75 km/h, Merquery's sewer wall at 60 km/h), forces started on another
  object by a hit (fanboostB, 5 on Megaplex), TrickTrigger fireworks, the Showoff time records (5, 14, 15: unused), OG's
  30 km/h reset start speed. Each importer run lists them in `unsupported` with counts.
- **Speed zones** (path code 16) are T7C's `speed_zone` (SSX 3's AI reads them); helicopters and fireworks are
  AnimObject / particles (15.4, not ported).
- **Q-OG8** Breakables, icicles, fences and glass vanish when hit; OG also shows a debris twin (`...junk`, a cMeshAnim
  node: pieces thrown for about 3 s [I]). Port the debris with the animated meshes next round?
- **Q-OG9** Aloha's `triggertopdissapear`, just below the start, hides the start area (its floor, buildA / buildB, the
  control room, the fire pots) once a rider passes [I: a PS2 memory / draw saving]. The port does as OG did. Keep it,
  or keep the start area on PC (memory pc-raise-hardware-limits)?
- **Q-OG10** OG puts a reset rider down at 30 km/h along its path; SSX 3 drops it from rest and gives its reset boost.
  Main's Q-OG6 asked for 30 km/h: it needs one host-only PC_HOOK in cResetControl::update (after putAt). Add it?

## 16. Round T7E: the animated meshes, the start chains, the 30 km/h reset (2026-12-07)

*OG importer 5 (`oganim.py`, `ogscripts.py`), IR 1.34 (IR.md 43), compiler 44 (COMPILER.md 40); one host-only hook,
`track_reset_end`. Main's answers to §15.6: Q-OG8 port the debris, Q-OG9 keep OG's start-area hiding behind one
flag, Q-OG10 add the reset hook.*

### 16.1 The animation player [verified: ELF; data (all 147 blocks)]

Supersedes §15.4's guesses (its "+64 vertex batch", "value / frame keys" and "plays on its own" were wrong).

- **The block** (mesh +0x1C): +0 f32[16] the mesh's **rest matrix** (row vectors), +64 u16 the **channel mask** (bit i
  = channel i), +66 i16 the channel count (the mask's bits, on every block), +68 u32 the channel table: per channel
  (u32 key count, u32 offset). A key is 32 bytes: f32 c0, c1, c2, c3, f32 start, end (frames), 2 x 0: SSX 3's
  tAnimRecord segment, a cubic at the absolute time.
- **The evaluator 0x1d7e00** (from AnimObject's pose step 0x19d570; one call per animated mesh): each masked channel
  takes its current key if start <= t < end, else the key search 0x1d8598 (the next key, then any key that holds t,
  **else the last key**) and evaluates ((c0 t + c1) t + c2) t + c3. Channels 0-2 are a translation (cm), 3-5 rotations
  about x, y, z in **radians** (0x218128's sine: 2 / pi at gp-21944), 6-8 a scale (masked on no block); an unmasked
  channel is 0. The matrix is Rx(c3) Ry(c4) Rz(c5) (each by Rodrigues about the unit axis, 0x1d7fe0), the scale under
  it, the translation in row 3. SSX 3's cMeshAnimFrame::update builds Rx Ry Rz of **minus** its channels in degrees.
- **The rest matrix is the pose at frame 1** (within 1e-4, every block of the 9 tracks): a mesh is drawn and collides
  there until a node plays it (0x21a900; the collision walk 0x21ed5c, methods 1-3, tests an animated model mesh by
  mesh in mesh k's frame x the instance: the rest matrix, or the node's state 0x19e140). The vertices are in the
  mesh's own frame: §15.4's import (T7B) drew them unposed.
- **Who plays them:** only an effect's type-0 record makes a node (AnimObject 256: init 0x19cc48, update 0x19d348,
  signal 0x19e0c8; AnimDelta 257: 0x19e5e0, update 0x19e688, signal 0x19e770; AnimCombo 258: 0x19e7d0). A node's
  record: +8 u16 the type (0 once, 1 cycle, 2 oscillate), +10 i16 (4: backwards), +12 from (-1: frame 1), +16 to (-1:
  the model's length, +0x0C), +20 the rate (rate x 30 / 60 frames a tick: rate 1 = 30 frames a second), +24 its range
  (0x210a68: rate + range x rand(-1, 1) = SSX 3's AIrangernd), +28 a lockout, +32 a random start (0x210a00 between
  from and to); AnimCombo adds +36 from2 (-1: to), +40 to2 (-1: the length), +44 rate2, +48 stop: Tricky's records 4
  bytes earlier, SSX 3's cAnimObjectNode / cAnimComboNode fields. AnimDelta plays only while its delta (+104) is
  above 0, spending |step| a tick; its signal 2 adds the argument (frames). **No slot set, no node: no animation**:
  Snow's 696 trees, Megaplex's buttons and conveyors, Merquery's cars stay at rest in OG too.
- **The port** (`oganim.py`, `ogobjects._model_ir`): a model with an animated mesh gets one IR node per mesh in mesh
  order, each with its rest matrix and its `anim` (IR 11.1): the keys' times / 30 (seconds), the coefficients x 30^3,
  30^2, 30, 1, the rotation channels x -180 / pi; gaps between keys (none on the disc start after 0) take the last
  key, as OG's search does. The compiler's existing own_collision / carrier_mats (COMPILER 15.3, 37) put collide part
  k at node k: the .wfx parts and sphere trees count the meshes on every animated instance (checked on all 9).
  Model size counts the animation (Megaplex's octocar, model 217, passed SSX 3's 128 KB with its keys: `_chunks`).

### 16.2 The start chains as scripts [verified: ELF; import]

- `ogscripts.py` rewrites OG's slot-0 effects (run when the world starts) as Tricky records and gives them to
  Tricky's `scripts.build` (TRICKY.md 17-18; IR 1.7): AnimObject / AnimDelta / AnimCombo -> Tricky's nodes (Speed and
  SpeedRange x 30), signals 2 / 8 -> Tricky 3 (AnimObject 1 a start delay x 60 ticks, 4 the time; AnimDelta 2), wait
  3 -> Tricky 4, apply 6 -> Tricky 7 (the instance's flat index). Any other record is passed as unknown (1000 + the
  record, 2000 + a node's kind), so its chain is not emitted and is counted: UVScroll (10), TexFlip (11), Flag (13),
  CrowdBox (17), AnimTexFlip (259), particles (record 1).
- **Scripts / bound instances:** Megaplex 11 / 109, Aloha 9 / 53, Elysium 4 / 57, Merquery 7 / 50, Mesa 3 / 46, Pipe
  2 / 65, Snow 4 / 54, Untracked 1 / 2, Warm Up 0. Animated instances with their own collision: Megaplex 32, Aloha 20,
  Elysium 4, Merquery 6, Snow 14. Megaplex's octocar has an AnimTexFlip: it stays at rest.
- **Not this round:** the hit chains' and signal entries' (2-6) animations: Elysium's iris (16.6).

### 16.3 The reset start speed [verified: ELF 0x1071f0; runs]

- OG's placement 0x1071f0 gives the rider 833.33 cm/s (gp-32432, 30 km/h) along its AI path's horizontal direction
  (0x19ba80, z 0) as it puts it down (0x109448). Rider rule `reset_from_rest` false (IR 1.34): the rules word's bit
  1 << 19 (member 17 only where used), hook `track_reset_end` in cResetControl::update as the reset hands the rider to
  natural air: x / y = 833.33 x the unit horizontal of cPath_getPathHeading at the path position; z is kept. Logged
  `rider R: the reset starts it at 833 cm/s toward (x, y), path position P`. SSX 3's and Tricky's tracks: unchanged
  (no rule, no bit; the hook returns at once).

### 16.4 Aloha's start area (Q-OG9)

- The default import keeps OG's behaviour (`triggertopdissapear_00` hides the start area once a rider passes). The
  importer's `--keep-shown triggertopdissapear_00` drops that trigger's dead toggles (5 of Aloha's 12), listed in
  `unsupported` as kept shown; the default IR is byte-identical to the flagless one.

### 16.5 Debris (Q-OG8): read, not ported [verified: ELF 0x12d4f8; data]

- MeshAnim (node 20, init 0x12d4f8, 1,920 bytes; 44-byte record): +8 i32 the type, +12 drag, +16 life (s; x 60
  ticks), +20..+28 a start velocity (zero: the contact's direction x its speed x 0.8, gp-29784; else used as given),
  +32..+40 the disperse: Tricky's MeshAnim (scripts.py: 0x1466b8) 4 bytes earlier with no VelScale word (OG's is the
  constant 0.8 on the contact term). All 433 on the disc are type 0 (Aloha 7, Elysium 89, Megaplex 99, Merquery 29,
  Mesa 45, Snow 5, Untracked 159), 18 with a start velocity; none in a slot set directly: they are applied (record 6)
  to hidden `...junk` twins by breakables' hit chains (T7D).
- The port's target is SSX 3's MakeMeshAnim on the twin, as Tricky's (`MESHANIM_TYPE`, the twins kept hidden), run
  by the hit. OG's hits are T7D's toggle triggers in pc/tracks, not SSX 3 collide scripts, so a hit must start the
  twin's MakeMeshAnim from pc/tracks (or the breakables move to collide scripts): left for the next round.

### 16.6 Why riders stall: Merquery's glass ramp, Elysium's iris [verified: runs; ELF]

- **Merquery's race:** the autopilot (pc/net's input bot: steer at IntersectPos, tuck) reaches the glass ramp's foot
  below the 13.7 m/s it needs (§15.5) and circles there at 7 m/s: never slow enough for SSX 3's stall reset, so the race
  never ends (r1, r2: 80,000+ ticks at (-20,200, 84,300, -39,600)). T7D's run stalled by chance. OG's own guards are two
  stuck accumulators: +612 (0x1100d8: 1 - the dot of successive hit normals, decaying x 0.956 a frame, a reset at 4.49)
  and +640 (0x110cb0: grinding a wall slowly); both need wall hits, which a rider circling on open snow does not make. A
  human steers out: the autopilot's limit, not a missing behaviour [I: no OG mechanic found that resets a rider circling
  freely]. **Corrected (round T7R, §23):** the stall was the port's: the glass ramp had a wall and no ride surface
  (OG's +0xFE tag not read), so riders crashed on it and circled below it.
- **Elysium's iris** (`iris_00`, 10 animated blades, sphere bodies) at the finish: its rest pose is **closed** (a 13
  cm hole at frame 1, 14.5 m at frame 50; the instance box is the open pose's). A rider hitting one of the 10
  `iristrigger` boxes 40-60 m before it runs effect 45 (Debounce, sound, its own State 2, apply 46 to the iris);
  effect 46 is AnimDelta (+3 frames: signal 2) + a 2 s wait + State 2: the iris dies (hidden, no collision) 2 s
  after the first trigger. T7D's toggles run only what a hit runs at once (no waits), so the iris now stays closed
  and solid: riders pass it only by resets (r2: the autopilot finished P6 after 9 resets; the AI 2-7 each). T7D drew
  it unposed (a 50 cm hole) with its spheres unposed, and its riders passed [I: between those spheres]. **Next:** a
  delayed toggle (the wait in ticks, a tick ring as hits.cpp's for rollback).

### 16.7 Runs (Linux -O0, lockstep, 1 human on the autopilot + 5 AI; fork at OM1b + T7E)

| Track | Race: the human (resets) | the AI | Free ride |
|---|---|---|---|
| Aloha | P3, 13,529 (5) | 2 of 5 finish | the bottom (56 m from the finish area) |
| Elysium | P6, 46,456 (9: the iris, 16.6) | 5 | the bottom (10 m) |
| Megaplex | P6, 53,995 (11: the tube's bottom) | 5 | circles at (-5,200, 10,500, -5,300) (T7D's spot) |
| Merquery | not reached: circles at the glass ramp, 2,408 m left (1,500 s) | 5 | **the bottom** (26 m) |
| Mesa | P4, 14,418 (7) | 3 | the bottom (94 m) |
| Pipe | P2, 5,559 (0) | 1 | the bottom (16 m) |
| Snow | P1, 9,017 (1) | 0 (ended at the human's finish) | the bottom (66 m from the human's race finish) |
| Untracked | P1, 14,582 (0) | 0 (likewise) | the bottom (20 m) |
| Warm Up | P5, 13,329 (0) | 4 | the bottom (50 m) |

- **Free ride** (900 s, no finish line in free ride): the autopilot's last position against the race's finish area
  (a finished rider's last logged position). 8 of 9 reach the bottom; Merquery now does (why it no longer circles
  in the subway was not followed: the animated scripts change the AI's random draws, and the reset start);
  Megaplex still circles at T7D's spot (its cause not found: no force, toggle or animated object there).

- **Megaplex** is slower than T7D's run (27,881, P4): the autopilot circles at the tube's bottom (z -46,500) for
  about 20,000 ticks before LapBoost lifts it (each lap likewise); the 30 km/h reset start changes where it circles
  (worlds without the rule: 31,561, P5). No animated object near (the fans have no collision).
- **Determinism:** two runs give the same tick log on Megaplex (180 lines), Mesa (49) and Elysium (155); the fork
  rebased onto QK1 + OM1b gives the same results; Windows (D3D11 build) = Linux on Mesa (49 lines) and Pipe (19); a
  second Linux run = the first on both.
- **Gates:** selftests (OG: the animation block's decode, times, units, last-key rule, matrix); two imports and two
  compiles identical on all 9; validate clean on all 9; Tricky's import unchanged (Alaska, Aloha IR byte-identical);
  classic -O0 and -O2 identical (3,000 race ticks); elf_check (checksum OK, hybrid byte-identical); trap 0, odr 0
  outside the baseline, override_check 0 findings (138 hooks), cc_check 0 fatal, pun_check at its baseline, layout
  9.6 / 9.9 MB below the arena (Linux / Windows).
- **Frames:** the Megaplex tube's bottom from the rider's camera (frames 780-870, 2,400-2,610 hold the fans' boxes
  in view); the fans lie in the shaft below the floor and were not made out by eye: the animations' playing is not
  confirmed on screen this round.

### 16.8 Open, and questions for the user

- **Open:** debris (16.5); Elysium's iris (a delayed toggle, 16.6); the hit and signal entries' animations
  (AnimDelta / AnimObject started by a hit or a signal, as the iris's); particles, sounds, signals and waits outside
  the start chains, speed tests; UVScroll / TexFlip / AnimTexFlip / Flag / CrowdBox start chains; a frame check of
  a playing animation; the autopilot at Merquery's glass ramp (a test-tool limit: a reset button for the bot, or the
  bot's own stuck rule, would be pc/net's).
- **Q-OG11** Elysium's finish iris is closed at rest and opens only through its triggers' delayed chain (16.6):
  port the delayed toggle (the iris spins 3 frames, then vanishes 2 s after the first rider), or open it at once?
- **Q-OG12** Megaplex's buttons and conveyors, Merquery's cars and Snow's trees carry animations that OG never plays
  (no node starts them): leave them still, as OG does, or play them on PC behind the classic gate?

## 17. Round T7F: the delayed toggles, the toggles' start scripts (Elysium's iris) (2026-12-07)

*OG importer 6 (`ogbehaviours.py`, `ogscripts.py`), IR 1.35 (IR.md 44), compiler 45 / behaviour member 18 (COMPILER.md
41), pc/tracks race.cpp. Main's decisions: Q-OG11 port OG's delayed toggle exactly; Q-OG12 unplayed animations stay
still (T7E's); Q-OG8 port the debris (not reached this round: 17.4).*

### 17.1 The wait and the delayed toggle [verified: ELF; data; runs]

- **The wait** (record 3, 0x12320c): the f32 at +4 goes to the player's +64 and the reader returns 0 (the player
  sleeps). The player's update (0x122f48) takes gp-29984 (f32 1/60) off it each frame while it is above 0 and runs
  the next records on the frame the result falls below 0: 121 frames for 2.0 s (the f32 arithmetic), 2 for 0.03 s.
  An applied effect runs at once: 0x123304 builds a player on the target (0x122ca8) and calls its update.
- **The importer:** a hit chain's State 2 (on its own instance or, through an apply record, on another) behind waits
  alone (no speed test, record 4, before it) is a toggle with `delay` = the waits' sum. On the disc: Elysium's
  `iris_00` (2.0 s after any of its 10 `iristrigger` boxes) and Merquery's `highwaytrigger_00` (an undrawn solid wall,
  flags 0xa0, whose hit breaks `highwaygood_00` at once and which goes 0.03 s later: T7D-T7E kept it solid for good).
  Mesa's rolling pipes (a speed test first) stay listed.
- **The runtime:** a delayed group records its first-hit AI tick (later hits of its triggers do nothing: each OG
  trigger is dead after its hit) and applies its actions DelayTicks later (the countdown above, in f32), whoever is
  where then; the tick lives in a per-tick ring for the rollback (COMPILER.md 41).

### 17.2 The iris opens: the toggle's start script [verified: ELF; runs]

- **T7E's "+3 frames" was a misread:** effect 46's signal record (8) is (i32 2, f32 0x42400000 = **48.0**); AnimDelta's
  signal handler 0x19e770 adds the f32 argument (0x123130 passes +8 in $f12 unscaled) to its delta (+104). The iris
  plays frames 1 -> 49 of its 50 (a 13 cm hole -> about 14.5 m) at 0.5 frame a tick: open in 96 ticks (1.6 s), open
  for 25 more, gone at 121. Its collision follows the blades (its sphere bodies on the mesh nodes, OG's collision walk
  of an animated model; the port's own_collision record, T7E 16.1).
- **The port:** a toggle made through an apply record collects the applied effect; its records before the first wait
  that are animation nodes or signals go through Tricky's `scripts.translate` (ogscripts.py: AnimDelta ->
  MakeAnimDelta Type 0, From 1, Speed 30; signal 2 -> Signal 140 48) into an unbound script, the toggle's `script`;
  the applied effect's State nodes are the toggle's own; anything else there (a sound, particles) is counted in
  `unsupported`. pc/tracks runs it once when the group starts (cWScriptMan::runScript1): the AnimDelta is SSX 3's
  node (game memory). A scratch-only log showed the node made at the trigger's tick with delta 1.6 s, draining 1/60 a
  tick to 0 at +96, and the iris hidden at +121 (flags & ~0x63).

### 17.3 Runs (Linux -O0, lockstep, 1 human on the autopilot + 5 AI, seed 1; fork 92cf28c1 + T7E + T7F)

- **Elysium:** the human P2 at race tick 20,620, 0 resets (T7E: P6 at 46,456 after 9 resets at the closed iris; T7D:
  P1 at 21,250); an AI hits `iristrigger` first (AI tick 20,140) and finishes P1 at 20,262. Two runs identical (69
  tick lines); Windows (D3D11 build) = Linux.
- **The other tracks:** Aloha, Megaplex, Mesa, Pipe, Snow, Untracked and Warm Up give T7E's tick logs line for line
  (their behaviour members are unchanged: version 16 / 17, the BIGs byte-identical); Merquery (member 18) gives T7E's
  first 82 tick lines (to race tick 24,600): no rider meets `highwaytrigger_00` there, and the autopilot circles at the
  glass ramp as in T7E 16.6 (an AI finishes at 19,204).
- **Gates:** both selftests; two imports and two compiles identical on all 9; validate clean on all 9; the Tricky
  compiles of Elysium, Megaplex and Garibaldi byte-identical to compiler 44; classic -O0 and -O2 identical (3,000
  race ticks); trap 0, odr 0 outside the baseline, override_check 0 findings, cc_check 0 fatal, pun_check at its
  baseline, fmt_check 0 SHORT; layout 9.8 MB below the arena (race.cpp 182 KB static: the trigger / target records
  grew; the delay ring is on the heap). src unchanged by this round.
- **Not seen on screen:** in the race the human reaches the iris after it is gone (an AI opens it); a free ride with
  frames every 6 ticks on the software back end was too slow to reach it (stopped at tick 3,900). Frame crops of the
  opening are open.

### 17.4 Open (items 2-4 of the round's brief, not reached)

- **Debris (Q-OG8):** the junk twins (`...junk`, flags 0) are not IR instances (ogobjects drops them); the breakable's
  toggle (at once, its own State 2) would carry a start script with MakeMeshAnim on the twin (OG's MeshAnim, 16.5:
  Tricky's record 4 bytes earlier, VelScale the fixed 0.8). SSX 3's MakeMeshAnim reads the contact from
  cWScriptMan::CollideInfo (its zero-velocity case: the contact's direction x speed x VelScale), so StartGroup must
  set a tCollideInfo from the hitting rider (hits.cpp's Contact) while the script runs. The twins have no collision
  [I: OG's debris is presentation only; check cMeshAnim's update 0x12d4f8 for a collision test].
- **The other effect kinds** (hit- and signal-started animations beyond applies, particles, sounds, signals, speed
  tests): the start-script path above takes an applied effect's animations; a hit chain's own (its owner's) records
  and sounds (OG record 7 onto SSX 3's PlayAudio) are next.
- **Merquery's autopilot at the glass ramp:** not investigated this round (T7E 16.6's finding stands).

## 18. Round T7G: SSX (2000) in Track Packs; debris; the other effect kinds; Merquery's glass ramp (2026-12-07)

*Brief tools/.harness/port/BRIEF_T7G.md; fork 4c7bc020 + the round's patches (OG importer 7), workspace aae534c. Main's
decisions: Q-OG4 the game's own titles (checked below), Q-OG7 "Warm Up", Q-OG8 port the debris, Q-OG12 unplayed
animations stay still. Addresses are SLUS_200.95's, read in a scratch disassembly (not kept).*

### 18.1 The SSX 2000 tab: titles, modes, text, pictures [verified: ELF; disc; runs]

- **Titles** are the course table's (0x27e140, +4): Snow Dream, Mesa Blanca, Pipe Dream, Tokyo Megaplex, Elysium Alps,
  Aloha Ice Jam, Merquery City, Untracked, Warm Up: the importer's titles already (OG.md 1, 14.1). AMERICAN.LOC holds
  no short course names (its descriptions say "Mesablanca", "Merqury City Meltdown", "PipeDream"); the executable's
  table is the menus' source.
- **Which modes each course offers** is data: the track select screen (cFE3DTrackSelectScreen, its constructor
  0x177e90) lists 8 courses (0x283860: Snow, Elysium, Mesa, Merquery, Megaplex, Pipe, Aloha, Untracked) and for each
  calls 0x154598, which tests bit `course` of the word for the current game mode (0x27ba88) in a 9-word table at
  **0x2aed90: the courses the mode leaves out** (0x2aedb8 is its complement, the ones it can unlock). OG's game modes
  (the jump table 0x2b1200 of 0x1798b8; 0x1024d0 starts the clock in 3 / 5; 14.2): 1 Freeride, 2 / 4 Race (Single
  Event / World Circuit), 3 / 5 Showoff, 6 Warm Up. The words: Freeride 0x400 (all but Warm Up), Race 0x608 (not Pipe
  Dream, Untracked, Warm Up), Showoff 0x640 (not Aloha, Untracked, Warm Up), Warm Up 0x37b (only Warm Up). The
  description texts agree: Pipe Dream "constructed for the sole purpose of showing off", Untracked unlocked "in
  Freeride".

| Course | OG offers | Track Packs |
|---|---|---|
| Warm Up | Warm Up (mode 6) | Free Ride (alone, no clock [I]; its prompts, race-line code 22, not ported) |
| Snow Dream, Elysium Alps, Mesa Blanca, Merquery City | Race, Showoff, Freeride | Race, Slopestyle, Free Ride |
| Tokyo Megaplex | Race, Showoff, Freeride | Race, Slopestyle (listed, not built: below), Free Ride |
| Pipe Dream | Showoff, Freeride | Slopestyle, Free Ride |
| Aloha Ice Jam | Race, Freeride | Race, Free Ride |
| Untracked | Freeride | Free Ride; since round BC1 the backcountry's Race and Jam too (section 37) |

  No Big Air (Big Air Dome, course 7, is not on the disc) and no Super Pipe: OG has no such kind of course.
- **Slopestyle = OG's Showoff.** OG's Showoff rides the race's own .aip (the world loader's names: no other paths file,
  0x2be068) with a clock: 0x1024d0, in modes 3 / 5, sets the rider's clock to the course table's word at +12 / 100.0 s
  (Snow 88.45 s, Mesa / Elysium 83.45, Pipe 154.56, Megaplex 60.00, Merquery 140.00), and each time gate (race-line
  code 12) adds its argument in seconds (14.2). The importer (version 7) writes `race_freestyle.json` (IR 1.10) on the
  six Showoff courses: the race chunk, the race's six lanes, `rules.time_limit` = that word; Megaplex keeps the lap
  gate's marker. Manifest `event.modes` gains freestyle there; the free ride and race worlds are byte-identical to
  importer 6's (checked: Snow). OG's Showoff medal thresholds were not read (no `medals`: open).
- **Megaplex's Slopestyle is not built:** its 2 time gates pass 4 times (4 laps in every mode: 0x1054d8 tests the
  course only), 8 checkpoints over SSX 3's 6 (cPathSys::CheckpointList[6]; the compiler refuses). The browser lists it
  greyed with the JSON's `unbuilt` line, "Not available on this track yet: its world could not be built." Raising
  the host's checkpoint list (pc-raise-hardware-limits) is open.
- **Descriptions:** AMERICAN.LOC (UTF-16) holds eight blocks of six strings (location, difficulty, vertical drop,
  length, description, unlock line) from "Japan": Snow, Elysium, Mesa, Merquery, Megaplex, Aloha, Pipe, Untracked;
  each unlock line names its own course, which track_fe.py checks. Warm Up has no block: its line is the loading tip
  "The Warm Up course is a great place to practice your technique. ...".
- **Pictures:** the loading picture of each course, picked by 0x2171f0 (course -> picture, jump table 0x2bd840) from
  0x2bdb10's files: snow, elys, mega, mesa, icej, merq, pipe, untr and, for Warm Up, **circ.ssh** ("WARMUP" written
  on it). Each is a 512 x 512 8-bit SSH (263,232 bytes); the front end's picture buffer takes 68,000: track_fe.py
  halves it (each 2 x 2 block's mean, as the nearest palette colour: 66,624 bytes) and reorders its palette as
  Tricky's (FE.md 3).
- **play.sh** converts the nine courses from the user's image (SSX3_OG_ISO, default `builds/SSX (USA).bin`) into
  `builds/x/tracks/og_<code>/` (OG_<CODE>_F always, _R / _S where offered) and adds their mounts to ssx3.bat beside
  Tricky's. The online hub lists them under its SSX (2000) tab (the Track Packs registry; Quick Match's pools and the
  lobby's sheet treat every pack alike).

### 18.2 Debris (Q-OG8) [verified: ELF; data; runs]

- **What OG does:** 45 hit chains on Mesa (Snow 5; 433 cMeshAnim records on the disc, 16.5) have one form: the
  breakable's own State 2 at once (and on `ssxbreakable` a sound), then an apply record (6) giving a junk twin
  (`woodfenceAjunk`, `woodfenceBjunk`, `ssxbreakablejunk`, `holecoverJunk`; flags 0: undrawn, no collision) an
  effect holding one cMeshAnim (node 20). The effect player's constructor (0x122ca8) copies the hit's 64-byte contact
  to +80 (and the intersection to +144), the same tCollideInfo as SSX 3's (Pos, Direct +16, Reflect, Vel +48); the
  node factory (0x1234c8 -> 0x123ec8) passes it to cMeshAnim's init (0x12d4f8).
- **cMeshAnim's init:** type +8, drag +12, life +16 x 60 ticks, disperse +32..+40. A start velocity of zero takes the
  contact's direction x |its speed| x 0.8 (0x12d68c-0x12d6dc; gp-29784 = 0.8); a non-zero one is used as given, in
  world space: no turn by the matrix, no scale (Tricky's 0x1466b8 turns and scales it). Then the instance's live flags
  lose 0x2 and gain 0x4: SSX 3's cMeshAnimNode does the same `(m_iFlags & ~2) | 4`, its descendant. Per mesh
  (0x12d870): a spin of (8 rand + 2) / 60 rad a frame (gp-29780 = 1/60), as Tricky's, and the velocity / 60 a frame
  (gp-29776) plus the disperse at random.
- **Presentation only:** cMeshAnim's update (vtable 0x2a9178: 0x12dc68) calls only 0x1223f0 (the node base),
  0x218128 and 0x12f0f8 (leaf math); no collision test is reached, and the twins have no collision record in OG or
  in the port. In SSX 3 the node's randomness is BXrand (cMeshAnimNode_init), the presentation stream
  (online/COVERAGE.md), so the riders' state never depends on it.
- **The port (importer 8):** `ogbehaviours.twins` keeps those twins as hidden instances (IR 1.7 `hidden`, provenance
  `twin: debris`; none splits into model groups). OG throws each mesh of the twin on its own, and SSX 3's
  cMeshAnimNode moves each node of the model, so a twin's model gets one identity node per mesh (an unanimated model
  is otherwise one node): `woodfenceAjunk` 11, `woodfenceBjunk` 4; `ssxbreakablejunk` and `holecoverJunk` have 32
  meshes, over cMeshAnimNode's 24 (Qrot / Axis / Angle[24], the constructor's 24 local matrices): mesh k goes in node
  k % 24, so 8 pairs fly together [I: the only deviation; raising the host's 24 is open]. A breakable's own toggle
  carries a start script (IR 1.35 `script`)
  with MakeMeshAnim on its twin: OG's record rewritten as Tricky's (VelScale 0.8; a non-zero start velocity as
  VelX..Z with VelScale 0). Mesa: 45 scripts, one per breakable (Life 3 s, Drag 0.04, Disperse 300 / 300 / 200).
  `pc/tracks` StartGroup sets cWScriptMan::CollideInfo for the script, as doOnCollideScript does: the trigger box has
  no surface, so the contact is the hitting rider's motion (position, velocity direction, back along it, its speed as
  the closing speed [I: a head-on hit]); the pointer is restored after the call.
- **Seen** (Windows, D3D11, Mesa race, the autopilot): rider 0 hits `ssxbreakable_300` (the yellow SSX snowflake) at
  frame ~3,795; the next frames show the flake's junk thrown forward and spinning (crops `debris_mesa_flake.png`, one
  node, and `debris_mesa_pieces.png`, one node per mesh; scratch, not kept). The pieces part slowly (disperse up to
  3 m/s against the 0.8 x rider speed they share), as OG's. Debris scripts started in the races: Snow 2, Mesa 1,
  Elysium 3 (+ the iris), Aloha 3, Merquery 2, Untracked 2. The riders' tick logs are identical with one node and with
  one node per mesh (Mesa, whole race), so the debris changes nothing the game state holds.
- **The play folder:** play.sh converts again when the importer is newer than a course's worlds, so the user's next
  play.sh run rebuilds the nine courses with the debris (importer 8).

### 18.3 The other effect kinds (not ported) [verified: disc; ELF]

- **Sounds (record 7):** OG's banks are EA BNKl **version 4** (`mesablanca1.bnk` 113 patches, `...crowd.bnk` 16), in
  `DATA/AUDIO/AUDIO.BIG` by name; `DATA/CONFIG/BANKS.INF` names each course's MAIN / BANK / SWAP / CROWD banks as
  Tricky's (TRICKY.md 22.1). Tricky's path (importer `sounds.py`, IR 1.11 `sounds.json`, `pc/tracks/sounds.cpp`,
  `PlayAudio SoundId = patch | frames << 8`) reads version 5: OG needs a version-4 reader and record 7's id read
  against bank 2. Not done this round; every record 7 stays counted in `unsupported` (Mesa: 1,078 at once, 70 after
  a wait).
- **Particles (record 1), speed tests (record 4) and the hit chain's own other records** (Debounce, Roller, State
  behind a speed test): not done; counted in `unsupported` as before (OG.md 15).

### 18.4 Merquery's glass ramp

Not investigated further this round: T7E's finding (16.6) stands (the autopilot's limit; no OG rule found that resets
a rider circling freely). **Corrected (round T7R, §23):** not the autopilot's limit; the glass ramp missed OG's
ride-surface tag in the import.

### 18.5 Gates (fork db5b84f5 + T7G (2), Linux -O0 lockstep unless named; 1 human on the autopilot + 5 AI)

- **Races, all 9** (importer 8 worlds; no fault): the human finishes on 8: Snow P1, Untracked P1, Elysium P2, Pipe
  P2, Aloha P3, Mesa P4, Warm Up P5, Megaplex P6 (+504 s, 11 resets); Merquery does not (the autopilot circles at the
  glass ramp, 16.6; 18.4).
- **Free ride:** 600 s runs (stick forward, the autopilot); the human reaches its lowest point and stays there on 8:
  Snow (z -106,854, T7E's bottom), Untracked, Aloha and Pipe within 16,000-73,000 ticks; Mesa, Elysium, Warm Up and
  Merquery (z -122,657, past T7E's subway stall) only after 320,000+ ticks of stalls and resets. Megaplex stalls
  after its first lift (z -5,306: T7E's stall, 16.7).
- **Determinism:** two Mesa races (one-node and per-mesh debris worlds) give identical tick logs over the whole race
  (52 lines). **Windows = Linux** (D3D11, hidden): Mesa and Snow, identical tick logs to race tick 4,500 (the debris
  hit included).
- **Imports:** all 9 imported twice: IR and compiled worlds identical; validate 0 errors; the OG and Tricky selftests
  pass; the importer's check passes (Mesa). Tricky: Garibaldi's F / R / S recompiled byte-identical (importers/tricky
  and the compiler unchanged).
- **Host checks** (this round's builds): trap_check 0; odr 4 weak symbols, all in the baseline; override_check 0
  findings; cc_check 0 fatal; fmt_check 0 SHORT; pun_check counts equal to db5b84f5's; layout_check: no image
  reaches the arena. The PS2 build is untouched (pc/tracks only): classic -O0 / -O2 and elf_check are main's full
  check.
- **Item 1** (18.1): the SSX 2000 tab at 16:9 and 4:3, Megaplex's modes, the Tricky tab unchanged (crops), races
  started from the menu on Snow Dream and Elysium Alps, hub_check --lobby on OG_SNOW: PASS.

## 19. Round T7H: SSX (2000)'s sounds; the speed tests (2026-12-07)

*Fork 1050c990 (T7H 1: the sounds) and T7H 2 (the speed tests); importer 10, IR 1.37, compiler 47. Brief:
tools/.harness/port/BRIEF_T7H.md.*

### 19.1 The course banks: BNKl version 4 [verified: ELF; disc]

- **The header** (OG's SNDbankadd 0x225530): "BNKl", u8 version 4, u16 the patch count at +6, u32 the header size
  at +8, u32 the sound-memory size at +12. The word at +16 is 0xFFFFFFFF and OG never reads it: it uploads only the +12
  section, in 12 KB pieces. SSX 3's SNDbankadd reads version 5 (include/ealib/sballoc.h BANKVER5) and uploads
  `iopcpusize` (+16) first. The import therefore writes version 5 with `iopcpusize` 0.
- **The patches** (parsetimbre 0x2297d0: stc tags 0..37, stp tags 128..161; playpatch 0x22a0e8: every timbre that
  matches the key and velocity plays, as in SSX 3) use version 5's tag stream, with three differences:
  - 0x9c / 0x9d are OG's absolute channel azimuths (mono 255; stereo 0xFF1FFF / 0xDFFF). SSX 3 adds the tag to its
    own `srcchancfg3d`, so the converter drops them.
  - 0xa0 is the codec: 5 = PS-ADPCM (the default), 10 = EA-XA, 4 = MicroTalk.
  - 0xa1 = 2 selects OG's render mode 4 (the IOP CPU mixer), which SSX 3 ignores. Only PS-ADPCM timbres are kept:
    Snow's one EA-XA patch is dropped and listed.

  The samples are repacked and 0x88 / 0x89 rebased (`ogsounds.convert`).
- **Which bank:** DATA/AUDIO/BANKS.INF's section whose name appears in the course file name. OG's slots are MAIN 1
  (0x1fa51c), BANK 2 (0x1fa564: the course bank, the one record 7 plays from) and CROWD 3 (0x1fa5a8). The port
  attaches the converted bank to SSX 3's slot 8, as it does Tricky's (pc/tracks/sounds.cpp).
- **Kept** (the patches some hit chain plays): Aloha 6 patches (242,288 bytes), Elysium 9 (290,528), Megaplex 12
  (248,832), Merquery 5 (194,432), Mesa 5 (184,960), Pipe 2 (100,224), Snow 4 (219,408), Untracked 6 (107,712).
  Warm Up has no hit sound, so it has no sounds chunk.

### 19.2 Record 7 (PlayAudio) on the hit chains: box hits [verified: ELF; data; runs]

- **What OG does.** 0x1233d0 calls 0x1fe810(audio, owner, id), which plays bank 2's patch `id` at the owner's
  position (matrix row 3). It keeps a play history (check 0x1fd470, add 0x1fd948, 50 frames). It sets one distance,
  100.0 (0x1fe9dc), at +8448. By the array order that field is SSX 3's `mVanish` (the fall-off range, Dist2Vol), with
  `mRadius` (the cut-off) left 0. Tricky sets 30 for both.
- **When a hit plays.** The hit dispatch 0x122e10 asks the owner's node (+256), if it holds one, through vtable
  +100. The base 0x122ca0 refuses; Debounce (vtable 0x2a9348), Boost and DeadNode keep it. So:
  - a chain with State 2 or a pickup plays once;
  - a first node Debounce (init 0x126a10: f32 +8 s x 60 frames, 0x126a3c) holds the sound back that many frames
    after it plays, then ends itself (0x126ac8). One of 0 frames or fewer never ends (Megaplex's -1 s): once;
  - another first node: once [I];
  - no node: every hit, which the 50-frame play history spaces out.
- **In the port:**
  - the .snd member's version 3 (IR 1.36 `box_hits` and the world `vanish`; COMPILER.md 42; Tricky's stays version
    2). Each box hit is its trigger box, the position it plays at, the patch, once, and the Debounce frames. The
    trigger box is the collision box grown by the rider's 100 cm sphere, as the toggles' are.
  - pc/tracks/sounds.cpp BoxTick tests riders 0-5 each AI tick and plays through the world-sound path (positional,
    mVanish 100 m).
  - It is presentation only (not in the rollback set): a Mesa race with and without box hits gives identical tick
    logs.
- **Box hits per course:** Elysium 1,660; Untracked 1,283; Mesa 994; Snow 720; Megaplex 168; Merquery 165; Aloha
  56; Pipe 7.
- **Listed, not played:**
  - the slot-4 chains (Elysium 40, Megaplex 89: the glass breaks);
  - sounds after a wait or a speed test (Mesa 70, Merquery 1);
  - Mesa's patches 24 and 66, which are not in its bank (OG plays nothing for them either).
- **Heard (captured, not played aloud).** A hidden Windows run with SSX3_AUDIO=wav and SSX3_TRACK_SOUND_LOG=1 on
  Mesa: the first box sounds (patch 82, flags) key on at 11.88 s, and patch 3 at 13.22 s, panned (vol 0/28) and
  peaking about -20 to -11 dBFS with only the SPU2 kept (SSX3_AUDIO_SOLO=spu2). Against a run without box hits, the
  WAVs first differ at those times (A-B about -38 to -25 dBFS). Windows and Linux give the same sound and voice-start
  log. Tricky (Garibaldi, base vs this round's host): 67.7 s of identical PCM and an identical voice log.

### 19.3 OG's ambient SoundBoxes (the .wds member): read, not ported [verified: ELF]

- **The member.** Loaded at 0x2220ec into a 112-byte manager (ctor 0x1653c8, load 0x1654b0, unload 0x165520). It
  is a grid of cells: (id, count, first index) and u32 indices into 124-byte boxes.
- **Each frame** (0x1049b0 onwards) takes the viewport camera's cell (0x165780) and tests its boxes (0x165150 by
  shape +48; shape 1 is a sphere: |camera - +0| <= f32 +40, 0x1652f0). Flags +64: 1 inside, 2 playing.
- **Entering** a box starts a type-10 node (vtable 0x2aff78; start 0x164c50).
  - Its play test 0x164da8 plays 0x202518(audio, box) when player 0's speed (0x189b78 +224, x 0.036: km/h) is at
    least f32 +92 x 0.0036 [I].
  - Sound ids of 128 and above take 0x202518's own path: a per-id table and bank slot 4.
  - After the camera leaves, the sound lingers +76 frames (100 if 0), then stops with a 0.5 s fade (0x1f5d08, when
    +52 == 1).
- **Not ported:** it needs the slot-4 bank and the per-id table that 0x202518 reads (not followed this round).
  Warm Up has no boxes.

### 19.4 The speed tests (record 4) [verified: ELF; data; runs]

- **What OG does** (0x12321c).
  - Kind +4: 0 tests the rider's speed (+224 = the length of the velocity +208, cm/s); 1 tests a random draw
    (0x210a00, 0..1).
  - Flags +8: for kind 0, flags 0 ends the effect when f32 +12 < the speed (cm/s, as given), and flags 1 ends it
    when the speed < +12 x 27.7778 (gp-29980: km/h). The random kind compares the same way.
  - Returning -1 makes the player loop (0x122fb8) destroy the effect. With no rider the test passes.
- **On the disc:** only kind 0, flags 1:
  - Mesa's 138 `railPipesBottom` (75 km/h): a Roller node (0), a 2 s wait, then State 2;
  - Merquery's `sewerwalltrigger` (60 km/h): its own State 2, a sound, and three applies (the wall's State 2, the
    junk twin's MakeMeshAnim node 20, the dust emitter's particles).
- **In the port:**
  - the toggles a speed test gates carry it on their trigger boxes (`speed_min` / `speed_max`, cm/s; IR 1.37, IR.md
    46). The behaviour member 19 has a 60-byte trigger (COMPILER.md 43), and race.cpp's SpeedOk checks it.
  - The delayed toggle groups go from 32 to 256 (Mesa 138; memory pc-raise-hardware-limits).
  - Mesa's pipe dies 2 s after a hit at 75 km/h or more. It stays where it stands until then: the Roller's roll is
    not ported.
  - Merquery's wall goes when its trigger is met at 60 km/h.
- **Listed:** the Roller node, the sewer wall's debris and dust (not started), and the sound after the test.
- **Runs:** in the Mesa race the human finishes P4 at race tick 14,418 (as in T7G), and 20 pipe groups start on their
  speed test (log `toggle group N starts at AI tick T`).

### 19.5 Not done this round

- **Particles:** record 1 (emitters, spline paths, scripts) and Snow Dream's snowfall and fireworks (from the user's
  feedback; main's next round), the hit chains' particles.
- **The other records:** signals (2 / 8), the node switches (9 / 10), the random speed test (kind 1, not on the
  disc).
- **Not yet started:** OG's ambient SoundBoxes runtime (19.3), Megaplex's slot-4 glass break sounds, the sounds after
  a speed test.
- **The two autopilot stalls**, not investigated:
  - Merquery's glass ramp. This round's race finished anyway: the autopilot circles there for about 2 hours of race
    time, then gets through. No OG rule was found that resets a rider circling freely (16.6).
  - Megaplex's free ride after its first lift (16.7).

### 19.6 Gates (fork 1050c990 + T7H (2), Linux -O0 lockstep unless named; 1 human on the autopilot + 5 AI)

- **Races, all 9.** The human finishes all 9:
  - Snow P1 (9,017), Untracked P1 (14,582), Elysium P2 (20,620), Pipe P2 (5,559), Aloha P3 (13,529), Mesa P4 (14,418),
    Warm Up P5 (13,329), Megaplex P6 (53,995, 11 resets);
  - Merquery P6 at 443,811 (+7,077 s), after circling at the glass ramp.

  Free ride was not rerun.
- **Determinism:** two Mesa races give identical tick logs (109 lines). **Windows = Linux** (D3D11, hidden): Mesa to
  race tick 6,000 (a pipe's speed test included) and Snow to 4,500 give identical tick logs. The Windows sound run
  matches too (19.2).
- **Imports:**
  - all 9 imported twice: the IR and the compiled worlds are identical; validate reports 0 errors (Megaplex's
    Slopestyle still fails its compile at base too: 8 checkpoints);
  - the OG and Tricky selftests pass;
  - Tricky: Garibaldi's and Merqury City's IR and F / R / S compile byte-identical to base, and Garibaldi's sounds
    are unchanged (19.2).
- **Host checks:**
  - trap_check 0; odr 4 weak symbols, all in the baseline; override_check 0 findings; cc_check 0 fatal; fmt_check 0
    SHORT;
  - pun_check counts equal 1050c990's (91 283 55 0 1);
  - layout_check: no image reaches the arena.

  The PS2 build is untouched (pc/tracks and tools only): classic -O0 / -O2 and elf_check are main's full check.

## 20. Round T7L: the look: distance fog, the snow's sheen, Snow Dream's light (2026-12-07)

*Brief tools/.harness/port/BRIEF_T7L.md; fork 5518fbe4 (no fork change this round), workspace dd469df. The play-test
screenshots (2026-12-07: Warm Up's first jump, port and PCSX2; Snow Dream, port and PCSX2) stay in their private
folder. Tags as above; [ELF] = SLUS_200.95 read in a scratch disassembly (not kept), [run] = the Linux host at
5518fbe4, software back end, lockstep, frames dumped in scratch.*

### 20.1 What an imported track gets for fog today [verified: run]

- SSX 3's depth fog takes its settings from the world painter (`cVisualEffectsMan::commonUpdate` ->
  `cRenderStateMan_FogDensity / FogNear / FogFar / FogColour*`, RENDERER3D.md S7). Location 22 has no painter data, so
  every imported track (Tricky's and OG's) gets `tWPInGameData_Fog`'s defaults: `SSX3_FX_LOG` on Warm Up and Snow Dream
  reads near 3,000, far 30,000, mode 1 (exp), **density 0**, colour (0.43, 0.55, 0.71). Density 0 skips the pass
  (`fogPass`): **imported tracks draw no fog**, and the view's far plane is 30,000 cm (300 m).
- Tricky has a fog system of its own (SLUS_203.26 names `FogMan`, `cFogObjMan`, `cPS2FogVolume`, `FogVolData`: fog
  volumes, as SSX 3's `cFogParticleMan`); not read this round, so not applied (PLAN Q6 stays open for Tricky).

### 20.2 OG has no GS fog [ELF]

- **No fog colour is ever set:** no A+D write of FOGCOL (GS register 0x3D) in the code (every `li reg, 0x3D` site read:
  syscalls, event codes, loop bounds) and no (value, 0x3D) quadword in .data, .rodata, .sdata or .DVP.
- **The terrain's GIF tags have no fog bit:** the patch packet (`0x1d49e8`, 11 programs) carries Tricky's / SSX 3's four
  tags, PRIM 0x5C / 0x25C / 0x5D / 0x25D (FGE clear), registers ST, RGBAQ, XYZF2 (0x412). The models' packets on the
  disc (every `.wdr` and `_sky.mdr`) carry PRIM 0x5C, regs 0x412, also without FGE. The only GIF-tag constants with
  FGE in the code (0x1bb at 0x213554, 0x2d at 0x253358) are not tags.
- **The terrain microcode does not fade by distance:** VU1 chain 0x26d790 (and 0x26bd90) outputs ST, the colour and XYZ;
  the colour is the qword at VU address 6, the same for every vertex (`itof0 vf26, vf17`), not a function of depth.
- **No "fog" in the strings** (Tricky has them, above). The debug menu's "Bezier Options" (0x2b4178..: Light Maps,
  Near LOD, Far Dist, Tesselate) edit the bezier settings at `*(0x2859d0)` +28 / +16 / +24 / +40.
- So **where OG's haze comes from is not found**: not GS fog, not a per-vertex fade, not a track-file field (the .wdx
  slots are texture flipbook lists; nothing in .wds / .map). Not ported: a fog chosen by eye would be the kind of
  approximation the track rules exclude (track-mechanics-from-data). Candidates not read: a full-screen pass in the
  frame function `0x1bf350` after the world (`0x1a3260`, `0x258848`, `0x1319b0`, `0x1c59c0`, `0x168720`, `0x1a1260`),
  and the far clip (Far Dist at +24, its default set at run time).

### 20.3 The terrain's draw state is SSX 3's [ELF]

| What | OG [ELF] | SSX 3 (TERRAIN.md §6) |
|---|---|---|
| Alpha presets | `0x1d44d0` (jumps at 0x2b76e0) writes ALPHA_1 / ALPHA_2: preset 0 0x2A, 1 0x6A, 2 0x89, 3 0x44, 4 0x46, 5 0x48, 6 0x81, 7 0x42, 8 0x49 | the same values |
| The world pass | `0x1d6ab0` (via `0x1c5148`): context 1 preset 3 (0x44, (Cs - Cd) As + Cd), context 2 preset 6 (**0x81, (Cd - Cs) As**); the shadow pass `0x1d7030`: 6 / 7 | base opaque; light page (Cd - Cs) As |
| TEX0 | `0x1d25f8`: TCC 1 always, TFX 0 (MODULATE); a 32-bit shape registers as PSMCT32 (`0x1d008c`) | the same |
| Vertex colour | the packet's constant 0x80 (`0x1d49e8`) | 0x80 |
| Light page clamp | CLAMP_2 REGION_CLAMP to the patch's tile (its light rectangle x 128; `0x1d6d40`) | clamp; the importer's half-texel inset |

- So OG composes the snow as the port does: max(0, base - lm.rgb) x lm.a / 128, the light page's alpha (OG's: Warm Up
  mean 201, Snow 147, up to 255) brightening up to x 2. Tricky's pages are alike (Garibaldi: mean 194, up to 255).

### 20.4 But the port's snow is about twice OG's [verified: run against the reference PCSX2 frames]

- **Warm Up, the first jump:** the port's near snow (frame 960 of a free ride, three boxes) is (135, 211, 244); the
  reference PCSX2 frame at the same jump, (68, 116, 114) and (86, 119, 121): **x 0.50-0.55 on every channel**. The
  shading (lit and shaded slopes) is there in OG, so OG does use the page's alpha, at about half the weight the port
  gives it [I].
- **Snow Dream's start:** the slope's base texture is yellowish (shape 24, mean 121 / 114 / 91) and its light page
  texels hold alpha 255 (page 5: (4, 0, 0, 255) at (400, 7,500); (13, 5, 0, 246) at (0, 2,000)). The port draws
  (194, 204, 156), a yellow cast where OG's frame shows a darker grey snow.
- **The sheen is this:** at x 2 a texel's tint and the page's small colour differences double, and the bright
  channels clip at 255 while the others do not, so neighbouring texels shift hue (Warm Up's green / pink / purple
  bands, Snow Dream's yellow). Neither the lens flares (`SSX3_GFX_FX` without `lens`: frame identical) nor the
  full-screen passes (glow strengths 0, tint neutral, fog off) take part.
- **Not found:** where OG loses the factor 2. The draw state above gives the port's formula; candidates not read are
  the colour qword the microcode takes from VU address 6 (0x80 written by the emitter, a later upload not traced),
  the light pages' upload (no alpha-halving loop found in the code), and a darkening pass after the world (20.2). No
  fix is made: halving the pages' alpha by a constant would be a tuned constant without its source.
- Tricky shows the same suspicion: TRICKY.md §9 ("the colour formula looks about 2x bright") for the baked model
  colours; a play test found the port's Tricky terrain slightly brighter and bluer in places (COMPILER.md T1 sign-off).

### 20.5 Snow Dream's stands [not done]

- The user's Snow Dream frames are not the same spot (port: 2:14 into a race, the stands far off; PCSX2: the start,
  the stands near), so the stands were not compared. OG lights models at run time from the instances' light matrices
  (`0x21d668`..: lights of kind 1 directional, 2 point with 1 / d^2, 3 with 1 / d^3; the importer bakes them with
  Tricky's formula, 13.7), the likely place to look, with a matched frame.

### 20.6 Questions for the user (Q-OG1 continued)

- **Q-OG10** A PCSX2 GS dump of SSX (2000) at Warm Up's first jump (PCSX2's GS capture), and one at Snow Dream's start
  (the floodlit stands in view): the dump holds the GS registers, vertex colours and textures as the PS2 drew
  them, which settles the factor 2, the haze and the stands at once.
- **Q-OG11** Until then, should the port keep OG's light pages at the port's (SSX 3's) weight, or offer a "classic OG
  look" setting once the source is found? (No change made.)

### 20.7 Round T7M: the factor 2 and the haze, read in OG's code (2026-12-07)

*Brief tools/.harness/port/BRIEF_T7M.md; fork 5518fbe4 (no fork change this round), workspace fe8043d. [ELF] =
SLUS_200.95 in a scratch objdump with m2c drafts (not kept); [disc] = the user's discs through the importers' readers;
[ini] = the reference PCSX2.ini, read only; [I] = inferred.*

**The light pages reach OG's GS as stored (leads 2, 3)** [ELF; disc]
- Registration `0x1cfc30` switches 5 ways (`0x1cfd78`): case 1 PSMCT16 (`0x1cfe80`), case 3 PSMCT32 (`0x1d008c`), case 4
  PSMT8 (`0x1d0324`); MXL is always 0 (no mip levels). The light pages are SHPS type 5 (32-bit): PSMCT32, so TEXA
  (set at the flip, `0x1c3bf0`: TA0 0, AEM 0, TA1 0x80) does not apply, and no CLUT is used.
- TEX0 (`0x1d25f8`, both contexts): TCC 1, TFX 0 (MODULATE), the PSM from the registration.
- The colour qword at VU address 6: the emitter `0x1d49e8` stores 0x80 in all four lanes (packet +136 .. +148). The
  qword is rebuilt with each packet, so no later per-frame value reaches it.
- The importer keeps the raw bytes (`_texture_entry`: the shape's data; `ssh.rgba`'s 0x80 -> 255 scaling is not
  used), so the IR's light-page alpha is the disc's.
- So OG's GS blends with As = the stored alpha. Warm Up's pages hold 108..255, mean about 210, and 255 is the most
  common value (66,374 texels).

**SSX 3's own light pages rarely exceed 0x80 (lead 4)** [disc]
- All 623 SSX 3 light pages (type 10 blocks): mean alpha 76, 12% of texels above 0x80, 1.8% at 255; page means
  7..253, median 79.
- SSX 3's terrain mostly darkens (As < 0x80); OG's mostly brightens (As up to 2). A renderer that capped As at 0x80
  would change SSX 3's terrain in a few places and OG's almost everywhere, so the S7 sign-offs (SSX 3 against the
  reference PCSX2, by eye) do not test the formula above 0x80.

**The reference PCSX2 runs Blending Accuracy "Basic"** [ini]
- `[EmuCore/GS]`: Renderer 15 (the Snow Dream frame's status bar reads Direct3D 12, 4x), upscale_multiplier 4,
  accurate_blending_unit 1 (Basic, PCSX2's default); no per-game settings file.
- [I: PCSX2's blending code as known, not read this round] At Basic, PCSX2 does (Cd - Cs) x As with As above 0x80 in
  the hardware blender, whose factor is clamped to 1.0; only Full / Maximum do it in the shader. That caps As at 0x80:
  where OG's pages hold 255 the result is x 128 / 255 = 0.50 of the GS's, as measured (x 0.50-0.55, 20.4).
- If so, the factor 2 belongs to the reference PCSX2, not to OG: a PS2 draws OG's snow as the port does, the sheen
  included (the GS clamps each channel at 255 the same way). One capture settles it (below).

**No pass reads the Z buffer (lead 1)** [ELF]
- ZBUF (`0x1c3bf0`): ZBP = screen +0x12C0, Z format +0x24C (0x31, PSMZ24). The ZBP is read only there, in its
  set-up `0x1c3630`, and by the lens flares: `0x1cda20` reads 16 x 8 blocks of the Z buffer back to main memory
  (BITBLTBUF SBP = ZBP << 5, TRXDIR 1), `0x1cdda8` counts the samples nearer than each flare and scales its sprites
  (SSX 3's `sampleZBuffer`). The Z format is read besides only by the projections `0x1c5358` / `0x1c59c0` (the depth
  scale).
- No `lui` constant puts a Z format (PSMZ32 / 24 / 16 / 16S) or PSMT8H / 4HH / 4HL at TEX0 bits 20-25, and no CLUT
  upload of a table was found.
- The frame function `0x1bf350` after the world, every call read: `0x1a3260` a predicate; `0x258848` libgcc's float
  to int; `0x1319b0` -> `0x1c5860` the scissor; `0x1c59c0` the 2D (640 x 480) matrix; `0x168720` + `0x1a1260` the
  debug "FPS=%4.2f" text (gated by +0x784); `0x18ea28` a state's virtual call; `0x1689a8` -> `0x1c4ca0` the DMA kick
  and buffer swap. No full-screen pass there.

**The one full-screen pass: a frame feedback at the flip** [ELF]
- `0x1c3bf0` (the display set-up, each flip while screen +0x228 is set; packet `0x2cc7a0`) draws a sprite (PRIM
  0x11E, ABE added when +0x238 != 0x80) from the rendered buffer (TBP = FBP +0x278 << 5, TCC 0, MODULATE) into the
  displayed one (FRAME FBP +0x27C = DISPFB1's), ALPHA_1 0x44 ((Cs - Cd) As + Cd), RGB = (+0x22C, +0x230, +0x234) x
  +0x23C, A = +0x238.
- The colour is 0x80 x 1.0 from the screen's set-up (`0x1c2850`). +0x238 is written every frame by `0x1bf350`:
  (1 - clamp(max over the views of view +0x78, 0, 1)) x 128, or 0x80 while `0x1a3260` holds.
- So the display is new x a + old x (1 - a): a frame-feedback blur while a view's +0x78 is above 0 (the streaks in the
  user's Snow Dream frame at 62 km/h), a plain copy otherwise. A feedback also fades newly drawn far patches in over
  several frames instead of popping them. What writes view +0x78 was not traced.
- It is the only candidate found for the user's haze, and it is not a depth fog. The port has no such feedback.

**Not changed; the capture that settles both (Q-OG12)**
- No fork change: the factor 2 has no source in OG's code or data (its draw path is the port's), and the feedback's
  driver (view +0x78) is not traced, so porting it now would take a tuned value.
- **Q-OG12** SSX (2000) in the reference PCSX2 at Warm Up's first jump, standing still, two screenshots: Blending
  Accuracy "Basic" (as now) and "Maximum" (the graphics settings). Then the same pair riding fast at Pipe Dream with
  the far terrain in view.
  - The snow about 2x brighter at Maximum (near the port's (135, 211, 244) at the jump): the factor is PCSX2's, and OG
    on a PS2 looks like the port. Then the user chooses: the PS2's look, or a PC setting that caps the light pages'
    alpha at 0x80 to match their PCSX2 (an emulator's look, not OG's data).
  - Unchanged at Maximum: OG halves it somewhere not found, and Q-OG10's GS dump comes next.
  - Haze standing still: not the feedback, and a depth source is still missing. Haze only at speed: it is this
    feedback, to be ported once view +0x78's writer is read.
- Tricky has the same question (Garibaldi's pages: mean 194, up to 255; TRICKY.md §9). The same pair on a Tricky
  track settles it. No track changed this round, Tricky's or SSX 3's.

### 20.8 Q-OG12 answered: the real PS2's colour (the user, 2026-12-07)

- The user took the pair at Warm Up's first jump in their PCSX2: Blending Accuracy **Basic** draws the snow a muted
  teal-grey, as in their earlier frames; **Maximum** draws it bright cyan-white, with pink / lavender on the banks'
  highlights, as the port does. a drastic colour difference, as suspected. So the factor 2 of §20.4 is
  PCSX2 Basic capping the light page's blend factor (As) at 0x80; the port's formula is the hardware's. The images
  stay out of git (private).
- **Decision (the user): "Real PS2 only".** The port keeps today's look for OG and Tricky tracks, with no option for
  the Basic look. Colour questions are judged against PCSX2 at Maximum (memory visual-target-pcsx2-hd).
- The "sheen" the user first reported (§20.4) is therefore OG's own look on a PS2, not an import fault.
- **Still open: the haze.** No Pipe Dream pair was taken. OG has no depth fog (§20.7); the only candidate is the
  flip's frame feedback (view +0x78's writer not traced), a blur at speed, not a distance fade. Next step: trace the
  writer and port the feedback as OG does; then compare with a Pipe Dream frame at Maximum.

### 20.9 Round T7N: the draw distance, the patch pool, the feedback's driver (2026-12-07)

*Fork: pc/tracks/sky.cpp, host/gfx/nullfactories.cpp, hook track_draw_distance (src/camera/camera.cpp); OG importer
14, IR 1.41 (IR.md 48), compiler 51 (COMPILER.md 46).*

**How far OG draws** [ELF; the importer checks every word on the disc]
- Each frame `0x1bf350` sets the views' far plane (`0x1bf480..0x1bf528`). Its default is 30,000 cm (gp-23204,
  `0x2c354c`).
  - While a race runs (the race object game +0x38, state +0x18 in 1..9: the predicate about 20 sites use, here
    `0x1bf498..0x1bf4a8`): far = max(the course record's +0x60, 30,000).
  - Otherwise: the record's +0x60 for one view, +0x64 for two.
  - The far goes to `0x131958`, then the projection `0x1c5358` (near f16, far f17) and the clip matrix.
- The course record: game +0x24 = the 11 records of 0x7C bytes that `0x21be10` fills ("WorldConf"), indexed by the
  course (`0x27ba84`, clamped 0..10).

| Course | +0x60 (cm) | +0x64 (cm) | far in a race |
|---|---|---|---|
| 0 Snowdream | 29,001 | 18,006 | 30,000 |
| 1 Mesablanca | 26,031 | 18,043 | 30,000 |
| 3 Pipedream | **40,000** | 20,002 | **40,000** |
| 4 Megaplex | 30,000 | 20,006 | 30,000 |
| 5 Elysium | 30,000 | 20,003 | 30,000 |
| 6 Aloha Ice Jam | 17,438 | 15,001 | 30,000 |
| 8 Merquery | 28,506 | 17,012 | 30,000 |
| 9 Untracked | **40,000** | 21,002 | **40,000** |
| 10 Warm Up | **40,000** | 30,000 | **40,000** |

- Records 2 and 7 keep the fill loop's defaults (30,000 / 20,000).
- +0x6C / +0x74 (about 0.9 x far) have no reader found.
- The Bezier Options menu's "Near LOD" / "Far Dist" (settings `*(0x2859d0)` +16 / +24) are read only by the debug
  menu (`0x18c90c`).

**What OG culls, and how** [ELF]
- Cells: per view, `0x222e98` lists the cells within 4 of the camera's (10,000 cm cells, .wdx +0x24; up to 162
  slots, `0x221a78`).
- `0x223058` tests the cells (+0x24) and sub-cells (+0x20 mask) against the frustum (`0x1c5b08`, VU0, the clip matrix
  at screen +384).
- `0x1d5d98` tests each patch the same way. It picks the LOD from fixed `.sdata` constants: 3.0833 - 4.63e-9 x d^2,
  clamped 1..3, giving 4 / 6 / 8 through `0x2b7790`. These are SSX 3's 30 m / 150 m.
- `0x1d5d98` files each visible patch as a 24-byte record in one pool. `0x1d6918` allocates the pool at 0xC000 bytes,
  so 2,048 records. The `< 2048` index test at `0x1d6060` only sets a flag no branch reads. `0x1d6998` empties the
  pool for each view.
- **No fade and no fog** (§20.2, §20.7): a patch is drawn whole up to the far plane and cut there.
- OG has no per-LOD caps. SSX 3 keeps four lists of 900 / 220 / 50 / 75 (cPS2BezierMan::AddPatch, the host's
  cNullBezierMan).

**The port before T7N** [verified: run]
- On imported tracks the camera's far was min(the algorithms' blended far, the painter's draw distance) clamped to
  MaxFar. Each of those is 300 m (cCameraAlgorithm's constructor, tWPInGameData_Camera's default, cGameViewMan's
  MaxFar; 200 m for two players).
- Pipe Dream, Linux lockstep race (SSX3_GFX_STATS=60):
  - the 6 x 6 list peaked at 216.8 of its 220;
  - 25.2 patches a frame were dropped in two windows (frames 2276-2396).

**The change** (imported tracks only; SSX 3's tracks and the PS2 build unchanged)
- **The importer** writes sky.json `draw_distance` (the in-race far above, from the record's store in `0x21be10` and
  the `.sdata` word it stores) and `patch_pool` 2048. Both are checked on the disc (`check`: the store instructions,
  their base and offset, the words, the default `0x1bf484` / `0x2c354c`, the pool words `0x1d691c` / `0x1d6060` /
  `0x1d6068`).
- **The compiler** writes them as the sky member's version 2.
- **The runtime:**
  - The hook track_draw_distance (cCamera::updateCamMat's end) rebuilds the camera's far from the algorithm list. An
    algorithm still at the constructor's 300 m takes the track's draw distance; one with its own far keeps it. The
    painter's and MaxFar's 300 m no longer apply. The result is never under MinNear.
  - cNullBezierMan::AddPatch queues a view's patches against the pool (any LOD) in place of the four lists' caps
    (PcTracksPatchPool).
- Not carried over:
  - OG's out-of-race far (+0x60 / +0x64 by view count: free ride, two players). The IR holds the in-race value.
  - The 9 x 9 cell window. At 10,000 cm cells it reaches at least 400 m, so the far plane decides first.

**Result: Pipe Dream** [verified: run, lockstep, the same frames]
- The far plane is 40,000 cm. Patches a frame peak at 1,055 (4 x 4 up to 999, 6 x 6 up to 242), and none are dropped.
- Before, at frames 3120 and 3240, black holes showed past the window frames, where the clear colour shows through
  beyond 300 m. After, the terrain fills them.
- Crops (scratch, not in git): base / after / difference.
- The other 33 of the 35 sampled frames (every 120th) differ by at most 102 pixels: most of the added patches lie
  behind the pipe's walls.

**The feedback's driver: view +0x78** [ELF]
- View +0x78 is the camera's state +32: cam +1084 inside the state at cam +1052 (`0x15bbb0`). `0x188270` copies the
  state into each view.
- `0x15c8c0` writes it every frame, after the state update (`0x15d8d0`, `0x15ebe8`):
  - While flag gp-18744 is set, it is a Hermite ramp of t = elapsed / 0.6 s (p0 0.7, m0 1.6, p1 0, m1 0; elapsed
    += 1/60 a frame; `0x2c2510..0x2c2520`), capped at 0.99. The ramp peaks near 0.83 and reaches 0 at 0.6 s.
  - Otherwise it is 0.
  - While counter gp-18748 counts down from 10, it is 1.0: the display holds the old frame.
- The triggers:
  - `0x15c970` (flag = 1, elapsed = 0) runs from `0x194de8` (when race +0x3928 is set), `0x195b78` and `0x1e5608`:
    camera cuts and the race sequence's transitions.
  - `0x15c980` (the 10-frame hold) runs from `0x101928` and from two loops over the views (`0x1896b4`, `0x1897a4`).
- So the feedback is a 0.6 s blur after a cut, not a speed blur. It is 0 while riding and **does not hide pop-in**.
  It was not ported this round: it needs SSX 3's equivalents of those cut events mapped, and it changes no distance
  behaviour.
- [I] §20.7's streaks in the user's Snow Dream frame at 62 km/h are then a cut's tail or PCSX2's own frame blending,
  not OG riding.

**Open**
- Q-OG13: a PCSX2 screenshot of the user's Pipe Dream at the same spot (the race clock at 0:43-0:45 on the
  Quick Play line), to confirm OG draws the far hall there.
- Tricky's draw distance: TRICKY.md §31.2 saw a 300 m value at `0x1c7400` (race object state 1), not read. Tricky's
  worlds carry no draw distance or pool and compile byte-identical.
- The feedback port (above) and OG's out-of-race far.

## 21. Round T7I: the play-test: multipliers, glass, pole guides, chevrons, the grind sound (2026-12-07)

The user's five items (play-test of 2026-12-07, Warm Up and Snow Dream), each from OG's data and code and checked on
all nine courses. Fork 6a8f8f7c: importer 12 (`importers/og`), compiler 49 (COMPILER.md 45), Tricky's `scripts.py`
two opt-ins (Tricky's output unchanged). No host, pc/ or src change.

### 21.1 The trick multipliers: Showoff only [verified: ELF, data, runs]

- **Where OG says so.** Each .wdf sub-cell (48 bytes) lists its instances from list entry i16 +16 on: i16 +2 of them in
  every game mode, i16 +4 in Showoff (modes 3 / 5). The world's start (0x222c40) sets the live word's bit 0x100 on
  the entries its mode counts, and the collision walks (0x21e5b4, 0x21eb40) visit only those. The entries past +2
  are the multipliers: `jumboflake*` (x2 / x3 / x5) and Aloha's `trickmult`. Tricky's LTG gem tail is the same rule
  (TRICKY.md 19.1).
- **The port.** `ogobjects.showoff_tail` -> those instances' `modes` = freestyle (4), provenance `modes_from: wdf`
  (an instance some sub-cell also lists in every mode keeps every mode). Free ride and race worlds leave them and
  their pickups out; the pickups are Tricky's (pc/tracks: `flagEventTrickMultiplier`, the flake goes dead), per rider
  in Jam (OM1b).
- **Counts** (tail instances): Snow 37, Elysium 50, Megaplex 25, Merquery 33, Mesa 39, Pipe 59, Aloha 5, Untracked
  and Warm Up 0. Megaplex's never show: OG offers no Showoff there (OFFERS, 18.1).
- **Checked.** Snow Dream's race world: 4 pickups (3 `bonusspeed`, 1 `bonustrick`; 38 before), no flake at the warp
  point; its Slopestyle world: 38 (34 flakes), and rider 0 took the x2 at AI tick 243 (`trick multiplier 2`; the HUD's
  x2). The play-test report of uncollectable pickups did not reproduce on this or the previous build: candidates are an older play
  build, the static rest-pose box against a spinning flake (box x -450..471, z -610..610), the missing burst (OG's
  particles: round T7P) or a ground pass.

### 21.2 Glass panels and the other things a rider breaks through [verified: ELF, data, run]

- **What OG does.** The rider-object test (0x10f6cc) runs the hit chain (0x122e10) before the solid response, which
  0x10f6d4 gives only while the live word's solid bit (0x80) is still set. A chain that makes its own object dead at
  once (a State 2 before any wait or speed test: DeadNode 0x1226c0 clears hit, solid and shown) never stops the
  rider: Snow Dream's SSX panels, the breakables, the icicles, Mesa's fences.
- **The port.** `ogbehaviours.passes`: those instances' records get no wall bit (`wall: false`; provenance
  `passes`), as Tricky's shortcut gates (TRICKY.md 39). The break itself is T7G's debris twin and T7H's box-hit sound,
  unchanged; pc/tracks' toggle still kills the panel on its trigger box. Before, the panel stayed a wall for the tick
  before the toggle fired, and riders bounced off it.
- **Counts:** Snow 5 (`ssxbreakable`), Aloha 7, Megaplex 6, Merquery 11 (`ssxbreakable`), Mesa 45 (38 wood fences, 6
  `ssxbreakable`), Elysium 49 and Untracked 145 (icicle chunks), Pipe and Warm Up 0.
- **Checked.** Snow Dream race, rider 0 sent through `ssxbreakable_4000` at 1,500 cm/s: it kept going (about 1,240
  cm/s over the next 30 ticks, the slope's own loss), the panel went dead, its junk twin ran its MeshAnim (the
  shards), crop `snow_glass_break`.

### 21.3 The pole guides: OG's Roller, SSX 3's cRollerModifier [verified: ELF, data, run]

- **What OG does.** The pole guides (`barrelDy1`), barrels, barricades, ball markers, penguins: their hit chain (slot
  entry 1) is one node 0, Roller (factory case 0x123700, 848 bytes; init 0x1243d0, which sets up the rigid body
  0x135ac0 at node +48; update 0x125630). Record: +8 the mass (its inverse kept), +12 [I] the elasticity (node +208),
  +16 not read by init, +20..+28 a model vector (zero on the disc). Its update is a rigid-body integrator with the
  rider's contact; the object keeps its collision, so it is **simulation**: a fallen pole is still something to hit.
- **The port.** SSX 3 has the same object: `cRollerModifier` (a script's `AddRoller`: Mass, Elast; the rider's
  contact from the collide event; ContactElastic 0.1, friction 0.4 of its own). `ogbehaviours.rollers` finds the
  chains (one Roller, no model of its own, mass > 0); `ogscripts.adapt` keeps their slot entry 1 and rewrites the
  node in Tricky's form; Tricky's `scripts.translate` maps it (opt-in `roller`) to a collide script `MakeObject` +
  `AddRoller` (Mass = +8, Elast = +12); the record gets IR 1.30 `report` so a rider's hit runs it. Compiler 49 keeps
  an AddRoller target's collision on the drawn instance (COMPILER.md 45), so the collision moves with the body.
- **Determinism.** The roller lives in game memory (cMemMan "RollerModifier", the instance's transform), which the
  whole-state rollback snapshots; no host state. A second hit replaces the modifier (cMoveNode::addTransformModifier)
  with a new body from the current pose, as SSX 3's own rollers do. OG's own integrator (0x125630) is not run: the
  fall is SSX 3's physics with OG's mass and elasticity.
- **Counts** (instances): Warm Up 2,084, Snow 322, Elysium 195, Aloha 153, Merquery 82, Mesa 32, Megaplex 8, Pipe and
  Untracked 0. Still listed: chains with a Roller among other records (Aloha's TikiTorch, the mailboxes and trash
  cans, Mesa's `railPipesBottom`).
- **Mesa's 138 rolling pipes are not covered.** Their hit chain is record 4 (the speed test), the Roller, a 2 s wait,
  State 2 (19.4): OG rolls them only above 75 km/h. An SSX 3 collide script has no speed test, and a toggle's start
  script (where T7H's speed test lives) has no contact for AddRoller (the script man's intersect and collide info
  are the hit's), so they still only die 2 s after a fast hit. A route: pc/tracks' speed-tested trigger calls
  cMoveNode::addRoller itself with the contact it caches (a host-only call; the next round's choice).
- **Checked.** Warm Up race, rider 0 sent into a pole line at 1,500 cm/s: the pole tips over and the rider rides on,
  crop `warmup_pole_knocked`.

### 21.4 The chevron signs: UVScroll on every instance of the model [verified: ELF, data, run]

- **What OG does.** The signs' arrows scroll: node 10, UVScroll (factory case 0x123a70, 100 bytes; ctor 0x128748,
  update 0x1288c0, draw 0x128c10). Record = Tricky's 4 bytes earlier: +8 mode, +12 u and +16 v per 60 Hz frame,
  +20 TimeOn, +24 TimeOff, +28 the duration. The draw writes its offsets into the **model's** GS packet, so one
  carrier (`eventturnsignalL_9999` at the origin, `jumboflake_9999`) scrolls every placed instance of the model in
  step; the placed signs have no chain of their own.
- **The port.** `ogscripts.model_scrolls`: each instance of a carrier's model with no start chain of its own takes the
  carrier's (`MakeObject` + `AddUVScroll`, SSX 3's per-instance modifier). Modes: 0 one way (most signs), 2 ping-pong
  (Merquery's billboard), 1 ping-pong with an ease (Aloha's water, Megaplex's `signMParrowsOn`): OG's update has
  Tricky's branches (node +52: 1 and 2 turn round, 1 eases), so 1 -> SSX 3's Type 6 (EasedPingPong).
- **Counts** (scrolled instances): Megaplex 69, Merquery 66, Aloha 64, Warm Up 53, Mesa 36, Snow 31, Elysium 25,
  Pipe 24, Untracked 0.
- **Not merged** (listed): instances of a scrolled model that run their own start chain, the spinning flakes (Snow
  34, Elysium 47, Merquery 30, Megaplex 22) and 4 of Merquery's floodlight beams: their texture does not scroll.
  [I] Phase: the port starts each sign's scroll at its own focus (a rider nearby), so neighbours can be out of step;
  OG's are in step.
- **Checked.** Warm Up, rider 0 held at a sign during the countdown: the arrows move across the sign between frames
  with a still camera, crop `warmup_chevron_scroll`.
- **Not done:** TexFlip (node 11: crowds, hazard signs; ctor 0x129690 not read).

### 21.5 The grind sound: skipped [data]

- BANKS.INF gives every course the same MAIN bank, `zbxsfx.bnk`; the course bank (BANK, T7H's) holds only the
  course's own sounds. OG's rider sounds, the grind among them, are in that global bank, not the track's.
- SSX 3 plays its grind from its rider audio and its own banks. OG's grind on OG courses would need a per-track
  override inside SSX 3's rider sound code, a special case, plus OG's grind patch found in `zbxsfx.bnk` through OG's
  rider code (not followed). By the user's rule (a detail that needs a hack is skipped) it
  is skipped.
- A clean route, if wanted later: a track pack "rider sound set" in the sounds member (SSX 3's rider sound ids ->
  the pack's bank), a general feature behind the classic gate. The user decides (Q-OG14).

### 21.6 Gates (fork 6a8f8f7c, Linux -O0 lockstep unless named)

| Gate | Result |
|---|---|
| Selftests (og: a new Showoff-tail case; tricky) | ok, 0 failures |
| Validate, the nine IRs | clean |
| Two imports + compiles (Snow, Warm Up, Mesa: every IR and mounted file) | identical |
| Tricky's 11 worlds through a39fded7 and through the round (every mounted file) | byte-identical |
| Warm Up race, two lockstep runs | identical (tick log, rider 0 P5 at AI tick 13,123) |
| Warm Up race, Windows (win32 build) against Linux, lockstep | the race's tick log identical, the same finish |
| Snow Dream: Slopestyle / race at a flake (scratch warp diag) | x2 taken at AI tick 243 / no flake, 4 pickups |
| Snow Dream glass, Warm Up pole, Warm Up chevrons (scratch warp diag) | 21.2 / 21.3 / 21.4 |
| Warm Up sync test (SSX3_SYNCTEST=2, rider sent into a pole line at AI tick 300, to AI tick 1,800) | no mismatch after the warp, before and after (the warp tick itself fails in both: the diag's warp is not re-applied on re-simulation) |

The rollers' cost (Warm Up, Linux, T7P's import against the round's, the same warp):

| | before | after |
|---|---|---|
| Rollback set / lean points | 21.6 MB / 30.1 MB | 21.6 MB / 30.7 MB |
| A point (worker copy) | 0.110 ms | 0.138 ms |
| A restore (max) | 0.154 ms (0.318) | 0.175 ms (0.374) |
| Re-simulation a tick | 1.516 ms | 1.309 ms |
| Real time, `fps = uncapped` (64 fps on the Linux software back end): CPU a picture / tick | 0.81 / 0.43 ms | 0.84 / 0.45 ms |

A resting roller costs nothing a tick: until hit it is a plain instance (no move node, no modifier; only its collide
script's binding), so the cost is per knocked object (a 720-byte modifier and a move node, in game memory).

Not run this round: the other courses' race / Slopestyle / free ride on the rebased build, the Jam loopback (Windows),
Windows = Linux on a second course, classic -O0 / -O2, elf_check and the source checks (no src, host or pc/ change).

## 22. Round T7P: SSX (2000)'s particles: Snow Dream's snowfall, the fireworks (2026-12-07)

*Fork a39fded7 (T7P 1: snowfall, fireworks; importer 11, compiler 48) and T7P 2 (world rows; importer 13,
compiler 50; T7I took 12 / 49), IR 1.38 (IR.md 47), COMPILER.md 44. Brief:
tools/.harness/port/BRIEF_T7P.md. The user (2026-12-07): Snow Dream lacks its constant snowfall and its fireworks.*

### 22.1 The particle records (record 1) [verified: ELF; disc]

- **The record** (the effect reader's case 1, 0x123fb8): the i32 at payload +0 is the kind.
  - 0 **Emitter**: a 400-byte node (0x12e908) whose emitter (setup 0x1dfb38) takes the instance's matrix and the
    0xCC parameter bytes at payload +4: Tricky's record (TRICKY.md 24.1) with the same layout (TextureId +0xC4,
    BlendMode +0xC8).
  - 1 **SplinePath** (176 bytes, 0x1e6b68): an object moved along a spline (Snow Dream's chair lift). 2 **Script**:
    a call of the owner's CrowdBox node (the crowd placers).
- **The draw** (0x1e0298): the image is entry TextureId (< 34) of the table that 0x1d7ce8 loads from
  DATA/TEXTURES/PARTICLE.SSH by the names at 0x296648 (34 x 12 bytes; Tricky's first 34 names). The blend is
  BlendMode clamped to 0..7 through Tricky's {5, 3, 2, 1, 4, 0, 6, 7}, a preset whose GS ALPHA value is the jump
  table 0x2b76e0's (the same nine as Tricky's).
- **Tests** (record 4, OG.md 19.4) gate emitters too: every firework chain uses kind 1 (a draw, 0x210a00), flags 0
  (it goes on when the draw <= the value: 0.05..0.9), so each beacon fires with its own chance. Merquery's sewer
  wall's dust is behind kind 0 (60 km/h).

### 22.2 The snowfall: SnowFallMan [verified: ELF; runs]

- **Made** by the world's constructor (0x186ec8, at 0x187544; 1,232 bytes; ctor 0x1c1be0, vtable 0x2b6ec8: update
  0x1c20d0, render 0x1c2510). It snows when world +112 is set (0x1874cc): fewer than 3 riders and a draw of
  generator A (clock-seeded at boot, 0x18aad8) below the course record's +84 (0x21be10's 11 x 124-byte table):
  0.250012 for course 0, **Snow Dream** (gp-21012), 0 for every other course. So OG snows on Snow Dream in one
  visit of four, in free ride and Showoff only.
- **Density** d = 0.05 + 0.15 r per load (gp-26180 / gp-26176); the camera rider's +24 follows it (1/120 a frame;
  toward 0 while its flag 0x100000 is set [I: covered]).
- **The lattice**: 350 cm cells (+1208) around the camera's cell, 4 each way (the render's octree, frustum culled).
  A cell draws flake set (x & 1, y & 1, z & 1) of 8, trunc(d x 350^3 / 1e6) = 2..8 flakes at VU random places
  (chain 0x276d60, micro 0: RINIT / RNEXT in [1, 2) per axis x the cell's axes + its corner).
- **A flake**: a GS sprite of the whole `str2` image (the table's entry 19; alpha up to 249 in the SSH), half size
  a + r (b - a) world cm through the projection (a = 5 + r, b = 7 - r: 0x1875cc..0x187620), colour (128, 128, 128),
  alpha 0.1875 x 128 (+1200; its setter 0x1c1ee8 has no caller), faded from 6 to 7 cells away, blend preset 5
  (additive: GS ALPHA 0x48). The lattice falls 300 cm/s (+1184 x 1/60 a frame), wrapped to 2 cells.
- **In the port** (pc/tracks/snowfall.cpp): SSX 3's snow box (RenderSnowBoxFlakes, chain 5's 0x0). 8 boxes (OG's
  sets), each the 9-cell cube centred on the camera with the cube's flakes / 8 (3,645 in all at d = 0.125) and one
  size of a..b. The offset (the fall minus the camera, modulo the cube) keeps every flake at its world place, so
  round F2's pacer draws the boxes at each picture's camera.
- **Decisions** (best judgment, for the play-test report of constant snowfall): the port snows on every Snow Dream visit, in
  every mode (OG's 25% clock-seeded draw and its under-3-riders rule are not applied; `chance` and
  `min_riders_off` stay in the IR). The density is the range's middle (OG draws it per load). SSX3_TRACK_SNOW=0
  turns it off. Not ported: the covered fade and the 6-7 cell fade (corners of the cube only).
- **The look** (a Linux free ride against the reference PCSX2 frame, crops in scratch only): star flakes over the sky
  and the slope, small far away and a few large near the camera, as in the PCSX2 frame.

### 22.3 The fireworks [verified: data; runs]

- **Snow Dream**: 7 `Ftrigger` hit-only boxes (flags 0x20, not IR instances). A hit runs the trigger's own State 2
  (once), then applies effects to `KickerBeacon` instances with waits of 0.3 / 0.2 / 0.15 s between them. Each
  applied effect is an emitter or three (sparks, bursts; `part`, `str2`, `clod`), each behind a draw (22.1), plus
  sound patch 82 [the sound: T7H's box hits play the records before the first wait only].
- `Ftrigger010` instead holds a TrickTrigger node (21; init 0x12e4d8, update 0x12e6c0: 1,000 points within 20 s
  of the hit) that runs its slot-4 chain: **not ported** (22.5).
- **Other courses**: Mesa's `triggerfireworksF`, Aloha's `bombtrigger` / `endfireworkstrigger`, Elysium's
  `endfiretrigger` / `looplandtrigger`, Merquery's `fireworkstrigger`; Megaplex's `fxtrig` run from slot 4 (a signal):
  not ported.
- **In the port**: box rows (IR 1.38): a rider (0-5) entering the box fires the chain's emitters at their beacons
  after the waits' frames (SSX 2000's countdown), each behind its draw (one per hit, particles.cpp's generator);
  a `once` box fires once.

### 22.4 The undrawn objects' start emitters (T7P 2)

- The start chain of an object the IR leaves out (flags 0, no collision: Snow Dream's 5 `snowspray`, by its power-up
  boxes) fires once at the world's start from the object's matrix (`world` rows, IR 1.38). 38 records on 6 courses
  (Mesa 18, Snow Dream 10, Aloha 5, Pipe 2, Untracked 2, Merquery 1). The endless ones live for the visit (culled
  off screen).

### 22.5 Counts and checks (2026-12-07)

With T7P 2's world rows:

| Course | Emitters | Fires | Rows | Boxes | Images |
|---|---|---|---|---|---|
| Snow Dream | 44 | 156 | 239 | 11 (+ the snowfall) | 4 |
| Mesa | 49 | 283 | 394 | 45 | 4 |
| Pipe | 12 | 16 | 128 | 1 | 3 |
| Megaplex | 25 | 25 | 88 | 0 | 4 |
| Elysium | 44 | 229 | 425 | 60 | 3 |
| Aloha | 41 | 116 | 306 | 7 | 5 |
| Merquery | 47 | 75 | 194 | 10 | 4 |
| Untracked | 8 | 236 | 236 | 101 | 1 |
| Warm Up | none | | | | |

- Snow Dream (Linux free ride): the start arch's fountains when the rider passes `Ftrigger60` (race tick ~50), the
  bursts over `Ftrigger62`'s 12 beacons (frame 2520); two runs give 135 identical frames.
- 9 imports validate (0 errors), Snow Dream and Mesa import and compile twice identical, the selftests pass;
  Tricky's Garibaldi and Merqury City: IR and F / R / S BIGs identical to 5518fbe4's.
- SSX 3's own snow: the classic Snow Jam race (debug front end, pad script), 12 frame dumps to frame 5,500 and the
  tick log identical to 5518fbe4's pc/; classic -O0 and -O2 identical (3,000 ticks).
- trap 0, odr 4 / 4 baseline, override 0 findings, cc 0 fatal (win32), fmt 0 SHORT, pun = base (91 283 55 0 1),
  layout ok.
- The race batch (T7P 1, Linux): 8 of 9 finish (Snow P1, Mesa P4 at 14,418 as in T7G / T7H, Pipe P2, Elysium P2,
  Aloha P3, Megaplex P6, Untracked P1, Warm Up P5); Merquery circles at its glass ramp to the 900 s limit (the known
  stall). No fatal, no segv.
- T7P 2 (world rows): 9 imports validate, Snow Dream and Mesa twice identical (importer 13, compiler 50), the OG
  selftest, Garibaldi / Merqury City identical; the 9 free rides run 290,000-405,000 ticks with the snowfall and the
  world emitters (no fatal); Windows = Linux on Snow Dream and Mesa to tick 3000; classic -O0 identical; trap, odr,
  override, cc, fmt, layout as above.

### 22.6 Not done

- `Ftrigger010`'s TrickTrigger (a score test) and the slot-4 chains (Megaplex's `fxtrig`, 6 emitters on Snow Dream).
- The SplinePath records (Snow Dream's chair lift, 5; 11 on 4 courses) and the CrowdBox scripts.
- The firework sounds after the waits (patch 82 per beacon).
- **The Roller node** (Mesa's 138 pipes): read only (848 bytes, init 0x1243d0, vtable 0x2a9f50: 0x124e00, 0x125630,
  0x126810). Round T7I carries OG's Roller nodes as SSX 3 rigid bodies (MakeObject with an AddRoller collide script),
  which does not cover Mesa's pipes: their chain is a speed test, the Roller, a 2 s wait, then dead, and a collide
  script cannot test speed. The suggested route (T7I): pc/tracks calls cMoveNode::addRoller from the speed-tested
  trigger. Not started.
- **Slot 4 and the signals.** A slot-4 chain runs when a node calls 0x222970(.., owner, 4): from 0x122888 (the State
  node's code; round T7T: the Counter's, 26.1), 0x126cfc and 0x12b5a4 (two more node types, not identified; T7T: the
  Timer and Cracked) and 0x12e7ac (TrickTrigger); slot 3 from
  0x12230c. Their emitters (Megaplex 70, Merquery 54, Elysium 25, Snow Dream 6) wait on those nodes' rules, which
  are not ported. Signals (records 2 / 8), node start / stop (9 / 10) and the ambient SoundBoxes (19.3): not
  started.
- ogbehaviours.py's unsupported list still counts the hit chains' record-1 items as "not run" (its own view; the
  particles chunk now runs them).

## 23. Round T7R: ride surfaces from OG's own tag: the glass ramps, the moving ramps, the office (2026-12-07)

The user (play-test, 2026-12-07, with videos): the glass ramps on every track and the moving ramps on Megaplex miss
the tag that makes them rideable (Tricky had the same issue); the office-building shortcut after Merquery's
glass ramp does not register as rideable terrain either. In OG (PCSX2) the rider jumps onto Merquery's glass ramp and
rides the glass roofs between the buildings; in the port it crashes on the ramp, slides under it and into a wall, and
in the office it falls through the floor. Fork e2491452: importer 15 (13-14 are rounds T7P 2 and T7N; T7Q takes 16); no IR, compiler,
host, pc/ or src change.

### 23.1 The tag: the instance's u16 +0xFE, its ride surface [verified: ELF; data]

- **What it is.** The instance's u16 at +0xFE (13.3's last `[?]`) is a **surface value**, the patches' enum (OG.md 7,
  ogsurfaces), or 0xFFFF for none. 2,413 of the 29,155 instances carry one.
- **The ground query 0x21e000** (the rider's ground and the other callers of the terrain test) walks the cell's
  patches (skipping surface 17, 0x21e3d8) and then the cell's instances whose hit bit is set **and whose +0xFE is not
  0xFFFF** (0x21e5e0: `lh +254; nor; beql` skips the rest). A hit writes the contact as a patch's: type 0 or 2, +52
  the surface (0x21f590 for an instance's +0xFE, 0x21e578 for a patch's +440). So an instance with a surface **is
  ground**, under the patches' rules, with that surface.
- **The solid query 0x21e828** (the rider-object test 0x10f548 calls it) walks only the instances with the hit bit
  **and +0xFE = 0xFFFF** (0x21eba0: `bnel` skips the others); its contacts are type 1, surface -1 (0x21f59c). The
  rider-object test's per-contact path skips a contact whose instance has a surface before the hit chain (0x122e10)
  and the solid response (0x10fe48, bounce / grip) (0x10f79c: `lh +254` in the delay slot, 0x10fabc's `nor; bne`).
  So an instance without a surface is a **solid object**: it never carries a rider, it bounces it.
- **SSX 3 has the same split.** A collide record's part with a surface type is ground, tested by
  cOverlapList::terrainIntersect (intersect_instanceIntersect mode 2: typed parts only); a part without one is an
  object, tested by cRider::objectIntersect (staticObjectIntersect, full = 0: mode 1, untyped parts only), where the
  wall bit applies. A typed part never meets the object path, so its wall bit is never read.
- **The u16 +0xF6** is the solid's hit sound: 0x1fedd0 (called after the solid response, 0x10fbb8) reads it; it is
  0xFFFF on every instance with a surface. Not ported (T7H's box hits are the hit chains' records).

### 23.2 The surface values: OG's rider sound names wood, metal and glass [verified: ELF]

The rider's sound picks a group from its surface (rider +528) through a switch (0x1f8ac0: surface + 1 < 20, table
0x2bc9c0); the groups are loaded in order PACK, POWDER, LOOSE, ICE, METAL, WOOD, RAIL, ROCK, GLASS (0x1f9d8c on,
+0xa4228 + 0x50 each). Surface -> group: -1, 1, 4, 7, 8, 15-18 PACK; 0, 3 POWDER; 2 LOOSE; 5, 6 ICE; 9, 10, 11 ROCK;
**12 WOOD, 13 METAL, 14 GLASS**.

- ogsurfaces now maps **12 -> wood** (was metal, from Pipe Dream's yellow textures; OG's rails read 12 as wood too:
  RAIL_SURFACE), **13 -> metal** (unchanged, now verified) and **14 -> glass** (was "unseen": no patch uses it; the
  instances that do are Merquery's 16 glass ramps and 3 bridge windows). SSX 3's glass, wood and metal play their own
  sounds and feel.
- The other rows stay as they were: the sound groups are coarser than SSX 3's surfaces (0 and 3 share POWDER; 1, 4, 7
  and 8 share PACK; 9-11 share ROCK), so they do not settle them.
- Pipe Dream's 22 surface-12 patches change from metal to wood with this.

### 23.3 The importer (importer 15)

- `ogobjects.collision_part`: an instance with a surface gets it on **every part** of its record (mesh or box
  collision), and **no wall bit** (OG never answers it with the solid response); one without gets no ride surface
  anywhere and a wall where it bounces (unless a rider passes through it, T7I's `passes`), as before.
- Removed: the up-facing share (`wo.up_fraction` >= `RIDE_SHARE`) and the grind-rail vote (`wo.ride_surfaces`) that
  guessed a ride surface for OG's records since round T7B. The guess missed the glass ramps (their models are rotated
  into place, so their model-space faces do not face up), the office floor and the moving ramps, and gave ride
  surfaces to solids OG never rides (tree canopies, screens, the tops of walls).
- The record key now includes the surface, so two instances sharing a collision model with different surfaces get
  their own records. The import summary counts `records_by_ride` (ground / solid).
- **Sphere bodies** (method 3): no instance with a body has a surface on the disc; the rule would apply the same way.

### 23.4 What changes, per course (instances whose collision changes; IR import before -> after)

"Ground" = the record's parts now ride with OG's surface and lost their wall bit; "solid" = the guessed ride surface
is gone (still a wall).

| Course | Now ground | Now solid only |
|---|---|---|
| Aloha | 134: PipesFat 70 (metal), jumbotronShortLegs 31 (metal), invisablewall 9 + endsolid 2 (10), ssxbreakableposts 7, snowblowerC 5, jumboOvalB 3, the ice cube, the ice floes and the tiki mouth (ice), tikitunnel, DynKicker (wood) | 55: jumboscreenshort 31, TunnelGlass 13, variousRails 8, jumboscreen 3 |
| Elysium | 107: treeGtrunk 96 (snow), ssxbreakableposts 5, DynKicker 3 (wood), midrock03 2 (rock), irisdoor (metal) | 170: TreeBackA 69, TreeBackB 61, dividerglass1-5 40 |
| Megaplex | 158: GlassSurface 88 (ice), wallAstraight 21, **movingbarrierbase 13, dynRoofRamp 5, dynrampconveyor 4, dynkickerbig 3, dynrampfan, dynRoofRampPinball** (ice), the conveyors 3 (snow), pinballcover 4, endtubewall 4, opening 2, ramp, endfangrating, endtubefakeramp | 70: walltops 24, barrierGlass 12, the ad boards (AdHA-E) 25, ArchDoorWall 5, jumboscreen 2, fakebackdropsolid 2 |
| Merquery | 228: treeRtrunk 128, **glassramp 9 + glassRamp 7 (glass)**, rocks 9, treelightstrunk 8, treetrunkbase 7, **build38surf 7, build32surf 5, build32xsurf 2, buildDTbase*Surf 8 (the roofs: snow)**, **beamglassSurf 4 (metal), bridgeWindow 3 (glass)**, sewr 4, **officecheat 3, officecarpet, hiddenfloor 2, hiddenfloor2 (snow), hallway 2, hallway2 (10)**, parkbridge*, tankerTop 2, blimp 2, sandpile 2, owning 2, parlamentStonewallsSurf 2, buildDThAwning, buildDTfshit / 2, grainconveyor (wood) | 60: eventturnsignalL / R / T 28, fuckingcoolbillboard 7, stadiumA / B 6, blimpad 5, buildresBLow 2, build36 2, glassRampSolid 2, stadiumfences 2, the neon signs, signturn, bridgeDoor, subwaycap |
| Mesa | 931: treeBtrunkLow 925, treeBtrunk 2, treeAtrunk 2 (10), brisurf, bridgesurface (wood) | 8: addBoard 7, brisolid |
| Pipe Dream | 1: secretdoor1 (snow) | 22: Ruler |
| Snow Dream | 704: treeB3s12m 696, ssxbreakableposts 8 (10) | 88: treeA3 61, treeA1 27 |
| Untracked | 42: rockA 22, rockB 10, rockC 8 (powder), platform, hiddenramp (metal) | 0 |
| Warm Up | 102: eventturnstructureR / L 51 (newly ridden) and eventturnsignalR / L 51 (their guessed ride surface kept, the wall bit gone), all surface 10 | 0 |

Surface 10 (Tricky's "Wall", the cliffs; the port's impassable, as on the patches) is the trunks', posts' and the
turn gates' surface: they are ground with steep faces, as a cliff patch is, in OG and now in the port.

### 23.5 The user's spots (Linux, a warp onto each spot, the rider's surface and motion state logged)

- **Merquery's glass ramp** (warped at its foot, the user's line): before, the rider wipes out at the ramp and stays on
  the snow below it; after, it rides up the ramp on glass (SSX 3 surface 11) from the first contact, airs off its top,
  hits the solids at the gap (glassrampSolid 8 / 9, buildresBLow 9 / 10: OG solids) once and rides the glass roofs
  between the buildings for about 9 s before dropping to the snow, as in the reference PCSX2 video.
- **Merquery's office building**: before, the rider leaves the rail into the office in the air (no floor under it),
  floats through, stops and is reset; after, it rides the floor (hiddenfloor2 / officecarpet: ground) through the
  building and airs off the far end onto the next rail.
- **Megaplex's moving ramps**: the roof ramp (dynRoofRamp_02, through its trigger at the foot): before, the rider wipes
  out on it and stops dead for 1.5 s; after, it rides up it (surface 4: OG's 5, ice) and airs off. The ramp's
  animation node goes live at the trigger (tick 305) and its collision rides with that node; its pose read constant
  while ridden, so a ramp caught mid-motion was not seen. The conveyor ramp (dynrampconveyor_00): before, the rider is
  thrown sideways off it; after, it rides straight over it (surface 4). The big kicker (dynkickerbig_01): after, it
  launches the rider (surface 4).
- Crops (scratch only): the glass ramp and roofs, the office, the roof ramp, before and after.

### 23.6 Races, Slopestyle, free ride (Linux, lockstep, the autopilot as rider 0 and 5 computers; 900 s limit)

| Course | Race before (rider 0) | Race after (rider 0) |
|---|---|---|
| Aloha | P4 at 15966 (+50.7 s), resets 9, wipeouts 11 | P2 at 10380 (+3.2 s), resets 3, wipeouts 10 |
| Elysium | P1 at 20048, 0 / 7 | **no finish**, 1265 m left (below) |
| Megaplex | P6 at 41375 (+229.8 s), 5 / 22, a 5.7 s stall | P2 at 15291 (+3.7 s), 0 / 8, longest stall 1.8 s |
| Merquery | no finish, 2417 m left (circling below the glass ramp) | **no finish**, 729 m left (below) |
| Mesa | P4 at 14418 (+22.4 s), 7 / 5 | P1 at 12006, 0 / 1 |
| Pipe Dream | P2 at 5559, 0 / 1 | the same |
| Snow Dream | P2 at 8989 (+3.6 s), 0 / 1 | P1 at 8989, 0 / 1 |
| Untracked | P1 at 14582, 0 / 0 | P1 at 16262, 0 / 2 |
| Warm Up | P5 at 13123 (+4.3 s), 0 / 0 | P5 at 13270, 0 / 1 |

- **Merquery** (OG.md 15.5, 16.6, 18.4): the autopilot now rides the glass ramp, the roofs and the office; it jumps
  past the sewer's mouth (race tick 14100) and circles on the sewer pipe's roof (sewr_5: ground, OG surface 1) above
  AI path 191's point 5, 8 m below it, to the limit. The 5 computers finish in 15061-16789 (+0-28.8 s); before,
  21834-76637 (+0-913 s). So the race does not yet finish without circling: the sewer is the next stop.
- **Elysium**: the autopilot wipes out against dividerglass5 (race tick 15600) and circles between the glass dividers
  (dividerglass1-5, divider: OG solids, +0xFE none) to the limit; before, they carried a guessed ride surface and it
  rode over them. The 5 computers finish (20520-27871; one stalls 8.4 s there). Slopestyle (offline Jam) on Elysium
  goes from a finish to a DNF with this, presumably the same spot [I: not traced].
- **Megaplex**: the 5.7 s stall (15.x) is gone with the moving and glass surfaces ridden.
- **Slopestyle** (offline Jam, 2 autopilot riders, the 8 courses with it): every heat ends; rider 0 finishes on all
  but Merquery (a DNF before and after) and Elysium (a DNF after, above); the scores move with the rides. **Free ride**
  to race tick 36,000: Warm Up and Pipe Dream unchanged; Merquery before stopped at the sewer (2 resets), after it is
  much further on (6 resets); Megaplex and Aloha further; Snow Dream 3 -> 5 resets. No crash or fatal line in any run.

### 23.7 Checks

- Two runs identical: Merquery's race (1,047 tick lines to the limit, the stats) and Megaplex's; Windows (-O2) = Linux
  (-O0): Megaplex's race (every tick line, the stats), Merquery's to race tick 90,600 (303 lines: the glass ramp, the
  office, the sewer).
  The Jam loopback on Merquery was not run: WSL's Windows interop failed (Exec format error) after the Windows
  races.
- Two imports of all 9 courses identical; validate clean; every compile as before (Megaplex's Slopestyle world fails
  with 8 checkpoints over 4 passes, as before this round); the import on 1af74c67 (T7P 2, T7N, H8 in) has the same
  collision and instances as on T7I. OG selftest 0 failures (a new case: +0xFE 14 rides as glass with no wall, 0xFFFF
  is a wall unless passed through); Tricky's selftest ok.
- Tricky: its importer and its shared helpers are untouched (only importers/og changes), so its compiles are
  byte-identical by construction; Tricky already reads its own tag (TRICKY.md 12.2-12.3: the SSF record's word +12).
- No C, C++, host, pc/ or build file changes: the classic builds, elf_check and the source checks (trap / odr /
  override / cc / pun / fmt / layout) are untouched by this round and were not rerun.
## 24. Round T7Q: Mesa's rolling pipes, Snow Dream's chair lifts, SSX 2000's object contact (2026-12-07)

*Fork T7Q (importer 16 after T7R's 15, compiler 52), IR 1.42 (IR.md 49), COMPILER.md 47. Brief:
tools/.harness/port/BRIEF_T7Q.md.*

### 24.1 Mesa's pipes roll after a fast hit [verified: ELF; runs]

- **The data:** Mesa's 138 `railPipesBottom` hold one effect: a speed test (record 4, 75 km/h), a Roller node (mass
  200, elasticity 0.001, no model of its own: +20..+28 zero, 0x124468's test), a 2 s wait and their own State 2.
  T7H mapped the test to the toggle's trigger (`speed_min`) and T7F mapped the State 2 to its delayed action. Before
  this round the Roller was counted as lost.
- **The import:** ogbehaviours gives that toggle a `'gated'` start item (only a speed-tested toggle of the instance's
  own, a drawn or solid instance, a Roller that passes `_roller_ok`). ogscripts writes it in the toggle's start script
  as MakeObject + AddRoller, Tricky's opt-in `roller` form (T7I's collide-script Rollers use the same form).
- **The runtime:** StartGroup sets cWScriptMan::IntersectInfo for the start script as a collide script's call does:
  the instance, mesh 0's sphere tree of its own collision (method 3), the contact point and normal. cRollerModifier's
  constructor copies the tree, its centre of mass and inertia.
- **Seen:** on Mesa, pipe 775 rolls after rider 0's hit at AI tick 2,471: 16.0 m in 2 s, its up axis (0 0 1) ->
  (-1 0 0). Crop (scratch): mesa_pipe_air.png.

### 24.2 Snow Dream's chair lifts: SplinePath [verified: ELF; runs]

- **The record** (record 1, kind 1, 176 bytes; 0x1e6b68): +10 u16 the .wdx spline, +12 the sequence (1: wrap), +16
  the orientation (0 heading + pitch, 1 heading, 2 pitch, 3 none), +20 the copies, +24 the speed (m/s), +28 the
  heading (rad; OG's yaw is pi/2 + it - atan2 of the tangent), +32 the draw spline, +36..+48 the colour.
- **SSX 3's equivalent** is AddMultiSpline (Tricky's particle kind 1; TRICKY.md 24.1): SplineId, Orient (OG 0..3 ->
  3, 2, 1, 0), NumModels, the speed in km/h (x 3.6), the heading in degrees (90 + it), the colour. ogscripts converts
  the record to Tricky's form (opt-in `splinepath`), and tricky/scripts.py writes MakeObject + AddMultiSpline with
  SplineId an IR rail (IR.md 49): OG's IR rail k is the .wdx's spline k.
- **Snow Dream:** 5 lifts on rails 85, 71, 57, 35, 34 with 10, 10, 15, 15 and 30 chairs: 80 instance records.
  - SSX 3's cInstanceMan holds 64, and allocInstance has no empty check. The hook instance_pool raises it to 256 on
    imported tracks (COMPILER.md 47), and the compiler refuses a world whose scripts could take more.
  - Each lift is its instance's focus script (instances 95, 845, 1953, 2767, 3678), so a lift starts when its
    instance comes into focus.
  - Seen: in a free ride to AI tick 1,530, the pool's records in use went 14 -> 43 (of 256; records past 64 in use)
    at AI tick ~330. The chairs move along their rails at 16.3 cm a tick (the record's 10 m/s: 36 km/h), and 15-20
    copies are drawn per frame (models 0xe39, 0xab6).

### 24.3 SSX 2000's object contact: the collide script first, a Roller never wipes out [verified: ELF; runs]

- **OG's order** (0x10f6cc): the rider's contact with a solid instance runs its hit chain (the collide script:
  MakeObject + AddRoller on Snow Dream's and Aloha's balls) **before** the response 0x10fe48.
  - With a Roller attached, the response takes the soft branch 0x10ffc4: k = 1 / (m_rider / bounce + 1) and
    delta = sqrt(max(0, (vn k)^2 - (1 - grip) k)) - vn k, which is <= 0. There is no push-out.
  - The reaction 0x110cb0 gets f12 = delta. It wipes out when delta > 833.333 facing + 1,944.44 and bumps when
    delta > 833.333 facing (gp 0x2c8ff0: gp-31916 = 833.333, gp-31912 = 0.2, gp-31908 = 1,944.44). With delta <= 0,
    a Roller never wipes the rider out.
- **SSX 3's order:** cRider_checkObjectCollisions responds first (doObjectCollision, reactToCollision on the closing
  speed info->Vel: thresholds 416.5, 833.3, 1,388.9 k, 2,083 k). The collide script runs later, in
  cRider::updateSplit10. The first touch of a still pole is a wall (a stall or a wipeout).
  - Snow Dream's Roller 1888: a stall of 3.5 s at race tick ~4,170 and a reset at 4,286.
  - Aloha: rider 0 knocked into reset volume 197 at race tick 472, 13.8 m past ball 963.
- **The port:** the rider rule `response_before_hit_script` false (importer 16; IR.md 49, the member's rule
  COMPILER.md 47). Hook object_hit: the collide script runs before the response, and a soft contact (shouldRebound
  false) reacts with the rebound's normal speed 0. The OG imports only: SSX 3's and Tricky's tracks keep SSX 3's order.
- **Seen:**
  - Snow Dream: rider 0 touches Roller 1888 at AI tick 4,056 in the air and goes on (no stall). There are 0 resets
    through race tick 4,800.
  - Aloha's race: rider 0 P2 at 11,603 (base P4 at 15,966), resets 6 (9) and wipeouts 6 (11); 38 resets for the
    6 riders (43).
  - Aloha still resets rider 0 at race tick 454 in OG's reset volume 197 (cell 49, instance 150), riding this time
    (motion state 0) after a wall deflection at AI tick 627 that hit no instance. This is the autopilot's line into
    OG's own volume, not a Roller.

### 24.4 Gates (on fork e2491452, T7R; Elysium left out: T7R's glass dividers, round T7S)

| Gate | Result |
|---|---|
| Scope (on 14a15998, before the rebase; the rebase changed no host code) | SSX 3's Snow Jam (race, classic off): 3,649 tick lines and 12 frames identical before / after. Tricky: all 11 worlds compile byte-identical; Garibaldi's race identical (P1 14,023, 49 tick lines) |
| Race, 8 courses (T7R -> T7Q) | Mesa, Pipe Dream, Untracked unchanged (Mesa's tick log differs: 33 -> 63 toggle starts, rider 0's rolled pipes 7 -> 14); Snow Dream P1 8,989 -> 8,422, wipeouts 1 -> 0; Megaplex P2 15,291 -> P1 15,503; Merquery no finish -> P5 17,814; Warm Up P5 13,270 -> 13,092; Aloha P2 10,380 -> P4 14,228 (both first lose rider 0 by volume 197, 24.3; chaotic after) |
| Free ride, 8 courses | no fault; Megaplex, Mesa, Pipe Dream, Untracked tick logs identical; Aloha, Snow Dream, Merquery, Warm Up change at their first object contact (the rule) |
| Determinism | two runs identical (Mesa, Snow Dream races); Windows -O0 = Linux (Mesa, Snow Dream: every common tick line, the same finishes) |
| Loopback | Mesa race, dedicated server + 1 client at 65 ms (2 games at most): 748 hashes checked, 0 bad; 61 toggle starts on both, the same (28 of them pipes' Rollers). Mesa's Jam (Slopestyle, 2 clients, on 14a15998): 182 hashes each, 0 bad, but no pipe on its line |
| Imports | two imports identical (Mesa, Snow Dream); validate OK on all 9; OG and Tricky selftests OK |
| Retail | classic identical at -O0 and -O2 (3,000 race ticks, T7R vs T7Q); elf_check: checksum OK, the hybrid byte-identical; layout_check OK |
| Checks | trap 0; odr 0 outside the baseline; override 0 findings (146 hooks); fmt 0 SHORT; pun = the baseline (91 283 55 0 1); cc 0 fatal (after the ir_fix fix, COMPILER.md 47) |

### 24.5 Not done

- Snow Dream's lift: the chairs' motion is shown by their records (16.3 cm a tick), not by a crop; the frames show
  the carried figures, but the camera moves too.
- The fireworks' sounds, the slot-4 chains and signals (node codes 0x122888 State, 0x126cfc, 0x12b5a4, 0x12e7ac
  TrickTrigger; Ftrigger010), and the ambient SoundBoxes: not started.

## 25. Round T7S: what stops the autopilot after T7R: Elysium's glass dividers break, Merquery's sewer is the autopilot (2026-12-07)

*Brief tools/.harness/port/BRIEF_T7S.md; measured on fork 783217a5 (e2491452 + FP2) + the round's patch, then rebased on
T7Q (7ce394d1: importer 16) as importer 17 and rechecked (25.4). Addresses are SLUS_200.95, read in a scratch disassembly (not kept).*

### 25.1 Elysium's dividers are glass that cracks and breaks [verified: ELF; data; runs]

- **What they are.** Eight dividers stand across the course between (56,800, 125,100) and (37,000, 148,700), about 33 m
  apart: each a frame (`divider_*`: four 50 cm posts and a top bar 9 m up; OG solid, no ride tag) holding five glass
  panes (`dividerglass1-5_*`, 40 in all: flat boxes 8.5 x 10.6 m, flags 0xA1, method 2, +0xFE none, bounce 1e30, grip
  0.5). T7R was right that the panes are no ground; they are not permanent solids either.
- **Their hit chain is a Cracked node** (slot 1: node 14 alone; the allocator's 112-byte "Cracked", 0x123c50). OG's
  Cracked is Tricky's (TRICKY.md 20.2), its fields 4 bytes earlier: the constructor 0x12b3d0 takes +8 the lifetime
  (x 60 -> +52) and +12 the strength (+60), sets a 30-frame cooldown and calls the hit 0x12b788 with the contact that
  made it; the hit takes |Direct . Normal x the signed closing speed| x 0.036 (gp-29796, `abs.s`) off the strength;
  the update 0x12b520 counts a positive lifetime down (`blez` at 0x12b53c: 0 never counts) and at strength <= 0 runs
  slot 4 (0x222970(.., 4)), or makes the object dead when it has none (0x1223f0).
- **The panes:** lifetime 0, strength **2 km/h**; slot 4 = State 2 on the pane, a sound, and an apply that throws its
  junk twin (`dividerglass*junk`, MeshAnim). So the first hit at more than about 11 degrees off the glass (at 15 m/s)
  breaks a pane: OG's rider-object test runs the chain before the solid response (0x10f6cc, 0x10f6d4), so the rider
  meets the glass once and the pane is dead from the next update. OG's riders go through the dividers.
- **The other user:** Megaplex's 88 `GlassPane` (hit-only, not solid; lifetime -1, strength 30; slot 4 kills its
  `GlassSurface` too): Tricky's Megaplex panes (TRICKY.md 20.6). Not taken this round (below).

### 25.2 The import (importer 17) and pc/tracks

- `ogbehaviours.cracked`: a solid object (mesh or box) whose hit chain is one Cracked node, beside sounds only, with
  a lifetime <= 0, a strength > 0 and a slot 4. Its record is IR 1.9's hit record (`hits: "behaviour"`, Tricky's hit
  part: no wall, no ride surface), its behaviour pc/tracks' `cracked` (the strength; no cover), and its slot 4 its
  `expire` script (ogscripts: State 2 on itself -> MakeDead, the apply -> MakeMeshAnim on the junk twin, kept hidden by
  `twins`); the break's sound is listed, not played. Elysium: 40 panes, 5 hit records, 40 expire scripts.
- **pc/tracks/hits.cpp** took the loss with the closing speed clamped to >= 0 (SSX 3's tCollideInfo::Vel). A flat box
  is two coincident faces; the static-object test reported the far one (its normal along the motion), so every hit
  read 0 km/h and no pane broke (a first run: riders passed through whole glass). The loss now uses the signed speed,
  as OG's 0x12b7e4 and Tricky's 0x145808 do (`abs.s` of the product), as the file's own note already said; the collide
  script's Vel stays clamped.
- Not ported: OG's lifetime 0 lets the pane forget a crack when it loses focus (0x12b6c0: lifetime >= 0 deletes the
  node); pc/tracks keeps it (Tricky's -1). The solid response OG gives on the breaking contact (one rebound) is not
  given: the pane has no wall, as Tricky's.
- Megaplex's 88 hit-only panes stay listed ("node 14 (Cracked) on a hit-only pane under a ride surface"): mapping them
  needs pc/tracks' pane table (kMaxPanes 64) raised and Megaplex's race checked.

### 25.3 Merquery's sewer: the autopilot, not the import [verified: runs; data]

- **Where it goes wrong** (Linux lockstep race, seed 1, a tick line every 20 ticks): rider 0 leaves a kicker on the
  sewer's upper deck at race tick 13,840 (x 51,066, 15.6 m/s, z -94,648), flies low, loses half its speed at x 52,156
  (z -94,954: into `Rods_05`, a drawn mesh solid with no ride tag over the gap, x 51,752-55,248, z -95,766..-94,477)
  and drops 2.6 m to the level below (tick 13,980). There it rides beside the channel AI path 191 descends (its
  points 3-7, 8 m lower), outside its side wall, and circles at (55,200, 132,900, -97,680) to the limit.
- **The computers take the same kicker and clear it:** r2 at (51,605, -94,155) at 13.8 m/s and r4 at (52,019, -94,014)
  at 12.6 m/s, both in the air and 7 m above rider 0 at the same x though slower, then on the far deck (r1 on the
  ground at (54,152, -94,964)), the turn gate at x 57,900 and down the channel. A slower rider higher over the gap is a
  rider that jumped at the lip [I: SSX 3's AI on the path's jump event, OG's 14 read 300 cm ahead by 0x120cf0; not
  traced per rider]. The autopilot (pc/net's input bot) steers at IntersectPos and jumps only after 2 s slow: it never
  jumps at a lip.
- **So the stop is the test autopilot.** The rods are OG solids (+0xFE none) as T7R imported them; OG's riders (a human
  or OG's AI) jump the gap. Nothing in the import changes; Merquery's race gate is marked in 25.4's table with this
  reason. Making the autopilot jump at the path's jump events (OG's rule) is a pc/net / pc/tracks change left for a
  round that owns the bot (it also drives the online tests' absent humans).

### 25.4 Gates (Linux -O0 lockstep unless named; the autopilot as rider 0, 5 computers, seed 1, 900 s limit)

- **Imports:** all 9 courses imported twice, identical; validate clean. Against e2491452's importer only Elysium's IR
  changes (behaviours, collision, colours, instances, models, provenance, scripts; the junk twins kept hidden); the
  other 8 differ only in manifest.json (the importer version; Megaplex's Cracked line reworded), and **their compiled
  worlds (F / R / S) are byte-identical**, so their races, Slopestyle and free rides are those of the build before this
  round (hits.cpp acts only on a world with Cracked panes: none of the 8). Elysium's 3 worlds compile.
- OG selftest 0 failures (a new case: a solid Cracked object is mapped; not hit-only, not with a lifetime); Tricky's
  selftest ok; Tricky's importer and compiler untouched, so its 11 worlds compile byte-identical by construction, and
  Garibaldi's / SSX 3's races meet no Cracked pane (pc/tracks' Cracked state stays empty).

| Course | Race before (e2491452's import) | Race after |
|---|---|---|
| Elysium | no finish, 1,265 m left, resets 0, wipeouts 6 (circling between the dividers from race tick ~18,000) | **P1 at 19,404**, resets 0, wipeouts 5; 19 panes broken (rider 0 broke 7, the computers 12); on 7ce394d1 (T7Q's rules in): **P2 at 19,903** (+19.7 s), resets 0, wipeouts 8, 18 broken |
| Merquery | no finish, 729 m left, resets 3, wipeouts 9 | the same (worlds identical): **the autopilot's limit** (25.3), not a gate of the import |
| Aloha, Megaplex, Mesa, Pipe Dream, Snow Dream, Untracked, Warm Up | 23.6's "after" column | the same: worlds byte-identical |

- Elysium and Merquery were raced on this round's base build (fork 783217a5 + the base import) and reproduce 23.6's
  numbers exactly, so 23.6 stands for the other 7 on this build.
- **Slopestyle** (offline Jam, 2 humans, the autopilot on rider 0): Elysium before, P1 DNF (both DNF, no medal);
  after, **P1 finishes, score 3,630, gold** (P2, not driven, DNF). Merquery: the heat ends (results, both DNF: 23.6).
- **Two runs identical:** Elysium's race twice on Linux (67 tick lines, every stats and Cracked line).
  **Windows (-O2) = Linux (-O0):** Elysium's race, every tick and stats line, the same 19 breaks.
- **The first run without the hits.cpp change** finished the same (P1 at 19,404) with no pane broken: every contact
  read 0 km/h (25.2), the riders passing through whole glass.
- **Rebased on 7ce394d1 (T7Q):** the 8 other courses' compiled worlds are byte-identical to 7ce394d1's, two imports
  identical, validate clean (Megaplex's Slopestyle world fails to compile on both, as before); OG selftest 0 failures,
  Tricky's ok; Elysium's Slopestyle the same (P1 3,630, gold).
- **Tricky (hits.cpp is shared):** only Megaplex has Cracked panes (20; Merqury none). Its race (seed 1, the
  autopilot) before and after the hits.cpp change, on 783217a5 and again on 7ce394d1: every tick line and stats line
  identical (rider 0 P1 at 16,074); 6 panes break instead of 4 (17 cracks instead of 15): contacts with a negative
  closing speed (rider 3 on pane 7 at tick 5,294: 81.8 km/h) now count. Tricky's own hit does the same: 0x145808
  multiplies Direct . Normal by the contact's +48 (signed) and takes `abs.s` of the product before the subtraction.
- Not done: crops of the two spots (the runs' frames were not dumped); the Jam loopback on Elysium: 7ce394d1's win32
  link fails (`_12cInstanceManii` undefined: the cInstanceMan(int, int) constructor T7Q's pc/tracks/pools.cpp
  calls), so there was no Windows exe for tools/online/loopback_race.sh.

## 26. Round T7T: SSX (2000)'s leftovers: the slot-4 chains, TrickTriggers, box sounds, Megaplex's glass (2026-12-07)

*Fork at 53081194 (T7S). Importer 18, compiler 53, IR 1.43 (IR.md 50, COMPILER.md 48).*

### 26.1 The slot-4 callers [verified: ELF; data]

A slot-4 chain runs when a node calls 0x222970(.., owner, 4). The four callers are four node classes (22.6 called
0x122888 the State node's: it is the Counter's):

| Code | Node (kind) | On the disc |
|---|---|---|
| 0x122888 | Counter (6) | Megaplex's `roofstrutpoly` (made by `pinballramptrig`'s apply): slot 4 is one sound |
| 0x126cfc | Timer (8) | none |
| 0x12b5a4 | Cracked (14) | the break (25.1): Elysium's 40 dividers, Megaplex's 88 `GlassPane` (26.2) |
| 0x12e7ac | TrickTrigger (21) | 13 boxes: Elysium 5, Merquery 5, Megaplex 2 (`fxtrig01` / `02`), Snow Dream 1 |

- Counter: ctor 0x122790 (+52 count, +56 life x 60); its update 0x122860 runs slot 4 via 0x124338.
- Timer: ctor 0x126bf0 (+52 lifetime x 60, +56 delay x 60); update 0x126cc8; signal 1 sets the delay.
- TrickTrigger: ctor 0x12e4d8, update 0x12e6c0 (below). Snow Dream's is `Ftrigger010`.

All 155 slot-4 emitters (Megaplex 70, Merquery 54, Elysium 25, Snow Dream 6) are the TrickTriggers' fireworks. The
Counters' and the Cracked nodes' slot 4 hold sounds and applies only.

- **TrickTrigger** (216 bytes). The ctor stores +56 = the record's i32 +12 (the points asked: 4,000 and 5,000 on
  Megaplex), +72 = f32 +16 x 60 (the hold: 20 s on all 13), +76 the rider and +60 that rider's points then (rider
  +0x83d0 +112, the score the medals read).
  - The update, each frame: while the rider is in the owner's volume and not in the air (rider +844 != 1), it
    compares the points gained since the hit with +56. With them, it runs slot 4 once, forgets the rider and holds
    +72 frames before it ends. Short of them, or out of the volume, it ends: the next hit makes a new one.
  - The hit dispatch 0x122e10 refuses a hit while the owner has a node, so one rider at a time and none in the hold.
- **Signals** (records 2 / 8) and node start / stop (records 9 / 10) are in no TrickTrigger chain. Record 2 / 8 go to
  the owner's node (vtable +196 with an i32 level and an f32); only the Timer reads one (signal 1), and no Timer is
  on the disc.

### 26.2 The import (importer 18)

- **TrickTrigger boxes.** `ogparticles.trick_trigger`: a hit chain that is one node 21 gives (points, hold). Its
  owner's slot 4 becomes a trigger box with `trick: {points, hold}` (IR 1.43), never `once`; its fires are the slot's
  emitters (the walk as for slot 1).
- **Box sounds.** A box row's sounds that T7H's world sounds do not play (after a wait or a speed / random test, past
  the first level, or in a slot 4) become the particles chunk's `sounds` ({patch, delay, at}) and the box rows'
  `sound` entries (with the row's test). Sounds whose patch the course bank lacks are dropped and listed (Megaplex
  113, 66). Counts: Aloha 48, Elysium 72, Megaplex 44, Merquery 46, Mesa 92, Snow Dream 64; Pipe, Untracked none.
- **Break sounds.** A Cracked break's record 7 is a `PlayAudio` in its expire script when the bank has the patch
  (Elysium's dividers 64, Megaplex's panes 65).
- **Megaplex's 88 hit-only panes.** `ogbehaviours.cracked` now takes hit-only panes too. A hit-only pane's cover is
  the one solid instance its slot 4 makes dead (an apply holding State 2): its `GlassSurface`. The pane's behaviour
  gets `covers` (pc/tracks' Cracked cover, Tricky's Megaplex: the cover's contact is the pane's), and the expire
  script is PlayAudio 65, MakeDead the pane, MakeDead the cover, MakeMeshAnim the junk twin.
- ogsounds no longer lists the chains the particles chunk or the breaks now play as "not played".

### 26.3 pc/tracks

- **The .ptc member, version 5** (COMPILER.md 48): a 68-byte box (version 4's 56 + the first sound, the sound count,
  the points, the hold; flag 2 = TrickTrigger), the box sounds (u16 sound, u16 test) and the sounds (u16 patch, u16
  delay, f32 at[3]). Version 3 / 4 worlds load as before.
- **particles.cpp.** A TrickTrigger box (`TrickTick`): a rider in the box arms it when it is not held, with its points
  (cRiderMetrix Totals.TotalPoints: SSX 3's points, which evAddPoints adds on landing). The armed rider, each presented
  tick: out of the box, disarmed; in the air (MS_Air), it waits; on the ground with the points gained, the box fires
  (its fires and sounds) and holds `hold` frames; short of them, disarmed. Plain boxes play their sounds with the
  row's test (one draw per test per hit, shared with the fires). A delayed sound waits in the pending queue as a fire
  does.
- **sounds.cpp `PcTracksSoundsAt`** plays a course-bank patch at a point through T7H's path (presentation scope, never
  in a re-simulation).
- **hits.cpp** kMaxPanes 64 -> 256 (memory pc-raise-hardware-limits: a host table of imported tracks only; Tricky's
  most is 20). The ring stays 256 x 2 KB.
- Presentation only, as the fires: the boxes run on presented ticks and change no rider.

### 26.4 Megaplex's Slopestyle [verified: runs]

- **The compile failure.** OG's race line gives Megaplex 2 gates (code 12, 14.2) on each of its 4 passes: 8.
  SSX 3's cPathSys::CheckpointList holds 6, so the compiler refused the world. Now (compiler 53) a lap world whose
  gates pass that limit keeps one pass's gates in the path file (the last pass's) and sets the rules word's
  BEH_RULE_PASS_CHECKPOINTS (the behaviour member's version 21). The hook track_path_dist flags the earlier passes'
  gates (`PassCheckpoints`: the same rule as cRider_checkTrackPathEvents' loop, each gate + pass x the lap length).
  It refuses a world whose single pass holds more than 6.
- **The laps in a Jam's Slopestyle.** `LapsOn` ran the lap gate in a race, standalone Freestyle and free ride only.
  A Jam's Slopestyle (kGAMEMODE_SLOPESTYLE off a Track Packs pick) rode Megaplex as one lap: nobody finished (dnf,
  score 0). It now runs in kGAMEMODE_SLOPESTYLE and the Freestyle Jam too (Tricky's lap counter tests the course
  alone, FREERIDE.md 5).
- **Open: the start's gates.** cRider's initPath measures the start with a hintless path search (142,349 cm left);
  the first tick, with the hint, measures 20,062 at the same point (Megaplex's start lies in the lap's tail, past the
  marker). The first tick's MinDistanceLeft therefore drops a lap and flags the lap's 2 gates, and the race's start
  does it again: 4 gates at race ticks -1 / 0 (+180 s on a Jam rider's clock). Megaplex's races start the same way
  (not checked there: the gates do nothing in a race, but the path events in that range fire). A fix (measure the
  start as the tick does, in track_path_init) would change Tricky's Megaplex too: not done; for the user.

### 26.5 Aloha's reset (rider 0, OG's reset volume 197) [verified: runs]

- The deflection hits no object: with every object contact of rider 0 logged (hook object_hit, race ticks 431-455)
  there is none. At AI tick 627 rider 0, on the ground (motion state 0), slows from 2,402 to 1,648 cm/s and turns
  about 40 degrees toward +y at (-5,906, 7,019, 53,521): the course's own ground there, not an instance. From there it
  rides into volume 197 (cell 49, instance 150) at race tick 455. Not followed further (which patch or edge).
- **Not T7S, not the import.** Aloha's race world from 7ce394d1's importer (T7Q as landed) is byte-identical to
  53081194's, and 7ce394d1's host on it gives the same race: P4 at 14,228, resets 4 (as 53081194). T7Q's P2 at 11,603
  (24.3) was measured on its pre-rebase fork (T7R's e2491452); the landed T7Q, on the online rounds, already gives P4.
  The reset at race tick 454 / 455 is in both; the places part later in the race.

### 26.6 Elysium: T7Q's contact rule costs the autopilot P1 [verified: runs]

- The same world with the rider rule `response_before_hit_script` true (SSX 3's order): P1 at 19,404, wipeouts 5. With
  OG's order (T7Q's false, the import): P2 at 19,903, wipeouts 8. So the rule is what moves it.
- The only contacts the rule changes in the first 3,900 race ticks are computer rider 5's, at race tick 3,086 with
  one of Elysium's Roller objects (MakeObject + AddRoller, mass 1, elasticity 0.7): OG's order runs the collide
  script first, so the contact is soft (closing speed 945 -> 0 for 6 ticks) where SSX 3's order bumps the rider.
  Rider 0's own contacts do not change: its race parts from 3,600 on, through rider 5's changed line.
- It matches OG's order (0x10f6cc, 24.3); the place is the field's knock-on, not a rule of its own.

### 26.7 Gates (Linux -O0 lockstep unless named; the autopilot as rider 0, 5 computers, seed 1)

| Course | 53081194 (T7S) | T7T |
|---|---|---|
| Aloha | P4, 14,228 (resets 4) | the same |
| Elysium | P2, 19,903 (0) | the same |
| Megaplex | P1, 15,503 (0) | the same (a TrickTrigger fires: rider 1, 9,410 points over 5,000; panes break) |
| Merquery | P5, 17,814 (5) | the same |
| Mesa | P1, 12,006 (0) | the same |
| Pipe Dream | P2, 5,559 (0) | the same (world unchanged) |
| Snow Dream | P1, 8,422 (0) | the same |
| Untracked | P1, 16,262 (0) | the same (world unchanged) |
| Warm Up | P5, 13,092 (0) | the same (world unchanged) |

- Every place, time, reset and wipeout is unchanged: the TrickTrigger boxes, the box sounds and the breaks' sounds
  are presentation (presented ticks, no rider changes), and Megaplex's panes have no wall (Tricky's).
- Slopestyle (a 2-human Jam on the autopilot): Megaplex now compiles and ends with a winner (12,540 to 2,270; it was
  refused by the compiler); Elysium as before.
- Two runs identical (Megaplex, Elysium: every tick line). Windows (win32 -O0) = Linux on Megaplex and Elysium.
- Imports identical twice (all 9, IR and worlds); validate clean; the OG (2 new cases: a pane's cover, a TrickTrigger)
  and Tricky selftests pass. Tricky's 11 worlds compile byte-identical.
- Loopback (Linux, a dedicated server + 1 autopilot client, 65 ms; a Jam takes 2-6 humans, 3 processes, over the
  shared PC's limit of 2): Elysium's race 848 hashes, 0 bad; Megaplex's race 727, 0 bad
  (on the rebased tree).
- Classic identical at -O0 (the rebased tree) and -O2 (3,000 race ticks); SSX 3's Snow Jam race identical to
  53081194's (3,442 tick lines); Tricky's Garibaldi race identical (P1, 14,023). A Megaplex race with the sound log
  plays 55 box-row sounds (the fireworks' and the TrickTrigger's).
- trap 0; odr 0 outside the baseline; override 0 findings; cc 0 fatal; fmt 0 SHORT; pun = the baseline (91 283 55 0
  1); layout_check OK (pc/ static data +6 KB: the pane table); elf_check: checksum OK, the hybrid byte-identical.
- Rebased onto ef7be3dc (FP3): its Megaplex and Elysium races give the same tick lines as before the rebase.

### 26.8 Not done

- **The ambient SoundBoxes** (19.3): not ported. 0x202518 takes the box's sound id at +56 (lh): ids below 128 go the
  course bank's way (0x202854); 128 and above index a per-id table at the audio object +0x8baf8 (id - 132) and load
  bank slot 4 (0x2023f8, 0x1f4ae8). The .wds reader and a looping, fading voice in pc/tracks are still to do.
- Megaplex's start gates (26.4); the patch or edge that deflects Aloha's rider 0 (26.5).
- A dedicated server running a Slopestyle without a format (1 human) crashes at race tick 1 in
  cSSXAudio_UpdateBoostBar (a null at +0x874), on 53081194 too (Elysium): pc/net's, not this round's. The Megaplex
  loopback is therefore a race.
- Megaplex's Counter slot-4 sound (`roofstrutpoly`) and the CrowdBox scripts stay listed.

## 27. Round TF: the play-test reports on the imported courses (2026-12-11)

*Fork tf (pc/tracks/race.cpp, src/object/animnode.cpp, include/pc_hook.h, tools/tracks); OG importer 19, compiler 54,
IR 1.44. Runs: Linux -O2, lockstep, the Quick Play race descriptor, the autopilot on rider 0.*

### 27.1 Mesa's bridge: riders fell through it [verified: ELF, runs]

- **Cause.** The deck the riders ride is `bridgesurface_00` (cell 115, instance 40): undrawn and solid (flags 0xa0),
  a mesh collision of model 391, ride surface 12 (wood), with the same start chain (an AnimObject) as the drawn
  `bridgesway_01`. Its model's mesh is animated: a rest matrix (a pivot about 13 m above the deck, swing +-0.12 rad,
  0.20 rad of yaw) and a 120-frame sway. The collision walk 0x21ed5c tests each mesh in its own frame (the rest matrix,
  or its animation node's pose). The importer gave an undrawn instance no model, so the compiler's collision carrier
  had identity nodes: the deck's collision lay unposed, 10-27 m under the bridge (the ride surface seen hanging in mid
  air). Riders dropped through the drawn bridge onto it (race tick about 4,760, z -45,100).
- **Fix 1 (importer, `posed`).** An undrawn solid whose model's meshes are animated keeps its model as a hidden IR
  instance (IF_HIDDEN), so the compiler builds its node frames and the start chain animates it (the compiler's
  `hidden_record`: its record without the drawn bit, COMPILER.md 49). Same class: Megaplex's `ArchDoorWall_00-04`
  (they now sink with their doors) and the 3 `dynamicpillar*proxy_00` (their rest matrices, near identity).
- **Fix 2 (rider rule `ground_motion` false, IR 51).** With the deck in place and swinging 1.4-1.8 m each way every
  2.7 s, SSX 3 carried every rider off its edge into the river: the hit on an animated mesh adds the mesh's velocity
  and spin (cAnimNode::updateIntersectInfo) and the rider rides relative to it. SSX 2000's contact record carries no
  velocity (0x21f528..0x21f5d0), so the rule's hook anim_ground_still (behaviour member 22, BEH_RULE_STILL_GROUND)
  leaves a ground hit on an animated mesh without it. A solid object's contact (no ride surface) keeps SSX 3's.
- **Runs.** Before: all 6 riders end up under the bridge (lowest z there about -45,130). After: all 6 cross on the
  deck (lowest z -44,137, the deck's), no reset there; P1 at race tick 12,294 (before 12,006). Frames:
  play/review/tf/.

### 27.2 Megaplex's start [verified: runs]

- **Cause.** SSX 2000 starts every rider on the header's race line (0x19c374: line 0 on Megaplex), but the starting
  riders stand by line 1, 22 m off line 0. initPath measures the start on line 0 and meets its first node (142,349 cm
  left). The first tick's cRider::updateTrackPath, more than 500 cm off the path, switches to line 1
  (checkTrackPathSwitch(0)) and measures 20,062: the lowest distance left dropped a lap at once, so Tricky's counter
  went 4 -> 3 at race ticks -1 and 0 and the lap's gates and path events in that range passed at the start (+180 s on
  a Jam rider's clock, 26.4).
- **Fix (pc/tracks/race.cpp, track_path_init).** The same switch and a hintless measure run at the start, before any
  distance counts; Tricky's counter starts at the passes less one when the start lies past the marker (no callout).
- **Runs.** No lap callout or gate at the start; the marker passes 3 -> 2, 2 -> 1, 1 -> 0 at the same distances as
  before (306,838, 163,846, 20,863 cm left), the finish after the last: the race's length is unchanged. All riders
  finish (15,523-16,648; the order changed with 27.1's pillar proxies, from race tick 2,810).
- **Tricky's Megaplex** races identically (its riders start on their startpoint's path: P1 at race tick 16,074 and the
  same 4 marker passes before and after).
- **Open (for the user).** 0x1054d8 gives 4 laps left at the start; whether SSX 2000's own race-line walk counts the
  marker at the start too (as the port does: 3 marker passes) was not read. A start past the marker without that
  would ride 4 marker passes, a lap more.

### 27.3 The reset barriers: surface 0 resets [verified: ELF, runs]

- **The data.** The reset objects (slot 1 reaching an effect record 12, 14.3) were all imported (Aloha 294, Elysium
  162, Megaplex 30, Merquery 77, Mesa 7, Pipe 2, Warmup 2; Snow Dream and Untracked have none) and fire (Aloha's race:
  riders reset in volumes 197, 200, 209, 230). What was missing is OG's **reset surface**: the motion-state switch
  (rider +848, table 0x2a7230) runs state 3 (riding on the ground, 0x1388e8; set after a ground contact, 0x11084c) and
  state 14 (its sub-state, 0x139dd8), and both end in `if (pad & 1) reset; else if (rider +528 == 0) reset` (0x138bbc,
  0x13a1fc; the request 0x107070). Rider +528 is the ground's surface, copied from the contact record's surface (+52)
  at 0x110650, 0x11082c, 0x1108a8 and 0x112820. 14.3 read only the contact record's readers.
- **Where.** Surface 0's 3,496 patches (all 9 courses) are the out-of-bounds slopes: their median distance from the
  nearest AI path node is 50 m on Mesa (others 10 m), Aloha 31 (9), Elysium 64 (15), Megaplex 29 (11), Merquery 66
  (12). No solid instance has ride surface 0.
- **Fix (importer).** Surface 0 imports as snow with the IR's reset flag (PF_RESET), as Tricky's surface 0 does;
  SSX 3's native reset surface then resets a rider riding on it. Provenance `patch_reset`; ogsurfaces.RESET.
- **Runs.** Mesa, rider 0 warped onto a surface-0 slope (33,237, 36,224, -66,446): reset at race tick 2,125; before
  the fix it rode on. Every course's race still finishes (the gate below).

### 27.4 Mesa's rolling pipes: where they are

The 138 `railPipesBottom` are drawn, solid Rollers behind a speed-tested toggle (75 km/h; 24.1): 6 at 18-20 % of the
course (about (31,000-36,000, 12,000-16,000, -18,000 to -20,000) cm) and 132 at 82-88 %, in the canyon run before the
finish (x 12,000-16,000, y 72,000-92,000, z -80,000 to -84,000 cm), 0-25 m from the race line. To see them: ride
Mesa's last fifth and hit one at speed.

### 27.5 Gates

- Races (Linux -O2, compiler 54, importer 19), rider 0 on the autopilot: Aloha P2 10,820, Elysium P1 19,698, Megaplex
  P4 16,397, Merquery P6 70,579, Mesa P1 12,294, Pipe P2 5,559, Snow P1 8,422, Untracked P1 16,262, Warmup P5 13,092;
  every course ends at the results. Merquery's +941 s is 25.3's autopilot limit (it circles at (64,800, 134,400,
  -102,600) from race tick 16,000 to 66,600 after its line changed at 6,600; the 5 computers finish first; before
  this round's changes it passed there: P5 17,814).
- Tricky's 11 worlds byte-identical; OG and Tricky selftests pass; validate clean; elf_check byte-identical; fmt,
  override, trap, ODR clean; pun_check 91 283 55 0 1; the Linux and win32 hosts link.

### 27.6 Not done this round

Elysium's glass dividers (contact below 2 km/h, the break sound), Merquery's autopilot jumps, Snow Dream's chair lifts
and the ambient SoundBoxes (26.8) are still open (notes/TODO.md (private notes)).

## 28. Round TF2: the autopilot's jumps, Elysium's glass, Snow Dream's chairs, Mesa's pipes (2026-12-12)

*Fork tf2 (pc/tracks/aipath.cpp, pc/net/netglue.cpp, tools/tracks); OG importer 20, compiler 55, IR 1.45 (IR.md 52,
COMPILER.md 50). Runs: Linux -O2, lockstep, the Quick Play race descriptor, the autopilot on rider 0.*

### 28.1 The autopilot jumps at the AI path's jump zones [verified: source; runs]

- **Cause.** The input bot (pc/net's PcNetGlueBot: the development autopilot and the server's bot for an absent
  human, the hub's AUTO rider) pressed Cross only after two seconds slow on the ground, so it rode off every lip
  without an ollie. On Merquery it fell short of the sewer gap and circled below it (25.3: P6, +941 s).
- **Fix (pc/tracks/aipath.cpp `PcTracksBotJump`, 3 lines in netglue.cpp).** On an imported track the bot holds
  Cross on the ground while a PE_Jump of the rider's AI path lies in PrevPathParam .. PathParam + 50 cm, the window
  of SSX 3's own computers (cComputer::getPrewindCmd; jumpSetupCruise presses at the zone's start). The release, the
  ollie, comes at the zone's end, the lip. The zones are the source game's AI path jumps (SSX 2000's AI event 14, 14.2;
  Tricky's 100). It never holds over the bot's unstick jump: a first version did, and Snow Dream's rider stayed
  crouched in a zone from race tick 8,000 to 22,000.
- **State.** None of its own: it reads the rider's path state after the previous tick, like the rest of the bot.
  The log line `bot: rider k holds the jump for a zone ...` (SSX3_TRACK_RACE_STATS=1) is output only.
- **Seen.** Merquery: rider 0 clears the sewer gap at race tick about 11,940 (z -93,991 over the gap, on the far
  deck at (54,708, -95,151)) and finishes P5 at 15,016; 22 zone holds. The other courses: 28.6.
- **The server's AUTO rider** runs the same function (pc/net/netgame.cpp Bot -> PcNetGlueBot), so the races of 28.6
  cover it; a loopback (server + client) was not run: this round allowed one game process at a time.

### 28.2 Elysium's glass dividers: a wall under the break speed [verified: ELF; runs]

- **The break sound** was already there: T7T's expire script plays sound 64 (26.2); the user's build ef7be3dc predates
  it. Base race: 11 breaks, 11 sounds; this round's: 12 and 12.
- **What OG does with a solid Cracked pane.** The rider-object test (0x10f4d8) takes the deepest contact of the
  solid query (0x21e828), runs the hit chain (0x122e10), then the solid response (0x10fe48) while the instance's
  +232 & 0x80 holds. The response's hard branch (the node's +84 vfunc 0x186cc8 returns node +20 != 0: type 14,
  Cracked) pushes the rider out by 1.1 x the depth and rebounds it by vn + max(grip x vn, 55.6) (gp 1.1, 55.555),
  as SSX 3's cRider::doObjectCollision does. The Cracked hit (0x12b788) only subtracts |Direct . N x vn| x 0.036 and
  its update (0x12b520) runs the break (slot 4) at the next update: every contact rebounds, the breaking one too.
- **Cause.** The import gave the panes a hit-only record (25.2: IR 1.9 `behaviour`, no wall), so a contact under the
  2 km/h strength cracked the pane and the rider crossed it.
- **Fix (importer 20, IR 1.45, compiler 55).** A solid Cracked pane's parts are walls with their bounce (1e30) and
  grip (0.5); the compiler gives them CONTACT_SURFACE | 1, and pc/tracks' Cracked still reads every hit. Elysium's 5
  pane records (40 panes); no other course has a solid Cracked object.
- **Proof** (a scratch-only warp, AI tick 700): rider 0 glancing into pane 5 of the first divider (15 m/s along it,
  0.6 m/s into it): a loss of 1.81 km/h, strength 2 -> 0.19, no break. Before, the rider crossed the plane (1,457 cm
  behind it by tick 850); now it rebounds, stays 31-116 cm in front, glances off pane 7 at tick 792 and rides on.
  Logs: play/review/tf2/bug2_glancing_base.log, bug2_glancing_new.log (the distance from the plane per line).
- As in OG, a breaking contact rebounds too: a rider through a pane loses some speed.

### 28.3 Snow Dream's chair lifts hang under the cable [verified: ELF; frames]

- **What OG does.** The SplinePath draw (0x1e7628) gives each copy the matrix S x A: A the copy's heading and pitch
  at its spline point (0x1e7370; the model's origin on the spline), S built at 0x1e7c18 with rows (1 0 0), (0 0 1),
  (0 -1 0), which turns the y-up model onto A's up. The chair (model 503: x +-158, y -476..2, z -39..116 cm) so hangs
  4.8 m under its grip.
- **Cause.** SSX 3's cMultiSplineModifier::updateNodes builds its matrix from (0, pitch, -atan2 of the direction) and
  HeadTweak, with no turn: the chairs lay on their side, 0.4-1.2 m above the cable.
- **Fix (importer 20).** A SplinePath owner (ogscripts.spline_owners: a SplinePath in its start effect) takes a copy of
  its model turned (x, y, z) -> (x, -z, y) (normals too: ogobjects.turn_y_up) and its matrix rows (r0, -r2, r1, r3)
  (turn_matrix), so the owner itself draws where it did and its baked colours are unchanged. Snow Dream: the 5 lift
  owners share model 503 (one turned copy). No other course has a SplinePath.
- **Frames** (the race at AI tick about 1,300, rider 0 under rail 34): play/review/tf2/bug3_snow_lift_*.png. Before,
  a chair at the frame's top edge on its side; now upright, the cable through its grip.

### 28.4 The ambient SoundBoxes: surveyed, not ported [verified: data; ELF]

- **The member** (.wds; parse 0x165568): +8..+16 the grid's origin, +28 / +32 its columns and rows, from +112 a
  12-byte cell per grid square (id, count, first), then the u32 box indices, then the 124-byte boxes (19.3: +0 the
  centre, +40 the radius, +48 the shape, +56 the sound id, +76 the linger frames, +92 the speed floor).
- **On the disc** (430 boxes; Warm Up none; shape 1, a sphere, but 1 of Megaplex's; every speed floor 0):

  | Course | Boxes | Sound id 3 (course bank) | Ids 132-138 (0x202518's table, bank slot 4) |
  |---|---|---|---|
  | Aloha | 77 | 39 | 38 (132: 3, 133: 15, 134: 14, 135: 3, 137: 1, 138: 2) |
  | Elysium | 45 | 44 | 1 (132) |
  | Megaplex | 49 | 38 | 11 (132: 8, 135: 3) |
  | Merquery | 57 | 37 | 20 (132: 9, 135: 9, 136: 2) |
  | Mesa | 54 | 26 | 28 (132: 3, 133: 12, 135: 13) |
  | Pipe | 23 | 23 | 0 |
  | Snow | 83 | 67 | 16 (132: 4, 133: 10, 134: 2) |
  | Untracked | 42 | 40 | 2 (132) |

- **What a port needs:** the importer reads the boxes into a new IR chunk (sounds), the compiler a member, and
  pc/tracks a presentation-only voice per box the camera enters: a loop from the course bank (id 3) or from the
  slot-4 bank (ids 132+: 0x2023f8 loads it, 0x1f4ae8 binds slot 4; the table at the audio object +0x8baf8 indexed by
  id - 132 is still to read), held +76 frames after the camera leaves, then a 0.5 s fade (0x1f5d08). Not this round.

### 28.5 Mesa's rolling pipes: a fast hit starts them, but they do not roll [verified: runs]

- **The spot.** The canyon run before the finish (27.4), about 83 % of the course: pipe `railPipesBottom_123`
  (instance 3231/0, handle 0xc9f00) at (15,114, 75,173, -80,618) cm, on the east line of the four pipe lines.
- **The hit** (a scratch-only warp at AI tick 700: rider 0 at 90 km/h square into it): its toggle (group 55) starts
  at AI tick 702 on the speed test (script 0x4300: MakeObject + AddRoller, a move node on the instance), the rider
  hits the pipe at 2,316 cm/s and wipes out, and the toggle's State 2 kills the pipe 2 s later (AI tick 822). Log:
  play/review/tf2/bug5_mesa_pipe.log; frames bug5_mesa_pipe_hit_f1060.png, bug5_mesa_pipe_after_f1110.png.
- **But the pipe never moves:** its transform stays at its origin, up (0 0 1), through the 2 s, though
  cRollerModifier::Collision should give it Direct x |v| / 2 plus 125 cm/s up (mass 200). The race's autopilot gives
  the same on pipe 775 (its toggle at AI tick 2,581). The base tree (27dfcc07) does the same: not this round's
  change. T7Q saw pipe 775 roll 16 m (24.1); the cause (the roller's update, its body's rest state, or the node's
  transform) is not found. Listed in notes/TODO.md (private notes).

### 28.6 Gates

- Races (Linux -O2, compiler 55, importer 20), rider 0 on the autopilot, against TF's (27.5): Aloha P1 9,931 (P2
  10,820), Elysium P2 20,504 (P1 19,698), Megaplex P6 17,242 (P4 16,397; the 3 lap markers counted), Merquery P1
  14,417 (P6 70,579), Mesa P1 12,539 (P1 12,294), Pipe P1 5,378 (P2 5,559), Snow P2 8,987 (P1 8,422), Untracked P1
  16,142 (P1 16,262), Warm Up P5 13,092 (the same); Tricky's Megaplex P2 16,068. Every race ends at the results; the
  computers finish their races as before. The changes are the bot's jumps (Elysium also its walls).
- Tricky's 11 worlds byte-identical (F / R / S mounts, file by file); OG selftest (2 new checks) and Tricky selftest
  pass; validate clean on the 9 courses (Elysium 1.45.0, the others 1.44.0); fmt, override and trap clean; ODR as the
  base build (0 new against odr_baseline.txt; the 2 debug-menu destructors against odr_baseline_o2.txt on both);
  pun_check 91 283 55 0 1.

### 28.7 Not done this round

- The ambient SoundBoxes (28.4); Mesa's pipes do not roll (28.5).
- The online AUTO rider was checked through the shared bot code, not in a loopback (28.1).

## 29. Round TS: start lanes and board effects, checked against SSX (2000) (2026-12-12)

- **Start lanes [verified: SLUS_200.95]:** the race start's loop (0x100914..0x1009a4) gives rider i the lane i (0x19c4d8
  on the path system 0x28acf8, `i` with no offset): SSX 3's rule, so SSX (2000)'s worlds take no rider rule and compile
  byte-identical through compiler 56 (9 tracks, file by file). Their closest start pairs (TRICKY.md 44.1's sweep): at
  least 132 cm apart for 2-6 riders, but Warm Up's lanes 1 and 2 are 19 cm apart (Warm Up is a free ride only).
- **Board effects:** Tricky's contact type 2 (a surface on a moving object, TRICKY.md 44.2) is not looked for in
  SSX 2000's contact (its record 0x21f528: type, normal, point, instance, surface, id). The surface table
  (ogsurfaces.py) maps its 10 / 11 / 12 / 13 / 14 to impassable (trails) / rock / wood / metal / glass (no trail);
  unchanged.

## 30. Round OM: Megaplex's billboards, buttons, start lights and crowds (2026-12-13)

The user's 0.7.2 play-test (fork issues #66-#70 and the SSX (2000) half of #58). OG importer 21, IR 1.48, compiler 59,
the behaviour member's version 24.

### 30.1 The flipping billboards stop between two images (fork issue #66) [verified: ELF; arithmetic]

Megaplex's `AdH*` billboards (27 drawn, carried by `AdHA`..`AdHE`, OG.md 21.4) flip with a UVScroll of mode 0: v
1/60 a frame for TimeOn 0.5 s, then still for TimeOff (0.3 / 1.3 / 0.7 / 1.1 / 0.6 s). OG's update (0x1288c0) and
SSX 3's (cUVScrollModifier::update) are the same: the timer adds gp-0x74A4 (1/60) and the phase ends at time >= TimeOn.
The PS2's FPU rounds toward zero, the PC's SSE to nearest: 1/60 summed in float32 reaches 0.5 one step later on the
PS2 (31 steps against 30), so the PS2 scrolls 30 frames (0.5: one image of the two-image texture) and the PC 29
(0.4833): each flip stops 1/60 short and the next ones drift. The importer (ogscripts.ps2_time) now writes the phases
of modes 0 and 2 (constant speed; mode 1 eases) as the PS2 counts them: when the two step counts differ, the midpoint
of the PC's sums before and at the PS2's count (0.25, 0.3, 0.5, 0.6, 0.7 differ; 1.0, 1.1, 1.3, 1.5, 2.0, 3.2 agree).
Only Megaplex's billboards change (Merqury's ping-pong billboard, 1.5 s, agrees). The same rounding may touch Tricky's
and SSX 3's own phase-timed UVScrolls (not looked at: other rounds' tracks).

### 30.2 TexFlip and the flipbooks (fork issue #70, the flipping crowds and signs) [verified: ELF; import]

The .wdx's 20-byte table (wdx.py's "effect slots") is OG's flipbook table: 0x223350 returns world+28 + index x 20;
u16 the count, u16 0, u16 textures[8]; a material's u16 (+6) names it, 0xFFFF none. ogobjects writes each as the IR
material's `flip` (IR 1.7), frame 0 first. OG's TexFlip (node 11, 0x129690: +8 the start frame, below 0 a random one,
ceil(rand x 7); +16 frames a second; +20 the duration, 0 for ever; the update 0x129888 steps forward and wraps to 0)
is rewritten as Tricky's TexFlip record (ogscripts._texflip) and emitted by Tricky's translate as MakeObject (or
MakeDebounce for a duration) + AddTexFlip (kTexFlip_Sequence, a negative StartId a random start). Start -2 (a random
frame at each step, +0x48; one on the disc) is left out. Megaplex's 29 TexFlip chains (the crowds `eventTcrowdEnd*`,
`crowdendflip`, the signs `signMPflippers`, `signCaution`, `signHazard`, the pinball bumpers) now run.

### 30.3 Buttons, ramps, pillars and flippers (fork issue #69) [verified: data; runs]

A button is a hit-only trigger (flags 0x20, box collision; not an IR instance) whose hit chain is a Debounce on
itself, then applies: `dynrooframpNNtrig` -> the ramp's AnimDelta signal 2 (20 frames) and the button's AnimObject;
`DynamicPillarTrigger*` -> the pillars' AnimDelta signal 2 (30); `flippertrig*` -> the flipper's AnimObject;
`spinnertrig*`, `pinballramptrig`, `ConveyorBoostTrigger*`, `fantrigger`. Their sounds already played (the box hits,
OG.md 19). ogbehaviours makes each a toggle with no actions (IR 1.48) whose start script is the applied effects'
records before their first wait (ogscripts.build's item_calls; a signal goes to the node its target's start chain
made, start_nodes), and `rearm`, the Debounce's seconds: pc/tracks starts the group again on a hit once that many AI
ticks (DelayTicks) have passed since its last start (a Debounce of -1 never ends: once). The groups' last starts are
DelayTick entries of the track's simulation page (rollback state). Megaplex: 27 buttons (22 rearmed). Not run: the
applied Counters (`ConveyorSides`, `roofstrutpoly`), the Boosts started on another object (5), the UVScrolls with a
duration and the UVScroll signals 3 / 4 (the conveyors' belts), the pads' own signal 3 to their AnimCombo
(`movingbarrierpad`, 13) and the flippers' own hit AnimObject (2).

### 30.4 The start lights (fork issue #58, SSX (2000)'s half) [verified: ELF; runs]

World effect 0 (0x2229e8(world, 0) -> 0x122ca8, called at 0x1022b4 by a race-state method, 0x102280; when in the
countdown it runs exactly was not traced: its records are the lights' sequence). On Megaplex it applies a
TexFlip held on frame 0 (fps 0, 7 s) to `startlightshang_00` (model 12, material 104, flipbook 0: 5 frames), then
after 1 s and every 0.5 s TexFlip signal 2 (the frame) 1, 2, 3, 4. Aloha, Elysium, Mesa and Snow Dream hold the same
pattern; Merqury's effect 0 applies to other objects (left out; wrong: its four lights, 31.5). ogscripts.countdown
emits the lights' start script (focus: MakeObject + AddTexFlip at the start frame, Speed 0) and the IR 1.48 behaviour
`countdown`: one unbound script
per signal (Signal 301, kTexFlipSignal_SetTexture), placed on SSX 3's countdown, 3 / 2 / 1 and the gate (ticks left
180 / 120 / 60 / 0, cCountdownHandler): our countdown is 3 s of whole seconds, OG's lights step at 1, 1.5, 2 and 2.5 s.
pc/tracks (race.cpp Countdown) runs the current step's script on every countdown tick (idempotent: re-simulated ticks
and late joins show the same frame) and the gate's on the race's first tick. OG's TexFlip ends after 7 s (the lights go
back to frame 0, 4.5 s after the green); SSX 3's TexFlip has no duration: ours stay on the last frame.

### 30.5 The "X laps to go" text (fork issue #67) [verified: runs; not reproduced]

Megaplex's lap gate has 4 passes, its marker 20847 cm before the line; the start lies in the lap's tail, so Tricky's
counter starts at 3 and the first pass of the marker posts "2 LAPS TO GO" (race.cpp LapCallout). In an offline race
on the Linux host (round OM's build, lockstep, the autopilot) the text is posted and drawn: rider 0 passes the marker
near AI tick 6450 and frame 6700 shows "2 LAPS TO GO" under the timer. The user's case (0.7.2, Windows) was not
reproduced; in the loopback race (track_check) the client logs the same callout for its rider. Nothing changed.

### 30.6 Not ported: the CrowdBox stands and the octocar (fork issues #70, #68) [verified: ELF]

- **CrowdBox** (node 17; ctor 0x12b858, vtable 0x2A9260, update 0x12baf0 every 5th frame, draw 0x12c5a0): a placer
  (`CrowdPlacerHigh`, its own model the stand) holds up to 4 Script records per level (Script record +12: level 2 /
  1 / 0 -> lists +0x2F0 / +0x300 / +0x310; +16 the cumulative pick weight of 1000; then 9 (cell, index) pairs: the
  base and 8 frames from the library cell 27: `CrowdHighSeqA..E`, `CrowdMidSeqA..D`, `CrowdLowSeqA..D` 1-8). It
  draws rows of 1 / 2 / 4 entries by distance (LOD = distance x 0.00128, at most 5; 0x12c0b0), each entry the current
  frame instance's model at its place with the placer's matrix and two materials' textures picked from their
  flipbooks (rand & 7); each entry steps frames 1..8 and picks a new sequence at 0. Megaplex 34 placers (408 Script
  records), Aloha 61, Elysium 99, Merqury 120, Mesa 82, Snow Dream 122. A port needs a presentation path (pc/tracks
  drawing library models at placer slots, its own random numbers): not done.
- **The octocar** (`octocar_00`, cell 38 index 34, model 217, drawn only): its slot-0 effect 57 is an AnimTexFlip
  (node 259: an AnimObject cycle plus a TexFlip from a random frame at 9 fps) and a SplinePath (record 1 kind 1:
  spline 0, sequence 3, orientation 1, 1 copy, 5 m/s). Sequence 3 (0x1e7130, 0x1e7538): while short of the spline's
  end, the speed becomes (the leader's position + 6000 cm - the car's, along the spline's tangent at the car) / 10
  cm a frame, the leader the rider with the least distance left; at the end it stops. Riders start at the bottom and
  the tube lifts them, so the car runs 60 m ahead of the leader down the edge in the first lap. Needs node 259 and a
  leader-following spline speed (pc/tracks): not done.

### 30.7 Gates

- The 9 courses import, validate and compile (F / R / S as offered); IR 1.48 on Aloha, Elysium, Megaplex, Mesa and
  Snow Dream, 1.44 on the others (unchanged schema).
- Megaplex's race on the Linux host (lockstep, autopilot): the countdown's 4 steps run (180, 120, 60, the gate),
  riders start the buttons' groups again after their rearm (85 starts over a lap), "2 LAPS TO GO" drawn at the first
  marker; frame 560 shows the lights green after the gate (round OM's shots).
- The sync test (rollback every 8 ticks, every 2nd mispredicted): Megaplex 7000 race ticks (28 button starts, the
  countdown) and Aloha 4000 (6), 0 failures. track_check's loopback race: Megaplex to the results, 820 hashes, 0
  bad; Aloha to the results, 415 hashes, 0 bad (RESULT: PASS both).
- The classic race identical at -O0 and -O2 (3000 ticks); net_selftest passed; fmt 0 SHORT; pun 91 283 55 0 1;
  override_check 0 findings; traps 0; ODR within its baseline (4); elf_check: the hybrid build byte-identical; the
  win32 and Linux builds link.

## 31. Round OM2: the billboards' proof, the crowds, the own-hit animations, the lights off (2026-12-14)

Round OM2 continues round OM (section 30): proof by eye of 30.1, the timed UVScrolls of Tricky and SSX 3, the crowds,
the octocar, the remaining dynamic objects of Megaplex and the start lights. OG importer 23, IR 1.50 (IR.md 57),
compiler 61 with the behaviour member's version 26 (COMPILER.md 56). Shots are scratch (never in git).

### 31.1 The billboards stop on whole images (fork issue #66) [verified: runs; arithmetic]

- **Proof.** Megaplex's start pair (`AdHA_024` above, `AdHE_023` below), a fixed scratch camera, a race on the Linux
  host: with 30.1's PS2 frame count every stop shows one whole image; with it turned off (a scratch importer) each stop
  is one step short and the next image's edge shows. A whole cycle takes 50 (upper) and 68 (lower) frames, 2 more
  than without the frame count (one more step on and off). Seen too: with no rider near, SSX 3's focus scripts drop
  the billboards' nodes and they rest on their base image (SSX 3's rule for its world objects; OG runs them always).
- **Tricky.** Its importer passes UVScroll's TimeOn / TimeOff unchanged. The one-way scrolls (TimeOn 1, TimeOff 0)
  agree with the PS2. One ping-pong slat per course on 8 courses (mode 2, TimeOn 0.5, TimeOff 1.5, u -1/240 a frame)
  takes 29 steps a swing on the PC, 30 on the PS2: each swing ends 1/240 short (about a texel), both ways alike, so
  nothing drifts. Proposed, not done (round TK owns the file): pass modes 0 and 2's TimeOn / TimeOff through
  ogscripts.ps2_time, as the OG importer does.
- **SSX 3.** Its world scripts call AddUVScroll 1,196 times, 40 with times: 25 one-way (TimeOn 1 or 0.5, TimeOff 0:
  the phase only resets the timer) and 15 ping-pongs (Type 2, TimeOn 0.5, TimeOff 1.5, u 1/480; in ASS1, BHP1, CBA2,
  CHP2, CRA3, DSS2, EBA3, ESS3) that take 29 steps a swing on the PC, 30 on the PS2: symmetric, no drift, 1/480 of
  the texture. No fix proposed: the difference is not visible, and a fix would change cUVScrollModifier, game memory
  the classic race and the state hashes read.

### 31.2 The crowds (fork issue #70) [verified: runs]

- **Checked by eye** (scratch cameras, 6-frame steps): Merqury's `eventTcrowdA` stands and Elysium's
  `scafcrowddouble` change frame every 8-10 frames; Megaplex's caution signs blink and their chevrons step. The
  TexFlip-animated objects: Aloha `crowdpod` 15 and its signs, Elysium `scafcrowddouble` 112, Megaplex
  `pinballbumper` 8, `signCaution` 7, `signMPflippers` 4, `eventTcrowdEnd` 4, Merqury `eventTcrowdA` 36, Mesa
  `eventTcrowdC` 49, Pipe Dream `signJump` 13, Snow Dream `eventDcrowdA` 62; Untracked and Warm Up none.
- **The CrowdBox stands: not done.** A placer's slot-0 effect is the CrowdBox node and 12 Script records (30.6). The
  frame models are the library cell 27's instances, placed together at one point off the course; nothing collides,
  so the stands are presentation: a path outside the simulation. The plan: the importer writes the library models and
  per placer its entries (level, weight, the base and 8 frame models); the compiler a member of its own; pc/tracks
  draws each entry's current frame model at the placer's matrix from the renderer's model pass (as
  PcTracksCrowdMaterial does for the TexFlip crowds), on its own random numbers, every 5th frame as 0x12baf0.
- **The draw, read so far** (0x12c5a0): a view test of the placer's box (+208 / +220, 0x1be110); every 16th frame
  the LOD from the camera distance (x gp-29792, at most 5), the rows rebuilt on a change (0x12c0b0); then 3 row
  records (+272, 160 bytes each, +6 the entry count) drawn by their kind (+0): 1 -> 0x12c788, 2 -> 0x12c968, else
  0x12cbc8. Those three hold the entries' matrices (the placer's +80 and each entry's place): not read yet, and a
  port needs them first.

### 31.3 The octocar (fork issue #68): presentation only [verified: ELF, data]

`octocar_00` (cell 38 index 34: three IR instances of models 217-219) is drawn only: no collision, nothing a rider
touches. Its SplinePath (sequence 3, 30.6) reads the riders' progress and moves the car only. So it stays out of the
simulation: no game memory, no state hash, no rollback state. Not done; the plan: the importer writes spline 0 and
the car's record; pc/tracks keeps the car's place on the spline in host memory (OG's rule: the speed is (the leader's
place + 6000 cm - the car's, along the tangent) / 10 cm a frame, the leader the rider with the least distance left;
stop at the end) and swaps the instances' matrices only while the frame is drawn, restoring them after, as the tube
camera's render does; the AnimTexFlip (node 259) as the TexFlip crowds' material path. A re-simulated tick does not
move it twice: it steps on drawn frames. **A catch [I]:** the world draws an instance only when its section is in
view (the BSP pass, cWorldView), so a matrix swapped for the draw shows the car only while its home section (cell
38's) is drawn, not along the whole spline: the path needs a draw of its own inside the view pass (as a node's
render, cMeshAnimNode::render's RenderModel), checked on the host first.

### 31.4 The own-hit animations; the conveyors (fork issue #69) [verified: ELF, data, runs]

- **The barrier pads.** Megaplex's 13 `movingbarrierpad` (Aloha's 4 and Elysium's 1 `DyBarrierTop01` alike): the
  start chain makes an AnimCombo (part 1 frames 1-120 at rate 1, part 2 121-195 at 1.2); the hit chain is signal 3
  to itself and sound 57. OG's AnimCombo signal (0x19eb80): signal 3, unless part 2 runs (+24), copies the parts'
  current matrices into its buffer and starts part 2 at from2 (+12 = +16); other signals go to AnimObject's
  (0x19e0c8). SSX 3's cAnimComboNode::signal does the same for kAnimComboSignal_Start2 (130). Now a collide script:
  `Signal` 130 to itself.
- **The flippers.** `PinBallFlipperLeft_00` / `Right_00` (and Aloha's 5 tiki pointers, Merqury's `signturn`, 3
  `signstreetA` and 3 `Gargoyle`): the hit chain is one AnimObject on itself and a sound. Now a collide script: the
  AnimObject translated as a start chain's (`MakeAnimObject` on itself; the flippers FromTime 1, Speed 30).
- **How.** ogbehaviours.hit_anims takes a solid instance whose hit chain is, sounds aside, that one record; its
  collide record gets `report` (IR 1.30), so a rider's contact runs the script (SSX 3's collide event, inside the
  rider's tick, OG's every contact as 0x122e10 runs the chain at each hit). Game memory only: rollback re-simulates
  it. No new IR field.
- **Checked.** A Megaplex race on the Linux host with a scratch hit log: riders touch 2 pads and both flippers by race
  tick 5100 (the first pad before its node exists: nothing to signal, as in OG). Scratch shots, the same race before
  and after: the touched pad tips into its second part (frames 121-195) where before it slides on; the right flipper
  swings on the rider's contact, where before only its button's flip (round OM) moves it, later.
- **The conveyors: not done (decoded).** `ConveyorBoostTriggerA1`-`A3` (Debounce -1: once) each apply a Counter (3
  of 5?) and a signal to `ConveyorSides_05` and press their button (AnimDelta, signal 2, sound 51); when the counter
  is full, `ConveyorSides_05`'s slot 4 starts a Boost on `ConveyorBoostA_00`, lifts `dynrampconveyor_00`
  (AnimObject, sound 96) and scrolls the belt `ConveyorYMainB_02` for 3 s; its slot 3 sends the buttons signal 2
  back and stops. `B1` / `B2` the same with a Counter of 2 on `ConveyorSides_04`. `C1` / `D1` (Debounce 3) start
  their Boost, button, ramp and belt directly. `ConveyorYMainA_00`'s slot 3 signals `ConveyorGMainA_00`'s belt (3,
  then 4) and sprays the fans. Needs OG's Counter (node 6: slot 4 full, slot 3 reset), a Boost started on another
  object by a hit (5 listed as not run on Megaplex) and the belt UVScroll's signals 3 / 4, all simulation (a
  rider rides the boosts): pc/tracks state in the rollback snapshot. A round of its own.

### 31.5 The start lights off 4.5 s after the go; Merqury's lights (fork issue #58) [verified: ELF, data, runs]

- **What OG does.** TexFlip (node 11; ctor 0x129690): +52, the duration, counts down by 1/60 in update 0x129888; at 0
  the node deletes itself (vtable +176 / +180, 0x122278) and its destructor (vtable word 7, 0x129ac8, then 0x129548)
  puts back the material's own texture. Megaplex's lights material 104 has texture 114, the flipbook's frame 0: all
  lights off. Effect 0's TexFlip lasts 7 s and its last signal comes at 2.5 s: off 4.5 s after the green.
- **Merqury.** Its effect 0 applies the same TexFlip to four lights (`startlightshang_1000`-`4000`, cells 43 and 44)
  and every step signals all four. ogscripts.countdown now takes several lights.
- **Now.** The countdown gets a step after the gate: `left` -(7 - 2.5) x 60 = -270, Signal 301 frame 0 to every
  light (IR 1.50, behaviour version 26). race.cpp Countdown, once the race runs (AIS_Race), takes the step of the
  least `left` whose ticks (EventTimerTick) have passed and runs it on every tick: re-simulated ticks and late joins
  show the same frame.
- **Checked.** Megaplex logs `countdown -270` at race tick 270 on the light; Merqury its steps 180, 120, 60, 0 and
  -270. Shots: before, Megaplex's lights stay green until the rider leaves and Merqury's never light; after, red,
  green, then off 270 ticks after the go.

### 31.6 Gates

- The 9 courses import, validate and compile (F / R / S as offered): IR 1.50 on Aloha, Elysium, Megaplex, Merqury,
  Mesa and Snow Dream, 1.44 on Pipe Dream, Untracked and Warm Up.
- The sync test (rollback every 8 ticks, every 2nd mispredicted): Megaplex 7000 race ticks, Aloha and Merqury 4000,
  0 failures. track_check's loopback race to the results: Megaplex 752 hashes, Aloha 430, Merqury 912, 0 bad (PASS).
  The delivered build logs no object contacts, so these runs do not count the pads' and flippers' hits.
- The classic race identical at -O0 and -O2 (3000 ticks); net_selftest passed; fmt 0 SHORT; pun 91 283 55 0 1;
  override_check 0 findings; traps 0 at -O0 and -O2; ODR within its baselines; elf_check: the hybrid build
  byte-identical; the win32 and Linux builds link.

## 32. Round OM3: the CrowdBox stands (2026-12-14)

The crowd stands of fork issue #70 (OG.md 30.6, 31.2), read to the end in SLUS_200.95 and ported as a presentation
path; the octocar (#68) and the conveyors (#69) stay decoded (31.3, 31.4; 32.3). OG importer 24, IR 1.52 (IR.md 59),
compiler 63 (COMPILER.md 58).

### 32.1 What OG does [verified: ELF]

- **The placer** (`CrowdPlacerHigh*`; 34 on Megaplex, 61 Aloha, 99 Elysium, 120 Merqury, 82 Mesa, 122 Snow Dream):
  its start chain makes the CrowdBox node (852 bytes, ctor 0x12b858: the f32 +8 x 100 the row step, +76) and clears
  the instance's shown bit (live word & ~2 | 4, as DeadNode 0x1226c0 does): **the placer's own model is never
  drawn**. Its 12 Script records go to the node's method 0x12bc60 (vtable +212): level 2 to list 0 (+752, count +52),
  level 1 to list 1 (+768, +56), any other level to list 2 (+784, +60), 4 a list at most. A record: +12 the level, +16
  the cumulative pick weight (250 / 500 / 750 / 1000), +20 nine (cell, index) pairs: the base pose (`...SeqA1`) and
  8 frames of one sequence (`CrowdHighSeqB1..8`: cell 27 on Megaplex, one-person `High`, two-person `Mid`,
  four-person `Low` models, each mesh pair a person with its own flipbook materials). Then a signal 1 (0x12c580 ->
  0x12bce8) sets the stands up.
- **Set-up** (0x12bce8): the draw matrix (+80) is the placer's matrix with row 0's z = 0, row 1 = (0, 0, 1) and row
  2's x and y negated; the column step (+816) is row 0 x 200 cm, the row step (+832) row 2 x -(+76), the base (+800)
  the placer's place; the lights (+144) the placer's light directions with lights 0 and 2 reversed (the columns'
  signs, 0x12be98), its colours (+208). The rows are built at level 0; each row's 4 slots pick a record (0x12c008: the
  first whose weight >= a draw in 0..1000), a frame (a draw modulo the row's list count) and two flipbook picks
  (& 7); one step; +64 = 1.
- **Rows** (0x12c0b0, 3 records of 160 bytes at +272): the lists (a, b, c) = (0, 1, 2), an empty one replaced by the
  next (jump table 0x2a8f30): level 0 rows (b, a, a), 1 (b, b, a), 2 (c, b, a), 3 (c, b, b), 4 (c, c, b), 5 (c, c, c).
  List 0 (0x12c290): 4 entries at -1.5 .. 1.5 columns; list 1 (0x12c390): slots 0 and 2 at -1 and 1; list 2
  (0x12c4a8): slot 0 at 0; row r lies r row steps from the base. The entries keep their state (list 1 and 2 take the
  record modulo their count).
- **Step** (0x12bb88, from the update 0x12baf0 on every 5th frame of the frame counter): each entry of a row (slot
  stride 1, 2 or 4) at frame 0 picks a record and sets frame 1; then frame + 1, 0 at 9: frames 2..8 show, then the
  base pose, 40 frames a cycle.
- **Draw** (0x12c5a0, per view): the placer's box against the view (0x1be110); in view, every 16th drawn frame the
  level of detail = trunc(camera distance x 0.00128) (gp-29792), at most 5 (0-780 cm level 0, ..., past 39 m level
  5), the rows rebuilt when it changes; each active row by its kind (0x12c788 one-person x 4, 0x12c968 two-person x 2,
  0x12cbc8 four-person x 1): the frame's instance (0x2237f8), its model drawn at the draw matrix with the entry's
  place (0x1be6d8), mesh 2k / 2k + 1's materials first set to their flipbook's frames at slot (entry + k)'s two picks.
- **Light** [I]: an entry is lit by the placer's set with lights 0 and 2 reversed: on Megaplex the ambient (42, 46,
  51) and light 1 (38.4, from above) on faces that look up or out; the reversed light 2 (198-213) lights faces that
  look down. The library instances' own sets (baked per vertex by the importer) hold the same ambient and a 38.4
  light from above and in front: the port draws the entries with those (no per-placer relight).

### 32.2 The port

- **Importer** (ogcrowds.py): the placers (slot-0 chain with node 17) are left out of the instances (their CrowdBox
  hides them; listed with the dropped instances), their chains are no longer counted as unsupported scripts or
  particle records, and `crowdboxes.json` (IR 1.52) carries each placer's matrix, box, row step and records with their
  frames' instance ids. The library instances stay drawn where OG draws them (off the course).
- **Compiler**: the `.ogc` member (COMPILER.md 58).
- **pc/tracks/ogcrowds.cpp**: the set-up, rows, step and draw above, in host memory, on its own generator (xorshift,
  a fixed seed), the step on presented ticks (every 5th) outside a rollback's re-simulation; the draw from the new
  hook track_models_render (cGame::render after cGame::renderModels, per view): each entry a copy of its frame's
  library instance record at the entry's matrix and box (its box carried from the library's frame), with its own
  material block whose flipbook materials take the picks (SSX 3's own rule: m_sTexture = the flip table's entry,
  cTexFlipModifier::setupMaterialRecords), drawn by RenderModel with cGame::renderModels' state (0x800, the box
  clipped). Nothing the simulation reads: no game memory, no state hash, no rollback state.
- **Content hash**: the online hash (the whole BIGs) changes with the new member; the sim id changes too (the
  placers left out of the instances, the manifest's unsupported list).

### 32.3 The octocar (#68) and the conveyors (#69): not done this round

- **The catch of 31.3, checked [verified: source]:** cGame::renderModels draws only what the world's frustum query
  (FrustumIntersector, the nash cells of each instance's place at load) found inside or crossing, so an instance
  whose matrix moves for the draw shows only while its home cell is in view. Hook track_models_render (this round)
  draws after that pass, per view, from its own list: RenderModel with the copy's own box tested against the view
  (no 0x400), never the query's lists, so a copy shows wherever it is drawn, as the stands' entries (copies of the
  library cell's instances, 175 m off the course) do. The octocar can take the same path: its instances left out of
  the world's draw (as the placers), a copy drawn at its spline place, its matrix built as the chair lifts'
  (ogscripts spline_owners: S x A, orientation 1 = heading only).
- **What it still needs:** spline 0's points in a member (the IR's rail 0), the leader (least distance left) and
  its place each presented tick, node 259's AnimObject cycle (model 217's keys: the draw's animation matrices) and
  its TexFlip at 9 fps from a random frame. Not started: round OM3 ended with the stands.
- **The conveyors (#69)**: simulation (their Counters, Boosts on other objects, belt signals: 31.4); not started.

### 32.4 Gates

- The 9 courses import, validate (clean) and compile; IR 1.52 with the stands on Aloha (61 placers, 732 records),
  Elysium (99, 1188), Megaplex (34, 408), Merqury (120, 1440), Mesa (82, 984) and Snow Dream (122, 1464); 1.44 on
  Pipe Dream, Untracked and Warm Up (no stands, unchanged).
- Megaplex's race on the Linux host, a fixed camera at six distances from placer `CrowdPlacerHigh_0126` (round OM2's
  scratch camera, never delivered): before, empty stands under the placer's own model (a white marker panel with
  arrows, which OG hides); after, rows of people, the rows' kinds changing with the level of detail as the camera
  backs off (6 to 50 m), the sequences stepping (40-frame cycles: arms up and down). The log:
  34 placers set up, about 5,400 entries drawn per 300 ticks from the race camera.
- The sync test (rollback every 8 ticks, every 2nd mispredicted): Megaplex 7000 race ticks, Aloha and Merqury 4000,
  0 failures. track_check's loopback race (-O2): Megaplex 752 hashes, Aloha 430, Merqury 912, 0 bad each. The
  online content hash changes with the new member (Megaplex's 5 files: 7af3ba39), as does the sim id (the placers
  left out of the instances, the manifest's unsupported list).
- fmt, override (197 hooks, 0 findings), trap 0, ODR within the baseline (-O0 4 of 4, -O2 5 of 9), pun_check 91 283
  55 0 1; Linux -O0 / -O2 and win32 link; elf_check byte-identical. The classic race identical at -O0 and -O2
  (3000 ticks); net_selftest passed. Again on fork main with round TK's patch (IR 1.52, compiler 63): the
  9 courses, fmt, override, pun, trap, the Linux link, Megaplex's sync test (4000 ticks) and track_check (752
  hashes, 0 bad), elf_check.

## 33. Round OM4: the octocar follows the leader (2026-12-14)

Megaplex's crowd ferris wheel (`octocar_00`, fork issue #68; OG.md 30.6, 31.3, 32.3) read to the end in SLUS_200.95
and ported as a presentation path beside round OM3's stands. OG importer 25, IR 1.53 (IR.md 60), compiler 64
(COMPILER.md 59).

### 33.1 What OG does [verified: ELF]

- **The owner**: `octocar_00` (cell 38, instance 34; model 217 and its split parts 218, 219 in the IR), flags 0x1,
  method 0: not solid (no live bit 0x80), so no collision. Its slot-0 chain (effect 57): an AnimTexFlip (node 259)
  and a SplinePath (record 1, node kind 1) on spline 0, sequence 3, orientation 1, 1 copy, 5 m/s, heading 0. It is
  the only sequence-3 SplinePath on the 9 courses.
- **SplinePath** (ctor 0x1e6b68): +12 the sequence (0 end, 1 wrap, 2 bounce, 3 the leader's), +16 the orientation, +20
  the copies, the speed m/s x 100 / 60 (cm a frame, +76), +28 the heading (rad). Its update (0x1e7130, each frame): the
  distance (+80) goes up by the speed; at or past the length (+120) sequence 3 sets the speed to 0 (0x1e71f4); only a
  solid owner computes its copies' places there.
- **The draw** (0x1e7628, per view): for an owner that is not solid, while the spline's box is in view (0x218ad0),
  the copies' places and tangents (0x1e72d0) and, for sequence 3, the speed (0x1e7538). So the car moves on the
  speed last taken while its spline was in view.
- **The speed** (0x1e7538): the leader is the rider with the least distance left (+156; the first of equals) in the
  game's rider list; speed = (the leader's position . T + 6000 cm (gp-22424) - the car's . T) / 10, T the unit
  tangent at the car (0x218a00 -> 0x218710: the cubic's derivative scaled by 1 / its length, vrsqrt). The car closes
  a tenth of the gap a frame toward 60 m ahead of the leader along the spline's tangent; behind, it backs up.
- **The spline** (0x218a00): a distance past the length wraps (t -= length while t >= length); below 0 the first
  segment's cubic goes on (no wrap). With the speed 0 at the end only until the next draw retakes it, the car runs
  on past the end and is drawn wrapped from the start (spline 0: 1,951.5 m, the race 4.5 km).
- **The copy's matrix** (0x1e7370, 0x1e7628): yaw = +28 + pi / 2 - atan2(T.y, T.x); orientation 1 and 3 take no
  pitch; drawn with S x A, S turning the model's y up (rows (1 0 0), (0 0 1), (0 -1 0)).
- **AnimTexFlip** (node 259, ctor 0x19ee90): an AnimObject (type 1 cycle, from -1, to -1, rate 1) and a TexFlip
  (start -1: a random frame 1-7; 9 frames a second). Model 217's keys: 7.733 s, every mesh animated.

### 33.2 The port

- **Importer** (ogcrowds.py `cars`): the owner's instances (217-219) hidden (IF_HIDDEN: the world never draws them);
  `crowdboxes.json` (IR 1.53) gets `cars`: the owner's id, its rail (spline 0 is IR rail 0), the orientation,
  copies, speed, heading, the lead (6000 cm) and gain (0.1), the AnimObject and the TexFlip. Its chain is no longer
  counted unsupported (ogscripts: the AnimTexFlip beside a sequence-3 SplinePath).
- **Compiler**: the `.ogc` member's version 2 (COMPILER.md 59).
- **pc/tracks/ogcrowds.cpp**: the car in host memory. Its distance, animation time and flip frame step on presented
  ticks (hook tick_end, not in a rollback's re-simulation; a smaller AI tick, the race's restart, starts it again from
  the record's speed). The draw (hook track_models_render, per view) is OG's: while the spline (cSpline isVisible) is in
  view, the place and unit tangent (cSpline getPos, below 0 the first segment's), the speed from the presented riders'
  mDistToFinish and mPosition (read only), then each part drawn as a copy of its instance at S x the chair lifts' matrix
  (cMultiSplineModifier's heading from the tangent, turned by 90 degrees + the record's heading about z first, the
  importer's rule for AddMultiSpline), its meshes' matrices from the model's animation (cMeshAnimFrame at the
  AnimObject's time: SSX 3's updateCycle, from the animation's start to the model's length at rate x 30 frames a second)
  and its flipbooks at the TexFlip's frame. No game memory written, no state hash, no rollback state.
- **Before the go** [I]: the car follows the riders from the world's start, as OG's does. In the port's race intro
  the riders' places are not yet at the start line for the first ticks (the log: the leader about 500 m away, down the
  course), so the car runs out along its spline (204 m at tick 596) and comes back near its home (62 m past the
  spline's start, where OG places it; 66 m at tick 896) before the go. OG's riders wait at the start; left as is.
- **Content hash and sim id**: the `.ogc` member changes Megaplex's online content hash; the octocar's instances,
  hidden, change its sim id (they are not solid: no collision either way).

### 33.3 Gates

- The 9 courses import, validate (clean) and compile; IR 1.53 on Megaplex (its crowdboxes: 34 placers, 408 records,
  1 car; its octocar chain no longer in the unsupported list), 1.52 on the 5 other courses with stands, 1.44 on
  Pipe Dream, Untracked and Warm Up (unchanged).
- Megaplex's race on the Linux host (scratch cameras, never delivered): a fixed camera on the octocar's home, before
  (the wheel parked there all race, its arms still) and after (it comes in, then leaves along its rail ahead of the
  leader); a camera beside the car over 90 s of race (its arms turning, the rail under it, the course below); the
  log every 300 ticks: its distance, speed (-7 to 69 cm a frame) and the leader's index changing (2, 3, 1) as it
  follows. Past the spline's end (tick 5996) it runs on wrapped from the start, as OG's.
- The sync test (Megaplex, 4000 ticks: 0 failures over 4171 rollbacks); track_check's loopback race (-O2): Megaplex
  752 hashes, Aloha 430, Merqury 912, 0 bad each (the car loaded on the client and the server). The classic race
  identical at -O0 and -O2 (3000 ticks); net_selftest passed.
- fmt, override (197 hooks, 0 findings), trap 0, ODR within the baseline (-O0 4 of 4, -O2 5 of 9), pun_check 91 283
  55 0 1; Linux -O0 / -O2 and win32 link; elf_check byte-identical.

### 33.4 The conveyors (#69): read further, not ported [verified: ELF, data]

Round OM4 ended with the octocar; the conveyors (31.4) were read to the end of their nodes for the round that ports
them. What they need, all simulation (a rider rides the boosts): state in the sim page, rollback, state hashes.

- **Node record** (0x1234c8): if the owner has a node: a State (kind 5) is skipped; a node whose vtable +96/+100
  returns nonzero is retriggered (+112/+116) by a record of its own kind, else replaced; the base answer (0x122ca0,
  0) keeps a node of the same kind and replaces one of another kind. Record 9's startstop(0) is the node's die
  without slot 3 (vtable +176, arg 0).
- **Counter** (node 6, ctor 0x122790; vtable 0x2a8ac8): +52 the count (record +8), +54 a bitmask (0), +56 the life
  in ticks (record +12 s x 60). Signal (0x1229d8): the bit is the arg 1.0 -> 1, 2.0 -> 2, 3.0 -> 4, 4.0 -> 8, else
  0; signal 1 counts once per bit (mask), signal 2 only in order (arg 1, or the previous bit set), signal 3 always;
  other signals to the base (0x122340: 7 / 8 the owner's flag 0x800). A count goes down by 1. Update (0x122860):
  at 0 the owner's slot 4 runs (0x222970 -> 0x124338), then die(0); else the life counts down, at 0 die(1): slot 3
  if the owner has one (its startstop(0) deletes the node), else the owner's live flags cleared and the node deleted.
- **Boost** (node 7, ctor 0x127240): +96 the mode, +88 the life (s x 60), +92 the timer (the life in mode 1, else 0).
  Update (0x127440): mode 1 pushes riders in contact (0x1223c8) and lives while the timer >= 1 or a rider touches it
  this frame, else die(1); mode 0 pushes unless paused (timer > 0). Same-kind records keep the running Boost.
- **AnimDelta** (node 257, 0x19e5e0): +104 the frames left; the animation steps (0x19d348) only while > 0, minus
  |rate| a frame; signal 2 adds the arg's frames (0x19e770). The buttons: signal 2 x 10 down, then back.
- **UVScroll** (node 10, ctor 0x128748; vtable 0x2a98c8): +56 the duration (s x 60), at 0 die(1) (the belt's slot
  3); signals 1 / 2 the u / v speed ([-1, 1]), 3 / 4 TimeOn / TimeOff ([0, 60]: both <= 0, no scroll), 5 / 6 the
  +60 / +64 ([-4, 4]).
- **Megaplex's wiring** (slots.py): triggers A1-A3 (Debounce -1) each signal 1 with 1 / 2 / 3 a Counter (3, 5 s) on
  `ConveyorSides_05` and press their buttons (`ButtonPurple_02` / `01` / `66`: AnimDelta, signal 2 x 10, sound 51).
  Full: slot 4 (effect 99) a Boost (mode 1, 3 s, 18 m/s along (-0.997, -0.078, 0)) on `ConveyorBoostA_00`, the
  ramp `dynrampconveyor_00` (AnimObject once, sound 96), the belt `ConveyorYMainB_02` (UVScroll, 3 s). Timed out
  (slot 3, effect 103) or the ramp's end (effect 107): signal 2 x 10 to the 3 buttons (they rise), startstop(0);
  the buttons' own end (slot 3) sets their trigger's State 0 (armed again). B1 / B2: a Counter (2, 5 s) on
  `ConveyorSides_04`, effect 121: 20 m/s on `ConveyorBoostB_00`, `dynrampconveyor_01`, `ConveyorGMainB_02`, buttons
  05 / 04. C1 and D1 (Debounce 3) directly: 23 and 25 m/s on `ConveyorBoostC_00` / `D_00`, their ramps
  (`dynrampconveyor_02` / `03`), C's button 06 and belt `ConveyorYMainC_01`. `fantrigger_00` (Debounce 8, effect
  65): button `ButtonBlue_05`, `bigfan01Blade_00` signal 1 x 5, `fanlift_00` and `fanboostA_00` Boosts (mode 0, 5 s)
  with a signal 1 x 0, `fanboostB_00` (mode 1, 5 s, 50 m/s along -x), `ConveyorGMainA_00` signals 3 / 4 = 0 (stopped),
  `ConveyorYMainA_00` UVScroll 5 s whose end (slot 3, effect 61) restarts `ConveyorGMainA_00` (signal 3 = 1) and
  sprays the fans.
- **The port today**: the buttons run their start scripts (round OM); the Counters, the Boosts on other objects and
  the timed UVScrolls do not translate; A and B fire once. The plan: the Counters, timed Boosts (mode 1 with its
  contact extension, mode 0 paused) and the belts' timers in the sim page (pc/tracks race.cpp, behaviour member
  version 27), slot 3 / slot 4 outcomes as world scripts (StartGroup), the triggers re-armed when their buttons
  are back up (the AnimDelta's 20 + 20 ticks).

## 34. Round OM5: the conveyors run (2026-12-14)

Megaplex's conveyors and fan switch (fork issue #69; OG.md 31.4, 33.4) ported from SSX (2000)'s own nodes: the
simulation runs their Counters, Boosts, animations and timers. OG importer 26, IR 1.54 (IR.md 61), compiler 65 and
the behaviour member's version 27 (COMPILER.md 60).

### 34.1 What OG does [verified: ELF]

33.4's reading, with what the port needed besides:

- **One node per instance** (0x1234c8): a node record on an instance that holds a node of its kind keeps it (the
  base +100, 0x122ca0, answers 0: no retrigger), of another kind replaces it. A hit on an instance holding a node goes
  to the node's +148 (0x122e10: nothing for these kinds), so its hit chain does not run: a trigger's Debounce is its
  lockout, and the buttons' State 0 (0x122488: the node deleted) arms it again.
- **Counter** (0x1229d8, 0x122860): signal 2 takes an argument of 1 (bit 1) or the bit after one already counted;
  signals other than 1-3 go to the base (0x122340: 7 / 8 the owner's flag 0x800). The count drops by 1 while above 0,
  at the signal; the update runs slot 4 at a count of 0 (synchronously: 0x124338 runs the effect to its first wait)
  and dies with die(0) (vtable +180 with 0: no slot 3).
- **Boost** (0x127240, 0x127440, 0x127680): record +8 i16 the mode, +12 the life (s x 60, truncated), +16 the rate,
  +20 the speed (m/s), +24 the direction. Its signal 1 sets the timer to the life (the argument is not read); the
  fan's `signal 1 x 0` pauses a mode-0 Boost for its life (5 s).
- **AnimObject** (init 0x19cc48): +12 active 1, +16 done 0, +20 a delay 0 (frames; signal 1 sets it), +36 the time
  (the from frame, or a random one when record +32 is set: 0x210a00), +32 the step rate x 1/60 x 30 (a record +24
  not 0 draws the rate from +20 and it: 0x210a68), +24 record +28 x 60 and +28 a count the step takes down (not read
  further: no step depends on it). Its update is the step itself (vtable +20 = 0x19d348): past the to frame,
  play-once (+8 type 0) stops there, sets done and dies with die(1) (slot 3) in the same step; types 1 / 2 wrap or
  turn back.
- **AnimDelta** (ctor 0x19e5e0: +12 = 0, +104 = 0; update 0x19e688): while the budget (+104) is 0 or more it takes
  |step| off it (not below 0), steps (moving only on the active flag the update before set), then sets active to
  budget > 0. Signal 2 x 10 thus moves a button 19 steps of 0.5 frame (1 -> 10.5) and the second 19 more (10.5 -> 20,
  the end): 20 + 20 ticks.
- **Megaplex** (the wiring in 33.4) holds the only Counters, Boosts on other objects and timed UVScrolls of the 9
  courses. `pinballramptrig_00`'s chain also applies a Counter (in a toggle's applied effect): not ported (34.4).

### 34.2 The port

- **Importer** (ogmachines.py; ogscripts.py's looks): a button toggle (round OM) whose hit chain applies a Counter,
  a Boost or a timed UVScroll gets `ops`, its records read in order through the applies (an applied effect runs at
  once, in place): `make` a node, `signal` it (1-3 to a Counter, 1 to a Boost, 2 to an AnimDelta), `stop` it
  (startstop 0 / 1), `arm` a trigger (State 0 on a trigger instance), `script` a look on a start-chain node, `wait`
  (the effect's rest, after its seconds; its caller goes on). Each node's slot 3 (its death) and a Counter's slot 4
  (full) are ops too. Built in two passes so that a signal sees the node a later branch of the chain makes (the
  ramp's end signals the buttons the trigger made). A chain with anything else (a speed test, a State 2, a node that
  would hold back an own hit chain, a look after a wait, an animation not play-once and forwards) is left as it was
  and listed. Five button toggles (A1-A3, B1-B2: Debounce -1) take `rearm` -1, armed again only by an `arm` op;
  C1 and D1 keep their Debounce rearm (3 s), the fan switch its 8 s.
- **The looks** are unbound world scripts run when an op takes effect: MakeAnimDelta / MakeAnimObject with the
  signals after them (Tricky's translation), a timed UVScroll as MakeDebounce (its time) + AddUVScroll on it (the
  debounce's end takes the scroll away: Tricky's timed TexFlip, round MX2), OG UVScroll signals 1-6 as SSX 3's
  201 / 200 / 202 / 203 / 204 / 205 (TimeOn / TimeOff on the PS2's frames, as the records': ps2_time), AnimDelta
  signal 2 as 140, a start-chain AnimObject's signal 1 as 100 (SetDelay: the fan blade's 5 s), and the outcomes'
  sounds as PlayAudio (the hit chains' play as their box hits, ogsounds.py). The ops' looks replace the buttons' old
  start scripts.
- **Boosts**: a Boost on another object becomes a force (its object's test, as an own-hit force's) whose `node` is
  its Boost; `fanlift_00` and `fanboostA_00` (their own hit's mode-0 Boost, there since round T7) get theirs, there
  from the start. 5 Boosts on other objects are no longer listed unsupported.
- **pc/tracks/machines.cpp** (new): the nodes and ops from the member, the nodes' state in the track's simulation
  page (a new part, 1,280 bytes; the page is now 8,192 bytes: rollback, the sync test and the state hash cover it).
  Each AI tick: the state of the tick (a restart's is the start state); the toggles, whose group starts run their
  ops; the nodes' updates (OG's rules above; waits due); the forces, which push only while their Boost is there and
  not paused, a touch keeping a timed Boost; then a timed Boost out of time that no rider touched dies. race.cpp's
  toggle targets take rearm -1 (version 27), PcTracksRaceArm clears the group's DelayTick entry.
- [I] The order of the nodes' updates in a frame is the load order, and a node made in a tick first updates (and a
  new Boost first pushes) on the next. [I] SSX 3's animation nodes end one tick after the time reaches the end
  (cAnimObjectNode::updateOnce): a rider still on a button armed again can press it before its old look has ended,
  and that press shows no new look (the machine's state is right). [I] A Boost the fan trigger makes on `fanlift_00`
  before any rider touched it would take that record's numbers in OG (the port keeps the own hit's force).
- **The A / B buttons**: before this round their toggles (no actions, no rearm) never started (race.cpp ran
  StartGroup only when ApplyGroup changed something); they now run on ops with a slot, armed by their buttons.

### 34.3 Gates

- **The counter** (scratch teleport, not delivered): rider 0 put on A1 at race tick 2000 presses A1 / A2 / A3 at
  2017 / 2037 / 2057: Counter 6 full at 2057, its slot 4 makes Boost 7, the ramp's AnimObject 8 and the belt's
  UVScroll 9; the Boost and belt end at 2237, the ramp at 2275 (its slot 3: the buttons back up), the buttons' deltas
  at 2294, toggle groups 32 / 33 / 34 armed again. An AI rider fills Counter 0 (B) later in the race. Shot
  om5_counter_A_after_top_before_bottom.png: the ramp up under the rider, before flat.
- **The conveyor**: on C1's belt the Boost pushes: the rider's speed along it at ticks 2070 / 2080 / 2090 is 1233 /
  1890 / 2229 cm/s (before 1233 / 1317 / 1367). Shot om5_conveyor_C_after_top_before_bottom.png: 52 MPH, before 32.
- The 9 courses import, validate (clean) and compile: IR 1.54 on Megaplex, 1.52 on Aloha, Elysium, Merqury, Mesa and
  Snow Dream, 1.44 on Pipe Dream, Untracked and Warm Up. Only Megaplex's members change (Aloha's, Elysium's and
  Mesa's are byte-identical to the base tools').
- The sync test (rollback every 8 ticks, every 2nd mispredicted), Megaplex 4000 race ticks: 0 failures, natural
  (the fan and the C / D belts run) and with the teleport through A, B and C (both Counters full, the buttons armed
  again, 4171 rollbacks).
- track_check's loopback race to the results: Megaplex 829 hashes, Aloha 430, Merqury 912, 0 bad (PASS); on
  Megaplex an AI rider fills Counter 0 (B) on the server and the client alike, its buttons armed again.
- The classic race identical at -O0 and -O2 (3000 ticks); net_selftest passed.
- fmt 0 SHORT; pun 91 283 55 0 1; override_check 0 findings; traps 0 at -O0 and -O2; ODR within its baselines;
  elf_check: the hybrid build byte-identical; the win32 and Linux builds link.

### 34.4 Left

- `pinballramptrig_00`'s chain (a Counter, the glass panes' State nodes, a cMeshAnim on `glassjunkD_055`, looks
  after waits, a signal 2 to `dynRoofRampPinball_06`'s AnimDelta): listed, not run; its old start script is kept.
- The fan's sprays: the signals to the emitters `fanspray_00` / `fansprayB_00` and their starts at a node's end
  (slot 3), listed; the trigger's own fires run as ogparticles' box rows.
- A Boost with a slot 3 chain, signals other than the ones above, looping or reversed animations, a random start or
  rate: refused by the importer (none on the 9 courses).

## 35. Round MB: Megaplex's moving bumpers keep their collision behind them (fork issue #79) (2026-12-14)

The user's 0.7.3 play-test: the bumpers the buttons move up and down move, but their collision stays where it was (an
invisible wall where a bumper was). Compiler 66 (COMPILER.md 61); the importers and the IR are unchanged.

### 35.1 The cause [verified: data; runs]

- **The bumpers** are Megaplex's three rings of striped posts: `dynamicpillarinner_00`, `middle`, `outer` (drawn, no
  collision) and their hidden twins `dynamicpillar*proxy_00` (OG flags 0xA0: undrawn, method 1, the posts' mesh
  collision). Both carry the same AnimDelta (a 2 s cycle; frame 1 up, 30 frames more sinks the posts 7.9 m into their
  holes, 30 more brings them back), and the seven `DynamicPillarTrigger` buttons give one or more rings 30 frames
  (signal 2: OG.md 30.3), so each press flips a ring down or up.
- SSX (2000) tests .wfx part k in model mesh k's posed frame (the collision walk 0x21ed5c: OG.md 16.1), so its posts
  collide where they are drawn.
- Each proxy's model has one mesh; its .wfx part has more than 256 vertices, which the importer splits into two IR
  meshes (SSX 3's u8 face indices). own_collision pairs mesh nodes with collide meshes one to one (COMPILER.md 15.3):
  1 node against 2 meshes failed, so each proxy got a carrier twin, a static collision at frame 1 (the posts up). A
  ring sunk by a button left invisible posts where its posts had stood.
- **The other moving things** (a scratch count over every imported course's all-modes world: the animated or rolled
  instances whose collision stayed static): these 3 and Merqury's 3 `Gargoyle` (one mesh, a part split in 3; a
  rider's hit swings them, OG.md 31.4). Tricky's 11 courses: none. Every other animated or rolled instance with
  collision already kept its own (Megaplex: the ramps the buttons lift, `dynRoofRamp_*` and `dynRoofRampPinball_06`,
  the flippers, the conveyors' ramps `dynrampconveyor_*` of OM5); the spinners, the fan and the octocar have no
  collision (OG.md 31.3); Snow Dream's chairs are drawn copies (AddMultiSpline, 24.2); Mesa's pipes roll on their own
  sphere trees (T7I).

### 35.2 The fix (compiler 66)

- **own_split / split_model** (COMPILER.md 61): an animated instance whose model has one mesh node and whose record
  has several collide meshes, each inside that node's box, keeps its own record on a model with a copy of the mesh
  node per extra mesh (the node's parent, matrix and animation; an empty mesh boxed on that collide mesh, nothing
  drawn). The engine tests collide mesh k in mesh node k's animated frame, and each copy is posed as the node, so
  every part of the post ring moves with it, as SSX (2000)'s walk does.
- Megaplex's 3 proxies and Merqury's 3 gargoyles change (own collision 51 -> 54, 92 -> 95); the other 18 courses'
  worlds are byte-identical to compiler 65's (all modes). No game code changes.
- The converter's version changes with it, so fork issue #72 is fixed in the same release (PACKAGING.md 3: each
  course's converter in its manifest entry).

### 35.3 Checks (Linux -O0, lockstep, the autopilot as the one rider; Megaplex's race world unless named)

- **Riding where a bumper was.** The autopilot presses `DynamicPillarTrigger` 171 (inner and outer rings) at AI tick
  2799 and 167 (the middle ring) at 2829, then crosses the middle ring's posts at race ticks 2780-2830. Before: at
  race tick 2785 it hits the sunk post's invisible collision and wipes out (motion state 2, 2,430 -> 480 cm/s, RECOVER
  on screen). After: it rides over the sunk post at 2,430 cm/s (54 MPH).
- **Hitting a moved bumper.** With a scratch press of the middle button at AI tick 2890 (a probe build, not
  delivered: SSX3_MB_PRESS), the ring rises again before the rider arrives, and the rider hits the raised post at race
  tick 2785 (motion state 2, 2,460 -> 480 cm/s): the collision went down with the posts and came back up with them.
- Sync test (8 ticks) through the pillars, with the natural presses and with the probe's: 0 failures. track_check
  Megaplex (loopback, 6 riders, the autopilot; the riders press group 27 four times): 792 hashes, 0 bad; track_check
  Merqury: 960 hashes, 0 bad. Classic race identical at -O0 and -O2; net_selftest; fmt, pun (91 283 55 0 1), override, traps, ODR,
  the determinism audit (both binaries, -O0 / -O2), elf_check byte-identical. No game code changed.
- Open: the user's check in the game (Megaplex's buttons, a rider through a sunk ring and against a raised one);
  Merqury's gargoyles are compiled the same way but no test run hits one (the AI lines pass 10-27 m from them).

## 36. Round OGS: the sky above the band (2026-12-15)

The user's 0.8.2 report: on SSX (2000)'s courses, looking up, the sky band ends in a hard black cut (Untracked; the
frame stays local). Tricky's courses got the fix in round R4 (TRICKY.md 15): each world's own clear colour above its
open band. SSX (2000) does the same, from its own records. OG importer 27; the IR (1.5's `clear_colour`, IR.md 15),
the compiler (COMPILER.md 14) and the game code are unchanged.

### 36.1 What SSX (2000) draws above the band [verified: SLUS_200.95, read statically]

Its frame's clear colour, a colour of each course's own, as Tricky does (whose world record keeps the colour at the
same offsets). The sky model is an open band on 6 courses (the 248-vertex dome of RECON_U.md (private notes) 3: -35.5 to +19.7
degrees, no vertex above its top ring). The chain (SLUS_200.95, sha256 899a586a...):

- **The records.** 0x21be10 ("WorldConf", the records whose +0x60 is the far plane: 20.9) fills 11 records of 0x7C
  bytes, one per course in the course table's order. Its default loop stores 0 at +72, +76, +80; then straight-line
  stores give four courses a colour (s32 R, G, B, 0-255; the offsets of Tricky's record).
- **The game module.** Its set-up, 0x186ec8 (the game object at *(0x2859e4)), allocates the table (1,364 bytes =
  11 x 0x7C), calls the filler, takes the current course's record (0x27ba84, clamped 0..10), keeps it at the game's
  +0x24 and stores its +72, +76, +80 divided by 255.0 at the game's +72, an RGB of floats (0x187344..0x1873a0).
- **The screen's clear colour.** 0x189900, the game's run (the app calls it right after the set-up, 0x183f20),
  multiplies those by 255.0 and packs R | G << 8 | B << 16 into the screen state's word 0x2913b0 + 4820
  (0x1899a4..0x1899fc) before its frame loop.
- **The frame clear.** The frame's GS packet (0x1c3bf0) writes that word | 0x80000000 (alpha 0x80; Q 1.0) as the
  RGBAQ of the sprite that fills the frame before the world draws (0x1c441c..0x1c4428).
- **Leaving.** The game's destructor (0x187a38, called with 3 after the run, 0x183f34) stores black there again
  (0x187ae4..0x187b28), as SSX 3's cGame::loseFocus does. Other code stores colours there too (0x170c04, 0x170c84,
  0x216a14: not followed).

| Course | Clear | Course | Clear | Course | Clear |
|---|---|---|---|---|---|
| 0 Snow Dream | 0, 0, 0 | 4 Megaplex | 0, 0, 0 | 8 Merquery | 0, 0, 0 |
| 1 Mesa Blanca | 155, 78, 50 | 5 Elysium | 106, 86, 192 | 9 Untracked | 57, 94, 172 |
| 3 Pipe Dream | 0, 0, 0 | 6 Aloha Ice Jam | 58, 115, 174 | 10 Warm Up | 0, 0, 0 |

(Records 2 and 7, which no imported course uses, keep the default black.)

### 36.2 The sky's light [verified: SLUS_200.95; the band check below]

- The sky node's render, 0x1bfb38 (vtable 0x2b6db0; its model loaded from `data/models/%s_sky` by the constructor
  0x1bfa58), draws the model at the camera with the light matrix 0x1bd9c0 builds: no direction (the direction rows 0)
  and an ambient of **128.0** in R, G, B and A, so the sky's colour is 0x80 (x 1.0: the texels as painted), where
  Tricky's is 1.992 (TRICKY.md 15.2). The importer's SKY_GREY (0x80, tagged [I] since round T7B: 13.7) is OG's own.
- **Check on the data:** the band's top-row texels (x 1.0, every top-ring texture's row v = 0) against the course's
  clear colour:

| Course | Band top | Clear | Course | Band top | Clear |
|---|---|---|---|---|---|
| Mesa Blanca | 157, 78, 50 | 155, 78, 50 | Untracked | 57, 94, 172 | 57, 94, 172 |
| Elysium | 105, 86, 192 | 106, 86, 192 | Megaplex | 1, 1, 1 | 0, 0, 0 |
| Aloha Ice Jam | 58, 115, 174 | 58, 115, 174 | Merquery | 0, 0, 0 | 0, 0, 0 |

  OG's artists painted each band's top row in its course's colour, at that light: the clear colour and the band are
  one design, as on Tricky. The user's port frame of Untracked shows the band's top at 57, 94, 173.
- Snow Dream's night sky is another model (158 vertices, -81 to +16.2 degrees; its highest point 13, 17, 20 over a
  black clear). Pipe Dream's and Warm Up's sky models are a 4-vertex black quad at -85 degrees: indoors and at night
  the clear is the sky.

### 36.3 What the importer writes (importer 27)

- `ogworldconf.py` (new): reads the colours from the user's own SLUS_200.95 (the importer's disc, read only), running
  the filler on a fake table with a small interpreter for the instruction kinds it uses (its gp constants from the
  executable's .reginfo), as Tricky's worldconf.py does. Another revision (the sha256 differs) gets no colour and an
  `unsupported` entry, and the frame stays black.
- `sky.json` `clear_colour` [r, g, b], provenance `sky_clear` (id `og:SLUS_200.95:elf:0x21be10`, the course and the
  chain as evidence); the executable joins the origin members (path, sha256).
- **Only where the colour is not black.** Black is the IR's absent value (SSX 3's clear, IR.md 15.1), so the five
  black courses (Snow Dream, Pipe Dream, Megaplex, Merquery, Warm Up) keep no `clear_colour`, no `sky_clear` and the
  same origin members: their worlds stay byte for byte as importer 26's, and their content hashes with them (36.4).
- `check` gains a claim: the filler runs and the chain's 16 instruction words (ogworldconf.CHAIN) are the evidence's.
  The selftest runs the interpreter on a synthetic executable (a loop, immediates, a gp constant, mtc1; a call out of
  the filler refused).
- The sun and lens flares stay SSX 3's on imported tracks (the user's decision: TRICKY.md 15.3).

### 36.4 The course hashes

- The sky member is render only (COMPILER.md 14.1: not in the sim id), but the content hash covers each world big
  whole (convert_pack.py, pc/net/track.cpp), so the four courses with a colour change: Mesa Blanca, Elysium, Aloha Ice
  Jam and Untracked. In each of their world bigs exactly 4 bytes differ: the sky member's flags (6 -> 7: SKY_CLEAR)
  and its r, g, b. Their .JSON and .SSH are identical.
- Their pack boards (keyed by the content hash) start afresh at the release that ships importer 27, and the box
  reconverts its pack then (the converter's hash changes with the importer: every course's manifest entry names it,
  PACKAGING.md 3). The five black courses' content hashes are unchanged; their offline records (keyed by the sim id,
  results.cpp) are unchanged on all nine.
- The courses' hashes (first 12 hex digits, importer 26 -> 27): Mesa Blanca b62058539d8c -> 809b4d941e55, Elysium
  d3134b8c7c66 -> 093d448c7fff, Aloha Ice Jam 3b3b85dc8efc -> 434724a79893, Untracked d11ffe132023 -> 68a5cb490e38;
  the converter 416f9abd... -> 5852dbb1....
- No hash rule changed: presentation in the hashed bigs is the existing rule (the brief's ask: reported, not changed).

### 36.5 Checks

*(Linux software back end, lockstep, the converted pack of the user's disc before (importer 26, main) and after
(importer 27), the same build; held cameras at each course's thumbnail eye: its yaw, +90, +180 and +270 at pitch 30,
its yaw at pitch 5 and at 60, fov 75. Frames and sheets stay local.)*

- **The four day courses, Race world (Untracked: its Free Ride world):** before, black above the band in every
  shot; after, the course's colour there and no edge: the colour 4 rows above the band's old edge equals the band's
  top 4 rows below it within 0-3 levels (Untracked 57, 94, 172 against 57, 93, 172; Mesa 155, 78, 50 against
  158, 79, 52), where SSX 3's sun and lens flares do not add to it. The log names the colour ("OG_MESA_R: the frame
  clears to 155, 78, 50").
- **Their Free Ride worlds** (Mesa Blanca, Elysium, Aloha Ice Jam; after only): the same colour and the same seamless
  top ("OG_MESA_F: the frame clears to 155, 78, 50").
- **The five black courses** (Snow Dream, Pipe Dream, Megaplex, Merquery, Warm Up): their worlds are byte-identical,
  and so are their frames, before and after (all 6 shots each, pixel for pixel).
- **Seams and texture joins:** none in the sky in any shot of the nine (the 4 yaws at pitch 30, the horizon at pitch
  5, the zenith at 60): the bands' meshes meet without lines (round RG's clamped sky materials hold on SSX (2000)'s
  open skies), Snow Dream's night dome and the indoor courses show no joins either.
- **Online loopback** (tools/online/track_check.sh, Linux, the converted pack after): Mesa Blanca's Race (2 humans,
  the autopilot) PASS, 652 hashes, 0 bad; both the server and the client log "OG_MESA_R: the frame clears to 155, 78,
  50". Untracked's Free Ride with a drawing client (a scratch copy of the script whose client keeps the software back
  end, `sun look` up at pitch 30 from the rider's camera) PASS, 139 hashes, 0 bad: the client's frames show the
  course's blue above the band, no black and no edge.
- **Gates:** og selftest (0 failures, the new interpreter test included), Tricky's selftest, the converter's selftest
  (9 of 9), og `check` on the nine from the .bin (0 failures each, the new claim listing the 11 records), two imports
  (the .bin and the folder) give one IR hash, validate clean, the pack's `--check` ok (converter 5852dbb1...),
  tools/elf_check.sh byte-identical. No compiled code changed (the C gates and builds are main's).
- **Not done:** the D3D11 back end's frames (the user's launcher ran on this PC through the round). Tricky's courses
  use the same member and hook on D3D11 since round R4.
- **Open:** the user's look at the four courses after the release's reconversion.

## 37. Round BC1: Untracked's race and freestyle worlds (2026-12-22)

- **The ask:** Untracked is a backcountry course (the user; online/MODES_ONLINE.md 29): Race, Jam, Showoff, Free Ride.
  Its pack held the Free Ride world only (18.1: SSX (2000) offers it in Freeride alone).
- **The converter:** the importer's `offers` gives the menu's modes, now `freestyle, rival, freeride` for Untracked
  (`PORT_COURSES`, as SSX Tricky's Untracked in track_fe.py; every other course's stay SSX (2000)'s own table), and
  `worlds` the worlds to compile (`rival` rides the race world). convert_pack.py and play.sh ask `worlds`.
- **What changed:** over all 20 courses of both packs, converted by main's converter and by this one from the same
  images, 19 content hashes are identical; Untracked's goes 68a5cb490e38 -> 0bf1275cef64 (its JSON, `_R` and `_S` new;
  its `_F` byte-identical, so its Free Ride rides as before: a line in `REPLAYS_KEPT`, a 0.9.9 Free Ride's log MATCH). It
  had no boards to carry. The converter's
  version changes, so players' launchers convert both packs again once, and the box rebuilds its set.
- **The data:** its race lines and AI paths were always there (14.1, 14.6). The course table's Showoff clock for it is
  66,000 (660 s), unused by the game itself; the port's event runs SSX 3's 300 s (MODES_ONLINE.md 29.2).
- **The start** (6): lanes 0 and 1 stand on the floor of an aircraft's hold, 6 m over the snow and 0.3-0.7 m from its
  opening; lanes 2-5 are outside it on the snow's height (3 and 4 face back). So a 1v1 takes lanes 0 and 1, and more
  riders stand between and behind them (MODES_ONLINE.md 29.3). Round BC1b: all of them, Free Ride's too, face 14
  degrees right of the opening, onto the steeper snow (29.7).
- **The computers:** 5 of 5 reach the finish in four races (seeds 1-4), 16,000-23,700 race ticks (4:24 - 6:32 from GO);
  the autopilot in about 19,000.
