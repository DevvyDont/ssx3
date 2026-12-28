// Host platform layer: plat/gfx, the null renderer (see nullgraphicsman.h).
//
// Each slot is one of three kinds:
//   - state the game reads back, kept for real: the display mode and TV format, the screen offset, the view and
//     viewport stacks (the view math is the PS2 class's: render/font.cpp's SetView / RotateView), texture ids, sizes
//     and the described texels, the frame counter, the irradiance and light matrices;
//   - a slot the PS2 class leaves to cGraphicsMan: the game's base body runs (cGraphicsMan::X);
//   - drawing and GS / VU work: nothing. TODO(plat/gfx) marks what the D3D11 renderer fills in.
// Every slot counts its calls (GFX_SLOT); SSX3_GFX_LOG=1 logs each one's first call and prints the counts at the end.


#include <string.h>

#include "nullgraphicsman.h"
#include "framepace.h"                  // GfxPaceSetGameplay
#include "gfxdraw.h"                    // GfxDisplayAspect
#include "../plat/console.h"
#include "../plat/hostlog.h"
#include "../plat/settings.h"

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "placementnew.h"
#include "charcache.h"                 // GfxBlendDump, GfxCharsEnabled
#include "vu0prog.h"                    // Vu0ClipBox: the VU0 box-clip program cPS2GraphicsMan::ClipBoundBox runs

/** Round O2: the game's pause flags (cPauseState_FlagsTable[the pause state]): 0 while nothing is paused. */
extern int cPauseState_Flags;

/**
 * Round O2: pc/fov.cpp, the fov setting: the factor on a perspective projection's scale, 1 (the PS2's view) unless
 * the projection is the player's riding camera (round W1: decided per call, from the game's camera state).
 */
extern "C" float PcFovScale(float halfFov);

/** Round W1: pc/cutscene.cpp, cutscene_letterbox: 1 shows the game's cut-scene TV format, 0 keeps the regular one. */
extern "C" int PcCutSceneLetterbox(void);

extern int cMoviePlayer_m_isPlaying;    // round S10: a movie plays (movie/movieplayer: startPlay / purge)
#pragma clang diagnostic pop

extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
#include "../plat/arena.h"         // PlatHostObjectAlloc (round N0E)
extern "C" void fSinCos(float* s, float* c, float angle);      // bx/math3d.cpp: the game's own sine / cosine
extern sDrawState gDefaultDrawState __asm__("sDrawState_s_defaultDrawState");   // cGraphicsMan's ctor builds it

// ---- the factory ------------------------------------------------------------------------------------------------

/**
 * The null renderer in the host heap, a 0x75E0-byte stand-in (the PS2's cPS2GraphicsMan) in the game's (round N0E:
 * PlatHostObjectAlloc); cGraphicsMan_construct, in pcgraphicsman.cpp, makes it with SSX3_GFX=null. The base
 * constructor publishes it in cGraphicsMan_TheGraphicsMan.
 */
cGraphicsMan* NullGraphicsManConstruct()
{
    void* mem = PlatHostObjectAlloc(sizeof(cNullGraphicsMan), 0x75E0, "PS2GraphicsMan", 0);
    return new (mem) cNullGraphicsMan;
}

// ---- construction and display -----------------------------------------------------------------------------------

cNullGraphicsMan::cNullGraphicsMan()
{
    memset(mTextures, 0, sizeof mTextures);
    for (int i = kFirstNonBindTexture; i < kMaxTextures; i++)
        mTextures[i].mNextFree = i + 1;
    mNonBindFreeHead = kFirstNonBindTexture;
    mTextureMemType = 0;
    mLockedTexture = -1;
    mFrameCount = 0;
    mHorPlus = 1.0f;
    mRaceViews = 0;
    mDisplayMode = 0;
    mDTV = 0;
    mClearColour.R = mClearColour.G = mClearColour.B = 0.0f;
    mDisplayFilter.mEnabled = 1;    // cPS2GraphicsMan::Init's values
    mDisplayFilter.mColour[0] = mDisplayFilter.mColour[1] = mDisplayFilter.mColour[2] = 128;
    mDisplayFilter.mScreenAlpha = 128;
    mDisplayFilter.mBrightness = 1.0f;
    memset(&mIrradiance, 0, sizeof mIrradiance);
    mLightMats = 0;
    static t4Matrix sPalette[kMaxPalette];  // one renderer per run
    mPalette = sPalette;
    mPaletteSize = 0;
    mLensFxCallback = 0;
    mLensFxParam = 0;
    mViewportDepth = 0;
    mViewDepth = 0;
    memset(mViewStack, 0, sizeof mViewStack);
    for (int i = 0; i < 4; i++)
        mViewStack[0].row[i].x = mViewStack[0].row[i].y = mViewStack[0].row[i].z = mViewStack[0].row[i].w = 0.0f;
    mViewStack[0].row[0].x = mViewStack[0].row[1].y = mViewStack[0].row[2].z = mViewStack[0].row[3].w = 1.0f;
    memset(&mViewport, 0, sizeof mViewport);
    mViewport.mFov = 1.0f;
    mViewport.mMinZ = 1.0f;
    mViewport.mMaxZ = 1000.0f;
    mViewport.mScreen.row[0].x = mViewport.mScreen.row[1].y = 1.0f;     // until a projection is set: pixels
    mViewport.mScreen.row[2].z = -1.0f;
    mViewport.mScreen.row[3].z = mViewport.mScreen.row[3].w = 1.0f;
    memset(&mScreenWorld, 0, sizeof mScreenWorld);
    memset(&mWorld, 0, sizeof mWorld);
    memset(&mGuardBandMatrix, 0, sizeof mGuardBandMatrix);
    memset(&mNetMatrix, 0, sizeof mNetMatrix);
    mMatricesValid = 0;
    memset(&mTVDisplayFormat, 0, sizeof mTVDisplayFormat);
    mTVCutSceneSet = 0;
    setTVFormat(GM_FULLSCREEN);
    resetViewport();
}

cNullGraphicsMan::~cNullGraphicsMan()
{
}

/** Init (PS2: the kick thread, interrupt handlers, VU programs, VRAM heaps, the display mode): nothing to start. */
void cNullGraphicsMan::Init()
{
    GFX_SLOT("Init", " ");
    HostLog("gfx", "null renderer: %dx%d, nothing is drawn (cNullGraphicsMan at the cGraphicsMan_construct seam)",
            kScreenWidth, kScreenHeight);
}

void cNullGraphicsMan::Purge()
{
    GFX_SLOT("Purge", " ");
}

/** The one display mode: 640 x 448 (the PS2 build's NTSC field-mode frame buffer). */
bool cNullGraphicsMan::SetDisplayMode1(int idx)
{
    GFX_SLOT("SetDisplayMode1", "%d", idx);
    if (idx != 0)
        return false;
    mDisplayMode = idx;
    return true;
}

int cNullGraphicsMan::GetDisplayMode1()
{
    GFX_SLOT("GetDisplayMode1", " ");
    return mDisplayMode;
}

const char* cNullGraphicsMan::GetDisplayModeName(int mode)
{
    GFX_SLOT("GetDisplayModeName", "%d", mode);
    return "640x448 (null)";
}

int cNullGraphicsMan::GetNumDisplayModes()
{
    GFX_SLOT("GetNumDisplayModes", " ");
    return 1;
}

void cNullGraphicsMan::SetDTV(bool enable)
{
    GFX_SLOT("SetDTV", "%d", (int)enable);
    mDTV = enable;
}

bool cNullGraphicsMan::GetDTV() const
{
    GFX_SLOT("GetDTV", " ");
    return mDTV != 0;
}

unsigned int cNullGraphicsMan::GetScreenWidth()
{
    GFX_SLOT("GetScreenWidth", " ");
    return kScreenWidth;
}

unsigned int cNullGraphicsMan::GetScreenHeight()
{
    GFX_SLOT("GetScreenHeight", " ");
    return kScreenHeight;
}

void cNullGraphicsMan::SetScreenOffset(int xoffset, int yoffset)
{
    GFX_SLOT("SetScreenOffset", "%d, %d", xoffset, yoffset);
    cGraphicsMan::SetScreenOffset(xoffset, yoffset);
}

int cNullGraphicsMan::GetScreenXOffset()
{
    GFX_SLOT("GetScreenXOffset", " ");
    return cGraphicsMan::GetScreenXOffset();
}

int cNullGraphicsMan::GetScreenYOffset()
{
    GFX_SLOT("GetScreenYOffset", " ");
    return cGraphicsMan::GetScreenYOffset();
}

void cNullGraphicsMan::SetScreenClearColour(const tRGB& col)
{
    GFX_SLOT("SetScreenClearColour", "%g, %g, %g", col.R, col.G, col.B);
    mClearColour = col;
}

void cNullGraphicsMan::SetAIUpdatesPerRender(int aiUpdatesPerRender)
{
    GFX_SLOT("SetAIUpdatesPerRender", "%d", aiUpdatesPerRender);
    cGraphicsMan::SetAIUpdatesPerRender(aiUpdatesPerRender);
}

int cNullGraphicsMan::sRenderCount;
int cNullGraphicsMan::sDiscard;
int cNullGraphicsMan::sUiOnly;

// round N1D: GfxSetDrawXform's source, and the body transform of the open SetViewportZBias bracket
static tGfxDrawXformFn sDrawXform;
static int sBodyXformOn;
static t4Matrix sBodyXform;

void GfxSetDrawXform(tGfxDrawXformFn fn)
{
    sDrawXform = fn;
    sBodyXformOn = 0;
}

/**
 * IsRenderReady (PS2: a packet build buffer is free): always. Frame pacing is the execution manager's vblank wait.
 * Counts the renders begun (renderCount: online rollback).
 */
bool cNullGraphicsMan::IsRenderReady()
{
    GFX_SLOT("IsRenderReady", " ");
    sRenderCount++;
    return true;
}

/** IsRenderIdle (PS2: the DMA kick thread has sent every queued frame): nothing is ever queued. */
bool cNullGraphicsMan::IsRenderIdle()
{
    GFX_SLOT("IsRenderIdle", " ");
    return true;
}

void cNullGraphicsMan::FlushRenderer()
{
    GFX_SLOT("FlushRenderer", " ");
    cGraphicsMan::FlushRenderer();
}

/**
 * DrawFrame ends the frame. Like the PS2's: the viewport back to the whole screen, the frame lock released, the
 * current draw state back to the default; the frame counter (PS2: counted per displayed frame) advances.
 * (The PC renderer draws and presents its frame first: cPCGraphicsMan::DrawFrame.)
 */
