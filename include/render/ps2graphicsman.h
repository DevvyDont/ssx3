#ifndef RENDER_PS2GRAPHICSMAN_H
#define RENDER_PS2GRAPHICSMAN_H
#pragma interface

// cPS2GraphicsMan, the PS2 renderer. Every draw writes a packet for the GS or for a program of the vector unit VU1 into
// a large buffer and submits it to the defer manager with the state it is to be drawn in. DrawFrame sorts the list and
// links the packets; a thread of its own sends them while the game builds the next frame.
//
// Where the names come from, member by member: docs/classes/graphicsman.md.

#include "common.h"
#include "layout.h"
#include "bool32.h"
#include "minmax.h"
#include "animation/mdfarchive.h"
#include "bx/math3d.h"
#include "vu0.h"
#include "render/bxps2deferman.h"
#include "render/graphicsman.h"
#include "render/irradiance.h"
#include "render/ps2packet.h"
#include "render/vu1programs.h"
#include "render/argb.h"

struct cTextureMan;
struct tMpfMatrixBlock;

// How a buffer or texture is stored in the GS's memory (the manuals' names). The Z formats are for depth.
enum eGSPixelStorage {
    kGS_PSMCT32 = 0, kGS_PSMCT24 = 1, kGS_PSMCT16 = 2, kGS_PSMCT16S = 10, kGS_PSMT8 = 19, kGS_PSMT4 = 20,
    kGS_PSMT8H = 27, kGS_PSMT4HL = 36, kGS_PSMT4HH = 44,        // in the top bytes of 24-bit texels
    kGS_PSMZ32 = 48, kGS_PSMZ24 = 49, kGS_PSMZ16 = 50, kGS_PSMZ16S = 58
};

// The interrupts and the DMA channel the renderer has handlers for (the names of Sony's eekernel.h).
enum { kINTC_VBLANK_S = 2 };
enum { kDMAC_VIF1 = 1 };

// Of the GS's CSR register: whether data is still waiting to be drawn.
enum { kGS_CSR_FIFO_MASK = 0xC000, kGS_CSR_FIFO_EMPTY = 0x4000 };

// The GS's alpha for 1.
enum { kGSAlphaOne = 0x80 };

// With an interlaced signal: every line of the picture in turn, or the whole picture in each field.
enum { kGS_FFMD_FIELD = 0, kGS_FFMD_FRAME = 1 };

// The sides of the view a point is off (cPS2GraphicsMan::projOutCode; names ours).
enum {
    kClip_Right = 1, kClip_Left = 2, kClip_Bottom = 4, kClip_Top = 8, kClip_Far = 0x10, kClip_Near = 0x20,
    kClip_Behind = 0x2F             // a point behind the camera is off the others: all but far, turned round
};

// The GS has two sets of its drawing registers; a primitive says which it uses.
enum eGSContext { kGS_Context1 = 0, kGS_Context2 = 1 };

struct tDisplayMode {
    char m_name[64];                // 0x00
    char unk_040[0x40];             // 0x40
    int mDisplayWidth;              // 0x80  of the picture sent to the TV
    int mDisplayHeight;             // 0x84
    int mFrameWidth;                // 0x88  of the buffer that is drawn to
    int mFrameHeight;               // 0x8C
    int mDisplayPSM;                // 0x90  eGSPixelStorage
    int mFramePSM;                  // 0x94
    int mZBufferPSM;                // 0x98
    bool32 mInterlace;              // 0x9C
    int mDTV;                       // 0xA0  1: a progressive mode
};

CHECK_OFFSET(tDisplayMode, m_name, 0x00);
CHECK_OFFSET(tDisplayMode, unk_040, 0x40);
CHECK_OFFSET(tDisplayMode, mDisplayWidth, 0x80);
CHECK_OFFSET(tDisplayMode, mDisplayHeight, 0x84);
CHECK_OFFSET(tDisplayMode, mFrameWidth, 0x88);
CHECK_OFFSET(tDisplayMode, mFrameHeight, 0x8C);
CHECK_OFFSET(tDisplayMode, mDisplayPSM, 0x90);
CHECK_OFFSET(tDisplayMode, mFramePSM, 0x94);
CHECK_OFFSET(tDisplayMode, mZBufferPSM, 0x98);
CHECK_OFFSET(tDisplayMode, mInterlace, 0x9C);
CHECK_OFFSET(tDisplayMode, mDTV, 0xA0);
CHECK_SIZE(tDisplayMode, 0xA4);

enum GMDisplayFormat { GM_FULLSCREEN = 0, GM_WIDESCREEN = 1, GM_ANIMORPHIC = 2 };

// How the picture is fitted to the TV.
struct tTVDisplayFormat {
    int mDisplayFormat;             // 0x00  GMDisplayFormat
    float mfTVYOffset;              // 0x04  where the picture starts, and how high it is, of the screen's height
    float mfTVYScale;               // 0x08
    float mfXAspectAdjust;          // 0x0C
    float mfYAspectAdjust;          // 0x10
};

// A texture that is projected onto the world: a rider's shadow.
struct tProjTexInfo {
    t4Vector mShdwProjPos;          // 0x00
    t4Matrix mShdwClipMat;          // 0x10
    t4Matrix mShdwProjMat;          // 0x50
    float mShdwIntensity;           // 0x90
    int mShdwTexID;                 // 0x94
    char unk_98[0x8];               // 0x98
};

// A viewport with its projection, as PushViewport keeps it.
struct sViewportStack {
    float mWindow[4];               // 0x000  x, y, width, height
    float mProjParams[3];           // 0x010  near, far, the field of view
    float mZBias;                   // 0x01C
    int mProjectionType;            // 0x020  0: perspective, 1: orthographic
    float mPerspFar;                // 0x024  from here on copies of the renderer's own
    float mPerspFov;                // 0x028
    float mSortZFar;                // 0x02C
    t4Vector mClipMin;              // 0x030
    t4Vector mClipMax;              // 0x040
    t4Vector mSortZScale;           // 0x050
    t4Matrix mScreenMatrix;         // 0x060
    t4Matrix mWorld;                // 0x0A0
    t4Matrix mView;                 // 0x0E0
    t4Matrix mGuardBandMatrix;      // 0x120
    t4Vector mGuardScale;           // 0x160
    t4Vector mGuardOffset;          // 0x170
    t4Matrix mViewProj;             // 0x180
    t4Matrix mNetMatrix;            // 0x1C0
    t4Vector mScreenScale;          // 0x200
    t4Vector mScreenOffset;         // 0x210
    tDeferViewPort mScissor;        // 0x220
    int mDeferScissorIndex;         // 0x228  the defer manager's mActivePortIndex
    char unk_22C[0x4];              // 0x22C
};

struct t4Vector;

struct BoardTrailInfoT;
struct tBxVertex;
struct tRGB;

// How a view's fog is (names after cDepthFog's).
struct tDepthFogInfo {
    enum { kFog_Linear = 0, kFog_Exp = 1, kFog_Exp2 = 2 };      // (names ours)
    float NearPlane;                // 0x00
    float FarPlane;                 // 0x04
    int Exponent;                   // 0x08
    float Density;                  // 0x0C
    tARGB Colour;                   // 0x10
};

