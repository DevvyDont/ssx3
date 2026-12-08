<!-- Published copy of the working note port/TEXTURES.md (privacy-scrubbed and regenerated): do not edit it here. -->

# Textures: storage, upload, and conversion for the PC renderer (round tex)

*2026-12-03. Recon plus a reference converter; nothing in the fork changed. [F] = checked against the code (fork
source, retail asm) or the user's disc data; [G] = inferred. The texture data and every PNG derived from it are game
data: they stay in scratch and never go into git. This file describes the formats in prose.*

The converter is `tools/port/tex_convert.py` (section 8). P4 (2D) needs sections 1-4 and 8; P7 (3D) also needs the
world images (section 1) and GetTexel (section 6).

## 1. Where the textures are

| Source | Container | Shape types seen [F] | Loader [F] |
|---|---|---|---|
| `DATA/UI/<pkg>_1.SSH` (FE, SU, FL, GL, OV) | SHPS | PAL8, linear | `cUITextureBank::setData` (`FILE_loadpack`, one texture per shape, "UITPage", copy, dynamic) |
| `DATA/TEXTURES/PARTICLE.SSH`, `EFFECTS.SSH` | SHPS | PAL8 linear + RGB32; one PAL8 with 1 mip | particles; `gFXShape` table (seg_1DCD10) |
| `DATA/TEXTURES/CRWD.SSH` | SHPS | PAL4, linear | `cCrowdRender2D` |
| `DATA/TEXTURES/BACKS.SSH` | SHPS | PAL8, **packed** (type 0x82) | `cBackgroundMan::loadImages` (`SHAPE_unpack`) |
| `DATA/TEXTURES/FE_1.SSH`, `DOT.SSH`, `FONTS/MENU.SSH` | SHPS | RGB32 | FE controller art, debug |
| `DATA/FONTS/{FLOAD,GLOAD,SPLASH}.SSH` | SHPS | PAL8 512x512 | load screens |
| `DATA/FONTS/*.SFN` | FNTS | PAL4 glyph sheet | `cFont` (section 7) |
| `DATA/CHAR/<rider>TXP.BIG`, `OTHERTXP.BIG`, `RWRDPS2.BIG` | BIGF; each member a **whole-file RefPack-packed** SHPS | PAL8**S** (swizzled), no mips, 32x32 .. 512x512 incl. 512x256 / 256x512 | character / board / reward textures |
| `DATA/UI/{COURSPIC,CHARPIC,MAPGFX}.BIG` | BIGF of plain SHPS | PAL8 | FE pictures and maps |
| `DATA/WORLDS/BAM.BIG` member `bam.ssb` | `CBXS` chunks (each RefPack), groups closed by `CEND` on 32 KB boundaries | bare SHAPE records: PAL8S and PAL4S, 1-3 mips, pixels referenced at +0x80 | `cPS2ChunkResolve::resolve`: `kBxStreamData_Image` ("strm_tex", bind id RID >> 8) and `kBxStreamData_LightPage` ("strm_lpg", bind id + m_iNumImages) |
| movie frames | one 32-bit SHAPE per decoded frame | - | `SSX_VD_PS2_SINGLE_BUFFERD` (section 7) |