void cNullGraphicsMan::DrawFrame()
{
    GFX_SLOT("DrawFrame", " ");
    resetViewport();
    mLockedTexture = -1;
    *m_pCurrentDrawState = gDefaultDrawState;
    mFrameCount++;
    applyTVFormat();                        // round W1: a cutscene_letterbox change applies from the next frame
    float aspect = GfxDisplayAspect();
    // Round S10: menus too (widescreen=1), while no movie plays (movies are 4:3); widescreen=race: races only.
    static int sWideMenus = -1;
    static unsigned int sGen;               // round O2: read again when the settings change
    if (sWideMenus < 0 || sGen != PlatSettingsGeneration())
        sGen = PlatSettingsGeneration(), sWideMenus = strcmp(PlatSetting("widescreen"), "race") != 0;
    int wide = mRaceViews || (sWideMenus && cMoviePlayer_m_isPlaying <= 0);
    mHorPlus = wide && aspect > 1.3334f ? (4.0f / 3.0f) / aspect : 1.0f;
    if (sDiscard) {                         // a re-simulated tick's (online rollback): no picture follows it
        mRaceViews = 0;
        return;
    }
    GfxPaceSetGameplay(mRaceViews && cPauseState_Flags == 0);  // round O2: fps in a race, else menu_fps too
    mRaceViews = 0;
    PlatConsoleFrame();                     // the dev console's commands, between frames (round C1; plat/console.h)
}

/** The PS2's GM_FULLSCREEN / GM_WIDESCREEN (letterbox) / GM_ANIMORPHIC values (cPS2GraphicsMan::SetTVDisplayFormat). */
void cNullGraphicsMan::SetTVDisplayFormat(int df)
{
    GFX_SLOT("SetTVDisplayFormat", "%d", df);
    setTVFormat(df);
}

/**
 * SetTVDisplayFormat's values on the format in effect (other values of @p df change only mDisplayFormat, as on the
 * PS2). Round W1: they are the regular format (mTVRegular), and they end any cut-scene request.
 */
void cNullGraphicsMan::setTVFormat(int df)
{
    tTVDisplayFormat f = mTVDisplayFormat;
    f.mDisplayFormat = df;
    switch (df) {
    case GM_FULLSCREEN:
        f.mfTVYOffset = 0.0f;
        f.mfTVYScale = 1.0f;
        f.mfXAspectAdjust = 1.0f;
        f.mfYAspectAdjust = 1.0f;
        break;
    case GM_WIDESCREEN:
        f.mfTVYOffset = 0.125f;
        f.mfTVYScale = 0.75f;
        f.mfXAspectAdjust = 0.75f;
        f.mfYAspectAdjust = 0.75f;
        break;
    case GM_ANIMORPHIC:
        f.mfXAspectAdjust = 0.75f;
        f.mfTVYOffset = 0.0f;
        f.mfTVYScale = 1.0f;
        f.mfYAspectAdjust = 1.0f;
        break;
    }
    mTVRegular = f;
    mTVCutSceneSet = 0;
    applyTVFormat();
}

/**
 * The PS2's copy of a whole format. Only cCutSceneTransitionMan calls it (ForceToCutSceneMode, its blend in update,
 * ForceToRegularMode): round W1 keeps the request in mTVCutScene and shows it only with cutscene_letterbox.
 */
void cNullGraphicsMan::SetTVDisplayFormat1(const tTVDisplayFormat& tvdf)
{
    GFX_SLOT("SetTVDisplayFormat1", "%d", tvdf.mDisplayFormat);
    mTVCutScene = tvdf;
    mTVCutSceneSet = 1;
    applyTVFormat();
}

/**
 * Round W1: the TV format in effect (mTVDisplayFormat): the last SetTVDisplayFormat1 request while one stands and
 * PcCutSceneLetterbox() (pc/cutscene.cpp: the game's cut-scene letterbox and squash, the PS2's), else the regular
 * format, so cut scenes keep the gameplay's picture. The game reads back the format in effect (GetTVDisplayFormat):
 * the cut-scene manager's next regular copy, the HUD's letterbox scaling and the transitions' band agree with it.
 */
void cNullGraphicsMan::applyTVFormat()
{
    mTVDisplayFormat = mTVCutSceneSet && PcCutSceneLetterbox() ? mTVCutScene : mTVRegular;
}

const tTVDisplayFormat* cNullGraphicsMan::GetTVDisplayFormat()
{
    GFX_SLOT("GetTVDisplayFormat", " ");
    return &mTVDisplayFormat;
}

// ---- viewport and view ------------------------------------------------------------------------------------------

/** The whole screen, the screen offset applied (DrawFrame's ResetViewport: SetViewportWindow1(0, 0, w, h, 1)). */
void cNullGraphicsMan::resetViewport()
{
    mViewport.mWindow.X = m_screenOffset[0];
    mViewport.mWindow.Y = m_screenOffset[1];
    mViewport.mWindow.W = (float)kScreenWidth;
    mViewport.mWindow.H = (float)kScreenHeight;
    setScissor(mViewport.mWindow.X, mViewport.mWindow.Y, mViewport.mWindow.W, mViewport.mWindow.H);
}

/** cPS2GraphicsMan::setClippedScissor: the rectangle clipped to the screen, as x, y, w, h. */
void cNullGraphicsMan::setScissor(float x, float y, float w, float h)
{
    if (x < 0.0f)
        w += x, x = 0.0f;
    if (y < 0.0f)
        h += y, y = 0.0f;
    int ix = (int)x, iy = (int)y, iw = (int)w, ih = (int)h;
    int* sc = mViewport.mScissor;
    sc[0] = ix < kScreenWidth - 1 ? ix : kScreenWidth - 1;
    sc[1] = iy < kScreenHeight - 1 ? iy : kScreenHeight - 1;
    sc[2] = iw < 0 ? 0 : (iw < kScreenWidth - sc[0] ? iw : kScreenWidth - sc[0]);
    sc[3] = ih < 0 ? 0 : (ih < kScreenHeight - sc[1] ? ih : kScreenHeight - sc[1]);
}

void cNullGraphicsMan::PushViewport()
{
    GFX_SLOT("PushViewport", "depth %d", mViewportDepth);
    if (mViewportDepth >= kViewportStackDepth)
        HostFatal("gfx", "PushViewport: stack full (%d)", kViewportStackDepth);
    mViewportStack[mViewportDepth++] = mViewport;
}

void cNullGraphicsMan::PopViewport()
{
    GFX_SLOT("PopViewport", "depth %d", mViewportDepth);
    if (mViewportDepth <= 0)
        HostFatal("gfx", "PopViewport: stack empty");
    mViewport = mViewportStack[--mViewportDepth];
    invalidateMatrices();
}

/**
 * cPS2GraphicsMan::SetViewportWindow keeps the window inside the TV format's safe band (formats 0-2): the top at least
 * mfTVYOffset * 448 and the height at most mfTVYScale * 448. (It also ignores @p applyScreenOffset; the host applies
 * it, which makes no difference while the screen offset is 0, as it is in retail.)
 */
void cNullGraphicsMan::SetViewportWindow(float x, float y, float w, float h, int applyScreenOffset)
{
    GFX_SLOT("SetViewportWindow", "%g, %g, %g, %g, %d", x, y, w, h, applyScreenOffset);
    int df = mTVDisplayFormat.mDisplayFormat;
    if (df >= 0 && df < 3) {
        float top = mTVDisplayFormat.mfTVYOffset * (float)kScreenHeight;
        float maxh = mTVDisplayFormat.mfTVYScale * (float)kScreenHeight;
        if (y < top || h > maxh) {
            static int sLogged;
            if (!sLogged++)
                HostLog("gfx", "SetViewportWindow(%g, %g, %g, %g): kept inside the TV band as the PS2 does", x, y,
                        w, h);
            y = y < top ? top : y;
            h = h > maxh ? maxh : h;
        }
    }
    mViewport.mWindow.X = applyScreenOffset ? x + m_screenOffset[0] : x;
    mViewport.mWindow.Y = applyScreenOffset ? y + m_screenOffset[1] : y;
    mViewport.mWindow.W = w;
    mViewport.mWindow.H = h;
    setScissor(mViewport.mWindow.X, mViewport.mWindow.Y, w, h);
}

/** cPS2GraphicsMan::SetViewportWindow1: the rectangle through SetViewportWindow (slot 23). */
void cNullGraphicsMan::SetViewportWindow1(const tRect& rect, int applyScreenOffset)
{
    GFX_SLOT("SetViewportWindow1", "%g, %g, %g, %g, %d", rect.X, rect.Y, rect.W, rect.H, applyScreenOffset);
    SetViewportWindow(rect.X, rect.Y, rect.W, rect.H, applyScreenOffset);
}

void cNullGraphicsMan::SetViewportPerspective(float fov, float minz, float maxz)
{
    GFX_SLOT("SetViewportPerspective", "%g, %g, %g", fov, minz, maxz);
    mViewport.mFov = fov;
    mViewport.mMinZ = minz;
    mViewport.mMaxZ = maxz;
    mViewport.mOrthographic = 0;
    // cPS2GraphicsMan::SetViewportPerspective's mScreenMatrix in pixels: scale (w / 2) / tan(fov), the vertical one
    // times the screen's height * 4/3 / width, both times the TV format's aspect adjustments; centred on the window
    const tRect& win = mViewport.mWindow;
    float sx = (win.W * 0.5f) / (__builtin_sinf(fov) / __builtin_cosf(fov));
    float sy = sx * ((float)kScreenHeight * 1.3333334f / (float)kScreenWidth);
    int df = mTVDisplayFormat.mDisplayFormat;
    if (df >= 0 && df < 3) {
        sx *= mTVDisplayFormat.mfXAspectAdjust;
        sy *= mTVDisplayFormat.mfYAspectAdjust;
    }
    sx *= horPlus();
    // round J2: the fov setting as setPerspectiveProjection takes it (the records' matrices), so the immediate draws
    // (screenWorld: board trails, the wake, ribbons, particles, sprites, lines) stay on the scene they belong to;
    // round W1: one factor per call, from the camera the game projects now (pc/fov.cpp: riding cameras only)
    float fovK = PcFovScale(fov);
    sx *= fovK;
    sy *= fovK;
    float zA = -minz / (maxz - minz);       // GS depth / its range: 1 at minz, 0 at maxz
    t4Matrix& m = mViewport.mScreen;
    memset(&m, 0, sizeof m);
    m.row[0].x = sx;
    m.row[1].y = -sy;
    m.row[2].x = win.W * 0.5f + win.X;
    m.row[2].y = win.H * 0.5f + win.Y;
    m.row[2].z = zA;
    m.row[2].w = 1.0f;
    m.row[3].z = -maxz * zA;
    setScissor(win.X, win.Y, win.W, win.H);
    setPerspectiveProjection(fov, minz, maxz, fovK);
}

/**
 * Round S8: the Hor+ factor on a perspective projection's horizontal scale (mHorPlus), less the game's anamorphic
 * 0.75 when GM_ANIMORPHIC set it (the picture's real shape replaces the TV's).
 */
float cNullGraphicsMan::horPlus() const
{
    if (mHorPlus == 1.0f)
        return 1.0f;
    if (mTVDisplayFormat.mDisplayFormat == GM_ANIMORPHIC && mTVDisplayFormat.mfXAspectAdjust > 0.0f)
        return mHorPlus / mTVDisplayFormat.mfXAspectAdjust;
    return mHorPlus;
}

/** The 4-float vector (@p x, @p y, @p z, @p w). */
static t4Vector Vec4(float x, float y, float z, float w)
{
    t4Vector v;
    v.x = x, v.y = y, v.z = z, v.w = w;
    return v;
}

/** The PS2's depth constants: the 24-bit Z range and half of it, less the GS's 280 units (kGS_PSMZ24). */
static const float kZScale = 16777215.0f;
static const float kZLo = -8388467.5f;
static const float kZHi = 8388467.5f;

