// Host platform layer: plat/gfx, the back-end-neutral draw list (notes/port/PORT_LAYER.md P3 / P4). Never compiled by
// the PS2 build. No game headers: the software back end and the D3D11 one (round P3) include only this.
//
// cPCGraphicsMan (pcgraphicsman.h) turns the game's cGraphicsMan calls into one sGfxDrawList per frame: triangles in
// clip space, each run with the render state the PS2's GS would have used (sGfxRenderState: the GS ALPHA equation,
// TEST, the texture function, ZBUF mask, CLAMP, SCISSOR), in the order cPS2DeferManager would have sent them. A back
// end (cGfxBackend) rasterizes the list.
//
// Conventions (the GS's, so the back ends reproduce the PS2 picture):
//   - the screen is 640 x 448 (kGfxScreenWidth / Height); clip x / w = -1 .. 1 left to right, y / w = 1 .. -1 top to
//     bottom, z / w = 0 (near) .. 1 (far);
//   - pixel (i, j) is sampled at screen position (i, j) exactly (the GS has no half-pixel centre; a D3D11 back end
//     shifts by half a pixel), and a primitive covers the pixels whose sample point is inside it (top-left rule);
//   - texture coordinates are normalised to the GS texture size, the next powers of two of the image (TEX0.TW / TH):
//     the image sits at the top left of a pow2 x pow2 texture. Texel (i, j) is centred at ((i + 0.5) / pow2w, ...);
//   - colours are the GS's RGBAQ bytes: with a texture, RGB 0x80 = 1.0 (MODULATE gives texel * colour >> 7); without,
//     RGB 0..255 is the colour itself; alpha 0x80 = 1.0 either way. Texture alpha is the raw PS2 byte (0x80 = 1.0).
#ifndef HOST_GFX_GFXDRAW_H
#define HOST_GFX_GFXDRAW_H

enum {
    kGfxScreenWidth = 640,      ///< the PS2 frame buffer (NTSC, field mode)
    kGfxScreenHeight = 448,
    kGfxMaxTextures = 2000      ///< texture ids are the game's (cTextureMan's id space)
};

/** One vertex (clip-space position, normalised UV, GS colour bytes). */
struct sGfxVertex {
    float mX, mY, mZ, mW;
    float mU, mV;
    unsigned char mR, mG, mB, mA;
};

/** GS TEX0.TFX: how the texel and the vertex colour combine (TCC = 1: the texel has alpha). */
enum eGfxTexFunc {
    kGfxTfxModulate = 0,        ///< RGB = T * V >> 7, A = At * Av >> 7
    kGfxTfxDecal = 1,           ///< RGB = T, A = At
    kGfxTfxHighlight = 2,       ///< RGB = (T * V >> 7) + Av, A = At + Av
    kGfxTfxHighlight2 = 3       ///< RGB = (T * V >> 7) + Av, A = At
};

/** GS ALPHA register inputs: Cv = ((A - B) * C >> 7) + D, clamped to 0..255 (COLCLAMP). */
enum eGfxBlendColour { kGfxBlendCs = 0, kGfxBlendCd = 1, kGfxBlendZero = 2 };   ///< A, B, D
enum eGfxBlendAlpha { kGfxBlendAs = 0, kGfxBlendAd = 1, kGfxBlendFix = 2 };     ///< C

/** GS TEST.ATST / AFAIL and ZTST. */
enum eGfxAlphaFunc {
    kGfxAlphaNever = 0, kGfxAlphaAlways = 1, kGfxAlphaLess = 2, kGfxAlphaLEqual = 3, kGfxAlphaEqual = 4,
    kGfxAlphaGEqual = 5, kGfxAlphaGreater = 6, kGfxAlphaNotEqual = 7
};
enum eGfxAlphaFail { kGfxAFailKeep = 0, kGfxAFailFbOnly = 1, kGfxAFailZbOnly = 2, kGfxAFailRgbOnly = 3 };
enum eGfxZFunc { kGfxZNever = 0, kGfxZAlways = 1, kGfxZGEqual = 2, kGfxZGreater = 3 };     ///< on 1 - depth (GS Z)

/** The GS state one run of triangles is drawn with. */
struct sGfxRenderState {
    short mTexture;             ///< texture id, or -1: untextured
    unsigned char mTexFunc;     ///< eGfxTexFunc
    unsigned char mBlend;       ///< PRIM.ABE: 1 = blend with the ALPHA equation below
    unsigned char mBlendA, mBlendB, mBlendC, mBlendD;
    unsigned char mBlendFix;    ///< ALPHA.FIX (0x80 = 1.0)
    unsigned char mAlphaTest;   ///< TEST.ATE
    unsigned char mAlphaFunc;   ///< eGfxAlphaFunc
    unsigned char mAlphaRef;    ///< TEST.AREF
    unsigned char mAlphaFail;   ///< eGfxAlphaFail
    unsigned char mZTest;       ///< TEST.ZTE
    unsigned char mZFunc;       ///< eGfxZFunc
    unsigned char mZWrite;      ///< !ZBUF.ZMSK
    unsigned char mClampU;      ///< CLAMP.WMS: 1 clamp, 0 repeat
    unsigned char mClampV;      ///< CLAMP.WMT
    unsigned char mBilinear;    ///< TEX1.MMAG: 1 bilinear, 0 nearest
    unsigned char mPerspective; ///< 1: interpolate UV perspective-correct (w varies), else affine
    short mScissor[4];          ///< SCISSOR: x0, y0, x1, y1, inclusive pixels
};

