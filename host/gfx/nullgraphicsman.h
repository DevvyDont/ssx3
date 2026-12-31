// Host platform layer: plat/gfx, the null renderer (docs/port/PLATFORM.md plat/gfx; docs/port/PORT_LAYER.md P2).
//
// cNullGraphicsMan replaces cPS2GraphicsMan at EA's factory seam (cGraphicsMan_construct, host/replaced_functions.txt):
// game code reaches the renderer through cGraphicsMan's virtual slots (real virtual calls on the host:
// docs/port/VTABLES_HOST.md), so a class that implements every slot without touching the GS / GIF / VIF / DMA takes
// the PS2 renderer's place. It keeps the state the game reads back (screen size, display mode and TV format, view and
// viewport stacks, texture ids and sizes, the frame counter) and draws nothing. The D3D11 renderer (round P3 and
// later) derives from it and overrides the drawing slots; the state here is what it starts from.
//
// The slots the boot to the FE title calls (SSX3_GFX_LOG=1, 45 s, 2661 frames; round P2), i.e. what P4's 2D needs:
//   per frame  RenderTriStrip ~90 (4-vertex quads: the FE's sprites and panels), RenderIndexedTriList ~5,
//              getCurrentFrameCount ~4.5, DrawString3D1 ~2 (wide strings), Push/PopViewport + Push/PopView + SetView1
//              ~1.9, SetViewportOrthographic 1 (0, 0, 640, 480, 0, 1, safe zone 1), SetViewportPerspective 0.9
//              (0.785, 5, 5000), IsRenderReady 1, DrawFrame 1
//   one-off    Init, SetTVDisplayFormat(0), InitTextures(0x100) x3, AddTexture x64 (SHAPE records), AddTexture1 x2
//              (the font: 512x256 INDEX4 + CLUT), PlatformUploadTextures x3, PlatformPurgeTextures, RemoveTexture x2,
//              SetScreenOffset(0, 0), FlushRenderer / IsRenderIdle x5, and ~30 frames of the load icon
//              (SetScreenClearColour, GetScreenWidth / Height, SetViewportWindow, DrawSprite)
//
// The game's declarations are seen as the game's host units see them (host_compile.py: -DSKIP_ASM -DHOST).
// The PS2 build never compiles host/ (configure.py globs only src/ and asm/).
#ifndef HOST_GFX_NULLGRAPHICSMAN_H
#define HOST_GFX_NULLGRAPHICSMAN_H

#ifndef SKIP_ASM
#define SKIP_ASM 1
#endif
#ifndef HOST
#define HOST 1
#endif
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "render/graphicsman.h"
#include "render/ps2graphicsman.h"      // tTVDisplayFormat, GMDisplayFormat (the PS2 class itself is not used)
#include "render/ps2gridmesh.h"
#include "render/irradiance.h"
#include "ealib/shape.h"
#include "visualfx/transitionman.h"
#include "render/2drender.h"
#include "render/playerlights.h"
#include "ui/uithing.h"
#include "bx/math3d.h"
#pragma clang diagnostic pop

#include "gfxslots.h"

// ---- the null grid mesh -----------------------------------------------------------------------------------------

/**
 * The game-heap bytes of a @p width x @p height PC grid mesh (gridmesh.cpp: the object, its float grid and colours);
 * the null back end allocates the same (round N0E).
 */
int GfxGridMeshBytes(int width, int height);

/**
 * cNullGridMesh: the null twin of cPS2GridMesh (flags, flexible bridges), made by cNullGraphicsMan::CreateGridMesh.
 * The PS2 mesh builds VIF / GIF strips from the vertices it is given; this one keeps nothing and draws nothing.
 * TODO(plat/gfx): the D3D11 renderer's grid mesh keeps the vertices in a dynamic vertex buffer.
 */