/**
 * cPS2GraphicsMan::SetViewportPerspective's matrices (render/ps2graphicsman.cpp), formula for formula: the GS screen
 * matrix and its bounds, the GL-style mViewProj, the screen scale / offset, the guard-band mView with its scale /
 * offset and the sort constants. The window is the current one; the depth bias is the viewport's. @p fovK is the fov
 * setting's factor on both scales (PcFovScale; 1: the PS2's view), the one SetViewportPerspective's mScreen took.
 */
void cNullGraphicsMan::setPerspectiveProjection(float fov, float zNear, float zFar, float fovK)
{
    sProjection& pr = mViewport.mProj;
    float x = mViewport.mWindow.X, y = mViewport.mWindow.Y, w = mViewport.mWindow.W, h = mViewport.mWindow.H;
    pr.mPerspFar = zFar;
    pr.mPerspFov = fov;
    float aspect = (float)kScreenHeight * 1.3333334f / (float)kScreenWidth;
    float sinFov, cosFov;
    fSinCos(&sinFov, &cosFov, fov);
    float sx = (w * 0.5f) / (sinFov / cosFov);
    float sy = sx * aspect;
    int df = mTVDisplayFormat.mDisplayFormat;
    if (df >= 0 && df < 3) {
        sx *= mTVDisplayFormat.mfXAspectAdjust;
        sy *= mTVDisplayFormat.mfYAspectAdjust;
    }
    sx *= horPlus();
    sx *= fovK;
    sy *= fovK;
    float offX = 32768.0f - (float)(kScreenWidth * 8);
    float offY = 32768.0f - (float)(kScreenHeight * 8);
    float zA = (-kZScale * zNear) / (zFar - zNear);
    float zB = -zFar * zA + mViewport.mZBias;
    t4Matrix& sm = pr.mScreenMatrix;
    sm.row[0] = Vec4(sx * 16.0f, 0.0f, 0.0f, 0.0f);
    sm.row[1] = Vec4(0.0f, -sy * 16.0f, 0.0f, 0.0f);
    sm.row[2] = Vec4((w * 0.5f + x) * 16.0f + offX, (h * 0.5f + y) * 16.0f + offY, zA, 1.0f);
    sm.row[3] = Vec4(0.0f, 0.0f, zB, 0.0f);
    pr.mClipMin = Vec4(x * 16.0f + offX, y * 16.0f + offY, zA * zNear + zB, 1.0f / zNear);
    pr.mClipMax = Vec4((x + w) * 16.0f + offX, (y + h) * 16.0f + offY, zA * zFar + zB, 1.0f / zFar);
    float aspect2 = aspect * (w / h);
    float px = 1.0f / __builtin_tanf(fov);
    float py = 1.0f / __builtin_tanf(fov) * aspect2;
    if (df >= 0 && df < 3) {
        px *= mTVDisplayFormat.mfXAspectAdjust;
        py *= mTVDisplayFormat.mfYAspectAdjust;
    }
    px *= horPlus();
    px *= fovK;
    py *= fovK;
    float sw = (float)kScreenWidth;
    float cx = (w * 0.5f - sw * 0.5f) + x;
    float sh = (float)kScreenHeight;
    float cy = (h * 0.5f - sh * 0.5f) + y;
    float zz = (zFar + zNear) / (zFar - zNear);
    float zw = -(2.0f * zFar * zNear) / (zFar - zNear);
    pr.mViewProj.row[0] = Vec4(px, 0.0f, 0.0f, 0.0f);
    pr.mViewProj.row[1] = Vec4(0.0f, py, 0.0f, 0.0f);
    pr.mViewProj.row[2] = Vec4(0.0f, 0.0f, zz, 1.0f);
    pr.mViewProj.row[3] = Vec4(0.0f, 0.0f, zw, 0.0f);
    pr.mScreenScale = Vec4(w * 0.5f, -(h * 0.5f), kZLo, 0.0f);
    pr.mScreenOffset = Vec4(cx + 2047.5f, cy + 2047.5f, kZHi + mViewport.mZBias, 0.0f);
    float gw = 2048.0f - 2.0f * __builtin_fabsf(cx);
    float gh = 2048.0f - 2.0f * __builtin_fabsf(cy);
    pr.mGuardView.row[0] = Vec4((w / gw) * px, 0.0f, 0.0f, 0.0f);
    pr.mGuardView.row[1] = Vec4(0.0f, (h / gh) * py, 0.0f, 0.0f);
    pr.mGuardView.row[2] = Vec4(0.0f, 0.0f, zz, 1.0f);
    pr.mGuardView.row[3] = Vec4(0.0f, 0.0f, zw, 0.0f);
    pr.mGuardScale = Vec4(gw * 0.5f, -(gh * 0.5f), kZLo, 0.0f);
    pr.mGuardOffset = Vec4(cx + 2047.5f, cy + 2047.5f, kZHi + mViewport.mZBias, 0.0f);
    pr.mSortZFar = 40000.0f;
    pr.mSortZScale = Vec4(1023.0f, 0.0f, 0.0f, 1023.0f / 40000.0f);
    invalidateMatrices();
}

/**
 * cPS2GraphicsMan::SetViewportOrthographic's matrices: the box (@p cx, @p cy, @p fx x @p fy) onto the window, depth
 * from @p zNear (Z) to @p zFar (0), y down; mPerspFar / mPerspFov are left as they were.
 */
void cNullGraphicsMan::setOrthographicProjection(float cx, float cy, float fx, float fy, float zNear, float zFar)
{
    sProjection& pr = mViewport.mProj;
    float x = mViewport.mWindow.X, y = mViewport.mWindow.Y, w = mViewport.mWindow.W, h = mViewport.mWindow.H;
    float offX = 32768.0f - (float)(kScreenWidth * 8);
    float offY = 32768.0f - (float)(kScreenHeight * 8);
    float sx = w / fx * 16.0f;
    float sy = h / fy * 16.0f;
    float zA = -kZScale / (zFar - zNear);
    float zB = -zFar * zA;
    t4Matrix& sm = pr.mScreenMatrix;
    sm.row[0] = Vec4(sx, 0.0f, 0.0f, 0.0f);
    sm.row[1] = Vec4(0.0f, sy, 0.0f, 0.0f);
    sm.row[2] = Vec4(0.0f, 0.0f, zA, 0.0f);
    sm.row[3] = Vec4(x * 16.0f - sx * cx + offX, y * 16.0f - sy * cy + offY, zB, 1.0f);
    pr.mClipMin = Vec4(x * 16.0f + offX, y * 16.0f + offY, zA * zNear + zB, 1.0f);
    pr.mClipMax = Vec4((x + w) * 16.0f + offX, (y + h) * 16.0f + offY, zA * zFar + zB, 1.0f);
    float px = 2.0f / fx;
    float py = 2.0f / fy;
    float sw = (float)kScreenWidth;
    float ox = (w * 0.5f - sw * 0.5f) + x;
    float sh = (float)kScreenHeight;
    float oy = (h * 0.5f - sh * 0.5f) + y;
    float zz = 2.0f / (zFar - zNear);
    float zw = -(zFar + zNear) / (zFar - zNear);
    pr.mViewProj.row[0] = Vec4(px, 0.0f, 0.0f, 0.0f);
    pr.mViewProj.row[1] = Vec4(0.0f, py, 0.0f, 0.0f);
    pr.mViewProj.row[2] = Vec4(0.0f, 0.0f, zz, 0.0f);
    pr.mViewProj.row[3] = Vec4(-1.0f, -1.0f, zw, 1.0f);
    pr.mScreenScale = Vec4(w * 0.5f, h * 0.5f, kZLo, 0.0f);
    float tx = (ox + 2047.5f) - cx * w / fx;
    float ty = (oy + 2047.5f) - cy * h / fy;
    pr.mScreenOffset = Vec4(tx, ty, kZHi, 0.0f);
    float gw = 2048.0f - 2.0f * __builtin_fabsf(ox);
    float gh = 2048.0f - 2.0f * __builtin_fabsf(oy);
    float gx = w / gw;
    float gy = h / gh;
    pr.mGuardView.row[0] = Vec4(gx * px, 0.0f, 0.0f, 0.0f);
    pr.mGuardView.row[1] = Vec4(0.0f, gy * py, 0.0f, 0.0f);
    pr.mGuardView.row[2] = Vec4(0.0f, 0.0f, zz, 0.0f);
    pr.mGuardView.row[3] = Vec4(-gx, -gy, zw, 1.0f);
    pr.mGuardScale = Vec4(gw * 0.5f, gh * 0.5f, kZLo, 0.0f);
    pr.mGuardOffset = Vec4(tx, ty, kZHi, 0.0f);
    pr.mSortZFar = 40000.0f;
    pr.mSortZScale = Vec4(1023.0f, 0.0f, 0.0f, 1023.0f / 40000.0f);
    invalidateMatrices();
}

/** The box (@p x, @p y, @p w, @p h) maps onto the current window; @p adjustForSafeZone / @p scaleForFE unused. */
void cNullGraphicsMan::SetViewportOrthographic(float x, float y, float w, float h, float minz, float maxz,
                                               int adjustForSafeZone, int scaleForFE)
{
    GFX_SLOT("SetViewportOrthographic", "%g, %g, %g, %g, %g, %g, %d, %d", x, y, w, h, minz, maxz, adjustForSafeZone,
             scaleForFE);
    mViewport.mMinZ = minz;
    mViewport.mMaxZ = maxz;
    mViewport.mOrthographic = 1;
    // cPS2GraphicsMan::SetViewportOrthographic's mScreenMatrix in pixels: the box (x, y, w, h) onto the window (the
    // two flags are not read, as on the PS2); depth 1 at minz .. 0 at maxz
    const tRect& win = mViewport.mWindow;
    float sx = win.W / w, sy = win.H / h;
    float zA = -1.0f / (maxz - minz);
    t4Matrix& m = mViewport.mScreen;
    memset(&m, 0, sizeof m);
    m.row[0].x = sx;
    m.row[1].y = sy;
    m.row[2].z = zA;
    m.row[3].x = win.X - sx * x;
    m.row[3].y = win.Y - sy * y;
    m.row[3].z = -maxz * zA;
    m.row[3].w = 1.0f;
    setScissor(win.X, win.Y, win.W, win.H);
    setOrthographicProjection(x, y, w, h, minz, maxz);
}

/** p * m, row vectors, summed as VU0's accumulator does: ((r0 x + r1 y) + r2 z) + r3 w. */
static t4Vector ApplyRow(const t4Matrix& m, const t4Vector& p)
{
    t4Vector r;
    r.x = m.row[0].x * p.x + m.row[1].x * p.y + m.row[2].x * p.z + m.row[3].x * p.w;
    r.y = m.row[0].y * p.x + m.row[1].y * p.y + m.row[2].y * p.z + m.row[3].y * p.w;
    r.z = m.row[0].z * p.x + m.row[1].z * p.y + m.row[2].z * p.z + m.row[3].z * p.w;
    r.w = m.row[0].w * p.x + m.row[1].w * p.y + m.row[2].w * p.z + m.row[3].w * p.w;
    return r;
}

