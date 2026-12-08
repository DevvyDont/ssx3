<!-- Published copy of the working note port/TERRAIN.md (privacy-scrubbed and regenerated): do not edit it here. -->

# Terrain: Bezier patches, their LODs, and drawing them natively (round P6c)

*2026-12-03. Recon plus a reference extractor; nothing in the fork changed. [F] = checked against the fork's code
(matched C, the retail asm), the VU1 disassembly, or the user's disc data; [G] = inferred. The patch data and every
OBJ / PNG derived from it are game data: scratch only, never in git. This file describes the formats in prose and
equations. VU1.md maps the microprograms (chains 1 and 2 are specified here); MODELS.md covers the stream and the
world models; TEXTURES.md the image and light-page formats.*

## 1. Where the terrain is [F]

- **Stream blocks of type 1** in `bam.ssb` (MODELS.md §1): 30,644 blocks, each exactly one 0x1B0-byte
  `tPatchRecord` (`include/world/patchrecord.h`), every resource id unique. RID = `index << 8 | section`.
- **43 of the 49 sections** of `bam.sdb` carry patches. The sdb is a 0x50-byte header (section count at +8), then
  0x58-byte section records with the name at +0: the five peak areas A-E, their events (`ARA1` = peak A race 1,
  `ABA1` big air, `ASS1` slopestyle, `ABC1` backcountry, `BHP1` half-pipe, ...), the transitions (`A_ARA1`,
  `ARA1_B`, ...), and the sky / transport sections, which have none. A race section holds about 1,700-2,300 patches.