/** A run of triangles (a list: 3 vertices each) with one state. */
struct sGfxDraw {
    sGfxRenderState mState;
    int mFirstVertex;
    int mNumVertices;
    // the front end's bookkeeping (back ends ignore it): what cPS2DeferManager buckets and sorts the draw by
    unsigned int mSortState[5]; ///< the game's sDrawState words (scissor index in word 2's low 5 bits; textures)
    int mSortView;              ///< the view-state index (cPS2DeferManager_findOrAddViewState's)
};

/**
 * One frame: what the back end draws, cleared to mClear first (frame buffer RGB, alpha 0x80; Z to far), then shown
 * through mPresent: the PS2's display copy (cPS2GraphicsMan::flipDisplayBuffers, a MODULATE sprite of the draw buffer
 * into the display buffer) gives each displayed channel min(255, (C * mPresent[i]) >> 7). A D3D11 back end applies it
 * in its final pass.
 */
struct sGfxDrawList {
    sGfxVertex* mVertices;
    int mNumVertices;
    int mMaxVertices;
    sGfxDraw* mDraws;
    int mNumDraws;
    int mMaxDraws;
    unsigned char mClear[4];    ///< R, G, B, A
    unsigned char mPresent[3];  ///< the display copy's R, G, B multiplier, GS units (128 = 1.0; up to 255)
    int mFrame;                 ///< frames ended before this one
};

/** The environment variable @p name, or 0 when unset or empty (no system headers in the game-header units). */
const char* GfxGetEnv(const char* name);

/** Empties @p list for the next frame (keeps its storage). */
void GfxDrawListReset(sGfxDrawList* list);

/** Frees @p list's storage. */
void GfxDrawListFree(sGfxDrawList* list);

/**
 * Appends a draw of @p numVertices vertices (a triangle list) with @p state; @p sortState (5 words) and @p sortView
 * are the PS2 draw state and view index it was submitted with. @return the vertices to fill, or 0 when out of memory
 */
sGfxVertex* GfxDrawListAdd(sGfxDrawList* list, const sGfxRenderState& state, int numVertices,
                           const unsigned int* sortState, int sortView);

/**
 * Puts the draws in the order the PS2 sends them (cPS2DeferManager_bucketRecords / sortItems): draws with the same
 * draw state, textures and view share a bucket at the place of its first draw; buckets go in sDrawState_makeSortKey
 * order (layer, alpha-sort mode and key, VU program, texture ids), ties in the order the buckets were made.
 */
void GfxDrawListSortLikePs2(sGfxDrawList* list);

/** sDrawState_makeSortKey (object/railmodifier.cpp): the PS2 sends buckets in decreasing key order. */
unsigned int GfxPs2SortKey(const unsigned int* drawState);

/** A renderer back end: the software rasterizer (swbackend.h) or D3D11 in the game window (d3d11backend.h). */
class cGfxBackend {
public:
    virtual ~cGfxBackend() {}
    /** Creates (or replaces) texture @p id: @p width x @p height RGBA8 texels (raw PS2 alpha), both powers of two. */
    virtual void CreateTexture(int id, int width, int height, const unsigned char* rgba) = 0;
    virtual void DestroyTexture(int id) = 0;
    /** Starts frame @p list.mFrame; the back end may skip the frame's work (the software one rasterizes only frames
     *  it dumps). */
    virtual void BeginFrame(const sGfxDrawList& list) = 0;
    virtual void Draw(const sGfxDrawList& list) = 0;
    virtual void EndFrame(const sGfxDrawList& list) = 0;
};

/**
 * Two back ends fed the same calls, the first one first (it owns the window): with SSX3_FRAME_DIR_SW=dir, the D3D11
 * back end's frames are also rasterized by the software one into dir, from the very same draw lists (the game's
 * animation follows the vblanks each frame took, so two runs' frame N differ). Owns both.
 */
class cGfxTeeBackend : public cGfxBackend {
public:
    cGfxTeeBackend(cGfxBackend* first, cGfxBackend* second) : mFirst(first), mSecond(second) {}
    virtual ~cGfxTeeBackend();
    virtual void CreateTexture(int id, int width, int height, const unsigned char* rgba);
    virtual void DestroyTexture(int id);
    virtual void BeginFrame(const sGfxDrawList& list);
    virtual void Draw(const sGfxDrawList& list);
    virtual void EndFrame(const sGfxDrawList& list);

private:
    cGfxBackend* mFirst;
    cGfxBackend* mSecond;
};

#endif /* HOST_GFX_GFXDRAW_H */