/**
 * SetViewportZBias (cPS2GraphicsMan's, DepthOffset7278): the bias is the screen-depth difference between @p wpos and
 * @p wpos moved @p worldBias along the camera's forward axis (0 unless both lie inside the depth range); a new value
 * goes into the viewport and the screen / guard-band z offsets (the screen matrix takes it at the next
 * SetViewportPerspective).
 */
void cNullGraphicsMan::SetViewportZBias(float worldBias, const t4Vector& wpos)
{
    GFX_SLOT("SetViewportZBias", "%g, (%g, %g, %g)", worldBias, wpos.x, wpos.y, wpos.z);
    // round N1D: a rider's body bracket (cRider::renderBody passes its position, then the zero vector)
    sBodyXformOn = sDrawXform && !sDiscard && sDrawXform(kGfxXformBody, &wpos, &sBodyXform);
    updateMatrices();
    float depthOffset = 0.0f;
    if (worldBias != 0.0f) {
        const t4Matrix& view = mViewStack[mViewDepth];
        t4Vector moved = Vec4(view.row[0].z * worldBias, view.row[1].z * worldBias, view.row[2].z * worldBias, 0.0f);
        moved = Vec4(wpos.x + moved.x, wpos.y + moved.y, wpos.z + moved.z, wpos.w + moved.w);
        t4Vector a = ApplyRow(mNetMatrix, wpos);
        t4Vector c = ApplyRow(mNetMatrix, moved);
        float za = a.z / a.w;
        float zc = c.z / c.w;
        if (-1.0f <= za && za <= 1.0f && -1.0f <= zc && zc <= 1.0f)
            depthOffset = mViewport.mProj.mScreenScale.z * (zc - za);
    }
    if (depthOffset != mViewport.mZBias) {
        mViewport.mZBias = depthOffset;
        mViewport.mProj.mScreenOffset.z = kZHi + depthOffset;
        mViewport.mProj.mGuardOffset.z = kZHi + mViewport.mZBias;
        invalidateMatrices();
    }
}

tRect cNullGraphicsMan::GetViewportWindow()
{
    GFX_SLOT("GetViewportWindow", " ");
    return mViewport.mWindow;
}

float cNullGraphicsMan::GetViewportFOV()
{
    GFX_SLOT("GetViewportFOV", " ");
    return mViewport.mFov;
}

void cNullGraphicsMan::GetViewportPerspective(float& fov, float& minz, float& maxz)
{
    GFX_SLOT("GetViewportPerspective", " ");
    fov = mViewport.mFov;
    minz = mViewport.mMinZ;
    maxz = mViewport.mMaxZ;
}

/** PushView copies the current view one level up (cPS2GraphicsMan::PushView). */
/**
 * Round U1: the race HUD element (uigroups.cpp) the draws were placed from at each pushed view. A pushed view is its
 * own drawing (the HUD's rider tracker, cHUDRadar::renderTracker, inside the HUD's onRender2D): the element the HUD
 * read last does not carry into it, and comes back with PopView.
 */
static sGfxUiElement sViewElements[cNullGraphicsMan::kViewStackDepth];

void cNullGraphicsMan::PushView()
{
    GFX_SLOT("PushView", "depth %d", mViewDepth);
    if (mViewDepth + 1 >= kViewStackDepth)
        HostFatal("gfx", "PushView: stack full (%d)", kViewStackDepth);
    mViewStack[mViewDepth + 1] = mViewStack[mViewDepth];
    mViewDepth++;
    sGfxUiElement none = {0, 0.0f, -1, 0};
    sViewElements[mViewDepth] = GfxUiHudElementGet();
    GfxUiHudElementSet(none);
}

void cNullGraphicsMan::PopView()
{
    GFX_SLOT("PopView", "depth %d", mViewDepth);
    if (mViewDepth <= 0)
        HostFatal("gfx", "PopView: stack empty");
    GfxUiHudElementSet(sViewElements[mViewDepth]);
    mViewDepth--;
    invalidateMatrices();
}

// m = m * b in the PS2's row convention (vu0.h Mat4MulInPlace: row i of the result is m applied to b's row i).
static void MulInPlace(t4Matrix* m, const t4Matrix& b)
{
    t4Matrix r;
    for (int i = 0; i < 4; i++) {
        const t4vect& v = b.row[i];
        r.row[i].x = m->row[0].x * v.x + m->row[1].x * v.y + m->row[2].x * v.z + m->row[3].x * v.w;
        r.row[i].y = m->row[0].y * v.x + m->row[1].y * v.y + m->row[2].y * v.z + m->row[3].y * v.w;
        r.row[i].z = m->row[0].z * v.x + m->row[1].z * v.y + m->row[2].z * v.z + m->row[3].z * v.w;
        r.row[i].w = m->row[0].w * v.x + m->row[1].w * v.y + m->row[2].w * v.z + m->row[3].w * v.w;
    }
    *m = r;
}

// m = m * (a rotation of angle radians about axis): render/all_in_one_render.cpp's Rotate_5750 /
// cPS2GraphicsMan::RotateView.
static void RotateInPlace(t4Matrix* m, float x, float y, float z, float angle)
{
    // libm through the builtins: <math.h> would bring glibc's ulong, which clashes with include/common.h's
    float s = __builtin_sinf(angle), c = __builtin_cosf(angle), t = 1.0f - c;
    t4Matrix r;
    r.row[0].x = t * x * x + c;
    r.row[1].x = t * x * y + s * z;
    r.row[2].x = t * x * z - s * y;
    r.row[0].y = t * y * x - s * z;
    r.row[1].y = t * y * y + c;
    r.row[2].y = t * y * z + s * x;
    r.row[0].z = t * z * x + s * y;
    r.row[1].z = t * z * y - s * x;
    r.row[2].z = t * z * z + c;
    r.row[3].x = r.row[3].y = r.row[3].z = 0.0f;
    r.row[0].w = r.row[1].w = r.row[2].w = 0.0f;
    r.row[3].w = 1.0f;
    MulInPlace(m, r);
}

// m's position row becomes m applied to v (vu0.h Mat4TranslateLocal).
static void TranslateLocal(t4Matrix* m, const t4Vector& v)
{
    t4Vector p;
    p.x = m->row[0].x * v.x + m->row[1].x * v.y + m->row[2].x * v.z + m->row[3].x * v.w;
    p.y = m->row[0].y * v.x + m->row[1].y * v.y + m->row[2].y * v.z + m->row[3].y * v.w;
    p.z = m->row[0].z * v.x + m->row[1].z * v.y + m->row[2].z * v.z + m->row[3].z * v.w;
    p.w = m->row[0].w * v.x + m->row[1].w * v.y + m->row[2].w * v.z + m->row[3].w * v.w;
    m->row[3] = p;
}

static void Identity(t4Matrix* m)
{
    memset(m, 0, sizeof *m);
    m->row[0].x = m->row[1].y = m->row[2].z = m->row[3].w = 1.0f;
}

/** SetView: a camera at @p pos with the PS2's euler order (render/all_in_one_render.cpp cPS2GraphicsMan::SetView). */
void cNullGraphicsMan::SetView(float pitch, float heading, float roll, const t4Vector& pos)
{
    GFX_SLOT("SetView", "%g, %g, %g, (%g, %g, %g)", pitch, heading, roll, pos.x, pos.y, pos.z);
    t4Matrix* view = &mViewStack[mViewDepth];
    Identity(view);
    view->row[1].y = 0.0f;
    view->row[2].y = 1.0f;
    view->row[1].z = 1.0f;
    view->row[2].z = 0.0f;
    RotateInPlace(view, 1.0f, 0.0f, 0.0f, -pitch);
    RotateInPlace(view, 0.0f, 0.0f, 1.0f, -heading);
    RotateInPlace(view, 0.0f, 1.0f, 0.0f, -roll);
    t4Vector neg;
    neg.x = -pos.x;
    neg.y = -pos.y;
    neg.z = -pos.z;
    neg.w = pos.w;
    TranslateLocal(view, neg);
    invalidateMatrices();
}

void cNullGraphicsMan::SetView1(const t4Matrix& m)
{
    GFX_SLOT("SetView1", "(%g, %g, %g)", m.row[3].x, m.row[3].y, m.row[3].z);
    mViewStack[mViewDepth] = m;
    t4Matrix x;
    if (sDrawXform && !sDiscard && sDrawXform(kGfxXformView, &m, &x))   // round N1D: the camera follows the
        for (int r = 0; r < 4; r++)                                     // smoothed rider: x * m
            mViewStack[mViewDepth].row[r] = ApplyRow(m, x.row[r]);
    invalidateMatrices();
}

const t4Matrix* cNullGraphicsMan::GetView()
{
    GFX_SLOT("GetView", " ");
    return &mViewStack[mViewDepth];
}

void cNullGraphicsMan::AppendView(const t4Matrix& m)
{
    GFX_SLOT("AppendView", "(%g, %g, %g)", m.row[3].x, m.row[3].y, m.row[3].z);
    MulInPlace(&mViewStack[mViewDepth], m);
    invalidateMatrices();
}

void cNullGraphicsMan::IdentityView()
{
    GFX_SLOT("IdentityView", " ");
    Identity(&mViewStack[mViewDepth]);
    invalidateMatrices();
}

void cNullGraphicsMan::TranslateView(const t4Vector& pos)
{
    GFX_SLOT("TranslateView", "(%g, %g, %g, %g)", pos.x, pos.y, pos.z, pos.w);
    TranslateLocal(&mViewStack[mViewDepth], pos);
    invalidateMatrices();
}

void cNullGraphicsMan::RotateView(float angle, const t4Vector& axis)
{
    GFX_SLOT("RotateView", "%g, (%g, %g, %g)", angle, axis.x, axis.y, axis.z);
    RotateInPlace(&mViewStack[mViewDepth], axis.x, axis.y, axis.z, angle);
    invalidateMatrices();
}

/**
 * cPS2GraphicsMan::computeMatrices: mScreenWorld = view x mScreenMatrix, mWorld = the view, mGuardBandMatrix = view x
 * mView (the guard band), mNetMatrix = view x mViewProj (row vectors: the left matrix applies first).
 */
void cNullGraphicsMan::computeMatrices()
{
    mMatricesValid = 1;
    const t4Matrix& view = mViewStack[mViewDepth];
    const sProjection& pr = mViewport.mProj;
    for (int i = 0; i < 4; i++) {
        mScreenWorld.row[i] = ApplyRow(pr.mScreenMatrix, view.row[i]);
        mGuardBandMatrix.row[i] = ApplyRow(pr.mGuardView, view.row[i]);
        mNetMatrix.row[i] = ApplyRow(pr.mViewProj, view.row[i]);
    }
    mWorld = view;
}

/** GetNetMatrix: the current view times the GL-style projection (cPS2GraphicsMan::mNetMatrix); frustum culling. */
t4Matrix cNullGraphicsMan::GetNetMatrix()
{
    GFX_SLOT("GetNetMatrix", " ");
    updateMatrices();
    return mNetMatrix;
}

