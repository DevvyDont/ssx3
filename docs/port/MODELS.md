<!-- Published copy of the working note port/MODELS.md (privacy-scrubbed and regenerated): do not edit it here. -->

# Models: storage, packets, and conversion for the PC renderer (round P6b)

*2026-12-03. Recon plus a reference extractor; nothing in the fork changed. [F] = checked against the fork's code
(matched C, the retail asm, the RenderModel host draft) or the user's disc data; [G] = inferred. The model data and
every OBJ / PNG derived from it are game data: they stay in scratch, never in git. This file describes the formats in
prose. VU1.md specifies the microprograms that draw them; TEXTURES.md the textures they bind.*

Credit: the Rust recomp's render investigation (`refs/ssx3-rust/docs/investigation/phase3-render.md`,
github.com/andersfischernielsen/ssx3-decomp, MIT) mapped much of the VU side first. Claims taken from it are marked
"(Rust ref)" until checked; everything else here was checked independently.

## 1. Where the models are [F]

| Kind | Container | Drawn by | Program |
|---|---|---|---|
| World models (buildings, props, lifts, the tilt-rotor, signs) | `DATA/WORLDS/BAM.BIG` member `bam.ssb`: stream blocks of type 2 (model), 3 (instance), 0 (material), 9 / 10 (image / light page) | `cPS2GraphicsMan_RenderModel` (slot 95; no C, host draft in `tools/.harness/results_host`) | chain 3, entries 0x2270 / 0x22C8 |
| Characters, boards, NIS faces | `DATA/CHAR/MDLPS2.BIG`: 1,025 `.mpf` archives (cookie 13) | `cPS2GraphicsMan_DrawCharModel` (slot 99) after `ResolveCharModel` (slot 109) | chain 6, entries 0x0 / 0x50 / 0x398 |
| Terrain | stream blocks of type 1 (Bezier patches) | `cPS2BezierMan` | chains 1 / 2 (not covered here; VU1.md) |

- **The world file.** `BAM.BIG` holds `bam.sdb` (the section database `cWorldCache_init` loads), `bam.ssb` (the
  stream), `bam.phm`, `bam.psm` and `serial.txt`. There is one world: every course is a part of this mountain.
- **The stream** (`cStreamMan_processChunk`, `cStreamMan_decompressChunk`):
  - `bam.ssb` is a run of 0x8000-byte chunks. Each starts with a 4-byte tag (`CBXS`, or `CEND` for the last chunk of
    a page) and the chunk size (0x8000), then a RefPack stream. 159 pages.
  - The decompressed chunks of one page concatenate into **blocks**: an 8-byte header (type byte, 24-bit size,
    32-bit resource id), then the data. A block can span chunks.
  - Resource ids are `index << 8 | section` (`cPS2ChunkResolve::resolve`, `cWorldCache` tables). Images, light pages
    and the other shared data use section 0xFF.
  - Block counts on the disc, by `eBxStreamDataType`: material 2,575; patch 30,644; model 10,644; instance 41,113;
    particle model / instance 141 each; light 1,962; halo 1,679; spline 2,659; image 6,203 (788 distinct ids, repeated
    across pages for streaming locality); light page 623; the rest small.
- **Rider names.** MPF members use internal names. The TXP archive of each comes from `be/belibrary.cpp`'s strings
  (`data/char/allegtxp.big|arielle_icons.ssh` and so on): arielle = ALLEGTXP, grommet = GRIFFTXP, rocco = NATETXP,
  deiter = VIGGOTXP, psymon = PSYMOTXP; elise, kaori, mac, moby, zoe by their own names. The other prefixes (hiro,
  brodi, yeti, ...) are guests and NIS extras [G: their textures are in OTHERTXP / RWRDPS2].

## 2. World model record (stream type 2) [F]

`tModelRecord` (`include/world/worldrecords.h`). All offsets in the record are relative to the record until
`cPS2ChunkResolve::resolveModel` turns them into pointers.