// And its glow (after cLightGlow's).
struct tLightGlowInfo {
    float MinIntensity;             // 0x00
    float ModIntensity;             // 0x04
    float CopyIntensity;            // 0x08
    float FrameSrcScale;            // 0x0C
    float FrameDstScale;            // 0x10
    float IntensityTex2;            // 0x14
    float IntensityTex3;            // 0x18
};

class cPS2GraphicsMan : public cGraphicsMan {
public:
#if !RETAIL_VTABLES
    // Host build: the constructor retail has only as the C function cPS2GraphicsMan_cPS2GraphicsMan
    // (render/all_in_one_render).
    cPS2GraphicsMan();
#endif
    // 0x0000-0x10DB: cGraphicsMan (render/graphicsman.h), the vptr at 0x10D8
    int mViewportDepth;             // 0x10DC  the current entry of mViewportStack
    t4Matrix mViewStack[12];        // 0x10E0  cameras
    int mViewStackIdx;              // 0x13E0
    t4Matrix* mCurrentView;         // 0x13E4  the top of mViewStack
    void* mpScratchpad;             // 0x13E8
    int mNumShdw;                   // 0x13EC  how many of mProjTextures there are this frame
    tProjTexInfo mProjTextures[8];  // 0x13F0  the riders' shadows
    cPS2DeferManager* mpDeferMan;   // 0x18F0  the frame's draw list
    cTextureMan* mTexMan;           // 0x18F4
    int mTextureUploaded[2000];     // 0x18F8  by texture id: it is there
    int mTextureAdded[2000];        // 0x3838  and it was added since InitTextures
    char unk_5778[0x8];             // 0x5778
    t4Matrix mWorld;                // 0x5780  the camera, as of computeMatrices
    t4Matrix mView;                 // 0x57C0  the projection to the guard band, all of the GS's 4096 pixels
    t4Matrix mGuardBandMatrix;      // 0x5800  mWorld and mView
    t4Vector mGuardScale;           // 0x5840  from its -1 to 1 to the GS's coordinates
    t4Vector mGuardOffset;          // 0x5850
    t4Matrix mViewProj;             // 0x5860  the projection to the viewport
    t4Matrix mNetMatrix;            // 0x58A0  mWorld and mViewProj
    t4Vector mScreenScale;          // 0x58E0  from its -1 to 1 to the GS's coordinates
    t4Vector mScreenOffset;         // 0x58F0
    tDeferViewPort mScissor;        // 0x5900
    float mPerspFov;                // 0x5908
    float mPerspFar;                // 0x590C
    float mSortZFar;                // 0x5910  the distance that sort keys go to
    char unk_5914[0xC];             // 0x5914
    t4Vector mSortZScale;           // 0x5920  x: the highest key, w: keys a unit of distance
    t4Matrix mViewScreenMatrix[2];  // 0x5930  by view, for the full-screen effects
    tDeferViewPort mViewScissor[2]; // 0x59B0
    int mNumViews;                  // 0x59C0  2 with the screen split
    int NumDisplayModes;            // 0x59C4
    int CurrentDisplayMode;         // 0x59C8  -1 before the first is set
    tDisplayMode* DisplayModes;     // 0x59CC
    int mDither;                    // 0x59D0  1: the display has 16 bits a pixel
    char unk_59D4[0xC];             // 0x59D4
    ulong mDitherMatrix;            // 0x59E0  the GS's DIMX register
    int mFilterEnabled;             // 0x59E8  the picture is copied to the display (flipDisplayBuffers), not just shown
    unsigned int mBrightnessColour[3]; // 0x59EC  that copy's, 128 for 1
    unsigned int mScreenAlpha;      // 0x59F8  and how much of it is to be seen, 128 for all
    float mScreenBrightness;        // 0x59FC
    ulong* mVifCursor;              // 0x5A00  where the next packet goes
    ulong* mVifHalfStart;           // 0x5A04
    void* mpVifBuffRaw;             // 0x5A08  the packets' memory, two halves: one is built while the other is sent
    unsigned int mVifBuffBase;      // 0x5A0C
    int mBuildIndex;                // 0x5A10  the half being built
    ulong* mGifCursor;              // 0x5A14  the same for the textures' packets
    ulong* mGifHalfStart;           // 0x5A18
    void* mpGifBuffRaw;             // 0x5A1C
    unsigned int mGifBuffBase;      // 0x5A20
    int mGifBuildIndex;             // 0x5A24
    ulong* mStripPacketStart;       // 0x5A28  between beginTriStripPacket and endTriStripPacket
    ulong* mStripCursor;            // 0x5A2C
    unsigned int mFBWidth;          // 0x5A30  the buffer that is drawn to
    unsigned int mFBHeight;         // 0x5A34
    unsigned int mDisplayFormat;    // 0x5A38  eGSPixelStorage
    unsigned int mCurrentFBFormat;  // 0x5A3C
    unsigned int mCurrentZBFormat;  // 0x5A40
    short mInterlace;               // 0x5A44  for sceGsResetGraph
    short mFieldMode;               // 0x5A46
    short mOutputMode;              // 0x5A48
    char unk_5A4A[0x2];             // 0x5A4A
    int mDTV;                       // 0x5A4C
    unsigned int mFrameBufferWidth; // 0x5A50  in units of 64 pixels
    unsigned int mDisplayWidth;     // 0x5A54  the buffer that is shown
    unsigned int mDisplayHeight;    // 0x5A58
    unsigned int mDisplayBufferWidth; // 0x5A5C  in units of 64 pixels
    unsigned int mMagV;             // 0x5A60  how much the TV signal widens a pixel
    unsigned int mMagH;             // 0x5A64
    unsigned int mDisplayPages;     // 0x5A68  the buffers' sizes and places in the GS's memory, in pages of 8 KB
    unsigned int mDrawPages;        // 0x5A6C
    unsigned int mZBufferPages;     // 0x5A70
    int mCurrentFrameCount;         // 0x5A74
    unsigned int mDrawBufferPage;   // 0x5A78
    unsigned int mDisplayBufferPage; // 0x5A7C
    unsigned int mCurrentZBufferPage; // 0x5A80
    unsigned int mCurrentFrameBufferPage; // 0x5A84  this frame's: the two change places
    unsigned int mDisplayBufferAddress; // 0x5A88
    volatile int mKickState;        // 0x5A8C  eKickState
    volatile int mBufState[2];      // 0x5A90  eBufState, by half

