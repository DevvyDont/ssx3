// Host platform layer: plat/gfx, the back-end-neutral draw list (docs/port/PORT_LAYER.md P3 / P4). Never compiled by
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
    unsigned char mMipmap;      ///< 1: sample the texture's mip chain at the GS LOD of the pixel's w (3D draws)
    short mScissor[4];          ///< SCISSOR: x0, y0, x1, y1, inclusive pixels
    // round S6 (the board trails' destination-alpha passes, RENDERER3D.md "S6 results"): 0 everywhere else
    unsigned char mWriteMask;   ///< eGfxWriteMask: FRAME.FBMSK channels not written
    unsigned char mStencil;     ///< eGfxStencil: the mask plane standing in for the GS's destination alpha bit 7
    unsigned char mStencilRef;  ///< the value kGfxStencilTest compares with and kGfxStencilWrite stores
};
/** sGfxRenderState::mWriteMask bits. */
enum eGfxWriteMask { kGfxWriteNoRgb = 1, kGfxWriteNoAlpha = 2 };
/**
 * sGfxRenderState::mStencil: a per-pixel byte beside the depth buffer, 0 after kGfxStencilClear (and at frame start).
 * kGfxStencilWrite stores mStencilRef where a pixel passes every test (GS FBA_1 = 1); kGfxStencilTest draws only
 * where the byte equals mStencilRef (GS TEST.DATE). The GS keeps this bit in the frame's alpha; the PC keeps it apart.
 */
enum eGfxStencil { kGfxStencilOff = 0, kGfxStencilWrite = 1, kGfxStencilTest = 2, kGfxStencilClear = 4 };

/** A run of triangles (a list: 3 vertices each) with one state, or one 3D record (mRecord >= 0, no vertices). */
struct sGfxDraw {
    sGfxRenderState mState;
    int mFirstVertex;
    int mNumVertices;
    int mRecord;                ///< -1: immediate triangles; else the index of its sGfxRecord in the list
    int mPass;                  ///< -1; else a full-screen pass (round S7): the index of its sGfxPass in the list
    int mTarget;                ///< -1: the frame; else the render target (texture id) it draws into (S7: shadows)
    // the front end's bookkeeping (back ends ignore it): what cPS2DeferManager buckets and sorts the draw by
    unsigned int mSortState[5]; ///< the game's sDrawState words (scissor index in word 2's low 5 bits; textures)
    int mSortView;              ///< the view-state index (cPS2DeferManager::findOrAddViewState's)
    unsigned char mOverlay;     ///< round S8: eGfxOverlay (the 2D layers, 9 and up: HUD, text, movies)
    int mUiTag;                 ///< round S10: the game UI piece drawing it (GfxUiTag), -1: none (uigroups.cpp)
    unsigned char mOverlayTo;   ///< round Q1: a HUD flyout's eGfxOverlay at the end of its flight (mOverlay: at its
    float mOverlayMix;          ///< start); its place between them, 0 .. 1 (the flight's progress; 0: mOverlay only).
                                ///< Round S11, kGfxOverlaySpread: the draw's centre x / 640 in the layout
    unsigned int mUiPart;       ///< round S12: the innermost marked widget drawing it (GfxUiMarkParts), 0: none
    float mWarpX[2];            ///< round S12, kGfxOverlayWarp: two x of the layout (mWarpX[0] < mWarpX[1]) ...
    unsigned char mWarpEdge[2]; ///< ... and the eGfxWarpEdge each is drawn at; x maps linearly between them
    /**
     * Round FX1 (framepace.cpp; set only with GfxPaceKeep): -1, or the sGfxDrawList::mProjs entry the immediate
     * triangles were projected with (their clip vertices are (world, 1) x that matrix x GfxScreenToClip), so a
     * picture between two ticks can re-project them; and -1, or the sGfxDrawList::mFx entry of how they move.
     */
    int mProj;
    int mFx;
    /**
     * Round AR1: 1 when the immediate triangles were projected from the 3D world (cPCGraphicsMan::addDraw or
     * addLines under a perspective viewport: through screenWorld, whose x carry the frame's Hor+ factor). They
     * belong to the 3D space in every layer (classifyOverlay leaves them kGfxOverlayNone): the front end's riders
     * draw their attached emitters (the bolt-on hand flares) in 2D layers (cAttachedEmitterFX::render: the rider's
     * draw layer + 1, or 22), and the native 2D layout moved them off the riders on a wide picture. In a 2D layer such
     * a draw keeps the 2D layers' texture LOD (no scene LOD shift in the D3D11 back end): the PS2's mip, as before.
     */
    unsigned char mProjected;
};
/** sGfxDraw::mOverlay: how a 2D-layer draw sits on a picture wider than 4:3 (cPCGraphicsMan::classifyOverlay). */
enum eGfxOverlay {
    kGfxOverlayNone = 0,        ///< a 3D layer: the 3D space
    kGfxOverlayCentre = 1,      ///< the 4:3 layout, centred
    kGfxOverlayLeft = 2,        ///< an element in the left third: may anchor to the picture's left edge
    kGfxOverlayRight = 3,       ///< ... the right third: to the right edge
    kGfxOverlayFull = 4,        ///< a screen-wide fill (fades, dimmers, flashes, bars): across the picture
    kGfxOverlayPending = 5,     ///< (classifying)
    kGfxOverlayImage = 6,       ///< round S10: a screen-wide image (a large texture): its 4:3 shape, centred
    kGfxOverlayExtendLeft = 7,  ///< round S10 (ui_images=extend): a backdrop's edge column across the left side bar,
    kGfxOverlayExtendRight = 8, ///< ... the right one (x 0 .. 640 of the draw spans the bar)
    kGfxOverlayStretch = 9,     ///< round S11 (ui_stretch, stretchspots.cpp): a spot's part across the picture
    kGfxOverlayCover = 10,      ///< ... scaled to the picture's width (uniform), its bottom at the picture's bottom
    kGfxOverlaySpread = 11,     ///< ... a sprite at its own size, its centre's x spread across the picture
    kGfxOverlayWarp = 12,       ///< round S12: x mapped by two knots of the layout, each at an edge (mWarpX, mWarpEdge)
    kGfxOverlayWorld = 13       ///< round N3L: a mark placed from the 3D world (sGfxUiTag::mWorld: the online
                                ///< nametags): the 4:3 layout centred, at its own size, clipped at the picture's
                                ///< edges instead of the 4:3 area's
};
/**
 * Round S12, kGfxOverlayWarp: where a knot of the layout is drawn. A part anchored to an edge has both knots at
 * that edge (moved whole); a part stretched between an anchored end and a centred one has one of each. Spread: where
 * the stretched backdrop has the layout's point mOverlayMix * 640 (a sprite keeping its place on the backdrop).
 */