/**
 * GetOutCode (cPS2GraphicsMan's): @p point through mScreenWorld, x and y divided by w, against the window's GS bounds:
 * 2 / 1 left / right of it, 8 / 4 above / below; with w >= 0, 0x20 nearer than the near plane and 0x10 beyond the far
 * one (z undivided); behind the eye the code is xor'd with 0x2F.
 */
int cNullGraphicsMan::GetOutCode(const t4Vector& point)
{
    GFX_SLOT("GetOutCode", "(%g, %g, %g)", point.x, point.y, point.z);
    updateMatrices();
    const sProjection& pr = mViewport.mProj;
    t4Vector s = ApplyRow(mScreenWorld, point);
    int code = 0;
    float w = 1.0f / s.w;
    float x = s.x * w, y = s.y * w;
    if (x < pr.mClipMin.x)
        code |= 2;
    if (pr.mClipMax.x < x)
        code |= 1;
    if (y < pr.mClipMin.y)
        code |= 8;
    if (pr.mClipMax.y < y)
        code |= 4;
    if (w < 0.0f) {
        code ^= 0x2F;
    } else {
        if (pr.mClipMin.z < s.z)
            code |= 0x20;
        if (s.z < pr.mClipMax.z)
            code |= 0x10;
    }
    return code;
}

/**
 * GetScreenCoord (cPS2GraphicsMan's, with projectToScreen): @p point through mNetMatrix, divided by w, through the
 * screen scale and offset into the GS's space; x and y less the screen's origin there (2048 - 320, 2048 - 224),
 * truncated to whole pixels; z the GS depth clamped to 0 .. 2^24 - 1, truncated; w 0.
 */
t4Vector cNullGraphicsMan::GetScreenCoord(const t4Vector& point)
{
    GFX_SLOT("GetScreenCoord", "(%g, %g, %g)", point.x, point.y, point.z);
    updateMatrices();
    const sProjection& pr = mViewport.mProj;
    t4Vector c = ApplyRow(mNetMatrix, point);
    float q = 1.0f / c.w;
    t4Vector r;
    r.x = pr.mScreenScale.x * (c.x * q) + pr.mScreenOffset.x;
    r.y = pr.mScreenScale.y * (c.y * q) + pr.mScreenOffset.y;
    r.z = pr.mScreenScale.z * (c.z * q) + pr.mScreenOffset.z;
    r.w = pr.mScreenScale.w * (c.w * q) + pr.mScreenOffset.w;
    r.x = (float)(int)(r.x - (2048.0f - (float)((unsigned int)kScreenWidth >> 1)));
    r.y = (float)(int)(r.y - (2048.0f - (float)((unsigned int)kScreenHeight >> 1)));
    int z = (int)r.z;
    r.z = (float)(z < 0 ? 0 : (z > kZRange ? kZRange : z));
    return r;
}

/**
 * ClipBoundBox (cPS2GraphicsMan's: VU0 program 0x570, Vu0ClipBox): the box's eight corners through @p mat (the
 * caller's: GetNetMatrix, or an object matrix times it) against |w|: GM_CLIPCODE_OUTSIDE when every corner is
 * outside one same plane, GM_CLIPCODE_CROSSING when some corner is outside, else GM_CLIPCODE_INSIDE.
 */
int cNullGraphicsMan::ClipBoundBox(const t4vect& minp, const t4vect& maxp, const t4Matrix& mat)
{
    GFX_SLOT("ClipBoundBox", "(%g, %g, %g)-(%g, %g, %g)", minp.x, minp.y, minp.z, maxp.x, maxp.y, maxp.z);
    Vu0BoxClipCodes codes = Vu0ClipBox(mat, minp, maxp);
    if (codes.everyCorner != 0)
        return GM_CLIPCODE_OUTSIDE;
    if (codes.anyCorner != 0)
        return GM_CLIPCODE_CROSSING;
    return GM_CLIPCODE_INSIDE;
}

void cNullGraphicsMan::DeformMeshMatrix(t4Matrix& mat)
{
    GFX_SLOT("DeformMeshMatrix", " ");
    cGraphicsMan::DeformMeshMatrix(mat);
}

// ---- textures ---------------------------------------------------------------------------------------------------

void cNullGraphicsMan::InitTextures(int memtype)
{
    GFX_SLOT("InitTextures", "0x%x", memtype);
    mTextureMemType = memtype;
}

void cNullGraphicsMan::SetTextureMemType(int memType)
{
    GFX_SLOT("SetTextureMemType", "0x%x", memType);
    mTextureMemType = memType;
}

volatile int GfxTextureSide = -1;

int GfxTextureTable(sGfxWorldTex* out)
{
    const cNullGraphicsMan* const g = static_cast<cNullGraphicsMan*>(static_cast<cGraphicsMan*>(GrMan));
    int n = 0;
    memset(out, 0, kGfxWorldTexIds * sizeof *out);
    for (int i = 0; g && i < cNullGraphicsMan::kMaxTextures; i++) {
        const cNullGraphicsMan::sTexture& t = g->mTextures[i];
        if (!t.mUsed || !t.mWorld)
            continue;
        memcpy(out[i].name, t.mName, sizeof out[i].name);
        out[i].w = t.mWidth;
        out[i].h = t.mHeight;
        out[i].format = t.mFormat;
        out[i].used = 1;
        n++;
    }
    return n;
}

/**
 * A bind id is the caller's; otherwise the head of the non-bind free list (cTextureMan::AddTexture's order), or, with
 * a co-op world about (GfxTextureSide), the free id of the side that is due. @p own: only drawn, not the game's state.
 */
int cNullGraphicsMan::newTextureId(int bindId, bool own)
{
    const int side = GfxTextureSide < 0 ? -1 : GfxTextureSide && !own && !PlatPresForced();
    if (bindId >= 0) {
        if (bindId >= kFirstNonBindTexture)
            HostFatal("gfx", "AddTexture: bind id %d past the bind range", bindId);
        mTextures[bindId].mWorld = side == 1;
        return bindId;
    }
    int id = mNonBindFreeHead;
    if (id >= kMaxTextures)
        HostFatal("gfx", "AddTexture: all %d non-bind texture ids are in use", kMaxTextures - kFirstNonBindTexture);
    if (side >= 0) {
        int up = -1, low = -1, top = -1;    // the lowest free from the line, the lowest below it, the highest
        for (int i = kFirstNonBindTexture; i < kMaxTextures; i++) {
            if (mTextures[i].mUsed)
                continue;
            if (low < 0 && i < kWorldTexture)
                low = i;
            if (up < 0 && i >= kWorldTexture)
                up = i;
            top = i;
        }
        const int pick = side ? (up >= 0 ? up : low) : (low >= 0 ? low : top);
        int before = -1;
        while (id != pick && id < kMaxTextures) {
            before = id;
            id = mTextures[id].mNextFree;
        }
        if (id >= kMaxTextures)             // (not in the list: cannot be; the list's head then)
            before = -1, id = mNonBindFreeHead;
        if (before >= 0)
            mTextures[before].mNextFree = mTextures[id].mNextFree;
        else
            mNonBindFreeHead = mTextures[id].mNextFree;
    } else {
        mNonBindFreeHead = mTextures[id].mNextFree;
    }
    mTextures[id].mWorld = side == 1;
    return id;
}

void cNullGraphicsMan::setTexture(int id, const char* data, const char* name, unsigned int width,
                                  unsigned int height, unsigned int mipmaps, int texelType, int clutType,
                                  const char* clut)
{
    sTexture& t = mTextures[id];
    t.mData = data;
    t.mClut = clut;
    t.mWidth = (unsigned short)width;
    t.mHeight = (unsigned short)height;
    t.mFormat = (signed char)texelType;
    t.mClutFormat = (signed char)clutType;
    t.mMipmaps = (signed char)mipmaps;
    t.mUsed = 1;
    if (name)
        strncpy(t.mName, name, sizeof t.mName);
}

/** unpack (ealib): expands a refpack stream at @p src into @p dst; returns the unpacked size. */
extern "C" unsigned int unpack(void* src, void* dst);

/** The palette of a PAL4 / PAL8 SHAPE record: the next record's data, as cPS2GraphicsMan::AddTexture reads it. */
static const char* shapePalette(const SHAPEIMAGE* src)
{
    const SHAPEIMAGE* pal = src->next ? (const SHAPEIMAGE*)((const char*)src + src->next) : 0;
    if (!pal)
        return 0;
    return (pal->flags & 0x1000) ? (const char*)pal + pal->dataoffset : (const char*)&pal->dataoffset;
}

/** AddTexture: the SHAPE record's texels, palette and format, as cPS2GraphicsMan::AddTexture reads them. */
int cNullGraphicsMan::AddTexture(const SHAPE* shape, const char* name, int lockType, int copyMem, int bindId)
{
    GFX_SLOT("AddTexture", "%p, \"%.8s\", %d, %d, %d", (const void*)shape, name ? name : "", lockType, copyMem,
             bindId);
    const SHAPEIMAGE* src = (const SHAPEIMAGE*)shape;
    int fmt = GM_TEXEL_ARGB8888, clutType = 0;
    const char* clut = 0;
    if (src->type == kSHAPE_PAL4 || src->type == kSHAPE_PAL8) {
        bool swizzled = (src->flags & 0x2000) != 0;
        fmt = src->type == kSHAPE_PAL4 ? (swizzled ? GM_TEXEL_INDEX4S : GM_TEXEL_INDEX4)
                                       : (swizzled ? GM_TEXEL_INDEX8S : GM_TEXEL_INDEX8);
        clutType = 1;
        clut = shapePalette(src);
    } else if (src->type == kSHAPE_RGB15) {
        fmt = GM_TEXEL_ARGB1555;
    }
    const char* data = (src->flags & 0x1000) ? (const char*)src + src->dataoffset : (const char*)&src->dataoffset;
    int id = newTextureId(bindId);
    setTexture(id, data, name, src->width, src->height, (unsigned int)src->flags >> 28, fmt, clutType, clut);
    return id;
}

int cNullGraphicsMan::AddTexture1(const char* data, const char* name, unsigned int width, unsigned int height,
                                  unsigned int mipmaps, int texelType, int clutType, const char* clut, int lockType,
                                  int copyMem, int bindId)
{
    GFX_SLOT("AddTexture1", "\"%.8s\", %ux%u, %u mips, format %d, clut %d, %d, %d, %d", name ? name : "", width,
             height, mipmaps, texelType, clutType, lockType, copyMem, bindId);
    int id = newTextureId(bindId);
    setTexture(id, data, name, width, height, mipmaps, texelType, clutType, clut);
    return id;
}

/**
 * SetNewTextureData: texture @p texId takes another SHAPE record's texels, format and palette, as
 * cPS2GraphicsMan::SetNewTextureData (render/ps2graphicsman.cpp) does through SetNewTextureData1. The format and
 * palette
 * come from @p shape's type and its next record (PAL4 / PAL8: the next record's data); the texels from its data, or,
 * when the bytes after the header start a refpack stream (kREFPACK_TYPE kREFPACK_MAGIC and a 24-bit size), from an
 * unpacked copy the texture owns. The FE's character select and gear screens swap a rider's outfit textures this
 * way: replacing only the texels drew the new rider's indices through the old rider's palette.
 */