    // Where the frame being sent is.
    enum eKickState {
        kKick_Idle = 0, kKick_Phase1Sent = 1, kKick_Phase1Done = 2, kKick_Phase2Sent = 3, kKick_Phase2Done = 4,
        kKick_FlipDue = 5
    };
    enum { kVifHalfBytes = 0xCCC80, kGifHalfBytes = 0x26600 };     // half a packet buffer
    enum eBufState { kBuf_Free = 0, kBuf_Building = 1, kBuf_Queued = 2, kBuf_Sending = 3 };
    volatile int mInFlightIndex;    // 0x5A98  the half being sent, and its second part's packets
    ulong* mInFlightVif2;           // 0x5A9C
    ulong* mInFlightGif2;           // 0x5AA0
    volatile int mQueuedIndex;      // 0x5AA4  the half to be sent next, and its two parts' packets
    ulong* mQueuedVif1;             // 0x5AA8
    ulong* mQueuedVif2;             // 0x5AAC
    ulong* mQueuedGif1;             // 0x5AB0
    ulong* mQueuedGif2;             // 0x5AB4
    int mMinFlipWait;               // 0x5AB8  how many vertical blanks a frame is shown at the least
    int mVblankCounter;             // 0x5ABC  since the last flip
    int mIntcHandlerId;             // 0x5AC0
    int mDmacHandlerId;             // 0x5AC4
    int mKickSema;                  // 0x5AC8  wakes the thread that sends the frames
    int mQueueMutex;                // 0x5ACC
    int mKickThreadId;              // 0x5AD0
    char unk_5AD4[0xC];             // 0x5AD4
    char mKickThreadStack[0x1000];  // 0x5AE0
    unsigned int mClearColour;      // 0x6AE0  0x00BBGGRR
    char unk_6AE4[0xC];             // 0x6AE4
    t4Matrix mScreenMatrix;         // 0x6AF0  the projection straight to the GS's coordinates, in sixteenths of a pixel
    t4Matrix mScreenWorld;          // 0x6B30  the camera and mScreenMatrix
    t4Vector mClipMin;              // 0x6B70  the viewport's sides in those: x, y, nearest z, 1 / nearest distance
    t4Vector mClipMax;              // 0x6B80  x, y, the farthest z, 1 / the farthest distance
    int mMatricesValid;             // 0x6B90  0: computeMatrices is due
    tTVDisplayFormat mTVDisplayFormat; // 0x6B94
    char unk_6BA8[0x8];             // 0x6BA8
    tIrradianceInfo mIrradianceInfo; // 0x6BB0  the light on what is drawn
    int unk_6C50;                   // 0x6C50
    int unk_6C54[4];                // 0x6C54
    tDepthFogInfo mDepthFogInfo[2]; // 0x6C64  by view, cDepthFog's tweaks
    float mScreenTint[2][6];        // 0x6CA4  by view: the scale and the offset of red, green and blue
    tLightGlowInfo mLightGlowInfo[2]; // 0x6CD4  by view, cLightGlow's tweaks
    void (*mPhase2Callback)(void*); // 0x6D0C  called between a frame's two parts: the lens effects
    void* mPhase2CallbackArg;       // 0x6D10
    int mShinyBoarder;              // 0x6D14
    char unk_6D18[0x8];             // 0x6D18
    sViewportStack mViewportStack[4]; // 0x6D20
    // The virtual functions it adds to cGraphicsMan's.
    virtual bool SetDisplayMode(int width, int height, unsigned int bpp, unsigned int clutBpp, int fmt, int id);
    virtual int GetDisplayMode(int width, int height, unsigned int bpp, unsigned int clutBpp, int fmt, int id);
    virtual void InitCharMatrices(float scale);

    // The frame.
    virtual void Init() __asm__("cPS2GraphicsMan_Init");
    virtual void Purge();
    virtual void loadexecpurge();
    virtual void update();
    virtual void DrawFrame();
    void PageFlip(bool arg1);
    virtual bool IsRenderReady();
    virtual bool IsRenderIdle();
    virtual int getCurrentFrameCount();
    void SetMinFlipWait(int minWait);
    void AddDMAToWorld(ulong* start, ulong* end, bool more);
    cPS2DeferManager* GetDeferMan() const;

    // The thread that sends it.
    void handleVblank();
    void handleVif1DmaEnd();
    bool claimBuildBuffer();
    bool isKickIdle();
    void* runDmaKickThread();
    void flipDisplayBuffers(int en1, int waitVsync);

    // The display.
    virtual bool SetDisplayMode1(int idx);
    virtual int GetDisplayMode1();
    virtual int GetNumDisplayModes();
    virtual const char* GetDisplayModeName(int mode);
    virtual void SetDTV(bool enable);
    virtual bool GetDTV() const __asm__("cPS2GraphicsMan_GetDTV__FPv");
    virtual unsigned int GetScreenWidth();
    virtual unsigned int GetScreenHeight();
    virtual void SetTVDisplayFormat(int mode);
    virtual void SetTVDisplayFormat1(const tTVDisplayFormat& src);
    virtual const tTVDisplayFormat* GetTVDisplayFormat();
    bool applyDisplayMode(unsigned int displayWidth, unsigned int displayHeight, unsigned int w,
                          unsigned int bufferHeight, unsigned int psm, unsigned int psm2, unsigned int zpsm,
                          short resetMode, short interlaceMode, short fieldMode, int flag);
    int calcBufferBlocks(int w, int height, int fbPsm, int texPsm, int zPsm);
    bool isZFormatCompatible(int psmA, int psmB);
    void setDitherMatrix(int* src);
    void EnableFilter();
    void DisableFilter();
    void SetScreenBrightness(float x);
    float GetScreenBrightness();
    void setBrightnessColour(tRGB* colour);
    void setScreenFade(float alpha);
    float getScreenFade();
    virtual void SetScreenClearColour(const tRGB& col);
    int GetCurrentFrameBufferPage() const;
    int GetCurrentZBufferPage() const;
    int GetCurrentFBFormat() const;
    int GetCurrentZBFormat() const;
    int GetPSMFormat();
    int GetFrameBufferWidth();
    int GetDisplayBufferAddress();
    int getDisplayBufferWidth();
    void uploadImage(int src, int dbp, int w, int height, int dbw, int psm, int dsax, int dsay);
    int uploadImageToDrawBuffer(int destX, int destY, int width, int height, int src);
    void writeFrameRegPacket(ulong** pp, int frameMask, int mode);

    // The camera and the viewport.
    virtual void PushView();
    virtual void PopView();
    virtual void IdentityView();
    virtual void SetView(float rx, float ry, float rz, const t4Vector& pos);
    virtual void SetView1(const t4Matrix& viewMat);
    virtual const t4Matrix* GetView();
    virtual void AppendView(const t4Matrix& mat);
    virtual void TranslateView(const t4Vector& pos);
    virtual void RotateView(float angle, const t4Vector& axis);
    virtual void PushViewport();
    virtual void PopViewport();
    virtual void SetViewportWindow(float x, float y, float w, float rectHeight, int);
    virtual void SetViewportWindow1(const tRect& rect, int applyScreenOffset)
        __asm__("cPS2GraphicsMan_SetViewportWindow1");
    virtual tRect GetViewportWindow();
    virtual void SetViewportPerspective(float fov, float zNear, float zFar);
    virtual void GetViewportPerspective(float& fov, float& minz, float& maxz);
    virtual float GetViewportFOV();
    virtual void SetViewportOrthographic(float cx, float cy, float fx, float fy, float zNear, float zFar, int, int);
    virtual void SetViewportZBias(float worldBias, const t4Vector& wpos);
    void setClippedScissor(float x, float y, float w, float rectHeight);
    void updateNetMat();
    void computeMatrices();
    virtual t4Matrix GetNetMatrix() __asm__("cPS2GraphicsMan_GetNetMatrix");
    int getNumViews();