- **World units are centimetres, Z up** (`mNearLODcm`; the sections' Z ranges). A patch's bounding-sphere radius is
  7.5-37.6 m (5-95 %), median 16.5 m.
- **Resolve** (`cPS2ChunkResolve::resolve`, case patch): adds `m_iNumImages` to the light-page id at +0x1A2 and links
  the record into its section's spatial lists. Nothing else in the record changes.

## 2. The record [F unless tagged]

| Offset | Field | Meaning |
|---|---|---|
| 0x000 | `m_iIntersect` | nash link (run-time) |
| 0x008 | `m_sSurfaceType` | collision surface id (12 values on the disc) |
| 0x00A | `m_sSurfaceFlags` | 0x41 = collidable (0x40 is set when the section activates) |
| 0x00C | `m_iFlags` | layer types (3 bits per layer, bits 0-8) and the flag bits below |
| 0x010 | `m_fMapScale[4]` | lightmap rectangle in the light page: origin (u, v), size (u, v) |
| 0x020 | `m_fUV0[2][4]` | corner UVs: first row (left u, v, right u, v), last row (left, right) |
| 0x040 | `m_fBm0..3` | 16 coefficient vectors, power basis (below); every w is 1.0 and unused |
| 0x140 | `m_fvBSphere` | bounding sphere (frustum / occluder tests) |
| 0x150 | `m_RID` | the patch id |
| 0x154 | `m_SMap` | section (+0x155) and hull page (+0x156) for the streaming checks |
| 0x158 / 0x164 | `m_fvMin` / `m_fvMax` | bounding box |
| 0x170 | 4 x float3 | the corners P(0,0), P(0,1), P(1,0), P(1,1): `patchLodContext_submitPatch` reads them; all 30,644 records match the evaluated corners (the extractor's `survey`) |
| 0x1A0 | `m_sTextures[3]` | base image id, light-page id, shine texture (-1 = none) |
| 0x1A6 | `m_sCacheRecord[3]` | run-time cache slots per LOD (-1 on disc) |

- **Layers.** Every patch has layer 0 = type 1 (base) and layer 1 = type 5 (lightmap). 3,895 add layer 2 = type 6
  (shine); exactly those set flag 0x600000 and a shine texture.
- **Flag bits seen:** 0x80000 (2,335) and 0x100000 (2,350): base-texture clamp; 0x200000 and 0x400000 (3,895,
  always together): shine pass and its blend; 0x800000 (18,731): snow sparkles (chain 4, §11).
- **Corner UVs** range over -4..4 (u) and -3..5 (v): the base texture tiles. Lightmap rectangles lie inside 0..1.

## 3. The surface [F]

- **Evaluation** (`cBezierCache::evalPatchPositions`, VU0 macro code; VU1 chain 2's routine 0x2338 does the same):
  with basis(x) = (x^3, x^2, x, 1),

      row_a(s) = sum_k Bm_a[k] * basis(s)[k]          a, k = 0..3, Bm_a = the a-th block of 4 vectors
      P(s, t)  = sum_a row_a(s) * basis(t)[a]

  Both sums run in lane order x, y, z, w (the VU accumulator order). So Bm_a[k] multiplies t^(3-a) s^(3-k); the
  last vector (Bm_3[3]) is P(0, 0).
- **The grid.** An n x n grid (n = 4, 6, 8) stores P(s_i, t_j) at index i * n + j: **rows step s, columns step t**.
  The basis tables are built once (`cBezierCache_allocateCaches`) in float32 as s = i * step, with step
  0.33333334f, 0.2f, 0.14285715f, and rows (s * s * s, s * s, s, 1).
  - These are not VU0 chain B's table. That one is u = k / 9 (10 x 10) and serves collision only (§7).
- **Corners.** P(0,0), P(0,1), P(1,0), P(1,1) are grid corners (0, 0), (0, n-1), (n-1, 0), (n-1, n-1), i.e.
  record corners 0-3. Edge "01" is row 0, "23" row n-1, "02" column 0, "13" column n-1.
- **Base UVs** (`fillPatchUVs`): bilinear in the corner UVs. Row i's ends are lerp(first-row end, last-row end,
  i / (n-1)); the row's points step evenly between them. So uv(s, t) = bilerp with the first row at s = 0 and the
  left end at t = 0.
- **Lightmap UVs** (`fillPatchLightmapUVs`): u = origin.u + size.u * s, v = origin.v + size.v * t (s down the rows,
  t along them). The lens-FX sampler (`calculatePatchColour`) uses the same mapping with (pu, pv) = (s, t).
- **Normals** (`computePatchNormals`), only for shine patches: normalize(dP/dt x dP/ds), with the derivative tables
  (3s^2, 2s, 1, 0) built the same way. The base and lightmap passes use no normals: terrain lighting is baked.
- **No vertex colour.** Chains 1 and 2 write the constant 0x80 (GS 1.0) into every RGBAQ (constant qw 6) [F].

## 4. LOD selection [F]

- **Per edge, from the eye** (`patchLodContext_begin` / `_submitPatch`): with d_c = |eye - corner c|^2,

      level(edge ab) = clamp(c0 + k * (d_a + d_b), 1, 3)
      k = (1 - 3) / (2 far^2 - 2 near^2),  c0 = 3 - k * 2 near^2

  and the edge's grid size is {4, 4, 6, 8}[(int) level], for the edges 01, 23, 02, 13 in that order.
  - near = 3000, far = 15000 (`cPS2BezierMan_Init`; SetNearLOD / SetFarLOD have no caller in the C) [G: no debug
    path changes them].
  - So an edge is 8 only when d_a + d_b <= 2 near^2 (about 30 m), 6 while it is below near^2 + far^2 (RMS distance
    about 108 m), else 4.
  - Shared edges get the same LOD on both sides: same corners, same sum.
- **Queues** (`cPS2BezierMan::AddPatch`): four equal edges go to the uniform list of that size (at most 900 / 220 /
  50 per frame), anything else to the mixed list (at most 75). A full list drops the patch silently.
  - `cRenderToggles_m_DisablePatches` skips them all.
  - Mixed patches always use the 8 x 8 cache (`DrawPatches` passes LOD 2), whatever their edges are.
- **The cache** (`cBezierCache`): 900 / 220 / 140 records of positions, base UVs and lightmap UVs per size, plus
  normals for shine patches. Records age out per frame (`ageRecords`); a record's VIF packet is built once
  (`buildVifCachePacket`).

## 5. What chains 1 and 2 compute [F unless tagged]

**Input (one VU1 buffer, `buildVifCachePacket`).** STMOD 0, STROW (0, 0, 1.0, 1.0), then three masked UNPACKs
relative to TOPS: n^2 positions (V3-32, w from the row = 1.0) at +0, base UVs (V2-32, z = w = 1.0) at +0x40,
lightmap UVs at +0x80. Mixed patches add the 16 coefficient vectors at +0xC0 (V4-32) and the four edge LODs at
+0xD0 (one V4-8). Chain 2's constants (built by `writeVu1ProgramSetup`) add the 4 / 6 / 8 basis and derivative
tables at qw 0x200-0x223 and, per LOD, the table addresses and the step 1/(L-1) at qw 0x224-0x229.

**Constants.** qw 0-5: the world → clip matrix, guard-band scale s and offset o (VU1.md §3); qw 6 the colour 0x80;
qw 7-10 the GIF tags: tri-strip, context 1 (PRIM 0x5C), strip context 2 (0x25C), fan context 1 (0x5D), fan
context 2 (0x25D). All are Gouraud + textured + alpha-blend-enabled, with **no fog bit**, so the GS does not fog
terrain. REGS = ST, RGBAQ, XYZF2.

**Per vertex (chain 1 routine 0x1368, chain 2 0x2680 / 0x2BD8).** c = M p; Q = 1 / c.w; ST = uv * Q (the uv's
w is 1, so the Q lane is Q); XYZ = ftoi4(s ⊙ (c Q) + o). The first two vertices of each strip get the ADC bit
(no kick). CLIPW tests c against ±c.w; when any of the last three vertices is outside, the triangle goes to the
clipper (fans at qw 0x1C4 / 0x1E0) instead [G: the clipper itself not read; VU1.md §5 for chain 3's].

**Uniform patch (chain 1: setup 0x000 / 0x048 / 0x090, base kernel 0x09B0).** n - 1 strips; strip r runs
(r,0) (r+1,0) (r,1) (r+1,1) ... (r,n-1) (r+1,n-1), i.e. 2n vertices. They go out in two GIF packets (qw 0x60
and 0x121), split 2 + 1, 3 + 2, 4 + 3 strips for n = 4, 6, 8. Each cell is split on its (r+1, c)-(r, c+1)
diagonal, the same as the collision grid (§7).

**Mixed patch (chain 2 kernel 0x0D90).** On the 8 x 8 grid:
1. For each edge whose LOD L is below 8 (in the order 02, 23, 13, 01), it re-evaluates the patch at that LOD's
   parameters, k / (L-1) for k = 1..L-1, and stores the points at edge positions 1..L-1. Positions L..6 keep stale
   8 x 8 points that nothing draws; point L-1 equals the far corner.
2. It rewrites edge positions 1..5 of both UV sets linearly from the edge's start corner with step
   (end - start) / (L-1) (routine 0x25B8, every edge).
3. It draws 5 interior strips over rows 1-6 and columns 1-6 (12 vertices each).
4. For each edge it draws one stitching strip between the 6 inner points beside the edge (row 1, row 6, column 1
   or column 6, from the start corner's side) and the edge's L points. The longer sequence is A and goes first
   (the inner six when L = 4, else the edge):

       A0 B0 A1 B1 ... A(nB-1) B(nB-1) [A(nB) A(nB+1)]

   This gives 6 + L vertices. The packets hold the interior strips of rows 1-4 + edges 02 and 23 (qw 0x60), and
   rows 4-6 + edges 13 and 01 (qw 0x121); the GIF tag counts are 0x30 + L02 + L23 and 0x24 + L13 + L01.

   A mixed patch is 50 + sum over edges of (4 + L) triangles. Its edge vertices are exactly those of a uniform
   neighbour at the edge's LOD, so neighbours meet without T-junctions (checked on disc data, §8).

**Passes (one MSCAL each, entries from the `str_at_HP` / mixed tables, VU1.md §2).**

| Pass | Uniform entry (clip 0 / 1) | Mixed entry | What it does |
|---|---|---|---|
| base + lightmap | 0x6B8.. / 0x790.. | 0x9A0 / 0xA38 | base kernel with base UVs (context 1), then the lightmap pass: same vertices, ST from the lightmap UVs, context-2 tags (0x0C30 rewrites ST in place using the stored Q; 0x0D40 recomputes everything for clipped patches) |
| projector | 0x8D8 / 0x910 | 0xC48 | uv = (M_proj (p, 1)).xy from the positions of the base pass's buffer (TOPS saved at qw 510), then 0x0C30 / 0x0D40; one pass per projective texture (rider shadows) whose box test hits; 8 x 8 and mixed patches only |
| shine | 0x948 / 0x980 | 0xCF0 | uploads the normals to +0x40 and the shine matrix to +0x80, uv = (M_shine (n, 1)).xy, then 0x0C30 / 0x0D40 |

**Clip 0 / 1.** Clip 1 marks patches from the frustum's crossing list (§6). The clip-0 output pass reuses the base
pass's vertices; the clip-1 one recomputes them [G: because clipped triangles were emitted as fans elsewhere].

## 6. GS state per pass and the blend [F unless tagged]

From `DrawPatches`, `emitUniformPatch` / `emitMixedPatch`, `addShinePass`, and the GS writers in
`object/railmodifier` (`writeStateChange`, `gsPacket_addAlpha` / `addClamp` / `addTest`):

- **Textures.** Context 1 (TEX0_1) = `m_sTextures[0]`, a world image (type 9 block at RID `id << 8 | 0xFF`).
  Context 2 (TEX0_2) = `m_sTextures[1]` + `m_iNumImages`, a light page (type 10 block at RID `id << 8 | 0xFF`
  with the id as stored on disc).
- **Clamp.** CLAMP_1 from flags 0x180000: none = repeat, 0x80000 = clamp u, 0x100000 = clamp v, both = clamp both.
  CLAMP_2 = clamp both (state word 0 |= 0x30).
- **Depth.** TEST: ZTST GEQUAL (the PS2's larger-is-nearer Z), alpha test always passes. Z writes as the inherited
  state, which has them on: ZMSK (word 1 bit 22) was clear in all 1,507 patch records of a logged race (round S2's
  frame files, `state` words) [F, host run].
- **The pushed draw state** (`Render_B370`, the matched C of `DrawPatches`): word 0 bits 2-3 cleared (CLAMP_1, set
  per patch by `emitUniformPatch` from flags 0x180000: 0x80000 -> 8, 0x100000 -> 4, both -> 0xC), bits 4-5 = 3
  (CLAMP_2 both), bits 6-9 = program 1 (uniform) / 2 (mixed); word 1: alpha-sort 0, blend 1 (opaque), context-2 blend
  8, AREF 0x14, alpha test off (ALWAYS), ZTST 1 (GEQUAL), bit 22 untouched; word 2: bits 5-9 = 2, bits 10-28
  cleared. Bits 5-9 of word 2 are the **layer** (`StateFromDrawState`, host/gfx): terrain is layer 2, the one
  `cGame::render` also sets before `renderPatches` [F].
- **Base pass.** ALPHA_1 mode 1 = (0 - 0) * FIX + Cs: opaque. Its colour = base texel x 0x80 / 0x80 = the texel.
- **Lightmap pass.** ALPHA_2 mode 8 = (Cd - Cs) * As + 0, with As = 0x80 as 1.0:

      final = max(0, base - lightmap.rgb) * lightmap.a / 128

  The light page stores **what to subtract** (warm tints in lit areas, so snow turns blue in shade) and a
  brightness in alpha. `cRenderStateMan::calculatePatchColour` evaluates the same formula on the CPU to tint the
  rider (`(base - lm) * ColourScale * 2 * lm.A` with /255 texels). [G: COLCLAMP clamps the negative values.]
- **Frame alpha** [F, round V2]: `flipDisplayBuffers` sets FRAME_1 with FBMSK 0 and FRAME_2 with FBMSK 0xFF000000,
  FBA_1 = FBA_2 = 0. So the base pass (context 1) writes its As, the base texel's alpha (x the vertex alpha 0x80),
  and every context-2 pass (the lightmap, the shine and the projector passes; also world pass 2 and the riders'
  environment pass) leaves the alpha byte alone. The shine patches' base textures carry a gloss mask there: Snow
  Jam's (images 235, 236, 238-242) hold 0-81 (of 0x80), means 6-19; plain snow (image 205) holds 0x80.
- **Shine pass** (pushed state): texture 0 none, texture 1 = `m_sTextures[2]` (or `mSpecTexID`); ALPHA_2 mode 17 = Cs
  x Ad + Cd (flag 0x400000, which every shine patch has), else mode 2 = Cs + Cd. Ad is the base pass's alpha (the
  frame alpha above) [F, round V2], so the glint shows on the mask's specks only. (Round V1 had guessed the lightmap's
  alpha, means of 0x5F-0x6D (up to 0xFF) on Snow Jam's light pages, against the masks' means of 6-19: the shine came
  out 5-15 times too strong, round V2's white streaks.) The matrix is `cPS2BezierMan_shineBaseMatrix` x two rotations
  driven by the camera's x / y position (`DrawPatches`), so the glint moves with the camera. Its tests are the
  pushed state's [F, round V2]: TEST from the patch's word 1 (ZTST GEQUAL, ATE with ATST ALWAYS) and ZBUF's ZMSK
  (word 1 bit 22, Z writes on), so the glint lands only where its patch is the nearest surface. (Round V1 drew it
  with no Z test: a far patch's shine could show through the slopes in front of it, round V2's visible through the map.)
  - In full (`Render_B370`, matched C) [F]: with the camera position c (the inverse view's translation row) and
    k = `D_004A4440` = -0.0005, ay = 2 pi frac(c.y k / 2 pi) and ax likewise from c.x; A has the rows (1, 0, 0, 0),
    (0, sin ay, cos ay, 0), (0, -cos ay, sin ay, 0), (0, 0, 0, 1) and B the rows (sin ax, 0, -cos ax, 0), (0, 1, 0, 0),
    (cos ax, 0, sin ax, 0), (0, 0, 0, 1); shine = base x (A B), stored in `mShineMatrix` (+0x360).
  - The base matrix (round V1): `cPS2BezierMan_shineBaseMatrix` (0x005049C0) is BSS, and `Init` writes only the UV
    grids after its first 0x40 bytes; the static initializer `__sti__all_in_one_render_cpp` writes it: the bias
    matrix with the rows (0.5, 0, 0, 0), (0, -0.5, 0, 0), (0, 0, 0, 0), (0.5, 0.5, 1, 1), as `D_00504760` (the models'
    reflection, MODELS.md). Round S2 had left the shine out while the writer was unknown; round V1 draws it
    (RENDERER3D.md "V1 results").
- **Projector pass:** texture 1 = the projective texture's shadow texture, CLAMP_2 clamp, and ALPHA_2 still mode 8
  (subtractive) [G: no other blend set]; no frame alpha writes (context 2).
- **Order.** 8 x 8, 6 x 6 and 4 x 4 lists, then the mixed list. Uniform patches with no extra pass (no shine,
  no projector, no clamp flag) are deferred and appended per (base, light page) pair into DeferMan buckets. The
  rest go straight into the draw ring, each followed by its passes.

## 7. Culling and collision [F unless tagged]

- **Frustum.** `FrustumIntersector` walks the octree cells. For a cell wholly inside, `AddAllPatchesInside` takes
  every patch whose section is active and hull page loaded, and sphere-tests it against the cell's occluders (VU0
  0xEF0); survivors go to `patchesinside` (clip 0). Crossing cells test each patch with VU0 0xDB8: box against
  the view frustum, then occluders, then the guard band. Results 0 / 3 go to `patchesinside`, 4 to
  `patchescrossing` (clip 1), 1 / 2 are dropped (VU0_MICRO.md §2). `cGame::renderPatches` submits both lists.
- **Occluders** are per-cell masks of up to 16 volumes (a plane plus four frustum planes each, `cOcclusionMan`).
  A patch is culled only when one volume wholly contains its sphere.
- **Collision** does not use the render grid. `cAIFwdDiffCache_TesselatePatch` (VU0 program 0x000) evaluates the
  same polynomial on a 10 x 10 grid with VU0 chain B's u = k/9 table. `cWorldIntersectType::IsPatchInt` tests its
  9 x 9 cells split on the same diagonal as the render strips, or 3 x 3 cells on every third vertex at low
  precision, and refines high-precision hits with `IntersectSubPatch`.
  - So the PS2 never drew exactly the collision surface. Measured on ARA1, the drawn triangles miss the true
    surface at the 10 x 10 points by a median of 15 cm at 8 x 8 (95 %: 46 cm), 36 cm at 6 x 6 and 84 cm at 4 x 4
    (worst 1.2 m / 3.1 m / 6.6 m) [F, the extractor's evaluation].

## 8. For the D3D11 renderer [G unless tagged]

- **Keep the record as the source.** It is self-contained: 16 control vectors, 4 corner UVs, a lightmap rectangle,
  two or three texture ids, and the clamp / shine flags.
- **Tessellation.**
  - At load: evaluate each patch on the CPU at a fixed N x N (N = 8 matches the PS2's best LOD).
  - Better: in a hull / domain shader, or a per-frame compute pass, with the tessellation factor per edge from
    §4's edge distances. Use the same per-edge factor on both sides of an edge and integer partitioning, and the
    result is crack-free like chain 2.
  - Because of §7's chord error, the near field can go denser than 8 (16 halves the error again). That is a
    visual choice; the rider still collides with the 10 x 10 / refined surface either way.
- **Basis.** Upload the 16 vectors as a 4 x 4 x float3 constant per patch and evaluate the power form directly
  (or convert to Bezier control points for a standard domain shader). UVs are bilinear in the corner UVs; lightmap
  UVs are an affine map of (s, t).
- **One pass instead of two.** The pixel shader can compute base = tex0(uv) and lm = tex1(lmuv), then
  `max(0, base - lm.rgb) * (lm.a * 255 / 128)`. Sample tex1 with clamp; tex0 per the flags. Shine is an additive
  term `shine(uv_s) * a_after_lightmap`, with uv_s = (M_shine (n, 1)).xy and n the analytic normal. Rider shadows
  (projectors) are a further subtractive term.
- **No fog, no vertex colour, no culling of back faces** on the PS2 path (strips of both windings, CullMode NONE
  until the winding is checked against the D3D convention; the extractor's strips alternate winding consistently).
- **Order and depth.** Opaque, so any order works with a depth buffer. The deferred grouping by texture pair is a
  PS2 batching detail.
- **Mixed patches are only needed to reproduce the PS2's exact triangles.** A native renderer that tessellates
  per edge (or uniformly) has no T-junctions by construction.

## 9. The reference extractor: `tools/port/terrain_convert.py` [F]

It contains no game data, and its output goes to scratch.

**Commands** (`--disc DIR | --iso ISO`):
- `list`, `survey`;
- `draw` (OBJ + MTL + textures, PNG views `top` and `persp`);
- `seams`;
- `--selftest`.

Selection: `--section S` (index or name) or `--around=X,Y,Z,R`. `--lod 4|6|8|N|auto` (auto = §4 from `--eye`,
with chain 2's stitching), `--shade final|base|light|lod`.

**How it works.** It reads the records through `model_convert.World` and evaluates them as §3. It builds the strips
of §5 (uniform or mixed) and applies §6's blend in a small perspective rasterizer (near-plane clipping,
perspective-correct UVs, bilinear sampling; textures via `tex_convert.decode_shape` with raw alpha).

**Self-test** (synthetic patches):
- corner and axis conventions, the power-basis evaluation, both UV mappings and flat normals;
- every one of the 81 edge-LOD combinations covers the patch exactly once, with the expected triangle count and
  exactly L points per edge;
- a mixed edge equals the uniform 4 x 4 edge;
- the LOD thresholds, consistent strip winding, and the lightmap blend.
- Planted bugs (wrong edge parameter, UV relinearisation range, swapped lightmap axes) make it fail. Swapping A and
  B at L = 6 does not: it only flips diagonals.

**Seams on disc data** (`seams`, 205 patches within 200 m of a point on ARA1):

| Mode | T-junctions | 1-20 cm gaps |
|---|---|---|
| uniform 8 x 8 | 0 | 8 |
| uniform 4 x 4 | 0 | 1 |
| auto (117 4 x 4, 45 6 x 6, 2 8 x 8, 41 mixed) | 0 | 1 |
| auto, with mixed patches drawn as uniform at their largest edge LOD (a scratch variant) | 24 | 265 |

So the stitching is what removes the cracks; the 1-8 remaining gaps are in the data itself (neighbouring edge
curves up to 11 cm apart).

**Checked by eye (Read tool):**
- ARA1 from above: the whole winding course, lightmapped, with baked tree shadows and coloured light pools;
- two views from rider height: a slope with tree shadows and a lit sign glow, and a crest with carved tracks
  continuing across patch borders;
- the auto-LOD rings from above (8 x 8 under the eye, then 6 x 6, mixed, 4 x 4).

## 10. Open

The renderer's visible gaps are tracked in one list, VISUAL_GAPS.md (round V1); the items below are spec questions.

- Chain 1's and 2's clippers (0x17E8 / 0x1968 and chain 2's 0x2F80..) and the 0x0ED0 / 0x10A8 kernels of stubs
  0x868 / 0x8A0 (entries 4 / 5: no user found). Chain 2's 0x1990 / 0x1CB8 (mixed entries 4 / 5, with the normal
  routine 0x2440) likewise.
- ~~The draw-state word 2 bits 5-9 and the Z-write state the patches inherit.~~ Resolved in round S2 (§6): the
  layer (2), and Z writes on.
- ~~The shine base matrix (§6): who writes `cPS2BezierMan_shineBaseMatrix`.~~ The static initializer (round V1, §6).
- ~~Snow sparkles (flag 0x800000, chain 4 0x1460) and how the frame is fogged.~~ The sparkles: round G1 (§11).
  The fog: the depth-fog post pass at the layer-6 split (RENDERER3D.md).
- `IntersectSubPatch`: what the high-precision collision converges to.
- The extractor uses doubles. The PS2's VU floats (no denormals, truncation) differ in the last bits; the basis
  tables are reproduced in float32.

## 11. Snow sparkles (round G1, 2026-12-04) [F unless tagged]

The glimmer on the snow: tiny star-shaped specks that come and go as the camera moves. The reference PCSX2 showed them
on Happiness. The PC had none, for two reasons. The host's DrawPatches drew nothing, so the pass never ran. And D3D11
drew the pass's blend Cd x (1 + As) as Cd, so the queued sprites changed no pixels.

- **Who.** `cPS2BezierMan::DrawPatches` (`Render_B370`) pops its state and ends with `drawSnowSparkles`. That runs
  `addSnowSparklePass` on each queued 8 x 8 patch, then on each mixed patch whose mLod is 2 (an 8 x 8 edge). Only
  terrain near the camera is visited. `cRenderToggles_m_DisableSparkles` turns the pass off.
- **Which patches.** Flag 0x800000 on the record (18,731 of 30,644: "not everywhere"). The count is
  |m_fvMax - m_fvMin|^2 x (`cDetailSystem_m_PS2SparkleCount` 8 x 3.333e-7) x `m_SnowSparkleDensity[6]`.
  - [6] is view 0's world-painter value: `cPS2VisualEffectsMan_viewQueryIds` = {6, 7}. The PS2 reads [6] for every
    view.
  - The density is 4 at the top of Happiness and 1 further down, so a patch gets a few to a few hundred tries.
  - It is never halved: every visited entry has mLod 2.
- **The upload** (22 qw): the 16 coefficient vectors, `mSparkleMatrix`, the colour (128 x 4) and (size 10, min 0,
  max 3, count).
  - `mSparkleMatrix` is identity turned about X by ry, then Y by rx, then Z by rz. Each angle is 2 pi frac(c x
    `cDetailSystem_m_SpinScale` / 2 pi), with -0.0045 per unit of the camera position c. Each turn is m = R x m.
- **Program 0x1460** (chain 4; the listing is scratch tex/vu1/c4.lst).
  - Seeds. With q0..q15 the coefficient vectors and K = 1.0441176 (0x3F85A5A5):
    - v = (q1.x + q2.w, q2.y + q1.y, q3.z + q0.w) + K;
    - s = sum(q0 + q1 + K), t = sum(q1 + q2 + K) (xyz, summed z + y, then + x);
    - s^2 = s^3 = t^3 = 0.
  - Per try, in the listing's order:
    - v.z += s^3, v.x += s^2, v.y += t; seed = v.z + t^3; v.x += v.y; v.y += v.z;
    - v.z = RNEXT(RINIT seed), v.x = RNEXT(RINIT v.x), v.y = RNEXT(RINIT v.y); seed2 = s + t;
    - s = RNEXT(RINIT seed2) - 1, t = RNEXT(RINIT t + seed2) - 1 (RNEXT.xyz writes one value to all three);
    - v -= 1.5.
    So each patch's points are fixed. They depend only on its coefficients.
  - The view vector d = (S0 g.x + S1 g.y) + S2 g.z + S2 g.w. S is the sparkle matrix's rows (xyz). g is the
    guard-band matrix's z row (`lq vf7, 18`: the program loads S2 twice and never reads S3).
  - dot = v . d. **dot < 0 skips the try** (the MAC sign flag of w).
  - P(s, t) = sum_a row_a(s) t^(3-a) (as §3), then **P.z += 12** (vf17.w). A centre outside the guard band (CLIPW
    xyz) skips the try.
  - The sprite (the GIF template ST RGBAQ XYZ2 ST XYZ2, PRIM 0x56):
    - RGB 128, alpha = FTOI0(min(dot, 1) x 128);
    - half-size |qw6 x size x scale / w| clamped to min .. max = 0 .. 3 pixels (x and y apart);
    - ST (0, 0) at centre + half and (1, 1) at centre - half, Q 1; Z is the centre's.
  - The program kicks 70 sprites per buffer.
- **GS state** (`drawSnowSparkles` on the game's state, after Render_B370's clamp edit):
  - effect texture `m_SnowSparkleTextureId[6]` = 68: `gltr`, a 32 x 32 star in alpha;
  - blend mode 21 = 0x49: Cd x As + Cd. The sprite brightens the snow by up to 2x; its colour is not used;
  - alpha test GREATER 0x5C with AFAIL FB_ONLY, so failing pixels still blend: the test only spares Z, which ZMSK
    keeps anyway;
  - ZTST GEQUAL, Z mask on, layer 4, alpha-sort 2, program 4.
- **Twinkle.** On Happiness, d has a length of about 0.2 to 2, so most sprites are faint (alpha 10 to 60). The ones
  whose v lines up with d reach 128. As the camera turns (g) and moves (S), each sprite's dot changes and crosses 0:
  sparkles brighten, fade and pop in and out. Within one tick nothing changes.
- **Measured on the PC (Happiness, lockstep).** Per 300 DrawPatches: 1,100 to 4,200 flagged patches and 120,000 to
  330,000 tries. About half face away and a fifth to a quarter are outside the guard band. 33,000 to 76,000 are
  drawn: 110 to 250 sprites a frame, of which a few dozen are bright.
- **The PC** (host/gfx/sparkles.cpp):
  - cNullBezierMan::DrawPatches calls the DrawPatches hook (`GfxSetPatchDrawHook`);
  - `patchAdded` keeps the 8 x 8 and mixed-with-an-8-edge patches;
  - the program runs on the CPU in float32 in the listing's order [G: PCSX2 / VU rounding makes the exact points
    differ in the last bits, so a PS2 and a PC frame do not have the same points];
  - the sprites are one immediate draw with the PS2's state, tagged with its projection (FX1), so pictures between
    ticks re-project them and they keep the tick's brightness.
  - D3D11 (d3d11backend.cpp `CdPlusC`) blends Cd x (1 + C) as C x DEST_COLOR + Cd, with the shader writing C (As
    or FIX) as the colour. On four routes (the debug-FE Happiness ride, the Snow Jam race, the Metro race, the real
    FE into Snow Jam) the sparkles were the only draws with blend mode 10 or 21. The software back end's GS
    equation was already exact.