void cNullGraphicsMan::SetNewTextureData(int texId, const SHAPE* shape, int copyMem)
{
    GFX_SLOT("SetNewTextureData", "%d, %p, %d", texId, (const void*)shape, copyMem);
    if (!validTexture(texId))
        return;
    const SHAPEIMAGE* src = (const SHAPEIMAGE*)shape;
    int fmt = GM_TEXEL_ARGB8888, clutType = 0;
    const char* clut = 0;
    if (src->type == kSHAPE_PAL4 || src->type == kSHAPE_PAL8) {
        bool swizzled = (src->flags & 0x2000) != 0;
        fmt = src->type == kSHAPE_PAL4 ? (swizzled ? GM_TEXEL_INDEX4S : GM_TEXEL_INDEX4)
                                       : (swizzled ? GM_TEXEL_INDEX8S : GM_TEXEL_INDEX8);
        clutType = 1;
        clut = shapePalette(src);
    } else if (src->type == kSHAPE_RGB15) {
        fmt = GM_TEXEL_ARGB1555;
    }
    const unsigned char* b = (const unsigned char*)src;
    char* unpacked = 0;
    const SHAPEIMAGE* img = src;
    if (b[16] == kREFPACK_TYPE && b[17] == kREFPACK_MAGIC) {
        unsigned int size = ((unsigned int)b[18] << 16 | (unsigned int)b[19] << 8 | b[20]) + 0x10;
        unpacked = new char[size];
        memcpy(unpacked, src, 0x10);
        unpack((void*)&src->dataoffset, unpacked + 0x10);
        unpacked[0] &= 0x7F;
        img = (const SHAPEIMAGE*)unpacked;
    }
    const char* data = (img->flags & 0x1000) ? (const char*)img + img->dataoffset : (const char*)&img->dataoffset;
    char* old = mTextures[texId].mOwned;
    setTexture(texId, data, 0, src->width, src->height, (unsigned int)src->flags >> 28, fmt, clutType, clut);
    mTextures[texId].mOwned = unpacked;
    delete[] old;
}

void cNullGraphicsMan::SetNewTextureData1(int texId, const char* data, unsigned int width, unsigned int height,
                                          unsigned int mipmaps, int texelType, int clutType, const char* clut,
                                          int copyMem)
{
    GFX_SLOT("SetNewTextureData1", "%d, %ux%u, format %d, %d", texId, width, height, texelType, copyMem);
    if (validTexture(texId))
        setTexture(texId, data, 0, width, height, mipmaps, texelType, clutType, clut);
}

/** RemoveTexture: the id is free again (a non-bind id goes back to the head of the free list). */
void cNullGraphicsMan::RemoveTexture(int texId)
{
    GFX_SLOT("RemoveTexture", "%d", texId);
    freeTexture(texId);
}

void cNullGraphicsMan::freeTexture(int id)
{
    if (!validTexture(id))
        return;
    delete[] mTextures[id].mOwned;
    memset(&mTextures[id], 0, sizeof mTextures[id]);
    if (id >= kFirstNonBindTexture) {
        mTextures[id].mNextFree = mNonBindFreeHead;
        mNonBindFreeHead = id;
    }
}

/** IsValidTexture: like the PS2's, a negative id (no texture) is valid; else the id must be in use. */
bool cNullGraphicsMan::IsValidTexture(int texId)
{
    GFX_SLOT("IsValidTexture", "%d", texId);
    return texId < 0 || validTexture(texId);
}

/** AddLockedFrameTexture: a render-target texture id. TODO(plat/gfx): the D3D11 render target. */
int cNullGraphicsMan::AddLockedFrameTexture(int width, int height, int texelType)
{
    GFX_SLOT("AddLockedFrameTexture", "%dx%d, format %d", width, height, texelType);
    int id = newTextureId(-1);
    setTexture(id, 0, "frame", width, height, 0, texelType, 0, 0);
    return id;
}

bool cNullGraphicsMan::LockFrameToTexture(int texId, int safeZone)
{
    GFX_SLOT("LockFrameToTexture", "%d, %d", texId, safeZone);
    mLockedTexture = texId;
    return true;
}

bool cNullGraphicsMan::RestoreFrameLock()
{
    GFX_SLOT("RestoreFrameLock", " ");
    mLockedTexture = -1;
    return true;
}

void cNullGraphicsMan::ShadowClearLockTexture(int texId, const tARGB& clearCol)
{
    GFX_SLOT("ShadowClearLockTexture", "%d", texId);
    (void)clearCol;
}

// The size the GS sees: the next power of two (TEX0.TW / TH), as cPS2GraphicsMan::GetTextureWidth returns it.
static int PowerOfTwo(unsigned int n)
{
    int p = 1;
    while ((unsigned int)p < n)
        p <<= 1;
    return p;
}

int cNullGraphicsMan::GetTextureWidth(int texId)
{
    GFX_SLOT("GetTextureWidth", "%d", texId);
    return validTexture(texId) ? PowerOfTwo(mTextures[texId].mWidth) : 0;
}

int cNullGraphicsMan::GetTextureHeight(int texId)
{
    GFX_SLOT("GetTextureHeight", "%d", texId);
    return validTexture(texId) ? PowerOfTwo(mTextures[texId].mHeight) : 0;
}

/**
 * GetTexel (slot 58; cPS2GraphicsMan::GetTexel, draft results_host/cPS2GraphicsMan_GetTexel.cpp, TEXTURES.md §6): the
 * retail CPU read of a texture's stored texels, which the lens-FX patch sampler uses for the riders' render-state
 * colours (the board trails' colour, the rider tint). The fractional @p u, @p v times the power-of-two size; the 2 x 2
 * footprint at +-0.5, clamped; ARGB8888 read directly, INDEX8S / INDEX4S through the GS-swizzled address arithmetic
 * and the CSM1 CLUT (32-bit entries); other formats read 0x7FFFFFFF as retail's initial value; bilinear, / 255.
 * @p filter is unused (retail overwrites it). A missing texture gives A 1, R 1, G 0, B 1.
 */
tARGB cNullGraphicsMan::GetTexel(unsigned int texId, float u, float v, int filter)
{
    GFX_SLOT("GetTexel", "%u, %g, %g, %d", texId, u, v, filter);
    if (!validTexture((int)texId))
        return tARGB(1.0f, 1.0f, 0.0f, 1.0f);
    const sTexture& t = mTextures[texId];
    const unsigned char* texels = (const unsigned char*)t.mData;
    int w = PowerOfTwo(t.mWidth), h = PowerOfTwo(t.mHeight);
    u -= (float)(int)u;
    v -= (float)(int)v;
    u *= (float)w;
    v *= (float)h;
    float e[4] = {u - 0.5f, u + 0.5f, v - 0.5f, v + 0.5f};
    int c[4];
    for (int i = 0; i < 4; i++) {
        float lim = (float)(i < 2 ? w : h);
        e[i] = e[i] < 0.0f ? 0.0f : (lim < e[i] ? lim : e[i]);
        int k = (int)e[i], hi = i < 2 ? w : h;
        c[i] = k < 0 ? 0 : (hi < k ? hi : k);
    }
    float texel[4][4];                          // B, G, R, A per footprint corner
    for (int i = 0; i < 4; i++) {
        int x = c[i >> 1], y = c[(i & 1) + 2];
        int col = 0x7FFFFFFF;
        if (texels && t.mFormat == GM_TEXEL_ARGB8888) {
            memcpy(&col, texels + (y * w + x) * 4, 4);
        } else if (texels && t.mClut && t.mFormat == GM_TEXEL_INDEX8S) {
            int row = ((y >> 6) << 5) + (((y & 0x3C) >> 1) + (y & 1));
            int column = ((x >> 7) << 6) + (((x & 0x70) >> 1) + ((x & 7) ^ ((y & 2) << 1) ^ (y & 4)));
            int bit = (((row * w) / 2 + column) << 5) + (((x & 8) << 1) + ((y & 2) << 2));
            int b = texels[bit >> 3];
            int index = (b & 7) | ((b & 8) << 1) | ((b & 0x10) >> 1) | (b & 0xE0);
            memcpy(&col, t.mClut + index * 4, 4);
        } else if (texels && t.mClut && t.mFormat == GM_TEXEL_INDEX4S) {
            int row = ((y >> 7) << 5) + ((((x & 0x60) >> 2) + ((y & 0xC) >> 1)) + (y & 1));
            int column = ((x >> 7) << 6) + (((y & 0x70) >> 1) + ((x & 7) ^ ((y & 2) << 1) ^ (y & 4)));
            int bit = (((row * w) / 2 + column) << 5) + ((x & 0x18) + ((y & 2) << 1));
            int b = texels[bit >> 3];
            int index = (bit & 4) ? b >> 4 : b & 0xF;
            memcpy(&col, t.mClut + index * 4, 4);
        }
        texel[i][3] = (float)((col >> 24) & 0xFF);
        texel[i][0] = (float)((col >> 16) & 0xFF);
        texel[i][1] = (float)((col >> 8) & 0xFF);
        texel[i][2] = (float)(col & 0xFF);
    }
    float fu = e[0] - (float)(int)e[0], fv = e[2] - (float)(int)e[2];
    float wt[4] = {(1.0f - fu) * (1.0f - fv), (1.0f - fu) * fv, fu * (1.0f - fv), fu * fv};
    float r[4];
    for (int k = 0; k < 4; k++)
        r[k] = texel[0][k] * wt[0] + texel[1][k] * wt[1] + texel[2][k] * wt[2] + texel[3][k] * wt[3];
    float k = 1.0f / 255.0f;
    return tARGB(r[3] * k, r[2] * k, r[1] * k, r[0] * k);
}

/** CreateScreenGrabTexture: a texture id for the grab (the FE transitions test it), no memory. */
void cNullGraphicsMan::CreateScreenGrabTexture(tScreenGrabHandle& handle, unsigned int width, unsigned int height)
{
    GFX_SLOT("CreateScreenGrabTexture", "%ux%u", width, height);
    handle.mMemory = 0;
    handle.mTextureId = newTextureId(-1, true);
    setTexture(handle.mTextureId, 0, "grab", width, height, 0, GM_TEXEL_ARGB8888, 0, 0);
}

void cNullGraphicsMan::RemoveScreenGrabTexture(tScreenGrabHandle& handle)
{
    GFX_SLOT("RemoveScreenGrabTexture", "%d", handle.mTextureId);
    if (handle.mTextureId != tScreenGrabHandle::kNoScreenGrab)
        freeTexture(handle.mTextureId);
    handle.mTextureId = tScreenGrabHandle::kNoScreenGrab;
    handle.mMemory = 0;
}

/** TakeScreenGrab: TODO(plat/gfx): copy the back buffer into the grab texture. */
void cNullGraphicsMan::TakeScreenGrab(const tScreenGrabHandle& handle)
{
    GFX_SLOT("TakeScreenGrab", "%d", handle.mTextureId);
}

void cNullGraphicsMan::PlatformPurgeTextures()
{
    GFX_SLOT("PlatformPurgeTextures", " ");
}

/** PlatformUploadTextures (PS2: VRAM upload of the added textures). TODO(plat/gfx): convert and create them. */
void cNullGraphicsMan::PlatformUploadTextures()
{
    GFX_SLOT("PlatformUploadTextures", " ");
}

// ---- render state -----------------------------------------------------------------------------------------------