enum eGfxWarpEdge {
    kGfxWarpLeft = 0,           ///< the 4:3 layout against the picture's left edge
    kGfxWarpCentre = 1,         ///< the 4:3 layout, centred (the native place)
    kGfxWarpRight = 2,          ///< the 4:3 layout against the picture's right edge
    kGfxWarpSpread = 3          ///< the 4:3 layout moved as a spread sprite at centre x mOverlayMix * 640 (S11's way)
};

/** What a 3D record holds (round S1: records; round S2: patches are filled; round S3: model meshes are drawn). */
enum eGfxRecordKind {
    kGfxRecordModel = 1,        ///< cGraphicsMan::RenderModel: a world model instance (its box: logs, wireframes)
    kGfxRecordPatch = 2,        ///< cBezierMan::AddPatch: a terrain patch
    kGfxRecordMesh = 3          ///< RenderModel: one mesh context's triangles in one pass (the draw's mState)
};

/**
 * A world model vertex (round S3; docs/port/MODELS.md §4): the position as the VU reads it, itof15 of the int16
 * (x / 32768: the model's vertex scale and the instance scale are in the record's object matrix), the texture
 * coordinates (4.12 -> float) and the normal (itof15; lit models and pass 2 only).
 */
struct sGfxModelVertex {
    float mX, mY, mZ;
    float mU, mV;
    float mNx, mNy, mNz;
};

enum {
    kGfxPatchGrid = 8,          ///< a terrain patch's grid size (the PS2's best LOD; RENDERER3D.md §3.2)
    kGfxPatchVertices = kGfxPatchGrid * kGfxPatchGrid,
    kGfxPatchIndices = (kGfxPatchGrid - 1) * (kGfxPatchGrid - 1) * 6
};

/** A terrain grid vertex: world position, base-texture UV, lightmap UV (docs/port/TERRAIN.md §3). */
struct sGfxTerrainVertex {
    float mX, mY, mZ;
    float mU, mV;
    float mLu, mLv;
};

/**
 * A terrain patch's kGfxPatchGrid x kGfxPatchGrid grid, evaluated once from its record (bezierman.h: at resolve).
 * Vertex i * N + j is P(s_i, t_j): rows step s, columns step t, as the PS2's cache grids. Every patch uses the same N,
 * so neighbours share their edge vertices and need no stitching.
 */
struct sGfxPatchGrid {
    unsigned int mId;           ///< the patch's resource id (m_RID)
    const void* mSource;        ///< the tPatchRecord it was built from (the cache checks it is still the same)
    sGfxTerrainVertex mVertices[kGfxPatchVertices];
};

/** A 3D view of the frame: world -> clip in this list's convention (row vectors, p' = p M). */
struct sGfxView {
    float mClip[4][4];
};

/**
 * A 3D record: what a 3D slot was asked to draw, the view it was drawn in and the game data a back end will need.
 * The draw that carries it (sGfxDraw::mRecord) is sorted like any other. A patch with a grid is filled (the terrain
 * pass: GfxTerrainShade, Z test GEQUAL, mZWrite, base CLAMP from mFlags 0x180000, the scissor of the draw's state);
 * models draw no geometry yet (S3). With SSX3_GFX_BOXES a back end also draws the records' wireframes
 * (GfxRecordWireframe) over them, opaque with no Z test.
 */