class cNullGridMesh : public cGridMesh {
public:
    cNullGridMesh(int width, int height) : mWidth(width), mHeight(height) {}
    virtual ~cNullGridMesh() {}
    virtual int IsOk() { return 1; }
    virtual void Update(t3Vector* verts) { (void)verts; }
    virtual void Update(t2Vector* uvs) { (void)uvs; }
    virtual void Update(t3Vector* verts, tARGB* colours) { (void)verts, (void)colours; }
    virtual void Update(float* verts, float* colors, float* uvs) { (void)verts, (void)colors, (void)uvs; }
    virtual void Render(const t4Matrix* meshMatrix, const tMaterialBlockRecord* materialBlock,
                        const t4Matrix* texMatrix)
    {
        (void)meshMatrix, (void)materialBlock, (void)texMatrix;
    }
    virtual void Render(const t4Matrix* meshMatrix, int texId, const t4Matrix* texMatrix)
    {
        (void)meshMatrix, (void)texId, (void)texMatrix;
    }

protected:
    int mWidth;     ///< vertices per row
    int mHeight;    ///< rows
};

// ---- the null renderer ------------------------------------------------------------------------------------------

/**
 * Round LODGE1: whose a new texture id is: 1 a co-op world's, 0 the menus' after one, -1 (the default) no matter. The
 * game's state holds ids, and a co-op rider's own snapshot goes back into a later load of its world (pc/net/snapjoin):
 * the world takes the lowest free id from kWorldTexture up, so every load of it gives the same ones; the menus and
 * what only draws (the new look, grabs, the prompts) take those below, then the highest.
 */
extern volatile int GfxTextureSide;

struct sGfxWorldTex {                ///< a co-op world's texture: what it is, not where
    char name[8];
    unsigned short w, h;
    signed char format, used;
};
enum { kGfxWorldTexIds = 2000 };       // cNullGraphicsMan::kMaxTextures
/** The co-op world's textures by id (@p out: kGfxWorldTexIds of them). @return how many */
int GfxTextureTable(sGfxWorldTex* out);

/**
 * cNullGraphicsMan: every cGraphicsMan slot, no output. Slots the PS2 class leaves to the base (the screen offset,
 * the active draw state, DeformMeshMatrix, the global buffers ...) run the game's base bodies.
 */
class cNullGraphicsMan : public cGraphicsMan {
public:
    enum {
        kScreenWidth = 640,             ///< the PS2 frame buffer (NTSC, field mode): the FE lays out on 640 x 448
        kScreenHeight = 448,
        kMaxTextures = 2000,            ///< cTextureMan's id space (kMaxTextures)
        kFirstNonBindTexture = 1500,    ///< ids below are chosen by the caller (bind ids), above allocated
        kWorldTexture = 1650,           ///< round LODGE1: a co-op world's from here (GfxTextureSide)
        kViewStackDepth = 16,
        kViewportStackDepth = 8,
    };

    cNullGraphicsMan();
    virtual ~cNullGraphicsMan();

    // display
    virtual void Init();
    virtual void Purge();
    virtual bool SetDisplayMode1(int idx);
    virtual int GetDisplayMode1();
    virtual const char* GetDisplayModeName(int mode);
    virtual int GetNumDisplayModes();
    virtual void SetDTV(bool enable);
    virtual bool GetDTV() const;
    virtual unsigned int GetScreenWidth();
    virtual unsigned int GetScreenHeight();
    virtual void SetScreenOffset(int xoffset, int yoffset);
    virtual int GetScreenXOffset();
    virtual int GetScreenYOffset();
    virtual void SetScreenClearColour(const tRGB& col);
    virtual void SetAIUpdatesPerRender(int aiUpdatesPerRender);
    virtual bool IsRenderReady();
    virtual bool IsRenderIdle();
    virtual void FlushRenderer();
    virtual void DrawFrame();
    virtual void SetTVDisplayFormat(int df);
    virtual void SetTVDisplayFormat1(const tTVDisplayFormat& tvdf);
    virtual const tTVDisplayFormat* GetTVDisplayFormat();

