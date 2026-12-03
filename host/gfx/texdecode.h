// Host platform layer: plat/gfx, the texture decoder (notes/port/TEXTURES.md; the C++ port of the decode in
// tools/port/tex_convert.py, checked against it pixel for pixel). Never compiled by the PS2 build.
//
// Turns a texture as the game hands it to the renderer (texels, CLUT, size, eGMTexelFormat) into RGBA8: bytes R, G, B,
// A per texel, row-major, with the **raw PS2 alpha** (0x80 = 1.0; values above 0x80 are kept, the GS uses them as blend
// factors above 1). No game headers: the same file builds into the standalone decoder test and the Windows build.
#ifndef HOST_GFX_TEXDECODE_H
#define HOST_GFX_TEXDECODE_H

/** The texel formats the decoder takes: the game's eGMTexelFormat values (include/render/graphicsman.h). */
enum eGfxTexelFormat {
    kGfxTexARGB8888 = 0,    ///< PSMCT32: bytes R, G, B, A
    kGfxTexARGB1555 = 2,    ///< PSMCT16: 5:5:5 RGB, alpha from TEXA (0x80 whatever the A bit)
    kGfxTexRGB888 = 8,      ///< PSMCT24: bytes R, G, B; alpha TEXA.TA0 (0x80)
    kGfxTexIndex8 = 9,      ///< linear 8-bit indices (uploaded as PSMT8H)
    kGfxTexIndex8S = 10,    ///< swizzled 8-bit: a PSMCT32 image the GS reads back as PSMT8
    kGfxTexIndex4 = 11,     ///< linear 4-bit indices, low nibble first (PSMT4)
    kGfxTexIndex4S = 12     ///< swizzled 4-bit: a PSMCT32 image the GS reads back as PSMT4
};

/** A texture as cPS2GraphicsMan::AddTexture reads a SHAPE record (GfxShapeTexture), or as AddTexture1 receives it. */
struct sGfxTexSource {
    const unsigned char* mTexels;   ///< level 0 first; mip levels follow (each max(w * h * bpp / 8, 256) bytes)
    const unsigned char* mClut;     ///< 32-bit palette (16 entries linear; 256 entries in GS CSM1 order), else 0
    int mWidth;                     ///< texels
    int mHeight;
    int mFormat;                    ///< eGfxTexelFormat
    int mMipmaps;                   ///< extra levels stored after level 0
};

/** The next power of two >= @p n (the GS texture size, TEX0.TW / TH). */
int GfxPowerOfTwo(int n);

/**
 * Reads a SHAPE record (include/ealib/shape.h; TEXTURES.md section 2) as cPS2GraphicsMan::AddTexture does: type 1 PAL4
 * / 2 PAL8 (flag 0x2000: the swizzled formats) with the palette in the next block, 3 RGB15, anything else 32-bit.
 * Packed shapes (type bit 7) must be unpacked first (SHAPE_unpack), as the game does.
 * @return 0 when @p shape is null
 */
int GfxShapeTexture(const void* shape, sGfxTexSource* out);

/**
 * Decodes mip level @p level of @p src into @p out (RGBA8, @p outStride bytes per row; the level's width x height
 * texels; nothing else is written). Swizzled formats go through a model of GS local memory, as tex_convert.py does.
 * @return 1, or 0 for an unsupported format or an aliasing swizzled layout (then @p out is untouched)
 */
int GfxDecodeTexels(const sGfxTexSource* src, int level, unsigned char* out, int outStride);

/**
 * Level 0 of @p src as the GS holds it: a GfxPowerOfTwo(w) x GfxPowerOfTwo(h) RGBA8 image (malloc'd; free() it),
 * the texels at the top left, zeros elsewhere. @return 0 for an unsupported format
 */
unsigned char* GfxDecodeTexture(const sGfxTexSource* src, int* pow2Width, int* pow2Height);

/**
 * Level 0 (@p level0: GfxDecodeTexture's image, exactly the texture's size) followed by @p src's stored mip levels
 * (level k: (w >> k) x (h >> k) RGBA8), in one malloc'd block (GfxFreeTexture it). @p levels receives how many levels
 * it holds (1 when a level does not decode). @return 0 when out of memory
 */
unsigned char* GfxDecodeMipChain(const sGfxTexSource* src, const unsigned char* level0, int* levels);

/**
 * GS local-memory address of pixel (@p x, @p y) in a buffer @p bw x 64 pixels wide at base 0 (texdecode.cpp's model):
 * @p bpp 32 (PSMCT32) gives a word address, 8 (PSMT8) a byte address, 4 (PSMT4) a nibble address.
 */
int GfxGsAddress(int bpp, int x, int y, int bw);

/** The bits per texel of eGfxTexelFormat @p format (32, 24, 16, 8, 4), or 0. */
int GfxTexelBits(int format);

/** The stored bytes of mip level @p level of @p src (each level at least 256 bytes: cTextureMan_buildPixelUpload). */
const unsigned char* GfxLevelData(const sGfxTexSource* src, int level);

/** The PSMCT32 image a swizzled (INDEX8S / INDEX4S) level is uploaded as: its width and height (TEXTURES.md §4). */
void GfxSwizzledUploadSize(const sGfxTexSource* src, int level, int* upw, int* uph);

/**
 * The indices of paletted level @p level of @p src, row-major ((w >> level) x (h >> level) bytes, malloc'd: free()
 * it), through the GS model for the swizzled formats. @return 0 for other formats or an aliasing layout
 */
unsigned char* GfxLevelIndices(const sGfxTexSource* src, int level);

/** Frees a GfxDecodeTexture image. */
void GfxFreeTexture(unsigned char* texels);

#endif /* HOST_GFX_TEXDECODE_H */