struct sGfxRecord {
    int mKind;                  ///< eGfxRecordKind
    int mView;                  ///< index into sGfxDrawList::mViews
    const void* mSource;        ///< the game's record (tInstanceRecord / tPatchRecord): an id for logs only
    unsigned int mId;           ///< its resource id (m_RID)
    float mWorld[4][4];         ///< object -> world (models: RenderModel's BMat; patches: identity)
    float mMin[3];              ///< the world-space box the game culls with (m_fvMin / m_fvMax)
    float mMax[3];
    int mClip;                  ///< models: the GMClipCode (after the guard-band retest); patches: AddPatch's clip
    int mFlags;                 ///< models: RenderModel's flags (0x20: VU clipping); patches: tPatchRecord m_iFlags
    float mOpacity;             ///< models: RenderModel's opacity
    unsigned char mEdgeLods[4]; ///< patches: AddPatch's edge grid sizes (4, 6, 8) for edges 01, 23, 02, 13
    short mTextures[3];         ///< patches: base image, light page, shine (m_sTextures)
    float mCoeff[16][3];        ///< patches: the 16 power-basis vectors m_fBm0..3 (docs/port/TERRAIN.md §3)
    float mUV[4][2];            ///< patches: the corner UVs (m_fUV0: first row left, right; last row left, right)
    float mMapScale[4];         ///< patches: the lightmap-UV rectangle (m_fMapScale: origin u, v; size u, v)
    int mQueue;                 ///< patches: the PS2 queue it went to (0: 4 x 4, 1: 6 x 6, 2: 8 x 8, 3: mixed)
    const sGfxPatchGrid* mGrid; ///< patches: the evaluated grid (kept until the frame is drawn), or 0
    int mZWrite;                ///< patches: Z writes on (the inherited draw state's ZMSK clear: TERRAIN.md §6)
    // meshes (kGfxRecordMesh): mWorld is the object matrix (model vertex -> world: RenderModel's scaled matrix,
    // MODELS.md §6), the triangles are drawn in mView with the draw's mState (texture, blend, tests, clamp)
    const sGfxModelVertex* mMeshVertices;   ///< the context's vertices (the model cache's; kept until frame end)
    const unsigned short* mMeshIndices;     ///< its triangle list, indices into mMeshVertices
    int mNumMeshVertices;
    int mNumMeshIndices;
    const unsigned char* mColours;  ///< per vertex R, G, B, A (GS bytes, 0x80 = 1.0), or 0: mColour for all
    unsigned char mColour[4];
    int mUvMode;                ///< texgen (VU1.md §5): 0 none, 2 the UV matrix, 8 the normal array (round V1)
    float mUvMatrix[4][2];      ///< mode 2: (u, v)' = u * row 0 + v * row 1 + row 2; mode 8: n.x row 0 + .. + row 3;
                                ///< patches with flags 0x600000 (round V1): the shine matrix's x / y columns
    /**
     * Round V1, mode 8: 1 when the normal array is mColours' R, G, B read as integers (ITOF15: / 32768), as the VU
     * reads an unlit instance's third array (its colours, MODELS.md §4); 0: the vertices' normals.
     */
    int mUvFromColours;
    int mCharPass;              ///< characters (DrawCharModel, skinned in world space): 1 main, 2 environment; else 0
    /**
     * Round F1: what drew the record, so a record can be matched with the same one of the tick before (framepace.cpp):
     * models and their meshes the tInstanceRecord, characters their model data (DrawCharModel's @c data), else 0.
     */
    const void* mOwner;
    /**
     * Round FX1: 1 when the pacer lerps the mesh vertices as a character's though mCharPass is 0: a shadow projector
     * pass (shadows.cpp; its owner the shadow's target), whose UVs follow the projector.
     */
    int mPaceVertices;
    /**
     * Round J1: 1 when the object sits at its view's eye (the sky: cSkyBox::render draws it at the camera's position;
     * round FP2: at every fps). A back end composes it with GfxAtEyeClip: in double, at the eye of the view itself.
     */
    int mAtEye;
};

/**
 * Round FX1: an immediate projection, world -> GS pixels x w, GS depth x w, w (cPCGraphicsMan::screenWorld, row
 * vectors). A vertex's clip coordinates are those through GfxScreenToClip.
 */
struct sGfxProj {
    float mScreenWorld[4][4];
};

/** Round FX1: sGfxFx::mKind. */
enum eGfxFxKind {
    kGfxFxParticles = 1,        ///< RenderParticleEmitter: regenerated at the picture's EndTime (GfxFxEval)
    kGfxFxDynamic = 2,          ///< RenderDynamicParticleEmitter (0x510): the sub-emitter ring at the picture's ages
    kGfxFxDynamicColour = 3,    ///< ... RenderDynamicParticleEmitter1 (0xA00)
    kGfxFxRibbonHead = 4,       ///< a board trail's newest batch: its last strip pair moves from the older tick's
    kGfxFxSilhouette = 5,       ///< a rider's shadow silhouette (its target's clip space): lerped vertex by vertex
    kGfxFxStrip = 6,            ///< round J1: a RenderTriStrip strip in world space (GfxStripEval): its rows paired
    kGfxFxWorldMark = 7,        ///< round N8: a 2D mark placed from a world point (sGfxWorldMark): moved with it
    kGfxFxSnow = 8,             ///< round F2: a snow box (GfxSnowEval): its flakes at the picture's camera turn
    kGfxFxFlare = 9             ///< round F2: a sprite of the sun's lens flare (sGfxFlare): moved with the sun
};

/**
 * Round N8: the state of a kGfxFxWorldMark (an online race's nametag: pc/net/spectate.cpp). Its 2D draws were placed
 * at mAnchor projected by mToLayout; a picture between two ticks moves them, whole, by where the point between the
 * two ticks' anchors projects through the matrix between theirs, less where this tick's projects (the camera and the
 * rider as the 3D between the ticks is drawn: the views' clip matrices and the skinned vertices are lerped alike).
 */
struct sGfxWorldMark {
    float mAnchor[3];           ///< the world point (the rider's drawn head)
    float mLayoutW, mLayoutH;   ///< the 2D view's layout the draws were made in (640 x 480: clip x / w = x * 2 / W - 1)
    float mToLayout[4][4];      ///< world -> that layout, row vectors: (x w, y w, -, w), as the mark was placed
};

/**
 * Round F2: the state of a kGfxFxFlare: one sprite of the sun's flare (cSunHalo::Render: the sun, then its lens
 * elements on the line from the screen centre through the sun, element i at centre + (sun - centre) x mPosition). A
 * picture between two ticks moves it by the sun's own shift (mMark, the GS pixel layout 640 x 448) times mFactor (1
 * for the sun, the element's mPosition).
 */
struct sGfxFlare {
    sGfxWorldMark mMark;        ///< the sun's world point and the 3D view's world -> GS pixels, as the tick placed it
    float mFactor;
};

/**
 * Round FX1: how an immediate draw moves between two ticks besides the camera (sGfxDraw::mFx). The pacer pairs the
 * entries of two ticks by kind, key and order; mData / mSize: the state GfxFxEval reads, in sGfxDrawList::mFxData.
 */
struct sGfxFx {
    int mKind;                  ///< eGfxFxKind
    const void* mKey;           ///< the emitter; the trail's vertex ring
    int mData, mSize;           ///< offset and size in mFxData (0 / 0: none)
    int mMaxVertices;           ///< the most vertices GfxFxEval writes
};

