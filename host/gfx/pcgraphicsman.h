// Host platform layer: plat/gfx, the PC renderer's front end (docs/port/PORT_LAYER.md P4; PLATFORM.md plat/gfx).
// Never compiled by the PS2 build.
//
// cPCGraphicsMan is what cGraphicsMan_construct makes on the host (SSX3_GFX=null keeps the null renderer). It keeps
// cNullGraphicsMan's game-visible state (screen 640 x 448, TV format, view / viewport stacks, texture ids, frame
// count) and turns each draw into back-end-neutral triangles (gfxdraw.h):
//   - textures are decoded to RGBA8 when the game adds them (texdecode.h) and handed to the back end;
//   - every draw slot transforms its vertices as the PS2 path does (the view times the viewport's screen matrix,
//     cPS2GraphicsMan::computeMatrices), packs colours like its GS packets, and records the render state that
//     cPS2DeferManager::writeStateChange would give the GS (sGifPacket::addAlpha / addTest / addClamp / addZBuf);
//   - DrawFrame sorts the frame into the PS2's order (GfxDrawListSortLikePs2) and has the back end draw it.
// The back end: D3D11 in the game window on Windows (d3d11backend.h), the software rasterizer elsewhere or with
// SSX3_GFX=software (swbackend.h).
// Slots drawn so far (2D, P4a): RenderTriStrip, RenderIndexedTriList, DrawSprite, DrawRotatedSprite, DrawString3D(1).
// 3D records (round S1; docs/port/RENDERER3D.md): RenderModel culls as the PS2 does (ClipBoundBox against the net
// matrix, the guard-band retest) and records the instance; the patch manager's AddPatch records each queued patch.
// Each record carries the view it was drawn in (world -> clip) and the draw state the PS2 would sort it by. Round S2:
// a patch record also carries its grid (cPCBezierMan, bezierman.h) and the back ends fill it (base x lightmap in one
// pass); models draw no geometry yet. SSX3_GFX_BOXES adds wireframes, SSX3_GFX_TERRAIN=0 / SSX3_GFX_2D=0 leave out the
// terrain / the immediate draws (gfxdraw.h). SSX3_GFX_STATS=N logs the culled / drawn counts and the grid cache every
// N 3D frames; a dumped frame (SSX3_FRAME_DIR) gets DIR/frame_NNNNNN.txt with its views and records.
// Characters (round S4): MPF parts converted at ResolveCharModel (charcache.h), skinned on the CPU at DrawCharModel
// with the GenerateBlendedMatrices palette, lit by the irradiance quadratic, plus the environment pass. Particles,
// snow, trails, grid meshes, shadows and render targets stay null (P7).
#ifndef HOST_GFX_PCGRAPHICSMAN_H
#define HOST_GFX_PCGRAPHICSMAN_H

#include "nullgraphicsman.h"
#include "gfxdraw.h"

struct sGfxTexSource;

struct tPatchRecord;
struct cHalo;

struct cFogParticleMan;

class cPCGraphicsMan : public cNullGraphicsMan {
public:
    enum {
        kMaxFrameViews = 64,        ///< view states interned per frame (cPS2DeferManager::findOrAddViewState)
        kMaxFrameScissors = 32      ///< scissor rectangles per frame (5 bits of draw-state word 2)
    };

    cPCGraphicsMan();
    virtual ~cPCGraphicsMan();

    virtual void Init();
    virtual void DrawFrame();

    // textures: decoded at load
    virtual int AddTexture(const SHAPE* shape, const char* name, int lockType, int copyMem, int bindId);
    virtual int AddTexture1(const char* data, const char* name, unsigned int width, unsigned int height,
                            unsigned int mipmaps, int texelType, int clutType, const char* clut, int lockType,
                            int copyMem, int bindId);
    virtual void SetNewTextureData(int texId, const SHAPE* shape, int copyMem);
    virtual void SetNewTextureData1(int texId, const char* data, unsigned int width, unsigned int height,
                                    unsigned int mipmaps, int texelType, int clutType, const char* clut, int copyMem);
    virtual void RemoveTexture(int texId);
    virtual void RemoveScreenGrabTexture(tScreenGrabHandle& handle);