| Offset | Field | Meaning |
|---|---|---|
| 0x00 | `m_RID` | the resource id |
| 0x04 | `m_iNumMeshes` | entries in the mesh hierarchy |
| 0x08 | `m_MeshHeirarchy` | 16-byte entries: parent index (-1 = root), mesh record, animation record, local matrix (-1 = identity) |
| 0x0C | `m_MaterialBlock` | a count, then that many **material resource ids** (`resolveModel` swaps them for record pointers through the section tables) |
| 0x10 | `unk_010` (model flags) | values 0, 1, 2, 3, 8, 9 on the disc. RenderModel tests 2 (a view-dependent reflection matrix) and 8 (draw every context depth-sorted in a pushed state). Bit 0 is not read there [G: its user is elsewhere] |
| 0x14 | `m_fAnimTime` | default animation end time |
| 0x18 | **vertex scale** (3 floats; `unk_018`) | the per-axis extent the int16 positions are scaled to (section 4) |
| 0x24 | `m_pDmaData` | the model's packet data (`resolveModelDma` adds the record address) |

- **Mesh hierarchy.** A mesh's model-space matrix is `local × parent's` (row vectors), the root's is its own local
  matrix (RenderModel's bone loop, and the instance scale is applied to the translation rows). A null mesh is a pure
  transform node. 930 of 12,711 hierarchy entries carry an animation record (rotors, lift wheels, flags).
- **Mesh record** (`tMeshRecord`, 0x24): box min, box max, flags, context count, a table of context pointers.
- **Context** (a sub-mesh, 8 bytes; `sMeshCtx_RM` in the draft): material index (short, into the model's material
  list), context flags (ushort), chain offset (relative to `m_pDmaData`, or to the instance's data, section 5).
  - Context flag values seen: 0, 1, 2, 3, 6, 8, 9.
  - Bit 3 adds material flag 0x40000 (depth-sorted) in RenderModel.
  - Bits 1-2 (0x60000 in the word) are the "split" test of `patchSubMeshChain`: the context gets a second pass
    (section 4). They occur exactly with the reflection materials (0x200000 / 0x600000) that have a second texture.
  - Bit 0 occurs exactly with material flag 0x20000 [F, the sweep]; its own reader is not found [G].

## 3. Materials and textures [F]

- **Material record** (stream type 0, 0x14 bytes; RenderModel reads it as `sMatRec_RM`):
  - 0x00 `tex0` (short): the texture for GS context 1;
  - 0x02 `tex1` (short): the texture for context 2, -1 when none (set on 119 of 2,575 materials);
  - 0x04 is 0x0000FFFF and 0x08 is 0 on every record;
  - 0x0C flags; 0x10 the texture flip (-1, or an offset to a flip table after the record: 25 materials).
- **Material flags seen:** 0x10001, 0x30001, 0x70001, 0x190001, 0x1B0001, 0x1F0001, 0x210031, 0x270031, 0x610031,
  0x790031. RenderModel uses two groups:
  - **0x180000, the texture clamp** (*S3 correction:* not a blend mode): it sets draw-state word 0 bits 2-3, which
    `cPS2DeferManager::writeStateChange` turns into CLAMP_1, to 0 / 2 / 1 / 3 for 0 / 0x80000 / 0x100000 / 0x180000:
    0x80000 clamps U (S), 0x100000 clamps V (T), as the terrain's patch flags do (TERRAIN.md);
  - **0x660000, the state:** 0x20000 takes preset defer state 2 [G: alpha-tested cut-outs]; 0x40000 / 0x60000 are
    drawn depth-sorted (translucent); 0x200000 / 0x600000 add the reflection pass (the texture matrix becomes the
    view-dependent reflection matrix, flags | 0x100).
  - The low 0x31 vs 0x01 also separates the reflection materials [G: a texgen selector for pass 2].
- **Texture ids.** `tex0` / `tex1` are `cTextureMan` bind ids.
  - Images (type 9) bind at `RID >> 8`: ids 0-787, all in section 0xFF.
  - Light pages (type 10) bind at `(RID >> 8) + m_iNumImages` (`cPS2ChunkResolve::resolve`).
  - The image block is a bare SHAPE record; `tex_convert.py` decodes it (TEXTURES.md §1).
- **Second texture.** A material with `tex1` draws its geometry twice: pass 1 with `tex0` on context 1, pass 2 with
  `tex1` on context 2 and the pass-2 texture coordinates the microprogram generates (VU1.md §5).

## 4. The sub-mesh packet (chain 3 input) [F]

**The chain.** A context's chain (at `m_pDmaData + offset`) is a list of REF tag pairs ended by RET. The tags carry
VIF codes in their upper halves (TTE on), here all NOPs.

- The first REF of a pair points at the **geometry block** in the model data.
- The second REF points at the **third array** (per-vertex normals in the model's own data; per-vertex colours in an
  instance's data, section 5).
- One pair is one **batch**: one MSCAL of the VU program.

**The VIF stream of one batch:**

1. First batch only: STCYCL 1,1; STMOD 0; STROW (1.0f, 1.0f, 1.0f, 1.0f).
2. `ITOP 0`.
3. UNPACK V4-32 of 2 qw to S: the GIF tag and the batch header. S is TOPS + 0x1B for the first batch; TOPS + 0..0x1A
   then holds the object constants RenderModel sends (section 6). S is TOPS for the later batches.
4. UNPACK V2-8 of nStrips qw to S + 2: the strip lengths (x).
5. STMASK 0x50505050, UNPACK V2-16 (masked) of n qw: the **texture coordinates**, signed 4.12 (0x1000 = 1.0); z and
   w come from the row (1.0f).
6. STMASK 0x40404040, UNPACK V3-16 (masked) of n qw: the **positions**, signed int16; w from the row (1.0f).
7. From the second REF: the third array of n qw:
   - **normals:** V3-16 masked, signed 1.15 (w 1.0f), on all 10,644 model chains;
   - **colours:** V4-5 (RGBA 5551, expanded by the VIF to 8 bits per channel, alpha 0 or 0x80), on all instance chains.
8. The tail: STMASK 0, a placeholder word `0xDEADBEEF` that the resolver overwrites with the MSCAL, then `ITOP 1`.

**The layout the microprogram reads** (`L2540` in chain 3; VU1.md §5):

| qw | Contents |
|---|---|
| S | GIF tag: PACKED, PRE, PRIM 0x5C (triangle strip, Gouraud, textured, blended, context 1), NREG 3 (ST, RGBAQ, XYZF2), NLOOP = n, EOP |
| S + 1 | (nStrips, 0, n, 0) |
| S + 2 .. | the nStrips strip lengths (x) |
| P = S + 2 + nStrips | n positions |
| P + n | n texture coordinates |
| P + 2n | n normals or colours |

**Strips.** One batch is one GIF triangle strip of n vertices, cut into nStrips pieces. The program sets ADC on the
first two vertices of each piece.

- On the disc nStrips is 1 (7,273 of 8,229 batches sampled), 2 or 3.
- n stays below 64 in first batches and reaches 64-71 in later ones (sampled over 3,000 models). The input buffer
  is 0x1B6 qw and the program writes its output at TOPS + 0xDB, which bounds n near 72 [G].
- Adjacent strips are not joined with degenerate vertices; the extractor still skips zero-area triangles.

**Positions.**

- `x = ITOF15(int16) × vertexScale` (the model record's 0x18), so `[-1, 1) × scale`; the scale is applied through
  the object matrix's rows (section 6), not per vertex.
- The vertex scale is the mesh's half extent. For the tilt-rotor it is (748.3, 862.1, 490.5) against a box of
  ±748 / -752..862 / -160..397.

**Normals** are `ITOF15(int16)`, unit length to within 1/32768. **Colours:** 0x80 means 1.0 (TEXTURES.md §3).

**Split contexts** (context flags 0x60000, or bit 31 of a REF address). `cPS2ChunkResolve_patchSubMeshChain` writes
extra REFs to three shared one-qw packets (`cPS2ChunkResolve_mscal{2400,2270,22C8}Packet`, built by
`func_003AD290`: a zero doubleword, then MSCAL 0x2400 / 0x2270 / 0x22C8):

- **Next tag is RET:** it writes REF mscal2400, REF mscal2270 (first pair) or mscal22C8 (later), then a new RET.
- **Otherwise:** it relocates the following pair as well (its MSCAL is 0x22C8), then adds REF mscal2270 / 22C8 and
  REF mscal22C8.
- Because the batch tail ends with `ITOP 1`, the extra MSCALs run with ITOP = 1. That is the second pass, which
  rewrites only ST and the GIF context (VU1.md §5). 0x2400 kicks the context-2 GIF tag set at qw 0x1F [G].

## 5. Instances (stream type 3) [F]

- **The record** (`tInstanceRecord`, 0xA0 in the stream):
  - 0x10 the world transform (4 rows, row vectors);
  - 0x50 the bounding sphere; 0x60 / 0x6C the box;
  - 0x78 the RID;
  - 0x80 the model's RID (resolved to the pointer);
  - 0x84 the scale (uniform: RenderModel multiplies the vertex scale by it, and the bones' translations; section 6).
    *S3 correction:* `model_convert.py` placed instances without it until round S3 (`instance_transform` now applies
    it); scaled instances (a tree at the start line: 0.89) were drawn at the wrong size in `section` renders;
  - 0x92 the render flags: bit 0 = `DeformMeshMatrix` (1,203 instances);
  - 0x98 the offset of the instance's own DMA data (0xA0 on the disc).
- **The DMA data.** It holds one chain per context of every mesh, in hierarchy order, then the colour arrays.
  - `cPS2ChunkResolve_patchInstanceChain`: each pair's first REF goes into the model's data (the same geometry
    blocks), the second into the instance's data (the colours).
  - The MSCAL is patched into the instance's block. Split pairs get the extra REFs as above, with the model's normal
    pair reused for the second pass.
- **Which chain is drawn** (RenderModel):
  - an instance whose `m_iFlags` has 0x4000 (real-time lit) is drawn through the model's chain: normals, the VU
    computes lighting;
  - every other instance uses its own chain: prelit colours, shared geometry.
  - The streamed records never carry 0x4000 (0 of 41,113). `resolveInstance` rebuilds the flags from the dummy
    collide record. The lit path serves objects flagged at run time [G].

## 6. What RenderModel adds per draw [F, the host draft]

**The object constants.** `vif_appendObjectConstants` writes them TOPS-relative, ahead of the context's chain (a
DMA call):

| qw | Contents |
|---|---|
| 0-3 | the object matrix: `world × diag(vertexScale × instScale, 1)`. Rows 0-2 of the mesh's world matrix are scaled by the model's vertex scale times the instance scale. |
| 4 | (0, 0, 0, flags) |
| 5-8 | optional: a texture matrix (`vif_appendMatrixUpload`). The reflection matrix for 0x200000 materials, or the caller's `texMat`. |
| 9-11, 15-24 | lit only: 3 qw of the unscaled matrix's rows and 10 qw of lighting (`vif_appendHeaderAndDataUpload`, from `getRealTimeLights`) |

**The flags word.**

| Flag | Meaning |
|---|---|
| 1 | lit |
| 0x20 | clipping needed: the box crosses the view frustum but not only the guard band |
| 0x100 | reflection |
| 0x400 / 0x800 / 0x1000 | caller options (skip the box test, use preset states, per-mesh box test) |

The bits 1-9 texgen selection is decoded in VU1.md §5.

**Culling.** The instance box is tested against the frustum (`ClipBoundBox`, VU0 0x570): outside returns, crossing
retests against the guard band.

**Translucency.** Below full opacity the draw is queued twice: a depth-only pass, then the blended pass with
FIX = opacity × 128.

## 7. Character archives (MPF) [F]

**Archive** (`tMdfArchive`): cookie 13, part count (short), header offset (short, 0xC), body offset.

- Parts are 0x60-byte `tMdfModelHeader`s. Each archive has four parts on this disc, `<Name>_H`, `_M`, `_L` and
  `_Shdw`: three LODs and the shadow mesh. NIS faces have one.
- A part's data is RefPack-compressed at `body + mDataOffset` and unpacks to `mDataSize` bytes. The header offsets
  below are relative to the unpacked data.

**Part header** (offsets used by `ResolveCharModel` / `DrawCharModel`):

| Offset | Field |
|---|---|
| 0x10 / 0x14 | data offset / unpacked size |
| 0x18 | the bone table (`tMdfBone`, 0x50 each) |
| 0x1C | hot spots |
| 0x20 | **the chunk table** |
| 0x30 | the matrix lists |
| 0x34 | the blended-matrix table |
| 0x38 / 0x3C / 0x40 | run-time pointers: blends, lists, morph weights |
| 0x44 / 0x46 / 0x48 / 0x4A | counts: blends, lists, chunks, bones |
| 0x50 | the morph-target count (27 / 18 / 36 on the NIS heads, else 0) |

**Data**, in file order:

- 32-byte **name records**: a texture name (`head`, `suit`, `boot`, `hats`, `bord`, `alph`, ...), then a second name
  and a float. ResolveCharModel reads them as follows:
  - the second name `envN` gives the environment-map number;
  - the float × 128 gives the chunk alpha;
  - names starting `alph` or `ea` get chunk flag 0x8000 (alpha-blended).
- The **blended matrices** (`tMdfBlendedMatrix`, 12 bytes): a count and a list of (weight short, bone byte, part
  byte). The weights sum to 100, e.g. 100 or 50 + 50. They are blended on the EE (`GenerateBlendedMatrices`, VU0
  inline asm), so the VU sees one matrix per vertex.
- The **matrix lists**: one per sub-mesh, a count and blended-matrix indices. They are remapped to the shared list
  across parts.
- The **chunks** (0x14 each): flags, name-record index (becomes the texture id), env (short), alpha (short), sub-mesh
  count, sub-mesh table. One chunk is one texture.
  - Flags seen: 0x1 (2,857), 0x11 (831; mostly the `_Shdw` part, bit 4 [G: shadow]) and 0x100 (195: morph).
- The **sub-meshes** (8 bytes): key table, key count. Each sub-mesh pairs with the next matrix list.
- The **keys** (8 bytes): the DMA chain's offset, and the offset of the morph deltas relative to that chain.

**Packets.** For flag 1, DrawCharModel per sub-mesh:

1. `UploadMtx`: FLUSHE; UNPACK V4-32 of 4 × count matrices to qw 0x11 (absolute); UNPACK S-32 of the count to
   qw 0x3FF; MSCAL 0x80 (bone setup), MSCAL 0x70 (empty).
2. A CALL of the first key's chain.

The chain is CNT blocks with RET at the end; it carries its own MSCALs (0x0 or 0x50) between batches. Per batch:

- UNPACK V4-32 of 2 + nStrips qw to TOPS:
  - the GIF tag: strip, context 1, PRIM 0x5C, REGS ST RGBAQ XYZF2, NLOOP = n;
  - (nStrips, boneAddr, nrmAddr, n);
  - the strip lengths.
- STCYCL 3,1, then three UNPACKs interleaved at a 3-qw stride from TOPS + 2 + nStrips:
  - V4-16, unmasked: (u, v in 4.12, boneAddr, nrmAddr);
  - V3-16, masked with STROW w = 0x8000: the normal, 1.15;
  - V3-32, masked with STROW w = 1.0f: the position, float, model space in bind pose.

**Skinning by address.** `boneAddr` is the VU address of the vertex's matrix: 0x11 + 4k selects entry k of the
sub-mesh's matrix list. `nrmAddr` is 0x75 + 3k, the same matrix's rotation rows (VU1.md §6).

- Addresses on the disc run 0x11..0x71, at most 25 matrices per list.
- MSCAL 0x0 reads the addresses per vertex; MSCAL 0x50 uses the header's pair for the whole batch.
- **The chains' other MSCALs** (round S4 survey of all 3,534 parts in MDLPS2.BIG: 0x0 8,208, 0x50 4,617, 0x30 1,853,
  0x20 1,010, 0x40 241):
  - 0x30, the environment pass (VU1.md §6), re-draws the batch last drawn in the same TOPS buffer (the VIF flips
    TOPS at every MSCAL). Every 0x30 on the disc follows a draw of its buffer in the same chain, so a converter can
    mark that batch's triangles for a second, context-2 draw.
  - 0x20 is the shadow program (the _Shdw parts, chunk flags 17); 0x40 kicks the GS state at qw 0x392.
  - Chunk flags on the disc: 1 (the H / M / L / NIS parts), 17 (shadow), 256 (morph; H and NIS heads).

**Morph chunks (0x100).** Each key is one batch without an MSCAL. DrawCharModel follows the batch with, for each
morph target whose weight exceeds 0.01:

- an UNPACK V2-32 of (weight, 12800.0) to TOPS + 0xB4;
- a CALL of the target's delta block: V4-8 entries of (dx, dy, dz, vertex offset) at TOPS + 0xB5. Each block is a
  RET tag whose qwc gives the stride to the next target.

It then ends with FLUSH and MSCAL 0x398. The morph program (0x258, jump-table slot 0x10) adds
`ITOF15(d) × weight × 12800` to the positions in place. Round Q1 (the data): each delta block is a RET tag, then
STCYCL 1,1, an UNPACK V4-8 (signed) to TOPS + 0xB5 and **its own MSCAL 0x2** (the morph program); a target that
moves none of the batch's vertices has a one-qw block with only MSCAL 0x8. The first record holds the count in x;
each other is (dx, dy, dz, 3 × the vertex's index in the batch). So every sent target is applied before the final
MSCAL 0x398 draws. The host applies them on the CPU (RENDERER3D.md "Q1 results"): the heads' faces (36 targets),
the hands' finger poses (27 each) and the board flex (8).

**Textures.** A chunk's name is resolved by `cGraphicsMan_GetTextureID` against textures the outfit code registered
under the 4-character name [G: the outfit picks `<rider>_<name>_<variant>.ssh` from the TXP archive]. DrawCharModel
sets TFX HIGHLIGHT2 on every chunk texture and the rider's specular texture (`mCharSpecTexID[env]`) as context 2.

**LOD.** The game picks a part per distance (`cAnimModel_addModelPartLOD`). World models have no LOD in the record
[G: distance culling only].

## 8. Converting for D3D11 [G unless tagged]

**World models.** Convert at stream-in, per context:

- vertex buffer: float3 position `ITOF15 × vertexScale` (or keep int16 SNORM and fold the scale into the world
  matrix, as the game does), float2 UV (4.12 → float), and a normal (SNORM16x4) on the model;
- index buffer: strips per batch, cut at the strip lengths (strip-cut index or a list);
- per instance: a colour stream (RGBA8, raw PS2 values, ×2 in the shader) that pairs with the shared geometry
  (instancing by vertex stream, one colour buffer per instance);
- the second pass for split contexts: the same vertices with generated UVs and `tex1` (VU1.md §5);
- record each batch's first two vertices: the PS2 never draws a triangle that touches them (ADC), so only whole strip
  triangles exist.

**Characters.** Convert per part:

- float3 position, SNORM normal, float2 UV, and a bone index:
  `(boneAddr - 0x11) / 4` → the sub-mesh's matrix list → the shared blended-matrix id;
- a skinning palette per draw from `GenerateBlendedMatrices`, one matrix per vertex (no per-vertex weights in the
  data);
- morph targets: a sparse delta buffer per target, weights × 12800 / 32768.

**What does not survive:** VU addresses, double buffering, the MSCAL patching, the 0xDEADBEEF placeholders, the
pass-2 ITOP trick.

## 9. The reference extractor: `tools/port/model_convert.py` [F]

It contains no game data, and its output goes to scratch.

**Commands:**

- `world-list` (models per section with instance counts);
- `world RID [--inst N]` (model space with normals, or one instance in world space with its colours);
- `section S` (every instance of a section);
- `char-list`, `char MEMBER[:PART] ... [--txp ARCHIVE]`;
- `--selftest`.

**How it works.** It applies the resolver's fix-ups (`patchSubMeshChain` / `patchInstanceChain` ported to Python,
shared packets included), walks the DMA chain, and runs the VIF codes into a VU1 data-memory model (STCYCL incl. fill
writes, STMASK, STROW, STCOL, STMOD, ITOP, all UNPACK formats). At each geometry MSCAL it reads the batch back the
way the program does. It writes an OBJ (+ a texture name per material), and a PNG from a small z-buffered rasterizer
(textures through `tex_convert.decode_shape`).

**Self-test:** synthetic packets for both layouts, through the patcher, walker, masks and decoders.

**Sweep:**

- all 10,644 world models decode through their own chains (normals) and through their first instance's chain
  (colours): 961,614 vertices, 521,430 triangles, no NLOOP or strip-sum mismatches;
- all 3,534 MPF parts (1,025 archives) decode: 486,514 triangles, no mismatches.

**Checked by eye (Read tool):**

- the tilt-rotor (world 0x0): model space, normals, textured with its orange stripes, the rotor hierarchy placed;
  the same through its instance's colours (baked shading);
- Elise (`HeadA`, `TopA`, `BottomA`, `BootsA`, `HandsA`, `_H` parts): a whole figure in bind pose (A-pose),
  textured with `head` / `suit` / `boot`;
- a board (`BoardFlexA` + `BindingsA` with `ELISETXP`'s `bord`): deck graphic and bindings.

## 10. Open

The renderer's visible gaps are tracked in one list, VISUAL_GAPS.md (round V1); the items below are format questions.

- Model flag bit 0 and context flag bit 0 (= material 0x20000): their readers.
- The `bam.sdb` layout (sections, `m_iNumImages`) and `.phm` / `.psm`. Light pages are not bound to models in any
  record seen; they belong to patches (+0x1A2).
- Animated meshes (`tAnimRecord` channels: cubic segments, `cAnimFrame_update`). The extractor shows the rest pose.
- Morph targets are decoded in format only (the extractor draws the base shape).
- MPF `_Shdw` parts (flags 0x11) and chain 6's shadow entry (0x20).
- Bezier patches (type 1), the bulk of the terrain: next round, with chains 1 / 2.
