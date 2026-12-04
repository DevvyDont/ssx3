// Host platform layer: plat/gfx, PCSX2-format texture packs (notes/port/SETTINGS.md, TEXTURES.md "Texture packs").
// Never compiled by the PS2 build.
//
// PCSX2 names each texture it dumps or replaces after a hash of what the GS reads for it. This file computes the same
// name for a texture the game uploads (GfxTexPackName), from the game's own data through texdecode.cpp's model of GS
// local memory, and finds the pack's replacement for it (GfxTexPackFind / GfxTexPackLoad). The scheme was learned by
// reading PCSX2's source (GPL-3; GS/Renderers/HW/GSTextureCache.cpp HashCacheKey::Create / HashTextureLevel and
// GSTextureReplacements.cpp TextureName) and is written anew here:
//   - the name is "<texture hash>-<CLUT hash>-<bits>" (paletted formats) or "<texture hash>-<bits>", the hashes in
//     lower-case hex without leading zeros, the bits as 8 hex digits: TEX0 PSM (6 bits), TW (4), TH (4), a bit once
//     TCC (cleared when a name is read), then for formats with alpha expansion and no palette (PSMCT24 / PSMCT16)
//     TEXA TA0 (8), AEM (1), TA1 (8);
//   - the hashes are XXH3-64 (xxh3.h); the CLUT hash covers the palette as 32-bit RGBA in index order (16 or 256);
//   - the texture hash covers the TW x TH texture as the GS holds it. When the format fills all 32 bits of its pixels
//     (PSMCT32, PSMT8, PSMT4) and the texture is at least one GS block in both directions, that is the raw 256 bytes
//     of each block in GS memory, blocks in raster order; otherwise the texels expanded: paletted ones to one index
//     byte each, others to 32-bit RGBA with TEXA, row by row.
// The game's uploads (TEXTURES.md §4) put a texture in GS memory as: PSMCT32 row-major; INDEX4 as PSMT4; INDEX8S /
// INDEX4S as a PSMCT32 image of GS memory; INDEX8 as PSMT8H (an expanded format); PSMCT16 row-major.
#ifndef HOST_GFX_TEXPACK_H
#define HOST_GFX_TEXPACK_H

#include "texdecode.h"

/** A texture's PCSX2 name. */
struct sGfxTexName {
    unsigned long long mTex;    ///< the texture hash
    unsigned long long mClut;   ///< the CLUT hash (paletted formats), else 0
    unsigned int mBits;         ///< PSM, TW, TH, TEXA
    int mPaletted;              ///< the name has a CLUT part
};

/**
 * PCSX2's name for @p src, hashing @p levels levels (1: the base only, as PCSX2 without full mipmapping).
 * @return 1, or 0 when the texture cannot be named (an unsupported format, or a layout texdecode rejects)
 */
int GfxTexPackName(const sGfxTexSource* src, int levels, sGfxTexName* out);

/** @p name as PCSX2 writes it, without the extension, into @p buf (at least 64 bytes). */
void GfxTexPackFormat(const sGfxTexName& name, char* buf, int size);

/**
 * The pack (read once: the settings texture_pack / texture_pack_dir; replacements\ indexed, and with
 * texture_pack_preload the files read once on a background thread so later reads hit the OS cache). Round O2:
 * texture_pack is followed live: the textures loaded after a change (the next race or menu load) take it; a pack
 * first turned on during the run is indexed then.
 * @return 1 when a pack with at least one replacement is in use
 */
int GfxTexPackEnabled();

/** @return 1 when the pack has a replacement for @p name */
int GfxTexPackFind(const sGfxTexName& name);

/**
 * Reads the replacement for @p name. @p data receives the file (malloc'd: free() it) and @p size its length,
 * @p dds 1 for a DDS file (0: PNG). @return 1, or 0 when there is none or it cannot be read
 */
int GfxTexPackLoad(const sGfxTexName& name, unsigned char** data, unsigned int* size, int* dds);

#endif /* HOST_GFX_TEXPACK_H */