    // Where things are on the screen.
    virtual t4Vector GetScreenCoord(const t4Vector& point);
    virtual int GetOutCode(const t4Vector& point);
    int projOutCode(const t4Vector& point);
    virtual int ClipBoundBox(const t4vect& minp, const t4vect& maxp, const t4Matrix& mat);
    t4Vector projectToScreen(const t4Vector& point);
    t4Vector transformByNetMatrix(const t4Vector& point);
    int CalcSortZ(const t4Vector& point);
    bool clipLineSegment(tBxVertex* verts, t4Vector* points, int* codes);

    // Textures.
    cTextureMan* GetTextureMan();
    virtual void InitTextures(int memtype);
    virtual void PlatformUploadTextures();
    virtual void PlatformPurgeTextures();
    virtual void SetTextureMemType(int memType);
    virtual int AddTexture(const SHAPE* pShp, const char* textureName, int lockType, int copyMem, int bindId);
    virtual int AddTexture1(const char* pixels, const char* name, unsigned int width, unsigned int height,
                            unsigned int mipmapCount, int texelFormat, int clutFormat, const char* clutData,
                            int lockType, int copyMem, int bindId);
    virtual void SetNewTextureData(int textureId, const SHAPE* objp, int copyMem);
    virtual void SetNewTextureData1(int texId, const char* pixels, unsigned int width, unsigned int height,
                                    unsigned int mipCount, int texelFormat, int clutFormat, const char* clutData,
                                    int copyData);
    virtual void RemoveTexture(int idx);
    virtual bool IsValidTexture(int idx);
    virtual int GetTextureWidth(int idx);
    virtual int GetTextureHeight(int idx);
    virtual tARGB GetTexel(unsigned int textureId, float u, float v, int filter);
    void setTextureFunction(int idx, int tfx);
    void setTextureFilter(int idx, int mmin, int mmag, int lodL, int k);
    virtual void CreateScreenGrabTexture(tScreenGrabHandle& out, unsigned int width, unsigned int height);
    virtual void RemoveScreenGrabTexture(tScreenGrabHandle& item);
    virtual void TakeScreenGrab(const tScreenGrabHandle& screenGrabHandle);
    virtual int AddLockedFrameTexture(int, int, int);
    virtual bool LockFrameToTexture(int idx, int);
    virtual bool RestoreFrameLock();
    virtual void ShadowClearLockTexture(int idx, const tARGB& color);
    virtual void AddProjectiveTexture(const t4Vector& pos, const t4Matrix& clipMat, const t4Matrix& projMat,
                                      float intensity, int i);
    virtual void ClearProjTextures();
    int GetNumProjTextures() const;
    char* GetProjTexInfo(unsigned int idx) const;
    unsigned int CheckProjectiveTexturesHits(const t4Vector& boxMin, const t4Vector& boxMax);

    // The draw state.
    void SetVifCodeState(VifCodeState value);
    void SetVUCodeInitType(int value) __asm__("cPS2GraphicsMan_SetVUCodeInitType");
    void SetFixAlpha(int alpha, unsigned int context);
    tARGB getConstantColour(tARGB v, int idx); // v unused
    virtual void SetIrradiance(const tIrradianceInfo& src, bool);
    virtual void* GetIrradiance();
    virtual void SetLightMats(void*) __asm__("cPS2GraphicsMan_SetLightMats__FPv");
    virtual void SetShinyBoarder(bool state);

    // Drawing.
    virtual void DrawSprite(const t4Vector& pos, const t2Vector& halfSize, const t2Vector& uv0, const t2Vector& uv1,
                            const tARGB& colour);
    virtual void DrawRotatedSprite(const t4Vector& pos, const t2Vector& halfSize, const t2Vector& uv0,
                                   const t2Vector& uv1, const tARGB& colour, float rotationRads, int numPass);
    virtual void DrawString3D(cFont& font, float x, float y, const char* text, float sx, float sy, float su, float sv,
                              const tARGB& color, float z);
    virtual void DrawString3D1(cFont& font, float x, float y, const unsigned short* wideText, float sx, float sy,
                               float su, float sv, const tARGB& color, float z);
    virtual void RenderTriStrip(int numVerts, tBxVertex* src, int);
    ulong* beginTriStripPacket(int n);
    void endTriStripPacket();
    virtual void RenderIndexedTriList(int NumTris, int NumVerts, const unsigned char* Indices, const t3Vector* P,
                                      const t2Vector* UV, const tARGB* Color, const t3Vector& Offset);
    virtual void RenderLineStrip(int numverts, const tBxVertex* verts, int isstatic);
    virtual void RenderSpline(const t4Matrix& BezMat, const tARGB& col, int n);
    virtual void DrawSphere(t4Vector* pos, float* col, float radius, int segs);
    virtual void RenderParticleEmitter(const tParticleEmitter& emitter);
    virtual void RenderDynamicParticleEmitter(const cDynamicEmitter* obj);
    virtual void RenderDynamicParticleEmitter1(const cDynamicColourEmitter* emitter);
    virtual void RenderSnowBoxFlakes(const tSnowBoxData& obj);
    virtual void RenderSnowBoxFluffs(const tSnowBoxData& obj);
    virtual cGridMesh* CreateGridMesh(int width, int height, int flags);
    virtual void GetMeshQuad(const tInstanceRecord* obj, int idx, t3Vector* pos, t2Vector* uv, tARGB* col);
    virtual void RenderModel(const tInstanceRecord* pInstance, const tMaterialBlockRecord* material,
                             const t4Matrix& BMat, float opacity, const t4Matrix* animmats, const t4Matrix* TexMat,
                             int flags)
        __asm__("cPS2GraphicsMan_RenderModel");
    // (Declared again: the one above hides it.)
    virtual void RenderModel(const tInstanceRecord* obj, const t4Matrix* animMats, const t4Matrix* texMat,
                             int renderFlags) __asm__("cGraphicsMan_RenderModel");

    // Characters.
    virtual void ResolveCharModel(tMdfModelHeader* baseInModel, char* base, int* tbl, int& count,
                                  tMdfBlendedMatrix* slots, float* morphWeights);
    virtual void InitCharModelPart(tMdfModelHeader*, int, tMdfBlendedMatrix*, const t4Matrix*);
    virtual void GenerateBlendedMatrices(const t4Matrix* matlist, int* partBoneOffsets,
                                         const tMdfBlendedMatrix* blendedMatrixTranslationTable, int n,
                                         t4Matrix* blendedmatlist);
    void SetBlendMatrices(const tMpfMatrixBlock* block, const t4Matrix* mats, ulong*& packet);
    virtual void DrawCharModel(const tMdfModelHeader* mdfheader, const char* base, float, int shadow, int);
    virtual void DrawCharShadowModel(const tMdfModelHeader* baseModel, const char* base, const tARGB& col);
    virtual void SetShadowCharMatrices(const t4Matrix& mat, const t4Vector& sscale, const t4Vector& strans);