void cNullGraphicsMan::SetActiveDrawState(const sDrawState& drawState)
{
    GFX_SLOT("SetActiveDrawState", "0x%x", drawState.m_bitGroups[0]);
    cGraphicsMan::SetActiveDrawState(drawState);
}

void cNullGraphicsMan::ForceActiveDrawState(const sDrawState& drawState)
{
    GFX_SLOT("ForceActiveDrawState", "0x%x", drawState.m_bitGroups[0]);
    cGraphicsMan::ForceActiveDrawState(drawState);
}

const sDrawState* cNullGraphicsMan::ActiveDrawState() const
{
    GFX_SLOT("ActiveDrawState", " ");
    return cGraphicsMan::ActiveDrawState();
}

void cNullGraphicsMan::SetActiveTexture(int texId, unsigned int contextId)
{
    GFX_SLOT("SetActiveTexture", "%d, %u", texId, contextId);
    cGraphicsMan::SetActiveTexture(texId, contextId);
}

void cNullGraphicsMan::ClearProjTextures()
{
    GFX_SLOT("ClearProjTextures", " ");
}

void cNullGraphicsMan::AddProjectiveTexture(const t4Vector& pos, const t4Matrix& clipMat, const t4Matrix& projMat,
                                            float intensity, int texId)
{
    GFX_SLOT("AddProjectiveTexture", "(%g, %g, %g), %g, %d", pos.x, pos.y, pos.z, intensity, texId);
    (void)clipMat, (void)projMat;
}

void cNullGraphicsMan::SetLightMats(void* lightMats)
{
    GFX_SLOT("SetLightMats", "%p", lightMats);
    mLightMats = lightMats;
}

void cNullGraphicsMan::SetIrradiance(const tIrradianceInfo& irradiance, bool ignored)
{
    GFX_SLOT("SetIrradiance", "%d", ignored);
    mIrradiance = irradiance;
}

void* cNullGraphicsMan::GetIrradiance()
{
    GFX_SLOT("GetIrradiance", " ");
    return &mIrradiance;
}

void cNullGraphicsMan::SetShinyBoarder(bool state)
{
    GFX_SLOT("SetShinyBoarder", "%d", state);
}

/** SetLensFXCallBack: kept; the PS2 renderer calls it while drawing the frame, the null renderer draws none. */
void cNullGraphicsMan::SetLensFXCallBack(void* callback, void* param)
{
    GFX_SLOT("SetLensFXCallBack", "%p, %p", callback, param);
    mLensFxCallback = callback;
    mLensFxParam = param;
}

// ---- drawing: nothing (TODO(plat/gfx): the D3D11 renderer) ------------------------------------------------------

void cNullGraphicsMan::RenderTriStrip(int numVerts, tBxVertex* src, int isStatic)
{
    GFX_SLOT("RenderTriStrip", "%d, %p, %d", numVerts, (void*)src, isStatic);
}

void cNullGraphicsMan::RenderIndexedTriList(int numTris, int numVerts, const unsigned char* indices,
                                            const t3Vector* p, const t2Vector* uv, const tARGB* colour,
                                            const t3Vector& offset)
{
    GFX_SLOT("RenderIndexedTriList", "%d, %d", numTris, numVerts);
    (void)indices, (void)p, (void)uv, (void)colour, (void)offset;
}

void cNullGraphicsMan::RenderLineStrip(int numVerts, const tBxVertex* verts, int isStatic)
{
    GFX_SLOT("RenderLineStrip", "%d, %p, %d", numVerts, (const void*)verts, isStatic);
}

void cNullGraphicsMan::RenderLineStrip(int numVerts, char* packedOffsets, float scale)
{
    GFX_SLOT("RenderLineStrip(packed)", "%d, %p, %g", numVerts, (void*)packedOffsets, scale);
}

void cNullGraphicsMan::RenderSpline(const t4Matrix& bezMat, const tARGB& col, int numPoints)
{
    GFX_SLOT("RenderSpline", "%d", numPoints);
    (void)bezMat, (void)col;
}

/**
 * CreateGridMesh (slot 76): a cNullGridMesh in a game allocation of the PC mesh's size (GfxGridMeshBytes), so the
 * game's heap is the same with either back end (round N0E: the server's null renderer and the clients' agree).
 */
cGridMesh* cNullGraphicsMan::CreateGridMesh(int width, int height, int memtype)
{
    GFX_SLOT("CreateGridMesh", "%d, %d, 0x%x", width, height, memtype);
    int bytes = width >= 1 && height >= 1 ? GfxGridMeshBytes(width, height) : (int)sizeof(cNullGridMesh);
    void* mem = cMemMan_alloc(bytes, "NullGridMesh", (unsigned int)memtype, 0);
    return new (mem) cNullGridMesh(width, height);
}

void cNullGraphicsMan::DeleteGridMesh(cGridMesh* mesh)
{
    GFX_SLOT("DeleteGridMesh", "%p", (void*)mesh);
    cGraphicsMan::DeleteGridMesh(mesh);
}

void cNullGraphicsMan::DrawSprite(const t4Vector& pos, const t2Vector& halfSize, const t2Vector& uv0,
                                  const t2Vector& uv1, const tARGB& colour)
{
    GFX_SLOT("DrawSprite", "(%g, %g, %g), (%g, %g)", pos.x, pos.y, pos.z, halfSize.x, halfSize.y);
    (void)uv0, (void)uv1, (void)colour;
}

void cNullGraphicsMan::DrawRotatedSprite(const t4Vector& pos, const t2Vector& halfSize, const t2Vector& uv0,
                                         const t2Vector& uv1, const tARGB& colour, float rotationRads, int numPass)
{
    GFX_SLOT("DrawRotatedSprite", "(%g, %g, %g), %g, %d", pos.x, pos.y, pos.z, rotationRads, numPass);
    (void)halfSize, (void)uv0, (void)uv1, (void)colour;
}

void cNullGraphicsMan::DrawString3D(cFont& font, float x, float y, const char* str, float xscale, float yscale,
                                    float iwidth, float iheight, const tARGB& colour, float depth)
{
    GFX_SLOT("DrawString3D", "%g, %g, \"%.40s\", %g, %g", x, y, str ? str : "", xscale, yscale);
    (void)font, (void)iwidth, (void)iheight, (void)colour, (void)depth;
}

void cNullGraphicsMan::DrawString3D1(cFont& font, float x, float y, const unsigned short* str, float xscale,
                                     float yscale, float iwidth, float iheight, const tARGB& colour, float depth)
{
    GFX_SLOT("DrawString3D1", "%g, %g, %g, %g", x, y, xscale, yscale);
    (void)font, (void)str, (void)iwidth, (void)iheight, (void)colour, (void)depth;
}

void cNullGraphicsMan::RenderParticleEmitter(const tParticleEmitter& emitter)
{
    GFX_SLOT("RenderParticleEmitter", "%p", (const void*)&emitter);
}

void cNullGraphicsMan::RenderDynamicParticleEmitter(const cDynamicEmitter* emitter)
{
    GFX_SLOT("RenderDynamicParticleEmitter", "%p", (const void*)emitter);
}

void cNullGraphicsMan::RenderDynamicParticleEmitter1(const cDynamicColourEmitter* emitter)
{
    GFX_SLOT("RenderDynamicParticleEmitter1", "%p", (const void*)emitter);
}

void cNullGraphicsMan::RenderSnowBoxFlakes(const tSnowBoxData& snowBox)
{
    GFX_SLOT("RenderSnowBoxFlakes", "%p", (const void*)&snowBox);
}

void cNullGraphicsMan::RenderSnowBoxFluffs(const tSnowBoxData& snowBox)
{
    GFX_SLOT("RenderSnowBoxFluffs", "%p", (const void*)&snowBox);
}

void cNullGraphicsMan::DrawSphere(t4Vector* pos, float* col, float radius, int segs)
{
    GFX_SLOT("DrawSphere", "%g, %d", radius, segs);
    (void)pos, (void)col;
}

void cNullGraphicsMan::RenderBoardTrail(const t3Vector& l2wOffset, void* verts, unsigned short* topIndices,
                                        int numTopIndices, unsigned short* troughIndices, int numTroughIndices,
                                        unsigned short* sliceIndices, int numSliceIndices)
{
    GFX_SLOT("RenderBoardTrail", "%d, %d, %d", numTopIndices, numTroughIndices, numSliceIndices);
    cGraphicsMan::RenderBoardTrail(l2wOffset, verts, topIndices, numTopIndices, troughIndices, numTroughIndices,
                                   sliceIndices, numSliceIndices);
}

void cNullGraphicsMan::RenderMultipleBoardTrails(BoardTrailInfoT* trails, int numTrails)
{
    GFX_SLOT("RenderMultipleBoardTrails", "%d", numTrails);
    (void)trails;
}

void cNullGraphicsMan::RenderBoardWake(tBoardWakeVertex** verts, int numSegmentsWide, int startIndex,
                                       int numIndices, int stripLength, float alphaMultiplier, float alphaDelta)
{
    GFX_SLOT("RenderBoardWake", "%d, %d, %d, %d", numSegmentsWide, startIndex, numIndices, stripLength);
    (void)verts, (void)alphaMultiplier, (void)alphaDelta;
}

void cNullGraphicsMan::RenderModel(const tInstanceRecord* instance, const tMaterialBlockRecord* material,
                                   const t4Matrix& bmat, float opacity, const t4Matrix* animMats,
                                   const t4Matrix* texMat, int flags)
{
    GFX_SLOT("RenderModel", "%p, %g, 0x%x", (const void*)instance, opacity, flags);
    (void)material, (void)bmat, (void)animMats, (void)texMat;
}

/** The 4-argument RenderModel: the base body forwards to the 7-argument slot (the PS2 class does not override it). */
void cNullGraphicsMan::RenderModel(const tInstanceRecord* obj, const t4Matrix* animMats, const t4Matrix* texMat,
                                   int renderFlags)
{
    GFX_SLOT("RenderModel(instance)", "%p, 0x%x", (const void*)obj, renderFlags);
    cGraphicsMan::RenderModel(obj, animMats, texMat, renderFlags);
}

/** GetMeshQuad (PS2: reads a mesh's first quad out of its VIF packet). TODO(plat/gfx): from the converted mesh. */
void cNullGraphicsMan::GetMeshQuad(const tInstanceRecord* instance, int mesh, t3Vector* vert, t2Vector* uv,
                                   tARGB* rgb)
{
    GFX_SLOT("GetMeshQuad", "%p, %d", (const void*)instance, mesh);
    (void)vert, (void)uv, (void)rgb;
}

void cNullGraphicsMan::UpdateFullScreenEffects(int view)
{
    GFX_SLOT("UpdateFullScreenEffects", "%d", view);
}

void cNullGraphicsMan::RenderFullScreenEffects(int view)
{
    GFX_SLOT("RenderFullScreenEffects", "%d", view);
}

// ---- models and streamed data -----------------------------------------------------------------------------------

void cNullGraphicsMan::DrawCharModel(const tMdfModelHeader* header, const char* data, float scale, int additive,
                                     int cheatCharId)
{
    GFX_SLOT("DrawCharModel", "%p, %g, %d, %d", (const void*)header, scale, additive, cheatCharId);
    (void)data;
}

