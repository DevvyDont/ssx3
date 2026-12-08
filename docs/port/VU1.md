<!-- Published copy of the working note port/VU1.md (privacy-scrubbed and regenerated): do not edit it here. -->

# VU1 microprograms: map and kernels (rounds tex and P6b)

*2026-12-03. §1-4 are the first map (round tex); §5-7 (round P6b) specify the model kernels of chains 3 and 6
and the patch-table slots. Not yet a full specification. [F] = checked against the fork's code, the retail asm or the
disassembly; [G] = inferred. The microcode and its disassembly are game code: the listings live in the scratch
directory (`tex/vu1/c{1..6}.lst`, made with `tools/port/vudis.py --tte --vu 1`), never in git. This file describes
them in prose. VU0_MICRO.md covers VU0; INVENTORY §4 lists the chains.*

## 1. How a program gets onto VU1 [F]

- **Selection.** A draw's program type is draw-state word 0, bits 6-9. `cPS2DeferManager_buildDmaChains` calls
  `cPS2DeferManager_writeVu1ProgramSetup(type, mode, w3)` (object/railmodifier.cpp). The mode depends on what changed:
  - mode 0, when the type changes: a DMA `call` of the type's `.vutext` chain, plus its constants;
  - mode 1, when only the matrix / layer changes: only the per-matrix constants;
  - mode 2 (types 6 / 7): only a call of the per-draw chain w3 (state word 3).
- **What a chain is.** Each chain is a whole overlay of VU1 micro memory. It is a DMA `ret` block carrying these VIF
  codes:
  - BASE / OFFSET (the double-buffered input area that XTOP alternates between);
  - MPG blocks from address 0;
  - for chains 4 and 5, two single-quadword UNPACKs that seed both output buffers.
  - Switching type re-uploads the whole program set. There are no M bits. All six chains decode, and every branch
    lands in loaded code (`vudis --check`).
- **Entry.** The EE starts a program with a VIF MSCAL (`0x14000000 | addr >> 3`) in its packets. The addresses are
  the `D_xxx` VU-address symbols (`config/undefined_syms_auto.txt`) or tables of them.

| Type | Chain (size) | BASE / OFFSET (qw) | Who sets the type [F] | What it draws |
|---|---|---|---|---|
| 0, 8 | none | - | DrawCharModel / tri-strip / particle paths reset it after drawing | GS-direct (PATH2/3) draws |
| 1 | chain 1 (0x24A0 B) | 0x250 / 0xD8 | `cPS2BezierMan::DrawPatches` (uniform 4x4 / 6x6 / 8x8 patches, from the VIF caches) | terrain Bezier patches |
| 2 | chain 2 (0x3EA8 B) | 0x250 / 0xD8 | same function, the mixed-LOD patches | patches stitched between LODs |
| 3 | chain 3 (0x3E08 B) | 0x26 / 0x1B6 | `RenderModel` (no C; its asm sets 0xC0), `RenderTriStrip` / `beginTriStripPacket`, `RenderSpline`, trails and wake (`RenderMultipleBoardTrails`, `RenderBoardWake`), `cPS2GridMesh::Render` | world models and instances, generic strips |
| 4 | chain 4 (0x1920 B) | 0x7 / 0x9A | `RenderParticleEmitter`, `RenderDynamicParticleEmitter(1)`, `cPS2BezierMan::drawSnowSparkles` | particles, snow sparkles |
| 5 | chain 5 (0x898 B) | 0x3 / 0xB | `RenderSnowBoxFlakes`, `RenderSnowBoxFluffs` | falling snow |
| 6 | chain 6 (0x1200 B) | 0xC0 / 0x169 | `InitCharMatrices` (then `DrawCharModel`) | skinned characters |
| 7 | (no upload; uses the resident chain) | - | `SetShadowCharMatrices` | character shadow pass (w3 call only) [G: relies on chain 6 being resident] |

## 2. Entry points per chain [F unless tagged]