/**
 * The full-screen passes cPS2DeferManager::buildDmaChains runs between the sorted buckets (round S7; RENDERER3D.md "S7
 * results"): depth fog after draw layers 0-5; then the depth samples the lens flares read (the PS2's phase-2
 * callback), the light glow and the screen tint after layers 6-8. Each works on one view's rectangle of the frame in
 * GS units (0x80 = 1.0), integer steps floored as the GS's.
 */
enum eGfxPassKind {
    kGfxPassDepthFog = 1,       ///< cPS2GraphicsMan::writeDepthFog: C = ((C - fog) * table[Z >> 8] >> 7) + fog where GS Z < 0xFFFF
    kGfxPassZSamples = 2,       ///< the frame's sGfxZSample requests read the depth here (cLensFxMan::SampleLens)
    kGfxPassLightGlow = 3,      ///< queueLightGlowPass: downsample, grey subtract, blur and add at four levels
    kGfxPassScreenTint = 4      ///< cPS2GraphicsMan::writeScreenTint: C = C * colour >> 7, then + fill
};

/** One full-screen pass (see eGfxPassKind). */
struct sGfxPass {
    int mKind;                  ///< eGfxPassKind
    int mRect[4];               ///< the view's scissor: x, y, w, h (GS pixels; the PS2 draws w / 32 strips of 32)
    // depth fog (cPS2GraphicsMan::buildDepthFogTable's table)
    int mFogColour[3];          ///< R, G, B (0..255)
    unsigned char mFogAlpha[256];   ///< per GS Z >> 8: 0 = all fog .. 0x80 = none
    // screen tint
    int mTintColour[3];         ///< the MODULATE colour (0x80 = 1.0)
    int mTintFill[3];           ///< then added (all 0: no second pass)
    // light glow (all GS units, 0x80 = 1.0)
    int mGlowSize;              ///< the capture buffer: mGlowSize texels square (1 << cLightGlow_m_PS2CaptureSize)
    int mGlowSrcScale;          ///< the downsample's colour (FrameSrcScale)
    int mGlowMinGrey;           ///< subtracted (MinIntensity) ...
    int mGlowMod;               ///< ... then scaled (cLightGlow_m_PS2ModIntensity)
    int mGlowCopy;              ///< each blur level's colour, a quarter per tap (CopyIntensity)
    int mGlowDstScale;          ///< the frame's scale under each add (FrameDstScale)
    int mGlowAlpha[4];          ///< the four levels' add strengths (0: not added)
    float mGlowJitter;          ///< the blur taps' offset, texels of the level read (cLightGlow_m_PS2JitterTex)
};

/**
 * A depth read the lens flares asked for (cPS2LensFxMan::sampleZBuffer): count the pixels of mRect whose GS Z is at
 * most mZ. A back end answers through cGfxBackend::ZSampleResult a frame or more later.
 */
struct sGfxZSample {
    const void* mKey;           ///< the halo
    int mRect[4];               ///< x, y, w, h: the sample rectangle (cHalo::mZSRect cut to cHalo::mZRect)
    unsigned int mZ;            ///< the halo's GS depth (24-bit; visible where the Z buffer is <= this)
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
    sGfxRecord* mRecords;       ///< the 3D records the draws refer to
    int mNumRecords;
    int mMaxRecords;
    sGfxView* mViews;           ///< the 3D views the records refer to
    int mNumViews;
    int mMaxViews;
    sGfxPass* mPasses;          ///< the full-screen passes the draws with mPass >= 0 refer to
    int mNumPasses;
    int mMaxPasses;
    sGfxZSample* mZSamples;     ///< the depth reads of the kGfxPassZSamples pass
    int mNumZSamples;
    int mMaxZSamples;
    sGfxProj* mProjs;           ///< round FX1: the immediate draws' projections (sGfxDraw::mProj), with GfxPaceKeep
    int mNumProjs;
    int mMaxProjs;
    sGfxFx* mFx;                ///< round FX1: the immediate draws' motion (sGfxDraw::mFx), with GfxPaceKeep
    int mNumFx;
    int mMaxFx;
    unsigned char* mFxData;     ///< their states (sGfxFx::mData)
    int mNumFxData;
    int mMaxFxData;
    unsigned char mClear[4];    ///< R, G, B, A
    unsigned char mPresent[3];  ///< the display copy's R, G, B multiplier, GS units (128 = 1.0; up to 255)
    int mFrame;                 ///< frames ended before this one
    /**
     * Round S8: 1 when the frame's 3D was projected for a picture wider than 4:3 (Hor+: GfxDisplayAspect; races, and
     * since round S10 menus too), so the 3D layers span the whole picture and the 2D ones keep their 4:3 shape
     * (mOverlay); 0: all 4:3.
     */
    int mWide;
    /** Round S9: eGfxOverlayState, the 2D the game has up this frame (overlaystate.cpp; the back end's layout). */
    int mOverlayState;
    /**
     * Round F1 (settings `fps`, framepace.cpp): 0 for the game's own picture of tick mFrame; k >= 1 for the k-th
     * picture presented after it, interpolated between the ticks before (dumps add it to their file names).
     */
    int mSubFrame;
    /**
     * Round T5F14 (GfxPaceViewLeap): world units this frame's views moved beyond an ordinary camera's on purpose (a
     * camera catching up after a snap: pc/tracks/tubecam.cpp); the pacer still interpolates a view that far from the
     * tick before's (framepace.cpp kMaxStep + this). 0: none.
     */
    float mViewLeap;
};

/** sGfxDrawList::mOverlayState. */
enum eGfxOverlayState {
    kGfxOverlayStateHud = 0,    ///< the race HUD alone, or no game UI
    kGfxOverlayStateOther = 1,  ///< another overlay is up (pause, results, record times, popups); round S10: for
                                ///< the log only (the 2D keeps one layout through every state: overlay.cpp)
    kGfxOverlayStateMovie = 2   ///< a movie plays (cMoviePlayer::m_isPlaying): 4:3 in the middle
};
/**
 * Round F1: "" for the game's own picture of a tick, else "_NN" (sGfxDrawList::mSubFrame), for dump file names. The
 * result lives until the next call.
 */