    // drawing
    virtual void RenderTriStrip(int numVerts, tBxVertex* src, int isStatic);
    // effects (round S6: ribbons.cpp, particles.cpp, gridmesh.cpp)
    virtual void RenderMultipleBoardTrails(BoardTrailInfoT* trails, int numTrails);
    virtual void RenderBoardWake(tBoardWakeVertex** verts, int numSegmentsWide, int startIndex, int numIndices,
                                 int stripLength, float alphaMultiplier, float alphaDelta);
    virtual void RenderParticleEmitter(const tParticleEmitter& emitter);
    virtual void RenderDynamicParticleEmitter(const cDynamicEmitter* emitter);
    virtual void RenderDynamicParticleEmitter1(const cDynamicColourEmitter* emitter);
    // round S9: the snow box (chain 5, particles.cpp) and GS lines (lines.cpp)
    virtual void RenderSnowBoxFlakes(const tSnowBoxData& snowBox);
    virtual void RenderSnowBoxFluffs(const tSnowBoxData& snowBox);
    using cNullGraphicsMan::RenderLineStrip;
    virtual void RenderLineStrip(int numVerts, const tBxVertex* verts, int isStatic);
    virtual void RenderSpline(const t4Matrix& bezMat, const tARGB& col, int numPoints);
    virtual cGridMesh* CreateGridMesh(int width, int height, int memtype);
    void renderGridMesh(const float* pos, const float* uv, const unsigned char* rgba, int width, int height,
                        const t4Matrix* meshMatrix, int texId, const t4Matrix* texMatrix);
    virtual void RenderIndexedTriList(int numTris, int numVerts, const unsigned char* indices, const t3Vector* p,
                                      const t2Vector* uv, const tARGB* colour, const t3Vector& offset);
    virtual void DrawSprite(const t4Vector& pos, const t2Vector& halfSize, const t2Vector& uv0, const t2Vector& uv1,
                            const tARGB& colour);
    virtual void DrawRotatedSprite(const t4Vector& pos, const t2Vector& halfSize, const t2Vector& uv0,
                                   const t2Vector& uv1, const tARGB& colour, float rotationRads, int numPass);
    virtual void DrawString3D(cFont& font, float x, float y, const char* str, float xscale, float yscale,
                              float iwidth, float iheight, const tARGB& colour, float depth);
    virtual void DrawString3D1(cFont& font, float x, float y, const unsigned short* str, float xscale, float yscale,
                               float iwidth, float iheight, const tARGB& colour, float depth);

    // 3D records
    virtual void RenderModel(const tInstanceRecord* instance, const tMaterialBlockRecord* material,
                             const t4Matrix& bmat, float opacity, const t4Matrix* animMats, const t4Matrix* texMat,
                             int flags);
    virtual void RenderModel(const tInstanceRecord* obj, const t4Matrix* animMats, const t4Matrix* texMat,
                             int renderFlags);
    void quadTest(const tInstanceRecord* instance);
    virtual void GetMeshQuad(const tInstanceRecord* instance, int mesh, t3Vector* vert, t2Vector* uv, tARGB* rgb);

    // characters (round S4)
    virtual void ResolveCharModel(tMdfModelHeader* inModel, char* modelData, int* partBoneOffset,
                                  int& numBlendedMats, tMdfBlendedMatrix* blendedMats, float* morphWeights);
    virtual void PurgeCharModel(tMdfModelHeader* model);
    virtual void PurgeCharModels();
    virtual void DrawCharModel(const tMdfModelHeader* header, const char* data, float scale, int additive,
                               int cheatCharId);

    // rider shadows (round S7, shadows.cpp): the locked textures as render targets, the terrain's projectors
    virtual int AddLockedFrameTexture(int width, int height, int texelType);
    virtual bool RestoreFrameLock();
    virtual void ShadowClearLockTexture(int texId, const tARGB& clearCol);
    virtual void SetShadowCharMatrices(const t4Matrix& sproj, const t4Vector& sscale, const t4Vector& strans);
    virtual void DrawCharShadowModel(const tMdfModelHeader* model, const char* data, const tARGB& shadowCol);
    virtual void AddProjectiveTexture(const t4Vector& pos, const t4Matrix& clipMat, const t4Matrix& projMat,
                                      float intensity, int texId);

    // full-screen passes (round S7, fullscreen.cpp): depth fog, light glow, screen tint, the lens flares' depth test
    virtual void UpdateFullScreenEffects(int view);
    virtual void RenderFullScreenEffects(int view);
    static int ZSampleHook(void* ctx, cHalo* halo, float* visibility);
    /** cPS2GraphicsMan::setTextureFunction: texture @p texId's TEX0.TFX (eGfxTexFunc; MODULATE when added). */
    void SetTextureFunction(int texId, int tfx);