    // viewport and view
    virtual void PushViewport();
    virtual void PopViewport();
    virtual void SetViewportWindow(float x, float y, float w, float h, int applyScreenOffset);
    virtual void SetViewportWindow1(const tRect& rect, int applyScreenOffset);
    virtual void SetViewportPerspective(float fov, float minz, float maxz);
    virtual void SetViewportOrthographic(float x, float y, float w, float h, float minz, float maxz,
                                         int adjustForSafeZone, int scaleForFE);
    virtual void SetViewportZBias(float worldBias, const t4Vector& wpos);
    virtual tRect GetViewportWindow();
    virtual float GetViewportFOV();
    virtual void GetViewportPerspective(float& fov, float& minz, float& maxz);
    virtual void PushView();
    virtual void PopView();
    virtual void SetView(float pitch, float heading, float roll, const t4Vector& pos);
    virtual void SetView1(const t4Matrix& m);
    virtual const t4Matrix* GetView();
    virtual void AppendView(const t4Matrix& m);
    virtual void IdentityView();
    virtual void TranslateView(const t4Vector& pos);
    virtual void RotateView(float angle, const t4Vector& axis);
    virtual t4Matrix GetNetMatrix();
    virtual int GetOutCode(const t4Vector& point);
    virtual t4Vector GetScreenCoord(const t4Vector& point);
    virtual int ClipBoundBox(const t4vect& minp, const t4vect& maxp, const t4Matrix& mat);
    virtual void DeformMeshMatrix(t4Matrix& mat);

    // textures
    virtual void InitTextures(int memtype);
    virtual void SetTextureMemType(int memType);
    virtual int AddTexture(const SHAPE* shape, const char* name, int lockType, int copyMem, int bindId);
    virtual int AddTexture1(const char* data, const char* name, unsigned int width, unsigned int height,
                            unsigned int mipmaps, int texelType, int clutType, const char* clut, int lockType,
                            int copyMem, int bindId);
    virtual void SetNewTextureData(int texId, const SHAPE* shape, int copyMem);
    virtual void SetNewTextureData1(int texId, const char* data, unsigned int width, unsigned int height,
                                    unsigned int mipmaps, int texelType, int clutType, const char* clut, int copyMem);
    virtual void RemoveTexture(int texId);
    virtual bool IsValidTexture(int texId);
    virtual int AddLockedFrameTexture(int width, int height, int texelType);
    virtual bool LockFrameToTexture(int texId, int safeZone);
    virtual bool RestoreFrameLock();
    virtual void ShadowClearLockTexture(int texId, const tARGB& clearCol);
    virtual int GetTextureWidth(int texId);
    virtual int GetTextureHeight(int texId);
    virtual tARGB GetTexel(unsigned int texId, float u, float v, int filter);
    virtual void CreateScreenGrabTexture(tScreenGrabHandle& handle, unsigned int width, unsigned int height);
    virtual void RemoveScreenGrabTexture(tScreenGrabHandle& handle);
    virtual void TakeScreenGrab(const tScreenGrabHandle& handle);
    virtual void PlatformPurgeTextures();
    virtual void PlatformUploadTextures();

    // render state
    virtual void SetActiveDrawState(const sDrawState& drawState);
    virtual void ForceActiveDrawState(const sDrawState& drawState);
    virtual const sDrawState* ActiveDrawState() const;
    virtual void SetActiveTexture(int texId, unsigned int contextId);
    virtual void ClearProjTextures();
    virtual void AddProjectiveTexture(const t4Vector& pos, const t4Matrix& clipMat, const t4Matrix& projMat,
                                      float intensity, int texId);
    virtual void SetLightMats(void* lightMats);
    virtual void SetIrradiance(const tIrradianceInfo& irradiance, bool ignored);
    virtual void* GetIrradiance();
    virtual void SetShinyBoarder(bool state);
    virtual void SetLensFXCallBack(void* callback, void* param);