const char* GfxSubFrameSuffix(const sGfxDrawList& list);

/** The game's 2D state now (eGfxOverlayState); @p log: list the UI states to the log. */
int GfxOverlayState(int log);

/**
 * Round Q1: a HUD flyout's draws (text flying from one HUD element to another: cOVStateHUD1P::renderText1) carry its
 * flight in their tag: mThing is the flight's key (the draws form one group), mMotion 1, mBlend the game's progress
 * (0: at the start element, 1: at the end one) and (mDx, mDy) the way from start to end in the 640 x 448 layout.
 */
struct sGfxUiMotion {
    int mMotion;
    float mBlend, mDx, mDy;
};
/**
 * Round U1: the race HUD element a draw is placed from: the cOVStateHUD1P layout entry (tHUDDef) whose position the
 * HUD read last (hudmotion.cpp's tHUDDef::getPos). Its x in the 640 x 448 layout decides the element's edge, the
 * same every frame whatever the element's box does (overlay.cpp).
 */
struct sGfxUiElement {
    const void* mDef;           ///< the tHUDDef (0: none)
    float mX;                   ///< its x in the layout (tHUDDef::px)
    int mIndex;                 ///< its index in its table (-1: not in the 1P or 2P table)
    int mSplit;                 ///< 1: an entry of the 2P split screen's table (player 2 draws it mirrored)
};
/**
 * Round S10: where in the game's UI traversal a 2D draw was made (uigroups.cpp): the cUIState drawing (0: none) and
 * the top-level cUIThing (a child of a screen's root group; 0: the state's own drawing, as the race HUD's).
 */
struct sGfxUiTag {
    const void* mState;
    unsigned int mStateHash;    ///< cUIState::mHashName
    int mExplicit;              ///< 1: a state of the explicit list (the race HUD and the states that live with it)
    const void* mThing;
    unsigned int mThingHash;    ///< cUIThing::mHashName
    unsigned int mScreenHash;   ///< round S11: the hash name of mThing's cUIScreen (0: none)
    sGfxUiMotion mMotion;       ///< round Q1: a flyout's flight (mMotion.mMotion 0: none)
    sGfxUiElement mElement;     ///< round U1: the race HUD element (mElement.mDef 0: none)
    int mWorld;                 ///< round N3L: 1: marks placed from the 3D world (the online nametags, drawn by
                                ///< PcNetHudUnder: uigroups.cpp WorldMarks), kGfxOverlayWorld
};
/** Round U1: the draws from now on are placed from HUD element @p e (until the next, or the next UI position). */
void GfxUiHudElementSet(const sGfxUiElement& e);
/** Round U1: the HUD element the draws are placed from now (mDef 0: none). */
sGfxUiElement GfxUiHudElementGet();
/**
 * Round Q1: the draws from now until GfxUiMotionEnd belong to a flyout (hudmotion.cpp) at progress @p blend, its way
 * from start to end (@p dx, @p dy). @p key: a flight of this frame to join (GfxUiMotionBegin's earlier return), or -1
 * for a new one. @return the flight's key
 */
int GfxUiMotionBegin(int key, float blend, float dx, float dy);
/** Round Q1: the flyout's draws are done (the traversal's position before GfxUiMotionBegin again). */
void GfxUiMotionEnd();
/** The index of the UI traversal's position now in this frame's tags, or -1 outside the traversal. */
int GfxUiCurrentTag();
/** This frame's tag @p index (sGfxDraw::mUiTag), or 0. */
const sGfxUiTag* GfxUiTag(int index);
/** Forgets this frame's tags (after the frame is drawn). */
void GfxUiFrameReset();
/**
 * Round S12: the widgets (hash names) whose draws note their name in sGfxDraw::mUiPart, at any depth of a screen's
 * tree (the innermost marked one wins): a menu frame nested in a backdrop widget is still found. @p count 0: none.
 */
void GfxUiMarkParts(const unsigned int* hashes, int count);
/** Round S12: the marked widget the traversal is inside now (GfxUiMarkParts), or 0. */
unsigned int GfxUiCurrentPart();

/**
 * Round N3E: the draws added between GfxUiFadeBegin and GfxUiFadeEnd (one UI state's onRender2D) are faded to
 * @p alpha (0..1): their vertices' alpha scaled, and an unblended draw blended (Cs - Cd) * As + Cd. An online race's
 * pause menu over the running race (pc/net/pause.cpp PcNetUiFade). Presentation only.
 */
void GfxUiFadeBegin(float alpha);
void GfxUiFadeEnd();
/**
 * Round N8: with GfxPaceKeep (fps not native), the draws added between GfxWorldMarkBegin and GfxWorldMarkEnd are one
 * mark of @p key placed from world point @p anchor through @p toLayout (sGfxWorldMark, the 640 x 480 layout): the
 * pacer moves them in the pictures between ticks with the interpolated camera and point (framepace.cpp), as the 3D is
 * drawn. Otherwise nothing. Presentation only.
 */
void GfxWorldMarkBegin(const void* key, const float anchor[3], const float toLayout[4][4]);
void GfxWorldMarkEnd();

/**
 * Round F2 (particles.cpp; hook sun_place, cSunHalo::Process): the sun of halo @p key was placed at world point
 * @p world this frame, through the current 3D view (GetScreenCoord). Kept for its flare (GfxSunFlareBegin).
 */
