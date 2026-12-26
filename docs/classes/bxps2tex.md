# cTextureMan and cVRAMHeap: where the names and the layout come from

**Tags.** *[O]* SSX On Tour's debug data; *[P]* the July 2003 preview; *[R]* retail's allocations and
constructors; *[U]* how retail code uses a field.

## `sGsTex0Reg`

sGsTex0Reg / sGsTex1Reg: the GS TEX0 / TEX1 register layouts (64-bit; field names from the GS register manual, the
struct names ours). tTexInfo keeps its TEX0 / TEX1 words in unions with them: *[U]* cTextureMan::setTextureFunction
sets TEX0's TFX, cTextureMan::setTextureFilter TEX1's MMIN / MMAG / L / K, cTextureMan::LockFrameToTexture and
ShadowClearLockTexture read TEX0's TW / TH / PSM.

## `tTexInfo`

One texture's record (0x58 *[R]*: cMemMan_alloc(0x58, "NBTexInfo") in cTextureMan::NewNonBindTexID, "BTexInfo" in
cTextureMan::NewBindTexID). Type name: On Tour's tTexInfo (the record tLinkTexInfo points to; a different 0x14 PSP
layout there) - the retail type name is not attested (the preview's asserts call a record variable "Tex").
Filled by cTextureMan::AddTexture (create), cTextureMan::ensureContextTextures (VRAM allocation on bind); 64-bit fields are GS register values.

## `tTexInfo`

     *[R]* cTextureMan::AddTexture stores it in all four)

## `cLinkTexInfo`

An id slot (4 bytes *[P]* "sizeof(cLinkTexInfo)==4"; On Tour tLinkTexInfo, an anonymous union): a used id holds its
record, a free non-bound id holds the next free slot.

## `cTextureMan`

No texture (names ours): *[U]* mBoundTex / mCLUTTex are reset to kNoTexID, cTextureMan::setTextureFunction ignores it as an id and
cTextureMan::AddTexture returns it for a format it cannot store.

## `cTextureMan`

*[U]* tex_rearrange4BitTexture / tex_rearrange8BitTexture accept a texture whose sides are one of the kNumTexSides powers of two
1024 >> 0 .. 1024 >> 10 (name ours).

## Member by member

### `tTexInfo`