    // Board trails and wakes.
    virtual void RenderMultipleBoardTrails(BoardTrailInfoT* strips, int n);
    void drawTrailRibbons(BoardTrailInfoT* strips, int n, int firstRing, int secondRing, int textured,
                          float alphaScale, float alphaStep);
    void drawTrailRibbonsOwnAlpha(BoardTrailInfoT* strips, int n, int firstRing, int secondRing, int textured);
    void sendTrailRibbon(tBxVertex** rings, int start, int count, int firstRing, int secondRing, int textured,
                         float alpha, float alphaStep);
    virtual void RenderBoardWake(tBoardWakeVertex** verts, int numSegmentsWide, int startIndex, int numIndices,
                                 int stripLength, float alphaMultiplier, float alphaDelta);
    void sendWakeRibbon(tBxVertex** strips, int start, int ring, int count, int firstRow, int secondRow,
                        float alphaStart, float dt);

    // The full-screen effects (ps2glow.cpp, screentint.cpp).
    virtual void UpdateFullScreenEffects(int view);
    virtual void RenderFullScreenEffects(int i);
    virtual void SetLensFXCallBack(void* callback, void* callbackArg);
    void copyDepthFog(int idx);
    void queueDepthFogPass(int idx, ulong** draws, ulong** uploads);
    void buildDepthFogTable(int* table, int idx);
    void writePaletteUpload(const void* palette, int block, ulong** pp);
    void writeZToFrameCopy(int idx, int zPage, int framePage, int height, ulong** pp);
    void writeFogBlend(int idx, ulong** pp);
    void writeDepthFog(int idx, int paletteBlock, ulong** pp);      // (name ours)
    void queueOffsetBlur(int tbp, int texWidth, int srcU, int srcV, int srcWidth, int srcHeight, int fbp,
                         float intensity, int width, int height, int offset, int passes, ulong** uploads);
    void queueGreySubtract(int fbp, int width, int height, int grey, int scale, ulong** uploads);
    void queueTextureAdd(int tbp, int texWidth, int texHeight, int fbp, int x, int y, int width, int height, int grey,
                         int scale, ulong** uploads);
    void copyLightGlow(int idx);
    void queueLightGlowPass(int idx, ulong** draws, ulong** uploads);
    void copyScreenTint(int idx);
    void queueScreenTintPass(int idx, ulong** draws, ulong** uploads);
    void writeScreenTint(int idx, ulong** pp);      // (name ours)
    void writeWholeFrame(ulong*& packet);           // (name ours) what the drawing has set, after an effect

    static int GS_Revision();
    static int GS_ID();
    static int GetCurrentField();
    static int WaitVSync();

    static int depthFogTableArray[2][256] __asm__("cPS2GraphicsMan_depthFogTableArray");
    static char intcHandlerTable[] __asm__("cPS2GraphicsMan_intcHandlerTable");
    static int trailRibbonFirstFlag __asm__("cPS2GraphicsMan_trailRibbonFirstFlag");
    static int triStripFirstFlag __asm__("cPS2GraphicsMan_triStripFirstFlag");
    static int wakeRibbonFirstFlag __asm__("cPS2GraphicsMan_wakeRibbonFirstFlag");
    static t4Vector vifMaskPath3Quad __asm__("cPS2GraphicsMan_vifMaskPath3Quad");
    static ulong flipPacketBuffer[] __asm__("cPS2GraphicsMan_flipPacketBuffer");
};

inline void cPS2GraphicsMan::writeWholeFrame(ulong*& packet)
{
    packet[0] = DMA_TAG(kDMATag_CNT, 4);
    packet[1] = 0;
    packet[2] = GIF_TAG(3, 1, 0, 0, kGIF_PACKED, 1);
    packet[3] = kGIF_AD;
    unsigned int framePage = mCurrentFrameBufferPage;
    unsigned int frameWidth = GetScreenWidth() >> 6;
    packet[4] = GS_FRAME(framePage, frameWidth, kGS_PSMCT32, 0);
    packet[5] = kGS_FRAME_1;
    int offsetX = ((0x1000 - GetScreenWidth()) >> 1) << 4;
    int offsetY = ((0x1000 - GetScreenHeight()) >> 1) << 4;
    packet[6] = GS_XYOFFSET(offsetX, offsetY);
    packet[7] = kGS_XYOFFSET_1;
    packet[8] = GS_SCISSOR(mScissor);
    packet[9] = kGS_SCISSOR_1;
    packet += 10;
}

// --- layout checks

CHECK_OFFSET(tTVDisplayFormat, mDisplayFormat, 0x00);
CHECK_OFFSET(tTVDisplayFormat, mfTVYOffset, 0x04);
CHECK_OFFSET(tTVDisplayFormat, mfTVYScale, 0x08);
CHECK_OFFSET(tTVDisplayFormat, mfXAspectAdjust, 0x0C);
CHECK_OFFSET(tTVDisplayFormat, mfYAspectAdjust, 0x10);
CHECK_SIZE(tTVDisplayFormat, 0x14);

CHECK_OFFSET(tProjTexInfo, mShdwProjPos, 0x00);
CHECK_OFFSET(tProjTexInfo, mShdwClipMat, 0x10);
CHECK_OFFSET(tProjTexInfo, mShdwProjMat, 0x50);
CHECK_OFFSET(tProjTexInfo, mShdwIntensity, 0x90);
CHECK_OFFSET(tProjTexInfo, mShdwTexID, 0x94);
CHECK_OFFSET(tProjTexInfo, unk_98, 0x98);
CHECK_SIZE(tProjTexInfo, 0xA0);

CHECK_OFFSET(sViewportStack, mWindow, 0x000);
CHECK_OFFSET(sViewportStack, mProjParams, 0x010);
CHECK_OFFSET(sViewportStack, mZBias, 0x01C);
CHECK_OFFSET(sViewportStack, mProjectionType, 0x020);
CHECK_OFFSET(sViewportStack, mPerspFar, 0x024);
CHECK_OFFSET(sViewportStack, mPerspFov, 0x028);
CHECK_OFFSET(sViewportStack, mSortZFar, 0x02C);
CHECK_OFFSET(sViewportStack, mClipMin, 0x030);
CHECK_OFFSET(sViewportStack, mClipMax, 0x040);
CHECK_OFFSET(sViewportStack, mSortZScale, 0x050);
CHECK_OFFSET(sViewportStack, mScreenMatrix, 0x060);
CHECK_OFFSET(sViewportStack, mWorld, 0x0A0);
CHECK_OFFSET(sViewportStack, mView, 0x0E0);
CHECK_OFFSET(sViewportStack, mGuardBandMatrix, 0x120);
CHECK_OFFSET(sViewportStack, mGuardScale, 0x160);
CHECK_OFFSET(sViewportStack, mGuardOffset, 0x170);
CHECK_OFFSET(sViewportStack, mViewProj, 0x180);
CHECK_OFFSET(sViewportStack, mNetMatrix, 0x1C0);
CHECK_OFFSET(sViewportStack, mScreenScale, 0x200);
CHECK_OFFSET(sViewportStack, mScreenOffset, 0x210);
CHECK_OFFSET(sViewportStack, mScissor, 0x220);
CHECK_OFFSET(sViewportStack, mDeferScissorIndex, 0x228);
CHECK_OFFSET(sViewportStack, unk_22C, 0x22C);
CHECK_SIZE(sViewportStack, 0x230);