    /** The patch hook (nullfactories.h): records a patch the patch manager queued (@p list >= 0) or counts a drop. */
    virtual int ClipBoundBox(const t4vect& minp, const t4vect& maxp, const t4Matrix& mat);
    virtual int GetOutCode(const t4Vector& point);
    static void PatchHook(void* ctx, const tPatchRecord* patch, const unsigned char* edgeLods,
                          const int* textureIds, int clip, int list);
    /** Round F2 (GfxSunPlace): the sun of halo @p key placed at @p world this frame, through the current 3D view. */
    void sunPlace(const void* key, const float world[4]);
    /** Round F2: the world mark of the sun @p key placed this frame (sunPlace), or 0. */
    const sGfxWorldMark* sunMark(const void* key) const;
    static cPCGraphicsMan* sSunMan;    ///< round F2: the renderer the sun hooks reach (0: the null one)
    /** Round F2: the frame being built (sGfxDrawList::mFrame). */
    int frameCount() const { return mList.mFrame; }
    /** Round H8: the frame's list being built (pc/ui takes its text's draws back out: GfxUiTextTake, uipass.h). */
    sGfxDrawList& frameList() { return mList; }
    /**
     * Round TH (pc/tracks/thumbs.cpp: a thumbnail's name in the front end's font): texture @p id's level 0 as RGBA8
     * (malloc'd; free() it), @p w x @p h its power-of-two size with the texels at the top left (GfxDecodeTexture, as
     * uploadTexture decodes it). @return 0 for no such texture
     */
    unsigned char* textureRgba(int id, int* w, int* h);

    t4Matrix immediateView() const { return screenWorld(); }   ///< round ACTRAIL (GfxRibbonEye)

protected:
    /** A sprite corner (GS SPRITE vertex): screen pixels, GS depth, UV. */
    struct sCorner {
        float mX, mY, mZ, mU, mV;
    };

    void uploadTexture(int id);
    int replaceTexture(int id, const sGfxTexSource& src, int pw, int ph, float lodK);
    void classifyOverlay();
    void logOverlay(int numItems);
    void wideParts(int numItems);
    void extendEdges();
    void stretchSpots();
    void menuFrame();
    void placePieces();
    void sliceDraw(int index, const float* cuts, const unsigned char* edges, int pieces);
    void pauseFrame();
    void seamDraw(int index, const float* seams, const unsigned char* edges, int numSeams);
    t4Matrix screenWorld() const;
    int viewIndex(const t4Matrix& screenWorld);
    int scissorIndex();
    sGfxRenderState stateFor(int perspective);
    sGfxVertex* addDraw(int numVertices, int perspective);
    void tagProj(const t4Matrix& screenWorld, int firstDraw);
    sGfxDraw* addStrip(const tBxVertex* src, int numVerts);
    // Round K1, the button prompts (prompts.cpp): the swap at RenderTriStrip, the families' atlases.
    int promptStrip(const tBxVertex* src, int numVerts);
    int promptAtlas(int family);
    int promptTexture(const char* name, int width, int height, const unsigned char* rgba);
    friend int GfxPromptHasInput(int family, int device, int input);   // round K3: loads the family's atlas
    int trailRibbon(tBxVertex** rings, int start, int count, int ia, int ib, float fa, float fb,
                    const sGfxRenderState& st, int farZ);
    void dynamicParticles(const void* emitter, int kind);
    void fxDynamic(const void* emitter, int kind, const void* colours, float focalX, float focalY, int maxVertices);
    void finishParticles(int reserved, int used);
    void snowBox(const tSnowBoxData& box, int fluffs);
    /** Round S9: the fog-volume sprites (GfxSetFogHooks; particles.cpp). */
    struct sFogSprite {
        float mX, mY, mZ, mW;       ///< the point through screenWorld (pixels x w, GS depth x w)
        float mHalfX, mHalfY;       ///< size x the screen focal lengths (pixels x w)
        unsigned char mRgba[4];     ///< colour x 128, alpha x 128 (the PS2's GS units)
    };
    enum { kMaxFogSprites = 256 };  ///< cPS2FogParticleMan's mSprites[256] (retail has no bound check)
    sFogSprite mFogSprites[kMaxFogSprites];
    t4Matrix mFogScreenWorld;       ///< round FX1: the projection the last fogAdd used (tagProj)
    static void FogAddHook(void* ctx, cFogParticleMan* man, void* instances, int count, int clip);
    static void FogRenderHook(void* ctx, cFogParticleMan* man);
    void fogAdd(cFogParticleMan* man, void* instances, int count);
    void fogRender(cFogParticleMan* man);
    int addLines(const void* verts, int n, int flat, int noBlend);
    void addSprite(const sCorner& c0, const sCorner& c1, unsigned int rgba);
    template <class tChar> void drawString(cFont& font, float x, float y, const tChar* str, float xscale,
                                           float yscale, float iwidth, float iheight, const tARGB& colour,
                                           float depth);
    void traceFrame() const;
    /** One view's full-screen effect settings (cPS2GraphicsMan's per-view entries at 0x5930 .. 0x6CF0). */
    struct sFxView {
        float mFogNear, mFogFar;    ///< the depth fog (copyDepthFog): view distances where it starts and is full
        int mFogMode;               ///< 0 linear, 1 exp, 2 exp2 (cDepthFog_m_Exponent)
        float mFogDensity;
        float mFogColour[4];        ///< a, r, g, b (0..1)
        float mTint[6];             ///< the screen tint (copyScreenTint): colour r, g, b, fill r, g, b
        float mGlow[7];             ///< the light glow (copyLightGlow): min, mod, copy, src scale, dst scale, tex 2, 3
        t4Matrix mScreen;           ///< RenderFullScreenEffects: the view's screen matrix (mViewScreenMatrix)
        int mScissor[4];            ///< ... and its scissor (mViewScissor)
    };
    void copyFxSettings(int view);
    void queuePasses();
    int fogPass(int view, sGfxPass* pass);
    int glowPass(int view, sGfxPass* pass);
    int tintPass(int view, sGfxPass* pass);
    int zSample(cHalo* halo, float* visibility);
    int zAnswer(const void* key, int* visible, int* total);
    sFxView mFxViews[2];
    int mFxNumViews;                ///< cPS2GraphicsMan::mNumViews: the views the passes run for