void GfxSunPlace(const void* key, const float world[4]);
/**
 * Round F2 (hook sun_flare, cSunHalo::Render): with GfxPaceKeep, the draws from GfxSunFlareBegin to GfxSunFlareEnd
 * are sun @p key's flare: draw j (from 0; j < @p count, the rest untagged) a kGfxFxFlare of factor @p factors[j] and
 * key @p key + j, which the pacer moves with the sun in the pictures between ticks (not with SSX3_PACE_FLARES=0).
 * Needs this frame's GfxSunPlace of @p key. Presentation only.
 */
void GfxSunFlareBegin(const void* key, const float* factors, int count);
void GfxSunFlareEnd();
/**
 * Round F2 (gfxdraw.cpp): the draws added from here are flare @p key's (GfxSunFlareBegin's tagging: draw j gets
 * @p factors[j] and @p mark); @p key 0 ends it.
 */
void GfxFlareTag(const void* key, const sGfxWorldMark* mark, const float* factors, int count);

enum {
    kGfxMaxWireVertices = 128   ///< GfxRecordWireframe's most vertices for one record
};

/**
 * Round S8: the shape of the picture the back end shows (width / height; 4/3 unless a back end with a window says
 * otherwise, from the settings aspect / widescreen and the window). The front end projects races for it (Hor+).
 */
