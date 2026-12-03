// Host platform layer: plat/gfx, the PC renderer's front end (notes/port/PORT_LAYER.md P4; PLATFORM.md plat/gfx).
// Never compiled by the PS2 build.
//
// cPCGraphicsMan is what cGraphicsMan_construct makes on the host (SSX3_GFX=null keeps the null renderer). It keeps
// cNullGraphicsMan's game-visible state (screen 640 x 448, TV format, view / viewport stacks, texture ids, frame
// count) and turns each draw into back-end-neutral triangles (gfxdraw.h):
//   - textures are decoded to RGBA8 when the game adds them (texdecode.h) and handed to the back end;
//   - every draw slot transforms its vertices as the PS2 path does (the view times the viewport's screen matrix,
//     cPS2GraphicsMan::computeMatrices), packs colours like its GS packets, and records the render state that
//     cPS2DeferManager_writeStateChange would give the GS (gsPacket_addAlpha / addTest / addClamp / addZBuf);
//   - DrawFrame sorts the frame into the PS2's order (GfxDrawListSortLikePs2) and has the back end draw it.
// The back end: D3D11 in the game window on Windows (d3d11backend.h), the software rasterizer elsewhere or with
// SSX3_GFX=software (swbackend.h).
// Slots drawn so far (2D, P4a): RenderTriStrip, RenderIndexedTriList, DrawSprite, DrawRotatedSprite, DrawString3D(1).
// 3D records (round S1; notes/port/RENDERER3D.md): RenderModel culls as the PS2 does (ClipBoundBox against the net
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

struct tPatchRecord;

class cPCGraphicsMan : public cNullGraphicsMan {
public:
    enum {
        kMaxFrameViews = 64,        ///< view states interned per frame (cPS2DeferManager_findOrAddViewState)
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

    /** cPS2GraphicsMan::setTextureFunction: texture @p texId's TEX0.TFX (eGfxTexFunc; MODULATE when added). */
    void SetTextureFunction(int texId, int tfx);

    /** The patch hook (nullfactories.h): records a patch the patch manager queued (@p list >= 0) or counts a drop. */
    virtual int ClipBoundBox(const t4Vector& minp, const t4Vector& maxp, const t4Matrix& mat);
    virtual int GetOutCode(const t4Vector& point);
    static void PatchHook(void* ctx, const tPatchRecord* patch, const unsigned char* edgeLods,
                          const int* textureIds, int clip, int list);

protected:
    /** A sprite corner (GS SPRITE vertex): screen pixels, GS depth, UV. */
    struct sCorner {
        float mX, mY, mZ, mU, mV;
    };

    void uploadTexture(int id);
    t4Matrix screenWorld() const;
    int viewIndex(const t4Matrix& screenWorld);
    int scissorIndex();
    sGfxRenderState stateFor(int perspective);
    sGfxVertex* addDraw(int numVertices, int perspective);
    sGfxDraw* addStrip(const tBxVertex* src, int numVerts);
    int trailRibbon(tBxVertex** rings, int start, int count, int ia, int ib, float fa, float fb,
                    const sGfxRenderState& st, int farZ);
    void dynamicParticles(const void* emitter, int kind);
    void finishParticles(int reserved, int used);
    void addSprite(const sCorner& c0, const sCorner& c1, unsigned int rgba);
    template <class tChar> void drawString(cFont& font, float x, float y, const tChar* str, float xscale,
                                           float yscale, float iwidth, float iheight, const tARGB& colour,
                                           float depth);
    void traceFrame() const;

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
    int addMeshRecord(const unsigned int* words, const struct sGfxModelMesh* mesh, int c, const t4Matrix& object,
                      const unsigned char* colours, int uvMode, const t4Matrix* texMat);
    const unsigned char* litColours(const struct sGfxModelMesh* mesh, int c, const t4Matrix& normalMatrix,
                                    const t4Vector* lights);
    void charLightDump(const struct sGfxCharMesh* mesh, const t4Vector* l, const sGfxModelVertex* skinned,
                       const unsigned char* colours, const sGfxModelVertex* env);
    int addCharRecord(const struct sGfxCharMesh* mesh, int chunk, int envPass, const sGfxModelVertex* vertices,
                      const unsigned char* colours);

    void addModelBox(const tInstanceRecord* instance, const t4Matrix& bmat, float opacity, int clip, int flags);
    void sortWords(unsigned int program, unsigned int* words);
    void patchAdded(const tPatchRecord* patch, const unsigned char* edgeLods, int clip, int list);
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
    unsigned int mCharStamp;        ///< DrawCharModel calls: draw-state word 3 (the PS2's lighting packet address)
};

#endif /* HOST_GFX_PCGRAPHICSMAN_H */