CHECK_OFFSET(cPS2GraphicsMan, m_screenOffset, 0x000);
CHECK_OFFSET(cPS2GraphicsMan, m_AIUpdatesPerRender, 0x008);
CHECK_OFFSET(cPS2GraphicsMan, m_PatchSpecularTextureId, 0x02C);
CHECK_OFFSET(cPS2GraphicsMan, m_SnowSparkleTextureId, 0x04C);
CHECK_OFFSET(cPS2GraphicsMan, m_RimTextureId, 0x06C);
CHECK_OFFSET(cPS2GraphicsMan, m_isInNIS, 0x08C);
CHECK_OFFSET(cPS2GraphicsMan, m_DrawDistance, 0x0CC);
CHECK_OFFSET(cPS2GraphicsMan, m_FogDensity, 0x0EC);
CHECK_OFFSET(cPS2GraphicsMan, m_FogColourR, 0x10C);
CHECK_OFFSET(cPS2GraphicsMan, m_FogColourG, 0x12C);
CHECK_OFFSET(cPS2GraphicsMan, m_FogColourB, 0x14C);
CHECK_OFFSET(cPS2GraphicsMan, m_FogNear, 0x16C);
CHECK_OFFSET(cPS2GraphicsMan, m_FogFar, 0x18C);
CHECK_OFFSET(cPS2GraphicsMan, m_ScreenTintScaleR, 0x1AC);
CHECK_OFFSET(cPS2GraphicsMan, m_ScreenTintScaleG, 0x1CC);
CHECK_OFFSET(cPS2GraphicsMan, m_ScreenTintScaleB, 0x1EC);
CHECK_OFFSET(cPS2GraphicsMan, m_ScreenTintOffsetR, 0x20C);
CHECK_OFFSET(cPS2GraphicsMan, m_ScreenTintOffsetG, 0x22C);
CHECK_OFFSET(cPS2GraphicsMan, m_ScreenTintOffsetB, 0x24C);
CHECK_OFFSET(cPS2GraphicsMan, mFarPlane, 0x26C);
CHECK_OFFSET(cPS2GraphicsMan, mViewIndex, 0x274);
CHECK_OFFSET(cPS2GraphicsMan, mNumTextureFiles, 0x278);
CHECK_OFFSET(cPS2GraphicsMan, mTextureFiles, 0x27C);
CHECK_OFFSET(cPS2GraphicsMan, mNumTexRefs, 0xE80);
CHECK_OFFSET(cPS2GraphicsMan, m_pCurrentDrawState, 0xE84);
CHECK_OFFSET(cPS2GraphicsMan, m_activeDrawState, 0xED8);
CHECK_OFFSET(cPS2GraphicsMan, m_pCurrentTextureState, 0xEEC);
CHECK_OFFSET(cPS2GraphicsMan, m_textureStateStack, 0xEF0);
CHECK_OFFSET(cPS2GraphicsMan, m_activeTextureState, 0xF00);
CHECK_OFFSET(cPS2GraphicsMan, m_constantColours, 0xF04);
CHECK_OFFSET(cPS2GraphicsMan, m_lastConstantColours, 0xF24);
CHECK_OFFSET(cPS2GraphicsMan, mSkipNextPageFlip, 0xF44);
CHECK_OFFSET(cPS2GraphicsMan, m_blendedMatrixHistory, 0xF48);
CHECK_OFFSET(cPS2GraphicsMan, m_blendedMatrixHistorySize, 0xF4C);
CHECK_OFFSET(cPS2GraphicsMan, mSpecTexID, 0x10A8);
CHECK_OFFSET(cPS2GraphicsMan, mPatchSpecTexID, 0x10AC);
CHECK_OFFSET(cPS2GraphicsMan, mViewportDepth, 0x10DC);
CHECK_OFFSET(cPS2GraphicsMan, mViewStack, 0x10E0);
CHECK_OFFSET(cPS2GraphicsMan, mViewStackIdx, 0x13E0);
CHECK_OFFSET(cPS2GraphicsMan, mCurrentView, 0x13E4);
CHECK_OFFSET(cPS2GraphicsMan, mpScratchpad, 0x13E8);
CHECK_OFFSET(cPS2GraphicsMan, mNumShdw, 0x13EC);
CHECK_OFFSET(cPS2GraphicsMan, mProjTextures, 0x13F0);
CHECK_OFFSET(cPS2GraphicsMan, mpDeferMan, 0x18F0);
CHECK_OFFSET(cPS2GraphicsMan, mTexMan, 0x18F4);
CHECK_OFFSET(cPS2GraphicsMan, mTextureUploaded, 0x18F8);
CHECK_OFFSET(cPS2GraphicsMan, mTextureAdded, 0x3838);
CHECK_OFFSET(cPS2GraphicsMan, unk_5778, 0x5778);
CHECK_OFFSET(cPS2GraphicsMan, mWorld, 0x5780);
CHECK_OFFSET(cPS2GraphicsMan, mView, 0x57C0);
CHECK_OFFSET(cPS2GraphicsMan, mGuardBandMatrix, 0x5800);
CHECK_OFFSET(cPS2GraphicsMan, mGuardScale, 0x5840);
CHECK_OFFSET(cPS2GraphicsMan, mGuardOffset, 0x5850);
CHECK_OFFSET(cPS2GraphicsMan, mViewProj, 0x5860);
CHECK_OFFSET(cPS2GraphicsMan, mNetMatrix, 0x58A0);
CHECK_OFFSET(cPS2GraphicsMan, mScreenScale, 0x58E0);
CHECK_OFFSET(cPS2GraphicsMan, mScreenOffset, 0x58F0);
CHECK_OFFSET(cPS2GraphicsMan, mScissor, 0x5900);
CHECK_OFFSET(cPS2GraphicsMan, mPerspFov, 0x5908);
CHECK_OFFSET(cPS2GraphicsMan, mPerspFar, 0x590C);
CHECK_OFFSET(cPS2GraphicsMan, mSortZFar, 0x5910);
CHECK_OFFSET(cPS2GraphicsMan, unk_5914, 0x5914);
CHECK_OFFSET(cPS2GraphicsMan, mSortZScale, 0x5920);
CHECK_OFFSET(cPS2GraphicsMan, mViewScreenMatrix, 0x5930);
CHECK_OFFSET(cPS2GraphicsMan, mViewScissor, 0x59B0);
CHECK_OFFSET(cPS2GraphicsMan, mNumViews, 0x59C0);
CHECK_OFFSET(cPS2GraphicsMan, NumDisplayModes, 0x59C4);
CHECK_OFFSET(cPS2GraphicsMan, CurrentDisplayMode, 0x59C8);
CHECK_OFFSET(cPS2GraphicsMan, DisplayModes, 0x59CC);
CHECK_OFFSET(cPS2GraphicsMan, mDither, 0x59D0);
CHECK_OFFSET(cPS2GraphicsMan, unk_59D4, 0x59D4);
CHECK_OFFSET(cPS2GraphicsMan, mDitherMatrix, 0x59E0);
CHECK_OFFSET(cPS2GraphicsMan, mFilterEnabled, 0x59E8);
CHECK_OFFSET(cPS2GraphicsMan, mBrightnessColour, 0x59EC);
CHECK_OFFSET(cPS2GraphicsMan, mScreenAlpha, 0x59F8);
CHECK_OFFSET(cPS2GraphicsMan, mScreenBrightness, 0x59FC);
CHECK_OFFSET(cPS2GraphicsMan, mVifCursor, 0x5A00);
CHECK_OFFSET(cPS2GraphicsMan, mVifHalfStart, 0x5A04);
CHECK_OFFSET(cPS2GraphicsMan, mpVifBuffRaw, 0x5A08);
CHECK_OFFSET(cPS2GraphicsMan, mVifBuffBase, 0x5A0C);
CHECK_OFFSET(cPS2GraphicsMan, mBuildIndex, 0x5A10);
CHECK_OFFSET(cPS2GraphicsMan, mGifCursor, 0x5A14);
CHECK_OFFSET(cPS2GraphicsMan, mGifHalfStart, 0x5A18);
CHECK_OFFSET(cPS2GraphicsMan, mpGifBuffRaw, 0x5A1C);
CHECK_OFFSET(cPS2GraphicsMan, mGifBuffBase, 0x5A20);
CHECK_OFFSET(cPS2GraphicsMan, mGifBuildIndex, 0x5A24);
CHECK_OFFSET(cPS2GraphicsMan, mStripPacketStart, 0x5A28);
CHECK_OFFSET(cPS2GraphicsMan, mStripCursor, 0x5A2C);
CHECK_OFFSET(cPS2GraphicsMan, mFBWidth, 0x5A30);
CHECK_OFFSET(cPS2GraphicsMan, mFBHeight, 0x5A34);
CHECK_OFFSET(cPS2GraphicsMan, mDisplayFormat, 0x5A38);
CHECK_OFFSET(cPS2GraphicsMan, mCurrentFBFormat, 0x5A3C);
CHECK_OFFSET(cPS2GraphicsMan, mCurrentZBFormat, 0x5A40);
CHECK_OFFSET(cPS2GraphicsMan, mInterlace, 0x5A44);
CHECK_OFFSET(cPS2GraphicsMan, mFieldMode, 0x5A46);
CHECK_OFFSET(cPS2GraphicsMan, mOutputMode, 0x5A48);
CHECK_OFFSET(cPS2GraphicsMan, unk_5A4A, 0x5A4A);
CHECK_OFFSET(cPS2GraphicsMan, mDTV, 0x5A4C);
CHECK_OFFSET(cPS2GraphicsMan, mFrameBufferWidth, 0x5A50);
CHECK_OFFSET(cPS2GraphicsMan, mDisplayWidth, 0x5A54);
CHECK_OFFSET(cPS2GraphicsMan, mDisplayHeight, 0x5A58);
CHECK_OFFSET(cPS2GraphicsMan, mDisplayBufferWidth, 0x5A5C);
CHECK_OFFSET(cPS2GraphicsMan, mMagV, 0x5A60);
CHECK_OFFSET(cPS2GraphicsMan, mMagH, 0x5A64);
CHECK_OFFSET(cPS2GraphicsMan, mDisplayPages, 0x5A68);
CHECK_OFFSET(cPS2GraphicsMan, mDrawPages, 0x5A6C);
CHECK_OFFSET(cPS2GraphicsMan, mZBufferPages, 0x5A70);
CHECK_OFFSET(cPS2GraphicsMan, mCurrentFrameCount, 0x5A74);
CHECK_OFFSET(cPS2GraphicsMan, mDrawBufferPage, 0x5A78);
CHECK_OFFSET(cPS2GraphicsMan, mDisplayBufferPage, 0x5A7C);
CHECK_OFFSET(cPS2GraphicsMan, mCurrentZBufferPage, 0x5A80);
CHECK_OFFSET(cPS2GraphicsMan, mCurrentFrameBufferPage, 0x5A84);
CHECK_OFFSET(cPS2GraphicsMan, mDisplayBufferAddress, 0x5A88);
CHECK_OFFSET(cPS2GraphicsMan, mKickState, 0x5A8C);
CHECK_OFFSET(cPS2GraphicsMan, mBufState, 0x5A90);
CHECK_OFFSET(cPS2GraphicsMan, mInFlightIndex, 0x5A98);
CHECK_OFFSET(cPS2GraphicsMan, mInFlightVif2, 0x5A9C);
CHECK_OFFSET(cPS2GraphicsMan, mInFlightGif2, 0x5AA0);
CHECK_OFFSET(cPS2GraphicsMan, mQueuedIndex, 0x5AA4);
CHECK_OFFSET(cPS2GraphicsMan, mQueuedVif1, 0x5AA8);
CHECK_OFFSET(cPS2GraphicsMan, mQueuedVif2, 0x5AAC);
CHECK_OFFSET(cPS2GraphicsMan, mQueuedGif1, 0x5AB0);
CHECK_OFFSET(cPS2GraphicsMan, mQueuedGif2, 0x5AB4);
CHECK_OFFSET(cPS2GraphicsMan, mMinFlipWait, 0x5AB8);
CHECK_OFFSET(cPS2GraphicsMan, mVblankCounter, 0x5ABC);
CHECK_OFFSET(cPS2GraphicsMan, mIntcHandlerId, 0x5AC0);
CHECK_OFFSET(cPS2GraphicsMan, mDmacHandlerId, 0x5AC4);
CHECK_OFFSET(cPS2GraphicsMan, mKickSema, 0x5AC8);
CHECK_OFFSET(cPS2GraphicsMan, mQueueMutex, 0x5ACC);
CHECK_OFFSET(cPS2GraphicsMan, mKickThreadId, 0x5AD0);
CHECK_OFFSET(cPS2GraphicsMan, unk_5AD4, 0x5AD4);
CHECK_OFFSET(cPS2GraphicsMan, mKickThreadStack, 0x5AE0);
CHECK_OFFSET(cPS2GraphicsMan, mClearColour, 0x6AE0);
CHECK_OFFSET(cPS2GraphicsMan, unk_6AE4, 0x6AE4);
CHECK_OFFSET(cPS2GraphicsMan, mScreenMatrix, 0x6AF0);
CHECK_OFFSET(cPS2GraphicsMan, mScreenWorld, 0x6B30);
CHECK_OFFSET(cPS2GraphicsMan, mClipMin, 0x6B70);
CHECK_OFFSET(cPS2GraphicsMan, mClipMax, 0x6B80);
CHECK_OFFSET(cPS2GraphicsMan, mMatricesValid, 0x6B90);
CHECK_OFFSET(cPS2GraphicsMan, mTVDisplayFormat, 0x6B94);
CHECK_OFFSET(cPS2GraphicsMan, unk_6BA8, 0x6BA8);
CHECK_OFFSET(cPS2GraphicsMan, mIrradianceInfo, 0x6BB0);
CHECK_OFFSET(cPS2GraphicsMan, unk_6C50, 0x6C50);
CHECK_OFFSET(cPS2GraphicsMan, unk_6C54, 0x6C54);
CHECK_OFFSET(cPS2GraphicsMan, mDepthFogInfo, 0x6C64);
CHECK_OFFSET(cPS2GraphicsMan, mScreenTint, 0x6CA4);
CHECK_OFFSET(cPS2GraphicsMan, mLightGlowInfo, 0x6CD4);
CHECK_OFFSET(cPS2GraphicsMan, mPhase2Callback, 0x6D0C);
CHECK_OFFSET(cPS2GraphicsMan, mPhase2CallbackArg, 0x6D10);
CHECK_OFFSET(cPS2GraphicsMan, mShinyBoarder, 0x6D14);
CHECK_OFFSET(cPS2GraphicsMan, unk_6D18, 0x6D18);
CHECK_OFFSET(cPS2GraphicsMan, mViewportStack, 0x6D20);
CHECK_SIZE(cPS2GraphicsMan, 0x75E0);