    // drawing
    virtual void RenderTriStrip(int numVerts, tBxVertex* src, int isStatic);
    virtual void RenderIndexedTriList(int numTris, int numVerts, const unsigned char* indices, const t3Vector* p,
                                      const t2Vector* uv, const tARGB* colour, const t3Vector& offset);
    virtual void RenderLineStrip(int numVerts, const tBxVertex* verts, int isStatic);
    virtual void RenderLineStrip(int numVerts, char* packedOffsets, float scale);
    virtual void RenderSpline(const t4Matrix& bezMat, const tARGB& col, int numPoints);
    virtual cGridMesh* CreateGridMesh(int width, int height, int memtype);
    virtual void DeleteGridMesh(cGridMesh* mesh);
    virtual void DrawSprite(const t4Vector& pos, const t2Vector& halfSize, const t2Vector& uv0, const t2Vector& uv1,
                            const tARGB& colour);
    virtual void DrawRotatedSprite(const t4Vector& pos, const t2Vector& halfSize, const t2Vector& uv0,
                                   const t2Vector& uv1, const tARGB& colour, float rotationRads, int numPass);
    virtual void DrawString3D(cFont& font, float x, float y, const char* str, float xscale, float yscale,
                              float iwidth, float iheight, const tARGB& colour, float depth);
    virtual void DrawString3D1(cFont& font, float x, float y, const unsigned short* str, float xscale, float yscale,
                               float iwidth, float iheight, const tARGB& colour, float depth);
    virtual void RenderParticleEmitter(const tParticleEmitter& emitter);
    virtual void RenderDynamicParticleEmitter(const cDynamicEmitter* emitter);
    virtual void RenderDynamicParticleEmitter1(const cDynamicColourEmitter* emitter);
    virtual void RenderSnowBoxFlakes(const tSnowBoxData& snowBox);
    virtual void RenderSnowBoxFluffs(const tSnowBoxData& snowBox);
    virtual void DrawSphere(t4Vector* pos, float* col, float radius, int segs);
    virtual void RenderBoardTrail(const t3Vector& l2wOffset, void* verts, unsigned short* topIndices,
                                  int numTopIndices, unsigned short* troughIndices, int numTroughIndices,
                                  unsigned short* sliceIndices, int numSliceIndices);
    virtual void RenderMultipleBoardTrails(BoardTrailInfoT* trails, int numTrails);
    virtual void RenderBoardWake(tBoardWakeVertex** verts, int numSegmentsWide, int startIndex, int numIndices,
                                 int stripLength, float alphaMultiplier, float alphaDelta);
    virtual void RenderModel(const tInstanceRecord* instance, const tMaterialBlockRecord* material,
                             const t4Matrix& bmat, float opacity, const t4Matrix* animMats, const t4Matrix* texMat,
                             int flags);
    virtual void RenderModel(const tInstanceRecord* obj, const t4Matrix* animMats, const t4Matrix* texMat,
                             int renderFlags);
    virtual void GetMeshQuad(const tInstanceRecord* instance, int mesh, t3Vector* vert, t2Vector* uv, tARGB* rgb);
    virtual void UpdateFullScreenEffects(int view);
    virtual void RenderFullScreenEffects(int view);

    // models and streamed data
    virtual void DrawCharModel(const tMdfModelHeader* header, const char* data, float scale, int additive,
                               int cheatCharId);
    virtual void DrawCharShadowModel(const tMdfModelHeader* model, const char* data, const tARGB& shadowCol);
    virtual void SetShadowCharMatrices(const t4Matrix& sproj, const t4Vector& sscale, const t4Vector& strans);
    virtual void SectionLoaded(int sectionId);
    virtual void InitGlobalBuffer(void* globalBuffer, const tResourceID* rid);
    virtual void PurgeGlobalBuffer(const tResourceID* rid);
    virtual void InitGlobalRGBBuffer(void* globalBuffer, const tResourceID* rid);
    virtual void PurgeGlobalRGBBuffer(const tResourceID* rid);
    virtual void PurgeMeshData();
    virtual void RemapModelMaterialId(tMdfModelHeader* model, char* modelData, char* name, int id);
    virtual void ResolveCharModel(tMdfModelHeader* inModel, char* modelData, int* partBoneOffset,
                                  int& numBlendedMats, tMdfBlendedMatrix* blendedMats, float* morphWeights);
    virtual void InitCharModelPart(tMdfModelHeader* header, int numMats, tMdfBlendedMatrix* blendMats,
                                   const t4Matrix* mats);
    virtual void GenerateBlendedMatrices(const t4Matrix* matList, int* partBoneOffsets,
                                         const tMdfBlendedMatrix* translationTable, int numMatrices,
                                         t4Matrix* blendedMatList);
    virtual void PurgeCharModel(tMdfModelHeader* model);
    virtual void PurgeCharModels();

    enum { kMaxPalette = 256 };     ///< blended matrices: the PS2 writes them to the 16 KB scratchpad (256 x 64 bytes)
    /** The last GenerateBlendedMatrices output with no destination (the PS2's scratchpad), kMaxPalette entries. */
    const t4Matrix* Palette() const { return mPalette; }
    /** How many entries that call wrote (the rest keep older values, as the scratchpad does). */
    int PaletteSize() const { return mPaletteSize; }