| Offset | Member | Evidence |
|---|---|---|
| 0x00 | `mMemAlloc` | *[P]* "Tex.mMemAlloc==bCopyMem"; *[U]* cTextureMan::AddTexture stores its ownsData argument; cTextureMan::RemoveTexture frees mpTexels / mCLUTData only when set |
| 0x04 | `mName` | (our name) *[U]* cTextureMan::AddTexture strncpy(mName, name, 8) |
| 0x0C | `mFormat` | (our name) texel format, eGMTexelFormat (render/graphicsman.h); *[U]* cTextureMan::AddTexture stores it; cTextureMan::unlockTexture / cTextureMan::dropVramCopy / cTextureMan::RemoveTexture / cTextureMan::ensureContextTextures pick the second heap for 9; cTextureMan::rearrangeMipLevels stores 10 |
| 0x10 | `mSize` | *[P]* "Size <= Tex.mSize"; *[U]* cTextureMan::AddTexture sums the data size of all levels; cTextureMan::SetNewTextureData copies that many bytes; cTextureMan::rearrangeMipLevels sizes its temp buffer by it |
| 0x14 | `mVRAMSize` | (our name) *[U]* cTextureMan::AddTexture (page-rounded VRAM bytes); cTextureMan::ensureContextTextures allocates it; cTextureMan::AddTexture compares it with the second heap's free size (+0x6344) |
| 0x18 | `mBPP` | (our name; the preview's Tex.BPP()) *[U]* cTextureMan::AddTexture stores the GS format's bits per pixel; cTextureMan::buildPixelUpload / cTextureMan::rearrangeMipLevels / cTextureMan::SetNewTextureData read it |
| 0x1C | `mpTexels` | (our name) *[U]* pixel data (all levels): cTextureMan::AddTexture copies or keeps it, cTextureMan::SetNewTextureData overwrites it, cTextureMan::buildPixelUpload DMA-refs it, cTextureMan::RemoveTexture frees it |
| 0x20 | `mCLUTData` | *[P]* "Tex.mCLUTData"; *[U]* cTextureMan::AddTexture, cTextureMan::SetNewTextureData, cTextureMan::buildClutUpload (DMA ref), cTextureMan::RemoveTexture frees it |
| 0x24 | `mNumMips` | (our name) *[U]* extra mip levels: cTextureMan::AddTexture stores it; cTextureMan::buildPixelUpload / cTextureMan::selectContextTexture / cTextureMan::rearrangeMipLevels loop 0..mNumMips |
| 0x28 | `mTexAddr` | *[P]* "Tex.mTexAddr != -1", "!(Tex.mTexAddr & 0x1f)"; *[U]* -1 = not in VRAM (cTextureMan::AddTexture sets -1; cTextureMan::unlockTexture / cTextureMan::dropVramCopy / cTextureMan::ensureContextTextures test it; cTextureMan::ensureContextTextures stores the block address; cTextureMan::LockFrameToTexture builds FRAME_1 from it) |
| 0x2C | `mCLUTAddr` | (our name) *[U]* CLUT VRAM address: cTextureMan::AddTexture -1; cTextureMan::ensureContextTextures stores; cTextureMan::buildClutUpload uploads to it; cTextureMan::selectContextTexture writes it into TEX0.CBP |
| 0x30 | `mTexBlock` | *[P]* "Tex.mTexBlock >= 0"; *[U]* the texture's block index in its heap's block table (cTextureMan::unlockTexture / cTextureMan::RemoveTexture / cTextureMan::ensureContextTextures) |
| 0x34 | `mCLUTBlock` | *[P]* "Tex.mCLUTBlock >= 0"; *[U]* the CLUT's block index (cTextureMan::RemoveTexture / cTextureMan::ensureContextTextures) |
| 0x38 | `mTEX0` | (our name; GS TEX0, 64-bit) *[P]* Tex.Width() / Tex.Height() decode its TW / TH; *[U]* cTextureMan::AddTexture builds it, cTextureMan::selectContextTexture writes it (reg 0x06 / 0x07), cTextureMan::rearrangeMipLevels decodes it |
| 0x40 | `mTEX1` | (our name; GS TEX1) *[U]* cTextureMan::AddTexture, cTextureMan::selectContextTexture (reg 0x14 / 0x15) |
| 0x48 | `mMIPTBP1` | (our name; GS MIPTBP1 level widths) *[U]* cTextureMan::AddTexture, cTextureMan::selectContextTexture (0x34 / 0x35) |
| 0x50 | `mMIPTBP2` | (our name; GS MIPTBP2) *[U]* cTextureMan::AddTexture, cTextureMan::selectContextTexture (0x36 / 0x37, 4+ levels) |

### `cTextureMan`

| Offset | Member | Evidence |
|---|---|---|
| 0x0000 | `m_iNumBindTextures` | *[O]*; *[P]* "m_iNumBindTextures==0"; *[R]* cTextureMan::InitTexInfo 0; *[U]* cTextureMan::NewBindTexID ++, cTextureMan::DeleteBindTexID -- |
| 0x0004 | `m_iNumNonBindTextures` | *[O]*; *[R]* cTextureMan::InitTexInfo 0; *[U]* cTextureMan::NewNonBindTexID ++, cTextureMan::DeleteNonBindTexID -- |
| 0x0008 | `m_pTexInfo` | *[O]**[P]* (kMaxTextures 2000; ids < 1500 = kMaxVirtualBindTextures are bound); *[R]* cTextureMan::InitTexInfo MEM_fill()s 8000 bytes; *[U]* every method indexes it by texture id (self + 8 + id * 4) |
| 0x1F48 | `m_pNonBindFreeTexInfo` | *[O]**[P]*; *[R]* cTextureMan::InitTexInfo: &m_pTexInfo[1500]; *[U]* cTextureMan::NewNonBindTexID pops, DeleteNonBindTexID pushes |
| 0x1F4C | `mBoundTex` | (our name; *[X]* boundTex) texture id selected in GS context 1 / 2; *[R]* cTextureMan::init -1; *[U]* cTextureMan::selectContextTexture compares / stores; cTextureMan::ensureContextTextures, cTextureMan::purgeAll, cTextureMan::freeAllHeapBlocks, cTextureMan::RemoveTexture, cTextureMan::dropVramCopy, cTextureMan::resetBoundTextures reset both to -1 |
| 0x1F54 | `mCLUTTex` | (our name) texture whose CLUT is loaded in the GS; *[R]* cTextureMan::init -1; *[U]* cTextureMan::selectContextTexture stores / compares; reset -1 by the same functions |
| 0x1F58 | `TexMemType` | *[O]* (On Tour: the member before m_iNumBindTextures; placed by *[U]*); *[R]* cTextureMan::init 0; *[U]* cTextureMan::SetTextureMemType stores the memory type cPS2GraphicsMan::InitTextures passes; cTextureMan::AddTexture / cTextureMan::rearrangeMipLevels allocate texture copies with it |