// The inline accessors (their out-of-line copies: render/all_in_one_render.cpp).
inline void cPS2GraphicsMan::SetVifCodeState(VifCodeState value) { m_pCurrentDrawState->vifCodeState(value); }
inline void cPS2GraphicsMan::SetFixAlpha(int alpha, unsigned int context)
{
    m_pCurrentDrawState->fixAlpha(alpha, context);
}

inline void cPS2GraphicsMan::updateNetMat()
{
    if (mMatricesValid == 0) {
        computeMatrices();
    }
}

// How far away a point is, 0 to 1023: the sort key of what must be drawn back to front.
inline int cPS2GraphicsMan::CalcSortZ(const t4Vector& point)
{
    int64_t sortZ;
    updateNetMat();
#if EE_INLINE_ASM
    __asm__ __volatile__(
        "lqc2      $vf5, %1\n"
        "lqc2      $vf10, %2\n"
        "lqc2      $vf1, 0x0(%3)\n"
        "lqc2      $vf2, 0x10(%3)\n"
        "lqc2      $vf3, 0x20(%3)\n"
        "lqc2      $vf4, 0x30(%3)\n"
        "vmulax.xyzw ACC, $vf1, $vf10x\n"
        "vmadday.xyzw ACC, $vf2, $vf10y\n"
        "vmaddaz.xyzw ACC, $vf3, $vf10z\n"
        "vmaddw.xyzw $vf11, $vf4, $vf10w\n"
        "vmulw.w    $vf11, $vf11, $vf5w\n"
        "vmaxx.w    $vf11, $vf11, $vf0x\n"
        "vminix.w   $vf11, $vf11, $vf5x\n"
        "vftoi0.xyzw $vf11, $vf11\n"
        "vmtir      $vi1, $vf11w\n"
        "cfc2.ni    %0, $vi1\n"
        : "=&r"(sortZ)
        : "m"(mSortZScale), "m"(point), "r"(&mNetMatrix)
        : "memory");
#else
    t4Vector clipPoint = mNetMatrix * point;
    float depth = MinOf(MaxOf(clipPoint.w * mSortZScale.w, 0.0f), mSortZScale.x);
    sortZ = (int)depth & 0xFFFF;    // vmtir keeps the low 16 bits: VU0 integer registers are 16-bit
#endif /* EE_INLINE_ASM */
    return (int)sortZ;
}