void cNullGraphicsMan::DrawCharShadowModel(const tMdfModelHeader* model, const char* data, const tARGB& shadowCol)
{
    GFX_SLOT("DrawCharShadowModel", "%p", (const void*)model);
    (void)data, (void)shadowCol;
}

void cNullGraphicsMan::SetShadowCharMatrices(const t4Matrix& sproj, const t4Vector& sscale, const t4Vector& strans)
{
    GFX_SLOT("SetShadowCharMatrices", " ");
    (void)sproj, (void)sscale, (void)strans;
}

void cNullGraphicsMan::SectionLoaded(int sectionId)
{
    GFX_SLOT("SectionLoaded", "%d", sectionId);
    cGraphicsMan::SectionLoaded(sectionId);
}

void cNullGraphicsMan::InitGlobalBuffer(void* globalBuffer, const tResourceID* rid)
{
    GFX_SLOT("InitGlobalBuffer", "%p", globalBuffer);
    cGraphicsMan::InitGlobalBuffer(globalBuffer, rid);
}

void cNullGraphicsMan::PurgeGlobalBuffer(const tResourceID* rid)
{
    GFX_SLOT("PurgeGlobalBuffer", "%p", (const void*)rid);
    cGraphicsMan::PurgeGlobalBuffer(rid);
}

void cNullGraphicsMan::InitGlobalRGBBuffer(void* globalBuffer, const tResourceID* rid)
{
    GFX_SLOT("InitGlobalRGBBuffer", "%p", globalBuffer);
    cGraphicsMan::InitGlobalRGBBuffer(globalBuffer, rid);
}

void cNullGraphicsMan::PurgeGlobalRGBBuffer(const tResourceID* rid)
{
    GFX_SLOT("PurgeGlobalRGBBuffer", "%p", (const void*)rid);
    cGraphicsMan::PurgeGlobalRGBBuffer(rid);
}

void cNullGraphicsMan::PurgeMeshData()
{
    GFX_SLOT("PurgeMeshData", " ");
    cGraphicsMan::PurgeMeshData();
}

void cNullGraphicsMan::RemapModelMaterialId(tMdfModelHeader* model, char* modelData, char* name, int id)
{
    GFX_SLOT("RemapModelMaterialId", "%p, \"%.16s\", %d", (void*)model, name ? name : "", id);
    cGraphicsMan::RemapModelMaterialId(model, modelData, name, id);
}

// The PS2 renderer's own bodies of slots 109 / 111 (render/particle.cpp, matched C; the host compiles their C
// branches). Neither reads its renderer's members beyond the base class's (GetTextureID / AddBlendedMatrix) and, for
// GenerateBlendedMatrices with a destination, none at all.
extern "C" void cPS2GraphicsMan_ResolveCharModel(cGraphicsMan* self, tMdfModelHeader* inModel, char* modelData,
                                                 int* partBoneOffset, int& numBlendedMats,
                                                 tMdfBlendedMatrix* blendedMats, float* morphWeights)
    __asm__("ResolveCharModel__15cPS2GraphicsManP15tMdfModelHeaderPcPiRiP17tMdfBlendedMatrixPf");
extern "C" void cPS2GraphicsMan_GenerateBlendedMatrices(cGraphicsMan* self, const t4Matrix* matList,
                                                        int* partBoneOffsets, const tMdfBlendedMatrix* table, int n,
                                                        t4Matrix* blendedMatList)
    __asm__("GenerateBlendedMatrices__15cPS2GraphicsManPC8t4MatrixPiPC17tMdfBlendedMatrixiP8t4Matrix");

/**
 * ResolveCharModel (slot 109): the PS2 renderer's (cPS2GraphicsMan::ResolveCharModel: relocates the part's tables,
 * resolves the chunk textures by name, registers its blended matrices and shares them through @p blendedMats /
 * @p numBlendedMats, remaps the matrix lists to the shared ids). The game reads the results (cAnimModel's blend
 * tables), so the null renderer runs it too; cPCGraphicsMan then converts the part.
 */
void cNullGraphicsMan::ResolveCharModel(tMdfModelHeader* inModel, char* modelData, int* partBoneOffset,
                                        int& numBlendedMats, tMdfBlendedMatrix* blendedMats, float* morphWeights)
{
    GFX_SLOT("ResolveCharModel", "%p, %d", (void*)inModel, numBlendedMats);
    if (!GfxCharsEnabled()) {
        cGraphicsMan::ResolveCharModel(inModel, modelData, partBoneOffset, numBlendedMats, blendedMats, morphWeights);
        return;
    }
    cPS2GraphicsMan_ResolveCharModel(this, inModel, modelData, partBoneOffset, numBlendedMats, blendedMats,
                                     morphWeights);
}

void cNullGraphicsMan::InitCharModelPart(tMdfModelHeader* header, int numMats, tMdfBlendedMatrix* blendMats,
                                         const t4Matrix* mats)
{
    GFX_SLOT("InitCharModelPart", "%p, %d", (void*)header, numMats);
    (void)blendMats, (void)mats;
}

/**
 * GenerateBlendedMatrices (slot 111): the PS2 renderer's (cPS2GraphicsMan::GenerateBlendedMatrices, its C branch: each
 * entry of @p translationTable is the weighted sum of its bone matrices from @p matList, weights / 100). With no
 * @p blendedMatList the PS2 writes its scratchpad, which DrawCharModel then uploads per matrix list: here mPalette.
 */
void cNullGraphicsMan::GenerateBlendedMatrices(const t4Matrix* matList, int* partBoneOffsets,
                                               const tMdfBlendedMatrix* translationTable, int numMatrices,
                                               t4Matrix* blendedMatList)
{
    GFX_SLOT("GenerateBlendedMatrices", "%d", numMatrices);
    t4Matrix* out = blendedMatList;
    if (!out) {
        // the PS2 writes the scratchpad, which DrawCharModel / DrawCharShadowModel read; its 16 KB hold 256
        if (!mPalette || numMatrices > kMaxPalette) {
            static int sWarned;
            if (!sWarned++)
                HostLog("gfx", "GenerateBlendedMatrices: %d matrices (the scratchpad holds %d): clamped", numMatrices,
                        (int)kMaxPalette);
            if (!mPalette)
                return;
            numMatrices = kMaxPalette;
        }
        out = mPalette;
        mPaletteSize = numMatrices;
    }
    if (numMatrices > 0) {
        cPS2GraphicsMan_GenerateBlendedMatrices(this, matList, partBoneOffsets, translationTable, numMatrices, out);
        if (sBodyXformOn && out == mPalette)       // round N1D: the smoothed rider (the palette only, never the
            for (int i = 0; i < numMatrices; i++)  // game's own blendedMatList)
                for (int r = 0; r < 4; r++)
                    out[i].row[r] = ApplyRow(sBodyXform, out[i].row[r]);
        GfxBlendDump(matList, translationTable, numMatrices, out);
    }
}

void cNullGraphicsMan::PurgeCharModel(tMdfModelHeader* model)
{
    GFX_SLOT("PurgeCharModel", "%p", (void*)model);
    cGraphicsMan::PurgeCharModel(model);
}

void cNullGraphicsMan::PurgeCharModels()
{
    GFX_SLOT("PurgeCharModels", " ");
    cGraphicsMan::PurgeCharModels();
}

// ---- frame ------------------------------------------------------------------------------------------------------

/** getCurrentFrameCount: the frames DrawFrame ended (the AI compares it with each rider's last drawn frame). */
int cNullGraphicsMan::getCurrentFrameCount()
{
    GFX_SLOT("getCurrentFrameCount", " ");
    return mFrameCount;
}

void cNullGraphicsMan::update()
{
    GFX_SLOT("update", " ");
}

void cNullGraphicsMan::loadexecpurge()
{
    GFX_SLOT("loadexecpurge", " ");
}

void cNullGraphicsMan::DisplayScale(unsigned char* rgb) const
{
    for (int i = 0; i < 3; i++) {
        int v = 128;
        if (mDisplayFilter.mEnabled) {
            v = (int)((float)(unsigned int)mDisplayFilter.mColour[i] * mDisplayFilter.mBrightness);
            v = v < 0 ? 0 : v > 255 ? 255 : v;
        }
        rgb[i] = (unsigned char)v;
    }
}

// ---- the display copy's setters (host/replaced_functions.txt) ----------------------------------------------------
// The game calls these on GrMan, which on the host is a cNullGraphicsMan (or cPCGraphicsMan): the PS2 bodies would
// write at cPS2GraphicsMan's offsets (0x59E8..0x59FC), past or inside the host object. Same arithmetic as the PS2's.

/** The cNullGraphicsMan behind a cPS2GraphicsMan pointer (the host's GrMan; both derive from cGraphicsMan). */
static cNullGraphicsMan::sDisplayFilter& FilterOf(cPS2GraphicsMan* self)
{
    return static_cast<cNullGraphicsMan*>(static_cast<cGraphicsMan*>(self))->DisplayFilter();
}

/** The PS2 bodies' clamp to 0..@p hi. */
static float Clamp0(float x, float hi)
{
    return x >= 0.0f ? (x < hi ? x : hi) : 0.0f;
}

void cPS2GraphicsMan::EnableFilter()
{
    FilterOf(this).mEnabled = 1;
}

void cPS2GraphicsMan::DisableFilter()
{
    FilterOf(this).mEnabled = 0;
}

void cPS2GraphicsMan::SetScreenBrightness(float x)
{
    FilterOf(this).mBrightness = Clamp0(x, 2.0f);
}

float cPS2GraphicsMan::GetScreenBrightness()
{
    return FilterOf(this).mBrightness;
}

void cPS2GraphicsMan::setBrightnessColour(tRGB* colour)
{
    cNullGraphicsMan::sDisplayFilter& f = FilterOf(this);
    f.mColour[0] = (int)(unsigned int)(Clamp0(colour->R, 1.0f) * 128.0f);
    f.mColour[1] = (int)(unsigned int)(Clamp0(colour->G, 1.0f) * 128.0f);
    f.mColour[2] = (int)(unsigned int)(Clamp0(colour->B, 1.0f) * 128.0f);
}

/** The PS2 return type's layout (render/particle.cpp sRGB_C638: three floats, returned through a hidden pointer). */
struct sDisplayColour {
    float x, y, z;
};

extern "C" sDisplayColour cPS2GraphicsMan_getBrightnessColour(cPS2GraphicsMan* self)
{
    cNullGraphicsMan::sDisplayFilter& f = FilterOf(self);
    sDisplayColour colour;
    colour.x = (float)(unsigned int)f.mColour[0] * 0.0078125f;
    colour.y = (float)(unsigned int)f.mColour[1] * 0.0078125f;
    colour.z = (float)(unsigned int)f.mColour[2] * 0.0078125f;
    return colour;
}

void cPS2GraphicsMan::setScreenFade(float alpha)
{
    FilterOf(this).mScreenAlpha = (int)(unsigned int)((1.0f - Clamp0(alpha, 1.0f)) * 128.0f);
}

float cPS2GraphicsMan::getScreenFade()
{
    return 1.0f - (float)(unsigned int)FilterOf(this).mScreenAlpha * 0.0078125f;
}
