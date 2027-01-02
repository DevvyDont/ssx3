<!-- Published copy of the working note port/RENDERER3D.md (privacy-scrubbed and regenerated): do not edit it here. -->

# The native 3D renderer: design (round P7-design)

*2026-12-03. A written plan, no implementation: round P3 owns host/gfx while this is read. [F] = checked against the
fork's code (matched C, host drafts, the retail asm), the earlier P6 specs, or a host run in scratch; [G] = inferred
or proposed. File references are to the fork (`ssx3/`) unless they start with `notes/` or `tools/`. Inputs:
PORT_LAYER.md (decisions, P7), MODELS.md, TERRAIN.md, VU1.md, TEXTURES.md, VU0_MICRO.md, INVENTORY §3 / §8,
PLATFORM.md plat/gfx, and the 2D renderer as built (host/gfx, STATE_gfx2d).*

## 0. The shape of the design [G]

- **One front end, two back ends, as in 2D.** cD3D11GraphicsMan is cPCGraphicsMan (host/gfx/pcgraphicsman.h) with a
  D3D11 `cGfxBackend`. The 3D slots are implemented in the front end. They do not emit GS packets: they append
  records to the same per-frame `sGfxDrawList`, with the same `mSortState` words and view index, so
  `GfxDrawListSortLikePs2` orders 3D and 2D together exactly as `cPS2DeferManager` would.
- **The game's draw-state words stay the currency.** Game code writes `GrMan->m_pCurrentDrawState->m_bitGroups`
  directly (layer, blend, alpha-sort, program type: `cGame::render`, src/main/ssxapp.cpp:3459-3610;
  `cGame::renderModels`, src/main/game.cpp:50). These are base-class members (`m_pCurrentDrawState` at 0xE84,
  `_EffectTexMap` at 0xF50, `m_SpecularTextureId` at 0xC; include/render/graphicsman.h:141-186) [F], so the host
  class inherits them and the sort keys come out for free.
- **Data is converted once, when it is resolved, into back-end-neutral CPU meshes** (float vertices, 16-bit
  index lists, a material per draw range). The back end makes GPU buffers from them on first use, as it does for
  textures today (`cGfxBackend::CreateTexture`). The software back end can then rasterize 3D for headless frame
  dumps on Linux, and the two back ends can be diffed.
- **The six VU1 programs become HLSL vertex shaders plus a few pixel shaders**, from the equations in VU1.md §5-6
  and TERRAIN.md §5-6. Guard bands, the clippers, ADC bits, double buffering and the MSCAL patching do not survive.
- **CPU-side culling stays game code** (the octree / occluder query, `ClipBoundBox`), so the PC draws the same set
  of objects the PS2 drew.

## 1. The 3D call graph at the seam

**One race frame** (`cGame::render`, src/main/ssxapp.cpp:3459) [F]:

1. `IsRenderReady`; `RenderFullScreenEffects(-1)` (:3464).
2. Per ViewMan view (1, or 2 in split screen):
   - `mViewIndex = i`, `ClearProjTextures`, `SetViewportWindow1`, `SetView1(cam)`;
   - `SetViewportPerspective(fov, 1.0, far)`, then `SkyBox->render()` (:3508);
   - `SetViewportPerspective(fov, near, far)`, then `RenderFullScreenEffects(i)` (:3510; it only records the view's
     screen matrix and scissor, src/render/particle.cpp:10358);
   - the draw-state layer bits, then the frustum query (`FrustumIntersector` over BXNash, OcclusionMan, World);
   - `cGame_renderBuckets`, `CrowdMan2d->renderMarkers`, `cCrowdMan3d_render`, `cMultiParticleMan_render`;
   - `AI->render()` (:3571): the riders (characters, shadows, trails, wake, particles);
   - `cGame_renderModels` (`RenderModel` per visible instance; flags 0xC00, or 0x400 with two views; game.cpp:50);
   - `cGame_renderFogVolumes`, `cGame_renderLightHalos(i)` (lens FX halos);
   - `cGame_renderPatches` (game.cpp:307): `patchLodContext_submitPatch` per patch of the two visibility lists,
     `UpdatePatchesCache` in view 0 only, `patchLodContext_end` → `cBezierMan::DrawPatches`.
3. A 640 x 480 orthographic 2D pass (HUD, menus, script engine), then `DrawFrame`.

**Draw layers** (draw-state word 2 bits 5-9) [F]:

| Layer | Set by |
|---|---|
| 1 | the rider's shadow render-to-texture (src/ai/rider.cpp:4365) |
| 2 | terrain patches (ssxapp.cpp, before `cGame_renderPatches`) |
| 4 | models, the AI, crowds |
| 7 | particles (`RenderParticleEmitter`, particle.cpp:7513; `cStaticEmitter::render1`, graphicsman.cpp:2378), trails (boardtrailfx.cpp:1292) |
| 9 | movies (`iDrawLayer`, scripter/videngine.cpp:46) |
| 24 | 2D |

`cPS2DeferManager_buildDmaChains` (object/railmodifier.cpp:7744-7800) cuts the sorted buckets at
`passSplitTypes` = layers 6 and 9 [F]:
- layers 0-5;
- the **depth-fog** full-screen pass per view;
- layers 6-8;
- **light glow and screen tint** per view;
- layers 9 and up.

So the world is fogged by a post pass, and particles and trails (layer 7) are drawn after it, unfogged.

**Who carries 3D work, and what the host does today.** Rate per race frame and view, unless marked; the counts are
from the code's loops and caps, not measured (§6 S0 measures them).

| Slot / class | Arguments (what matters) | Race | FE char select | Today (host) | Replacing it needs |
|---|---|---|---|---|---|
| `RenderModel` 95 / 96 (no C; draft `tools/.harness/results_host/cPS2GraphicsMan_RenderModel.cpp`) | instance, material block, matrices, opacity, anim mats, tex mat, flags | 1 per visible instance + sky + object nodes (movenode, flagset, flexbridge, debounce...) [G: hundreds] | 0-few | null | mesh cache, host RenderModel (culling, hierarchy, flags, the translucent double draw), chain-3 shader |
| `ClipBoundBox` 93, `GetOutCode` 91, `GetScreenCoord` 92 | box / point, matrix | per instance, per halo | - | INSIDE / constants | real tests against the current matrices (game culling depends on them) |
| `cBezierMan` (`AddPatch` ×N, `DrawPatches`, `UpdatePatchesCache`) | patch record, 4 edge LODs, texture ids, clip | ≤ 900 / 220 / 50 uniform + 75 mixed per frame [F caps, TERRAIN §4] | - | `cNullBezierMan` drops them | patch grids at resolve, terrain shader |
| `DrawCharModel` 99, `GenerateBlendedMatrices` 111 | part header, data, scale, additive | per rider × visible part [G: 6 × ~7] | per shown rider | null; **GenerateBlendedMatrices writes nothing** | MPF conversion, skinning shader, a real blend (other code may read the matrices [G]) |
| `ResolveCharModel` 109, `InitCharModelPart` 110, `RemapModelMaterialId` 108, `PurgeCharModel(s)` 112 / 113 | part, data | load / purge | load | base body only | the character convert / purge hooks |
| `SetIrradiance` 69, `SetLightMats` 68, `cLightMan` (kept PS2 class) | 10-vector block | per rider | 1 fixed set (feridermanager.cpp:465) | stored | the shader's light block |
| shadows: `LockFrameToTexture` 53, `ShadowClearLockTexture` 55, `SetShadowCharMatrices` 101, `DrawCharShadowModel` 100, `RestoreFrameLock` 54, `AddProjectiveTexture` 67 | rider shadow texture, projector | per rider (rider.cpp:4380-4415) | - | null | §5 render targets |
| particles 82-84, snow box 85 / 86, `DrawSphere` 87, `RenderSpline` 75 | emitter / snow-box structs | per emitter, per snow box | attached-emitter FX | null | billboard expansion (§3.6) |
| trails / wake 88-90, `TakeScreenGrab` 61 | ribbon vertices, the 256 x 256 grab | per rider; grab per frame (boardwakefx.cpp:5010) | - | null | immediate triangles, grab copy |
| `CreateGridMesh` 76 → `cGridMesh` | flags, flexible bridges | per object | - | `cNullGridMesh` | dynamic VB |
| `GetMeshQuad` 97 | instance, mesh | flags / bridges / effect links | - | **no output** (gameplay reads it) | read the converted mesh |
| `GetTexel` 58 | texture, u, v | lens FX patch sampler, per rider [G] | - | retail CPU read (S6) | CPU texel copies (§5) |
| `cLensFxMan::sampleZBuffer`, `cFogParticleMan::platformrender` | halo / fog instances | per halo / volume | - | null twins (nullfactories.h) | depth query, fog spheres |
| `cChunkResolve` (kept PS2 class) | stream blocks | streaming | - | fixups run, packets kept | `cD3D11ChunkResolve` (§2) |

**Other frame types [F unless tagged].**
- **FE character select:** `cFERider::render` (src/fe/feridermanager.cpp:397-472) sets a fixed irradiance and its
  own draw layer, then `cAnimModel_render` (`GenerateBlendedMatrices`, `DrawCharModel`) and the attached-emitter
  FX. Outfit changes swap texture pixels (`SetNewTextureData`, TEXTURES §7).
- **Replays** use the same `cGame::render` with replay cameras [G].
- **Split screen** has two views. RenderModel gets 0x400 instead of 0xC00, and only view 0 refreshes the patch
  cache.

## 2. Load-time conversion

**Where the data enters** [F]:
- **World models, instances, patches, images and light pages** arrive as stream blocks. `cWorldCache` hands each
  block to `cChunkResolve::resolve(msg, RID, obj)` (src/world/worldview.cpp:1385):
  - Image / LightPage → `AddTexture` at bind id `RID >> 8` (+ `m_iNumImages` for light pages): already decoded at
    load by P4;
  - Model → `resolveModel` / `resolveModelDma` / `fixupModelMeshes` / `patchSubMeshChain`;
  - Instance → `resolveInstance(Dma)` / `patchInstanceChain`;
  - Patch → the light-page id fix and the spatial hash.
- **Unloading:** before a block is freed, `cWorldCache` calls `unresolve` (slot 4) for every block type, models
  included (src/world/worldcache.cpp:1245), although the PS2 unresolve does nothing for models.
- **Characters** come from MPF archives through `ResolveCharModel` (slot 109), with the matching purges
  `PurgeCharModel` / `PurgeCharModels` (112 / 113).

**Hook points [G, recommended].**
- **`cD3D11ChunkResolve : cPS2ChunkResolve`, made by `cChunkResolve_construct`** (the factory, INVENTORY §8).
  - `resolve`: run the base (the fixups the world and collision code read), then convert Model / Instance / Patch
    blocks into the mesh cache, keyed by the record's address.
  - `unresolve`: drop the cache entry, then run the base.
  - Because the base runs first, the converter walks the already-patched chains, exactly as
    `tools/port/model_convert.py` does after its Python port of `patchSubMeshChain` / `patchInstanceChain`. That
    tool is the verified reference: every world model and MPF part decodes in it.
  - No src/ change: the factory becomes a replaced function (host/replaced_functions.txt), as
    `cGraphicsMan_construct` already is. Today the host keeps the PS2 class (nullfactories.h).
- **Characters:** the host's `ResolveCharModel` calls the base body (as `cNullGraphicsMan` does today), then
  converts the part. `PurgeCharModel(s)` frees it.
- **Threading.** `resolve` runs on the game's loader thread [G: `cGame_load` ran on `cPS2ExecutionMan_runLoaderThread`
  in the S0 probe, §6]. The converter writes CPU-side data only. GPU buffers are created on the render thread at
  first draw, like textures. ID3D11Device is free-threaded, the immediate context is not.

**Vertex formats [G; their sources F per MODELS.md / TERRAIN.md].**

| Kind | Stream 0 (per mesh) | Stream 1 | Notes |
|---|---|---|---|
| World model | position SNORM16x4 (keep the int16; the vertex scale stays in the object matrix, as RenderModel does), UV float2 (4.12 → float), normal SNORM16x4 | instance colour RGBA8 (raw 5551-expanded bytes, 0x80 = 1.0) | shared geometry; one colour buffer per instance; the model's normals are used only when lit |
| Character part | position float3 (bind pose), normal SNORM16x4, UV float2, bone index UINT8 | morph deltas (sparse, per target) | bone = (boneAddr - 0x11) / 4 → the sub-mesh's matrix list → the blended-matrix id |
| Terrain patch | position float3, base UV float2, lightmap UV float2 | normal (shine patches only) | an N x N grid per patch, evaluated at resolve (TERRAIN §3) |
| Particles, trails, wake, snow, splines, grid meshes | the existing `sGfxVertex` (immediate, per frame) | - | built per frame on the CPU, as 2D is |