float GfxDisplayAspect();
void GfxSetDisplayAspect(float aspect);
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
 * Appends a 3D record drawn with @p state (the back end's state for its wireframe), sorted by @p sortState / @p
 * sortView like a triangle draw. @return the record to fill (mKind and the rest zeroed), or 0 when out of memory
 */
sGfxRecord* GfxDrawListAddRecord(sGfxDrawList* list, const sGfxRenderState& state, const unsigned int* sortState,
                                 int sortView);

/**
 * Inserts a draw of full-screen pass @p pass before draw @p before (the draws are sorted already). @return the pass's
 * copy in the list, or 0 when out of memory
 */
sGfxPass* GfxDrawListInsertPass(sGfxDrawList* list, const sGfxPass& pass, int before);

/** Appends a depth read (sGfxZSample). @return 0 when out of memory */
int GfxDrawListAddZSample(sGfxDrawList* list, const sGfxZSample& sample);

/** Moves draws [@p first, end) to the front of the list, both runs keeping their order (the list is sorted). */
void GfxDrawListMoveToFront(sGfxDrawList* list, int first);

/**
 * Moves draws [@p first, end) into the sorted list: draw first + k goes right after draw @p after[k] (< first,
 * non-decreasing in k), after any earlier ones placed there.
 */
void GfxDrawListPlaceAfter(sGfxDrawList* list, int first, const int* after);

/**
 * SSX3_GFX_FX: which full-screen passes run (read once): unset or 1 all, 0 none, else a list of "fog", "glow",
 * "tint", "lens" (the depth reads), "shadow" (the rider shadows), e.g. SSX3_GFX_FX=fog,tint.
 */
int GfxFxEnabled(int kind);
enum { kGfxFxFog = 1, kGfxFxGlow = 2, kGfxFxTint = 4, kGfxFxLens = 8, kGfxFxShadow = 16 };

/** The frame's index of 3D view @p clip (equal matrices share one), or -1 when out of memory. */
int GfxDrawListAddView(sGfxDrawList* list, const float clip[4][4]);

/** Round FX1: the frame's index of projection @p screenWorld (equal matrices share one), or -1 when out of memory. */
int GfxDrawListAddProj(sGfxDrawList* list, const float screenWorld[4][4]);

/**
 * Round FX1: tags the list's last draw with motion @p kind of @p key, with @p size bytes of state (a copy of @p data
 * unless 0), writing at most @p maxVertices when evaluated. @return the state in the list (valid until the next
 * call), or 0 when out of memory (the draw stays untagged)
 */
unsigned char* GfxDrawListAddFx(sGfxDrawList* list, int kind, const void* key, const void* data, int size,
                                int maxVertices);

/** Round FX1: the map from screen coordinates (x, y pixels x w, GS depth x w, w) to clip (ToClip), row vectors. */
void GfxScreenToClip(float m[4][4]);

/**
 * Round FX1 (particles.cpp): fx @p b of the newer tick at @p alpha between its older tick's partner @p a and it,
 * projected by @p screenWorld (the picture's), into @p out (at most b.mMaxVertices). @p ticks: the vblanks between
 * the two. A strip (kGfxFxStrip, round J1) goes to GfxStripEval. @return the vertices written, or -1: not a
 * particle kind, or the pair does not fit (the draw is then drawn as the newer tick's, re-projected)
 */
int GfxFxEval(const sGfxFx& a, const unsigned char* dataA, const sGfxFx& b, const unsigned char* dataB, float alpha,
              int ticks, const float screenWorld[4][4], sGfxVertex* out);

struct tBxVertex;

/**
 * Round J1 (ribbons.cpp): tags the list's last draw, strip @p src of @p numVerts (RenderTriStrip, world space) from
 * call site @p key, as a kGfxFxStrip. Its state keeps the strip's world vertices.
 */
void GfxStripTag(sGfxDrawList* list, const tBxVertex* src, int numVerts, const void* key);
/**
 * Round ACTRAIL (pc/trails.cpp): the strips drawn from now on are tagged @p key instead of their call site (null: the
 * call site again): strips side by side from one place, each to be paired with itself a tick before.
 */
void GfxStripKey(const void* key);
/** Round ACTRAIL: the eye of the view the next immediate draw is projected with, in the world. @return 0 without one
 *  (the null renderer, a flat view) */
int GfxRibbonEye(float eye[3]);

/**
 * Round J1: how well strip fx @p b of the newer tick continues the older tick's strip @p a (same call site): the
 * rows' best alignment (GfxStripEval) and how far they moved; @p maxVertices: the most GfxStripEval writes for the
 * pair. @return the cost (lower is better), or -1 when @p a cannot be its older self (the heads more than @p maxStep
 * apart, another layout)
 */
float GfxStripPairCost(const sGfxFx& a, const unsigned char* dataA, const sGfxFx& b, const unsigned char* dataB,
                       float maxStep, int* maxVertices);

/**
 * Round J1: strip fx @p b at @p alpha after its older tick's partner @p a, projected by @p screenWorld, into @p out
 * as triangles (at most b.mMaxVertices). The strips are ribbons of rows (vertex pairs, one odd leading vertex), the
 * newest first. A row keeps its partner across a ring step (the shift with the most rigid motion); new rows grow out
 * of the older head, retired ones fade at the tail. @return the vertices written, or -1 (drawn as the newer tick's)
 */
int GfxStripEval(const sGfxFx& a, const unsigned char* dataA, const sGfxFx& b, const unsigned char* dataB,
                 float alpha, const float screenWorld[4][4], sGfxVertex* out);

/**
 * Round F2 (particles.cpp): snow box fx @p b (kGfxFxSnow) at @p alpha after its older tick's partner @p a, into
 * @p state (sizeof b's state): the camera's turn (the box -> view matrix) and the cell lerped, the flakes' offset
 * moved by its step (the camera's travel and the wind, modulo the box), the rest @p b's. @p ticks: the vblanks
 * between the two. @return 0 when they are not one box's (another box, a cut, SSX3_PACE_SNOW=0, alpha 1)
 */
int GfxSnowAt(const sGfxFx& a, const unsigned char* dataA, const sGfxFx& b, const unsigned char* dataB, float alpha,
              int ticks, unsigned char* state);
/** Round F2: the flakes of snow box state @p state (GfxSnowAt's, or a tick's) into @p out. @return the vertices */
int GfxSnowDraw(const unsigned char* state, int maxVertices, sGfxVertex* out);
/**
 * Round F2, SSX3_PACE_TRACE: flake @p flake of snow box state @p state: its centre (GS pixels, @p x, @p y) and the
 * vector from the eye to it in world units (@p rel). @return 0 when it is behind the eye or culled
 */
int GfxSnowFlake(const unsigned char* state, int flake, float* x, float* y, float rel[3]);

/** The wireframes GfxBoxesEnabled selects: model boxes, patch lines. */
enum { kGfxBoxesModels = 1, kGfxBoxesPatches = 2 };

/**
 * SSX3_GFX_BOXES: which 3D records the back ends draw as wireframes (read once): 1 both (kGfxBoxesModels |
 * kGfxBoxesPatches), "models" the model boxes, "patches" the patch lines; unset or 0 none.
 */
int GfxBoxesEnabled();

/** SSX3_GFX_TERRAIN: 1 (the default) when the back ends fill the terrain patches; 0 draws none (read once). */
int GfxTerrainEnabled();

/** SSX3_GFX_MODELS: 1 (the default) when the back ends draw the model meshes; 0 draws none (read once). */
int GfxModelsEnabled();
/** SSX3_GFX_EFFECTS=0: no trails, wake, particles, snow or grid meshes (round S6); none while GfxLean. */
int GfxEffectsEnabled();

/** Round R2J (host/gfx/particles.cpp): 1 while the static emitters drawn are SSX Tricky's (their alpha clamped). */
void GfxSetParticleAlphaClamp(int on);

/**
 * Online rollback's lean dropped frames (round N0A4, pc/net/rollback.cpp): while a re-simulated frame's render runs
 * with GfxSetLean(1), the draw leaves (characters and their shadows, the effects of GfxEffectsEnabled, the world
 * models) build no geometry and keep their draw-state edits; the game's own render code runs in full.
 */
int GfxLean();

/** Sets GfxLean (pc/net/rollback.cpp, around a re-simulated frame's render). */
void GfxSetLean(int on);

/**
 * SSX3_GFX_MIPS: 1 (the default) when 3D draws use the textures' mip levels (the GS LOD); 0 samples level 0 only, as
 * round S2 did (read once).
 */
int GfxMipsEnabled();

/**
 * The mip level a 3D draw samples at clip w @p w for a texture of @p levels levels and LOD bias @p lodK (see
 * cGfxBackend::CreateTexture): clamp(log2(w) + lodK, 0, levels - 1); 0 with GfxMipsEnabled off.
 */
float GfxMipLevel(float w, int levels, float lodK);

/**
 * The clip-space vertex of mesh record @p rec's vertex @p i: the position through @p clip (the record's object matrix
 * times its view's clip matrix), the UV after the record's texgen, its colour.
 */
void GfxMeshVertex(const sGfxRecord& rec, const float clip[4][4], int i, sGfxVertex* out);

/**
 * Round J1: the object -> clip matrix of an sGfxRecord::mAtEye record: its object matrix's rows 0-2 times @p view, in
 * double, and as its translation the eye of @p view (solved from it in double). The game's camera position and the
 * view's translation are floats near 500,000 (steps of 0.03): composed in float, the sky (150 units round the eye)
 * moved by up to a pixel at random from one picture to the next, though the camera hardly moved.
 * @return 0 when @p view has no eye (orthographic): @p out is then the float product, as for any record
 */
int GfxAtEyeClip(const float world[4][4], const float view[4][4], float out[4][4]);

/**
 * SSX3_GFX_2D: 1 (the default) when the back ends draw the immediate triangle draws (2D, HUD, text); 0 leaves only
 * the 3D records, so the terrain can be judged alone against terrain_convert.py (read once).
 */
int GfxImmediateEnabled();

/**
 * The index list of one patch grid (kGfxPatchIndices entries into its kGfxPatchVertices): two triangles per cell,
 * split on the (r + 1, c) - (r, c + 1) diagonal as chain 1's strips and the collision grid (TERRAIN.md §5, §7).
 */
const unsigned short* GfxPatchGridIndices();

/**
 * The terrain's one-pass colour (RENDERER3D.md §3.2) from the base texel @p base and the light-page texel @p lm (GS
 * bytes, alpha 0x80 = 1.0): the PS2's lightmap pass, ALPHA_2 mode 8 on the base pass's frame colour, Cv = ((Cd - Cs)
 * * As >> 7) clamped to 0..255, and the frame alpha the two passes leave: the base pass's As (the base texel's alpha
 * x the vertex alpha 0x80), since the lightmap pass draws on GS context 2, whose FRAME_2 masks the alpha byte
 * (FBMSK 0xFF000000, flipDisplayBuffers; round V2: the shine pass reads it as Ad). @p out: R, G, B, A.
 */
void GfxTerrainShade(const int base[4], const int lm[4], int out[4]);

/**
 * The wireframe of record @p rec as a line list (2 vertices per segment) in clip space, at most kGfxMaxWireVertices
 * (0 when GfxBoxesEnabled leaves out its kind):
 * a model's box (12 edges; green inside the view, yellow crossing it, orange crossing the guard band), a patch's
 * outline and its two middle iso-lines (half bright) evaluated on the surface (red: an 8 x 8 grid, green 6 x 6, blue
 * 4 x 4, magenta mixed; terrain_convert.py WIRE_PATCH reads these back). @return the number of vertices written
 */
int GfxRecordWireframe(const sGfxDrawList& list, const sGfxRecord& rec, sGfxVertex* out);

/**
 * Puts the draws in the order the PS2 sends them (cPS2DeferManager::bucketRecords / sortItems): draws with the same
 * draw state, textures and view share a bucket at the place of its first draw; buckets go in sDrawState::makeSortKey
 * order (layer, alpha-sort mode and key, VU program, texture ids), ties in the order the buckets were made.
 */
void GfxDrawListSortLikePs2(sGfxDrawList* list);

/** sDrawState::makeSortKey (render/bxps2deferman.cpp): the PS2 sends buckets in decreasing key order. */
unsigned int GfxPs2SortKey(const unsigned int* drawState);

/** A renderer back end: the software rasterizer (swbackend.h) or D3D11 in the game window (d3d11backend.h). */
class cGfxBackend {
public:
    virtual ~cGfxBackend() {}
    /**
     * Creates (or replaces) texture @p id: @p width x @p height RGBA8 texels (raw PS2 alpha), both powers of two,
     * then @p levels - 1 mip levels packed after it (level k: (width >> k) x (height >> k), at least 1 x 1). 3D draws
     * (model meshes, the terrain's base) sample level clamp(log2(w) + @p lodK, 0, levels - 1) at a pixel of clip w,
     * trilinear: the GS's LOD with TEX1 LCM 0, L 0, K = lodK * 16, MMIN 5 (TEXTURES.md §3). 2D draws take level 0.
     */
    virtual void CreateTexture(int id, int width, int height, const unsigned char* rgba, int levels, float lodK) = 0;
    virtual void DestroyTexture(int id) = 0;
    /** Starts frame @p list.mFrame; the back end may skip the frame's work (the software one rasterizes only frames
     *  it dumps). */
    virtual void BeginFrame(const sGfxDrawList& list) = 0;
    virtual void Draw(const sGfxDrawList& list) = 0;
    virtual void EndFrame(const sGfxDrawList& list) = 0;
    /**
     * The newest answer for depth read @p key (sGfxZSample::mKey): @p *visible pixels passed of @p *total read.
     * @return 1, or 0 when none has come back yet
     */
    virtual int ZSampleResult(const void* key, int* visible, int* total)
    {
        (void)key, (void)visible, (void)total;
        return 0;
    }
    /**
     * Texture @p id becomes a @p width x @p height render target (cleared to 0) that draws with sGfxDraw::mTarget ==
     * @p id draw into and others sample like any texture (round S7: the rider shadows). By default a blank texture.
     */
    virtual void CreateTarget(int id, int width, int height);
    /**
     * Texture @p id made from a texture pack's replacement file (@p dds: a DDS, else a PNG; @p size bytes) in place of
     * the converted texture of @p gsWidth x @p gsHeight (the GS size the UVs are normalised to; the file may be any
     * size) and LOD bias @p lodK. @return 1, or 0 when the back end cannot (the caller uploads the converted one)
     */
    virtual int CreateReplacement(int id, const unsigned char* file, unsigned int size, int dds, int gsWidth,
                                  int gsHeight, float lodK)
    {
        (void)id, (void)file, (void)size, (void)dds, (void)gsWidth, (void)gsHeight, (void)lodK;
        return 0;
    }
    /**
     * Round R2: 1 when the back end paces pictures to the display itself (vsync with a frame-latency waitable swap
     * chain): the pacer then waits for it (WaitDisplay) instead of keeping to the refresh rate by its own clock.
     */
    virtual int DisplayPaced() { return 0; }
    /**
     * Round R2: waits until the display can take a picture without Present blocking, or until host time @p untilNs
     * (HostMonotonicNs). @return 1 when it can (the back end keeps that until its next Present), 0 at @p untilNs
     */
    virtual int WaitDisplay(unsigned long long untilNs)
    {
        (void)untilNs;
        return 1;
    }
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
    virtual void CreateTexture(int id, int width, int height, const unsigned char* rgba, int levels, float lodK);
    virtual void DestroyTexture(int id);
    virtual void BeginFrame(const sGfxDrawList& list);
    virtual void Draw(const sGfxDrawList& list);
    virtual void EndFrame(const sGfxDrawList& list);
    virtual int ZSampleResult(const void* key, int* visible, int* total);
    virtual void CreateTarget(int id, int width, int height);
    virtual int DisplayPaced() { return mFirst->DisplayPaced(); }
    virtual int WaitDisplay(unsigned long long untilNs) { return mFirst->WaitDisplay(untilNs); }

private:
    cGfxBackend* mFirst;
    cGfxBackend* mSecond;
};

#endif /* HOST_GFX_GFXDRAW_H */