    // rider shadows (shadows.cpp)
    enum { kMaxTargets = 16, kMaxProjectors = 16, kMaxProjectorsPerView = 8, kMaxShadowVerts = 65536 };
    /** A locked frame texture (AddLockedFrameTexture): a back-end render target. */
    struct sTarget {
        int mTexture, mWidth, mHeight;
    };
    /** One lock's work on its target this frame: the clear, then the silhouettes (mShadowVerts). */
    struct sShadowBatch {
        int mTexture;
        int mClear;                 ///< ShadowClearLockTexture was called
        unsigned char mClearColour[4];
        int mFirst, mCount;         ///< in mShadowVerts
    };
    /** AddProjectiveTexture: a texture projected onto the terrain (cPS2GraphicsMan's tProjTexInfo). */
    struct sProjector {
        float mClip[4][4];          ///< world -> the projector's clip volume (row vectors): the hit test
        float mUv[4][4];            ///< world -> texture UV (xy)
        float mIntensity;
        int mTexture;
        int mView;                  ///< the list view it was added in (ClearProjTextures runs per game view)
    };
    void queueShadows();
    int shinePass(const sGfxDraw& draw, const sGfxRecord& rec);
    const sTarget* target(int texId) const;
    sShadowBatch* shadowBatch();
    sTarget mTargets[kMaxTargets];
    int mNumTargets;
    sShadowBatch mShadowBatches[kMaxTargets];
    int mNumShadowBatches;
    int mShadowOpen;                ///< the batch of the current lock, or -1
    sGfxVertex* mShadowVerts;       ///< this frame's silhouette triangles, in their target's clip space
    int mNumShadowVerts;
    t4Matrix mShadowProj;           ///< SetShadowCharMatrices: world -> the shadow's clip space (row vectors) ...
    t4Vector mShadowScale;          ///< ... then x scale + trans: GS pixels centred on 2048 (the lock's XYOFFSET)
    t4Vector mShadowTrans;
    sProjector mProjectors[kMaxProjectors];
    int mNumProjectors;
    int mFxLog;                     ///< SSX3_FX_LOG=N: log the passes' settings every N frames, 0 = off
    int mUiLog;                     ///< SSX3_UI_LOG=N: log the 2D groups every N frames (overlay.cpp), 0 = off