**Strips to lists** (as model_convert.py does) [F, the extractor's rules]:
- per batch, cut the one GIF strip at the strip lengths;
- every strip triangle (the ADC bit leaves the first two vertices of each piece unkicked) becomes a list
  triangle with alternating winding;
- drop zero-area triangles;
- CullMode NONE: neither the PS2 path nor the extractor culls back faces (VU1 §7).

**Materials to state** (per draw range; MODELS §3) [F for the fields, G for the mapping]:
- `tex0` → texture slot 0, `tex1` → slot 1 (the pass-2 texture). Both are bind ids, so the back end looks textures
  up by id, as the draw list already does.
- **Flags 0x180000 → the blend mode:** draw-state word 0 bits 2-3, then the GS ALPHA preset that
  `writeStateChange` emits; `sGfxRenderState` already carries A / B / C / D / FIX.
- **Flags 0x660000 → the state:**
  - 0x20000: alpha-tested cut-out (preset defer state 2);
  - 0x40000 / 0x60000: depth-sorted translucent (alpha-sort mode 2 with the object's depth key);
  - 0x200000 / 0x600000: the reflection second pass.
- **Context flags 0x60000 (split):** a second draw range over the same vertices: texgen mode from flags bits 6-9,
  `tex1`, context-2 blend.

**Textures.** P4's decode at `AddTexture` covers world images and light pages (the same SHAPE records) [F,
TEXTURES §1]. Open for 3D: the **mip chain** (P4 converts level 0; world images carry 3 mips, TEXTURES §8) and the
TEX1 LOD bias [G].

**Purging** [F for the slots]:
- `unresolve` (world blocks);
- `PurgeMeshData` (107), `PurgeGlobalBuffer` / `PurgeGlobalRGBBuffer` (104 / 106), `loadexecpurge`;
- `PurgeCharModel(s)`;
- `PlatformPurgeTextures` (120).
- The cache must follow them exactly: a stale entry keyed by a reused record address is the main failure mode [G].

**Memory budgets** [F for the disc totals: MODELS §9, TERRAIN §1, `model_convert.py world-list`; G for the bytes].
- **The whole world** at the sizes above:
  - models: 961,614 vertices at ~24 B ≈ 23 MB;
  - instance colours: ≤ 41,113 instances × ~90 vertices × 4 B ≈ 15 MB;
  - patches: 30,644 × 64 vertices × 28 B ≈ 55 MB at 8 x 8.
- **One section** holds 1-500 models (a race section ~1,700-2,300 patches ≈ 4 MB of grid).
- The stream keeps only nearby pages resident, so the GPU footprint follows the game's own (PS2-sized) residency:
  tens of MB at most. No budget logic is needed beyond following resolve / unresolve.

## 3. Draw path per kind

**The draw list grows a mesh record [G].** `sGfxDraw` keeps its triangle form (immediate geometry: 2D, particles,
ribbons). It gains a second form:
- **the mesh reference:** mesh id, draw range, instance colour stream;
- **the shader kind:** world, terrain, character, shadow;
- **an object-constant block index** into a per-frame constant array: the object matrix, the texture matrix, the
  flags word, a light block of 10 float4s (or a bone palette for characters).

The view (`mSortView`, already interned per frame) supplies view × projection. The software back end implements
the same shader kinds in C++, so dumps from both back ends can be compared.

### 3.1 World models and instances (chain 3; VU1 §5, MODELS §4-6)

- **Vertex shader:**
  - p = (snorm(pos), 1); clip = p · (object matrix) · (view) · (projection) (§4);
  - UV by the texgen mode in flags bits 1-4 (pass 1) or 6-9 (pass 2): none / 2x2 + offset on UV / planar on
    position / normal → UV / the sphere map, all with T0..T3 = the texture matrix;
  - colour: lit (flags bit 0): the quadratic `L0 + L1 m.x² + L2 m.y² + L3 m.z² + L4 m.x m.y + L5 m.z m.x + L6 m.y m.z
    + L7 m.x + L8 m.y + L9 m.z` with m = N · n, not renormalised; clamp to 0..255, alpha 128. Unlit: the instance
    colour stream;
  - output colour / 128 = the GS MODULATE factor (it may exceed 1).
- **Light block:** `cIrradiance` is exactly ten quadwords (0xA0; include/render/irradiance.h) [F]. RenderModel's
  `getRealTimeLights` copies one set as 10 qw [F]. So the block is uploaded as-is [G: the vectors' meaning is open,
  VU1 §8].
- **Pixel shader:** texel × colour (MODULATE ×2 convention, raw PS2 alpha), alpha test when the state has one.
- **Fog:** none on the GS (PRIM has no FGE) [F]. Fog is the depth-fog post pass (§5).
- **State:** from the material (§2) and the draw state. Z test GEQUAL on reversed depth (§4); Z write from ZBUF
  (the inherited state).
- **Translucent** instances (opacity < 1) are queued twice, as the draft does: a depth-only pass, then the blend
  with FIX = opacity × 128.
- **Sort:** layer 4, alpha-sort mode 2 with the depth key from `Depth_RM` (the draft: mSortZScale = 1023 / 40000)
  for depth-sorted materials.
- **Culling:** game-side, the octree query plus RenderModel's own `ClipBoundBox`. The host RenderModel keeps the
  box test (and drops the guard-band retest: hardware clipping). The flags 0x20 clip bit becomes meaningless.
  *S1 correction [F, measured]:* both of `cGame_renderModels`' flag sets (0xC00, 0x400) carry 0x400, which skips
  RenderModel's box test. So world instances are culled only by the octree query. That query also sets 0x20
  (0xC20) on instances in its crossing list. The race measured 0 RenderModel culls; see "S1 results".
- **Host RenderModel** = the draft's control flow with the DMA replaced by draw records:
  - the mesh hierarchy (local × parent, anim matrices, `DeformMeshMatrix`);
  - model flags 2 (view-dependent reflection matrix) and 8 (every context depth-sorted);
  - the lit / prelit chain choice (instance flag 0x4000);
  - the preset states for caller flag 0x800.

### 3.2 Terrain patches (chains 1 / 2; TERRAIN §3-6)

- **Tessellation [G, recommended]:** one fixed N x N grid per patch, built at resolve (N = 8, the PS2's best LOD).
  - Every patch uses the same N, so neighbours share edge vertices and no stitching is needed. The PS2's mixed
    patches exist only for its VU budget.
  - Raise N, or move to hull / domain shaders with per-edge factors, later (§6 S8).
  - `AddPatch` keeps the game's own frustum, occluder and section decisions. `DrawPatches` draws the frame's list
    (cap 1,245 patches; at 8 x 8, ~122k triangles).
- **One pass instead of two or three:**

      base = tex0(uv); lm = tex1(lmuv, clamp)
      c = max(0, base.rgb - lm.rgb) * (lm.a * 255 / 128)            // ALPHA_2 mode 8
      c += shine(uv_s) * a_after_lightmap                          // flag 0x600000 only; uv_s = (M_shine (n, 1)).xy
      c -= projector terms (rider shadows, §5)

  - Computing everything in one shader avoids the PS2's dependence on the frame-buffer alpha (the shine pass blends
    with Ad, which an RGBA8 target cannot scale by 255/128) [G].
- **State:** base CLAMP from flags 0x180000, opaque, no vertex colour, no fog, no back-face culling.
- **Sort:** layer 2 opaque. The PS2's per-(base, light page) bucketing is only batching.
- **Open:** TERRAIN §10's Z-write state and word 2 bits (they matter for S2); the shine matrix's exact rotations
  (`DrawPatches`, F in TERRAIN §6). (Both closed: S2, and the shine in round V1.)

### 3.3 Characters (chain 6; VU1 §6, MODELS §7)

- **Palette:** `GenerateBlendedMatrices` output, one matrix per blended entry. The host must really compute it: the
  VU0 math is game code and other systems read the result [G: check the readers in S4].
- **Vertex shader:**
  - c = p · B[bone] · view · projection; m = R[bone] n (rotation rows);
  - colour = the §3.1 quadratic with the ×255 vectors (characters reach 2× world brightness), clamp, ftoi0;
  - morph targets (chunk flag 0x100) added on the CPU before skinning (round Q1: faces, finger poses, board flex).
- **Pixel shader:** MODULATE.
- **Environment pass (TFX HIGHLIGHT2, the rider's spec texture on context 2):** a second draw of the same vertices
  with UV = ((X_k E) n).xy + 0.5 and its own blend.
- **Shadow mesh (`_Shdw`, program 7):** constant colour into the shadow render target (§5).
- **Behaviour change accepted (VU1 §7):** the PS2 drops whole triangles at the guard band; the PC clips them.
- **Sort:** program type 6 / 7 within layer 4 (`GfxPs2SortKey` already ranks them).

### 3.4 Sky, grid meshes, splines, `DrawSphere`

- **Sky:** a `RenderModel` under its own near plane (1.0). The per-draw view index already carries a different
  projection [F: SetViewportPerspective twice per view].
- **Grid meshes (flags, bridges):** a dynamic VB updated by `cGridMesh::Update`, drawn with the chain-3 shader.
- **Splines / spheres:** debug and effect lines, as immediate geometry.

### 3.5 Trails and the board wake (chain 3 0x3A00 / 0x3A08)

- The EE builds the ribbon vertices (V4-32) on the CPU [F, VU1 §3]. The host emits them as immediate triangles in
  layer 7.
- ~~The wake samples the 256 x 256 screen grab (§5).~~ Corrected in round S6: the wake is drawn with the "wake"
  effect texture (`_EffectTexMap[56]`). The screen grab belongs to `cTransitionMan` (FE transitions).
- 0x3A00's output is decoded (VU1 §9). Trails and the wake are done in round S6 ("S6 results").

### 3.6 Particles and the snow box (chains 4 / 5)

- The emitters and the snow-box data are game structs (`tParticleEmitter`, `cDynamicEmitter`, `tSnowBoxData`).
  The EE side (render/particle.cpp) packs per-particle data (V4-8 for dynamic emitters).
- **Plan [G]:** expand each particle into a camera-facing quad on the CPU, in layer 7, unfogged (after the
  depth-fog split).
- Chain 4 is decoded in round S6 (VU1 §9): one screen-aligned sprite per particle, with no rotation. Chain 5 (the
  snow box) is not decoded; ARA1 never calls it.

### 3.7 What stays game-side

- Visibility: the octree, the occluders, the section and hull-page checks.
- LOD choice: `cAnimModel_addModelPartLOD`; patch LOD is dropped.
- Animation, the bone hierarchy and the blended matrices (VU0 math, already C).
- The light rig (`cLightMan`, `cIrradiance` sums).
- The lens-FX sampling logic.

The renderer only answers the slots.

## 4. Matrices and views

**PS2 [F: `SetViewportPerspective`, render/particle.cpp:3297-3432; `computeMatrices`, :6922].**
- Row vectors (p' = p M). `mCurrentView` is world → camera, with the camera looking down +z (the projection's w =
  view z).
- **`mScreenMatrix` (2D-style paths, 1/16 pixel):**
  - x = 16 (sx x + (w/2 + x0) z) + offX · z, with sx = (w/2) / tan(fov), so `fov` is the horizontal half-angle;
  - y likewise with -sy, sy = sx · (448 · 4/3 / 640): the PS2's non-square pixels;
  - offX = 32768 - 8 · 640, offY = 32768 - 8 · 448: the screen is centred in the GS's 4096-pixel space;
  - z = zA z + zB, with zA = -Z·n / (f - n) and zB = -f zA + mZBias, where Z = 2^24 - 1 (24-bit Z).
  - So **GS depth = Z · n (f/z - 1) / (f - n): Z at the near plane, 0 at the far plane. Reversed Z, ZTST GEQUAL.**
- **`mViewProj`:** GL-style: px = 1 / tan(fov), py = px · aspect · (w / h); z' = (f + n)/(f - n) z - 2fn/(f - n); w' = z.
- **The guard band (what the VU programs get as qw 0-5):**
  - `mView` = mViewProj with x, y scaled by w / gw and h / gh, where gw = 2048 - 2|cx| (cx = the viewport centre's
    offset from the screen centre). So ±1 is the edge of the GS's 2048-pixel drawing window;
  - scale = (gw / 2, -gh / 2, -8388467.5); offset = (cx + 2047.5, cy + 2047.5, 8388467.5 + mZBias);
  - `mGuardBandMatrix = mWorld · mView`, `mNetMatrix = mWorld · mViewProj`.
- **Half a pixel:** the VU path places x at **2047.5** + ..., the screen-matrix path at **2048**. 3D vertices land
  half a pixel up-left of where the 2D convention puts the same clip position [F for the constants; G that the GS
  then samples pixel i at i].

**D3D11 equivalent [G].**
- **Clip** = p · object · `mCurrentView` · P, with P = `mViewProj` (x, y unchanged) and its depth column replaced
  by reversed [0, 1]:

      z_clip = n (f - z) / (f - n),   w_clip = z        // = the GS depth / Z, before mZBias

  So depth is 1 at near and 0 at far:
  - D32_FLOAT, cleared to 0;
  - DepthFunc GREATER_EQUAL (GEQUAL);
  - `SetViewportZBias` → add mZBias / Z to z_clip / w (a per-view constant).
  - This is the modern reversed-Z setup, so precision improves for free.
- **Y:** D3D NDC y is up, the PS2's screen y is down. `mViewProj` keeps view y up and the PS2 flips it in the
  scale (-gh/2), so the D3D viewport transform matches without a flip.
- **Viewport:** the game's viewport window (x0, y0, w, h) in 640 x 448 units, scaled to the back buffer.
- **Half-pixel:** the draw list's convention is the GS's (pixel i sampled at i; the D3D back end adds +0.5). 3D
  vertices enter the list with the VU path's -0.5, so they reach D3D unshifted. Both paths then cover the pixels
  the GS covered.
  - **2D texture boxes:** a quad from x0 to x1 shows its texture from x0 - 0.5 to x1 - 0.5 (GS pixels), on the PS2
    and on both back ends. A box mapped edge to edge loses its last half pixel at the right and bottom. The game's
    own 2D keeps that cut (classic). Host-made quads that must show a whole box move their region of the map
    (positions and texture alike) by half a GS pixel (host/gfx/prompts.cpp `StripScales`, round P2; INPUT.md "Whole
    pictures").
- **HLSL:** row-major constant matrices and `mul(p, M)`, so no transposes anywhere.
- **Widescreen / resolution independence (S8) [G]:**
  - render at the window size, with the projection from the window's aspect (Hor+: keep py and lower px, i.e. a wider horizontal angle);
  - the PS2's display-format aspect adjust (`mfXAspectAdjust` / `mfYAspectAdjust` for formats 0-2) is a precedent;
  - **game culling must see the wider frustum.** RenderModel's `ClipBoundBox` uses mNetMatrix, so it follows. The
    octree query box in `cGame::render` is built from the camera axes (ssxapp.cpp:3525-3567) and may cut objects at
    the new edges.
  - The 2D pass stays 640 x 448 / 480 logical, scaled and pillarboxed.

## 5. Render targets [F for the PS2 side (TEXTURES §7, the cited code); G for the PC side]

| Effect | PS2 | PC |
|---|---|---|
| Rider shadow | per rider, a locked PSMCT16 texture; layer 1; `LockFrameToTexture`, `ShadowClearLockTexture` (one-pixel border), `SetShadowCharMatrices` + `DrawCharShadowModel` (program 7, constant colour), `RestoreFrameLock`; then `AddShadow` → `AddProjectiveTexture` (rider.cpp:4380-4415) | an R8 (or RGBA8) target per rider, drawn first in the frame; projectors as a per-frame list (cleared by `ClearProjTextures`) that the terrain shader subtracts (TERRAIN §6 projector pass: mode 8) [G: whether models receive it is open] |
| Board-wake screen grab | `CreateScreenGrabTexture(256, 256)`, `TakeScreenGrab` draws the display buffer into it as a sprite (particle.cpp:6347; boardwakefx.cpp:4728 / 5010) | `CopySubresourceRegion` or a downsampling draw of the current colour target into a 256 x 256 texture at the point the grab is queued in the draw order |
| Depth fog | at the layer-6 split: a 256-entry table (16 x 16 image) applied to the Z buffer as a CLUT lookup into the frame (`queueDepthFogPass`, graphicsman.cpp:702) | a full-screen pass reading the depth SRV through the same 256-entry table (a 1D texture), blended as the PS2 pass blends [G: the blend and the Z → index mapping are not checked] |
| Light glow | at the layer-9 split: downsample into the Z-buffer area, grey-subtract, blur, composite at three levels (`queueLightGlowPass`, graphicsman.cpp:1289) | a bloom chain on half / quarter targets with the same parameters (`cLightGlow_m_*`) |
| Screen tint | at the layer-9 split (`queueScreenTintPass`, render/lightman.cpp:1735) | a full-screen blend |
| Display copy | `flipDisplayBuffers` brightness (already modelled: `sGfxDrawList::mPresent`) | the final pass |
| Lens halos | `cPS2LensFxMan::sampleZBuffer` reads GS depth back | an occlusion query, or a sampled depth read one frame late |
| `GetTexel` | CPU copy of ARGB8888 / INDEX8S / INDEX4S, 2 x 2 bilinear, /255 | decode from the game's own pixel pointer (`cNullGraphicsMan::sTexture::mData` keeps it) with the retail formula (TEXTURES §6) |

**The colour target** must keep the GS's 0..255 values with 0x80 = 1.0: RGBA8 storing the raw bytes, with the
shaders and blends working in GS units (÷128). The PS2's ALPHA equations need FIX = 0x80 → 1.0 mapped to a blend
factor (D3D11 BLEND_FACTOR) [G].

## 6. Staged plan

**Reaching a race headless (probed this round, scratch only) [F].**
- **The debug front end exists and is complete.** `cSSXApp::startFELoad` builds `cDebugFE` instead of `cRealFE`
  when `UseRealFE` is 0 (src/main/ssxapp.cpp:1001). Retail sets it to 1 in the constructor, and only one FE path
  (`cFECustom::getNextState`, src/fe/fereal.cpp:285) clears it.
  - Its race-setup screen (`cDebugMenuScreen::update`, src/main/loadscreens.cpp:488) launches a race on input 101
    (Start).
  - Defaults: Quick Play, Free Ride, track ARA1, Allegra, 0 AI riders.
- **What the probe did:** a scratch host build (`host_build.py --host-dir` + `--patch-dir`) with:
  - `SSX3_DEBUGFE=1`: a two-line HOST branch in `startFELoad`;
  - `SSX3_PAD_SCRIPT="1300-1306:8"`: Start held for pad reads 1300-1306, in `plat/pad.c`'s `scePadRead`.
- **Results:**
  - the debug FE's screen rendered through the 2D renderer (frame 1,440, "press <start> to play");
  - the Start press reached `cGame_load`;
  - the run then crashed on the loader thread: `cGame_load` → `cSSXScriptEngine_Load` →
    `SyncLoadScriptBank` → `cDataManager_AttachData`, fault address 0x110. Probably a null instance from
    `GetEmptyInstance`, or the manager's vptr-at-+0xC callbacks on the host [G].
- **No race has run on the host yet**, so the race rates in §1 are from the code.
- **Recommendation: this route.**
  - It is one button press, independent of FE layout, and it picks track, mode, rider and AI count from a menu
    that the same pad script can drive.
  - The real FE needs a long input sequence through menus and movies, and changes with save state.
  - `-track` only fills `CommandLineTrack`, which no C reads [G: the asm was not searched].
  - Land it as a host option: `SSX3_DEBUGFE` (preferably at a host seam, else a HOST branch through
    `full_check`), plus `SSX3_PAD_SCRIPT` in plat/pad.c (later the input source of P5's `cPCPadDevice`).

**Verification tools.**
- Frame dumps from both back ends (software on Linux, D3D11 on Windows) of the same scripted run and frame number.
- `tools/port/terrain_convert.py` / `model_convert.py` renders from the same eye (the camera matrix logged with
  the dump).
- The reference PCSX2 screenshots for the look.
- The slot log (`SSX3_GFX_LOG`) for rates.
- A scene-capture switch: dump the frame's draw list as text (`SSX3_GFX_TRACE` exists for 2D).

| Stage | Work | Done when | Headless check |
|---|---|---|---|
| S0 Race boot | `SSX3_DEBUGFE` + `SSX3_PAD_SCRIPT`; fix crashes BOOT.md-style (first: `cDataManager_AttachData`) | a Free Ride on ARA1 idles 10 min (soak), null 3D | soak stats; slot counts per race frame (fills §1) |
| S1 3D plumbing | mesh records in the draw list, the per-view projection (§4), real `ClipBoundBox` / `GetOutCode` / `GetScreenCoord`; debug boxes per `RenderModel` and `AddPatch` | boxes line up with the terrain / extractor render of the same camera | dump vs `terrain_convert.py --eye` outline |
| S2 Terrain | `cD3D11BezierMan` (replaces `cNullBezierMan`); grids at resolve; one-pass base + lightmap shader | the ARA1 start frame shows lit terrain; per-pixel diff vs the extractor's `persp` render within tolerance | both back ends + extractor |
| S3 World models | `cD3D11ChunkResolve`, mesh cache, host RenderModel (pass 1, unlit / prelit, materials, alpha test, blend, translucency), sky; `GetMeshQuad` from the cache | objects and sky at the start line; `model_convert.py section` matches placement | dumps; cache counts follow resolve / unresolve over a 10-min run (no leaks) |
| S4 Characters | MPF conversion, real `GenerateBlendedMatrices`, skinning, the irradiance quadratic, the env pass | the rider in the start frame; the debug FE → FE char select via the real FE once P5 exists | dumps; matrices compared against the PS2 build's VU0 math (vu0_equiv) |
| S5 Model extras | pass 2 (texgen, sphere map, reflection), lit models, flag 8 sorting, animated meshes, grid meshes | reflective materials and flags look right vs PCSX2 | dump + user screenshot |
| S6 Effects geometry | particles, snow box, trails, wake, splines | effects present in layer 7 | dumps (shapes approximate until chains 4 / 5 are decoded). **Done 2026-12-03** except the snow box and splines ("S6 results") |
| S7 Render targets | rider shadows + projectors, screen grab, depth fog, glow, tint, halo occlusion, `GetTexel` | a race frame matches PCSX2 by eye; lens-FX tint changes under trees | dumps of each pass alone (debug switch) |
| S8 PC features | window-size rendering, Hor+ widescreen and culling, MSAA, terrain N > 8 or GPU tessellation, batching / instancing | 1080p and 16:9 without culling holes; a full race at 60 Hz | Windows run; frame times logged |

**Order.**
- S0 first: every later check needs a race.
- Terrain before models: it is self-contained (records only, no DMA) and has the strongest reference.
- S4 can start on the debug FE's race as soon as S3's view setup works.

## 7. Risks and open questions

The visible gaps still open are in one ranked list, VISUAL_GAPS.md (round V1); the lists below are history.

1. **The race boot is untried territory** (S0). BOOT.md took dozens of crashes (numbered past 37) to reach the title. The in-game path
   (streaming, AI, physics, audio banks, scripts) has never run on the host. Everything from S1 on waits for it.
2. **RenderModel has no C** (asm only). The host version follows a 600-line draft that no build has checked.
   Mitigation: S3 compares instance placement with the extractor, which shares nothing with the draft.
3. **VU1 §8 items that block stages:**
   - chains 4 / 5 GIF output (S6 exactness);
   - chain 6's shadow program, the morph trigger, the pre / post-concatenation normal rows, the 0x1150 caller and
     the `tLightMats` → ten-vector packing (S4 lighting exactness);
   - the ribbon program 0x3A00 (S6).
   Not blocking: the clippers (hardware clipping replaces them).
4. **TERRAIN §10 items:**
   - the Z-write state patches inherit, and draw-state word 2 bits 5-9 (S2);
   - ~~snow sparkles (flag 0x800000, chain 4) (S6).~~ Done in round G1 (TERRAIN.md §11).
   "How the frame is fogged" is now answered: the depth-fog post pass at the layer-6 split. Its table → colour
   mapping and blend are still open (S7).
5. **Null stubs with gameplay effects:**
   - `GenerateBlendedMatrices` (no output), `GetMeshQuad` (no output), `ClipBoundBox` (always inside) and
     `GetTexel` (white) feed game logic: attachments, flags and bridges, culling, the rider tint.
   - S1 / S3 / S4 / S7 must fix them in the null renderer too, or headless runs diverge from the PS2's.
6. **Cache staleness:** records live in stream memory that is reused. The cache must key on address and follow
   every unresolve and purge slot. A check: an assertion that a cached record's RID still matches at draw time.
7. **Colour and alpha units:**
   - 0x80 = 1.0 everywhere, with MODULATE ×2, alpha above 0x80, COLCLAMP, and the shine's destination alpha;
   - the one-pass terrain shader avoids the destination-alpha case;
   - blends using Ad elsewhere need the raw byte in the target (round V1: VISUAL_GAPS.md #2).
8. **Threading:** conversion on the loader thread versus D3D11's single-threaded immediate context. CPU-side
   meshes and render-thread upload avoid it. The Linux host's EE-baton scheduler already serialises the game
   threads [F, BOOT.md].
9. **Look differences accepted:**
   - hardware clipping instead of whole-triangle drops at the guard band (characters);
   - uniform terrain LOD instead of the PS2's 4 / 6 / 8 rings (denser, and closer to the collision surface: TERRAIN §7);
   - perspective-correct everything.
10. **Widescreen culling:** the octree query box (ssxapp.cpp:3525-3567) and the occluder volumes were tuned for
    4:3. S8 must check for pop-in at the screen edges.
11. **Open, not blocking:**
    - model flag bit 0 and context flag bit 0 (MODELS §10);
    - who reads the blended matrices besides the renderer;
    - whether models receive projector shadows;
    - the mip / LOD bias policy;
    - the software back end's speed on full 3D frames (it rasterizes only the frames it dumps).

## S1 results (round S1, 2026-12-03)

**What landed** (one host patch, host/gfx; the src side is fork b8093fc3):
- **Views and projection in `cNullGraphicsMan`.** The null renderer gets them too.
  - `SetViewportPerspective` / `Orthographic`, `SetViewportZBias` and `computeMatrices` follow the PS2 C
    (particle.cpp). That includes `fSinCos` for the screen matrix, `tanf` for `mViewProj`, the TV-format aspect
    clamp and the TV band in `SetViewportWindow`.
  - The state is held per viewport and pushed / popped with it. The view setters and `PopView` invalidate the
    derived matrices, as the PS2 does.
  - `GetNetMatrix`, `GetOutCode`, `GetScreenCoord` and `ClipBoundBox` (`Vu0ClipBox`) are real.
  - The 2D pixel `mScreen` path is unchanged.
- **3D records in the draw list (`sGfxRecord`).** A record is a 0-vertex draw that goes through the PS2 sort.
  - It carries its view: world to list clip = `mNetMatrix` · K, where K is `mScreenScale` / `mScreenOffset` taken
    to the list's (-1..1, 1..-1, 0 near..1 far). The views are interned per frame.
  - Model records hold RenderModel's instance, BMat, instance box, clip result, flags and opacity. They sort as a
    chain-3 record of the current draw state. Model flag 8 sends the record to layer 7 with Z writes off. Model
    flag 8, or opacity below 1, depth-sorts it by `Depth_RM`.
  - Patch records hold `m_RID`, the box, the 16 power-basis vectors, the edge LODs, the corner UVs, the lightmap
    rectangle, `m_sTextures` and the PS2 queue (4x4 900, 6x6 220, 8x8 50, mixed 75; `m_DisablePatches` honoured).
    That is everything S2's `cD3D11BezierMan` needs to build a grid. `mSource` still points at the `tPatchRecord`.
- **Debug switches.**
  - `SSX3_GFX_BOXES=1`: both back ends draw the records as wireframes (`GfxRecordWireframe`).
    - Models: the box, green inside, yellow crossing, orange at the guard band.
    - Patches: the four edge curves plus the two middle iso-lines. Red is 8x8, green 6x6, blue 4x4, magenta mixed.
    - The software back end rasterizes the lines; D3D11 draws them as a LINELIST.
  - `SSX3_GFX_STATS=N`: RenderModel, AddPatch, ClipBoundBox and GetOutCode counts per frame.
  - With `SSX3_FRAME_DIR`, every dumped frame that has records also gets `frame_N.txt`: each view's camera, inputs
    and derived matrices, plus each record.
  - A default run writes nothing extra.
- **Tools.**
  - `terrain_convert.py camera --camera FRAME.txt[:view]` recomputes the PS2 matrices in float32.
  - `draw --camera FRAME.txt --overlay FRAME.png` renders that frame's own patches from its camera and scores the
    host's patch lines against the extractor's edges.

**Why S0b saw AddPatch at 0.01 per frame.** The rider standing still was not the cause. `cGame::render` builds its
frustum (VFIntersect / GFIntersect) and the octree query box from `GetNetMatrix`, and the null version returned the
bare view. Two more fixes came with it:
- The race camera's `sCam_22B008` view (ssxapp.cpp) needed the host layout's vptr pad (fork b8093fc3). Without it
  the camera's fov read as 6e-39.
- That also lets the free-ride rider move: frames 2300+ show 27-49 MPH.

**Verification** (Linux and Win32; frames in round S1's scratch):
- **Matrices.** 66 views on Linux and 50 on Win32 match the PS2 formulas with 0 ulp in every element: screen
  matrix, viewproj, guard view, net, screenworld, guard band, the clip vectors and the list clip. The views cover
  the intro (TV format 1, letterbox 0 56 640 336, fov 0.785 / 0.611 / 0.524, near 1 and 30) and the race (format 0,
  fov 0.754).
- **Patches, race start (frame 2300).** 100% of the host's patch-line pixels are within 1 px of the extractor's patch
  edges, from the same logged camera, on Linux software, Win32 D3D11 and Win32 software (same frame, tee).
  - The other way, 87% of the extractor's edge pixels are within 1 px of a host line. The rest are covered by model
    boxes drawn later.
  - D3D11 vs software: mean |diff| 2.5. Line rules differ, and 90% of patch-line pixels are identical.
- **Models.** 247 of 248 records sit at the position and box of the disc instance with the same RID, which is where
  `model_convert.py section` places it. The exception is RID 0xa, the rider's instance.
  - Two frames later, one more record (dd07) is about 2e5 away. It is probably a moving object.
  - model_convert's meshes fit inside the instance box for 64% of instances. Median overshoot 0.0005-0.4 units, worst
    2.4x the box. That is a note for S3's mesh hierarchy, not a host error.
- **Per frame, Linux race (SSX3_GFX_STATS=300, frames 1650-5250, riding):**
  - RenderModel: 25-175 calls, all drawn. Every call has 0x400, so RenderModel's own box test never ran.
  - AddPatch: 40-183 calls. 2-85% are 4x4 (the share varies with the course), 0.3-11 are 8x8, 6-18 mixed, and
    41-95% sit on the crossing list. No queue overflowed.
  - ClipBoundBox (every caller): about 0-1.6 inside, 1.3-17.5 outside, 1-7 crossing.
  - GetOutCode: 1-4 calls, mostly off screen (halos and the sun).

**Game logic beyond `mIsOnScreen`** [F, reviewed]:
- `ClipBoundBox` / `GetOutCode` / `GetScreenCoord` feed only render decisions:
  - RenderModel; the move, dead-fade and spline nodes; static emitters; the halo / lens-flare / wake `mbOnScreen`;
    `objectinterface`;
  - the update-time skips of off-screen visual objects: `cFlagSet::update`, `cFlexBridgeNode::updateGrid`,
    `cConveyorNode::update`, `cMultiSplineModifier::postUpdate`, occlusion curtains. These now behave as on the PS2.
- `cRider::mIsOnScreen` gates `renderBody`, `renderLights`, `renderShadow`, the wake and the attached emitters.
  `cRider_IsRiderOnScreen` has no caller in src or asm.
- Nothing in the race state (physics, AI, timing) reads them.

**For S2:**
- Build the grids from the patch record: `mCoeff`, `mEdgeLods`, `mUV`, `mMapScale` and `mTextures` (base image,
  light page).
- Draw in the record's view, `sGfxDrawList::mViews[mView].mClip`, which is already in list clip space. That is
  reversed Z: 1 at near, as §4's D3D11 mapping.
- Sort words come from the record's draw (chain 1 / 2, textures in word 4).
- The extractor check is ready: `terrain_convert.py draw --camera ... --overlay ...` (switch the score to filled
  pixels once real geometry draws).

**Risks:**
- The race timing follows the wall clock. Two runs of the same build diverge slightly (camera bits at frame 2300),
  so cross-run comparisons must use the frame's own `frame_N.txt`. The tee compares back ends within one run.
- Records are built on every frame even without `SSX3_GFX_BOXES` (about 400 per frame at 0.4 KB each).
- `fSinCos` and Python's `sin` agree to the bit on all 66 views, but that is not guaranteed for every FOV. The check
  would show a 1-ulp `screenmatrix` difference.


## S2 results (round S2, 2026-12-03)

**What landed** (one host patch, host/gfx plus one line in host/replaced_functions.txt; no src change):
- **`cPCBezierMan`** (host/gfx/bezierman.*), made by `cBezierMan_construct` (moved from nullfactories.cpp;
  `SSX3_GFX=null` still makes `cNullBezierMan`). It queues patches as the PS2 does and owns the terrain grids:
  - an 8 x 8 grid per patch (`sGfxPatchGrid`: position, base UV, lightmap UV), evaluated as `cBezierCache` does
    (TERRAIN §3: float32 basis at step 0.14285715, VU lane order);
  - built when the stream **resolves** the patch and retired when it **unresolves** it, through
    **`cPCChunkResolve`** (host/gfx/chunkresolve.*): the factory `cChunkResolve_construct` is now a replaced function;
    `resolve` runs `cPS2ChunkResolve::resolve` first, `unresolve` tells the renderer first. S3 adds models there.
  - Cached by RID with the record address checked (a moved record is rebuilt: "stale"); a patch drawn with no grid
    gets one at `AddPatch` ("late"). Retired grids are freed at the end of the frame (the frame's records may still
    point at them). `SSX3_GFX_STATS` logs the counts.
  - **Welding:** neighbours evaluate a shared edge from their own coefficients, so the float32 points differ in the
    last bits, and the rasterized edges left pin-holes (2 pixels in a race frame, both back ends; the extractor, in
    doubles with inclusive edges, had none). Each new grid's 28 boundary vertices now snap to a cached grid's boundary
    point within `SSX3_GFX_WELD` cm (default 2; 0 = off), reference-counted until every user is unresolved.
- **Records:** a patch record carries its grid (`mGrid`) and `mZWrite`. Its sort words are now the state
  `Render_B370` pushes (layer 2, opaque, ZTST GEQUAL, AREF 0x14, blend 8 for context 2, CLAMP_2 both) with
  `emitUniformPatch`'s CLAMP_1 bits from flags 0x180000. `frame_N.txt` patch lines add `state w0 w1 w2 grid 0|1`.
- **The one-pass terrain shader** (`GfxTerrainShade`, software; `TerrainVs` / `TerrainPs`, D3D11):
  c = clamp(max(0, base - lm) * lm.a >> 7) per channel, frame alpha = lm.a; base CLAMP from flags 0x180000, the light
  page clamped, both bilinear at level 0; opaque, ZTST GEQUAL, Z writes as inherited (on), the draw's scissor, no
  back-face culling, no fog, no vertex colour. Missing textures: base black, light page neutral (0, 0, 0, 0x80).
  - D3D11: the frame's grids go into one dynamic vertex buffer; one immutable index list (294 indices, chain 1's
    diagonal); one `DrawIndexed` per patch; the record's view (`sGfxView::mClip`) in a constant buffer.
  - **Reversed Z for the whole D3D11 back end:** depth = 1 - z / w (the GS's own sense), D32_FLOAT cleared to 0,
    GEQUAL = GREATER_EQUAL. The software back end already used that sense.
- **Shine (flag 0x600000): left out.** `Render_B370` gives the rotations in full (TERRAIN §6), but the base matrix
  `cPS2BezierMan_shineBaseMatrix` is BSS whose writer is unknown, and there is no reference render of the pass.
  (Round V1 found the writer, the static initializer, and draws the shine: "V1 results".)
- **Switches:** `SSX3_GFX_BOXES` = 1 (both), `models`, `patches`; `SSX3_GFX_TERRAIN=0` (no fill); `SSX3_GFX_2D=0`
  (no immediate draws: the HUD leaves the frame, so the terrain is judged alone); `SSX3_GFX_WELD=cm`.
- **Tools:** `terrain_convert.py draw --camera F.txt --overlay F.png --fill` scores filled pixels: max |dR, dG, dB|
  over the pixels the extractor's own patches cover (mean, median, p95, max, share within 8 / 16 / 32) and writes a
  ×4 difference image.

**Verification** (frames, logs and diffs in round S2's scratch; the race recipe, riding with `,1400-+36000:ly=-1`):
- **Against the extractor** (`draw --camera --overlay --fill`, lod 8, the frame's own camera, `SSX3_GFX_2D=0`):
  max |dR, dG, dB| over the 223k-287k pixels the extractor's patches cover.

  | Frame | Back end | Mean | p95 | Within 8 | Within 16 |
  |---|---|---|---|---|---|
  | 2300 (start) | Linux software | 1.26 | 3 | 99.62% | 99.99% |
  | 2300 | Win32 D3D11 / tee software | 1.22 / 1.22 | 3 | 99.64% | 99.98% |
  | 2800, 2900 | D3D11, Linux software | 0.78, 0.74 | 2 | 100% | 100% |
  | 3000, 3700 (riding, welded) | D3D11 | 0.75, 1.08 | 1, 3 | 99.98%, 99.51% | 100%, 99.96% |
  | 3500, 4700 (riding, welded) | Linux software | 0.70, 0.87 | 1, 2 | 99.97%, 99.98% | 100% |

  The rest is texture-sampling noise (level 0, no mips) with no structure. The few pixels off by more than 32 are
  silhouette pixels against the unfilled sky, and (frame 2300 of one run, 28 px) a far sliver the extractor draws
  because it has no far plane, while both back ends clip there as the PS2 does.
- **D3D11 against the software back end** (the tee, same draw lists): mean 0.06-0.2, 99% within 1, p99.9 2-6.
- **No cracks:** isolated black pixels (all four neighbours drawn) in the race frames: 10 in 49 Linux frames without
  welding (`SSX3_GFX_WELD=0`); 0 in 49 Linux, 24 D3D11 and 24 tee-software frames with it. Welds: up to 61,758 snapped
  vertices, the largest 1.28 cm (the data's own small gaps; float noise is below 0.02 cm).
- **The cache follows the stream** (two 10-minute runs, Linux and Win32): 3,278 grids built at resolve during the
  load, then one section change while riding: 4,240 built, 3,041 freed, 1,199 cached. 0 built at AddPatch, 0 stale, 0
  unresolves without a grid. Linux RSS flat at 47.1-47.2 MB from minute 2 to minute 10.
  - **The ride lasts about 90 s, not 10 minutes:** at about frame 6,600 the scripted Free Ride reaches its end and the
    game shows the MComm message center ("How do I open up other peaks?"), with no 3D after that. Cross presses did
    not return to the slope. A 10-minute riding soak needs the FE driven past that screen (or a longer event).
- **Frame time, Windows (hidden window, 600-frame means while riding):** 58-60 frames/s with vsync, Present
  2.0-2.5 ms mean (max 7-12 ms, one 21 ms), Draw (CPU, the whole list) 0.04-0.12 ms mean, under 1.7 ms max, 43-145
  patches filled per frame (up to 224 in one frame).
- **trap_check** 0 (Linux and Win32), **cc_check** 0 fatal; `terrain_convert.py --selftest` passes.
- **TERRAIN §10:** Z writes are on (ZMSK clear in all 1,507 logged patch records); word 2 bits 5-9 are the layer, 2.

**For S3:**
- `cPCChunkResolve` is the hook for models and instances (resolve after the base, unresolve before it). Free GPU or
  CPU meshes at the end of the frame, as the grids are, since the frame's records may still point at them.
- Textures: world images and light pages already arrive through `AddTexture` / `RemoveTexture` at resolve. Level 0
  only: distant terrain shimmers (moire on slopes); the mip chain (TEXTURES §8) is the next visual fix.
- `bindKind` in the D3D11 back end switches pipelines per draw kind; a model kind slots in beside the terrain one.
- `SSX3_GFX_2D=0` and `--fill` make any 3D kind checkable against an extractor render.

**Risks:**
- Welding changes the PS2 geometry by at most `SSX3_GFX_WELD` (2 cm) at patch borders; two unrelated surfaces
  within 2 cm of each other would be pulled together there.
- Grids are 8 x 8 everywhere (denser than the PS2's 4 x 4 far rings): about 1.9 KB per resolved patch (6 MB at the
  3,278-patch peak) on the host heap, and a terrain vertex buffer of up to ~1,245 x 64 vertices per frame.
- Shine is missing on 3,895 patches (icy glints), and rider shadows (projectors) wait for S7.

## S3 results (round S3, 2026-12-03)

World models, the sky and mip chains, on both back ends (patch `s3-host-gfx.patch`, host/gfx only; fork 29389ae5).

**What landed:**
- **The model cache** (`host/gfx/modelcache.*`, `cPCModelCache`). `cPCChunkResolve` converts each `tModelRecord` at
  resolve (after the base) and retires it at unresolve (before the base); retired entries are freed in `EndFrame`,
  after the frame's records are drawn (the grids' pattern).
  - A model becomes one `sGfxModelMesh`: every context of its hierarchy decoded from the patched chain at
    `m_pDmaData` + the context offset. A small VIF decoder records each batch's UNPACKs by format (V4-32 header, V2-8
    strip lengths, V2-16 UVs, V3-16 positions, V3-16 normals or V4-5 colours) and takes the batch at an MSCAL with
    ITOP 0 (the host's MSCAL immediates are host addresses). The strips become lists: alternate winding, zero-area
    triangles dropped, no culling (as `model_convert.py`). Positions stay ITOF15 (the object matrix has the scale).
  - An instance becomes `sGfxInstanceColours`: its own chains' RGBA5551 colours expanded as the VIF does, per vertex in
    the model's order, keyed by the instance's DMA data. A record drawn before it is converted (or whose memory was
    reused) is converted at the draw ("late") and counted.
- **Host RenderModel** (`cPCGraphicsMan`, pass 1): the draft's control flow with the DMA replaced by mesh records,
  one per context per pass (`kGfxRecordMesh`: the context's vertices and indices, the object matrix, the colours):
  - the hierarchy: object = ScaleRows(world, vertexScale x instScale); bones local (translation x instScale) x parent,
    anim matrices when given; `DeformMeshMatrix` (instance flag 0x1);
  - materials: textures from word 4, CLAMP from 0x180000, the state words from 0x660000 (MODELS §4), the preset states
    for caller flag 0x800 (built once from the default draw state as `buildPresetStates` does), model flag 8 (layer 7,
    Z mask, additive, depth-sorted), model flag 2 / reflection materials: the pass-1 state only;
  - translucency: a depth pass (Cd, 0x180) then the blend (mode 11, FIX = opacity x 128), as the draft;
  - colour: prelit instances (flag 0x4000 clear) take their own colours; MODULATE with colour / 128 (x2) and raw PS2
    alpha come from the existing draw path (`StateFromDrawState`).
  - The S1 box record stays per call (logs, `check_models.py`).
- **The sky** is `cSkyBox::render`'s RenderModel (flags 0x5420, layer 0, an identity at the camera, near plane 1.0) on
  the same path: it needed nothing of its own.
- **GetMeshQuad** (slot 97) is real: the first 4 vertices of the mesh's first context from the cache, with the PS2's
  arithmetic (int16 x scale x 1/32767, UV / 4096, colours 5-bit / 31, the alpha bit raw).
- **Mip chains:** a mipmapped shape uploads its own stored levels (TEXTURES §2; `GfxDecodeMipChain`), with the GS LOD:
  K = -185 (cTextureMan's default) or the shape's centerx rule, LOD = log2(w) + K / 16 clamped to the levels,
  trilinear (MMIN 5). 3D draws (terrain base, models) use it; 2D draws and light pages stay at level 0. Software:
  per pixel from 1/q; D3D11: `SampleLevel` at the same LOD from clip w (`gLod`, `cTerrainLod`).
- **D3D11:** a model pipeline beside the terrain one: `ModelVs` (float3 position, float2 UV after the CPU texgen,
  RGBA8; the record's object x view in `cModel`, b3) feeding `DrawPs`, so blend / alpha test / Z / MODULATE are the
  2D path's. One dynamic vertex and index buffer per frame, one `DrawIndexed` per record.
- **Switches:** `SSX3_GFX_MODELS=0` (no mesh records drawn), `SSX3_GFX_MIPS=0` (level 0: S2's look),
  `SSX3_FRAME_MESHVERTS=1` (frame files list each mesh record's world-space vertices), `SSX3_GFX_QUADTEST=1`
  (GetMeshQuad on the first 16 instances drawn, logged). SSX3_GFX_STATS adds mesh, cache and texture lines.
- **Tools:** `model_convert.py frame F.txt` (host mesh vertices vs this tool's placement of the frame's instances,
  in world units and in pixels through the frame's PS2 camera); `instance_transform` (the instance scale, MODELS §5).

**Verification** (frames and logs in round S3's scratch; the race recipe `1400-+900:ly=-1` and S0c's Snow Jam ride):
- **Positions against the extractor** (`model_convert.py frame`, `SSX3_FRAME_MESHVERTS=1`): each host mesh vertex in
  world space against the nearest vertex of `model_convert`'s placement of the frame's instances.

  | Frame | Records | Vertices | Within 0.5 units | Median / max (units) | Pixels: median / 99.9% | Drawn whole |
  |---|---|---|---|---|---|---|
  | 2300 (start) | 502 | 38,018 | 100% | 0.025 / 0.065 | 0.0004 / 0.96 | 272 of 273 |
  | 2600 | 21 | 2,115 | 100% | 0.026 / 0.062 | 0.04 / 19.4 | 6 of 7 |
  | 2900 | 292 | 20,777 | 100% | 0.025 / 0.061 | 0.0006 / 0.65 | 159 of 160 |

  The world error is float noise at ~2e5 cm coordinates; the large pixel figures are vertices within about a unit of
  the eye. The one instance not drawn whole per frame is the sky's disc copy: the host draws the sky (317 vertices)
  at the camera, where its vertices are the sky model's own within 0.05.
- **Materials by eye:** trees alpha-tested, rocks and the cabin prelit, banners and signs, the sky with
  clouds; no missing or black models at the start line or along the ride (Linux and D3D11 frames).
- **Terrain pixel check kept** (S2's `draw --camera --overlay --fill`, frame 2300, models and 2D off): `SSX3_GFX_MIPS=0`
  mean 1.27, p95 4, 99.55% within 8 (S2: 1.26 / 3 / 99.62%); with mips mean 1.75, p95 6, 98.90% within 8, 99.98%
  within 16. The difference image is unstructured noise in the distance, where the extractor samples level 0.
- **D3D11 against the tee software back end** (same lists, models and mips on): mean 0.08-0.29, 95-99% within 1.
- **Frame time, Windows** (hidden, 600-frame means, the riding recipe): models on 59.5-60.0 frames/s, Present
  2.5-2.9 ms mean (max 8.3 ms), Draw (CPU) 0.19-0.35 ms mean (max 1.33 ms), 66-235 mesh records per frame; models off
  (`SSX3_GFX_MODELS=0`) Draw 0.04-0.06 ms, Present 1.9-2.6 ms.
- **trap_check** 0 (Linux, Win32), **cc_check** 0 fatal; `model_convert.py --selftest` passes.
- **GetMeshQuad** (`SSX3_GFX_QUADTEST=1`): 16 instances, all 16 equal to `model_convert`'s decode of the same
  instance under the PS2 formulas (worst: position 7e-8 relative, UV 5e-9, colour 5e-8). The Free Ride never calls
  it; the Snow Jam race does (flag sets at the start and the finish): 74 calls in the soak below, 0 failed.
- **Soak** (Linux, fork 29389ae5 + this patch, S0c's Snow Jam race ride, 6 riders): start to the finish line (pad
  frame ~17,460) with no fault, then the post-race replay dies in `cReplay_restoreBucket` -> `cBucketMan_mergeBucket`
  (a read at 0xC): RACE.md's open crash 38, not the renderer (backtrace from a scratch fault-print build). The caches
  stay flat: 1,095 models (85,022 vertices) and 3,499 colour sets converted at resolve during the load, 0 late, 0
  stale, 0 freed (no section change on that course), 0 bad batches, 0 mismatched; 2,238 grids. VmRSS 56.2-56.8 MB
  from minute 1 to minute 5. Textures: 363 uploaded, 158 with the PS2's mip levels, 0 mipmapped without them.
  Mesh records 99-430 per frame; lit instances (drawn white) 2-5 per frame at the start and near the finish.

**Open (hooks left, not built; the current status: VISUAL_GAPS.md):**
- **Lit instances** (flag 0x4000) are drawn white and counted ("lit (white)"): none on the Free Ride, 2-5 per
  frame on the Snow Jam race (at the start and near the finish). The quadratic needs the light block's vectors
  (VU1 §8); `RenderModel`'s TODO(S5) marks the place.
- **Pass 2** (split contexts 0x60000, reflection materials 0x200000 / 0x600000 with `tex1`, texgen modes 4 / 8 /
  0x10, the sphere map): not drawn; texgen modes other than 2 are counted ("other texgen": 0 in pass 1). (Drawn
  since round V1: "V1 results".)
- **Grid meshes** (`CreateGridMesh` / `cPS2GridMesh`: flags, flex bridges) are not on RenderModel's path; the Snow Jam
  race builds flag sets (GetMeshQuad, then CreateGridMesh: the null renderer's grid, undrawn). They stay for S6 with
  the effects; GetMeshQuad now gives them their real corners.
- **Mips without stored levels:** shapes with mipmaps but padded to a power of two (or a level that does not decode)
  draw at level 0 and are counted; no chain is generated for textures without PS2 levels (the PS2 has none either).

**For S4 (characters):**
- Mesh records (`kGfxRecordMesh`) and the D3D11 model pipeline take any per-frame vertex set: a skinned character can
  be skinned on the CPU into the record's vertices (blended matrices from `GenerateBlendedMatrices`, still a no-output
  stub) or get a skinning vertex shader beside `ModelVs`.
- Characters are not streamed: their meshes need a conversion point at MPF load, not `cPCChunkResolve`. The cache's
  VIF decoder covers chain 3's formats; chain 6 adds STCYCL 3,1 with STROW / STMASK fills (`model_convert.py char`
  decodes them).
- Riders are lit: the irradiance quadratic (VU1 §5, the light block's vectors, VU1 §8) is the open piece they need;
  until then they would draw white like the lit world instances.

**Risks:**
- Conversion runs on the loader thread at resolve with no lock, as S2's grids do; a draw that races a conversion
  would convert the record again at the draw ("late", counted). Late and stale counts were 0 in every run.
- Pass 2 and lit colour are missing (reflective objects lack their second layer).
- The preset states for flag 0x800 and the reflection-material defaults follow the draft [G where MODELS §4 is G].
- Memory: about 37k model vertices (32 bytes each) and up to 2,818 colour sets at the peak, on the host heap.

## S4 results (round S4, 2026-12-03)

**What landed** (one host/ patch; no src change):
- **Character conversion at load** (`host/gfx/charcache.*`, `cPCCharCache`). Characters are not streamed: a
  cAnimModel unpacks each MPF part and calls `ResolveCharModel` (slot 109) per part and LOD from
  `cAnimModel_compile`. That slot now runs the PS2 renderer's own C (`cPS2GraphicsMan_ResolveCharModel`: relocation,
  chunk textures by name, the shared blended-matrix ids, the remapped matrix lists), because the game reads its
  results (the blend tables' counts), and then converts the part once:
  - each chunk with flag 1 runs its first key's chain (CNT blocks to RET) through a small VIF model with the TOPS
    parity the VIF keeps; MSCAL 0x0 / 0x50 take the buffered batch (V4-32 header, V4-16 uv + addresses, V3-16 normal,
    V3-32 position); MSCAL 0x30 marks the batch last drawn in that buffer for the environment pass; 0x20 (shadow)
    batches are counted and left for S7;
  - per vertex: bind position, normal (1.15), UV (4.12) and its palette entry: slot (boneAddr - 0x11) / 4 of the
    sub-mesh's relocated matrix list, i.e. the shared blended-matrix id (the normal's from nrmAddr likewise);
  - strips become lists as `model_convert.py` does; morph chunks (0x100) are one batch per key, base shape only;
  - the cache is keyed by the header; `PurgeCharModel` (cAnimModel's destructor) and `PurgeCharModels`
    (`cGame::purge`) retire parts, freed in `EndFrame` after the draw; a draw whose part changed converts it again.
- **GenerateBlendedMatrices** (slot 111) runs the game's C (`cPS2GraphicsMan_GenerateBlendedMatrices`, its non-EE
  branch) in `cNullGraphicsMan`, so headless runs compute it too. With no destination the PS2 writes the scratchpad;
  the host writes a 256-entry palette (the scratchpad's 16 KB). Its only readers are `DrawCharModel` and
  `DrawCharShadowModel` (through `mpScratchpad`); only `cAnimModel::render` / `rendershadow` call the slot.
- **DrawCharModel** (slot 99) keeps the PS2's draw-state edits on a pushed state (program 6 and the packet word,
  `mCharSpecTexID[env slot]` as context 2's texture, CLAMP_2, the depth key from the first blended matrix, per chunk
  TFX HIGHLIGHT2 and its texture, the opaque / alpha-blended / additive states, the specular toggle) and does chain
  6's VU1 work on the CPU:
  - **skinning:** position = B p, normal m = R n (R = the same palette matrix's rows 0-2, before the camera: VU1 §6),
    into a per-frame arena; each drawn chunk is a mesh record with an identity object matrix in the current view;
  - **lighting:** `SetIrradiance`'s ten vectors x 255 in all four lanes (0x1150), the quadratic in m in the
    program's order, MAX 0 / MINI 255 / FTOI0 (alpha from the w lanes);
  - **environment pass:** a second record over the chunk's env triangles with UV = (m E).xy + 0.5 (E = rows 0-2 of
    camera x bias: VU1 §6), context 2's texture, ALPHA_2 (word 1 bits 7-11, FIX_2 word 0 bits 20-27) and CLAMP_2;
    skipped when ALPHA_2 is mode 3 (`m_DisableCharacterSpecular`).
  - **Why CPU skinning:** both back ends then draw the same vertices through the existing mesh path and D3D11 model
    pipeline (the software back end stays the reference and the tee comparison stays meaningful); the counts are
    small (about 4,400 skinned vertices per rider, 25,000 at the start line with six); the lighting is computed once
    with the PS2's operation order. A skinning shader is an S8 option if profiles ever show the CPU cost.
- **Lit world instances** (instance flag 0x4000, S3's white ones): `RenderModel` calls `getRealTimeLights` as the
  PS2's does (after the cull) and colours the context with the quadratic: vectors xyz x 128, L0.w 128, the rest 0,
  m through rows 0-2 of the unscaled mesh matrix (VU1 §5); white only when there is no light set.
- **Switches and dumps:** SSX3_GFX_STATS adds a characters line. Frame files list `char` records (part, pass,
  counts, world box; `SSX3_FRAME_MESHVERTS=1` adds the vertices). `SSX3_FRAME_CLIPBOXES=1` lists the frame's
  ClipBoundBox boxes. `SSX3_CHAR_LOG`, `SSX3_BLEND_DUMP` and `SSX3_CHAR_LIGHT_DUMP` write the checks' inputs.

**Verification** (round S4's scratch; the race recipe `1400-+900:ly=-1` and S0c's 6-rider Snow Jam ride):
- **Conversion against the extractor:** all 257 parts converted in a 6-rider race (`SSX3_CHAR_LOG`) have the same
  vertex and triangle counts as `model_convert.py char`'s decode of the same MDLPS2.BIG part (matched by name and
  data size); 0 bad batches, 0 bad chains; 1,120 batches, 44 environment batches, 72 shadow batches, 241 morph keys.
- **The palette against the PS2's math:** 256 real `GenerateBlendedMatrices` calls (25,856 blended matrices) against
  a Python emulation of the VU0 sequence (`itof0(w) * I`, I = 0.01f, MUL then ACC + MADD): bit-identical under IEEE
  nearest; within 6 ulp of each row's largest lane under the VU's truncation (66% exact, 98.9% within 2 ulp; worst
  0.0625 on translations near 2e5). `vu0_equiv.py`'s random-input test cannot run this function (random link indices
  read past the bone array).
- **Lighting against chain 6's program:** 3,873 real vertices (64 calls) against a transcription of 0x398's
  instruction order (m = ACC chain of R n; OPMULA for the cross terms; the ten-term ACC chain; MAX / MINI / FTOI0):
  every colour byte equal under both roundings; the environment UV within 1.8e-7. This is a transcription of the
  listing, not a VU1 interpreter (VU1 §8 item 4). Chain 3's lit path shares the quadratic code; its own operation
  order was not transcribed (a 1-step difference in a truncated byte is possible), and the lit instances were
  checked by eye only.
- **Riders in frames:** the start line-up with all six (`soak1/f/frame_002000.png`, 61 records; `rr2/f/frame_002000`
  70), GO with the player in the gate (`rr2/f/frame_002250.png`), riding with a second / third rider in view
  (`rr2/f/frame_002500.png`, `frame_010000.png`), tricks and a rail grind (`rr2/f/frame_004000.png`,
  `frame_012000.png`); Free Ride rider close-ups (`r1/f/frame_003000.png`, `w1/f/frame_002500.png`, D3D11).
- **Boxes against `cRider::renderClip`'s box** (`SSX3_FRAME_CLIPBOXES=1`; position +-150 front, +-100 side, -50..+250
  up): while riding, 357 of 372 records (24 frames, 3 runs) lie wholly inside their rider's box, the rest reach out
  by at most 33.5 units (p99 29), about one frame of travel at race speed. In the start line-up the boots and pants
  of the six riders reach up to 88 units below their boxes (21 of 183 records have their centre outside), which
  looks like the line-up pose standing below the gate position the box is built from.
- **D3D11 against the tee software back end** (riders in view): mean 0.09-0.34, 97-99% within 1; the few large
  differences are in the sky / HUD band, not on the riders.
- **Frame time, Windows** (hidden, 600-frame means): Free Ride 57.6-59 frames/s, Draw (CPU) 0.19-0.90 ms mean; the
  6-rider race 59.7-60.1 frames/s, Present 0.18-0.29 ms mean, Draw (CPU) 0.13-0.87 ms mean (max 2.3 ms), 26,000
  skinned vertices per frame at the start line, 4,400-7,000 while riding.
- **CPU cost** (`SSX3_GFX_STATS`, Linux, three runs sharing the machine): `DrawCharModel` 1.1 ms per frame at the
  start line (six riders, ~25,000 vertices skinned, lit and given env UVs), 0.26-0.40 ms while riding; Windows,
  one rider (4,362 vertices): 0.24 ms.
- **trap_check** 0 (Linux, Win32), **cc_check** 0 fatal.
- **Races** (S0c's Snow Jam ride, Linux with the segv4 reporter unless noted; the AI riders are drawn at random per
  launch):
  - opponents Kaori / Nate / Brodi / Moby / JP (three runs: default, and twice `SSX3_GFX_RTLIGHTS=0`); Elise / Zoe /
    Marisol / Moby / Nate (Windows): all reach the finish line, then crash 38 in the post-race replay (fork
    1d74945e; S0d fixed it in 2e099d1f);
  - opponents Zoe / Eddie / Viggo / Luther / Moby: no fault in 240 s (to frame ~12,500);
  - fork 2e099d1f (crash 38 fixed), opponents Viggo / Kaori / Eddie / Nate / Moby: default and
    `SSX3_GFX_RTLIGHTS=0` ride the race, the finish and the replay to the 470 s limit (frame ~28,000) with no
    fault; the same launch with `SSX3_GFX_CHARS=0` (the pre-S4 game state) dies after the finish at frame
    ~25,000 with SIGFPE in `cAIAnimEventMap_mapAIDToGAD` (`cSpinControl_isGrabPlaying` -> `cRiderAnimBase_play`;
    crash 34's function, for S0d);
  - opponents JP / Moby / Griff / Seeiah / Zoe (three runs) and Viggo / Brodi / Luther / Moby / Griff (one run,
    without the reporter): **crash 40** (RACE.md) at frame ~15,500 and ~3,300: `cGame_render` ->
    `FrustumIntersector` -> `FrustumIntersector_AddAllInstancesInside` -> `visUsable_A5A0` reading a float
    (0x3f6bb93f) as a vis node.

**Open (the current status: VISUAL_GAPS.md):**
- **Morph deltas** (chunk 0x100): applied since round Q1 (below, "Q1 results"). The PS2 runs them: each target's
  delta block carries its own MSCAL of the morph program, and the final MSCAL 0x398 draws.
- **The spec texture's TFX** is whatever `SetTextureFunction` last set for it (MODULATE by default), as the PS2's
  TEX0_2; the environment pass uses frame alpha (ALPHA_2 mode 0x11: Cs x Ad + Cd), and D3D11 clamps destination
  alpha at 1.0, so frame alpha above 0x80 is lost there (the software back end keeps it).
- **Frame alpha under the riders** decides the env strength on both back ends; whether the host's frame alpha
  matches the PS2's after the terrain and model passes is unchecked.
- **The `tLightMats` packing** (VU1 §8) stays open: characters use `SetIrradiance`'s vectors as given and lit
  instances `getRealTimeLights`' set, both as the PS2 uploads them.

**For S5 / S7:**
- S5 (world pass 2): lit colour is done (`litColours`); pass 2 and the reflection materials are what is left.
  `addMeshRecord` now takes per-context colours (`colours` points at the context's first vertex).
- S7 (shadows): `DrawCharShadowModel` can read the same palette (`cNullGraphicsMan::Palette()`); the converter
  already walks the _Shdw parts (chunk flags 17) and counts their MSCAL 0x20 batches: it needs to keep those
  batches (positions and bone slots) in a third index set, and `SetShadowCharMatrices`' projection.
- The CPU skinning arena (`GfxFrameAlloc`) is free for other per-frame vertex producers (particles, trails).

**Risks:**
- **Crash 40 is not cleared of S4.** It is in game code (the vis walk of `cGame_render`), seen before S4 by round
  S0c on Race tracks 1 and 3, and here only with Griff among the opponents (2 of 6 rider sets, 4 of 4 runs with
  him). S4 changes game-visible state in two places: `ResolveCharModel` now relocates the parts and fills the blend
  tables (the PS2's behaviour; `SSX3_GFX_CHARS=0` restores the pre-S4 state for bisecting), and `RenderModel` calls
  `getRealTimeLights` for lit instances (`SSX3_GFX_RTLIGHTS=0` skips it). A Griff run with each switch is the next
  bisect step (the opponents cannot be chosen from the pad script; launches draw them at random).
- Conversion runs at resolve on the loader thread without a lock, like S2's grids and S3's models; 0 late and 0
  stale conversions in every run.
- The skinned vertices are per frame on the host heap (arena blocks of 1 MB, reused); converted parts take about
  55,000 vertices (32 bytes) for a 6-rider race, freed with their cAnimModel.
- `getRealTimeLights` now runs on the host for every drawn lit instance, as on the PS2: its light cache and overlap
  queries are game code first exercised by this round.

## S6 results (round S6, 2026-12-03)

**The white streaks [F].** `cAirStreamerFX::render` (visualfx/renderstateman.cpp) draws them. They are two
`RenderTriStrip` ribbons from the board tips, drawn while airborne and for a few frames after landing:
- width 15, texture "strm" (`_EffectTexMap[63]`), vertex colour 255 (x2 under MODULATE), alpha 0.3;
- blend Cs x As + Cd, layer 8.

The host drew them as the PS2 does, so they are a real effect, not a bug. The dashed look in S4's frames is old
segments in perspective. A PCSX2 jump would confirm the look.

**Trails (`RenderMultipleBoardTrails`, ribbons.cpp) [F for the passes, from the packets].** The PS2 carves a groove
with destination alpha, in one defer entry with texture "btrl" (`_EffectTexMap[55]`):
1. the footprint ribbon (rings 0-1), flat, alpha only, Z ALWAYS;
2. Z GEQUAL with FBA;
3. DATE with Z write at guard-band z = 0, so depth becomes far where the footprint shows;
4. the groove walls (ring pairs 2-0, 0-3, 3-4, 4-1, 1-5), textured, Z GEQUAL;
5. with "Draw Fixup Layer", the footprint again under DATM = 0.

The host models GS alpha bit 7 as a stencil byte (`sGfxRenderState::mStencil` / `mStencilRef`) and adds a write
mask (`mWriteMask`). The software back end has a stencil plane; D3D11's depth buffer is now D32_FLOAT_S8X24 with
stencil states.
- Batches are 36 vertices with 1 overlap; the ring modulus is 54.
- **The trail colour** comes from the lens-FX patch sampler: (base - lightmap) x scale x 2 lightmap.A, via
  `GetTexel`. With S1's white `GetTexel` the trails came out black. `cNullGraphicsMan::GetTexel` is now the retail
  CPU read (ARGB8888 / INDEX8S / INDEX4S, bilinear, / 255; TEXTURES §6). That was an S7 item, taken here.

**The wake (`RenderBoardWake`) [F].** It uses the caller's state: texture "wake" (`_EffectTexMap[56]`), layer 7,
blend 5, AREF 20. Ribbons run between rows i and i + 1 through 0x3A00. `sendWakeRibbon`'s quirk is kept: a later
batch's first vertex is row[1]. In practice there is one batch (ring 32, count <= 30). It never reads the screen
grab, so no hook is needed (§3.5 corrected).

**Particles (particles.cpp) [F for the formulas read; G as marked in VU1 §9].**
- The CPU runs chain 4's per-particle arithmetic (VU1 §9) and queues each particle as a screen-aligned sprite: two
  triangles in one draw per emitter.
- The draw state is the PS2's:
  - static: pushed, with program 4, alpha-sort 2 and layer 7;
  - dynamic: program 4, kept after the call.
- Unfogged (the sprite tag has FGE 0).
- Debug: `SSX3_PT_LOG=frame` prints each dynamic emitter's constants.

**Grid meshes (gridmesh.cpp) [F for the data path; G for the texture matrix].**
- `cPCGraphicsMan::CreateGridMesh` makes a `cPCGridMesh`: the float grid, 5551 colours as the V4-5 UNPACK expands
  them, and UVs.
- Render sets program 3 and the texture (kept, as on the PS2). It sends height - 1 strips through `addStrip`,
  positions through the mesh matrix, and UVs through the texture matrix (the flags' scroll).
- Debug: `SSX3_GRID_TINT=1` draws them magenta.

**Switches.** `SSX3_GFX_EFFECTS=0` turns off trails, wake, particles and grid meshes. Debug logs:
`SSX3_TRAIL_LOG=frame`, `SSX3_TEX_DUMP=DIR` (every uploaded texture as a PNG).

**Not done.**
- The snow box (chain 5): never called on ARA1.
- `RenderSpline` / `RenderLineStrip`: still null. RenderSpline makes about 0.6 calls per frame in Free Ride (11,971 in 20k).
- `DrawSphere`: never called.

**Verification (fork c1318d81 + the S6 patch).**
- **Frames** (scratch s6/):
  - Linux, S0c's 6-rider ARA1 race: rr5 frame_002900 / 003300 (the trail groove behind the player), rr6
    frame_003000 / 004000 (spray, airborne puffs), rr8 frame_002250 (start), 002500 / 006000 (gate sparkles,
    landing spray), rr9 (`SSX3_GRID_TINT=1`) frame_001900 / 002400 / 006400 (hanging banners: the grid meshes).
  - Windows D3D11: w1 frame_003000 .. 005000.
- **Counts per 3D frame** (600-frame means, race):
  - trails 5.6-6.0 (3,300-4,900 triangles);
  - wakes 0-4 (100-330 triangles);
  - emitters 0-3.6 static, 0-1.2 dynamic, 1.9-5.1 colour;
  - 66-320 particles (46-400 sprites);
  - grid meshes up to 5.2 (up to 290 triangles).
  - Effects CPU: 0.16-0.27 ms per frame.
- **D3D11 vs the software tee** (w1, every 500th frame): mean difference 0.06-0.70, at most 0.13% of pixels off
  by more than 32.
- **Windows frame time** (w1): 57.7-58.9 frames/s (vsync), Draw (CPU) 0.53-0.63 ms mean, Present 0.16-0.23 ms.
- **No crash:** two Linux races to the finish and on into the results replay (rr8 to frame 35,000, rr9 to 26,100;
  both stopped by the timeout).
- trap_check is 0 on both binaries; cc_check gives 0 fatal.

**Open / for the reference PCSX2 screenshots (the current status: VISUAL_GAPS.md).**
- The look of the airborne puffs: white smoke arcs along jump paths (kind-1 emitters, grey 115, alpha 128 fading
  over 1.5 s).
- The tan / orange spray. It takes the terrain colour through `GetTexel`: warm near the pink-lit start.
- A dark-blue soft disk around a crashed rider (rr6 frame_008700, not attributed: an effects-off run diverged).
- The groove width near the camera.

**For S7.**
- `GetTexel` is done.
- The wake needs no screen grab; `TakeScreenGrab` is `cTransitionMan`'s.
- The stencil plane exists on both back ends. D3D11 is D32_FLOAT_S8X24, cleared each frame; stencil-clear draws
  clear it between trail sets.
- Splines (`RenderSpline`, about 0.6 per frame) and the snow box (chain 5) are still null.

## S7 results (round S7, 2026-12-03)

**The HUD [F].** The dark bar across the top and "6 /6" for "6TH/6" were both hostdata bugs, not 2D state.
- In `cOVStateHUD1P_rankHUDDefs` entry 6, the suffix size (sx 40, sy 22 = 0x00160028) happens to equal a function's
  address (`cCameraJitterer_updatePositionalJitter`). gen_hostdata relocated it as a symbol:
  - on Linux the suffix was 0 wide;
  - on Windows it stretched across the top.
- Element 10 of `D_00477120` / `D_00477B88` (pivot / layer 0x001A0100) and `D_00456650`'s mask 0x00180000 had the
  same problem.
- Fix: gen_hostdata's `NUMBER_WORDS` (workspace, committed by the coordinator). A scan of single-word non-vtable
  labels found no other suspects.

**The full-screen passes** (fullscreen.cpp front end, swpasses.cpp software, d3d11backend.cpp `runPass`):
- They are sGfxPass draws (gfxdraw.h) placed at `buildDmaChains`' splits after the sort:
  - depth fog per view after layers 0-5;
  - then the lens depth reads, glow per view and tint per view after layers 6-8.
- Their settings are the tweak globals the world painter fills per region. `UpdateFullScreenEffects` copies
  them per view; `RenderFullScreenEffects` keeps the view's screen matrix and scissor.
- Both back ends do GS integer steps:

| Pass | PS2 code | What it does [F unless tagged] |
|---|---|---|
| Depth fog | func_0036A428 (table) + func_0036B158 | zn / zf = the GS Z of fog near / far through the view's screen matrix, >> 8, clamped 0..255. Linear: a = ((max(i, zf) - zf) << 7) / range; exp / exp2: Taylor exp of density x 0.1 x (zn - max(i, zf) + 1) / range; 0x80 from zn on. Applied where GS Z < 0xFFFF: C = ((C - fog) x a >> 7) + fog |
| Screen tint | func_003905E8 | the frame MODULATE by (int)(c x 127.5) per channel, in 32-pixel strips; then, if any fill > 0, + fill (ALPHA 0x48) |
| Light glow | `queueLightGlowPass` | an N x N buffer (N = 1 << `PS2CaptureSize`): bilinear downsample x FrameSrcScale, then ((C - MinIntensity) x ModIntensity >> 7). Levels 0-2: add onto the view (Cs x alpha_i + Cd x FrameDstScale >> 7), then blur to half size (4 bilinear taps at +-jitter, each x CopyIntensity / 4, summed with clamp). Level 3 adds the last buffer. alpha = (Tex0, Tex1, the entry's Tex2, Tex3) x 127.5 |
| Lens depth reads | `cLensFxMan__drawFrameCallBack` -> `SampleLens` -> `sampleZBuffer` | the host never called the PS2's phase-2 callback, so halo visibility stayed 0 and no flare drew. `queuePasses` now calls it, and `cNullLensFxMan::sampleZBuffer` asks the renderer (`GfxSetZSampleHook`). PS2 rule: the pixels of mZSRect ∩ mZRect with z <= the halo's; fraction = visible / total if total = area, else max((visible - area / 2) / (area / 2), 0) |

- **Lens occlusion: an occlusion query.** D3D11 runs one query per halo rectangle at the halo's depth, with GEQUAL,
  no colour and no Z writes. It is read 1-3 frames later with DONOTFLUSH, from a 4-frame ring. I chose it over a
  depth readback for these reasons:
  - no CPU stall and no staging copy;
  - it scales with resolution;
  - the PS2's answer is a pixel count anyway.

  The cost is one to three frames of latency, which halos fading in over several frames hide. The software back end
  counts exactly, on the frames it rasterizes.
- **Switches.**
  - `SSX3_GFX_FX`: unset or 1 = all passes; 0 = none; else a list of `fog, glow, tint, lens, shadow`.
  - `SSX3_FX_LOG=N` logs each pass's settings and the shadow counts every N frames.
  - `SSX3_FX_GLOW=a0,a1,a2,a3` forces the four glow strengths (GS units) for testing.
- **ARA1 at GO + 3 s:**
  - tint (0.917, 0.850, 1.137): the purple cast of the play-test frame;
  - fog mode 1 (exp), density 2, near 3,000, far 10,000, colour (0.70, 0.82, 1.00);
  - glow blends 2 / 3 at 0 (glow inactive; the debug-menu Tex0 / Tex1 globals are 0). Whether any region of the
    track turns glow on is not surveyed.
- **D3D11 resources.**
  - The depth buffer is now R32G8X24_TYPELESS, with a DSV plus an R32_FLOAT_X8X24 SRV that the fog reads.
  - A frame copy (CopyResource) is the passes' t0.
  - The glow uses two RGBA8 N x N targets.
  - Pass constants are b5: four float4 and the fog table as 64 float4.

**Rider shadows** (shadows.cpp; the charcache patch adds the shadow batches, VU1.md §6):
- `AddLockedFrameTexture` makes the texture a back-end render target (`cGfxBackend::CreateTarget`; D3D11 RGBA8
  RTV + SRV, software an RGBA8 image).
- Per lock, the front end collects:
  - `ShadowClearLockTexture`: a full-size clear, then the scissor shrinks by a pixel;
  - `DrawCharShadowModel`: the _Shdw parts' shadow batches, skinned by `GenerateBlendedMatrices`' palette, then x
    SetShadowCharMatrices' matrix, scale and translation, minus the lock's XYOFFSET, in the colour argument x 128
    (body grey 0.3 = 38; board 38, or 0 when the rider is not moving).
- After the sort these become `sGfxDraw::mTarget` draws at the front of the list (the PS2's layer 1).
- `AddProjectiveTexture` keeps up to 8 projectors per view, tagged with the list view, because `ClearProjTextures`
  runs per game view.
- Every 8 x 8 or mixed patch (queues 2 / 3, as `DrawPatches`) whose box the projector's clip matrix does not exclude
  gets a projector pass right after it:
  - a mesh record of the same grid and view, so the depth is identical and Z GEQUAL passes;
  - uv = (p, 1) x projMat (row vectors; checked: the rider's position maps to (0.53, 0.57));
  - the shadow texture, clamped, bilinear;
  - blend (Cd - Cs) x FIX with FIX = 0x80 x intensity: ALPHA mode 8, with As = 0x80 [G: the texture's TEXA TA0;
    alpha 0 everywhere in it].
- Checked:
  - the six 128 x 128 textures hold correct rider + board silhouettes (dumped);
  - a debug colouring showed the projector passes cover the hit patches;
  - 4,229 triangles, 6 projectors and 11-15 passes at GO + 3 s.
- The light is straight down (`cRider_RenderShadow_lnorm` (0, 0, -1)), so a grounded rider's shadow sits under
  its board. It shows when the rider is airborne or seen from the side.
- The trail groove plane (S6) is drawn over the terrain after the projector passes and covers shadows on the
  carved track. Whether the PS2 shows them there is for the user's eye.
- **Checked against the reference PCSX2 (2026-12-03, PS2 default settings):** the PS2 also draws the carved trail over
  the shadow (images/7.webp, ARA1 00:00:12). A rider in the air casts a sharp silhouette that darkens the snow by
  33-38 per channel (216,208,213 -> 178,171,176; images/6.webp, 00:00:07): the host's (Cd - Cs) x FIX gives 38. The
  orange stripes at race frame 3900 are the game's jump indicator painted on the ramp geometry (the PS2 shows the
  same at 00:00:12), not a fault. A side view isn't possible in the retail game (fixed camera).

**Verification.**
- Each pass alone (`SSX3_GFX_FX=fog`, `tint`, ...) and all together on Linux at frame 3700.
- D3D11 against the software tee over frames 3500-4800, with shadows: mean difference 0.3-2.3, under 1.5% of
  pixels off by more than 32.
- No crash:
  - Linux real-FE run of 46,000 frames, the race and past it;
  - Windows 100 s runs.
- trap_check 0, cc_check 0 fatal.
- Windows frame time with every pass and the shadows on (RTX 5080, vsync, a quiet machine): 59.6-60.0 frames/s
  over frames 3000-5400 of the race; Draw (CPU) 0.55-0.99 ms mean; Present 0.08-0.18 ms.
- The snow-brightness gap against the user's HD-pack frame was the pack and the spot: a stock PS2 frame at
  00:00:05 matches within 3 per channel (coordinator).

**Open (S8; the current status: VISUAL_GAPS.md).**
- The snow box (chain 5) and splines: not started.
- Glow is unverified against PS2 output where it is active (find a region with non-zero blends).
- Whether world models receive projectors (the PS2 code path not read).
- The D3D11 target draws use GsPosition's 640 x 448 snapping (about 0.1 texel off at 128).

## S8 results (round S8, 2026-12-03): resolution, widescreen, MSAA, filtering, texture packs

Host-only (host/gfx, host/plat). The PS2 build is untouched. The settings are in SETTINGS.md and the texture packs
in TEXTURES.md "Texture packs".

- **Resolution independence.** The game still draws in 640 x 448 clip space. The D3D11 back end maps that onto a
  device frame through a per-space constant (cSpace, b6: half size, scale, origin).
  - Vertex snapping stays the GS's 1/16 pixel, at the device scale. The device rectangle is ceil(N*x - 0.001) +
    origin, so N = 1 gives the old grid.
  - Attributes are corrected to the GS's pixel-centre convention: uv -= ddx(uv)(nx-1)/2 + ddy(uv)(ny-1)/2.
    Round RF1: not for the riders, whose seams it opened ("RF1 results").
  - Passes and screen-size targets follow the scale: the depth fog, lens Z reads (occlusion queries scaled back to
    logical area), glow (downsample from the resolved frame) and the tint.
  - Shadow projector targets are `shadow_scale` x 128.
  - The window is resizable and the frame follows its size (render_scale 0) or N x 448 rows. Alt+Enter toggles
    borderless fullscreen.
- **Widescreen (Hor+).** cNullGraphicsMan scales the projection's x by (4/3) / aspect (GM_ANIMORPHIC's 0.75 divided
  out). It does this only for races: the next frame after one with RenderFullScreenEffects, which leaves a one-frame
  lag at FE <-> race switches. The FE, movies and loading screens stay 4:3 pillarboxed.
  - Culling follows because every FOV-sensitive cull derives from the host projection: the octree query
    (FrustumIntersector from GetNetMatrix), ClipBoundBox (mNetMatrix) and the rider clip (VU0 frustum). Occlusion
    curtains use eye-to-corner planes.
  - Checked with SSX3_GFX_BOXES (boxes accepted out to the edges) and frames over a full race (no missing geometry
    at the edges).
- **HUD.** Layers 9 and up are the 2D overlay.
  - cPCGraphicsMan::classifyOverlay groups consecutive same-texture, touching draws into elements. An element in the
    left or right third is anchored to that edge (hud=anchor, the default), the rest stays centred undistorted, and
    screen-wide 2D stretches.
  - I chose anchor because it matches what wide HUDs do and keeps glyph shapes. hud=43 (all centred) and
    hud=stretch (as PCSX2's widescreen patches) are options.
- **MSAA** 2/4/8 on the frame (RGBA16 + D32S8). The pass shaders run per sample (SV_SampleIndex, Texture2DMS). The
  frame is resolved for the glow downsample and the final pass.
- **Filtering.** `anisotropy` >= 2 uses hardware LOD with anisotropic sampling. 1 keeps the PS2's TEX1 LOD
  (log2 w + K), shifted by log2(scale).
- **Caveats.**
  - Pixel-sized screen-space sprites drawn in 3D layers widen with Hor+.
  - A 3D-projected marker drawn in layer 9+ would be misplaced by anchoring. None seen in a race; the "!" markers
    are in 3D layers.
  - The glow downsample is a single bilinear tap at high resolution.
  - Fullscreen and Alt+Enter are untested on a visible desktop. All runs were hidden.
- **Tests** (Windows, hidden, RTX 5080, real-FE Snow Jam route):
  - 1080p 16:9, 4x MSAA, 16x AF, pack on: the full race (330 s, to game frame 18,000) ran at 58.6-58.9 frames/s
    with no fault.
  - Regression against a b28a2c07 baseline exe at the PS2 grid (`SSX3_RENDER_SCALE=1 SSX3_WIDESCREEN=0 SSX3_MSAA=1
    SSX3_ANISOTROPY=1 SSX3_TEXTURE_PACK=0 SSX3_ASPECT=4:3`):
    - FE frames: identical or within 0.23 mean.
    - Race frames: static geometry, sky and HUD identical. The differences are riders, trails and particles, from
      the known run-to-run AI drift (RACE.md, Determinism).
  - render_scale 2 + 8x MSAA + a scripted resize to 1680 x 1050: the frame went 1707 x 896 -> 1536 x 896 and the
    FE stayed 1280 x 896 (4:3). Rendering was correct.
  - The light block on the trail groove behind the board is in the baseline too. It is not from S8.

## S9 results (round S9, 2026-12-03): 2D layout, snow, lines, fog sprites

Host-only (host/gfx, host/plat). The PS2 build is untouched. Patches S9_01 to S9_03 are in round S9's scratch.

- **2D layout (S9_01, host/gfx/overlaystate.cpp).** The user's rule is to stretch what can't be ported faithfully.
  - The race HUD is anchored (hud=anchor) only while cGame::mCurrentStateID is Gate, Riding or SectionLoad and no
    state on the UI's mStack is visible. Pause menus, career MComm screens, popups and dialogs are pushed onto
    mStack. The HUD ("hud", hash 0x6fb4) lives on mExplicitStack. Every other frame stretches the whole 2D layer:
    the pre-event panel, FINISH, results, record times and the podium.
  - The FE and loading screens follow the new `fe` key (stretch, the default, or 43). Movies stay 4:3
    (cMoviePlayer_m_isPlaying).
  - This replaces S8's per-element anchoring in those screens, which pushed a results box's wrapped line ("round.")
    and the Rank column outside the box (S0g, 1920x1080).
  - Checked: title, main menu, character select, the movies, race pause, Restart, MComm Transport and Quit, a full
    Snow Jam race (hud on 34 of 34 riding samples), and FINISH and Single Event Results.
- **Snow box (S9_02, particles.cpp).** Chain 5 is decoded in VU1.md §10.
  - ARA1 Snow Jam has natural snow around race time 2:20-3:40 (runs/ov2 frame 12000: flakes and fluffs).
  - SSX3_SNOW_TEST forces it anywhere.
  - Not yet compared with a PCSX2 frame: one of Snow Jam at about 2:20 is wanted.
- **Splines and GS lines (S9_02, lines.cpp).**
  - RenderSpline (program 0x3BF0) draws the lift and gondola cables (cMultiSplineModifier::DrawPath), at about 2
    per frame in a race.
  - RenderLineStrip draws cUIVector outlines (the pre-event panel's frames).
  - Both are 1-pixel GS lines, drawn as screen-aligned quads. The spline is flat-coloured with no blending and the
    strips are Gouraud.
- **Fog sprites (S9_03, particles.cpp + nullfactories).**
  - cFogParticleMan::addFogInstance and platformrender were null. cGame::renderFogVolumes feeds them the octree's
    fog spheres.
  - The PC now runs cPS2FogParticleMan's projection and fades (centre 18000-25000, points 500-2500) into a queue
    of 256. The game's render sorts cFogParticleMan_mSortKey and pushes the state (effect texture 4). The hook then
    draws the sorted sprites.
  - Snow Jam: up to about 100 sprites a frame at race time 1:20-1:50, the cloud banks at the cliff edges
    (runs/fog1 frames 9600 and 9900).
  - The crossing list's outcode cull is left to the GPU [G].
  - Retail reads the mesh's first part on every pass: kept.
- **Glow (goal 3).**
  - SSX3_FX_LOG over ARA1 races, the FE and the career start shows the glow pass set (glow 1, copy / src / dst 1)
    but the glow textures 0 0 0 0 every sample, so there is nothing to compare there.
  - A PCSX2 frame of a spot where the PS2 glows would locate one.
- **Shadows on world models (goal 4).** The PS2 projects rider shadows only onto terrain patches, so there is
  nothing to add.
  - mNumShdw and mProjTextures are read only by AddProjectiveTexture, by cPS2BezierMan's addProjectorPasses and
    testProjectiveTextureHits, by CheckProjectiveTexturesHits (whose only caller is the bezier manager), and by
    GetNumProjTextures and ClearProjTextures.
- **0.1-texel target snapping (goal 5).** Not done in S9.
- **Dropped-draw sweep (goal 6).** SSX3_GFX_LOG over a full ARA1 race, 640x448, renderer slots that reach a
  cNullGraphicsMan body only:

  | slot | calls | what | state |
  |---|---|---|---|
  | cFogParticleMan::addFogInstance | 2853 | fog-sphere sprites | drawn (S9_03) |
  | cBezierMan::DrawPatches | 19203 | terrain | drawn through the patch hook (GfxSetPatchHook) |
  | cLensFxMan::sampleZBuffer | 27937 | flare occlusion | read through the Z-sample hook (GfxSetZSampleHook) |
  | DeformMeshMatrix | 2162 | math (base class) | nothing to draw |
  | DeleteGridMesh | 52 | free | nothing to draw |

  Every Render* and Draw* slot the race calls now has a PC body: RenderModel, tri-strips, characters, shadows,
  trails, wakes, the emitters, snow, splines, line strips, sprites, strings and grid meshes. The rest of the
  null-only slots are queries and state (GetView, PushView, viewport, TV format).
  - A career route was not swept on the new base. On fork 013b5d54 with SSX3_MOVIES=0 the career route stalls after
    Select Character (reported to the coordinator).

## S10 results (round S10, 2026-12-03): native, anchored 2D through the whole game

Host-only (host/gfx, host/plat, host/replaced_functions.txt). The PS2 build is untouched. This replaces S8's per-draw
anchoring and S9's state-driven stretch: the `hud` and `fe` keys are retired in favour of `ui` (SETTINGS.md).

- **One layout, always (ui=native, the default).** The 2D layers keep their shape in every game state: the game's
  640 x 448 layout is scaled uniformly to the picture's height. Nothing switches on a state change (pause, NIS ->
  race start, results), so an element that stays up never moves or resizes. Movies stay 4:3, pillarboxed.
- **Grouping from the game's UI tree (uigroups.cpp).** host/replaced_functions.txt replaces two 100%-matched
  traversal functions with copies that also note where each draw comes from:
  - cUIStateStack_render2D: the cUIState drawing (its mHashName, and whether it is on the explicit list);
  - cUIGroup_render2D: the top-level widget (the child of a screen's root group) whose subtree is drawing.
  - GfxDrawListAdd stores the tag in sGfxDraw::mUiTag. Draws outside the traversal (fades, the NIS letterbox,
    loading-screen parts drawn by game code) have none.
- **Classification (overlay.cpp, cPCGraphicsMan::classifyOverlay).**
  - A widget's draws form one group (a panel and its text, a table, a menu item).
  - Draws a state makes itself (the race HUD: cOVStateHUD1P draws with its own code, no cUIThings) or outside the
    UI are grouped by geometry: consecutive touching draws of one texture (glyphs), then groups of one state whose
    boxes overlap, whatever their textures (the song widget's panel and its text).
  - Only the race HUD state (mHashName 0x6FB4, 1P and the 2P split screen) anchors its groups: to the nearest
    edge by margin (left when the group starts in the left third and its left margin is under half its right one;
    right likewise; else centred). The song widget (x 20 .. 337 whatever the title's length) is left; the timer,
    the trick text and the boost bar are centred. A HUD widget keeps its edge while it stays up (sticky, 30 frames).
  - Everything else stays centred whole: FE menus, the MComm frame and its pause / transport / options pages,
    dialogs, popups, the pre-race panel, results, loading screens.
  - Screen-wide fills cover the picture (kGfxOverlayFull): an untextured draw, or a few texels (< 64) spread 4x or
    more, from x <= 8 to x >= 632; also a widget's fill parts whose boxes together span the screen (two-quad
    gradients). Screen-wide images (a real texture spanning the screen and >= 80% of its height, or a widget's
    textured parts that do: the MComm backdrop, tex 1604) are kGfxOverlayImage: their 4:3 shape, centred
    (`ui_images=stretch` spreads them).
  - `ui_images=extend` (extendEdges): each backdrop quad outside the HUD that reaches a screen edge (an image, a
    fill, or a textured quad at least half the screen high; axis-aligned, full-screen scissor) gets a strip per
    edge, inserted right after it (same sort bucket, so the PS2 order holds). The strip is the quad's column at the
    screen edge (UV and colour interpolated along each row) drawn across the side bar (kGfxOverlayExtendLeft /
    Right: the bar's own 640-wide space). Its ends reach a pixel past the bar (its scissor stops them), so no
    half-covered pixel shows where it meets the 4:3 picture (checked: the 21:9 seams are within 3 levels). The
    software back end (4:3 only) skips the strips.
- **Back end (d3d11backend.cpp layout / Draw).** The 2D spaces are the centred 4:3 (`mOverlay`), its copies against
  the edges of the middle `ui_width` of the picture (`mOverlayLeft` / `mOverlayRight`; default 2.4), and the whole
  picture (`mActiveSpace`: fills, `ui=stretch`, `ui_images=stretch`). The software back end draws the 640 x 448 grid
  only and ignores the layout.
- **The menus' 3D is wide (widescreen=1).** cNullGraphicsMan::DrawFrame projects every frame Hor+ while no movie
  plays (S8 did races only; `widescreen=race` keeps that). The FE's 3D riders (character select, setup) sit where
  they did relative to the centred menus: Hor+ keeps the vertical angle, so a point's distance from the picture's
  centre in pixels is unchanged. No FE scene showed unfinished 3D at the sides; the FE's backdrops are 2D art
  (below).
- **Checked** (hidden Windows, 1440 x 1080, 1920 x 1080, 2560 x 1080, 3840 x 1080): title, main menu, character
  select and setup, peak / mode / event select, My Rules, the loading screen, the pre-race NIS with the song widget,
  the pre-race panel, the race HUD, pause in and out (every 2-3 frames: the HUD is hidden by the game on the frame
  the pause starts and comes back where it was), the MComm Restart dialog, FINISH, Single Event Results, career NIS,
  free roam HUD ($, 0/44, MPH), the MComm transport map, 2P split screen (P1's HUD at the left edge, P2's mirrored
  at the right, ranks and timer centred). trap_check 0 on both binaries, cc_check 0 fatal, a 200 s Linux smoke run.
- **Caveats.** The HUD state's hash list (0x6FB4) is the only per-state rule. A HUD element added by another state
  would stay centred. A 3D-projected marker drawn in a 2D layer would still be moved with its HUD group (none seen).
- **Where stretching might still be wanted (the user's call; native today).** Frames are in round S10's scratch
  (`runs/<run>/frames`; grids `g_*.png`).

  | What | Native today | Beyond it on a wide picture | A stretch option |
  |---|---|---|---|
  | Title backdrop (sky, ice art in two halves, logo) | centred | the blue fill (near seamless); the white ground gradient covers | stretch the title state's widgets (round S11: the stretch spot `title`, on by default) |
  | FE menu backdrops: the ice-mountain art (left) and the white-to-blue gradient (right) of every menu | centred | the FE's blue fill: the art and the gradient end at the 4:3 edges (a visible seam from 16:9 up) | stretch the backdrop widgets (they are partial-width parts, so `ui_images` does not catch them) |
  | FE main menu backdrop (tex 1562, a screen-wide image) | centred | the blue fill | `ui_images=stretch` |
  | Loading screen (the event card, the scrolling tree row) | centred | the gradient fill covers; the tree row ends at the 4:3 edges | stretch or repeat the tree row |
  | MComm frame (pause, transport map, options, the Restart dialog): backdrop (tex 1603 / 1604) and the top / bottom bars | centred | the pause dimmer over the 3D | `ui_images=stretch` for the backdrop; the bars would need their own rule |
  | Pre-race panel, results, FINISH, dialogs | centred over the wide 3D | the 3D | none (kept) |
  | Movies | 4:3, pillarboxed | black | zoom or stretch |

  The three `ui_images` choices at 21:9 (S10 scratch `g_ext3.png`, columns centre / extend / stretch; rows title,
  Setup Character, Select Peak, loading screen, the pause MComm):
  - **centre** (default): a hard vertical edge at the 4:3 picture's side where a backdrop ends, the FE blue (or the
    3D / dimmer) beyond it.
  - **extend**: seamless where the edge column is a gradient or a bar: the menus' white gradient (right), the
    bottom bars and the Select Peak orange rule (left), the MComm's top and bottom bars and its readout bar. Art cut
    by the 4:3 edge streaks: the title's lower-left ice art, the loading screen's tree row (right), the MComm's ice
    mountain (right). Nothing inside the 4:3 picture changes.
  - **stretch**: only the screen-wide images (the MComm backdrop, the main menu's); the FE menus' partial-width
    backdrop parts stay centred. The MComm backdrop stretched no longer lines up with its centred readout (the
    -11°C bar). The loading screen's backdrop gradient is lighter (it spreads a different part of the image).

## Q1 results (round Q1, 2026-12-04): faces and hands; score flyouts

Two play-test issues from the play-test videos. Host-only (host/gfx, host/replaced_functions.txt); the PS2 build is
untouched.

- **Faces and finger poses are morph targets.** A rider model (29 bones, 10 parts) has four morph parts: the head
  (HeadA_NIS, 36 targets: blinks, brows, the mouth), each hand (HandsB_NIS / DummyB_NIS, 27 each: fists, peace
  signs, open hands; the hands have no finger bones) and the board (BoardFlexA_H, 8). The animation blend
  (func_0030F2B0) writes the weights every frame into the part's run-time pointer (header + 0x40, count + 0x50).
  The host drew the base shapes only (S4), so every face was neutral and every hand flat and open.
- **The fix.** charcache keeps each morph key's batch (its vertex range) and its delta pointer (sGfxCharMorphKey).
  GfxCharMorph adds the weighted deltas to the bind-pose positions per draw, as DrawCharModel sends them (MODELS.md
  §7); cPCGraphicsMan::DrawCharModel skins those positions. `SSX3_CHAR_MORPH=0` draws the base shapes (bisecting).
- **Checked** (hidden Windows, 1920 x 1080): character select, Psymon (fists and a frown as in the user's PS2
  screenshot; base shapes: open hands, neutral face) and Kaori (peace signs and a smile); over 1.4 s Psymon's mouth
  opens and closes and his eyes narrow (the weights animate). Q1 scratch: `ev/g_psy.png`, `g_m4k.png`,
  `ev/g_blink.png`. Not seen: the victory NIS (the scripted ride finishes 6th; a win needs a new route). The NIS
  uses the same head part (HeadA_NIS) and path.
- **Score flyouts.** A landed trick's score flies from the centred score to the point total; the combo's and free
  roam's cash likewise (cOVStateHUD1P::renderText1, the progress the effect's getAnimPercent, from one HUD element
  to another; the trick-level stars centred on it by renderTrickLevel). S10 grouped the race HUD by geometry and
  anchored each group by its place, so the flyout changed edge part way (centred to right-anchored) and jumped by
  the anchor's offset.
- **The fix.** The host replaces both functions (host/replaced_functions.txt; copies of the matched C,
  host/gfx/hudmotion.cpp) to note the flight in the draws' UI tag: the game's progress and the way from the start
  box to the end box (uigroups.cpp GfxUiMotionBegin / End). The stars join the flight they are centred on. A flight
  is one group (never merged with the HUD's other draws); classifyOverlay gives it the edge of its box moved back to
  its start and the edge of its box moved on to its end (sGfxDraw::mOverlay, mOverlayTo), and mOverlayMix = the
  progress; the D3D11 back end draws it in a space between the two (the anchor offset interpolated). The flyout
  keeps the game's timing and leaves from the score and lands on the total at every aspect; at 4:3 the two spaces
  are one. `SSX3_UI_LOG` prints a flight as `flyout to <edge>` and its progress.
- **Checked** (hidden Windows, the real-FE route to the Snow Jam race, a trick's 420 flying over 150 frames): the S10
  layout switched the flyout to the right edge at progress 0.41 (a jump of the anchor offset: 188 px at 1920 x 1080,
  509 px at 2560 x 1080); with the flight it moves steadily to the total. 4:3 is unchanged. Q1 scratch:
  `ev/z_169.png`, `ev/z_219.png`, `ev/z_43.png` (rows every 6 frames; before | after). The HUD's other moving text
  (the trick name's explode, elements 0xD / 0xE / 0x13 to 0x14) stays on the centre line, so it needs no flight.

## U1 results (round U1, 2026-12-04): the race HUD anchored per element

The play-test (16:9, uncapped): at race start, while the "now playing" song widget was up, the Uber hint split
at its "=" ("UBER TRICK =" by the widget, "L2 + [square]" in the middle) and the first trick's name sat too far left;
both snapped to the middle when the widget slid off. While tricking, the combo circle jumped to the picture's left at
10X and above. Host-only (host/gfx, host/replaced_functions.txt); the PS2 build is untouched.

- **Cause.** The race HUD (cOVStateHUD1P) draws itself, with no widgets, so S10 grouped its draws by geometry (glyphs
  that touch, then boxes that mostly overlap) and gave each group the edge of its box, every frame. The song widget
  (box 20 .. 337, left) overlapped the hint's font glyphs and the trick name, which joined its left-anchored group,
  while the hint's button pictures (other textures) stayed centred: the gap at "=". The combo's circle (icons 9 .. 13,
  placed left of the count's scaled width) was a group of its own: with a 2-digit count, larger while it pulses on an
  increment, its box started in the left third and EdgeOf turned it left.
- **The element table.** Every HUD element is placed from cOVStateHUD1P's layout table (tHUDDef, 0x24 bytes: x, y,
  size, scale, colour, pivots, layer; 80 entries for one view at D_004768B0, 80 for the 2P split screen at
  D_004773F0), and the HUD reads an element's position through tHUDDef::getPos right before drawing it (its own code
  and every render helper: renderText*, renderMultiText*, renderBoostPart, renderRank, renderUberChar, the song
  widget, the trick-level stars). 1P entries drawn in a ride: 0x03 .. 0x07 the boost gauge (x 582), 0x0D combo
  (320), 0x10 trick-level stars (320), 0x11 points total (620), 0x18 rank (20), 0x19 speed (20), 0x1A timer (320),
  0x1D trick name (320), 0x1E .. 0x2E the UBERSUPER letters (550 .. 614), 0x3C song widget (20), 0x49 Uber hint
  (320), 0x4F the switch-stance icon (583).
- **The fix.** The host replaces tHUDDef::getPos (a copy of the matched C, hudmotion.cpp) to note the entry in the
  draws' UI tag (uigroups.cpp sGfxUiElement: the entry, its x, index and table) until the next one. classifyOverlay
  makes each element's draws one group, never merged with others, and takes its edge from the entry's x (left third,
  middle, right third: ElementEdge), not from its box: an element keeps its edge whatever it shows, wherever it moves
  and whatever passes over it. A 2P entry drawn in the right half is player 2's (the HUD mirrors x -> 640 - x): its
  draws are their own group with the mirrored edge. Q1's flyouts are unchanged (a flight's tag still decides first;
  renderText1 puts back the caller's element after reading its two).
- **Draws with no element.** cHUDRadar::renderTracker / renderSplitTracker (the rider tracker on the left: its bar,
  the riders' markers, the percentage) draw inside the HUD's onRender2D with their own positions, after the HUD read
  entry 0x4F. They run in a pushed view, so cNullGraphicsMan::PushView clears the element and PopView puts it back:
  the tracker keeps S10's geometric grouping (left, as before). Nothing else in a ride is drawn without an element.
- **Checked** (hidden Windows, lockstep, the real-FE route to the Snow Jam race). The route's song widget leaves at
  GO, so a diagnostic build (scratch only) re-sent the HUD's song event (handleEvent 5) during the ride, forced the
  Uber hint on (render flags 0x3000000) and raised the shown combo count (9X, then +1 every 10 frames to 15X, the
  FX's increment pulse restarted). Before | after strips (U1 scratch `ev_*.png`):
  - `ev_start_169 / 219 / 43`: the hint with the widget up and sliding off: before, "UBER TRICK =" under the widget,
    the buttons in the middle; after, one line in the middle throughout.
  - `ev_trick_169 / 219`: the first trick's name ("BS Rail") under the widget until it leaves, then a jump to the
    middle; after, in the middle throughout.
  - `ev_combo_169 / 219 / 43` (9X, then 10X .. 15X): before, the circle jumps to the picture's left edge on the 10X
    and 13X pulses (the count at its largest); after, it stays beside the count.
  - 4:3: every frame pixel-identical before and after (366 frames; the three spaces are one).
  - Q1's flyout (21:9, the 420 flying from the score to the total, frames 6370 .. 6559 every 3rd, no diagnostic):
    all 64 frames pixel-identical before and after (`ev_flyout_219`).
  - The whole route (FE, the pre-race NIS and panel, the race to FINISH and the results), every 10th frame, each
    2D draw's class before and after: 193,680 draws, none changed (no element overlapped another on this route;
    the other states never read a tHUDDef, so their tags carry no element). The 2P split screen (S10's real-FE
    route, frames 0 .. 9190, every 10th): 255,213 draws, 61 changed, all player 2's combo circle (centre -> right):
    S10 had split player 2's combo (the circle centred beside the ranks, its text at the right); now it sits with its
    text, mirroring player 1's (`ev_2p_169`).
  - trap_check 0 on both binaries, cc_check 0 fatal, override_check 0 (tHUDDef_getPos accepted), odr_check 0 new,
    classic_check identical (3000 ticks).

## W1 results (round W1, 2026-12-04): one picture shape through the cut scenes; fov only while riding

Host and pc/ only (host/gfx/nullgraphicsman.*, pc/cutscene.cpp (new), pc/fov.cpp, plat/settings.c). The PS2 build is
untouched. Patch W1_01 is in round W1's scratch.

- **The cut-scene stretch is the game's own effect, and the PS2 has it too.**
  - cCutSceneTransitionMan::FindTVParameters derives the cut-scene TV format from the regular one: format 1 (a
    letterbox: the band from line 56 to 392 of 448), with the projection's x times 0.75 and y times 0.63.
  - tNISList::Play starts it with StartCutScene. It blends in over half a second through SetTVDisplayFormat1: the
    bars slide in while the view zooms out and squashes. ForceToRegularMode snaps back.
  - 0.75 / 0.63 = 1.19, so the 3D is 19% too wide for its height. On the PS2 that happens inside its 16:9 band.
  - Measured on the Snow Jam intro (lockstep; the script camera runs on across the snap from f3155 to f3156): the
    cut-scene picture is the gameplay one scaled rx 0.752, ry 0.632 at 4:3 widescreen 0, and 0.751 / 0.632 at 16:9.
    At 16:9 the band is 2.37:1.
  - The 16:9 centre crop of either picture is the 4:3 one (rx = ry = 1.000). The host reproduced the PS2 exactly.
- **Character select is correct.** At Select Character (f1200) and Setup Character (f1500), 16:9 vs 4:3 widescreen
  0 gives rx = ry = 1.000 (the same pixels).
  - The reference PCSX2 clip shows the PS2's 4:3 output stretched to 16:9: its 2D is about 1.33 times wider than the
    port's native 2D at the same height. Its riders therefore look a third wider. The port's have the PS2's true
    shape.
- **`cutscene_letterbox`** (SETTINGS.md; auto: off unless widescreen = 0; classic: on).
  - The host keeps two formats apart: the regular one (SetTVDisplayFormat: the game's options, the video engine) and
    the cut-scene manager's requests (SetTVDisplayFormat1, whose only caller is that manager).
  - applyTVFormat puts one of them in effect, the request only while the letterbox is on. The game reads back the
    one in effect, so FindTVParameters, the HUD's letterbox scaling and the transitions' band
    (FigureOutTransitionUVs) follow the picture. A change applies from the next frame.
  - With it off, the intro keeps the gameplay's picture: f3155 -> f3156 measures rx = ry = 1.000 (before:
    0.751 / 0.632). The song widget and "Press X to skip" sit where they do in the race.
  - One side effect: for 4 frames after the cut scene, a lens flare's fade differs (its occlusion history came from
    the other framing).
- **fov only while riding** (the user's rule: FOV affects gameplay only, not cutscenes).
  - The decision uses the game's own state: the current view's camera (Game->ViewMan->PlayerCamera[m_uiCurrentView])
    and its Controller.
  - pc/fov.cpp's RidingWeight is 1 when all of these hold:
    - the projection's fov is that camera's View;
    - its controller is the chase controller;
    - no replay plays (cReplay::State 1-9, the chase camera's IsInReplay).
  - Otherwise it is 0. On the chase camera, the algorithm list's lens weights scale it, as cCamera::updateCamMat
    blends View. The post-race (68-73) and replay (74, 93-97) algorithms count 0, so a blended switch ramps.
  - It is decided at each SetViewportPerspective call, so there is no frame lag (mFovRace is removed). Each call gives
    the records and the immediate draws one factor.

  | Where (observed in hidden runs unless noted) | eGFState | controller: algorithms | fov |
  |---|---|---|---|
  | Intro NIS | 10, 1, 2 | script: 86, 87 | off |
  | Start gate, riding | 3, 4 | chase: 61 | on |
  | Knockdowns (RECOVER), a crash into rocks, OFF LIMITS resets | 4 | chase: 61 throughout | on |
  | Handplant slow camera (by code: processInput) | 4 | chase: 66, blended | on |
  | Course volume cameras (by code: in-game triggers) | 4 | chase: 90-92 | on |
  | Finish line, then the results | 5 | chase: 68 (POST_RACE_1) blended in over 57 frames | ramps off with the blend |
  | Auto replay | 3, 4, replay state 1 | chase: 61, 91 (replay triggers); IsInReplay | off |
  | Split screen (by code) | | each view's own camera (m_uiCurrentView) | per view |
  | Front end, podium NIS | no game / 12 | (FE camera) / script | off |

  - Script -> chase at the gate is a cut: OnEndObjectUse switches the controller and snaps it, and the fov steps
    there. The finish is blended, and the fov ramps with it. The replay starts on a cut.
- **Evidence** (hidden Windows D3D11, `SSX3_LOCKSTEP=1`, the real-FE Snow Jam route):
  - At 16:9, fov 30 vs fov 0 (after the fix): byte-identical through f3310, wider from f3312 (mean difference
    29.8, then 46-48). Before the fix the two differed from f2895, the NIS's second frame.
  - At fov 30 from f3316, the fix and the HEAD build give identical frames (f3312 / f3314 differ by 0.02 / 0.05: the
    lens flares' occlusion history).
  - At 4:3 widescreen 0, fov 0, the fix and HEAD give byte-identical frames and windows: the front end, character
    select, the intro and the race (37 frames).
  - At 21:9 (2520 x 1080), fov 5: the front end is identical, and the intro has no bars and no squash.
  - A full race at fov 30 (not lockstep), the fov factor from a scratch log: 1 through the NIS, 0.582 from the gate
    (f3310), then a smooth ramp with the finish's post-race blend (0.588 at f19345 to 1.0 at f19404, 59 frames). It
    stays 1 through the auto replay (to f20400).
  - Gates: trap_check 0 on both binaries, cc_check 0 fatal, odr_check 0 new, classic_check identical (3000 ticks),
    override_check 0.

## S11 results (round S11, 2026-12-04): stretch spots; the title's backdrop; the snowflakes across the window

Host only (host/gfx/stretchspots.cpp (new), overlay.cpp, uigroups.cpp, gfxdraw.h, pcgraphicsman.h, d3d11backend.cpp,
host/plat/settings.c). The PS2 build is untouched. Patch S11_01 is in round S11's scratch.

- **Stretch spots (`ui_stretch`, SETTINGS.md).** The user picks the places where the 2D leaves its native layout; a
  spot is one such pick: a name, a screen of the game's UI and some of its top-level widgets (stretchspots.cpp's
  table). The list in `ui_stretch` turns spots on (default `title,snow`; empty or `none`: none). Spots apply with
  `ui=native` only, in every `ui_images` mode; `classic = 1` turns them all off.
- **The key: the screen's hash name and the widget's hash name.** uigroups.cpp's tag now also carries the hash name
  of the widget's cUIScreen (cUIThing::mpScreen, its header's first word: tHashName32 of the screen file's name, as
  "06title" = 0x03DB0B45). Not the UI state: the front end's states all have mHashName 0. Not textures: the title's
  ice art is drawn from the main menu's backdrop texture (1562). Not boxes: the flakes move. Widget names that could
  not be recovered from their hashes are kept as hashes, with what they are beside them.
- **Three ways out of the layout** (each part has one for its textured draws and one for its fills):
  - stretch (kGfxOverlayStretch): across the picture, mActiveSpace (X only, as `ui=stretch`).
  - cover (kGfxOverlayCover): the 4:3 layout scaled by k (the picture's width over its 4:3 width) in both
    directions, its bottom on the picture's bottom, the top cropped (d3d11backend's mCover).
  - spread (kGfxOverlaySpread): a sprite at its own size, its centre's x moved to 320 + (x - 320) k: the centred
    layout shifted by (cx / 640) (picture width - 4:3 width) for that draw, with a scissor across the whole picture
    when the game's is the full screen. What crosses the 4:3 screen crosses the window in the same frames (k times
    as fast).
  - stretchSpots() runs after the grouping (and wideParts), before extendEdges, which adds no strips to these
    classes. The software back end draws them on its 4:3 grid as before. At 4:3 (k = 1) every way is the native
    layout, byte for byte.
- **Spot `title`** ("06title"): its sky "bg" (0x687: two gradient fills, already screen-wide) and the two halves of
  its ice art, 0x08FD646E (box -84 .. 412 x 54 .. 461) and 0x0302644E (316 .. 716 x 203 .. 539), stretched. The
  logo ("logo2"), the prompt (0x0C583950, which holds "tReal") and the copyright (0x0CF73870) stay native, centred.
  The left mountain no longer streaks (ui_images=extend) or ends at the 4:3 edge; the stretch is 20% at 16:10, 33% at
  16:9, 79% at 3440 x 1440 and 167% at 32:9. `title:cover` scales the backdrop uniformly instead: it zooms the sky's
  white haze too (a "bg" fill lies over the art's foot), so 21:9 and 32:9 turn pale and the left peak is cut; stretch
  stays the default (the coordinator's call from the frames).
- **Spot `snow`: the flying snowflakes are UI widgets.** No particle effect: sprites of texture 1555, each a top-level
  widget animated by its screen's keyframe thread (cUIScreen_playFrame).
  - "snowanim" (0x056D8BBD), cFEStateBackground's screen, an explicit-list state drawn through the whole front end
    (the title and every menu): about 20 flakes, each crossing from x -50 to x 690 in 400 .. 600 frames of a 600-frame
    loop (resting off its path between passes), each drawn twice per frame at one place. At HEAD the 4:3 picture's
    scissor cut them at its edges.
  - "transition" (0x05AFE15E), cFEStateTransition (handleEvent 0, with menu sound 15): the sweep between menus, about
    30 large flakes from x -960 to 700 in 40 frames, and a white wipe (0x0A8BF5E6, untextured: its left at -100, its
    right edge sweeping right). At HEAD the wipe was clipped to the 4:3 picture until its right edge passed x 632,
    when S10's fill rule spread it over the window at once.
  - The spot spreads the flakes (each at its own size, crossing the window in the PS2's time) and stretches the wipe.
    "whitefade" (0x00AB3C45) is a screen-wide fill already.
- **The title's lifetime** (hidden Windows, lockstep, no intro movies; the default `ui_stretch`): the boot check
  (memory card) to frame 271, a black frame, then the title fades in under a screen-wide dimmer (frames 276 .. 280)
  that covers the stretched backdrop as the rest; the idle loop; Start at frame 900. The hand-over, frame by frame
  (every 4 frames; the same at 16:10, 16:9, 21:9 and 32:9): 900 .. 928 the sweep's flakes cross the whole window
  over the stretched title while the white wipe follows them (stretched with them); 928 .. 932 the white fade covers
  the window (the title almost gone); 936 the main menu fades in with its own backdrop centred (S10's extend strips
  beyond it); 940 .. 948 it settles. No frame shows the stretched title and the centred menu together, so the change
  of shape is hidden by the white and is not jarring. What remains is the main menu itself at 21:9 and 32:9: its
  ice-mountain art and white gradient end at the 4:3 edges (the plain FE blue and the strips beyond). Proposed next
  spot (not built): the main menu's backdrop, screen 0x08065FDE (its "bg" fill and its art widgets), stretched like
  the title's, so the title hands over to a backdrop of the same width.
- **Checked** (hidden Windows at 1440 x 1080, 1920 x 1200, 2560 x 1440, 3440 x 1440, 5120 x 1440; the real FE
  route): the title's fade in, idle and hand-over, the flakes on the main menu, Select / Setup Character, Select
  Peak (round S11's scratch: `ev/`; frames in `runs/t_<size>`, HEAD's in `runs/h_<size>`). A flake's path:
  `ev/trails_3440_head_vs_s11.png`, the brightest of frames 440 .. 1000 at 3440 x 1440: at HEAD the trails stop at the
  4:3 picture's edges; with `snow` they run from window edge to window edge, each stamp at the flake's own size. Only
  the spots' parts
  change: a block diff of the FE frames against HEAD marks the flakes alone. `ui_stretch` empty: 31 of 31 frames
  byte-identical to HEAD at 2560 x 1440 (title, hand-over, FE menus). 4:3 (1440 x 1080): byte-identical to HEAD with
  the default and with `title:cover,snow` (31 of 31 each). A race (Snow Jam through the debug FE, 2560 x 1440, three
  frames): byte-identical. trap_check 0 on both binaries, cc_check 0 fatal, odr_check 0 new, override_check 0,
  classic_check identical (3000 ticks).
- **Caveats.** A spot names hashes: a widget renamed or a screen replaced in the data (a mod) drops out of its spot
  and is drawn native. The flakes of `snow` keep their PS2 timing, so they move k times as fast across a wide window
  (the brief's choice: the same crossing time), and the sweep between menus is sparser on a wide window (its 30 or so
  flakes over k times the width; at 32:9 the window still fills with them by frame 920). The white wipe of the
  transition is stretched: its left edge, off the screen at -100, stays off the window.

## S12 results (round S12, 2026-12-04): the menus' frame at the window's edges

Host only (host/gfx/stretchspots.cpp, uigroups.cpp, gfxdraw.h / .cpp, overlay.cpp, pcgraphicsman.h, d3d11backend.cpp,
host/plat/settings.c). The PS2 build is untouched. Patch S12_01 is in round S12's scratch.

- **The frame's parts (the user's question: one element or several?).** Several. One widget of every menu screen,
  0x0A7F2263 (its name is not in the ELF), draws six quads: the "3" (a sprite of the FE atlas, with the screen's
  title drawn over it by another widget), the left bar (an untextured fill, x 0 .. 23 x 88 .. 368), the rounded
  corner (a sprite, 1 .. 201 x 379 .. 444), the bottom bar with its swoosh (a second sprite, 203 .. 528 x 415 .. 444),
  the thin strip under it (a fill, 1 .. 437 x 445 .. 460) and the description panel (a fill: -14 .. 276 x 118 .. 427
  in the main menu, -56 .. 457 x 345 .. 433 along the bottom in most submenus). The top line is another widget,
  0x0B626874: the title's dot (54 .. 58), the line (a gradient fill from about x 280 to the logo), its end past the
  right edge (599 .. 646) and the "ssx3" logo ("ssx3logo", 520 .. 611). The "3" sits where each screen puts it: off
  the top left (main menu, Select Character, My Rules), inside the left third (Select Peak / Mode / Event, x 65 ..
  205), or at the top right under the logo (Options, Game Options; Setup Character draws it as a widget of its own,
  0x0D27E835). The backdrop is "bg" (the sky's fill, the ice art, the white gradient) and "art", or the ice art's two
  pieces (0x08FD646E, as the title's left half; 0x0832D0CE) named directly. The rules are "horizontal dash" and
  "vertical dash". Game Options nests the whole frame inside its "art"; Sound Options inside one top-level widget.
- **Finding them: marked widgets (uigroups.cpp).** The S11 tag names a draw's top-level widget only, and Game Options
  / Sound Options draw the frame two levels down. GfxUiMarkParts names the widgets of interest (the frame, the top
  line, the logo, the lone "3", "bg", "art", the ice art's pieces, the two dashes); cUIGroup::render2D notes the
  innermost marked widget a draw is made in (sGfxDraw::mUiPart), without changing the tags (so S10's grouping is
  unchanged). The screens sharing the frame are the screens with a draw inside 0x0A7F2263 this frame: no list of
  screens to keep (seen: "07main_men", "08sel_char", "09set_char", "femap_template" (Select Peak / Mode / Event),
  "11my_rules" (also Graphics Options and the other lists of its kind), "18options", "19game_opt", Controls, Sound
  Options, Equip Gear, Rider Details, Music, Credits).
- **The layout (spot `femenu`, on by default; stretchspots.cpp menuFrame).** A new class, kGfxOverlayWarp: a draw's
  x maps linearly through two knots of the layout, each drawn where the 4:3 layout against an edge puts it
  (eGfxWarpEdge: the window's left edge, centred, the right edge, or spread: where the stretched backdrop has a given
  point). Both knots at one edge: moved whole; one at each: stretched between. Per part of the frame:
  - sprites (the "3", the corner, the logo) go whole to the edge of the third their centre is in; the middle third
    stays centred. The "3" off the top left and the "3" of Select Peak (x 65 .. 205) go left; the "3" of Options,
    Game Options and Setup Character goes right, the logo on it with it. Sound Options draws its "3" from a widget
    of its own (not marked): a wide unmarked sprite running off the top in an outer third counts as a "3".
  - the logo on the top line with no "3" under it is spread: at its own size, where the stretched backdrop has the
    point its centre had (S11's spread), so it sits on the same shade of the white gradient as at 4:3 (anchored to
    the right edge it lay on the gradient's white end and almost vanished).
  - fills touching an edge: narrow ones (under 80 wide: the left bar) move whole; wide ones (the description panel,
    the strip under the bottom bar) reach from the edge to their far end, which stays where the menu has it (the
    panel's right edge on the divider). A fill's other end follows a moved sprite or bar it ends on: the top line runs
    from its centred start to the logo, its end piece from the logo to the right edge.
  - a centred sprite continuing a moved one (abutting it on the same rows): the bottom bar. It is cut in three
    (sliceDraw): its start (12 units, the notch beside the corner) moves with the corner, the next column (1 unit,
    plain bar) stretches across the gap, the rest (the bar and its swoosh) stays centred under the button help, as on
    the PS2 where the swoosh ends under the help, short of the right edge. The pieces are drawn in the bar's place.
  - the screen's title (text in the title slot, x 60 .. 400 x 34 .. 66, right of the top line's dot) moves with the
    left edge, so it stays in the "3" and by its dot.
  - the backdrop ("bg", "art", the ice art's pieces: fills, and art at least 40% of the screen high) is stretched
    across the window as the title's (S11), so the title hands over to a backdrop of the same width.
  - everything else stays centred and native: the menus, the highlight bars (their S10 extend strips still run to
    the window's edge where they touch the screen's), the dashes, the description and help text, the riders.
- **Window edges, not ui_width.** The frame is the border of the screen around a backdrop stretched to the window:
  against the middle `ui_width` part (the HUD's choice) the "3", which runs off the screen's top left by design, would
  be cut by a line in the middle of a 32:9 picture with the stretched backdrop beyond it. Up to 2.4:1 (every 21:9
  monitor) the two are the same.
- **Transitions.** The parts keep their keyframes (fades, slides): the warp maps each frame's positions, so the "3"
  fades in at the window's edge on the title -> main menu hand-over, and the frame does not jump between screens
  (main menu -> Select Character -> ... -> My Rules and back: the parts of both screens sit on the same edges).
- **4:3 and off.** At 4:3 (and narrower) menuFrame returns at once: frames byte-identical to HEAD. `femenu` out of
  `ui_stretch` (or `ui_stretch =`, or classic) marks no widgets and moves nothing: byte-identical to HEAD.
- **Evidence** (round S12's scratch, `runs/` and `ev/`): the route re.txt (title -> main menu -> Select Character ->
  Setup Character -> Select Peak / Mode / Event -> My Rules, back to the main menu, Options -> Game Options) at
  1440x1080, 1920x1080, 1920x1200, 2560x1080, 2560x1440, 3440x1440 and 5120x1440; rx.txt (Equip Gear, Rider Details,
  Music, Sound Options, Credits) at 2560x1080 and 5120x1440. Sheets: cmp_43head_169new.png (the user's comparison:
  4:3 HEAD beside 16:9 new, 8 screens), sizes_mainmenu.png, handover_3440.png, trans_main_selchar_3440.png,
  trans_back_3440.png, logo_strips.png (the logo at 4:3 HEAD, 16:9 and 21:9 on the same shade),
  more_screens_2560x1080.png, soundopt_top_fixed.png. Byte-identical to HEAD: 1440x1080 (67 of 67 frames),
  `ui_stretch =` at 2560x1440 (67 of 67), `ui_stretch = title,snow` (HEAD's default) at 2560x1440 (67 of 67), a
  race at 2560x1440 and its pause screen.
- **Caveats.** The parts are found by hash names of the FE's widgets (a mod renaming them loses the layout, falling
  back to the centred 4:3 frame); the title slot is a rectangle of the layout, not a widget. The dashed dividers stay
  native (they belong to the menus). At 32:9 the description panel and the bottom bar become very long; the frame is
  still the PS2's shape. The spot is one switch: the parts cannot be picked one by one.

## V1 results (round V1, 2026-12-05): one list of the visual gaps; the terrain shine; world pass 2

**The list.** VISUAL_GAPS.md (new) replaces the Open lists above and in TERRAIN / MODELS / VU1: every item checked
against the code and frame dumps (Snow Jam race to the results and replay, Happiness Jam, a Peak 2 race, split
screen, CTM, the FE), ranked by visibility, with the PCSX2 captures that the open items need. Most old items were
closed in later rounds (lit instances S4, snow box and splines S9, shadows, flares, fog and tint S7, sparkles G1).
Two were still missing: the terrain shine and world pass 2.

**Terrain shine** [F for the PS2 side, TERRAIN §6; G where tagged]:
- Patches with flags 0x600000 (3,895 of 30,644) get a second pass: texture `m_sTextures[2]`, or the Bezier
  manager's `mSpecTexID` when that is negative; CLAMP_2 clamp on both axes; ALPHA_2 Cs x Ad + Cd (mode 17) with
  flag 0x400000, else Cs x FIX + Cd with FIX 0x80; bilinear, mipmapped, colour 0x80.
- UV per vertex = (n, 1) x M_shine, n the patch normal at the grid point (`computePatchNormals`' convention:
  normalize(dP/dt x dP/ds)). M_shine = base x (A x B) from the camera (`Render_B370`). The base matrix was the
  missing piece since S2: `__sti__all_in_one_render_cpp` writes `cPS2BezierMan_shineBaseMatrix`, the bias matrix
  that the models' reflection uses too (TERRAIN §6).
- Host: `AddPatch` stores M_shine's x / y columns in the record (`ShineMatrix`, pcgraphicsman.cpp). `queueShadows`
  places the shine draw right after its patch's draw (`shinePass`, shadows.cpp), before the projector passes [G:
  that order]. Off with `SSX3_GFX_SHINE=0` or the debug menu's Disable Patch Reflection. `SSX3_GFX_STATS` counts
  the passes.
- Counts (passes per frame): Snow Jam race 4-15, split screen up to 24, Happiness Jam 16.9 mean and 107 most (the
  ice cave), Peak 2 1.3 mean, CTM rare.
- Frames (before / after / difference, scratch `v1/frames`): the race's start slope at 0:07, +7 over 37% of the
  frame; the icy half-pipe wall at 2:17, +7.6 mean, up to +53; Happiness Jam's ice cave at 2:22, +8.3 mean over
  the frame. The D3D11 and software back ends agree: in the cave the sheen is (+5.4, +7.5, +9.8) on D3D11 and
  (+5.4, +7.4, +9.6) on the software back end, and the two back ends differ by 0.22 mean (0.03 before). On the wall
  both add +7.6.

**World pass 2** (the old `TODO(S5)`):
- A mesh context with split contexts (flags bits 1-2) gets a second record after its first, for the opaque and
  both translucent records. The record takes texture 1 (draw-state word 4 high), ALPHA_2 (word 1 bits 7-11, FIX_2
  word 0 bits 20-27) and CLAMP_2 (word 0 bits 4-5) (`addMeshPass2`, pcgraphicsman.cpp).
- UV: texgen 0x100 (the normal array) through the pass-2 matrix (gfxdraw.cpp, `mUvMode` 8). On unlit instances the
  third array holds the colours, read as ITOF15 normals (MODELS §4). Model flag 2's reflection matrix (`RenderModel`
  draft): (world x view', translation cleared) x the bias matrix, with view' turned to face the instance's box
  centre.
- Texgen 0x40 / 0x80 / 0x200 are counted but not drawn (0 seen in every run), as are contexts without texture 1
  (0 seen). Off with `SSX3_GFX_PASS2=0`.
- 0-20 records per frame. All are on unlit instances, whose colour "normals" put the UV near the environment map's
  centre, so on screen the pass changes under 8 levels (split screen frame 6,800: mean 0.05).

**Cost.** D3D11 Draw (CPU) means before / after, from the stats lines of the hidden lockstep runs: race 0.447 /
0.396 ms, split screen 0.488 / 0.458, CTM 0.274 / 0.276. That is within the runs' noise. The GPU work is up to 107
more 64-vertex patch draws a frame (16.9 mean in the cave).

**Destination alpha (VISUAL_GAPS #2 -> #9).** A counter in a scratch software build: per frame 1,200-10,500 pixels
blend with Ad above 0x80, which D3D11's UNORM frame clamps at 1.0. They are off by 1.2-2.9 levels on average. The
worst frame is the race results over the replay: 52,383 pixels, off by 3.6, where D3D11 and the software back end
differ by 0.26 mean in all. Left open, with the fix in the table.

**Gates** (final -O2 build, the patch on fork 399b6286):
- classic_check identical (3,000 ticks); the determinism audit OK;
- cc_check equal to the base build's (0 fatal); override_check 0 findings (on a patched clone); odr_check 5 (2
  outside the baseline), the same as the base build (`cARGBMenuItem` / `cExpandMenuItem` D2: not new);
- trap_check 0 on Linux and Windows, at -O2 and -O0. The Windows -O2 build had counted 1: a jump table in
  libunwind decoded as `ud2`. trap_check now skips data in code (O2.md).

## V2 results (round V2, 2026-12-05): the Snow Jam white streaks (the terrain shine's alpha and depth)

**The report.** The play-test (ssx3_online.bat, Snow Jam race, the -O2 build of fork 15d08d58, the PCSX2
texture pack): a white streak on parts of the terrain, also visible through the whole map. A regression.

**Bisect** (hidden lockstep Windows runs of the race, frames every 600; D3D11 with the pack, and D3D11 with the
software back end teed, which drops the pack): `SSX3_GFX_SHINE=0` removes it all, `SSX3_GFX_PASS2=0` changes
nothing, and the build before V1 draws what SHINE=0 draws. So it is V1's terrain shine; -O2, T2-T5A and N2A / N3A
are not involved.

**Two causes** [F]:
1. *Strength.* ALPHA_2 mode 17 is Cs x Ad + Cd. V1 guessed Ad was the lightmap pass's alpha (Snow Jam's light pages:
   means 0x5F-0x6D, up to 0xFF). On the PS2 no context-2 pass writes the frame alpha: `flipDisplayBuffers` sets
   FRAME_2 with FBMSK 0xFF000000 (FRAME_1 with 0). So Ad is the base pass's As, the base texel's alpha, and the shine
   patches' base images (235, 236, 238-242) hold a gloss mask there: 0-81 of 0x80, means 6-19 (plain snow, image 205,
   holds 0x80). V1's shine came out 5-15 times too strong; with the user's pack, whose texture 62 (the shine's
   sparkle texture, 32 x 32 natively) is a 128 x 128 BC7 image, it read as white streaks.
2. *Depth.* `shinePass` copied the patch record's draw state, and patch records carry no tests (`addRecord`; the
   back ends draw patches with the terrain's fixed tests). So the shine had no Z test and showed through everything
   in front of its patch: at 0:57 (frame 6,600) patch 0005f308's shine (w 11,185-16,219) over the half-pipe floor (w
   under 2,500), on both back ends. The PS2 draws it with DrawPatches' pushed state: TEST from the patch's word 1
   (ZTST GEQUAL; ATE, ATST ALWAYS) and ZBUF's ZMSK from bit 22 (Z writes on).

The strength is what a play test showed: the depth test alone (a scratch build) leaves the streaks as they were (1:07:
+25.6 either way; 2:07: 4.57 -> 4.55), since a leaked glint is scaled by the nearer surface's alpha. The leak shows
once the alpha is right: with the alpha fix alone, a white swoosh beside the rider at 0:57 (+0.44 mean against +0.12
with both).

**Fix** (host/gfx only; TERRAIN §6 updated):
- The terrain's frame alpha is the base pass's: `GfxTerrainShade` (software) and `TerrainPs` (D3D11).
- The context-2 passes mask the alpha byte (`kGfxWriteNoAlpha`): the shine, the projector shadows, world pass 2 and
  the riders' environment pass.
- `shinePass` decodes the tests from the patch's word 1, as `StateFromDrawState` does.

**Numbers** (the shine's share: shine on minus `SSX3_GFX_SHINE=0`, mean, and the pixels brighter by more than 16):
- D3D11 with the pack: the half-pipe wall at 1:07 (7,200) +25.6 / 40% before, +3.9 / 7.8% after; the half-pipe at
  0:57 (6,600) +3.1 / 5.3% -> +0.1 / 0.2%; 2:07 (10,800, the glow at the lower left) +4.6 / 11% -> 0.0; frame 22,200
  +3.1 / 3.9% -> +0.1.
- D3D11 without the pack: the start slope at 0:07 (3,600) +7.0 -> +0.6; the wall at 1:07 +16.7 -> +2.5 (13% of the
  pixels above +8); the ice wall at 2:17 (11,400) +3.5 -> +0.3. V1's figures for these spots were the wrong Ad's.
- The two fixes apart: the alpha fix alone gives the same frames at 3,600, 7,200 and 11,400, so the depth test takes
  no shine where the patch is in front; at 6,600 and 10,800 the alpha fix alone still leaks (max +145 and +34).
- D3D11 against the software back end (mean |d|): 0.37 at 6,600 (0.77 before), 1.29 at 7,200 (3.29), 1.32 at 11,400
  (1.71).
- Happiness Jam (no pack): the ice cave at 2:22 (13,800) +0.59 mean, 3.2% of the pixels above +8, up to +43 (V1:
  +8.3, 52%); at 3:05 (11,200) +2.9, 21% above +8. The back ends agree: +0.59 / +0.53 in the cave, 0.09 mean apart.

**The online loopback** (the user's mode; `tools/online/loopback_race.sh`, the rendering client with the pack): on
the fixed build the client stopped before frame 1,200 with `[rollback] FATAL: out of host memory (34 full copies of
22746664 bytes)`, beside the pack's 368 MB preload in the 32-bit process. This round allocates nothing new; the
renderer is the race's, so the race runs above stand for it. Left to the online rounds.

**Cost.** No draws added or removed. D3D11 Draw (CPU) 0.461 ms mean before, 0.503 after over the race (the alpha fix
alone: 0.535, the same draws: the runs' noise).

**Gates** (the -O2 build with the patch on fork 15d08d58, and -O0): the determinism audit OK; trap_check 0 on Linux
and Windows at -O2 and -O0; cc_check equal to the base build's (0 fatal); override_check 0 (a patched clone);
odr_check 5 (2 outside the baseline), the same as the base build; classic_check identical (3,000 ticks) at -O2 and
-O0.

**Frames for the user**: `review/v2/` (before | after | difference x 4).

## S13 results (round S13, 2026-12-06): the pause menu's MComm frame at the window's edges (S13b: the default)

The request (2026-12-06): give the pause menu the dynamic aspect ratio treatment the main menu has. Its background
mountain image, the top-right MCOMM widget and the left side bar stretch and sit wrong: find which components are
separate widgets, anchor them properly, and propose a design that works at every aspect ratio.

Host only (host/gfx/stretchspots.cpp, pcgraphicsman.h; debug logs in uigroups.cpp and overlay.cpp). The PS2 build is
untouched. S13 proposed two layouts behind a spot off by default; the user chose `pause:edges`, which S13b made the
only layout of `pause`, on by default ("S13b" below). The two-variant text below is S13's record.

**Why it looked wrong (the user's 16:9 screenshot).** S10 keeps the MComm whole and centred: its backdrop pieces are
screen-wide images (kGfxOverlayImage) and `ui_images=extend` continues each one's edge column across the side bars.
The ice mountain is a sprite running past the screen's right edge (x 319 .. 815), so its edge column streaks to the
window's edge; the readout's housing and blue bar sit at the 4:3 edge with their last column streaked beyond (the
seam line a play test showed); the menu's grey panel starts off the screen's left edge (x -15) and is cut at the 4:3 edge,
with the gradient's strip beyond it. The bottom panel's two fills are screen-wide fills, stretched with the window, so
the diagonal under the button help moves and flattens.

**The parts.** Two UI states draw the pause screen: the MComm frame is explicit state 0x29's screen 0x0CEE25E5 (it is
under every MComm page) plus its snowflakes (screen 0x08D850C1), and the page is the pause state's (0x037EEBB5, screen
0x05A57E05; Audio: state 0x10, screen 0x0C8A77C1; Options: 0x061777D3; the Restart and Quit dialogs: 0x04A83D57).
Boxes in the 640 x 448 layout (SSX3_UI_TREE, SSX3_UI_LOG_DRAWS=2):

| Part | Widget (hash) | Draws | Box | Today (S10) | S13 `pause` (centred page, not chosen) | `pause:edges` (S13b: `pause`, the default) |
|---|---|---|---|---|---|---|
| backdrop gradient | "bg" 0x00000687: fill 0x07AC4687 | 1 fill | the screen | across the window | the same | the same |
| ice mountain | "bg": 0x08FD646E | sprite, tex 1603 | 319..815 x 95..502 | centred, its edge streaked | right edge, own shape | the same |
| "MCOMM" watermark | "bg": 0x03A64367 | sprite, tex 1604 | 363..663 x 308..364 | centred | right edge (with the mountain) | the same |
| snowflakes | screen 0x08D850C1: 20 widgets | sprites, tex 1599, drifting | the screen | inside the 4:3 area | spread across the window (S11) | the same |
| top edge, top bar | 0x000076A1 (pieces 0x055B6514 / 0655B714 / 05BC1154, 00006D43 / 42 / 41) | 6 sprites, tex 1605 | 0..256 / 256..383 / 383..639 x -1..19; 0..128 / 128..384 / 383..639 x 7..87 | centred, strips | cut at a seam at x 200: the left notch (61..78) at the left edge, the step (371..388) and the readout's housing at the right edge | the same |
| signal bars | 0x000076A1 (0x0F690331-5, 0x0DF693F1-5) | 10 sprites, tex 1599 | 423..458 x 32..64 | centred | right edge | the same |
| readout | 0x093E3FD4 (icon 0x084837DB, minus 0x08C4FBE2, text 0x0C7D3445) | sprite tex 1604, a fill, glyphs | 476..595 x 27..57 | centred | right edge | the same |
| bottom bar | 0x000076A1 (0x0D5D60B4 / 0BD5D754 / 05DC4A54) | 3 sprites, tex 1605 | 0..256 / 256..383 / 383..639 x 420..448 | centred, strips | seams at x 100 and 560: its ends at the edges, its middle (the notches at 169..188 under the white bar and 454..473 under the help) with the page | middle at the left edge |
| bottom panel | 0x0B5245F4: light 0x07A122E7, dark 0x0CBB69A7 | 2 fills (trapezoids) | -12..444 x 362..437; 380..766 x 353..432 | stretched (screen-wide fills) | the same seams: light from the left edge, the dark one's diagonal with the help, to the right edge | diagonal at the left |
| menu items | 0x00053C55 | glyphs, tex 1501 | 200..288 x 95..260 | centred | centred | left edge |
| icon column, white bar, panel | 0x064E4980 (white bar 0x0473A1A5, panel 0x08460DC9) | 36 fills (the icons are vector fills) | panel -15..180 x 84..353, bar 106..178 | centred, the panel cut at the 4:3 edge | the panel cut at a seam at x 0: its first column runs to the window's left edge; the rest centred | the page at the left edge (the panel at its own width) |
| description | 0x03253174 (text 0x006EC330) | glyphs | 49..213 x 373..386 | centred | centred | left edge |
| button help | 0x09CBB693 | glyphs, buttons tex 1600 | 438..531 x 361..394 | centred | centred | left edge |
| a page's title (Audio, Options, Message Center) | 0x0A8B05E5 (its line 0x00B2B7E2) | fills, glyphs | -22..402 x 43..85 (Message Center -33..405) | centred, cut | left edge whole (as S12's screen titles) | the same |
| dialogs (Restart, Quit) | screen 0x04A83D57 | box 0x00376566, text | 95..552 x 115..323 | centred | centred | centred |

Transitions (4:3 HEAD and both spots, every 4 frames): on Start the frame's bars and readout slide in and the
backdrop and mountain fade in over the race for about 24 frames, then the page appears; on Return the pause ends in
one frame (a cut). The parts keep their keyframes: the seams map each frame's positions, so the bars slide in at the
window's edges.

**The mechanism (stretchspots.cpp pauseFrame, spot `pause`; the alternative `pause:edges`).**
- seamDraw: a draw is cut at seams, one-unit columns of the layout chosen in the art's plain columns (found in the 4:3
  frames: the top bar plain over 78..371, the bottom bar over 2..169, 188..383, 391..454 and 473..639). Each side of a
  seam is drawn at its edge at its own shape (kGfxOverlayWarp, both knots at one edge) and the seam's column is
  stretched from one edge to the other, so a bar stays one piece across the gap. A draw across seams is clipped
  (triangles cut by the columns and fanned again, every attribute interpolated), so the fills' slanted sides (the
  diagonal) keep their shape; the pieces are drawn in the draw's place (placePieces). S12's sliceDraw cuts only
  axis-aligned quads.
- The page is every other screen drawn while the frame (0x0CEE25E5) is up. A fill of the page reaching the screen's left
  edge (and not the right) gets a seam at x 0 (the pause menu's panel); a low widget reaching it (a page's title with
  its line) moves to the left edge whole. `pause:edges` moves every page that is not a dialog (a box centred on the
  screen, clear of its sides) to the left edge whole, and the bottom bar's middle and the dark diagonal with it; a
  dialog stays centred. The page edge is decided per frame from every page drawn, so the pause menu's first frames (the
  help alone) already go left. Opening Restart's or Quit's dialog moves the bottom bar's middle and the diagonal from
  the left to the centre (the dialog replaces the page): a jump that `pause` does not have.
- Keys: screen and widget hash names, as S11 / S12. The career MComm shares the frame and the rules: the free roam's
  pause menu (Return, Messages, Audio, Options, Quit) and the Message Center (screen 0x0C046722, its title widget the
  same 0x0A8B05E5) were checked (route: World Circuit through the debug FE, Cross skipping the opening movie, Start in
  free roam); the transport map was not reached.

**The two variants (the real choice: where the menu sits).**
- `pause` (S12's way): the frame at the window's edges, the page centred and native; the menu's grey panel runs from the
  window's left edge to the white bar (at 32:9 a wide grey slab); the button help and the diagonal centred. The
  mountain and the readout at the right edge, the snowflakes spread.
- `pause:edges`: the frame the same; the menu with its panel (at its own width), the description and the help against
  the window's left edge, the dark diagonal with the help; Audio and Options against the left edge too; dialogs centred.
  On 21:9 and 32:9 the middle of the window is backdrop only.
- Not proposed: stretching the mountain (the play-test report of stretching; it keeps its shape, cut at the right edge as at
  4:3) or scaling it up (it would cover the readout's corner).

**Checked** (hidden lockstep Windows, `SSX3_CLOCK=1`, the race's pause route through the debug FE: pause, Restart's
dialog, Audio, Options, Quit's dialog, Return) at 1440x1080, 1920x1200, 1920x1080, 2560x1080, 3440x1440 and 5120x1440,
HEAD and both variants, 56 frames each. Byte-identical to HEAD: 4:3 with `pause` and with `pause:edges` (56 of 56
each); the spot off at 2560x1080 (56 of 56); the race HUD before the pause; the FE menus with `pause:edges` on (S12's
route re.txt at 2560x1080, 68 of 68). Only the pause's frames change. After Return the race differs from run to run
at HEAD too (HEAD against HEAD at 1920x1080: the 14 frames after Return differ, every pause frame is identical: the
Cross that picks Return reaches the race or not), so those frames are not a test of this change.
Gates (the patch on fe2bcf28, -O0): classic_check identical (3,000 ticks); trap_check 0 on Linux and Windows;
odr_check 4 (0 outside the baseline); override_check 0 findings; cc_check and pun_check counts equal to HEAD's;
layout_check: room below the arena as before. -O2: classic_check identical (3,000 ticks), trap_check 0 on both,
odr_check 5 (0 outside the -O2 baseline of 9). elf_check with the patch: checksum OK, hybrid byte-identical.
Sheets in review/s13/: aspects.png (S13: the pause menu at 4:3, 16:10, 16:9, 21:9 and 32:9; rows today, `pause`,
`pause:edges`; replaced in S13b by today and the default), cmp_169.png (16:9 as the play-test screenshot), pages_3440.png
and pages_5120.png (the pages), open_close_2560.png (the opening every 8 frames and the cut on Return), career_2560.png
(the free roam's MComm and the Message Center, both variants).

**Caveats.** The seams are columns of the layout (x 0, 100, 200, 560) chosen from today's art; a texture pack keeps the
art's layout, but a replacement with detail in those columns would show it stretched. The page rules read the page's
geometry (a fill at the left edge; a centred box is a dialog). The spot is one switch per variant (S13b: one switch,
one layout).

### S13b (2026-12-06): the user's choice, on by default

The user (2026-12-06), on S13's sheets: the edges look, as the default; the other edges look dropped.

**Decision.** `pause` is now S13's `pause:edges` layout, the only one: the frame at the window's edges (as S13), and
every page that is not a dialog against the window's left edge whole at its own width (the menu with its panel, the
description, the button help with the dark diagonal and the bottom bar's middle, a page's title, Audio, Options, the
career's Messages / Message Center); Restart's and Quit's dialogs centred. S13's centred page (its panel running to
the window's left edge) and the `:edges` suffix are gone (`pause:edges` now turns on `pause`, as any unknown
suffix does). `ui_stretch`'s default is now `title,snow,femenu,pause`; a settings.ini
without a `ui_stretch` line (the user's) gets it, `ui_stretch =` turns every spot off.

**Code** (stretchspots.cpp): pauseFrame takes no variant; the page rules are one: a page draw goes to the left edge
whole unless its page is a dialog (Dialog: a box centred on the screen, clear of its sides), and the bottom bar's and
the panel's middle part goes with the page (the left edge unless only a dialog is drawn). S13's left-edge panel seam
and title rule were only needed for the centred page (with the page at the left edge they moved the draw whole, as
the rule now does) and are removed; the spots' `NAME:ALT` field is back to S11's `title:cover` flag. settings.c
describes the new default.

**Checked** (the race's pause route as S13, hidden lockstep Windows, `SSX3_CLOCK=1`, each build at its own default
`ui_stretch`, 56 frames a run). Byte-identical to HEAD (937b1b72): 4:3 (56 of 56); `ui_stretch =` in settings.ini at
2560x1080 (56 of 56); the race HUD before the pause and after Return (2560x1080: only the pause's frames differ); the FE
menus at 2560x1080 (S12's route, 68 of 68). Byte-identical to HEAD with `pause:edges` (S13's chosen layout) at
1920x1080, 2560x1080 and 5120x1440 (56 of 56 each): the removed rules changed no picture. Gates (-O0 and -O2):
classic_check identical (3,000 ticks); trap_check 0 on Linux and Windows; odr_check 4 / 5 (0 outside the baselines);
override_check 0 findings; cc_check and pun_check counts equal to HEAD's; layout_check as before; elf_check with the
patch: checksum OK, hybrid byte-identical.
Sheet: review/s13/aspects.png (rows today and the new default at 4:3, 16:10, 16:9, 21:9 and 32:9). S13's other
sheets there show both S13 layouts; the `pause:edges` rows are the default now.

## RF1 results (round RF1, 2026-12-07): the thin lines across the riders' faces (the attribute shift)

A play test showed thin light lines across Kaori's face at character select (from the hairline past her left eye, near the
chin) and a red line inside her pants' left leg; their PCSX2 at 1440p draws the same frames clean. Host only (one
file: host/gfx/d3d11backend.cpp); the PS2 build and the simulation are untouched.

**Reproduced** (hidden Windows D3D11, character select, Kaori, 3840 x 2160): the lines show with the defaults (MSAA 4,
anisotropy 4, the PCSX2 pack) and with each of them off (MSAA 1, `trilinear`, `texture_pack = 0`). With S8's attribute
shift switched off they are gone. Every rider has them: a light or dark line down the face's middle (Zoe, Psymon,
Elise, Nate, Allegra), light rims round the eyes, marks at the nose and chin.

**The cause.** S8 moved every texture lookup of DrawPs by (N - 1) / 2 device pixels up and left
(`uv -= ddx(uv) gSpaceC.x + ddy(uv) gSpaceC.y`), so that the texels sit where the GS's top-left sample point of the GS
pixel puts them. The pixel is still covered at its own centre. So near a triangle's top and left edges the lookup
point lies outside the triangle, and its UV is extrapolated past the triangle's edge. Inside a texture island that is
harmless. Along a UV seam it reads the texels across the seam.
- The shift is (Nx - 1) / 2, (Ny - 1) / 2 device pixels. The FE's and the race's 3D use the full space at 16:9
  (Nx = W / 640, Ny = H / 448; a scratch debug log of the draws' space at 3840 x 2160: Nx 6, Ny 4.82): 1.0 x 0.7 px
  at 1080p, 1.5 x 1.1 at 1440p, 2.5 x 1.9 at 2160p. At N = 1 (the PS2 grid) it is 0, so the software back end and the
  PS2-grid frames never had it.
- The GS samples a pixel at its own sample point, inside the triangle, and so does PCSX2's upscaling, per device
  pixel. Neither reads across a seam by more than bilinear's half texel.

**The numbers** (a scratch-only debug dump of the frame's character records: vertices, UVs, triangles, state;
SSX3_TEX_DUMP; the frame without MSAA; scratch `rf1/scripts` mesh.py, cover.py, texsample.py):
- The face line: pixels (909, 530) .. (916, 543) are bfbf89, between skin e7ad6d on both sides. They are HeadA_NIS
  triangles 519 and 552. Their texture is tex 1569, the head, 128 x 128, REPEAT. At the pixel the UV is u = 0.0053 to
  0.0075: the face island runs to the texture's left edge, the face's centre line. The shifted lookup is at
  u = -0.0003 to -0.0025, which wraps to column 127. Bilinear there gives 64 5a 4e against the pixel's own 75 57 45:
  less red, more green and blue, the line's tint. The other riders' centre lines look the same: their faces'
  seams down the middle (not dumped).
- The pants line: pixels (916, 1337) .. (918, 1343) are ffbeb2 between f5ebd3. They are BottomA_H triangle 511, tex
  1566, the suit, 256 x 256. At the pixel u = 0.2915 (texel 74.6, the pants). Shifted, u = 0.2834 (texel 72.5), where
  columns 71-72 are the jacket's red (5d1210, 572b26) beside the pants island.
- Not cracks, T-junctions, alpha or a second pass:
  - HeadA_NIS has 1,152 vertices and 843 triangles. Its 1,211 shared edges have bitwise-identical positions on both
    sides (DrawCharModel skins every copy of a vertex by the same path), and its 101 open edges have no T-junctions.
    BottomA_H: 0 and 0.
  - The head chunks are opaque: ABE with (0 - 0) FIX + Cs, ATST ALWAYS. The texels' alpha (0x02) plays no part.
  - No environment pass draws on the head in that frame: only the bindings have one.

**The fix.** drawMesh draws character records (mCharPass 1 and 2: DrawCharModel's main and environment passes) with
the UV at each device pixel's own point (`drawRun(..., uvAtPixel)` -> cDraw gTfx.w = 1; DrawPs skips the shift).
- Unchanged: 2D (the shift keeps its GS phase there), world models, and terrain, whose TerrainPs never shifted.
- A rider's texture now sits half a GS pixel from where S8 put it relative to its geometry. Inside a triangle that is
  sub-texel and invisible; at the seams it removes the lines.
- Not chosen: moving the geometry instead of the attributes, because every 3D pixel would move. Nor clamping the
  lookup to the triangle: that needs barycentrics, and D3D11 has no SV_Barycentrics. `EvaluateAttributeSnapped`
  reaches only half a pixel.
- `SSX3_GFX_UVSHIFT=1` keeps S8's shift for every draw (bisecting: a_def vs d_old4k, 0 pixels differ);
  `=meshes` drops it for world models too.

**Checked** (hidden Windows, -O0; the old frames with SSX3_GFX_UVSHIFT=1 on the same exe; lockstep runs are bit-for-bit
repeatable):
- All 10 riders at character select, at 1920 x 1080, 2560 x 1440 and 3840 x 2160. Pixels change only inside the
  rider's box. Pixels that change by more than 48 levels (the seam lines, plus high-contrast texel edges moved by the
  phase), per rider:

  | rider | 1080p | 1440p | 2160p |
  |---|---|---|---|
  | Zoe | 2,450 | 6,110 | 17,571 |
  | Moby | 3,008 | 7,408 | 20,970 |
  | Psymon | 1,397 | 4,000 | 12,906 |
  | Griff | 2,551 | 5,985 | 16,679 |
  | Mac | 1,701 | 4,005 | 11,340 |
  | Elise | 1,744 | 4,542 | 13,507 |
  | Viggo | 1,722 | 4,461 | 12,805 |
  | Nate | 752 | 2,314 | 7,524 |
  | Allegra | 4,005 | 9,134 | 25,143 |
  | Kaori | 1,953 | 5,099 | 14,361 |

  The face lines, the eye rims and Kaori's red pants line are gone at every size.
  - Kaori's eyes now have PCSX2's dark lids, not light rims.
  - Kaori's face beside the user's two screenshots: `rf1/ev/kaori_res.png`.
  - All riders before and after at 2160p: `faces4k_a.png`, `faces4k_b.png`.
  - The pants: `kaori_pants_zoom.png`.
- A race: Snow Jam from the real FE, at 1440p, frames 3,400-8,200 every 400 (the intro cut scene's close-up of Mac,
  the riders at the start). The riders change (`race_riders.png`). With characters off (SSX3_GFX_CHARS=0), old and new
  are identical at all 13 frames, so nothing but riders changes: world models, terrain, effects, the HUD.
- World models with `=meshes`: 0.13-2.0 million pixels change per race frame. Most are the alpha-tested trees' edges,
  moved half a GS pixel (`models_cmp.png`). No seam lines show in the hot spots, so the default leaves world models
  as they were. Open: an atlased world model seen up close could show the same lines (test with `=meshes`).
- The FE riders of the online hub use the same DrawCharModel records, so they get the fix too. Not run here: the hub
  is other rounds' work.
- Gates on the patch (fork b6aad437 + RF1_01), -O0 and -O2 builds:
  - elf_check: checksum OK, hybrid byte-identical;
  - classic: identical, 3,000 race ticks at both levels;
  - trap_check: 0, Linux and Windows, both levels;
  - odr: 0 outside the baselines;
  - override_check: 0 findings;
  - cc_check: 0 fatal;
  - pun_check: the same counts as HEAD;
  - layout_check: OK;
  - the software back end's frames: identical before and after.
  - The -O2 exe's character select frame is bit-identical to the -O0 one.

## GB1 results (round GB1, 2026-12-07): FrustumIntersector's lists, the bands, the peaks, the bound

Round T7B found OG's Pipe Dream putting 553 patches into `FrustumIntersector::patchescrossing[512]` (tracks/OG.md
§13.1): retail appends to its lists with no capacity check, so the list ran into the fog volumes and the fog pass
crashed. This round measured every list on SSX 3's own tracks at the PC's widest settings, then made the lists larger
on the host and bounded every append. Host only; the PS2 build is byte-identical (fork: include/main/gamerender.h,
src/main/ssxapp.cpp, host/gfx/frustumlists.cpp; the limits in docs/port/LIMITS.md).

**The lists.** `FrustumIntersector` (cGame_render's stack object, one per view) files the view's world by VU0 0xDB8
(`Vu0ClassifyObject`): a box that crosses the view but stays inside the guard band goes in an `...inside` list, one
that crosses the band goes in a `...crossing` list. Capacities, PS2 / host: cells 512 / 2,048 each (inside and
crossing; the cells come from the view's test alone, never the band), instances 2,048 / 8,192 inside and 1,024 /
4,096 crossing, patches 2,048 / 8,192 and 512 / 2,048, fog volumes 128 / 512 and 64 / 256, light halos 256 / 1,024 and
128 / 512 (the halos' crossing list is never appended to).

**The bands.** The PS2's band is the GS's 2,048-pixel window, about three view widths. The host has none and passes
the view's own net matrix (the constructor's `#ifdef HOST` block), so there "crossing" is every box across a picture
edge. T7B's hook `track_guard_band` (pc/tracks/frustum.cpp) gives imported tracks (location 22) the PS2's band.

**How it was measured.** A test switch, `SSX3_FRUSTUM_STATS=1` (off by default; kept): each list's peak demand, the
entries filed plus any a full list turned away, logged as `[frustum] peaks after N views: ...` whenever one rises. A
scratch-only build (not kept) also ran each view's query a second time with the other band (the PS2's, from
`cNullGraphicsMan`'s `mGuardBandMatrix`), so both bands were counted on the same frames. Hidden Windows D3D11 runs in
lockstep with SSX3_RACE descriptors (pc/net/race.cpp): races at locations 0-4 (one rider on SSX3_TRACK_AUTOPILOT and
5 AI, 130 s each, to race ticks 1,200-8,400) and free rides at locations 5-21 (90 s each; the trick events, 5-16,
mostly logged only their opening view, the peaks' free roam, 17-21, ran 600-18,600 ticks). Four settings: 1920 x 1080,
3440 x 1440 and 5120 x 1440 at `fov_vertical = 101` (the widest the options allow), and 1920 x 1080 at the default
field of view. There is no draw-distance option (OPTIONS.md): every run used retail's far clip. Also run at 5120 x
1440: the intro cut scenes of four races, OG's Pipe Dream and Tricky's Megaplex (both bands).

**The peaks** (the worst view of all runs; "view" = the host's band, "PS2" = the PS2's band):

| List | PS2 cap | 16:9 default | 16:9 fov 101 | 21:9 | 32:9 | 32:9, PS2 band | Pipe Dream view / PS2 | Megaplex view / PS2 | Host cap |
|---|---|---|---|---|---|---|---|---|---|
| cellsinside | 512 | 223 | 299 | 353 | 397 | 397 | 251 / 251 | 281 / 281 | 2,048 |
| cellscrossing | 512 | 372 | 460 | **484** | 480 | 480 | 417 / 417 | 369 / 369 | 2,048 |
| instancesinside | 2,048 | 653 | 817 | 950 | 979 | 1,047 | 781 / 863 | 901 / 1,082 | 8,192 |
| instancescrossing | 1,024 | 233 | 280 | 281 | 284 | 121 | 268 / 87 | 350 / 203 | 4,096 |
| patchesinside | 2,048 | 504 | 633 | 726 | 770 | 848 | 887 / 1,005 | 525 / 575 | 8,192 |
| patchescrossing | 512 | 294 | 312 | 316 | 326 | 188 | **765** / 166 | 191 / 158 | 2,048 |
| fogvolumesinside | 128 | 7 | 10 | 11 | 12 | 14 | 0 / 0 | 0 / 0 | 512 |
| fogvolumescrossing | 64 | 19 | 19 | 19 | 19 | 17 | 0 / 0 | 0 / 0 | 256 |
| lighthalosinside | 256 | 137 | 137 | 137 | 137 | 137 | 0 / 0 | 0 / 0 | 1,024 |
| lighthaloscrossing | 128 | 0 | 0 | 0 | 0 | 0 | 0 / 0 | 0 / 0 | 512 |

- No list overran on SSX 3's own tracks, but the crossing cells came within 6% (484 of 512 at 21:9, the race at
  location 1), and the cells do not depend on the band. Wider pictures add cells and objects; the instances and
  patches stay under half of retail's lists.
- The PS2's band halves the crossing lists and adds to the inside ones (32:9: patches crossing 326 -> 188, inside 770
  -> 848). With the view as the band, Pipe Dream needs 765 crossing patches (T7B's crash); with the PS2's, 166.
- Not run as such, and why they are covered: the uncapped camera (culling runs once per tick; the extra pictures are
  interpolated from the tick's records, FRAMERATE.md); split screen (each view runs its own query, and each is half
  the picture's width, so it files a subset of a full view's objects); the front end and the hub's rider scene (the
  title and the menus made no query in any run: the first comes after the race loads); replays (a Snow Jam race
  ridden to the finish and its replay at 32:9: crossing cells 342, crossing patches 203, below the race peaks).

**Frame diffs: the PS2's band for every track?** The same runs with the view and with the PS2's band (hidden Windows,
lockstep, a frame every 300 ticks to race tick 3,000; a control pair with the same band each):
- The race at location 1: identical at 16:9 and 32:9 (13 of 13 frames); at 21:9 one frame has 1 pixel off by 6.
- The peaks' free roam (location 17): 6 or 7 of 14 frames differ at every aspect, up to 4,281 pixels, channel deltas
  up to 97: the edges of trees' foliage, inside the picture, where trees cross its edges.
- Controls (the view twice): identical (race 13 of 13, free roam 14 of 14).

So the PS2's band changes the drawn frame: a tree across the picture's edge moves from the crossing list to the
inside one and draws in another order against the other blended foliage. That fails the bar for option (a).

**The decision: (b) plus the bound.**
- **Larger lists (a dual form):** `kFrustumMax*` in include/main/gamerender.h: 4 times retail's on the host, retail's
  on the PS2; `HOST_OWN_LAYOUT(FrustumIntersector)` (runtime-only, never stored or sent). The host struct is 0x204D0
  bytes (PS2 0x81D0): cGame_render's frame grows by 97 KB; the EE threads' host stacks are at least 1 MB
  (host/plat/eekernel.c). The worst demand measured uses at most 37% of any host list (Pipe Dream's crossing patches
  with the view's band), 24% on SSX 3's own tracks (crossing cells). The literal-offset views follow: `sVisOwner_9FC8`
  (crossinginstance) gets a host form at the host's offsets, checked against the members by a static assert;
  `AddAllInstancesInside` appends through the members on the host (its view `sVisOwner_A5A0` stays retail's);
  `sWorld_22B008` is `sizeof(FrustumIntersector)` on the host.
- **The bound, every list:** each append first asks `FRUSTUM_LIST_ROOM` (`#ifdef HOST`, a pure insertion). A full
  list files nothing more for that view and logs once per list: `[frustum] <list> is full (<n> entries): the view's
  further objects for it are not drawn ...`. What is then not drawn, for that view: a full cell list skips the cell
  and everything under it (its patches and instances); a full instance, patch, fog volume or halo list skips that
  object. Nothing writes past a list.
- **Imported tracks keep T7B's band** (pc/tracks/frustum.cpp, unchanged): it matches the source game's draw order, and
  with the larger lists it is no longer needed for memory safety. SSX 3's own tracks keep the view as the band, so
  their frames and the classic run are unchanged.

**Checks.**
- The forced bound (a scratch divisor on the capacities, not kept): Pipe Dream with the view's band and retail's 512
  crossing patches logs `patchescrossing is full (512 entries)` once and rides 10,200 ticks; the race at location 1
  with every list at an eighth of the host's logs `cellscrossing is full (256 entries)` and rides 6,600 ticks.
- The peaks after the fix: the table's host column; Pipe Dream on the round's build rides 9,600 ticks (T7B's band:
  crossing patches 166 of 2,048, inside 1,005 of 8,192).
- classic_check identical at -O0 and -O2 (3,000 race ticks); elf_check: checksum OK, hybrid byte-identical;
  trap_check 0; odr_check 4 (the baseline); override_check 0 findings; cc_check 0 fatal; pun_check and offset_check at
  the baseline (55 / 0; the round's offsets in `AddAllInstancesInside` were moved onto the members); layout_check OK
  (Linux and Windows, -O0 and -O2).

## OM1b: a Jam's ghosts (round OM1b, 2026-12-07; docs/online/MODES_ONLINE.md section 11)

Online Jam (the 2-6 human trick format) draws every rider but the shown one as a ghost: transparent, fading near the
camera, so a rider over yours never hides the view. Presentation only (no simulation state, the same on both back
ends because both draw the same records).
- **Who:** hook `rider_draw` (src/ai/rider.cpp `cRider::renderBody`, begin before `cAnimModel_render`, end after;
  host-only). pc/net/format.cpp marks the model a ghost when a Jam is loaded, the game is live (PreEvent to
  Finishline: the replays, the results' replay included, draw every rider solid as the game does) and the rider is
  not the shown one (the local slot's, or the spectated rider's). It keeps the rider's position.
- **How much:** `DrawCharModel` takes the camera's world position from the view (-(t R^T), as the shine matrix) and
  asks `PcNetFormatGhostAlpha`: 0.45 from 1,200 cm away, falling linearly to a quarter of it (0.11) at 300 cm and
  closer (`SSX3_JAM_GHOST=alpha,near,far` for tests).
- **The blend** (`addCharRecord`): the main pass becomes GS ALPHA (Cs - Cd) x FIX + Cd with FIX = opacity x 128 (A Cs,
  B Cd, C FIX, D Cd), whatever the chunk's own state; the environment pass keeps its blend with FIX scaled the same,
  or is left out when its blend does not go through FIX. The depth test and write stay the chunk's, so the ghost's
  own far parts are hidden behind its near ones (no see-through limbs); the nametag (pc/net, 2D) is drawn as before.
- **Shadows, trails and effects** stay as the game draws them.
- **Checked** by eye on frame crops (D3D11 at 1920 x 1080 and the software back end, 16:9, 3- and 6-rider Jams):
  the ghosts beside or under the shown rider at 2.6-3.9 m faint (0.11-0.15) with the snow through them, further
  ones clearer, the nametags drawn, the shown rider solid. Not checked by eye: the replays (solid by the state test,
  no frames dumped) and a ghost far off in plain view (the crops' far riders were behind terrain), so 0.45 is the
  user's to tune (`SSX3_JAM_GHOST`).

## AR1 results (round AR1, 2026-12-12): the front end's hand flares at widescreen

The play-test report on 0.7.0 (1920 x 1080): Kaori's equipped Hand Flares (a bolt-on effect) float off her hands in the
front end's rider scenes: right of the raised hand in Select Character, left of the hand in Ubertrick Setup, and only
one flare shows where the PS2 (the reference PCSX2 frames, 4:3) draws one on each hand.

- **The cause: the flares' projection, not the rider's.** The rider (records, `DrawCharModel`) is drawn in the 3D
  space, the full picture with Hor+ (S8 / S10), and sits where the PS2 frame scaled to 1080 high and centred
  (+240 px) puts it. Its attached emitters are drawn by `cAttachedEmitterFX::render` (src/seg/seg_1F1548.cpp) at
  draw layer 7 in a race, but for a front-end rider at its `mDrawLayer + 1`, or 22 when that is negative (18 in
  Equip Gear, whose rider draws at 17; 22 in the other screens). S10's `classifyOverlay` takes every immediate draw
  in layer 9 and up as 2D and puts it in the centred 4:3 space. The flare particles (`dynamicParticles` through
  `screenWorld`) already carry the frame's Hor+ factor in x, so in the 4:3 space they were squeezed a second time: at
  3/4 of the hand's distance from the picture's centre, and 3/4 as wide. The second hand's flare landed behind the
  head or body and the depth test hid it (Select Character: a faint glow at her chin; Ubertrick Setup: behind her
  head), so it was drawn, at the wrong spot, and hidden.
- **The fix (host/gfx, one seam):** `cPCGraphicsMan::addDraw` and `addLines` mark a draw queued under a perspective
  viewport (`sGfxDraw::mProjected`); `classifyOverlay` leaves such a draw in the 3D space whatever its layer, with
  the models it belongs to. In a 2D layer it keeps the 2D layers' texture LOD (d3d11backend.cpp: no scene LOD
  shift, which applies with anisotropy off), so the 4:3 picture stays as it was in every setting. `SSX3_UI_LOG`
  lists the projected draws in 2D layers (`projected draw ... layer`).
- **What else is projected in a 2D layer** (the sweep, `SSX3_UI_LOG=50` on the software back end; the console's
  `bolt kaori 235 on`, CONSOLE.md): only the front-end riders' emitters, layer 22 or 18, texture 1524 (the flare),
  2 draws per rider: Select Character (Single Event's and Multi Play's), Setup Character, Rider Details (and its
  pages), Ubertrick Setup, Equip Gear (categories and Special FX) and the hub's lobby scene (pc/hub, the same
  `cFERider`s). None in the title, Options, Previews, the peak and event screens, a Snow Jam race, Conquer the
  Mountain's free roam and its pause pages (Transport is a 2D map), nor the loading screens on the way. Races,
  replays and cut scenes draw the emitters at layer 7 (the 3D space before and after); the results draw over the
  race's replay (V1's runs).
- **Unchanged:** at 4:3 and with Widescreen 3D off the 3D space is the centred 4:3 picture and `mHorPlus` is 1, so
  the projected draws get the space and the LOD they had; `ui = stretch` put them full width already. Render only:
  `mProjected` is written in addDraw / addLines and read by `classifyOverlay`, `logOverlay` and the D3D11 draw loop;
  classic_check identical at -O0 and -O2.
- **Checked** (hidden D3D11 runs, lockstep, a scratch save with `bolt kaori 235 on`; frames in play/review/ar1, the
  flares' centres measured from their hot pixels): Ubertrick Setup at 16:9 has both flares on the hands, (1246, 397)
  and (1501, 343), where the user's PS2 frame scaled to 1080 high and centred puts them, about (1236, 392) and
  (1505, 330); before the fix (1194, 391) and the second behind her head (121 hot pixels). At 21:9 (2304 x 972) and
  16:10 they sit within 2 px of the 4:3 run's places mapped by Hor+. Select Character, Setup Character, Rider
  Details and Equip Gear show both flares on the hands at 16:9, 4:3, 16:10 and 21:9, the hub's lobby at 16:9
  (before: between the hands and the head); Select Character's idle
  pose differs from the PS2 frame's moment by a few tens of pixels (the hands move), the 4:3 run's too. The classic
  (Widescreen 3D off) and 4:3 frames differ from the old build's only inside the flares, by as much as two runs of
  the old build differ from each other (the flares' particles are not the same from run to run; their centres agree
  within 3 px). Races at 16:9, 21:9 and 4:3: the flare on Kaori's hand.
- **Open (look, not place):** the flares show the texture's rays more sharply than the reference PCSX2 frames (a soft
  glow there), in the old build too and in races: likely the hardware's LOD at a high resolution (anisotropy 4, the
  default) against the GS's LOD in PCSX2 (TODO.md (private notes), VISUAL_GAPS.md #21).

## RG results (round RG, 2026-12-14): the imported skies' seams; the ramps' sheen (fork issues #59, #55)

**#59, the seams across the imported skies** (the user's 1440p screenshot: thin light lines across Tokyo Megaplex's
night sky). Tools only (the Tricky and OG importers); host/ and src/ untouched.
- Each imported sky piece maps one whole image over u, v 0..1: every sky part of Tricky's Megaplex (25 parts) and
  Garibaldi, and SSX (2000)'s Megaplex (7), spans exactly 0..1 (scratch `skyuv.py` over the IRs). Both importers gave
  the sky's materials `clamp_u` / `clamp_v` false, so the material flags had no 0x180000 and RenderModel set CLAMP_1
  to repeat (MODELS.md: 0x180000 is the clamp). At a piece's border a lookup then reads the image's far edge:
  bilinear's half texel at any resolution, and at high resolution S8's attribute shift, which reads past the
  triangle's edge ("RF1 results": the riders' face lines had the same cause).
- SSX 3's own skies clamp both axes: every ASKY material carries 0x180000 (the bam IR of round T1, `clamp_u` /
  `clamp_v` true on all 9), which is why they show no lines under the same shift.
- **Fix:** the Tricky importer (`world_objects.py`, the SKY.PBD materials) and the OG importer (`ogobjects.py`, the
  SKY.MDR materials) give the sky's materials both clamps; the course's materials keep theirs (Tricky importer 45,
  OG 22). Tricky's own sky draw (0x1c79e8) sets a per-context texture state to 1 around the sky and back to 0
  (vtable +504 of SLUS_203.26's cPS2GraphicsMan, the setter of draw-state bytes 20 / 22), likely its clamp [G: not
  traced to the GS write].
- **Checked:** Megaplex (both games), Garibaldi and Aloha convert; 25 of 25 / 7 of 7 sky materials clamp, the
  course's do not. On screen: Tricky's Tokyo Megaplex race (D3D11, 2560 x 1440, lockstep, frame 4,250, the night sky
  over the city) shows a curved light line across the sky before and none after, as in the play-test screenshot. The
  free ride frames (Megaplex, Aloha, Garibaldi) never caught a sky border and were identical. The compile's sim id
  changes (the materials are in it): track_check.sh passes on Garibaldi and SSX (2000)'s Megaplex (free ride, 0 bad
  hashes).

**#55, the gleaming sheen on Snow Jam's Chevron ramp** (the user's port and PS2 clips of the same run). Not
reproduced; nothing changed.
- The ramp's patches are shine patches (flags 0x6001a9 / 0xe001a9; base images 238-240 with a gloss mask of 0-78 in
  their alpha on the painted stripes, 0 on the white; shine image 62). The shine matrix, the normals, the blend (mode
  17), TCC / TEXA / COLCLAMP and the vertex alpha match the matched C. The pack replaces 238, 240, 12 and 62 (BC7, the
  gloss mask kept), not 239 or the light pages.
- Hidden D3D11 runs of the race descriptor at 1920 x 1440 and 2560 x 1440 (16:9) along the ramp: the defaults, TAA,
  FXAA, bilinear, trilinear, pack off, uncapped fps (pace strips): no haze in any; the shine adds under 0.3 levels on
  average (`SSX3_GFX_SHINE=0`).
- The play-test video: the ramp's mean colour equals the PS2's in the same area (181 207 183 against 186 208 184); the
  port's is smoother, with broad bright areas where the PS2 shows fine cream streaks. At the ramp's top the haze also
  covers the rider, so it is drawn over the rider, which the terrain shine (ZTST GEQUAL behind the rider) cannot be.
  Candidates left: the boost's ribbons (`cSpeedBoostFX`, the user rides with the uber charged) and settings the runs
  did not try. Needs the user's settings and a clip with the shine off (TODO.md (private notes)).

## Trails in colour (round ACTRAIL, 2027-01-01): a player's reward in place of the white ribbons

`pc/trails.{h,cpp}`, hook `air_trail` (`cAirStreamerFX::render`, S6), setting `trail_effects` (SETTINGS.md). Drawing only:
the ribbon's ring, the race and its hash are untouched.

- **Why not a tint:** the game's ribbon is added light at 0.3, 15 wide, upright on the board. On snow a colour added to
  near-white stays white, and from behind it is seen edge on. So the hook takes the ribbon's rows (two strips, newest row
  first) and paints in their place: untextured, `Cs x As + Cd x (1 - As)`, one state for all of a trail, so its strips keep
  their order.
- **The shape:** the rows doubled along a Catmull-Rom curve, turned to the camera (the cross product of the way and the view;
  the board's up when seen along its own line), in up to 7 strips side by side between 8 lines (`Lanes`): a deep colour at the
  sides, a bright middle, soft edges. Past 11 m it keeps its width on the screen (to 2.5 times); nearer than the rider it gets no
  wider on the screen and fades out between 2.4 m and 0.8 m from the camera. Where it is between the camera and its rider 0.3 of
  it stays, so that one sees the rider.
- **Toned down for 0.10.8:** the first ones were 92 to 100 % opaque and drew the eye from the ride. All are now drawn at half
  the opacity (`kPaint`) and half the width (`kThin`), fade evenly toward the tail and grow with the distance to 2.5 times only;
  light runs along Platinum, Gold and Prism at about half the speed, Gold has no sparks, the curtain of Northern Lights is half as tall.
  The Rewards page's preview keeps the full opacity and width (it has to show which is which).
- **The eye** is where x, y and w of the immediate view matrix are all 0 (`GfxRibbonEye`).
- **Frame pacing:** every strip has a key of its own (`GfxStripKey`: slot, side, lane): strips side by side from one call site
  would else be paired with a neighbour's.
- **Left to the game:** the trick boost's wide purple ribbon (it says something about the ride), computer riders, `classic = 1`.
- **Who has which:** the hub's rows of riders, `"look": {"trail": ID}` (`pc/hub/hubhttp.cpp`: members, me, a co-op session's
  partner, a replay's riders), noted by name; a race slot's trail is its name's in the race's descriptor. The newest race's are
  in the save folder's `pc/trails.txt`, for a game started again during it.
- **A new trail:** a row in `kTrailNames`, a case in `Lanes`.
- **Tests (development builds):** `SSX3_TRAILS=gold,,ember` gives slots 0, 1, ... a trail; `SSX3_TRAIL_PREVIEW=1` draws
  `PcTrailPreview` of all eight over a race; the software back end takes `SSX3_FRAME_RANGES` too.