- **Boot to the title [F]** (BOOT.md's run, `SSX3_TRACE_CD` log): FONTS/FEFONT.SFN, FONTS/HUDFONT.SFN, UI/SU_1.SSH,
  TEXTURES/PARTICLE.SSH, UI/FE_1.SSH (plus the archives it mounts without reading textures). The FE menus draw from
  the same UI/FE_1.SSH pages.
- **Counts on the disc [F]** (the converter's sweep): the 23 loose files hold 200 shapes (159 PAL8, 20 PAL4, 18 RGB32,
  2 packed PAL8). The 12 TXP / reward archives hold 10,385 shapes, all PAL8S. There were no RGB15, RGB24, RGB16 or DXT
  shapes anywhere. The first 6 of bam.ssb's 159 groups gave 11 image records (a heuristic scan; see section 8).

## 2. The shape container (EA "SHPS")

- **File header [F]** (include/ealib/shape.h `SHAPEFILE`): the tag `SHPS`, file length, entry count, and a creator
  tag (`G264` .. `G357` on this disc). Then `count` entries of (4-character id, offset of the shape from file start).
  A padding string follows the table.
- **Shape header, 16 bytes [F]** (`SHAPE`): low byte type, upper 24 bits `next` (offset of the next block, 0 = none),
  width, height, centerx, centery, then a flags word:
  - bit 12 *referenced*: the pixels are at the offset held in the word after the header, not right after it;
  - bit 13 *swizzled* (section 4);
  - bits 28-31 the number of extra mip levels.
- **Blocks after the image [F]**, chained by `next`:
  - `0x21`: the 32-bit palette. Width = entries used, height 1. Every 8-bit palette has flag 0x2000; the 4-bit ones
    have flags 0.
  - `0x70`: the long name (the artist's layer name).
  - `0x69`: a "metal bin" block, meaning unknown; the game never reads it.
  - `0x7C`: TEXTURES/FE_1.SSH only; `SHAPE_size` sizes it, meaning unknown.
  - `0x20` (16-bit palette) is defined by `SHAPE_cluttype` but never seen.
- **The palette block is stored in GS CLUT order, not index order [F].** Its byte length covers the physical CLUT
  positions the used entries occupy. Example: a 147-entry palette spans logical indices 0..146. With bits 3 and 4
  swapped (section 3), the highest physical position is 151, so the block holds 152 entries (624 bytes with its
  header), not 147. The game DMAs 256 entries (0x400 bytes) from the palette start whatever the block holds.
- **Packing [F].**
  - A shape whose type has bit 7 set (`0x82`) keeps its 16-byte header and RefPack-compresses the rest.
    `SHAPE_unpack` expands it before `AddTexture`.
  - Whole files can be RefPack-packed too (the TXP members, loaded with `FILE_loadpack`). The RefPack header is
    `0x10` / `0x90` `0xFB`.
- **Mip levels [F]** follow level 0 in order. Each level takes `max(w * h * bpp / 8, 256)` bytes
  (`cTextureMan_AddTexture`'s size sum and `cTextureMan_buildPixelUpload`'s DMA source step).
- **centerx is a LOD parameter for mipmapped shapes [F]** (`cPS2GraphicsMan::AddTexture`). When the shape has mips
  and centerx != 0, the game sets:
  - TEX1 MMIN 5 (linear-mipmap-linear) and MMAG 1 (linear);
  - K = -16 * log2(240 / (centerx / 16384)), clamped to -2047..-135.

### Type to GS format [F] (`cPS2GraphicsMan::AddTexture` -> `cTextureMan::AddTexture`)

| Shape type | eGMTexelFormat | GS PSM | CLUT |
|---|---|---|---|
| 1 PAL4 | 11 INDEX4, or 12 INDEX4S when flag 0x2000 | PSMT4 | 16 entries, 32-bit |
| 2 PAL8 | 9 INDEX8, or 10 INDEX8S when flag 0x2000 | PSMT8. Format 9 is then retagged PSMT8H (27). | 256 entries, 32-bit |
| 3 RGB15 | 2 ARGB1555 | PSMCT16 | - |
| 5 RGB32 | 0 ARGB8888 | PSMCT32 | - |
| 4 RGB24, 6 RGB16, others | falls to 0 | PSMCT32 (the data would be misread) | - |
| 0x60-0x62 DXT1/3/5 | only after `SHAPE_unpack`, which decodes them to RGB32 | - | - |

`cTextureMan::AddTexture` also maps GM_TEXEL_RGB888 to PSMCT24. No shape loader produces it.

## 3. GS state that defines a texel's colour

- **TEX0 [F]** (`cTextureMan::AddTexture`):
  - TBW = (w + 63) >> 6, TW / TH = log2 of the sides, TCC = 1 (RGBA), TFX = 0 (MODULATE);
  - CPSM PSMCT32 for CLUT format 1 (the only one any loader passes), CSM = 0 (CSM1), CSA 0, CLD 1 for paletted
    formats.
  - `setTextureFunction` changes TFX per texture. `DrawCharModel` sets 3, HIGHLIGHT2, on every chunk texture
    (`render/particle.cpp:5154`).
  - [G, GS manual] With TCC 1, HIGHLIGHT2 computes RGB = texel * vertex + vertex alpha, and alpha = texel alpha. The
    vertex alpha acts as an additive highlight.
- **TEXA [F]**: TA0 = TA1 = 0x80, AEM 0, written in the per-frame GS setup (`flipDisplayBuffers`) and in
  `TakeScreenGrab`. So 16- and 24-bit texels are always fully opaque (alpha 0x80), whatever their A bit.
- **Alpha scale [F].**
  - 0x80 means 1.0. Example: the font CLUT ramps alpha as (i << 7) / 15.
  - Values above 0x80 occur: 0x88-0x98 are common maxima in FE / effect palettes, and 4 palettes reach 0xFF. They
    act as blend factors above 1 [G].
  - Every character / board texture checked has alpha exactly **0x02** on all texels (ELISE: head, suit). Under
    HIGHLIGHT2 that becomes the drawn alpha. It is probably a destination-alpha marker for a later full-screen pass,
    or irrelevant with blending off [G].
- **Colour scale [G, GS manual].** MODULATE computes texel * vertex >> 7, so texel RGB is plain 0..255 and a vertex
  colour of 0x80 means 1.0. A D3D11 shader multiplies by 2 (or uses vertex colour / 128).
  - The font palette is grey 0x80 for that reason: the glyph colour is the vertex colour.
- **CLUT layout [F].**
  - `buildClutUpload` sends a 256-entry CLUT as a 16 x 16 PSMCT32 image and a 16-entry one as 8 x 2.
  - With CSM1 the GS reads index i of a 256-entry CLUT from position i with **bits 3 and 4 swapped** (entries
    8-15 <-> 16-23 in each group of 32). The 16-entry CLUT is linear.
  - The retail `GetTexel` asm applies the same swap on the CPU (`andi 0x7 / 0x8 / 0x10 / 0xE0` on the index byte).
  - Visual check: without the swap the SSX 3 logo is noise; with it, it is clean.
- **Filtering [F].**
  - No mips: TEX1 LCM 1, MMIN 1, MMAG 1 (bilinear), K 0.
  - With mips: LCM 0, MXL = mips, MMIN 5, L 0, K = -185 raw, or the centerx K above.

## 4. Swizzled data (flag 0x2000: INDEX8S / INDEX4S)

- **What the bytes are [F]** (`cTextureMan_buildPixelUpload`). A swizzled shape's pixel data is a PSMCT32 image
  that the GS turns into the PSMT8 / PSMT4 texture when it is read back with the texture's own TBW. The upload sends
  it with BITBLTBUF PSM 0, DBW = (upload width + 63) >> 6:
  - INDEX8S: w/2 x h/2;
  - INDEX4S: w/2 x h/4 if square, else w/4 x h/2.
  - Each mip level halves the upload size again.
  - So the stored bytes are GS local-memory contents, not a row-major image. To recover texel (x, y): find where
    PSMT8 / PSMT4 addressing puts (x, y) in GS memory, then which PSMCT32 source word the upload wrote there.
- **Linear formats [F].** Everything else is row-major:
  - INDEX4 goes up as PSMT4;
  - INDEX8 goes up as PSMT8H (section 5);
  - 16- and 32-bit go up as themselves.
- **Run-time swizzling [F].** `cTextureMan_rearrangeMipLevels` -> `tex_rearrange8BitTexture` (128 x 64 tiles,
  `tex_reorder8BitBlock` with the data tables `tex_8BitBlockOrderTable` / `tex_8BitSlotTable` / `tex_reorder8BitTable`)
  converts an INDEX8 texture to INDEX8S at load. It runs when:
  - the texture owns its data,
  - it is dynamic,
  - and the PSMT8H heap is too small.
  - The 4-bit twin `tex_rearrange4BitTexture` has no caller.
- **Who uses it [F].**
  - Every TXP / reward texture is PAL8S.
  - The world images seen are PAL8S and PAL4S (square, mipmapped).
  - UI, FE, fonts, particles, effects and crowd sheets are linear.
- **Verification [F].**
  - The converter's GS model reproduces the retail `GetTexel` address arithmetic for INDEX8S at 32-512 (square and
    2:1) and INDEX4S at 32-512 (square) (`--selftest`; planted table errors fail it).
  - Visual checks: character textures (face, suit, a "Coming soon" placeholder with legible text), and world
    textures (windows, signage; 3 mip levels).
- **Edge cases [G].**
  - PSMT8 / PSMT4 page addressing uses TBW >> 1 pages per row. A 64-wide texture taller than one page (64 rows for
    PSMT8) would alias; the converter detects it, and none occur.
  - `GetTexel`'s INDEX4S arithmetic assumes the square arrangement. A non-square INDEX4S texture would be uploaded
    w/4 x h/2 but read back by GetTexel as if square. None seen.

## 5. VRAM placement (what the native renderer drops)

- **Ids [F]** (`include/render/bxps2tex.h`):
  - `cTextureMan` has 2,000 texture ids, one `tTexInfo` (0x58 bytes) each.
  - Ids 0-1499 are bind ids that the caller picks. The world stream uses RID >> 8; light pages are offset by the
    image count.
  - Ids 1500-1999 come from a free list.
  - `tTexInfo` keeps the CPU copy (`mpTexels`, `mCLUTData`), the format, the mip count and the prebuilt TEX0 / TEX1 /
    MIPTBP1 / MIPTBP2 words.
- **Two block heaps [F]** (`vramHeap_*`, 292 nodes, 17 size classes, eviction by "evict level" = draw index):
  - **Main heap**, over all 4 MB.
    - `SetDisplayMode` first takes the draw, display and Z buffers out of it as locked pages.
    - Textures are placed on demand at bind (`ensureContextTextures`, from `cPS2DeferManager_buildDmaChains`),
      protecting the other context's texture.
    - Each level takes its page-rounded size: `max(w, page w) * max(h, page h) * bpp / 8`, rounded to 256 bytes.
    - CLUTs take 0x100 / 0x400-byte blocks.
    - Locked textures stay; dynamic ones can be evicted and re-uploaded.
  - **Temp heap** for INDEX8 (PSMT8H: 8-bit indices in the top byte of 32-bit pixels). It is placed over the free
    alpha byte of a 24-bit draw or display buffer, or over the Z buffer (`initTempHeap`'s three cases in
    `SetDisplayMode`). Its block addresses are scaled by 4 [G for the units].
- **Mip TBPs [F].** `selectContextTexture` computes the mip levels' TBPs from the level sizes. When only the CLUT
  changes it switches with TEX2.
- **For the port [G].** None of this survives. A texture id maps to a D3D11 texture plus a CPU copy where section 6
  needs one. "Dynamic vs locked" becomes "upload once". `SetNewTextureData` becomes a re-convert and `UpdateSubresource`.

## 6. GetTexel (CPU reads of texels)

- **What it reads [F]** (draft `tools/.harness/results_host/cPS2GraphicsMan_GetTexel.cpp`; the CLUT swap and the
  format tests checked in the retail asm):
  - `mpTexels` for ARGB8888, INDEX8S and INDEX4S only; other formats read no texel;
  - a 2 x 2 bilinear footprint;
  - the result as A, R, G, B = byte / 255, so a PS2 alpha of 0x80 reads as about 0.5.
- **Caller [F]:** the lens-FX patch sampler (`visualfx/lensfx.cpp`, slot 58). It samples a world patch's base
  layer and its lightmap layer under the rider. It derives the render-state colours from them, using
  `2 * lightmap.A` as a scale. `cRenderStateMan_update` and the avalanche use the result.
- **Port [G].**
  - Keep a CPU-side copy of the world base and light-page textures (decoded RGBA8 with the raw PS2 alpha, or the
    original indices + CLUT).
  - Reproduce GetTexel's /255 scaling, or the rider tint changes.

## 7. Textures and render targets made at run time [F]

- **Locked frame textures** (`cTextureMan::AddLockedFrameTexture`): "LockTex", no pixels, lock type WINDOW
  (allocated at once, 0x2000 bytes extra, 32-block aligned). `LockFrameToTexture` points FRAME / SCISSOR / XYOFFSET at
  it.
  - **Player shadow**: one per rider, format 2 (PSMCT16), `mShadowTexWidth x mShadowTexHeight`.
    `cRider` renders into it, then `ShadowClearLockTexture(0)` fills it with a one-pixel scissor border.
  - **Screen grab**: `CreateScreenGrabTexture(256, 256)`, format 0, for the board wake FX. `TakeScreenGrab` draws the
    display buffer into it as a sprite.
- **Full-screen passes on the GS buffers themselves** (no texture id):
  - light glow: downsample the view into the Z-buffer area, cut off, blur, composite at three levels
    (`queueLightGlowPass`);
  - depth fog: a 256-entry table uploaded as a 16 x 16 image (`writeImageUpload16x16`); the Z buffer is copied into
    the frame through it as a CLUT lookup (`writeZToFrameCopy`); the details are not checked;
  - screen tint;
  - the display copy in `flipDisplayBuffers` (32-pixel sprite strips coloured by the brightness).
  - For the port these become render targets and shaders: depth from the depth buffer, bloom from a downsampled
    colour target [G].
- **Fonts:**
  - `cFont::downloadTexture` copies the FNTS glyph sheet (PAL4) into a buffer padded to the next power-of-two height;
  - it gives it a CLUT of grey 0x80 with alpha (i << 7) / 15;
  - it ignores the file's own palette.
- **Movies:** the video driver cuts each decoded 32-bit frame into power-of-two tiles (format 0) and re-uploads
  them every frame (`SetNewTextureData1`). The host's null movie layer would upload one texture instead.
- **FE swaps:** `cFERiderManager` and `cFEStateCharEquipDetail` replace an existing texture's pixels with another
  shape (`SetNewTextureData`).

## 8. Converting for D3D11, and the reference converter

**Load-time conversion**, per shape:

1. Unpack: whole-file RefPack, then a type 0x8x shape's RefPack body.
2. Map the type to the format as in the table in section 2.
3. For flag 0x2000, recover texels through the GS model: write the PSMCT32 upload image, read PSMT8 / PSMT4.
4. Expand the CLUT with the CSM1 swap (8-bit only).
5. Expand 16-bit texels with alpha 0x80.
6. Keep the mip chain the file stores (level sizes as above), or let D3D generate one when the file has none.

Open renderer decisions [G]:

- **Alpha.** Store the raw PS2 byte and scale by 255/128 in the shader (keeps alpha > 0x80 as more than 1, and alpha
  test references unchanged). Or store min(255, a * 255 / 128) in an RGBA8 UNORM texture (loses alpha > 0x80).
- **MODULATE.** A factor of 2 on texel x vertex.
- **LOD.** Translate TEX1 L / K into a sampler LOD bias, or ignore it.
- **CPU copies** for GetTexel (section 6).

**`tools/port/tex_convert.py`** (contains no game data):

- **Inputs:** a file, `--iso ISO PATH` (a minimal ISO 9660 reader), `ARCHIVE.BIG:pattern`, or `FILE@offset` for a
  bare SHAPE record.
- **Output:** PNGs (RGBA8; `--raw-alpha` keeps the PS2 byte; `--mips` writes the stored levels) into a scratch
  directory.
- **Self-test:** `--selftest` checks the GS tables against the retail GetTexel arithmetic.
- **Verified visually (Read tool) [F]:**
  - UI/FE_1.SSH: the SSX 3 logo, mountains, widget art; colours, alpha edges and orientation right;
  - TEXTURES/FE_1 (RGB32 controller art);
  - the FEFONT glyph sheet;
  - BACKS.SSH (packed: the colour-bar chart);
  - CRWD (PAL4 linear);
  - ELISETXP (PAL8S, 64 / 128 / 256);
  - world images from bam.ssb (PAL8S with 3 mips, PAL4S).
- **Sweep:** 9,518 TXP / reward shapes plus all loose files decode with no warnings.
- **Not handled yet:**
  - DXT1/3/5 (0x60-0x62), RGB24 / RGB16 (types 4 / 6): none on the disc, and types 4 / 6 would also be misread by
    the game;
  - 16-bit palettes (0x20): none seen;
  - non-square INDEX4S: the converter follows the upload rule, but no sample exists to check it;
  - **locating** the image records in bam.ssb: the tool takes an offset, and the scan used here is a heuristic (an
    image header followed by a 0x21 palette). It misses RGB32 light pages. A proper walk needs the stream chunk
    format (`cStreamMan` / `addBxStreamDataTest`: P7 recon);
  - FNTS glyph metrics (only the sheet is converted).

## Texture packs (round S8, 2026-12-03)

The port loads PCSX2-format texture packs (settings `texture_pack*`, SETTINGS.md). host/gfx/texpack.cpp names each
uploaded texture the way PCSX2 does, and host/gfx/xxh3.c is a scalar XXH3-64. The scheme was learned by reading
PCSX2's source (GPL-3: GSTextureCache.cpp `HashCacheKey::Create` / `HashTextureLevel`, GSTextureReplacements.cpp
`TextureName` / `ParseReplacementName`, GSLocalMemory.cpp's psm table, commit b0e6ed6 read in scratch). It is
re-implemented here, not copied. texpack.h's header comment has the rules.

- **Names.** A paletted texture is `<tex>-<clut>-<bits>`, others `<tex>-<bits>`. The hashes are XXH3-64 in `%llx`
  (no zero padding). The bits are PSM | TW << 6 | TH << 10, plus bit 14 for TCC (PCSX2 clears it when it parses a
  name, so the pack's 0x5dd4 is our 0x1dd4), plus TEXA for CT16 / CT24.
- **What gets hashed.**
  - Formats whose pixels fill 32 bits (PSMCT32, PSMT8, PSMT4), when the texture covers at least one GS block: the
    raw 256-byte GS blocks.
  - Everything else: the expanded rows. Our INDEX8 upload is PSMT8H, so it takes the expanded path.
  - The CLUT is hashed as 16 or 256 u32 entries in index order.
  - The all-levels name (PCSX2's full mipmapping) is tried after the base name.
- **The user's pack** (`Documents\PCSX2\textures\SLUS-20772`): 1,640 DDS (DX10, BC7, full mip chains, 385.6 MB) and
  1,107 PNG dumps. Everything is read in place and nothing is copied. PNG replacements are not loaded (the pack has
  none).
- **Match rate** (Snow Jam race, real FE, to game frame 18,000): 355 unique textures. 182 (51%) are in dumps/,
  261 (74%) in replacements/, 267 (75%) in either. 324 of 429 uploads came from the pack.
  - Unmatched INDEX8S / INDEX4S / INDEX8 textures whose index data matches (35 of them): the pack holds 1 to 29
    CLUT variants of the same index data (median 5). The palettes change at run time, so our CLUT is a variant the
    user never dumped. This is not a hashing fault.
  - The other 53: `strm_lp` CT32 textures, runtime env / spec / noise maps, and some rider-shape and UI-page
    textures. Nothing in the pack has their data.
- **How replacements load.**
  - A replacement becomes its own D3D11 texture (BC7 kept compressed, with every mip in the file), sampled with
    normalised UVs. That works because a replacement covers the same TW x TH area at a higher scale.
  - LOD is always the hardware's, offset by log2(replacement width / GS width).
  - Replacements are read lazily (on first upload). With `texture_pack_preload`, a background thread first reads
    every file once (367.7 MB in 6.95 s on the test machine) so first uses hit the OS cache. The process keeps
    nothing beyond the GPU textures: 106.9 MB of DDS for a race.