- **Chains 1 and 2: one stub table at fixed addresses.** Both chains put entry stubs at the same 14 addresses
  (0x610, 0x648, 0x680, 0x6B8, 0x700, 0x748, 0x790, 0x7D8, 0x868, 0x8A0, 0x910, 0x930, 0x980, 0xA38). Whichever
  patch chain is resident, the same table works.
  - **The EE side.** It takes the entry from per-LOD tables. `str_at_HP[lod]` is a pointer table (a splat misname)
    to three .bss tables; `cPS2BezierMan_mixedPatchProgramTable` is a fourth.
    - The static initializer `__sti__all_in_one_render_cpp` (no C) fills them from these `D_` symbols. Each entry is
      8 bytes (`sTex_CE20`: the MSCAL immediate, i.e. the address >> 3, then a pad word); 12 entries per table.
    - The uniform pass uses entry `[2 + clip]` (`emitUniformPatch`, clip = the patch's mClip). The projector passes
      use `[6 + clip]`, the shine pass `[8 + clip]`, the mixed pass the mixed table's `[2 + clip]`.
    - **Slot contents [F: traced by running the initializer's retail asm in a small MIPS emulator in scratch].**
      Entries 4-11 are the same in the three uniform tables.

      | Entry | 4x4 table | 6x6 table | 8x8 table | mixed table (chain 2) |
      |---|---|---|---|---|
      | 0, 1 | 0x610 | 0x648 | 0x680 | 0x930 |
      | 2 (uniform, clip 0) | 0x6B8 | 0x700 | 0x748 | 0x9A0 |
      | 3 (uniform, clip 1) | 0x790 | 0x7D8 | 0x820 | 0xA38 |
      | 4 / 5 | 0x868 / 0x8A0 | same | same | 0xB00 / 0xB68 |
      | 6 / 7 (projector) | 0x8D8 / 0x910 | same | same | 0xC48 / 0xC48 |
      | 8 / 9 (shine) | 0x948 / 0x980 | same | same | 0xCF0 / 0xCF0 |
      | 10 / 11 | 0x948 / 0x980 | same | same | 0xCF0 / 0xCF0 |

    - So the grid size picks only the setup routine (entries 0-3), and the clip bit picks the output kernel: the
      chain 1 uniform stubs run setup + the base kernel 0x09B0 + 0x0C30 (clip 0) or + 0x0D40 (clip 1) [F]. 0x0C30 is
      the plain output and 0x0D40 the clipped one [G].
    - The projector stubs (0x8D8 / 0x910) call a routine at 0x0B60, the shine stubs (0x948 / 0x980) one at 0x0BC8,
      then the same output kernels; neither re-runs the base kernel [F]. They re-texture the grid the uniform pass
      left in memory [G]. Nobody was seen using entries 0, 1, 4, 5, 10 and 11 (open).
  - **Chain 1's stubs.**
    - Each stub calls (`bal vi15`) one of four tiny setup routines at the top of micro memory, then one or more
      kernels, then ends (E bit).
    - A setup routine stores XTOP and per-variant counts in data memory (qw 39, 510). The variants match the three
      grid sizes [G].
    - 0x610 / 0x648 / 0x680: setup 0 / 1 / 2, then the base kernel at 0x09B0.
    - 0x6B8 / 0x700 / 0x748: the same, then a second kernel at 0x0C30.
    - 0x790 / 0x7D8: setup + 0x09B0, then 0x0D40.
    - 0x868 / 0x8A0: a fourth setup, then kernels 0x0ED0 / 0x10A8.
    - 0x8D8 / 0x910 and 0x948 / 0x980: 0x0B60 or 0x0BC8, then 0x0C30 / 0x0D40 (traced in round P6b). 0x930: an
      empty program in chain 1 (the mixed table points at chain 2's 0x930).
    - 0xA38: a long multi-pass sequence over several kernels.
    - The shine / projector passes are among the later ones [G].
  - **Chain 2's stubs.** 0x930 / 0x9A0 / 0xA38 load colour constants (qw 7, 9) into the GIF-tag quadwords of both
    output buffers, then call the kernel at 0x0D90. 0xB00 / 0xB68 call 0x0000 first, then 0x1990. 0xC48 / 0xCF0 call
    0x1580. (0x980 is empty.)
- **Chain 3** [F, from the EE]:
  - 0x12B0 / 0x12B8: tri strip, first / continuation batch (`cPS2GraphicsMan_triStripFirstFlag`);
  - 0x3BF0: spline;
  - 0x3A00 / 0x3A08: trail and wake ribbons, first / continuation;
  - 0x2270 / 0x22C8: streamed world model sub-meshes, first / later batch. `cPS2ChunkResolve` writes these MSCALs
    into the model packets at stream-in. Each reads ITOP: 0 runs pass 1, non-zero runs pass 2 (§5);
  - 0x2320 / 0x2358: the pass-1 bodies of the same two entries, with no ITOP test (`patchDmaChainNoSplit`);
  - 0x2400: extra pass packets for split / flagged meshes (`cPS2ChunkResolve_mscal2400Packet`). The program only
    XGKICKs data qw 0x1F, the first quadword of chain 3's constant block [F]; a GS state packet between passes [G].
- **Chain 4:**
  - 0x0: static particle emitters;
  - 0x510: dynamic emitters;
  - 0xA00 / 0xF10: `RenderDynamicParticleEmitter1`, normal / avalanche;
  - 0x1460: snow sparkles (bezierman `CopyQuads`); decoded in round G1 (TERRAIN.md §11).
  - The chain pads between programs with `nop[E] nop` stubs.
- **Chain 5:** 0x0 snow flakes, 0x408 snow fluffs.
- **Chain 6:**
  - The first 0x90 bytes are a jump table of 8-byte stubs: 0x00 → 0x398 (main draw), 0x10 → 0x258 (morph),
    0x20 → 0xCB8 (shadow), 0x30 → 0xB58 (environment pass), 0x40 → 0x7D8 (kicks data qw 0x392), 0x50 → 0x7F8
    (one bone per batch), 0x60 → 0x80, 0x70 empty, 0x80 bone setup [F]. §6 specifies them;
  - 0x80, then 0x70: two MSCALs that `UploadMtx` / `AddMats` queue back to back after the bone-matrix UNPACKs;
  - 0x398: `DrawCharModel`'s mesh program, issued per sub-mesh, sometimes after a FLUSH.

## 3. Inputs (VIF data the programs read)

- **Constants and matrices, from `writeVu1ProgramSetup` [F]:**
  - **Matrices.** Types 1, 2, 3 and 6 UNPACK quadwords 8-13 of the current 0x180-byte matrix record to data qw 0-5:
    worldView (4 qw), guard-band scale, guard-band offset.
    - Type 4 takes the world-view set in mode 0 and the world-clip set in mode 1.
    - Type 5 takes the screen set.
    - The UNPACKs are all V4-32.
  - **Chain 1** takes the 12-quadword block `vu1_deferProgram1Constants` (a DMA ref).
  - **Chain 3** takes the 7-quadword block `vu1_deferProgram3Constants`.
  - **Chain 2** takes two EE-built UNPACKs: 11 quadwords at qw 0 and 42 at qw 0x200. Between them they carry:
    - fixed GS values (0x80 colour pairs);
    - its GIF tags (section 4);
    - two `cBezierMan` buffers;
    - the step constants 1/3, 1/5 and 1/7 (the 4-, 6- and 8-point grids [G]).
    - The split between the two blocks is not checked.
  - **Chain 6** also takes world x a texture-bias matrix (4 qw at qw 0x392), built once into
    `cPS2DeferManager_writeVu1ProgramSetup_texBiasMatrix`: texture projection for the environment / specular pass [G].
- **Kernel view, chain 1 [F, disassembly].**
  - The base kernel reads data qw 0-5 (the matrices), 7 and 9 (constant block).
  - It reads its LOD's counts through the setup routine's pointer (qw 12 + variant).
  - It writes two output GIF packets at qw 0x60 and 0x121 (double-buffered), then XGKICKs them.
- **Per-draw data, from the EE packet builders [F for the formats named in the code; G for their meaning]:**
  - patches: the VIF caches built by `buildVifCachePacket`: V3-32 and V2-32 with the write mask, positions and UVs [G];
  - mixed / shine passes: V4-8 (per-edge LOD or colour [G]);
  - projector passes: V4-32 (light matrices);
  - tri strips, ribbons, wake: V4-32;
  - dynamic particles: V4-8;
  - characters: V2-32 in `DrawCharModel`, plus V4-32 bone matrices (`UploadMtx`).
  - World models (type 3) and characters (type 6) carry most of their vertex data inside the prebuilt packets of the
    streamed model records and MPF files. MODELS.md §4-7 gives their UNPACK layout; §5-6 here give what the
    programs compute from it.

## 4. Outputs (GIF) [F for the tags decoded; G for the rest]

- **Chains 1 and 3** take their GIF tags from their constant blocks; **chain 2** from the quadwords the EE builds.
  The tags decoded so far share one shape:
  - PACKED, PRE set, EOP set, NLOOP 0 (the kernel ORs in the count; chain 1 keeps EOP = 0x8000 in a register);
  - 3 registers per vertex: ST, RGBAQ, XYZF2 (perspective texture coordinates with Q, Gouraud colour, position with
    fog). The register list was checked for chains 1 and 3; for chain 2 only PRIM and NREG were;
  - PRIM tri-strip or tri-fan, Gouraud + textured + alpha-blended.
- **Contexts.** Chain 1 and chain 2 each have a strip tag and a fan tag for both GS contexts. In chain 3's block the
  decoder found a context-2 strip and fans for both contexts. It only recognises tags with this register shape, so a
  differently shaped tag would be missed.
  - The two contexts carry the multi-texture passes (base and lightmap / detail) [G].
- **XGKICK counts per chain:** c1 11, c2 9, c3 8, c4 10, c5 4, c6 5.
- **Chains 4 and 5 (round S6, §9) [F].** The seeded tag (qw 0x13B / 0x29A in chain 4, 0x19 / 0x209 in chain 5) is
  PACKED, PRE, EOP, NREG 5 with registers ST RGBAQ XYZ2 ST XYZ2 and PRIM 0x56: a **sprite**, flat, textured, blended,
  unfogged. Each particle is one sprite (5 qw). Chain 6 is §6.
- **For HLSL [G].** Each program becomes a vertex shader (transform, guard-band clip and Q / fog) plus fixed blend
  state. The GS-side state (TEX0 / ALPHA / TEST per context) comes from the draw state, not from the microcode.

## 5. Chain 3, world model kernel (entries 0x2270 / 0x22C8) [F unless tagged]

Read from the disassembly (round P6b). MODELS.md §4-6 gives the input packet and the object constants; this section
says what the program computes from them. "TOPS" is the input buffer XTOP returns.

**Data memory it uses.**

| qw | Contents | Written by |
|---|---|---|
| 0-3, 4, 5 | worldView, guard-band scale, guard-band offset | EE, `writeVu1ProgramSetup` |
| 6-9 | composite C = worldView x object matrix | pass-1 setup |
| 10-13 | texture matrix (copy of object constants TOPS+5..8) | pass-1 setup |
| 15-24 | ten lighting vectors L0..L9, xyz scaled by 128; L0.w = 128, the others' w = 0 | pass-1 setup, lit only |
| 25-27 | normal matrix rows N0..N2 (copy of TOPS+9..11) | pass-1 setup, lit only |
| 0x1F, 0x20 | GIF tags: context-2 strip (PRIM 0x25C), context-2 fan (0x25D) | constant block |
| 0x21-0x24 | saved return address, the object flags (qw 0x22.w), saved fan PRIMs | the program |
| 0x3C8, 0x3E4 | the clipper's two fan output buffers (tags with context-1 fan PRIM 0x5D) | constant block |
| TOPS+0xDB.. | output GIF packet | the program |

**Control flow.**
- **Entry 0x2270 (first batch):** XITOP. ITOP 0 → pass 1 with the batch at TOPS+0x1B; otherwise → pass 2.
  Entry 0x22C8 does the same with the batch at TOPS (later batches), and skips the per-object setup.
- **Pass-1 setup (first batch only):**
  - copies the flags word TOPS+4.w to qw 0x22.w;
  - if flags bit 0 (lit): the lighting copy above;
  - builds C, copies the texture matrix, and loads the guard-band scale / offset.
- **Per batch:**
  - texgen (below) rewrites the batch's UV array in place;
  - if lit, the lighting routine writes each vertex's colour straight into the RGBAQ slot of the output packet;
  - then one vertex loop, chosen by flags bit 0x20 (clip) and bit 0 (lit):
    - unclipped, unlit: copies the colours from the batch's third array;
    - unclipped, lit: leaves the colour slots alone;
    - clipped: tests every triangle;
  - XGKICK of TOPS+0xDB.
- **Pass 2 (ITOP non-zero, the routine at 0x2710; round P6c):**
  - texgen with the second mode field (flags bits 6-9) rewrites the batch's UV array in place;
  - the output tag at TOPS+0xDB is the batch tag with its PRIM word replaced by qw 0x1F's (context 2);
  - **unclipped (flags bit 0x20 clear): routine 0x3360 rewrites only the ST of each vertex** in the output packet
    pass 1 left at TOPS+0xDC: ST = (u, v, 1, 1) · Q, with Q read back from the w lane of pass 1's STQ, 3 qw per
    vertex. XYZF2 and RGBAQ stay pass 1's (so lit colours carry over). Then it kicks TOPS+0xDB again;
  - **clipped:** the clipped loop (0x2F60) recomputes everything, with no lighting call (colours from the third
    array). The fan buffers' PRIM words are swapped for qw 0x20's and restored afterwards.
  - So a lit, split model would show normals as colours only in the clipped pass 2. No streamed instance is lit
    (MODELS.md §5) [G: why this never shows].
- **Pass 2 under double buffering [F for the chain, G for the VIF behaviour assumed].** A split batch's chain is
  ... MSCAL (pass 1), ITOP 1, MSCAL 0x2400, MSCAL 0x2270 / 0x22C8 (MODELS.md §4), with no UNPACK between them.
  - TOPS swaps at every MSCAL. Pass 1 runs on buffer A, 0x2400 on B, pass 2 on A again: the same input batch and
    pass 1's output packet, which the unclipped pass 2 needs.
  - 0x2400 only XGKICKs qw 0x1F: a tag with PRE set and NLOOP 0 (it writes PRIM, context 2, and draws nothing).
    Its kick also waits for pass 1's kick to finish before pass 2 rewrites that packet [G: the reason for it].
  - Each batch finishes both passes before the next batch's UNPACK.

**Vertex transform, unclipped loop.**
- p = itof15(position), with w = 1. The vertex scale is not applied here: it is folded into the object matrix
  (MODELS.md §6).
- The loop first folds the guard-band mapping into C, column by column: C'_i = s ⊙ C_i + o · C_i.w, where s, o are
  qw 4, 5.
- c = C' p; Q = 1 / c.w; XYZ = ftoi4(c · Q).
  - This equals s ⊙ (c/w) + o when s.w = 1 and o.w = 0 [G: those two values not checked].
  - Z ends up as a 28.4 value that the GS reads as a 24-bit depth [G].
- STQ = (u Q, v Q, Q), with (u, v) = itof12 of the UV array after texgen.
- Output, 3 quadwords per vertex: STQ, RGBAQ, XYZF2.
- The first two vertices of every strip get 0xFFFF in their XYZF2 w word: the ADC bit (no drawing kick), plus F =
  0xFF. The other vertices carry ftoi4(1.0) there.
- F is unused: PRIM 0x5C / 0x25C have no FGE bit, so **chain 3 models are not fogged on the GS** [F for the PRIM
  bits; whether fog comes from anywhere else is open].
- The kernel does no backface culling.

**Clipped loop.**
- c = C p (no fold); CLIPW of c.xyz against c.w.
- After each vertex, FCAND with 0x3FFFF tests the flags of the last three vertices. If any of them is outside any
  plane, the triangle goes to the clipper at 0x3198, which writes fans into the buffers at 0x3C8 / 0x3E4.
- The strip vertex is still emitted, with the guard-band mapping applied after the divide [G: the order of operations
  in this loop was not read in full; the ADC handling of clipped triangles is not read].
- **The clipper (round P6c).** Entry 0x3198 runs per flagged triangle:
  - it gives the strip vertex the ADC bit, so the GS draws nothing from the strip for it;
  - **trivial rejects (FCAND / FCOR on the last three vertices' flags):** the triangle is dropped when any vertex
    is outside +z, or when all three are outside the same one of -z, -y, +y, -x, +x;
  - otherwise it copies the three vertices into a polygon buffer at qw 0x392: c = C p (no guard-band fold), the
    UVs as itof12, the colours read back from the output packet as itof0.
  - The polygon clipper at 0x1630 then clips against **-z, -x, +x, +y, -y in that order** (signed distances
    w + z, w + x, w - x, w - y, w + y). It ping-pongs between buffers 0x392 and 0x3AD and stops when the polygon
    empties. The +z plane is never clipped, only rejected.
  - This agrees with the Rust reference (https://github.com/andersfischernielsen/ssx3-decomp, MIT;
    docs/investigation/phase3-render.md).
  - Not read: the per-edge interpolation and the fan emit / kick order.

**Texgen.**
- The mode is a field of the flags word: bits 1-4 for pass 1, bits 6-9 for pass 2. The result replaces the UVs.

  | Pass 1 | Pass 2 | Source | Operation |
  |---|---|---|---|
  | 0 | 0 | UV array | none |
  | 2 | 0x40 | UV array | (u, v)' = T0.xy u + T1.xy v + (T2 + T3).xy |
  | 4 | 0x80 | position array | the same 2x2 + offset on (x, y), the raw position integers read as 4.12 |
  | 8 | 0x100 | normal array | (u, v) = T0.xy n.x + T1.xy n.y + T2.xy n.z + T3.xy, with n = itof15 |
  | 0x10 | 0x200 | position + normal arrays | sphere map, routine 0x3400 (below) |

  Here T0..T3 = qw 10-13, the texture matrix.
- **Sphere map (0x3400, round P6c) [F for the arithmetic, G for the names].** Per vertex, with p = itof15(position),
  w = 1, and n = itof15(normal):
  - e = (T0 p.x + T1 p.y + T2 p.z) ⊙ (T0.w, T1.w, T2.w) + T3: the eye-space position, with the rows' w lanes as a
    per-lane scale;
  - m = T0 n.x + T1 n.y + T2 n.z: the normal, not renormalised;
  - ê = e / |e|, r = ê - 2 (m·ê) m, r' = r + (0, 0, 1);
  - (u, v) = 0.5 · r'.xy / |r'| + 0.5, stored as ftoi12 over the UV array.
  - This is the classic OpenGL sphere map.
- The Rust reference names the same bits (UV matrix, planar xy, normal → UV, sphere map). The dispatch above was
  checked against the microcode.
- RenderModel's "reflection" flag 0x100 (MODELS.md §6) is the pass-2 normal → UV mode.

**Lighting (lit models, flags bit 0).**
- m = N n = N0 n.x + N1 n.y + N2 n.z, with n = itof15(normal) and N from TOPS+9..11. It is not renormalised.
- col = L0 + L1 m.x² + L2 m.y² + L3 m.z² + L4 m.x m.y + L5 m.z m.x + L6 m.y m.z + L7 m.x + L8 m.y + L9 m.z.
- Each channel is clamped to [0, 255] and converted by ftoi0. Alpha is always 128.
- This is a general quadratic in the normal: the span of the order-2 spherical harmonics, i.e. irradiance-style
  lighting. The EE packs the light rig into the ten vectors [G: the EE-side packing in `tLightMats` is not traced].
- The vectors are scaled by 128 because GS modulation treats 128 as 1.0.

**Unlit models.** The colour is the batch's RGBA5551 array as the V4-5 UNPACK expands it: each 5-bit channel shifted
left by 3; alpha 0x80 or 0. So colour 1.0 is 0x80 at most, and alpha is 0 or 1.0 in GS terms.

## 6. Chain 6, character kernels [F unless tagged]

**Data memory.**

| qw | Contents |
|---|---|
| 0-3, 4, 5 | worldView M, guard-band scale, offset (EE) |
| 7-16 | ten lighting vectors, same quadratic as §5. The routine at 0x1150 scales all four lanes by 255 (round S4: `InitCharMatrices`' packet runs it after uploading `SetIrradiance`'s vectors) |
| 0x11 + 4k | bone matrix k (V4-32 from `UploadMtx`, up to 25); the count at qw 0x3FF.x |
| 0x75 + 3k | normal rows of bone k (bone setup) |
| 0x392 | GIF tag words (the environment pass copies its y/z/w; entry 0x40 XGKICKs from here) |
| 0x393-0x395 | E, rows 0-2 of camera x bias (round S4, below) |
| 0x396 + 3k | bone k's environment rows, X_k E |
| TOPS+0xB4.. | output packet |

**Bone setup (0x80).** For each of the n uploaded matrices X_k:
- X_k is replaced by X_k M (bone → clip);
- three rotation rows go to 0x75 + 3k;
- X_k E goes to 0x396 + 3k.

The rotation rows are taken **before** the concatenation (round S4, from the listing at 0x80): they are rows 0-2 of
the uploaded X_k, so lighting and the environment UV work on the world-space normal. The environment rows are
X_k[i].x E0 + X_k[i].y E1 + X_k[i].z E2, also from the uploaded X_k.

**E (round S4) [F].** `writeVu1ProgramSetup` type 6 (object/railmodifier.cpp) uploads rows 0-2 of
`Mat4MulVolatile(world, bias)` = world x bias in row-vector order, with world the current view matrix (the draw
record's world, `*mCurrentView`) and bias the texture-bias matrix: rows (0.5, 0, 0, 0), (0, -0.5, 0, 0), (0, 0, 0, 0),
(0.5, 0.5, 1, 1). So E_i.xy = (0.5 V_i.x + 0.5 V_i.w, -0.5 V_i.y + 0.5 V_i.w) for camera rows V_0..2 (w = 0 for an
affine camera), and the environment UV is u = 0.5 (m V).x + 0.5, v = -0.5 (m V).y + 0.5 with m the world normal:
a view-space normal map ("matcap"), scaled to [0, 1].

**Main draw (0x398), per strip and per vertex.**
- The input is MODELS.md §7's interleave:
  - uv = itof12(u, v);
  - n = itof15(normal);
  - p = the float position, w = 1;
  - B = the 4 qw at the vertex's boneAddr;
  - R = the 3 qw at its nrmAddr.
- c = B p; m = R n; Q = 1 / c.w.
- col = the §5 quadratic in m with the ×255 vectors, clamped to [0, 255], ftoi0.
  - Alpha comes from the w lanes, which the EE sets [G].
  - Characters can reach 2× the brightness of world models: 255 against GS 1.0 = 128 [G].
- STQ = (u Q, v Q, Q); XYZ = ftoi4(s ⊙ (c Q) + o).
- **Culling.**
  - CLIPW tests c Q against 1.0; FCAND over the last three vertices gives the ADC bit (XYZF2 w = 0x7FFF + flag).
  - At each strip start, FCSET 0x3FFFF makes the first two vertices fail.
  - So character triangles that touch the outside of the guard band are dropped whole: no clipper and no
    backface culling.
- Output: 3 qw per vertex at TOPS+0xB4 behind a copy of the batch's GIF tag, then XGKICK.

**Other programs.**
- **One bone per batch (0x7F8, slot 0x50).** Same as the main draw, but B and R come from the batch header
  (qw 1.y / 1.z) instead of each vertex.
- **Morph (0x258, slot 0x10).** For each V4-8 delta record at TOPS+0xB5, the vertex is picked by the record's w
  byte (& 0xFF), and position += itof15(delta) · weight · 12800. (weight, 12800) arrive as a V2-32 at TOPS+0xB4.
  - After its loop the program branches to just before 0x398, so it is morph-then-draw [F].
  - DrawCharModel's morph path (chunk flag 0x100) computes its MSCAL from `D_398`, the plain draw, after the delta
    uploads. Round Q1: the delta blocks carry the morph MSCAL themselves (MSCAL 0x2 after each target's UNPACK;
    MODELS.md §7), so each target runs the morph program and the last MSCAL draws.
- **Environment pass (0xB58, slot 0x30).** Re-uses the output packet of the main pass (round S4: of the batch last drawn
  in the same TOPS buffer; the VIF flips TOPS at every MSCAL, so "MSCAL 0, MSCAL 0, MSCAL 0x30, MSCAL 0x30" re-draws
  both buffered batches; all 1,853 MSCAL 0x30 on the disc follow a draw of their buffer in the same chain):
  - it rewrites the GIF tag's y/z/w words from qw 0x392;
  - it rewrites each vertex's ST to ((X_k E) n).xy + 0.5, multiplied by that vertex's Q from the main pass's STQ;
  - k comes from the vertex's nrmAddr.
  - A view-space reflection / sphere map for the board and suit shine [G: meaning].
- **Shadow (0xCB8, slot 0x20).**
  - Copies the batch tag;
  - transforms positions with the bone rows;
  - writes a constant colour with alpha 0 (MFIR of VI0) and the guard-band mapping.
  - Not read in full.
  - **Batch layout (round S7, decoded from the _Shdw parts' chains):** it is not the draw batch's layout.
    - The header V4-32 x (2 + strips) is at TOPS as usual: GIF tag; (strips, boneAddr, 0, n); the strip lengths.
    - Then **one** UNPACK V4-32 x n at qw (2 + strips): x, y, z as floats and the vertex's boneAddr as an integer
      in w ((boneAddr - 0x11) / 4 = the matrix-list slot, as for draw batches).
    - There are no UV and no normal arrays.
  - All 55 _Shdw parts on ARA1 decode this way (5,945 vertices, 4,242 triangles, 0 bad).
  - The matrix is SetShadowCharMatrices' (cPlayerShadow +0x110, world -> the light's clip, row vectors), then
    x scale (w / 2, h / 2) + (2048, 2048): pixels of the locked texture, whose XYOFFSET is 2048 - size / 2.
- **0x7D8 (slot 0x40)** XGKICKs the packet at qw 0x392 (GS state for the environment pass [G]). Slot 0x70 is an
  empty program; `UploadMtx` queues it after 0x80 [G: as a sync point].

## 7. For the D3D11 renderer [G]

- **World models (chain 3)** become one vertex shader.
  - **Inputs:** position int16x3 / 32768, UV int16x2 / 4096, and either normal int16x3 / 32768 or colour 5551.
  - **Constants:**
    - worldView x object (the object matrix carries the vertex scale);
    - the texture matrix;
    - N and L0..L9 (divide the GS ×128 out: colour / 128 is the modulate factor, which may exceed 1);
    - the flags word.
  - Clip-space output goes straight to the rasterizer. Hardware clipping replaces the guard band, the clipper and
    the ADC tricks.
  - Texgen modes 0 / 2 / 4 / 8 are a few lines each; 0x10 / 0x200 is a standard sphere map (§5).
  - Perspective-correct UVs come for free; drop the manual Q.
- **Strips** become indexed triangle lists at load: alternating winding, ADC = restart, degenerates removed
  (`tools/port/model_convert.py` does this). Set CullMode NONE until the winding conventions are confirmed: the PS2
  path never culls.
- **Pass 2** (split materials, context 2) is a second draw of the same vertices:
  - texgen from bits 6-9;
  - colours from the third array;
  - the second texture and blend state from the material (MODELS.md §3).
- **Characters (chain 6)** are standard one-matrix skinning: bone index k = (boneAddr - 0x11) / 4.
  - The palette is the uploaded bone → world matrices; concatenate view-projection in the shader.
  - Normals use the same matrix's rotation; the quadratic lighting uses vectors / 255 × 2 relative to world models.
  - The environment pass is a second draw with UV = (X_k E n).xy + 0.5 and its own blend state.
  - Morph deltas can be applied on the CPU before upload.
- **Behaviour differences to accept:**
  - the PS2 drops whole character triangles at the guard band, where the PC will clip them;
  - lit-model normals are not renormalised (keep that, it is part of the look).

## 8. Next steps (P6)

The renderer's visible gaps are tracked in one list, VISUAL_GAPS.md (round V1); the items below are spec questions.

1. Chain 3:
   - done in round P6c (§5): the clipper's rejects and plane order, the pass-2 ST rewrite (0x3360), the sphere map
     (0x3400), and pass 2 under double buffering. Still open: the clipper's interpolation and fan kick order;
   - the ribbon and tri-strip programs 0x12B0 / 0x12B8, 0x3A00 / 0x3A08: done in round S6 (§9). Still open: the
     spline program 0x3BF0.
2. Chain 6:
   - the shadow program;
   - what starts the morph program;
   - pre- or post-concatenation normal rows: before (round S4);
   - who calls 0x1150: `InitCharMatrices` (round S4);
   - the EE's packing of `tLightMats` into the ten vectors.
3. Chains 1 / 2: specified in TERRAIN.md §5 (round P6c): the base kernel 0x09B0, the lightmap / output passes
   0x0C30 / 0x0D40, the projector and shine UV routines 0x0B60 / 0x0BC8 (via 0x1B98), and chain 2's mixed kernel
   0x0D90 with its edge re-evaluation and stitching strips. Still open:
   - chain 2's 0x1580 and 0x1990 / 0x1CB8, and chain 1's 0x0ED0 / 0x10A8 (entries 4 / 5);
   - both clippers;
   - the users of table entries 0, 1, 4, 5, 10 and 11.
4. A VU1 micro-mode interpreter in scratch (paired upper / lower issue, Q / P latency, the FMAC / clip flag
   pipeline), run on real batches from `model_convert.py` to check the §5-6 equations numerically. Not done.
   tools/port/vu0_equiv.py models VU0 macro mode only.
5. Chains 4 and 5: the GIF templates and chain 4's three particle programs: done in round S6 (§9). Still open:
   chain 4's 0x510 random order, the avalanche program 0xF10, qw 6 of the view block, and chain 5 (the snow box:
   not drawn on ARA1).

## 9. Ribbons and particles (round S6, 2026-12-03) [F unless tagged]

**Chain 3, 0x3A00 / 0x3A08 (trails and the wake).**
- The EE sends two rings of `tBxVertex` (3 qw each: u, v, q, pad; r, g, b, a as ints; position) and a header with
  the count and two alpha factors (fa, fb). The program interleaves ring A vertex k and ring B vertex k.
- Vertex alpha = FTOI0(ITOF0(a) x clamp(fa + k fb, 0, 1)). RGB, ST and position pass through.
- It writes count x 6 into the header's qw 1.x, then branches to the tri-strip kernel 0x12B8. That kernel is the
  one `RenderTriStrip` uses (0x12B0): transform by the guard-band matrix, Q = 1 / w, ST x Q, colours as given, and
  ADC to drop whole triangles.
- So trails, the wake and `RenderTriStrip` share one strip path on the PC (pcgraphicsman.cpp `addStrip`).

**Chain 4 (particles).** Each program re-creates every particle every frame from the emitter (`tParticleEmitter`,
21 qw at xtop) and random seeds. There is no per-particle state on the EE.
- **Constants (qw 0-6 of the view block).**
  - qw 0-3: the guard-band matrix; qw 4 / 5: the scale and offset.
  - qw 6.xy: a per-axis size factor [G: the projection's diagonal]. The PC uses the screen matrix's focal lengths.
- **Random numbers.** RINIT / RNEXT. Every value is in [1, 2), and the EE pre-offsets the bases by -1.5 x range
  (`setSize`, `setColour`, ...). The LFSR taps (bits 4 and 22) are PCSX2's documented behaviour [G].
- **Motion.** position = X + F a + (F - V) g(a), with g(a) = -0.73 a' + 0.113 a'^2 and a' = min(a, 2.7). That
  is a fit of e^-a - 1: damped motion toward the terminal velocity F (`Force`, stored as force / damp^2). Times
  are already in damp units (`EndTime` = t x Damp).
- **Size.** Size0 + SizeR r + SizeFinalDelta x age / life. The sprite's half-size in pixels is size x qw6 x qw4 / w,
  clamped to 64 (0x0, 0x510) or 128 (0xA00).
- **Blur.** max(NumBlur, 1) copies at ages a, a - BlurStep, ... (stopping when a < 0). Each copy's alpha is
  scaled by 1, 1 - BlurAlpha, and so on.
- **Clip.** A particle is dropped whole when its centre fails CLIPW against the guard band.
- **Sprite corners.**
  - 0x0: UpperUV at centre - half, LowerUV at centre + half.
  - 0xA00: the other way round.
  - Z is the centre's.
- **0x0, static (`RenderParticleEmitter`).**
  - Particle i has age = EndTime - i x TimeStep. The loop stops after the first negative age.
  - Each seed field (`SeedX0` ... `SeedLife`) is its own stream and steps once per particle.
  - life = Life0 + LifeR r; X = X0 + Xi i + Xr0 r + Xr1 r; V = V0 + Vr0 r + Vr1 r + Vr2 r.
  - colour = C0 + Cr0 r + Ct age + Cr1 r, with RGB clamped to 0..255 and alpha not clamped.
  - A culled blur copy keeps its alpha step (the decrement sits in the kick path's delay slot).
- **0xA00, dynamic colour (`RenderDynamicParticleEmitter1`).**
  - The EE sends blocks of 43 sub-emitters: header (seg, step, fstep, v) at qw 21, positions at qw 22 (plus the
    next), velocities at 66 and colours (V4-8) at 110.
  - Order: oldest first, from `m_subEmitterId + 1`. The ring counts down, so entry g is the g-th newest.
  - Sub-emitter g: its seed is velocity.w. A value below 1 means not emitted: skipped, with the time still advanced.
    RINIT happens once per sub-emitter; then nine RNEXTs per particle (r1..r9).
  - Particle j: t = j / step, age = (g x step + j) x TimeStep.
  - X = lerp(pos) + X0 + Xi age + Xr0 r1 + Xr1 r2; V = lerp(vel) + V0 + Vr0 r3 + Vr1 r4 + Vr2 r5.
  - colour = C0 x lerp(colour) / 255 + Cr0 r6 + Ct age + Cr1 r7. RGB is clamped to 0..128; alpha is >= 0.
  - life = Life0 + LifeR r9; size uses SizeR r8.
- **0x510, dynamic (`RenderDynamicParticleEmitter`).**
  - Blocks of 64; velocities at qw 87.
  - colour = C0 + Cr0 r + Ct age + Cr1 r, clamped to 255.
  - It uses nine RNEXTs in a different register order. The PC uses 0xA00's order [G].
- **0xF10 (avalanche).** Not read; taken as 0xA00 [G].
- **Chain 5 (the snow box).** Decoded in round S9; see §10. The ARA1 traces above saw 0 calls because the world
  painter's snow is 0 there. Snow Jam's race has snow (§10).

## 10. Chain 5, the snow box (round S9, 2026-12-03) [F unless tagged]

Programs 0x0 (`RenderSnowBoxFlakes`) and 0x408 (`RenderSnowBoxFluffs`), listing scratchpad/tex/vu1/c5.lst.
cSnowFall::render (visualfx/boardwakefx.cpp) pushes a draw state (layer 7, alpha mode 5, or the test's additive 7;
effect texture 8) and calls cSnowBox::render for each box (up to 6 a frame). That call fills a tSnowBoxData
(visualfx/snowbox.h).

- **Constants.** qw0 is the screen scale (z / 16) and qw1 the screen offset. qw2 holds (viewProj[0], viewProj[5]).
- **Input (xtop).**
  - qw 0-3: box matrix x mViewProj.
  - qw 4: (0, 0, ., 0) ST. qw 5: (1, 1, ., 0) ST.
  - qw 6: the cell offset (-1.5).
  - qw 7: the colour, RGBA x 128.
  - qw 8: (count, seed1..3).
  - qw 9: min + flake size. qw 10: max + box scale.
- **Random streams.** There is one per axis. RINIT takes the seed's integer bits as a float's mantissa (0x3F800000 |
  seed & 0x7FFFFF) and RNEXT steps the LFSR (taps bits 4 and 22, as PCSX2 has it). Each value is in [1, 2).
- **Position.** It is offset + r. Then each axis on its own: + 1 where it is below min, - 1 where it is not below
  max. The result goes through the matrix.
- **Sprite.** A GS sprite (PRIM 0x56: ST RGBAQ XYZ2 ST XYZ2) centred on the point, with half size flake size x
  (viewProj[0], viewProj[5]) x screen scale / w. ST (0, 0) is at centre + half and (1, 1) at centre - half. It has
  the flat colour and the centre's Z.
- **0x0 flakes.** A flake whose centre fails CLIPW (|x|, |y|, |z| <= |w|, tested through FCAND on the clip flags)
  is dropped.
- **0x408 fluffs.** There is no clip test. With d = clip z / box scale, the alpha is full up to d = 0.8, then x
  clamp(1 - 3.33 (d - 0.8), 0, 1).
  - A fade-in (x clamp(3.33 d, 0, 1)) is taken only when d <= the fluff's z - max.z. That register is reused from
    the wrap test, so in practice only fluffs at or behind the eye take it.
  - [G] 0.8: the upper instruction paired with LOI reads the old I (0.8, not the new 0.3).
- **The PC.** host/gfx/particles.cpp cPCGraphicsMan::snowBox runs this on the CPU into one draw per box.
  SSX3_SNOW_TEST="flakes[,fluffs[,size]]" forces cSnowfallToggles' test values for checks anywhere.
  SSX3_FX_LOG prints the world painter's snow, fluff and size with the frame's boxes and sprites.
- **Where it snows.** ARA1 Snow Jam race: snow 0.3 / fluff 0.2 / size 4 at race time about 2:20-3:40 (6 boxes, about
  500 sprites a frame), then 0.1 / 0 / 3. Elsewhere on that run it is 0.