    /** Per-frame 3D counts (SSX3_GFX_STATS). */
    struct s3dStats {
        int mFrames;                ///< frames with a RenderModel or AddPatch call (3D frames)
        int mModelCalls;            ///< RenderModel calls
        int mModelSkipped;          ///< returned before the cull: meshes disabled or opacity 0
        int mModelOutside;          ///< culled: GM_CLIPCODE_OUTSIDE against the net matrix
        int mModelCrossing;         ///< drawn, crossing the view (of which mModelGuard cross the guard band)
        int mModelGuard;
        int mModelInside;           ///< drawn, inside the view (or not tested: flags 0x400)
        int mPatches[4];            ///< AddPatch: queued 4 x 4, 6 x 6, 8 x 8, mixed
        int mPatchDropped;          ///< AddPatch: dropped by a full queue
        int mPatchCrossing;         ///< AddPatch with clip 1 (from the frustum's crossing list)
        int mClip[3];               ///< ClipBoundBox results from every caller: inside, outside, crossing
        int mOutCodeCalls, mOutCodeOff; ///< GetOutCode calls, and how many were off screen (a non-zero code)
        int mModelLit;              ///< drawn instances flagged real-time lit (0x4000: the irradiance quadratic)
        int mModelNoMesh;           ///< RenderModel calls whose model could not be converted
        int mModelNoColours;        ///< drawn without prelit colours (no DMA data, or the chains did not match)
        int mMeshRecords;           ///< mesh context draws queued (both passes of a translucent one)
        int mMeshTriangles;
        int mTexgenOther;           ///< contexts with a pass-1 texgen mode other than 0 / 2 (drawn with their UVs)
        int mPass2Records;          ///< round V1: pass-2 records of split contexts (context 2, m_texid[1])
        int mPass2Reflect;          ///< ... of them with the reflection texgen (model flag 2: the normal array)
        int mPass2Colours;          ///< ... of those, the normal array an unlit instance's colours
        int mPass2Other;            ///< split contexts with a pass-2 texgen mode other than 0 / 0x100 (not drawn)
        int mPass2NoTexture;        ///< split contexts without m_texid[1] (not drawn)
        int mPass2Visible;          ///< pass-2 records whose ALPHA_2 changes the frame (not mode 3, Cd)
        int mShinePasses;           ///< round V1: the terrain's shine passes (patch flags 0x600000; shadows.cpp)
        int mMeshQuads, mMeshQuadsFailed;   ///< GetMeshQuad calls, and those without a converted mesh
        int mCharCalls;             ///< DrawCharModel calls
        int mCharNoMesh;            ///< calls whose part could not be converted
        int mCharRecords, mCharEnvRecords;  ///< chunk records queued: main pass, environment pass
        int mCharVertices, mCharTriangles;  ///< skinned vertices, main-pass triangles
        int mCharShortPalette;      ///< calls whose part uses palette entries the last GenerateBlendedMatrices left out
        double mCharMs;             ///< DrawCharModel's CPU time (skinning, lighting, records)
        int mTrails, mTrailTris;    ///< board trails drawn (once per RenderMultipleBoardTrails), their triangles
        int mWakes, mWakeTris;      ///< RenderBoardWake calls drawn, their triangles
        int mEmitters[4];           ///< particle slots drawn: static, dynamic, dynamic colour, snow box
        int mParticles, mParticleQuads; ///< particles generated, quads queued (blur copies included)
        int mGridMeshes, mGridTris; ///< cPCGridMesh renders, their triangles
        int mLineStrips;            ///< RenderLineStrip calls drawn (splines, debug lines)
        int mFogSprites;            ///< fog-volume sprites drawn (cFogParticleMan)
        double mEffectMs;           ///< the effect slots' CPU time
    };
    /** What a dumped frame's camera file says about one 3D view. */
    struct sFrameCamera {
        t4Matrix mView;             ///< world -> camera (the game's SetView1 matrix)
        tRect mWindow;
        float mFov, mMinZ, mMaxZ, mZBias;
        int mOrthographic;
        t4Matrix mNet, mScreenWorld, mGuard; ///< the derived matrices, for checks against the PS2 formulas
        sProjection mProj;
    };