    /**
     * The PS2 display copy's state (cPS2GraphicsMan::mFilterEnabled .. mScreenBrightness), set by the host's
     * definitions of cPS2GraphicsMan::EnableFilter .. setScreenFade (host/replaced_functions.txt) so the game's
     * writes land here and not at the PS2 class's offsets. Retail sets it only in cPS2GraphicsMan::Init (filter on,
     * colour 128 x 3, brightness 1.0, fade 0) and cSpeedBoostFX's destructor (setScreenFade(0)).
     */
    struct sDisplayFilter {
        int mEnabled;               ///< EnableFilter / DisableFilter: the display copy runs, else the draw buffer shows
        int mColour[3];             ///< setBrightnessColour: R, G, B, each 0..128
        int mScreenAlpha;           ///< setScreenFade: (1 - fade) * 128 (no visible effect: the copy blends to Cs)
        float mBrightness;          ///< SetScreenBrightness: 0..2
    };
    sDisplayFilter& DisplayFilter() { return mDisplayFilter; }
    /** This frame's display multiplier, R, G, B in GS units (128 = 1.0; cPS2GraphicsMan::flipDisplayBuffers). */
    void DisplayScale(unsigned char* rgb) const;

    // frame
    virtual int getCurrentFrameCount();
    /**
     * Online rollback (pc/net/rollback.cpp): sets the frame counter DrawFrame advances. A re-simulated tick runs with
     * the count its first run saw (the AI compares it with each rider's last drawn frame); the live count is put back
     * after the re-simulation.
     */
    void setFrameCount(int count) { mFrameCount = count; }
    /**
     * Online rollback (round N0A3): the module renders begun so far (IsRenderReady is the first call of every module's
     * render). A re-simulated tick runs its render when its first run had one.
     */
    static int renderCount() { return sRenderCount; }
    /**
     * Online rollback (round N0A3): 1 while a re-simulated tick's render runs. The game's render code runs in full
     * (its state advances as in the first run); DrawFrame then drops the frame: nothing is drawn, presented, dumped
     * or counted, and the pacer, the overlay and the console see nothing.
     */
    static void setDiscard(int on) { sDiscard = on; sUiOnly = 0; }
    static int discarding() { return sDiscard; }
    /**
     * Round RJ (fork issue #17): a discarded frame whose picture is pc/ui's alone: the game's frame is dropped as
     * setDiscard's, and the back end draws none of its draws (an empty list: the clear colour) under pc/ui's list and
     * presents. An online catch-up behind the loading screen draws its pictures so (the screen covers the whole
     * picture: the race under it would be drawn for nothing). Cleared by setDiscard.
     */
    static void setUiOnly(int on) { sUiOnly = on; }
    static int uiOnly() { return sUiOnly; }
    /** How many textures are in use (the logs': a leak check, pc/ctm/heatbody.cpp). */
    int texturesInUse() const
    {
        int n = 0;
        for (int i = 0; i < kMaxTextures; i++)
            n += mTextures[i].mUsed != 0;
        return n;
    }
    virtual void update();
    virtual void loadexecpurge();

protected:
    static int sRenderCount;        ///< renderCount()
    static int sDiscard;            ///< setDiscard()
    static int sUiOnly;             ///< setUiOnly()
    /** A texture as the game described it (the D3D11 renderer converts it at upload). */
    struct sTexture {
        const char* mData;          ///< texels (the game's memory: a SHAPE file or a copy it owns)
        const char* mClut;          ///< palette (INDEX4 / INDEX8 formats), else 0
        unsigned short mWidth;      ///< texels, as given (GetTextureWidth rounds up to a power of two like TEX0.TW)
        unsigned short mHeight;
        signed char mFormat;        ///< eGMTexelFormat
        signed char mClutFormat;
        signed char mMipmaps;
        signed char mUsed;
        char mName[8];
        signed char mWorld;         ///< round LODGE1: made for a co-op world (GfxTextureSide 1)
        int mNextFree;              ///< the non-bind free list (cTextureMan's m_pNonBindFreeTexInfo order)
        char* mOwned;               ///< an unpacked copy of a packed shape's texels (SetNewTextureData), freed with it
    };