// Sends a batch's matrices to the characters' program and lets it prepare them.
inline void cPS2GraphicsMan::SetBlendMatrices(const tMpfMatrixBlock* block, const t4Matrix* mats, ulong*& packet)
{
    int count = block->mNumMatrices;
    const int* ids = block->mMatrixIds;
    ulong* out = packet;
    out[0] = DMA_TAG(kDMATag_CNT, count * 4 + 2);
    out[1] = 0;
    out[2] = VIF_PAIR(0, VIF_CODE(kVIF_FLUSHE, 0, 0));
    out[3] = VIF_PAIR(VIF_PACK_EVENLY, VIF_UNPACK_QUADS(count * 4, 0x11));
    out += 4;
    for (int i = 0; i < count; i++) {
        Mat4CopyVolatile((t4Matrix*)out, &mats[ids[i]]);
        out += 8;
    }
    out[0] = VIF_PAIR(VIF_CODE(kVIF_UNPACK | kVIF_UNPACK_S_32, 1, 0x3FF), count);
    out[1] = VIF_PAIR(VIF_MSCAL(D_80), VIF_MSCAL(D_70));
    out += 2;
    packet = out;
}

// Which sides of the view a point on the screen is off, a bit for each; 0: it is in view. (z and w are larger nearer.)
inline int cPS2GraphicsMan::projOutCode(const t4Vector& point)
{
    int code = 0;
    if (point.x < mClipMin.x) {
        code |= kClip_Left;
    }
    if (mClipMax.x < point.x) {
        code |= kClip_Right;
    }
    if (point.y < mClipMin.y) {
        code |= kClip_Top;
    }
    if (mClipMax.y < point.y) {
        code |= kClip_Bottom;
    }
    if (point.w < 0.0f) {
        code ^= kClip_Behind;
    } else {
        if (point.z > mClipMin.z) {
            code |= kClip_Near;
        }
        if (point.z < mClipMax.z) {
            code |= kClip_Far;
        }
    }
    return code;
}

// Submits a packet, to be drawn with the current draw state, view and scissor. @p more: right after the packet before
// it, whatever the sorting does. A full list drops it.
inline void cPS2GraphicsMan::AddDMAToWorld(ulong* start, ulong* end, bool more)
{
    sDrawState* state = m_pCurrentDrawState;
    cPS2DeferManager* deferMan = mpDeferMan;
    if (deferMan->mNumSubmitDMA < cPS2DeferManager::kMaxSubmitDMA) {
        state->viewPort(deferMan->mActivePortIndex);
        int viewIndex = deferMan->mActiveViewIndex;
        // Its place, seen past the cache. (An integer sum: indexing the array swaps the operands.)
        int offset = deferMan->mNumSubmitDMA++ * sizeof(tDeferSubmit);
        tDeferSubmit* submit = (tDeferSubmit*)(offset + (int)UNCACHED(deferMan->mSubmits));
        submit->mDrawState = *state;
        submit->mPacket = start;
        submit->mTail = end;
        submit->mViewIndex = viewIndex;
        submit->mContinuation = more;
    }
}

// The one renderer, twice: as the game keeps it, and as cGraphicsMan's constructor does.
extern cPS2GraphicsMan* GrMan;
extern cPS2GraphicsMan* cGraphicsMan_TheGraphicsMan;

extern void* cPS2GraphicsMan_vtbl[];

extern "C" int morton_spreadByte(int value);
extern "C" void* cPS2GraphicsMan_cPS2GraphicsMan(cPS2GraphicsMan* self);
void cPS2GraphicsMan__cPS2GraphicsMan(void* vself, int flags) __asm__("cPS2GraphicsMan__cPS2GraphicsMan__FPv");

#endif /* RENDER_PS2GRAPHICSMAN_H */