    int recordView();
    sGfxRecord* addRecord(const unsigned int* words);
    const unsigned int* presetWords(int k);
    int depthKey(const t4Vector& p);
    void setDepth(int z);
    /** addMeshRecord's @c pass2 bits (round V1): GS context 2; mode 8 reads the colours as the normal array. */
    enum { kPass2 = 1, kPass2Colours = 2 };
    int addMeshRecord(const unsigned int* words, const struct sGfxModelMesh* mesh, int c, const t4Matrix& object,
                      const unsigned char* colours, int uvMode, const t4Matrix* texMat, int pass2 = 0);
    int addMeshPass2(const unsigned int* words, const struct sGfxModelMesh* mesh, int c, const t4Matrix& object,
                     const unsigned char* colours, int ctxFlags, const t4Matrix* texMat);
    const unsigned char* litColours(const struct sGfxModelMesh* mesh, int c, const t4Matrix& normalMatrix,
                                    const t4vect* lights);
    void charLightDump(const struct sGfxCharMesh* mesh, const t4vect* l, const sGfxModelVertex* skinned,
                       const unsigned char* colours, const sGfxModelVertex* env);
    int addCharRecord(const struct sGfxCharMesh* mesh, int chunk, int envPass, const sGfxModelVertex* vertices,
                      const unsigned char* colours);

    void addModelBox(const tInstanceRecord* instance, const t4Matrix& bmat, float opacity, int clip, int flags);
    void sortWords(unsigned int program, unsigned int* words);
    void patchAdded(const tPatchRecord* patch, const unsigned char* edgeLods, int clip, int list);

    // round G1: the snow sparkles (sparkles.cpp)
    enum { kMaxSparkle8x8 = 50, kMaxSparkleMixed = 75 };    ///< the PS2's 8 x 8 and mixed list sizes
    const tPatchRecord* mSparkle8x8[kMaxSparkle8x8];        ///< the queued 8 x 8 patches, in AddPatch order
    const tPatchRecord* mSparkleMixed[kMaxSparkleMixed];    ///< the queued mixed patches with an 8 x 8 edge
    int mNumSparkle8x8, mNumSparkleMixed;
    static void PatchDrawHook(void* ctx);
    void sparkleQueue(const tPatchRecord* patch, const unsigned char* edgeLods, int list);
    void snowSparkles();
    int sparklePatch(const tPatchRecord* patch, const t4Matrix& sparkle, const t4Matrix& screen, sGfxVertex* out,
                     int room);
    void endFrameStats();
    void writeFrameFile() const;

    sGfxDrawList mList;             ///< this frame's draws (host heap)
    cGfxBackend* mBackend;
    const char* mBackendName;       ///< "D3D11" or "software" (SSX3_GFX)
    unsigned char mTexFunc[kMaxTextures];
    t4Matrix mFrameViews[kMaxFrameViews];
    int mNumFrameViews;
    int mFrameScissors[kMaxFrameScissors][4];
    int mNumFrameScissors;
    int mTraceFrame;                ///< SSX3_GFX_TRACE: the frame whose draw list is logged, else -1
    s3dStats mStats;                ///< since the last SSX3_GFX_STATS line
    int mStatsEvery;                ///< SSX3_GFX_STATS: 3D frames per line, 0 = off
    int mFrameHas3D;                ///< a RenderModel or AddPatch call this frame
    sFrameCamera mFrameCameras[kMaxFrameViews];  ///< per entry of mList.mViews (the first kMaxFrameViews)
    const char* mFrameDir;          ///< SSX3_FRAME_DIR: camera / record files beside the dumped frames
    int mFrameEvery;                ///< SSX3_FRAME_EVERY
    unsigned int mPresets[3][4];    ///< cPS2DeferManager's preset draw states, words 0-3 (presetWords)
    int mPresetsBuilt;
    float mTexLodK[kMaxTextures];               ///< per texture: the GS LOD bias K / 16 (AddTexture's centerx rule)
    int mTexUploads, mTexChains, mTexNoChain;   ///< textures uploaded; with PS2 mip levels; mipmapped, level 0 only
    int mTexReplaced;                           ///< of those, made from the texture pack (texpack.h)
    double mTexReplacedBytes;                   ///< and the replacement files' bytes
    unsigned int mCharStamp;        ///< DrawCharModel calls: draw-state word 3 (the PS2's lighting packet address)
    const void* mRecordOwner;       ///< round F1: the instance (RenderModel) or character data (DrawCharModel) drawing
    int mRecordAtEye;               ///< round J1: RenderModel draws the sky (sGfxRecord::mAtEye; FP2: at every fps)
};

#endif /* HOST_GFX_PCGRAPHICSMAN_H */