    /**
     * cPS2GraphicsMan's projection state in its own units, computed by the PS2's formulas (render/particle.cpp:
     * SetViewportPerspective, SetViewportOrthographic, SetViewportZBias). The GS screen is its 4096-pixel space in
     * 1/16 pixels with the 640 x 448 screen at (2048 - 320, 2048 - 224); depth is 24-bit Z (2^24 - 1 at the near
     * plane, 0 at the far one: reversed). Pushed and popped with the viewport, as PushViewport / PopViewport do.
     */
    struct sProjection {
        t4Matrix mScreenMatrix;     ///< view -> GS screen: x, y in 1/16 pixels and z the GS depth, all times w
        t4Vector mClipMin;          ///< GetOutCode's bounds: the window's GS x, y, z at the near plane, w 1 / near
        t4Vector mClipMax;          ///< ... x, y + the window size, z at the far plane, w 1 / far
        t4Matrix mViewProj;         ///< view -> clip, GL style (x, y, z within +-w; w = view z)
        t4Vector mScreenScale;      ///< clip / w -> GS pixels: (w / 2, -h / 2, -Z / 2), times ...
        t4Vector mScreenOffset;     ///< ... plus (the window centre + 2047.5, Z / 2 + the Z bias)
        t4Matrix mGuardView;        ///< cPS2GraphicsMan::mView: mViewProj with +-1 at the GS's 2048-pixel window
        t4Vector mGuardScale;       ///< guard clip / w -> GS pixels
        t4Vector mGuardOffset;
        float mPerspFar;            ///< the last SetViewportPerspective's far plane and FOV
        float mPerspFov;
        float mSortZFar;            ///< 40000
        t4Vector mSortZScale;       ///< (1023, 0, 0, 1023 / 40000): CalcSortZ's clamp and scale of w
    };

    /** One viewport state (cPS2GraphicsMan::sViewportStack's game-visible part). */
    struct sViewport {
        tRect mWindow;              ///< SetViewportWindow's x, y, w, h (screen offset applied when asked)
        float mFov;                 ///< SetViewportPerspective
        float mMinZ;
        float mMaxZ;
        float mZBias;               ///< SetViewportZBias
        int mOrthographic;          ///< 1 after SetViewportOrthographic, 0 after SetViewportPerspective
        /** The projection to the screen (cPS2GraphicsMan::mScreenMatrix in pixels instead of the GS's 1/16 units
         *  around 2048): row vectors; x / w, y / w in pixels, z / w the GS depth sense (1 near .. 0 far). */
        t4Matrix mScreen;
        int mScissor[4];            ///< x, y, w, h: the window clipped to the screen (setClippedScissor)
        sProjection mProj;          ///< the PS2's projection matrices (GetNetMatrix, GetOutCode, GetScreenCoord)
    };

    enum {
        kZRange = 16777215          ///< 2^24 - 1: the PS2's Z buffer is PSMZ24 (mCurrentZBFormat 0x31)
    };

    void resetViewport();
    void setPerspectiveProjection(float fov, float zNear, float zFar, float fovK);
    void setOrthographicProjection(float cx, float cy, float fx, float fy, float zNear, float zFar);
    void computeMatrices();
    float horPlus() const;
    /** cPS2GraphicsMan::updateNetMat: the derived matrices, recomputed when a view or projection changed. */
    void updateMatrices()
    {
        if (!mMatricesValid)
            computeMatrices();
    }
    void invalidateMatrices() { mMatricesValid = 0; }
    void setScissor(float x, float y, float w, float h);
    void setTVFormat(int df);
    void applyTVFormat();
    int newTextureId(int bindId, bool own = false);
    void freeTexture(int id);
    void setTexture(int id, const char* data, const char* name, unsigned int width, unsigned int height,
                    unsigned int mipmaps, int texelType, int clutType, const char* clut);
    friend int GfxTextureTable(sGfxWorldTex* out);
    bool validTexture(int id) const { return id >= 0 && id < kMaxTextures && mTextures[id].mUsed; }

    sTexture mTextures[kMaxTextures];
    int mNonBindFreeHead;           ///< first free non-bind id; kMaxTextures when none is left
    int mTextureMemType;
    int mLockedTexture;             ///< LockFrameToTexture's target until RestoreFrameLock, else -1
    int mFrameCount;                ///< frames ended by DrawFrame (getCurrentFrameCount)
    /**
     * Round S8 (Hor+ widescreen): the factor on the perspective projections' horizontal scale this frame, (4/3) /
     * GfxDisplayAspect() when the last frame rendered a race (mRaceViews: cGame::render's RenderFullScreenEffects)
     * and the picture is wider than 4:3, else 1. The game's GM_ANIMORPHIC 0.75 gives way to it. Culling follows:
     * ClipBoundBox and cGame::render's octree box both come from mNetMatrix.
     */
    float mHorPlus;
    int mRaceViews;                 ///< this frame rendered a race (RenderFullScreenEffects): Hor+, the pacer
    int mDisplayMode;
    int mDTV;
    tTVDisplayFormat mTVDisplayFormat;      ///< the format in effect (applyTVFormat); the game reads it back
    /** Round W1: the format of the last SetTVDisplayFormat (the game's options, the video engine): the regular one. */
    tTVDisplayFormat mTVRegular;
    /**
     * Round W1: the last SetTVDisplayFormat1 request (only cCutSceneTransitionMan makes them: its cut-scene format,
     * the blend, the regular one back), in effect when PcCutSceneLetterbox() and mTVCutSceneSet.
     */
    tTVDisplayFormat mTVCutScene;
    int mTVCutSceneSet;                     ///< round W1: a SetTVDisplayFormat1 request stands (until setTVFormat)
    tRGB mClearColour;
    sDisplayFilter mDisplayFilter;
    sViewport mViewport;
    sViewport mViewportStack[kViewportStackDepth];
    int mViewportDepth;
    t4Matrix mViewStack[kViewStackDepth];   ///< [mViewDepth] is the current view (cPS2GraphicsMan::mCurrentView)
    int mViewDepth;
    // computeMatrices' products (cPS2GraphicsMan's members of the same names), valid while mMatricesValid
    t4Matrix mScreenWorld;          ///< view * mScreenMatrix (GetOutCode)
    t4Matrix mWorld;                ///< the view they were computed from
    t4Matrix mGuardBandMatrix;      ///< view * mGuardView (RenderModel's retest)
    t4Matrix mNetMatrix;            ///< view * mViewProj (GetNetMatrix, GetScreenCoord, RenderModel's cull)
    int mMatricesValid;
    tIrradianceInfo mIrradiance;
    void* mLightMats;
    t4Matrix* mPalette;             ///< kMaxPalette blended matrices (a static array): DrawCharModel's bones
    int mPaletteSize;
    void* mLensFxCallback;
    void* mLensFxParam;
};

/** Constructs the null renderer in the game's arena (SSX3_GFX=null; cGraphicsMan_construct is in pcgraphicsman.cpp). */
cGraphicsMan* NullGraphicsManConstruct();

/** GfxSetDrawXform's kinds: what a draw transform is for, and what its key is. */
enum eGfxXformKind {
    kGfxXformBody = 0,  ///< the rider drawn inside a SetViewportZBias bracket; key: the position the bracket passes
    kGfxXformView = 1   ///< the camera matrix SetView1 loads; key: the matrix's address
};

/**
 * The draw transform: fills @p m (row vectors, rigid) and returns 1 when @p key of @p kind has one, else returns 0.
 */
typedef int (*tGfxDrawXformFn)(int kind, const void* key, t4Matrix* m);

/**
 * Round N1D (pc/net/smooth.cpp, notes/online/PLAYTEST.md): a presentation-only rigid transform of what is drawn, set
 * by online smoothing. A body's transform is post-multiplied into the palette GenerateBlendedMatrices builds (the rider
 * and its board, both skinned from it); a view's is pre-multiplied into the camera matrix (the whole picture moves
 * with it). Never in a discarded (re-simulated) render. 0 (the default): nothing changes.
 * @param fn the transform's source, or 0
 */
void GfxSetDrawXform(tGfxDrawXformFn fn);

#endif /* HOST_GFX_NULLGRAPHICSMAN_H */
