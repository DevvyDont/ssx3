#include "vtable.h"
#include "common.h"
#include "minmax.h"
#include "eefpu.h"
#include "vu0.h"
#include "vu0prog.h"
#include "plat/eesystem.h"
#include "bx/floatbits.h"
#include "render/bezierman.h"
#include "visualfx/snowbox.h"
#include "render/font.h"
#include "render/graphicsman.h"
#include "render/playerlights.h"
#include "render/bxps2deferman.h"
#include "ealib/shape.h"
#include "visualfx/worldlightman.h"
#include "visualfx/visualeffectsman.h"
#include "world/instancerecord.h"
#include "world/worldrecords.h"
#include "visualfx/transitionman.h"
#include "render/2drender.h"
#include "render/simpletube.h"
#include "render/ps2gridmesh.h"
#include "render/particle.h"
#include "render/ps2bezierman.h"
#include "render/ps2dmabuffer.h"
#include "render/ps2graphicsman.h"
#include "render/bxps2tex.h"
#include "render/ps2scratchpad.h"
#include "render/rendermatrix.h"
#include "animation/animdatabase.h"
#include "bx/mathconst.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "bx/ps2main.h"
#include "ealib/mem.h"
#include "ealib/timer.h"
#include "libc.h"
#include "mem/memfill.h"
#include "render/bxps2intc.h"
#include "sce/eekernel.h"
#include "sce/libgraph.h"
#include "seg/libgcc.h"
#include "bx/math3d.h"

#ifdef SKIP_ASM
void* operator new[](unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");

// The hardware's registers (EE User's Manual, GS User's Manual).
#define D1_CHCR (*(volatile int*)0x10009000)        // the DMA channel to VIF1
#define D1_TADR (*(volatile int*)0x10009030)
#define D2_CHCR (*(volatile int*)0x1000A000)        // to the GIF
#define D2_TADR (*(volatile int*)0x1000A030)
#define D8_CHCR (*(volatile int*)0x1000D000)        // out of the scratchpad
#define GIF_MODE (*(volatile int*)0x10003010)
#define VIF1_STAT (*(volatile int*)0x10003C00)
#define VIF1_FIFO (*(t4Vector*)0x10005000)
#define GS_CSR (*(volatile ulong*)0x12001000)
#define GS_PMODE (*(volatile ulong*)0x12000000)
#define GS_SMODE2 (*(volatile ulong*)0x12000020)
#define GS_DISPFB1 (*(volatile ulong*)0x12000070)
#define GS_DISPLAY1 (*(volatile ulong*)0x12000080)
#define GS_BGCOLOR (*(volatile ulong*)0x120000E0)

enum {
    kCHCR_Start = 0x100,            // set while the channel is busy
    kCHCR_ChainToGif = 0x105,       // start, follow the tags
    kCHCR_ChainToVif1 = 0x185,      // the same, and stop where a tag says so
    kGIFMODE_IMT = 4,               // images may be interrupted by the drawing
    kVIF1STAT_Busy = 0x1F000003,    // it has data left, or is at work
    kCSR_VSINT = 8                  // a vertical blank has begun
};
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", __13cDetailSystem);
#ifdef SKIP_ASM
cDetailSystem::cDetailSystem()
{
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", update__13cDetailSystem);
#ifdef SKIP_ASM
void cDetailSystem::update()
{
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", cGraphicsMan_construct);
#ifdef SKIP_ASM
extern "C" void* cGraphicsMan_construct(void)
{
    return cPS2GraphicsMan_cPS2GraphicsMan(
        (cPS2GraphicsMan*)cMemMan_alloc(sizeof(cPS2GraphicsMan), "PS2GraphicsMan", 0, 0));
}
#endif

// Makes the renderer ready: the interrupts, the thread that sends the frames, the packets' memory, the texture and the
// defer manager, the display mode. Purge undoes it. (No C yet; a draft is in host/drafts.)
INCLUDE_ASM("render/ps2graphicsman", cPS2GraphicsMan_Init);

//100%
INCLUDE_ASM("render/ps2graphicsman", Purge__15cPS2GraphicsMan);
#ifdef SKIP_ASM
void cPS2GraphicsMan::Purge()
{
    DisableIntc(kINTC_VBLANK_S);
    RemoveIntcHandler(kINTC_VBLANK_S, mIntcHandlerId);
    DisableDmac(kDMAC_VIF1);
    RemoveDmacHandler(0, mDmacHandlerId);
    TerminateThread(mKickThreadId);
    DeleteThread(mKickThreadId);
    DeleteSema(mKickSema);
    DeleteSema(mQueueMutex);
    operator_delete((int*)mpDeferMan);
    mTexMan->purgeAll();
    operator_delete((int*)mTexMan);
    tIntcHandlerTable_shutdown(intcHandlerTable);
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", GetDisplayMode__15cPS2GraphicsManiiUiUiii);
#ifdef SKIP_ASM
/**
 * Finds the display mode of a size and of formats given in bits a pixel. -1: there is none.
 *
 * Retail bug: a 16 bit display (@p bpp) falls through and finds the 24 bit modes too.
 *
 * @param clutBpp  the frame buffer's bits
 * @param fmt      the z buffer's; only 24 finds one
 * @param id       1 for the progressive modes
 */
int cPS2GraphicsMan::GetDisplayMode(int width, int height, unsigned int bpp, unsigned int clutBpp, int fmt, int id)
{
    int i;
    tDisplayMode* mode = DisplayModes;
    for (i = 0; i < NumDisplayModes; i++, mode++) {
        if (mode->mFrameWidth == width && mode->mFrameHeight == height && mode->mDTV == id) {
            int displayFits = 0;
            int frameFits = 0;
            int depthFits = 0;
            switch (bpp) {
            case 16:
                if (mode->mDisplayPSM == kGS_PSMCT16) displayFits = 1; else displayFits = 0;
            case 24:
                if (mode->mDisplayPSM == kGS_PSMCT24) displayFits = 1;
                break;
            case 32:
                if (mode->mDisplayPSM == kGS_PSMCT32) displayFits = 1; else displayFits = 0;
                break;
            }
            switch (clutBpp) {
            case 16:
                if (mode->mFramePSM == kGS_PSMCT16) frameFits = 1; else frameFits = 0;
                break;
            case 24:
                if (mode->mFramePSM == kGS_PSMCT24) frameFits = 1; else frameFits = 0;
                break;
            case 32:
                if (mode->mFramePSM == kGS_PSMCT32) frameFits = 1; else frameFits = 0;
                break;
            }
            if (fmt == 24) {
                if (mode->mZBufferPSM == kGS_PSMZ24) depthFits = 1; else depthFits = 0;
            }
            if (displayFits && frameFits && depthFits) {
                return i;
            }
        }
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", SetDisplayMode__15cPS2GraphicsManiiUiUiii);
#ifdef SKIP_ASM
bool cPS2GraphicsMan::SetDisplayMode(int width, int height, unsigned int bpp, unsigned int clutBpp, int fmt, int id)
{
    int i = GetDisplayMode(width, height, bpp, clutBpp, fmt, id);
    if (i >= 0) {
        return SetDisplayMode1(i);
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", SetDisplayMode1__15cPS2GraphicsMani);
#ifdef SKIP_ASM
bool cPS2GraphicsMan::SetDisplayMode1(int idx)
{
    if (CurrentDisplayMode == idx) {
        return true;
    }
    applyDisplayMode(DisplayModes[idx].mDisplayWidth, DisplayModes[idx].mDisplayHeight, DisplayModes[idx].mFrameWidth,
                     DisplayModes[idx].mFrameHeight, DisplayModes[idx].mDisplayPSM, DisplayModes[idx].mFramePSM,
                     DisplayModes[idx].mZBufferPSM, 0, DisplayModes[idx].mInterlace ? 1 : 0,
                     DisplayModes[idx].mInterlace ? kGS_FFMD_FIELD : kGS_FFMD_FRAME, DisplayModes[idx].mDTV);
    CurrentDisplayMode = idx;
    return true;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", GetDisplayModeName__15cPS2GraphicsMani);
#ifdef SKIP_ASM
const char* cPS2GraphicsMan::GetDisplayModeName(int mode)
{
    return DisplayModes[mode].m_name;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", SetDTV__15cPS2GraphicsManb);
#ifdef SKIP_ASM
void cPS2GraphicsMan::SetDTV(bool enable)
{
    SetDisplayMode(512, 448, 24, 32, 24, enable);
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", PushViewport__15cPS2GraphicsMan);
#ifdef SKIP_ASM
extern "C" void cPS2GraphicsMan_sViewportStack_operatorE(sViewportStack* dst, sViewportStack* src);

// (No check that the stack has room.)
void cPS2GraphicsMan::PushViewport()
{
    sViewportStack* saved = &mViewportStack[mViewportDepth];
    saved->mScissor = mScissor;
    saved->mDeferScissorIndex = mpDeferMan->mActivePortIndex;
    saved->mPerspFar = mPerspFar;
    saved->mPerspFov = mPerspFov;
    Mat4CopySwappedVolatile(&saved->mScreenMatrix, &mScreenMatrix);
    saved->mClipMin = mClipMin;
    saved->mClipMax = mClipMax;
    Mat4CopySwappedVolatile(&saved->mWorld, &mWorld);
    Mat4CopySwappedVolatile(&saved->mView, &mView);
    Mat4CopySwappedVolatile(&saved->mGuardBandMatrix, &mGuardBandMatrix);
    saved->mGuardScale = mGuardScale;
    saved->mGuardOffset = mGuardOffset;
    Mat4CopySwappedVolatile(&saved->mViewProj, &mViewProj);
    Mat4CopySwappedVolatile(&saved->mNetMatrix, &mNetMatrix);
    saved->mScreenScale = mScreenScale;
    saved->mScreenOffset = mScreenOffset;
    saved->mSortZFar = mSortZFar;
    saved->mSortZScale = mSortZScale;
    mViewportDepth++;
    cPS2GraphicsMan_sViewportStack_operatorE(&mViewportStack[mViewportDepth], saved);
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", PopViewport__15cPS2GraphicsMan);
#ifdef SKIP_ASM
void cPS2GraphicsMan::PopViewport()
{
    mViewportDepth--;
    sViewportStack* saved = &mViewportStack[mViewportDepth];
    mScissor = saved->mScissor;
    if (saved->mDeferScissorIndex == cPS2DeferManager::kNoActivePort) {
        mpDeferMan->findOrAddScissor(&mScissor);
    } else {
        mpDeferMan->mActivePortIndex = saved->mDeferScissorIndex;
    }
    mPerspFar = saved->mPerspFar;
    mPerspFov = saved->mPerspFov;
    Mat4CopySwappedVolatile(&mScreenMatrix, &saved->mScreenMatrix);
    mClipMin = saved->mClipMin;
    mClipMax = saved->mClipMax;
    Mat4CopySwappedVolatile(&mWorld, &saved->mWorld);
    Mat4CopySwappedVolatile(&mView, &saved->mView);
    Mat4CopySwappedVolatile(&mGuardBandMatrix, &saved->mGuardBandMatrix);
    mGuardScale = saved->mGuardScale;
    mGuardOffset = saved->mGuardOffset;
    Mat4CopySwappedVolatile(&mViewProj, &saved->mViewProj);
    Mat4CopySwappedVolatile(&mNetMatrix, &saved->mNetMatrix);
    mScreenScale = saved->mScreenScale;
    mScreenOffset = saved->mScreenOffset;
    mSortZFar = saved->mSortZFar;
    mSortZScale = saved->mSortZScale;
    mMatricesValid = 0;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", setClippedScissor__15cPS2GraphicsManffff);
#ifdef SKIP_ASM
// The scissor for a rectangle, as much of it as is on the screen.
void cPS2GraphicsMan::setClippedScissor(float x, float y, float w, float rectHeight)
{
    int screenWidth = GetScreenWidth();
    int screenHeight = GetScreenHeight();
    if (x < 0.0f) {
        w += x;
        x = 0.0f;
    }
    if (y < 0.0f) {
        rectHeight += y;
        y = 0.0f;
    }
    int left = (int)x;
    mScissor.x = left < screenWidth - 1 ? left : screenWidth - 1;
    int top = (int)y;
    mScissor.y = top < screenHeight - 1 ? top : screenHeight - 1;
    int wide = (int)w;
    int maxWide = screenWidth - mScissor.x;
    int width;
    if (wide >= 0) {
        width = maxWide < wide ? maxWide : wide;
    } else {
        width = 0;
    }
    mScissor.w = width;
    int high = (int)rectHeight;
    int maxHigh = screenHeight - mScissor.y;
    int height;
    if (high >= 0) {
        height = maxHigh < high ? maxHigh : high;
    } else {
        height = 0;
    }
    mScissor.h = height;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("render/ps2graphicsman", SetViewportWindow__15cPS2GraphicsManffffi);
#ifdef SKIP_ASM
// On a letterboxed TV the window stays between the bars. (Retail bug: its height is cut to the picture's, not its lower
// edge.)
void cPS2GraphicsMan::SetViewportWindow(float x, float y, float w, float rectHeight, int)
{
    int screenHeight = GetScreenHeight();
    int format = mTVDisplayFormat.mDisplayFormat;
    if (format <= GM_ANIMORPHIC) {
        if (format >= GM_FULLSCREEN) {
            float full = (float)screenHeight;
            float top = mTVDisplayFormat.mfTVYOffset * full;
            if (y < top) {
                y = top;
            }
            float maxHeight = mTVDisplayFormat.mfTVYScale * full;
            if (maxHeight < rectHeight) {
                rectHeight = maxHeight;
            }
        }
    }
    mViewportStack[mViewportDepth].mWindow[0] = x;
    mViewportStack[mViewportDepth].mWindow[1] = y;
    mViewportStack[mViewportDepth].mWindow[2] = w;
    mViewportStack[mViewportDepth].mWindow[3] = rectHeight;
    setClippedScissor(x, y, w, rectHeight);
    mpDeferMan->findOrAddScissor(&mScissor);
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", GetViewportWindow__15cPS2GraphicsMan);
#ifdef SKIP_ASM
// The window in whole pixels.
tRect cPS2GraphicsMan::GetViewportWindow()
{
    int depth = mViewportDepth;
    float* window = mViewportStack[depth].mWindow;
    int x = (int)window[0];
    int y = (int)window[1];
    int w = (int)window[2];
    int h = (int)window[3];
    return tRect((float)x, (float)y, (float)w, (float)h);
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", GetViewportFOV__15cPS2GraphicsMan);
#ifdef SKIP_ASM
float cPS2GraphicsMan::GetViewportFOV()
{
    int depth = mViewportDepth;
    return mViewportStack[depth].mProjParams[2];
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", GetViewportPerspective__15cPS2GraphicsManRfN21);
#ifdef SKIP_ASM
void cPS2GraphicsMan::GetViewportPerspective(float& fov, float& minz, float& maxz)
{
    sViewportStack* viewport = &mViewportStack[mViewportDepth];
    fov = viewport->mProjParams[2];
    minz = viewport->mProjParams[0];
    maxz = viewport->mProjParams[1];
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", SetViewportPerspective__15cPS2GraphicsManfff);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// A row of a matrix's column: x of the four rows, and so on.
#define SET_COLUMN(matrix, field, a, b, c, d) \
    (matrix).row[0].field = a;                \
    (matrix).row[1].field = b;                \
    (matrix).row[2].field = c;                \
    (matrix).row[3].field = d

#define SET_VECTOR(v, ax, ay, az, aw) \
    (v).x = ax;                       \
    (v).y = ay;                       \
    (v).z = az;                       \
    (v).w = aw

// A letterboxed or anamorphic picture's proportions.
static inline void adjustAspect(const cPS2GraphicsMan* gfx, float& x, float& y)
{
    int format = gfx->mTVDisplayFormat.mDisplayFormat;
    if (format <= GM_ANIMORPHIC) {
        if (format >= GM_FULLSCREEN) {
            x *= gfx->mTVDisplayFormat.mfXAspectAdjust;
            y *= gfx->mTVDisplayFormat.mfYAspectAdjust;
        }
    }
}

/**
 * Sets a perspective projection for the current viewport, two ways: mScreenMatrix takes a point of the camera's space
 * straight to the GS's (sixteenths of a pixel around 2048, the depth of the z buffer); mViewProj goes to -1..1, with
 * mScreenScale and mScreenOffset for the rest, which VU1 uses. mView is the same for the whole of the GS's 4096 pixels,
 * so that a triangle need only be clipped where it leaves those (the guard band).
 *
 * @param fov  half the angle across, in radians
 */
void cPS2GraphicsMan::SetViewportPerspective(float fov, float zNear, float zFar)
{
    sViewportStack* viewport = &mViewportStack[mViewportDepth];
    viewport->mProjectionType = 0;
    viewport->mProjParams[0] = zNear;
    viewport->mProjParams[1] = zFar;
    viewport->mProjParams[2] = fov;
    float x = mViewportStack[mViewportDepth].mWindow[0];
    float y = mViewportStack[mViewportDepth].mWindow[1];
    float w = mViewportStack[mViewportDepth].mWindow[2];
    float h = mViewportStack[mViewportDepth].mWindow[3];
    float depthScale, depthOffset, depthRange;
    if (mCurrentZBFormat == kGS_PSMZ24) {
        depthRange = 16777215.0f;
        depthScale = -8388467.5f;
        depthOffset = 8388467.5f;
    } else {
        depthRange = 65535.0f;
        depthScale = -32767.5f;
        depthOffset = 32767.5f;
    }
    mPerspFar = zFar;
    mPerspFov = fov;
    unsigned screenHeight = GetScreenHeight();
    unsigned screenWidth = GetScreenWidth();
    float aspect = (float)screenHeight * (4.0f / 3.0f) / (float)screenWidth;
    float sinFov, cosFov;
    fSinCos(fov, sinFov, cosFov);
    float scaleX = (w * 0.5f) / (sinFov / cosFov);
    float scaleY = scaleX * aspect;
    adjustAspect(this, scaleX, scaleY);
    float originX = 32768.0f - (float)(GetScreenWidth() * 8);
    float originY = 32768.0f - (float)(GetScreenHeight() * 8);
    float zA = (-depthRange * zNear) / (zFar - zNear);
    SET_COLUMN(mScreenMatrix, x, scaleX * 16.0f, 0.0f, (w * 0.5f + x) * 16.0f + originX, 0.0f);
    SET_COLUMN(mScreenMatrix, y, 0.0f, -scaleY * 16.0f, (h * 0.5f + y) * 16.0f + originY, 0.0f);
    mScreenMatrix.row[0].z = 0.0f;
    mScreenMatrix.row[1].z = 0.0f;
    mScreenMatrix.row[2].z = zA;
    float zB = -zFar * zA + viewport->mZBias;
    mScreenMatrix.row[3].z = zB;
    SET_COLUMN(mScreenMatrix, w, 0.0f, 0.0f, 1.0f, 0.0f);
    mClipMin.x = x * 16.0f + originX;
    mClipMin.y = y * 16.0f + originY;
    mClipMin.z = zA * zNear + zB;
    mClipMax.x = (x + w) * 16.0f + originX;
    mClipMax.y = (y + h) * 16.0f + originY;
    mClipMax.z = zA * zFar + zB;
    mClipMin.w = 1.0f / zNear;
    mClipMax.w = 1.0f / zFar;
    mMatricesValid = 0;

    float windowAspect = aspect * (w / h);
    float projX = 1.0f / tanf(fov);
    float projY = 1.0f / tanf(fov) * windowAspect;
    adjustAspect(this, projX, projY);
    float fullWidth = (float)GetScreenWidth();
    float centreX = (w * 0.5f - fullWidth * 0.5f) + x;
    float fullHeight = (float)GetScreenHeight();
    float centreY = (h * 0.5f - fullHeight * 0.5f) + y;
    float zz = (zFar + zNear) / (zFar - zNear);
    float zw = -(2.0f * zFar * zNear) / (zFar - zNear);
    SET_VECTOR(mViewProj.row[0], projX, 0.0f, 0.0f, 0.0f);
    SET_VECTOR(mViewProj.row[1], 0.0f, projY, 0.0f, 0.0f);
    SET_VECTOR(mViewProj.row[2], 0.0f, 0.0f, zz, 1.0f);
    SET_VECTOR(mViewProj.row[3], 0.0f, 0.0f, zw, 0.0f);
    SET_VECTOR(mScreenScale, w * 0.5f, -(h * 0.5f), depthScale, 0.0f);
    SET_VECTOR(mScreenOffset, centreX + 2047.5f, centreY + 2047.5f, depthOffset + viewport->mZBias, 0.0f);

    float guardWidth = 2048.0f - 2.0f * AbsF(centreX);
    float guardHeight = 2048.0f - 2.0f * AbsF(centreY);
    SET_VECTOR(mView.row[0], (w / guardWidth) * projX, 0.0f, 0.0f, 0.0f);
    SET_VECTOR(mView.row[1], 0.0f, (h / guardHeight) * projY, 0.0f, 0.0f);
    SET_VECTOR(mView.row[2], 0.0f, 0.0f, zz, 1.0f);
    SET_VECTOR(mView.row[3], 0.0f, 0.0f, zw, 0.0f);
    SET_VECTOR(mGuardScale, guardWidth * 0.5f, -(guardHeight * 0.5f), depthScale, 0.0f);
    SET_VECTOR(mGuardOffset, centreX + 2047.5f, centreY + 2047.5f, depthOffset + viewport->mZBias, 0.0f);
    setClippedScissor(x, y, w, h);
    mSortZFar = 40000.0f;
    SET_VECTOR(mSortZScale, 1023.0f, 0.0f, 0.0f, 1023.0f / 40000.0f);
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", SetViewportZBias__15cPS2GraphicsManfRC8t4Vector);
#ifdef SKIP_ASM
// How much nearer in the z buffer a point is when it moves @p dist towards the camera's back.
static inline float depthBias(const cPS2GraphicsMan* gfx, const t4Vector& pos, float dist)
{
    if (dist != 0.0f) {
        t4Vector forward(gfx->mCurrentView->row[0].z, gfx->mCurrentView->row[1].z, gfx->mCurrentView->row[2].z,
                         0.0f);
        t4Vector here = gfx->mNetMatrix * pos;
        t4Vector there = gfx->mNetMatrix * (pos + forward * dist);
        float hereZ = here.z / here.w;
        float thereZ = there.z / there.w;
        if (-1.0f <= hereZ && hereZ <= 1.0f && -1.0f <= thereZ && thereZ <= 1.0f) {
            return gfx->mScreenScale.z * (thereZ - hereZ);
        }
    }
    return 0.0f;
}

// Draws what follows as if it stood @p dist further away, by the difference that makes at @p pos.
void cPS2GraphicsMan::SetViewportZBias(float dist, const t4Vector& pos)
{
    sViewportStack* viewport = &mViewportStack[mViewportDepth];
    updateNetMat();
    float bias = depthBias(this, pos, dist);
    if (bias != viewport->mZBias) {
        viewport->mZBias = bias;
        float offset = 32767.5f;
        if (mCurrentZBFormat == kGS_PSMZ24) {
            offset = 8388467.5f;
        }
        mScreenOffset.z = offset + bias;
        mGuardOffset.z = offset + viewport->mZBias;
        mMatricesValid = 0;
    }
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", SetViewportOrthographic__15cPS2GraphicsManffffffii);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
static inline void getDepthRange(const cPS2GraphicsMan* gfx, float& range)
{
    if (gfx->mCurrentZBFormat == kGS_PSMZ24) {
        range = 16777215.0f;
    } else {
        range = 65535.0f;
    }
}

// The same without perspective: the box from (cx, cy), fx wide and fy high, fills the viewport.
void cPS2GraphicsMan::SetViewportOrthographic(float cx, float cy, float fx, float fy, float zNear, float zFar, int, int)
{
    sViewportStack* viewport = &mViewportStack[mViewportDepth];
    viewport->mProjectionType = 1;
    viewport->mProjParams[0] = zNear;
    viewport->mProjParams[1] = zFar;
    float x = mViewportStack[mViewportDepth].mWindow[0];
    float y = mViewportStack[mViewportDepth].mWindow[1];
    float w = mViewportStack[mViewportDepth].mWindow[2];
    float h = mViewportStack[mViewportDepth].mWindow[3];
    float depthRange;
    getDepthRange(this, depthRange);
    float originX = 32768.0f - (float)(GetScreenWidth() * 8);
    float originY = 32768.0f - (float)(GetScreenHeight() * 8);
    float scaleX = w / fx * 16.0f;
    float scaleY = h / fy * 16.0f;

    float zA = -depthRange / (zFar - zNear);
    float zB = -zFar * zA;
    SET_COLUMN(mScreenMatrix, x, scaleX, 0.0f, 0.0f, x * 16.0f - scaleX * cx + originX);
    SET_COLUMN(mScreenMatrix, y, 0.0f, scaleY, 0.0f, y * 16.0f - scaleY * cy + originY);
    SET_COLUMN(mScreenMatrix, z, 0.0f, 0.0f, zA, zB);
    SET_COLUMN(mScreenMatrix, w, 0.0f, 0.0f, 0.0f, 1.0f);
    SET_VECTOR(mClipMin, x * 16.0f + originX, y * 16.0f + originY, zA * zNear + zB, 1.0f);
    SET_VECTOR(mClipMax, (x + w) * 16.0f + originX, (y + h) * 16.0f + originY, zA * zFar + zB, 1.0f);
    mMatricesValid = 0;

    float depthScale, depthOffset;
    if (mCurrentZBFormat == kGS_PSMZ24) {
        depthScale = -8388467.5f;
        depthOffset = 8388467.5f;
    } else {
        depthScale = -32767.5f;
        depthOffset = 32767.5f;
    }
    float projX = 2.0f / fx;
    float projY = 2.0f / fy;
    float fullWidth = (float)GetScreenWidth();
    float centreX = (w * 0.5f - fullWidth * 0.5f) + x;
    float fullHeight = (float)GetScreenHeight();
    float centreY = (h * 0.5f - fullHeight * 0.5f) + y;
    float zz = 2.0f / (zFar - zNear);
    float zw = -(zFar + zNear) / (zFar - zNear);
    SET_VECTOR(mViewProj.row[0], projX, 0.0f, 0.0f, 0.0f);
    SET_VECTOR(mViewProj.row[1], 0.0f, projY, 0.0f, 0.0f);
    SET_VECTOR(mViewProj.row[2], 0.0f, 0.0f, zz, 0.0f);
    SET_VECTOR(mViewProj.row[3], -1.0f, -1.0f, zw, 1.0f);
    SET_VECTOR(mScreenScale, w * 0.5f, h * 0.5f, depthScale, 0.0f);
    float offsetX = (centreX + 2047.5f) - cx * w / fx;
    float offsetY = (centreY + 2047.5f) - cy * h / fy;
    SET_VECTOR(mScreenOffset, offsetX, offsetY, depthOffset, 0.0f);

    float guardWidth = 2048.0f - 2.0f * AbsF(centreX);
    float guardHeight = 2048.0f - 2.0f * AbsF(centreY);
    float guardX = w / guardWidth;
    float guardY = h / guardHeight;
    SET_VECTOR(mView.row[0], guardX * projX, 0.0f, 0.0f, 0.0f);
    SET_VECTOR(mView.row[1], 0.0f, guardY * projY, 0.0f, 0.0f);
    SET_VECTOR(mView.row[2], 0.0f, 0.0f, zz, 0.0f);
    SET_VECTOR(mView.row[3], -guardX, -guardY, zw, 1.0f);
    SET_VECTOR(mGuardScale, guardWidth * 0.5f, guardHeight * 0.5f, depthScale, 0.0f);
    SET_VECTOR(mGuardOffset, offsetX, offsetY, depthOffset, 0.0f);
    setClippedScissor(x, y, w, h);
    mSortZFar = 40000.0f;
    SET_VECTOR(mSortZScale, 1023.0f, 0.0f, 0.0f, 1023.0f / 40000.0f);
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", SetTVDisplayFormat__15cPS2GraphicsMani);
#ifdef SKIP_ASM
void cPS2GraphicsMan::SetTVDisplayFormat(int mode)
{
    mTVDisplayFormat.mDisplayFormat = mode;
    switch (mode) {
    case GM_FULLSCREEN:
        mTVDisplayFormat.mfTVYOffset = 0.0f;
        mTVDisplayFormat.mfTVYScale = 1.0f;
        mTVDisplayFormat.mfXAspectAdjust = 1.0f;
        mTVDisplayFormat.mfYAspectAdjust = 1.0f;
        break;
    case GM_WIDESCREEN:
        mTVDisplayFormat.mfTVYOffset = 0.125f;
        mTVDisplayFormat.mfTVYScale = 0.75f;
        mTVDisplayFormat.mfXAspectAdjust = 0.75f;
        mTVDisplayFormat.mfYAspectAdjust = 0.75f;
        break;
    case GM_ANIMORPHIC:
        mTVDisplayFormat.mfXAspectAdjust = 0.75f;
        mTVDisplayFormat.mfTVYOffset = 0.0f;
        mTVDisplayFormat.mfTVYScale = 1.0f;
        mTVDisplayFormat.mfYAspectAdjust = 1.0f;
        break;
    }
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", SetTVDisplayFormat1__15cPS2GraphicsManRC16tTVDisplayFormat);
#ifdef SKIP_ASM
void cPS2GraphicsMan::SetTVDisplayFormat1(const tTVDisplayFormat& src)
{
    mTVDisplayFormat = src;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", DrawFrame__15cPS2GraphicsMan);
#ifdef SKIP_ASM
// Ends the frame: hands its packets to the kick thread and goes on in the other half of the packet buffers.
void cPS2GraphicsMan::DrawFrame()
{
    SetViewportWindow1(tRect(0.0f, 0.0f, (float)GetScreenWidth(), (float)GetScreenHeight()), 1);
    RestoreFrameLock();

    ulong* draws = mVifCursor;
    ulong* uploads = mGifCursor;
    ulong* drawsOver;
    ulong* uploadsOver;
    mpDeferMan->buildDmaChains(&mVifCursor, &drawsOver, &mGifCursor, &uploadsOver);

    WaitSema(mQueueMutex);
    volatile int* states = mBufState;
    mQueuedIndex = mBuildIndex;
    volatile int* state = &states[mQueuedIndex];
    mQueuedVif1 = draws;
    mQueuedVif2 = drawsOver;
    mQueuedGif1 = uploads;
    mQueuedGif2 = uploadsOver;
    *state = kBuf_Queued;
    SignalSema(mQueueMutex);
    SignalSema(mKickSema);

    mBuildIndex = mBuildIndex == 0;
    mGifBuildIndex = mGifBuildIndex == 0;
    mVifCursor = mVifHalfStart = (ulong*)(mVifBuffBase + mBuildIndex * kVifHalfBytes);
    mGifCursor = mGifHalfStart = (ulong*)(mGifBuffBase + mGifBuildIndex * kGifHalfBytes);
    InvalidDCache(mVifCursor, (char*)mVifCursor + kVifHalfBytes);
    InvalidDCache(mGifCursor, (char*)mGifCursor + kGifHalfBytes);

    SetDefaultDrawState();
    mpDeferMan->resetFrame();
    mTexMan->func_003673D0();
    SetViewportWindow1(tRect(0.0f, 0.0f, (float)GetScreenWidth(), (float)GetScreenHeight()), 1);
    func_00361F90(intcHandlerTable);
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", DrawSprite__15cPS2GraphicsManRC8t4VectorRC8t2VectorN22RC5tARGB);
#ifdef SKIP_ASM
// Draws a sprite that faces the camera, nothing if both its corners are off the same side of the screen.
void cPS2GraphicsMan::DrawSprite(const t4Vector& pos, const t2Vector& halfSize, const t2Vector& uv0,
                                 const t2Vector& uv1, const tARGB& colour)
{
    updateNetMat();
    t4Vector centre = mScreenWorld * pos;
    float wide = halfSize.x;
    float high = halfSize.y;
    float invW = 1.0f / centre.w;
    float scaleX = mScreenMatrix.row[0].x * wide;
    float scaleY = mScreenMatrix.row[1].y * high;
    centre.x *= invW;
    centre.y *= invW;
    centre.w = invW;
    t4Vector extent;
    extent.x = scaleX * invW;
    extent.y = scaleY * invW;
    extent.z = 0.0f;
    extent.w = 0.0f;
    t4Vector corner0 = centre - extent;
    t4Vector corner1 = centre + extent;
    if (projOutCode(corner0) & projOutCode(corner1)) {
        return;
    }

    float q = 1.0f;
    ulong* start = mVifCursor;
    ulong* packet = UNCACHED(start);
    const int* st0 = (const int*)&uv0;
    const int* st1 = (const int*)&uv1;
    *(quadword*)packet = DMA_TAG(kDMATag_CNT, 5);
    packet[2] = 0;
    packet[3] = VIF_PAIR(0, VIF_DIRECT(4));
    packet[4] = GIF_TAG(1, 1, 0, 0, kGIF_REGLIST, 6);
    packet[5] = 0x525120;       // PRIM ST RGBAQ XYZ2, ST XYZ2
    packet[6] = 0x5E;           // a sprite, textured and blended
    packet[7] = GS_ST(st0[0], st0[1]);
    packet[8] = GS_RGBAQ((int)(colour.R * 128.0f), (int)(colour.G * 128.0f), (int)(colour.B * 128.0f),
                         (int)(colour.A * 128.0f), *(unsigned int*)&q);
    packet[9] = GS_XYZ((int)corner0.x, (int)corner0.y, (int)(corner0.z * corner0.w));
    packet[10] = GS_ST(st1[0], st1[1]);
    packet[11] = GS_XYZ((int)corner1.x, (int)corner1.y, (int)(corner1.z * corner1.w));
    packet += 12;
    ulong* end = PHYSICAL(packet);
    mVifCursor = end;
    AddDMAToWorld(start, end, false);
    mVifCursor += 2;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", DrawRotatedSprite__15cPS2GraphicsManRC8t4VectorRC8t2VectorN22RC5tARGBfi);
#ifdef SKIP_ASM
// A direction of the camera's plane in the world.
static inline void toWorld(t4Vector* out, const t4Matrix* view, const t4Vector& v)
{
    float x = v.x * view->row[0].x + v.y * view->row[0].y;
    float y = v.x * view->row[1].x + v.y * view->row[1].y;
    float z = v.x * view->row[2].x + v.y * view->row[2].y;
    float w = v.x * view->row[3].x + v.y * view->row[3].y;
    out->x = x;
    out->y = y;
    out->z = z;
    out->w = w;
}

// The same, turned by @p rotationRads and drawn @p numPass times over itself.
void cPS2GraphicsMan::DrawRotatedSprite(const t4Vector& pos, const t2Vector& halfSize, const t2Vector& uv0,
                                        const t2Vector& uv1, const tARGB& colour, float rotationRads, int numPass)
{
    updateNetMat();
    float q = 1.0f;
    t4Vector centre = GetScreenCoord(pos);
    float sinAngle, cosAngle;
    fSinCos(rotationRads, sinAngle, cosAngle);
    t4Vector axisU;
    t4Vector axisV(cosAngle, sinAngle, 0.0f, 0.0f);
    toWorld(&axisU, mCurrentView, axisV);
    toWorld(&axisV, mCurrentView, t4Vector(-axisV.y, axisV.x, axisV.z, axisV.w));
    t4Vector edgeU = pos + axisU * halfSize.x;
    t4Vector edgeV = pos + axisV * halfSize.y;
    edgeU.w = q;
    edgeV.w = q;
    t4Vector halfU = GetScreenCoord(edgeU) - centre;
    t4Vector halfV = GetScreenCoord(edgeV) - centre;
    t4Vector corner0 = centre - halfU - halfV;
    t4Vector corner1 = centre + halfU - halfV;
    t4Vector corner2 = centre - halfU + halfV;
    t4Vector corner3 = centre + halfU + halfV;

    ulong* start = mVifCursor;
    ulong* packet = UNCACHED(start);
    const int* st0 = (const int*)&uv0;
    const int* st1 = (const int*)&uv1;
    int originX = (0x800 - (mFBWidth >> 1)) << 4;
    int originY = (0x800 - (mFBHeight >> 1)) << 4;
    int x0 = originX + (int)(corner0.x * 16.0f);
    int y0 = originY + (int)(corner0.y * 16.0f);
    int x1 = originX + (int)(corner1.x * 16.0f);
    int y1 = originY + (int)(corner1.y * 16.0f);
    int x2 = originX + (int)(corner2.x * 16.0f);
    int y2 = originY + (int)(corner2.y * 16.0f);
    int x3 = originX + (int)(corner3.x * 16.0f);
    int y3 = originY + (int)(corner3.y * 16.0f);
    int z = (int)centre.z;
    int red = (int)(colour.R * 128.0f);
    int green = (int)(colour.G * 128.0f);
    int blue = (int)(colour.B * 128.0f);
    int alpha = (int)(colour.A * 128.0f);
    for (int i = 0; i < numPass; i++) {
        packet[0] = DMA_TAG(kDMATag_CNT, 7);
        packet[1] = 0;
        packet[2] = 0;
        packet[3] = VIF_PAIR(0, VIF_DIRECT(6));
        packet[4] = GIF_TAG(1, 1, 0, 0, kGIF_REGLIST, 10);
        packet[5] = 0x5252525210;   // PRIM RGBAQ, then ST XYZ2 for each corner
        packet[6] = 0x54;           // a strip, textured and blended
        packet[7] = GS_RGBAQ(red, green, blue, alpha, *(unsigned int*)&q);
        packet[8] = GS_ST(st0[0], st0[1]);
        packet[9] = GS_XYZ(x0, y0, z);
        packet[10] = GS_ST(st1[0], st0[1]);
        packet[11] = GS_XYZ(x1, y1, z);
        packet[12] = GS_ST(st0[0], st1[1]);
        packet[13] = GS_XYZ(x2, y2, z);
        packet[14] = GS_ST(st1[0], st1[1]);
        packet[15] = GS_XYZ(x3, y3, z);
        packet += 16;
    }
    ulong* end = PHYSICAL(packet);
    mVifCursor = end;
    AddDMAToWorld(start, end, false);
    mVifCursor += 2;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", DrawString3D__15cPS2GraphicsManR5cFontffPCcffffRC5tARGBf);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// Homogeneous position with a const-reference constructor: its stores, w included, go straight to the stack.
struct t4VectorRefInit : t4Vector {
    t4VectorRefInit(const float& ax, const float& ay, const float& az, const float& aw)
    {
        x = ax;
        y = ay;
        z = az;
        w = aw;
    }
};

// Both values are worked out before either is stored.
static inline void setPair(t2Vector& pair, float x, float y)
{
    pair.x = x;
    pair.y = y;
}

// A character's glyph: those up to LastLinearCode follow each other, the rest are searched. 0: the font has none so
// low.
static inline tGlyph* findGlyph(cFont* font, int code)
{
    if (code < font->FirstCode)
        return 0;
    if (code <= font->LastLinearCode)
        return font->Glyphs + code - font->FirstCode;
    int lo = font->LastLinearCode - font->FirstCode;
    int hi = font->NumGlyphs;
    do {
        int mid = (lo + hi) >> 1;
        tGlyph* glyph = font->Glyphs + mid;
        if (code == glyph->code)
            return glyph;
        if (code < glyph->code)
            hi = mid;
        else
            lo = mid + 1;
    } while (lo < hi);
    return font->MissingGlyph;
}

// The packet's start, once the glyphs (a sprite each) are in it from packet + 10 on.
static inline void writeStringHeader(ulong* packet, int numGlyphs, const tARGB& color)
{
    packet[0] = DMA_TAG(kDMATag_CNT, numGlyphs * 2 + 4);
    packet[1] = 0;
    packet[2] = 0;
    packet[3] = VIF_PAIR(0, VIF_DIRECT(numGlyphs * 2 + 3));
    packet[4] = GIF_TAG(1, 0, 0, 0, kGIF_REGLIST, 2);
    packet[5] = 0x10;           // PRIM RGBAQ
    packet[6] = 0x56;           // sprites, textured and blended
    packet[7] = GS_RGBAQ((int)(color.R * 204.0f), (int)(color.G * 204.0f), (int)(color.B * 204.0f),
                         (int)(color.A * 128.0f), floatBits(1.0f));
    packet[8] = GIF_TAG(numGlyphs, 1, 0, 0, kGIF_REGLIST, 4);
    packet[9] = 0x5252;         // ST XYZ2, ST XYZ2
}

/**
 * Draws a string, a sprite for each glyph. In an orthographic viewport (the 2D pages) the corners are only scaled and
 * moved; in a perspective one each glyph faces the camera at its own depth.
 *
 * @param sx, sy  the size of the font's units
 * @param su, sv  the size of a texel in the texture
 */
void cPS2GraphicsMan::DrawString3D(cFont& font, float x, float y, const char* text, float sx, float sy, float su,
                                   float sv, const tARGB& color, float z)
{
    updateNetMat();
    ulong* start = mVifCursor;
    ulong* packet = UNCACHED(start);
    ulong* out = packet + 10;
    int numGlyphs = 0;
    if (mViewportStack[mViewportDepth].mProjectionType != 0) {
        float depth = mScreenMatrix.row[2].z * z + mScreenMatrix.row[3].z;
        t4Vector corner0;
        t4Vector corner1;
        corner0.z = depth;
        corner0.w = 1.0f;
        corner1.z = depth;
        corner1.w = 1.0f;
        for (; *text; text++) {
            tGlyph* glyph = findGlyph(&font, (unsigned char)*text);
            if (glyph) {
                numGlyphs++;
                t2Vector uv0;
                t2Vector uv1;
                setPair(uv0, glyph->u * su, glyph->v * sv);
                setPair(uv1, (glyph->u + glyph->width) * su, (glyph->v + glyph->height) * sv);
                corner0.x = (x + glyph->xoffset * sx) * mScreenMatrix.row[0].x + mScreenMatrix.row[3].x;
                corner0.y = (y + glyph->yoffset * sy) * mScreenMatrix.row[1].y + mScreenMatrix.row[3].y;
                corner1.x = corner0.x + glyph->width * sx * mScreenMatrix.row[0].x;
                corner1.y = corner0.y + glyph->height * sy * mScreenMatrix.row[1].y;
                out[0] = GS_ST(floatBits(uv0.x), floatBits(uv0.y));
                out[1] = GS_XYZ((int)corner0.x, (int)corner0.y, (int)corner0.z);
                out[2] = GS_ST(floatBits(uv1.x), floatBits(uv1.y));
                out[3] = GS_XYZ((int)corner1.x, (int)corner1.y, (int)corner1.z);
                out += 4;
                x += glyph->advance * sx;
            }
        }
    } else {
        for (; *text; text++) {
            tGlyph* glyph = findGlyph(&font, (unsigned char)*text);
            if (glyph) {
                numGlyphs++;
                t2Vector uv0;
                t2Vector uv1;
                t2Vector size;
                setPair(uv0, glyph->u * su, glyph->v * sv);
                setPair(uv1, (glyph->u + glyph->width) * su, (glyph->v + glyph->height) * sv);
                setPair(size, glyph->width * sx * 0.5f, glyph->height * sy * 0.5f);
                t4VectorRefInit pos(x + glyph->xoffset * sx + size.x, y + glyph->yoffset * sy + size.y, z, 1.0f);
                t4Vector centre = mScreenWorld * pos;
                float invW = 1.0f / centre.w;
                centre.x *= invW;
                centre.y *= invW;
                float dx = mScreenMatrix.row[0].x * size.x * invW;
                centre.w = invW;
                float dy = mScreenMatrix.row[1].y * size.y * invW;
                t4Vector extent(dx, dy, 0.0f, 0.0f);
                t4Vector corner0 = centre - extent;
                t4Vector corner1 = centre + extent;
                out[0] = GS_ST(floatBits(uv0.x), floatBits(uv0.y));
                out[1] = GS_XYZ((int)corner0.x, (int)corner0.y, (int)(corner0.z * corner0.w));
                out[2] = GS_ST(floatBits(uv1.x), floatBits(uv1.y));
                out[3] = GS_XYZ((int)corner1.x, (int)corner1.y, (int)(corner1.z * corner1.w));
                out += 4;
                x += glyph->advance * sx;
            }
        }
    }
    writeStringHeader(packet, numGlyphs, color);
    ulong* end = PHYSICAL(out);
    mVifCursor = end + 2;
    AddDMAToWorld(start, end, false);
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", DrawString3D1__15cPS2GraphicsManR5cFontffPCUsffffRC5tARGBf);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// The same for wide characters.
void cPS2GraphicsMan::DrawString3D1(cFont& font, float x, float y, const unsigned short* wideText, float sx, float sy,
                                    float su, float sv, const tARGB& color, float z)
{
    updateNetMat();
    ulong* start = mVifCursor;
    ulong* packet = SPRMan->claimBuffer(start, -1, 0);
    ulong* out = packet + 10;
    int numGlyphs = 0;
    if (mViewportStack[mViewportDepth].mProjectionType != 0) {
        float depth = mScreenMatrix.row[2].z * z + mScreenMatrix.row[3].z;
        t4Vector corner0;
        t4Vector corner1;
        corner0.z = depth;
        corner0.w = 1.0f;
        corner1.z = depth;
        corner1.w = 1.0f;
        for (; *wideText; wideText++) {
            tGlyph* glyph = findGlyph(&font, *wideText);
            if (glyph) {
                numGlyphs++;
                t2Vector uv0;
                t2Vector uv1;
                setPair(uv0, glyph->u * su, glyph->v * sv);
                setPair(uv1, (glyph->u + glyph->width) * su, (glyph->v + glyph->height) * sv);
                corner0.x = (x + glyph->xoffset * sx) * mScreenMatrix.row[0].x + mScreenMatrix.row[3].x;
                corner0.y = (y + glyph->yoffset * sy) * mScreenMatrix.row[1].y + mScreenMatrix.row[3].y;
                corner1.x = corner0.x + glyph->width * sx * mScreenMatrix.row[0].x;
                corner1.y = corner0.y + glyph->height * sy * mScreenMatrix.row[1].y;
                out[0] = GS_ST(floatBits(uv0.x), floatBits(uv0.y));
                out[1] = GS_XYZ((int)corner0.x, (int)corner0.y, (int)corner0.z);
                out[2] = GS_ST(floatBits(uv1.x), floatBits(uv1.y));
                out[3] = GS_XYZ((int)corner1.x, (int)corner1.y, (int)corner1.z);
                out += 4;
                x += glyph->advance * sx;
            }
        }
    } else {
        for (; *wideText; wideText++) {
            tGlyph* glyph = findGlyph(&font, *wideText);
            if (glyph) {
                numGlyphs++;
                t2Vector uv0;
                t2Vector uv1;
                t2Vector size;
                setPair(uv0, glyph->u * su, glyph->v * sv);
                setPair(uv1, (glyph->u + glyph->width) * su, (glyph->v + glyph->height) * sv);
                setPair(size, glyph->width * sx * 0.5f, glyph->height * sy * 0.5f);
                t4VectorRefInit pos(x + glyph->xoffset * sx + size.x, y + glyph->yoffset * sy + size.y, z, 1.0f);
                t4Vector centre = mScreenWorld * pos;
                float invW = 1.0f / centre.w;
                centre.x *= invW;
                centre.y *= invW;
                float dx = mScreenMatrix.row[0].x * size.x * invW;
                centre.w = invW;
                float dy = mScreenMatrix.row[1].y * size.y * invW;
                t4Vector extent(dx, dy, 0.0f, 0.0f);
                t4Vector corner0 = centre - extent;
                t4Vector corner1 = centre + extent;
                out[0] = GS_ST(floatBits(uv0.x), floatBits(uv0.y));
                out[1] = GS_XYZ((int)corner0.x, (int)corner0.y, (int)(corner0.z * corner0.w));
                out[2] = GS_ST(floatBits(uv1.x), floatBits(uv1.y));
                out[3] = GS_XYZ((int)corner1.x, (int)corner1.y, (int)(corner1.z * corner1.w));
                out += 4;
                x += glyph->advance * sx;
            }
        }
    }
    writeStringHeader(packet, numGlyphs, color);
    ulong* end = SPRMan->flushBufferTo(out, 4);
    mVifCursor = end + 2;
    AddDMAToWorld(start, end, false);
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", RenderTriStrip__15cPS2GraphicsManiP9tBxVertexi);
#ifdef SKIP_ASM
// The primitive and the registers of a strip's vertices: with a texture or without.
static inline void getStripFormat(const sDrawState& state, int& prim, ulong& registers)
{
    if (state.m_textureState.m_texid[0] >= 0) {
        prim = 0x5C;
        registers = 0x412;      // ST RGBAQ XYZF2
    } else {
        prim = 0x4C;
        registers = 0x41F;      // nothing, RGBAQ XYZF2
    }
}

// Draws a strip in packets of up to 72 vertices. Each starts with the last two of the one before.
void cPS2GraphicsMan::RenderTriStrip(int numVerts, tBxVertex* src, int)
{
    unsigned int program;
    if (triStripFirstFlag) {
        program = (unsigned int)D_12B0 >> 3;
    } else {
        program = (unsigned int)D_12B8 >> 3;
    }
    triStripFirstFlag = 0;
    SetVifCodeState(kVifCode_Models);
    SetDmaDataPtr(0);
    updateNetMat();
    int prim;
    ulong registers;
    if (m_pCurrentDrawState->m_textureState.m_texid[0] >= 0) {
        prim = 0x5C;
        registers = 0x412;      // ST RGBAQ XYZF2
    } else {
        prim = 0x4C;
        registers = 0x41F;      // nothing, RGBAQ XYZF2
    }
    cPS2ScratchPad* spr = SPRMan;
    ulong* start = mVifCursor;
    ulong* packet = spr->claimBuffer(start, -1, 0);
    int blockQuads = spr->mBlockSize;
    ulong* blockEnd = (ulong*)((char*)packet + blockQuads * 16);
    for (; numVerts >= 3; ) {
        int count = numVerts < 73 ? numVerts : 72;
        int quads = count * 3;
        numVerts -= count;
        if (packet + (quads + 5) * 2 >= blockEnd) {
            int blockBytes = blockQuads * 16;
            ulong* next = spr->flushBufferTo(packet, 4);
            mVifCursor = next;
            packet = spr->claimBuffer(next, -1, 0);
            blockEnd = (ulong*)((char*)packet + blockBytes);
        }
        packet[0] = DMA_TAG(kDMATag_CNT, quads + 4);
        packet[1] = 0;
        packet[2] = 0;
        packet[3] = VIF_PAIR(0, VIF_UNPACK_QUADS(quads + 2, VIF_DOUBLE_BUFFER));
        packet[4] = GIF_TAG(count, 1, 1, prim, kGIF_PACKED, 3);
        packet[5] = registers;
        packet[6] = (int64_t)count * 3;
        packet[7] = 0;
        packet += 8;
        tBxVertex* to = (tBxVertex*)packet;
        int i = count;
        while (i--) {
            *to++ = *src++;
        }
        numVerts += 2;
        src -= 2;
        packet = (ulong*)((tBxVertex*)packet + count);
        packet[0] = 0;
        packet[1] = VIF_PAIR(0, VIF_START(program));
        packet += 2;
    }
    ulong* end = spr->flushBufferTo(packet, 4);
    mVifCursor = end;
    AddDMAToWorld(start, end, false);
    mVifCursor += 2;
    SetVifCodeState(kVifCode_None);
    SetDmaDataPtr(0);
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", RenderIndexedTriList__15cPS2GraphicsManiiPCUcPC8t3VectorPC8t2VectorPC5tARGBRC8t3Vector);
#ifdef SKIP_ASM
/**
 * Draws triangles by their vertices' numbers. The transform is done here, with no clipping.
 *
 * Retail bug: with a texture it counts three vertices a triangle, but writes only one.
 */
void cPS2GraphicsMan::RenderIndexedTriList(int NumTris, int, const unsigned char* Indices, const t3Vector* P,
                                           const t2Vector* UV, const tARGB* Color, const t3Vector& Offset)
{
    SetVifCodeState(kVifCode_Models);
    SetDmaDataPtr(0);
    updateNetMat();
    tRenderMatrix* toScreen = (tRenderMatrix*)cPS2ScratchPad::freeSpace;
    *toScreen = *(const tRenderMatrix*)&t4mat_Identity;
    toScreen->translate(t4Vector(Offset, 1.0f));
    *toScreen = mScreenWorld * *toScreen;

    ulong* start = mVifCursor;
    ulong* packet = UNCACHED(start);
    if (m_pCurrentDrawState->m_textureState.m_texid[0] >= 0) {
        int quads = NumTris * 3 * 3 / 2 + ((NumTris * 3) & 1);
        unsigned int direct = VIF_DIRECT(quads + 3);
        packet[0] = DMA_TAG(kDMATag_CNT, quads + 4);
        packet[1] = 0;
        packet[2] = 0;
        packet[3] = VIF_PAIR(0, direct);
        packet[4] = GIF_TAG(1, 0, 0, 0, kGIF_PACKED, 1);
        packet[5] = kGIF_AD;
        packet[6] = 0x5B;           // triangles, smooth, textured and blended
        packet[7] = kGS_PRIM;
        packet[8] = GIF_TAG(NumTris, 1, 0, 0, kGIF_REGLIST, 9);
        packet[9] = 0x512512512UL;  // ST RGBAQ XYZ2, three times
        packet += 10;
        for (int i = 0; i < NumTris; i++) {
            int vertex = Indices[i];
            const int* st = (const int*)&UV[vertex];
            const tARGB* colour = &Color[vertex];
            t4Vector screen = Mat4MulVec(toScreen, t4Vector(P[vertex], 1.0f));
            Vec4DivInPlace(screen, screen.w);
            packet[0] = GS_ST(st[0], st[1]);
            packet[1] = GS_RGBAQ((int)(colour->R * 0.5f), (int)(colour->G * 0.5f), (int)(colour->B * 0.5f),
                                 (int)(colour->A * 0.5f), floatBits(1.0f));
            packet[2] = GS_XYZ((int)screen.x, (int)screen.y, (int)screen.z);
            packet += 3;
        }
        if (NumTris & 1) {
            *packet++ = 0;
        }
    } else {
        unsigned int direct = VIF_DIRECT(NumTris * 3 + 3);
        packet[0] = DMA_TAG(kDMATag_CNT, NumTris * 3 + 4);
        packet[1] = 0;
        packet[2] = 0;
        packet[3] = VIF_PAIR(0, direct);
        packet[4] = GIF_TAG(1, 0, 0, 0, kGIF_PACKED, 1);
        packet[5] = kGIF_AD;
        packet[6] = 0x4B;           // the same without a texture
        packet[7] = kGS_PRIM;
        packet[8] = GIF_TAG(NumTris, 1, 0, 0, kGIF_REGLIST, 6);
        packet[9] = 0x515151;       // RGBAQ XYZ2, three times
        packet += 10;
        for (int i = 0; i < NumTris * 3; i++) {
            int vertex = Indices[i];
            const tARGB* colour = &Color[vertex];
            t4Vector screen = Mat4MulVec(toScreen, t4Vector(P[vertex], 1.0f));
            Vec4DivInPlace(screen, screen.w);
            packet[0] =
                GS_RGBAQ((int)colour->R, (int)colour->G, (int)colour->B, (int)(colour->A * 0.5f), floatBits(1.0f));
            packet[1] = GS_XYZ((int)screen.x, (int)screen.y, (int)screen.z);
            packet += 2;
        }
    }
    ulong* end = PHYSICAL(packet);
    mVifCursor = end;
    AddDMAToWorld(start, end, false);
    mVifCursor += 2;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", beginTriStripPacket__15cPS2GraphicsMani);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Opens a packet for a strip of @p n vertices and returns where the caller writes them, as tBxVertex has them.
 * endTriStripPacket sends it.
 */
ulong* cPS2GraphicsMan::beginTriStripPacket(int n)
{
    unsigned int program = (triStripFirstFlag ? (unsigned int)D_12B0 : (unsigned int)D_12B8) >> 3;
    int prim;
    int64_t registers;
    triStripFirstFlag = 0;
    SetVifCodeState(kVifCode_Models);
    SetDmaDataPtr(0);
    updateNetMat();
    if (m_pCurrentDrawState->m_textureState.m_texid[0] >= 0) {
        prim = 0x5C;
        registers = 0x412;      // ST RGBAQ XYZF2
    } else {
        prim = 0x4C;
        registers = 0x41F;      // nothing, RGBAQ XYZF2
    }
    ulong* start = mVifCursor;
    mStripPacketStart = start;
    mStripCursor = SPRMan->claimBuffer(start, -1, 0);
    mStripCursor[0] = DMA_TAG(kDMATag_CNT, n * 3 + 4);
    mStripCursor[1] = 0;
    mStripCursor[2] = 0;
    mStripCursor[3] = VIF_PAIR(0, VIF_UNPACK_QUADS(n * 3 + 2, VIF_DOUBLE_BUFFER));
    mStripCursor[4] = GIF_TAG(n, 1, 1, prim, kGIF_PACKED, 3);
    mStripCursor[5] = registers;
    mStripCursor[6] = (int64_t)n * 3;
    mStripCursor[7] = 0;
    ulong* verts = mStripCursor + 8;
    mStripCursor = verts + n * 6;
    mStripCursor[0] = 0;
    mStripCursor[1] = VIF_PAIR(0, VIF_START(program));
    mStripCursor += 2;
    return verts;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", endTriStripPacket__15cPS2GraphicsMan);
#ifdef SKIP_ASM
void cPS2GraphicsMan::endTriStripPacket()
{
    ulong* end = SPRMan->flushBufferTo(mStripCursor, 4);
    mVifCursor = end;
    AddDMAToWorld(mStripPacketStart, end, false);
    mVifCursor += 2;
    SetVifCodeState(kVifCode_None);
    SetDmaDataPtr(0);
    mStripPacketStart = 0;
    mStripCursor = 0;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", CreateGridMesh__15cPS2GraphicsManiii);
#ifdef SKIP_ASM
// @p flags with bit 30: 0 instead of a mesh for which there was no memory.
cGridMesh* cPS2GraphicsMan::CreateGridMesh(int width, int height, int flags)
{
    cGridMesh* gridMesh = new ("cPS2GridMesh", flags, 0) cPS2GridMesh(width, height, this, flags);
    if (flags & 0x40000000) {
        if (gridMesh == 0) {
            return 0;
        }
        if (!gridMesh->IsOk()) {
            delete gridMesh;
            return 0;
        }
    }
    return gridMesh;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", DrawCharModel__15cPS2GraphicsManPC15tMdfModelHeaderPCcfii);
#ifdef SKIP_ASM
// The draw state's accessors again, setting the words through a reference: with the class's own gcc reads the toggle in
// setHighlight before the fields are stored, and retail does not.
static inline void setBits(unsigned int& bits, int shift, int mask, int value)
{
    int field = mask << shift;
    bits = ((int)bits & ~field) | ((value << shift) & field);
}

static inline void setBlendMode(cPS2GraphicsMan* gfx, eGMBlendMode mode, unsigned int context)
{
    setBits(gfx->m_pCurrentDrawState->m_bitGroups[1], context * 5 + 2, 0x1F, mode);
}

static inline void setFixAlpha(cPS2GraphicsMan* gfx, int alpha)
{
    setBits(gfx->m_pCurrentDrawState->m_bitGroups[0], 20, 0xFF, alpha);
}

static inline void setPixelTest(cPS2GraphicsMan* gfx, eGMDepthTestMode depth, eGMAlphaTestMode alpha, int alphaRef)
{
    setBits(gfx->m_pCurrentDrawState->m_bitGroups[1], 23, 3, depth);
    setBits(gfx->m_pCurrentDrawState->m_bitGroups[1], 20, 3, alpha);
    setBits(gfx->m_pCurrentDrawState->m_bitGroups[1], 12, 0xFF, alphaRef);
}

// The highlight on a character: added where the texture's alpha lets it, or not drawn at all.
static inline void setHighlight(cPS2GraphicsMan* gfx)
{
    if (cRenderToggles::m_DisableCharacterSpecular == 0) {
        setBlendMode(gfx, GM_SRCxDST_ALPHA__DSTxONE, 1);
    } else {
        setBlendMode(gfx, GM_SRCxZERO__DSTxONE, 1);
    }
}

// A morph target's data and, for the program, its weight; the vertices' format is a hundredth of theirs.
#define VIF_MORPH_WEIGHT VIF_CODE(kVIF_UNPACK | kVIF_UNPACK_V2_32, 1, 0x80B4)

static inline ulong morphWeight(const float& weight, const float& scale)
{
    return (int64_t)*(const int*)&weight | ((ulong)*(const int*)&scale << 32);
}

/**
 * Draws a skinned character: a packet for each of the model's meshes, which calls the vertices' own packets.
 *
 * A mesh with morph targets (a face) sends its batches two at a time, each with what every target in use adds; the
 * weights are ResolveCharModel's morphWeights.
 *
 * @param additive  nonzero: the character is a glow over what is there (cheats, boosts)
 */
void cPS2GraphicsMan::DrawCharModel(const tMdfModelHeader* mdfheader, const char* data, float, int additive, int)
{
    if (cRenderToggles::m_DisablePlayerStrips != 0) {
        return;
    }
    PushDrawState();
    InitCharMatrices(1.0f);
    updateNetMat();
    int i;
    int firstBatch = 0;
    const tMdfMesh* mesh = (const tMdfMesh*)(data + mdfheader->mOffsetMeshes);
    t4Matrix* bones = (t4Matrix*)mpScratchpad;
    SetTexture(mCharSpecTexID[mesh->mEnvironment], 1);
    SetTextureClamp(GM_CLAMP_CLAMPU_CLAMPV, 1);
    int sortKey = 1024 < CalcSortZ(bones->row[3]) + 16 ? 1024 : CalcSortZ(bones->row[3]) + 16;
    if (additive) {
        setFixAlpha(this, 0);
        setBlendMode(this, GM_SRCxSRC_ALPHA__DSTxONE, 0);
        setHighlight(this);
        SetAlphaSort(GM_SORT_TRANSLUCENT, sortKey);
        setPixelTest(this, GM_DEPTH_GREATER_EQUAL, GM_ATEST_NONE, 20);
    }

    for (i = 0; i < mdfheader->mNumMeshes; i++) {
        setTextureFunction(mesh->mTexture, 3);
        SetTexture(mesh->mTexture, 0);
        if (!additive) {
            if (mesh->mFlags & tMdfMesh::kTransparent) {
                setBlendMode(this, GM_SRCxSRC_ALPHA__DSTxONE_MINUS_SRC_ALPHA, 0);
                setFixAlpha(this, (unsigned char)mesh->mGloss);
                setBlendMode(this, GM_SRCxFIX__DSTxONE, 1);
                SetAlphaSort(GM_SORT_TRANSLUCENT, sortKey);
                setPixelTest(this, GM_DEPTH_GREATER_EQUAL, GM_ATEST_GREATER, 92);
            } else {
                setBlendMode(this, GM_SRCxONE__DSTxZERO, 0);
                setFixAlpha(this, 0);
                setHighlight(this);
                SetAlphaSort(GM_SORT_OPAQUE, 0);
                setPixelTest(this, GM_DEPTH_GREATER_EQUAL, GM_ATEST_NONE, 20);
            }
        }

        if (mesh->mFlags & tMdfMesh::kSkinned) {
            ulong* start = mVifCursor;
            ulong* packet = UNCACHED(start);
            const tMpfMatrixBlock* matrices = &mdfheader->mMatrixBlocks[firstBatch];
            const tMpfBatch* end = mesh->mBatches + mesh->mNumBatches;
            for (const tMpfBatch* batch = mesh->mBatches; batch != end; matrices++, batch++) {
                SetBlendMatrices(matrices, bones, packet);
                packet[0] = DMA_CALL(batch->mPackets->mPacket);
                packet[1] = 0;
                packet += 2;
            }
            ulong* next = PHYSICAL(packet);
            mVifCursor = next;
            AddDMAToWorld(start, next, false);
            mVifCursor += 2;
        } else if (mesh->mFlags & tMdfMesh::kMorphed) {
            ulong* start = mVifCursor;
            unsigned int program = (unsigned int)D_398 >> 3;
            ulong* packet = UNCACHED(start);
            int numTargets = mdfheader->mNumMorphTargets;
            const float* weights = mdfheader->mMorphWeights;
            int morphs = 0;
            for (int j = 0; j < numTargets; j++) {
                if (weights[j] > 0.01f) {
                    morphs = 1;
                    break;
                }
            }
            if (morphs) {
                float scale = 12800.0f;
                const tMpfMatrixBlock* matrices = &mdfheader->mMatrixBlocks[firstBatch];
                const tMpfBatch* end = mesh->mBatches + mesh->mNumBatches;
                for (const tMpfBatch* batch = mesh->mBatches; batch != end; matrices++, batch++) {
                    SetBlendMatrices(matrices, bones, packet);
                    int numPackets = batch->mNumPackets;
                    const tMpfPacket* piece = batch->mPackets;
                    int even = (numPackets & 1) == 0;
                    for (int k = 0; k < numPackets; k += 2, piece++) {
                        const unsigned short* morph1 = piece->mMorphs;
                        packet[0] = DMA_CALL(piece->mPacket);
                        packet[1] = 0;
                        packet[2] = DMA_CALL(morph1) | 1;
                        packet[3] = 0;
                        packet[4] = VIF_PAIR(0, VIF_MORPH_WEIGHT);
                        if (weights[0] < 0.0f) {
                            packet[5] = (ulong)*(int*)&scale << 32;
                        } else {
                            packet[5] = morphWeight(weights[0], scale);
                        }
                        packet += 6;
                        if (even || k < numPackets - 1) {
                            piece++;
                        }
                        const unsigned short* morph2 = piece->mMorphs;
                        packet[0] = DMA_CALL(piece->mPacket);
                        packet[1] = 0;
                        packet[2] = DMA_CALL(morph2) | 1;
                        packet[3] = 0;
                        packet[4] = VIF_PAIR(VIF_CODE(kVIF_FLUSH, 0, 0), VIF_MORPH_WEIGHT);
                        if (weights[0] < 0.0f) {
                            packet[5] = (ulong)*(int*)&scale << 32;
                        } else {
                            packet[5] = morphWeight(weights[0], scale);
                        }
                        packet += 6;
                        for (int j = 1; j < numTargets; j++) {
                            morph1 += (*morph1 + 1) * 8;
                            morph2 += (*morph2 + 1) * 8;
                            if (weights[j] > 0.01f) {
                                packet[0] = DMA_CALL(morph1) | 1;
                                packet[1] = 0;
                                packet[2] = VIF_PAIR(0, VIF_MORPH_WEIGHT);
                                packet[3] = morphWeight(weights[j], scale);
                                packet[4] = DMA_CALL(morph2) | 1;
                                packet[5] = 0;
                                packet[6] = VIF_PAIR(0, VIF_MORPH_WEIGHT);
                                packet[7] = morphWeight(weights[j], scale);
                                packet += 8;
                            }
                        }
                        packet[0] = DMA_TAG(kDMATag_CNT, 1);
                        packet[1] = 0;
                        packet[2] = VIF_PAIR(VIF_CODE(kVIF_FLUSH, 0, 0), VIF_START(program));
                        packet[3] = VIF_PAIR(VIF_CODE(kVIF_FLUSH, 0, 0), VIF_START(program));
                        packet += 4;
                    }
                }
            } else {
                const tMpfMatrixBlock* matrices = &mdfheader->mMatrixBlocks[firstBatch];
                const tMpfBatch* end = mesh->mBatches + mesh->mNumBatches;
                for (const tMpfBatch* batch = mesh->mBatches; batch != end; matrices++, batch++) {
                    SetBlendMatrices(matrices, bones, packet);
                    const tMpfPacket* piece = batch->mPackets;
                    const tMpfPacket* lastPiece = piece + batch->mNumPackets;
                    packet[0] = DMA_CALL(piece->mPacket);
                    packet[1] = 0;
                    packet += 2;
                    for (piece++; piece != lastPiece; piece++) {
                        packet[0] = DMA_CALL(piece->mPacket) | 1;
                        packet[1] = 0;
                        packet[2] = VIF_PAIR(0, VIF_CODE(kVIF_FLUSH, 0, 0));
                        packet[3] = VIF_PAIR(0, VIF_START(program));
                        packet += 4;
                    }
                    packet[0] = DMA_TAG(kDMATag_CNT, 1);
                    packet[1] = 0;
                    packet[2] = VIF_PAIR(0, VIF_CODE(kVIF_FLUSH, 0, 0));
                    packet[3] = VIF_PAIR(0, VIF_START(program));
                    packet += 4;
                }
            }
            ulong* next = PHYSICAL(packet);
            mVifCursor = next;
            AddDMAToWorld(start, next, false);
            mVifCursor += 2;
        }
        firstBatch += mesh->mNumBatches;
        mesh++;
    }
    PopDrawState();
    SetVifCodeState(kVifCode_None);
    SetDmaDataPtr(0);
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", DrawCharShadowModel__15cPS2GraphicsManPC15tMdfModelHeaderPCcRC5tARGB);
#ifdef SKIP_ASM
// The registers for a shadow's vertices: one colour.
static inline void writeShadowColour(ulong*& packet, const tARGB& col)
{
    float q = 1.0f;
    packet[1] = 0;
    packet[2] = 0;
    packet[3] = VIF_PAIR(VIF_CODE(kVIF_FLUSH, 0, 0), VIF_DIRECT(2));
    packet[4] = GIF_TAG(1, 1, 0, 0, kGIF_PACKED, 1);
    packet[5] = kGIF_AD;
    packet[6] = GS_RGBAQ((int)(col.R * 128.0f), (int)(col.G * 128.0f), (int)(col.B * 128.0f), (int)(col.A * 128.0f),
                         *(unsigned int*)&q);
    packet[7] = kGS_RGBAQ;
    packet += 8;
}

// Draws a character in one colour, as seen from the light, into the shadow's texture (SetShadowCharMatrices).
void cPS2GraphicsMan::DrawCharShadowModel(const tMdfModelHeader* model, const char* data, const tARGB& shdwcol)
{
    ulong* start = mVifCursor;
    ulong* packet = UNCACHED(start);
    SetTextureClamp(GM_CLAMP_CLAMPU_CLAMPV, 1);
    SetBlendMode(GM_SRCxONE__DSTxZERO, 0);
    int firstBatch = 0;
    SetBlendMode(GM_SRCxFIX__DSTxONE_MINUS_FIX, 1);
    SetFixAlpha(100, 1);
    SetPixelTest(GM_DEPTH_ALWAYS, GM_ATEST_GREATER, 20);
    SetTexture(sTextureState::kNoTexture, 0);
    SetTexture(sTextureState::kNoTexture, 1);
    const tMdfMesh* mesh = (const tMdfMesh*)(data + model->mOffsetMeshes);
    for (int i = 0; i < model->mNumMeshes; i++, mesh++) {
        if (mesh->mFlags & tMdfMesh::kSkinned) {
            packet[0] = DMA_TAG(kDMATag_CNT, 3);
            writeShadowColour(packet, shdwcol);
            const tMpfMatrixBlock* matrices = &model->mMatrixBlocks[firstBatch];
            for (int j = 0; j < mesh->mNumBatches; j++, matrices++) {
                SetBlendMatrices(matrices, (t4Matrix*)mpScratchpad, packet);
                packet[0] = DMA_CALL(mesh->mBatches[j].mPackets->mPacket);
                packet[1] = 0;
                packet += 2;
            }
        }
        firstBatch += mesh->mNumBatches;
    }
    ulong* end = PHYSICAL(packet);
    mVifCursor = end;
    AddDMAToWorld(start, end, true);
    mVifCursor += 2;
    SetVifCodeState(kVifCode_None);
    SetDmaDataPtr(0);
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", SetShadowCharMatrices__15cPS2GraphicsManRC8t4MatrixRC8t4VectorT2);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// The projection for the DrawCharShadowModel calls that follow.
void cPS2GraphicsMan::SetShadowCharMatrices(const t4Matrix& mat, const t4Vector& sscale, const t4Vector& strans)
{
    ulong* start = mVifCursor;
    ulong* packet = UNCACHED(start);
    packet[0] = DMA_TAG(kDMATag_RET, 7);
    packet[2] = VIF_PAIR(0, VIF_CODE(kVIF_FLUSHE, 0, 0));
    packet[3] = VIF_PAIR(0, VIF_UNPACK_QUADS(6, 0));
    packet[1] = 0;
    Mat4CopyVolatile((t4Matrix*)(packet + 4), &mat);
    ((t4Vector*)packet)[6] = sscale;
    ((t4Vector*)packet)[7] = strans;
    packet += 16;
    mVifCursor = PHYSICAL(packet);
    SetVifCodeState(kVifCode_CharacterShadows);
    SetDmaDataPtr((unsigned int)start);
}
#endif

INCLUDE_ASM("render/ps2graphicsman", func_0037BB10);

//100%
INCLUDE_ASM("render/ps2graphicsman", calcBufferBlocks__15cPS2GraphicsManiiiii);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// The pages of a buffer @p width64 pages wide: a page is 64 x 32 pixels, or 64 x 64 in the 16 bit formats.
static inline int countPages(int format, int width64, int height)
{
    switch (format) {
    case kGS_PSMCT32:
    case kGS_PSMCT24:
    case kGS_PSMZ32:
    case kGS_PSMZ24:
        return width64 * ((height + 31) >> 5);
    case kGS_PSMCT16:
    case kGS_PSMCT16S:
    case kGS_PSMZ16:
    case kGS_PSMZ16S:
        return width64 * ((height + 63) >> 6);
    }
    return 0;
}

static inline int countDepthPages(int format, int width64, int height)
{
    switch (format) {
    case kGS_PSMZ32:
    case kGS_PSMZ24:
        return width64 * ((height + 31) >> 5);
    case kGS_PSMZ16:
    case kGS_PSMZ16S:
        return width64 * ((height + 63) >> 6);
    }
    return 0;
}

// The GS memory for two colour buffers and a z buffer, in blocks of 256 bytes.
int cPS2GraphicsMan::calcBufferBlocks(int w, int height, int fbPsm, int texPsm, int zPsm)
{
    int width64 = (w + 63) >> 6;
    int frame = countPages(fbPsm, width64, height);
    int display = countPages(texPsm, width64, height);
    int depth = countDepthPages(zPsm, width64, height);
    return (frame + display + depth) << 5;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", isZFormatCompatible__15cPS2GraphicsManii);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// The GS can use a frame and a z buffer together only if their pages are laid out alike.
bool cPS2GraphicsMan::isZFormatCompatible(int psmA, int psmB)
{
    switch (psmA) {
    case kGS_PSMCT32:
    case kGS_PSMCT24:
    case kGS_PSMCT16S:
    case kGS_PSMZ32:
    case kGS_PSMZ24:
    case kGS_PSMZ16S:
        if (psmB == kGS_PSMZ32 || psmB == kGS_PSMZ24 || psmB == kGS_PSMZ16S) {
            return true;
        }
        break;
    case kGS_PSMCT16:
    case kGS_PSMZ16:
        if (psmB == kGS_PSMZ16) {
            return true;
        }
        break;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", applyDisplayMode__15cPS2GraphicsManUiUiUiUiUiUiUisssi);
#ifdef SKIP_ASM
/**
 * Sets a display mode: lays the GS's memory out anew (the draw, display and z buffer, the rest for textures) and resets
 * the GS.
 *
 * Where the draw and the display buffer are 24 bits deep the fourth byte of their pixels is free, and the texture
 * manager's second heap goes there (an 8 bit texture fits it); so does that of the z buffer.
 *
 * @return false: the GS can not use these formats together
 */
bool cPS2GraphicsMan::applyDisplayMode(unsigned int displayWidth, unsigned int displayHeight, unsigned int w,
                                       unsigned int bufferHeight, unsigned int psm, unsigned int psm2,
                                       unsigned int zpsm, short resetMode, short interlaceMode, short fieldMode,
                                       int flag)
{
    if (!isZFormatCompatible(psm2, zpsm))
        return false;

    mDisplayHeight = displayHeight;
    mFBWidth = w;
    mFBHeight = bufferHeight;
    mCurrentFBFormat = psm2;
    mDisplayFormat = psm;
    mCurrentZBFormat = zpsm;
    mInterlace = interlaceMode;
    mFieldMode = fieldMode;
    mCurrentFrameCount = 0;
    mDisplayWidth = displayWidth;
    mOutputMode = 2;
    mDTV = flag;
    mMagV = 0;

    switch (displayWidth) {
    case 256:
        mMagH = 9;
        break;
    case 320:
        mMagH = 7;
        break;
    case 384:
        mMagH = 6;
        break;
    case 512:
        mMagH = 4;
        break;
    case 640:
        mMagH = 3;
        break;
    }

    mFrameBufferWidth = (mFBWidth + 63) >> 6;
    mDisplayBufferWidth = (mDisplayWidth + 63) >> 6;

    switch (mDisplayFormat) {
    case kGS_PSMCT32:
    case kGS_PSMCT24:
    case kGS_PSMZ32:
    case kGS_PSMZ24:
        mDither = 0;
        mDisplayPages = mDisplayBufferWidth * ((mDisplayHeight + 31) >> 5);
        break;
    case kGS_PSMCT16:
    case kGS_PSMCT16S:
    case kGS_PSMZ16:
    case kGS_PSMZ16S:
        mDither = 1;
        mDisplayPages = mDisplayBufferWidth * ((mDisplayHeight + 63) >> 6);
        break;
    }

    switch (mCurrentFBFormat) {
    case kGS_PSMCT32:
    case kGS_PSMCT24:
    case kGS_PSMZ32:
    case kGS_PSMZ24:
        mDrawPages = mFrameBufferWidth * ((mFBHeight + 31) >> 5);
        break;
    case kGS_PSMCT16:
    case kGS_PSMCT16S:
    case kGS_PSMZ16:
    case kGS_PSMZ16S:
        mDrawPages = mFrameBufferWidth * ((mFBHeight + 63) >> 6);
        break;
    }

    switch (mCurrentZBFormat) {
    case kGS_PSMZ32:
    case kGS_PSMZ24:
        mZBufferPages = mFrameBufferWidth * ((mFBHeight + 31) >> 5);
        break;
    case kGS_PSMZ16:
    case kGS_PSMZ16S:
        mZBufferPages = mFrameBufferWidth * ((mFBHeight + 63) >> 6);
        break;
    }

    cTextureMan* textures = mTexMan;
    textures->freeAllHeapBlocks();
    mDrawBufferPage = textures->allocLockedPages(mDrawPages << 13);
    mDisplayBufferPage = textures->allocLockedPages(mDisplayPages << 13);
    mCurrentZBufferPage = textures->allocLockedPages(mZBufferPages << 13);

    if (mDisplayFormat == kGS_PSMCT24 && mCurrentFBFormat == kGS_PSMCT24)
        mTexMan->initTempHeap(mDrawBufferPage << 11, mDisplayWidth * mDisplayHeight + mFBWidth * mFBHeight * 2);
    else if (mDisplayFormat == kGS_PSMCT24)
        mTexMan->initTempHeap(mDisplayBufferPage << 11, mDisplayWidth * mDisplayHeight + mFBWidth * mFBHeight);
    else
        mTexMan->initTempHeap(mCurrentZBufferPage << 11, mFBWidth * mFBHeight);

    FlushCache(0);
    GS_CSR = kCSR_VSINT;
    while (!(GS_CSR & kCSR_VSINT)) {
    }
    GS_CSR;

    sceGsResetGraph(resetMode, mInterlace, flag ? 80 : mOutputMode, mFieldMode);
    TIMER_setHblankRate(flag ? 3 : 1);
    flipDisplayBuffers(0, 1);
    return true;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", setDitherMatrix__15cPS2GraphicsManPi);
#ifdef SKIP_ASM
// The GS's DIMX register: what is added to each pixel of a 4 x 4 square when a 16 bit buffer is drawn to.
struct tDitherMatrix {
    ulong DM00 : 3;
    ulong pad00 : 1;
    ulong DM01 : 3;
    ulong pad01 : 1;
    ulong DM02 : 3;
    ulong pad02 : 1;
    ulong DM03 : 3;
    ulong pad03 : 1;
    ulong DM10 : 3;
    ulong pad10 : 1;
    ulong DM11 : 3;
    ulong pad11 : 1;
    ulong DM12 : 3;
    ulong pad12 : 1;
    ulong DM13 : 3;
    ulong pad13 : 1;
    ulong DM20 : 3;
    ulong pad20 : 1;
    ulong DM21 : 3;
    ulong pad21 : 1;
    ulong DM22 : 3;
    ulong pad22 : 1;
    ulong DM23 : 3;
    ulong pad23 : 1;
    ulong DM30 : 3;
    ulong pad30 : 1;
    ulong DM31 : 3;
    ulong pad31 : 1;
    ulong DM32 : 3;
    ulong pad32 : 1;
    ulong DM33 : 3;
    ulong pad33 : 1;
};

void cPS2GraphicsMan::setDitherMatrix(int* src)
{
    tDitherMatrix& matrix = *(tDitherMatrix*)&mDitherMatrix;
    matrix.DM00 = src[0];
    matrix.DM01 = src[1];
    matrix.DM02 = src[2];
    matrix.DM03 = src[3];
    matrix.DM10 = src[4];
    matrix.DM11 = src[5];
    matrix.DM12 = src[6];
    matrix.DM13 = src[7];
    matrix.DM20 = src[8];
    matrix.DM21 = src[9];
    matrix.DM22 = src[10];
    matrix.DM23 = src[11];
    matrix.DM30 = src[12];
    matrix.DM31 = src[13];
    matrix.DM32 = src[14];
    matrix.DM33 = src[15];
    matrix.pad00 = 0;
    matrix.pad01 = 0;
    matrix.pad02 = 0;
    matrix.pad03 = 0;
    matrix.pad10 = 0;
    matrix.pad11 = 0;
    matrix.pad12 = 0;
    matrix.pad13 = 0;
    matrix.pad20 = 0;
    matrix.pad21 = 0;
    matrix.pad22 = 0;
    matrix.pad23 = 0;
    matrix.pad30 = 0;
    matrix.pad31 = 0;
    matrix.pad32 = 0;
    matrix.pad33 = 0;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", setBrightnessColour__15cPS2GraphicsManP4tRGB);
#ifdef SKIP_ASM
static inline float clampUnit(float x, float high)
{
    return x >= 0.0f ? MinOf(x, high) : 0.0f;
}

// Red, green and blue from 0 to 1, no more.
void cPS2GraphicsMan::setBrightnessColour(tRGB* colour)
{
    float one = 1.0f;
    mBrightnessColour[0] = fptoui(clampUnit(colour->R, one) * 128.0f);
    mBrightnessColour[1] = fptoui(clampUnit(colour->G, one) * 128.0f);
    mBrightnessColour[2] = fptoui(clampUnit(colour->B, one) * 128.0f);
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", cPS2GraphicsMan_getBrightnessColour);
#ifdef SKIP_ASM
// (tRGB has no copy constructor of its own, and then gcc returns it otherwise.)
struct tBrightness {
    float x, y, z;
    tBrightness() {}
    tBrightness(const tBrightness& o) { x = o.x; y = o.y; z = o.z; }
};

extern "C" tBrightness cPS2GraphicsMan_getBrightnessColour(cPS2GraphicsMan* self)
{
    tBrightness colour;
    colour.x = (float)self->mBrightnessColour[0] * (1.0f / 128.0f);
    colour.y = (float)self->mBrightnessColour[1] * (1.0f / 128.0f);
    colour.z = (float)self->mBrightnessColour[2] * (1.0f / 128.0f);
    return colour;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", setScreenFade__15cPS2GraphicsManf);
#ifdef SKIP_ASM
// 0: as it is, 1: black.
void cPS2GraphicsMan::setScreenFade(float alpha)
{
    mScreenAlpha = fptoui((1.0f - clampUnit(alpha, 1.0f)) * 128.0f);
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", getScreenFade__15cPS2GraphicsMan);
#ifdef SKIP_ASM
float cPS2GraphicsMan::getScreenFade()
{
    unsigned int alpha = mScreenAlpha;
    return 1.0f - (float)alpha * (1.0f / 128.0f);
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", InitTextures__15cPS2GraphicsMani);
#ifdef SKIP_ASM
void cPS2GraphicsMan::InitTextures(int memtype)
{
    MEM_fill(mTextureAdded, 0, sizeof(mTextureAdded));
    mTexMan->SetTextureMemType(memtype);
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", PlatformUploadTextures__15cPS2GraphicsMan);
#ifdef SKIP_ASM
void cPS2GraphicsMan::PlatformUploadTextures()
{
    MEM_copy(mTextureUploaded, mTextureAdded, sizeof(mTextureUploaded));
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", PlatformPurgeTextures__15cPS2GraphicsMan);
#ifdef SKIP_ASM
void cPS2GraphicsMan::PlatformPurgeTextures()
{
    int i;
    for (i = 0; i < 2000; i++) {
        if (mTextureUploaded[i] != 0) {
            RemoveTexture(i);
        }
    }
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", SetTextureMemType__15cPS2GraphicsMani);
#ifdef SKIP_ASM
void cPS2GraphicsMan::SetTextureMemType(int memType)
{
    mTexMan->SetTextureMemType(memType);
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", AddTexture__15cPS2GraphicsManPC5SHAPEPCciii);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" double dpmul(double, double);

static inline int clampLod(int value, int low, int high)
{
    return value < low ? low : (value > high ? high : value);
}

/**
 * Adds a texture out of a shape file. An image with a palette has it in the next shape. One with mipmaps may say how
 * far away they set in (centerx: the size, in 16384ths, at which it is seen as it is).
 */
int cPS2GraphicsMan::AddTexture(const SHAPE* pShp, const char* textureName, int lockType, int copyMem, int bindId)
{
    const SHAPEIMAGE* shape = (const SHAPEIMAGE*)pShp;
    int texelFormat = 0;
    int clutFormat = 0;
    void* clut = 0;
    void* pixels;
    unsigned int type = *(unsigned char*)shape;
    switch (type) {
    case kSHAPE_PAL4: {
        const SHAPEIMAGE* palette = shape->next ? (const SHAPEIMAGE*)((char*)shape + shape->next) : 0;
        texelFormat = GM_TEXEL_INDEX4;
        if (shape->flags & 0x2000) texelFormat = GM_TEXEL_INDEX4S;
        clutFormat = 1;
        if (palette->flags & 0x1000)
            clut = (char*)palette + palette->dataoffset;
        else
            clut = (char*)&palette->dataoffset;
        break;
    }
    case kSHAPE_PAL8: {
        const SHAPEIMAGE* palette = shape->next ? (const SHAPEIMAGE*)((char*)shape + shape->next) : 0;
        texelFormat = GM_TEXEL_INDEX8;
        if (shape->flags & 0x2000) texelFormat = GM_TEXEL_INDEX8S;
        clutFormat = 1;
        if (palette->flags & 0x1000)
            clut = (char*)palette + palette->dataoffset;
        else
            clut = (char*)&palette->dataoffset;
        break;
    }
    case kSHAPE_RGB15:
        texelFormat = GM_TEXEL_ARGB1555;
        break;
    case kSHAPE_RGB32:
        texelFormat = GM_TEXEL_ARGB8888;
        break;
    default:
        break;
    }
    unsigned int flags = shape->flags;
    pixels = (char*)&shape->dataoffset;
    if (flags & 0x1000)
        pixels = (char*)shape + shape->dataoffset;
    int textureId = AddTexture1((const char*)pixels, textureName, shape->width, shape->height, flags >> 28, texelFormat,
                                clutFormat, (const char*)clut, lockType, copyMem, bindId);
    if ((shape->flags & 0xF0000000) != 0 && shape->centerx != 0) {
        // K = -16 log2(240 / size)
        double lod = fptodp(240.0f / ((float)shape->centerx * (1.0f / 16384.0f)));
        lod = log(lod);
        lod = dpmul(lod, 1.4426950408889634);
        lod = dpsub(0.0, lod);
        lod = dpmul(lod, 16.0);
        int k = dptoli(lod);
        k = clampLod(k, -0x7FF, -135);
        setTextureFilter(textureId, 5, 1, 0, k);
    }
    return textureId;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", AddTexture1__15cPS2GraphicsManPCcT1UiUiUiiiT1iii);
#ifdef SKIP_ASM
int cPS2GraphicsMan::AddTexture1(const char* pixels, const char* name, unsigned int width, unsigned int height,
                                 unsigned int mipmapCount, int texelFormat, int clutFormat, const char* clutData,
                                 int lockType, int copyMem, int bindId)
{
    int i = mTexMan->AddTexture((void*)pixels, (void*)name, width, height, mipmapCount, texelFormat, clutFormat,
                                (void*)clutData, lockType, copyMem, bindId);
    mTextureAdded[i] = 1;
    return i;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", RemoveTexture__15cPS2GraphicsMani);
#ifdef SKIP_ASM
void cPS2GraphicsMan::RemoveTexture(int idx)
{
    mTexMan->RemoveTexture(idx);
    mTextureUploaded[idx] = 0;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", IsValidTexture__15cPS2GraphicsMani);
#ifdef SKIP_ASM
// No texture (-1) is valid.
bool cPS2GraphicsMan::IsValidTexture(int idx)
{
    cTextureMan* textures = mTexMan;
    int valid;
    if (idx >= 0) {
        if (idx < 2000) {
            valid = textures->m_pTexInfo[idx].pTexInfo != 0;
        } else {
            valid = 0;
        }
    } else {
        valid = 1;
    }
    return valid;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", setTextureFunction__15cPS2GraphicsManii);
#ifdef SKIP_ASM
void cPS2GraphicsMan::setTextureFunction(int idx, int tfx)
{
    mTexMan->setTextureFunction(idx, tfx);
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", CreateScreenGrabTexture__15cPS2GraphicsManR17tScreenGrabHandleUiUi);
#ifdef SKIP_ASM
void cPS2GraphicsMan::CreateScreenGrabTexture(tScreenGrabHandle& out, unsigned int width, unsigned int height)
{
    out.mTextureId = AddLockedFrameTexture(width, height, 0);
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", RemoveScreenGrabTexture__15cPS2GraphicsManR17tScreenGrabHandle);
#ifdef SKIP_ASM
void cPS2GraphicsMan::RemoveScreenGrabTexture(tScreenGrabHandle& item)
{
    if (item.mTextureId != tScreenGrabHandle::kNoScreenGrab) {
        mTexMan->unlockTexture(item.mTextureId);
        RemoveTexture(item.mTextureId);
        item.mTextureId = tScreenGrabHandle::kNoScreenGrab;
    }
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", TakeScreenGrab__15cPS2GraphicsManRC17tScreenGrabHandle);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// Draws what the display shows into a texture, shrunk to fit.
void cPS2GraphicsMan::TakeScreenGrab(const tScreenGrabHandle& screenGrabHandle)
{
    PushDrawState();
    tTexInfo* texture = mTexMan->m_pTexInfo[screenGrabHandle.mTextureId].pTexInfo;
    SetVifCodeState(kVifCode_None);
    SetDmaDataPtr(0);
    ulong* start = mVifCursor;
    int texturePage = texture->mTexAddr / 32;
    int displayBlock = mDisplayBufferAddress << 5;
    int displayWidth64 = mDisplayBufferWidth;
    unsigned int depthPage = mCurrentZBufferPage;
    ulong* packet = SPRMan->claimBuffer(start, -1, 0);
    *(quadword*)packet = DMA_TAG(kDMATag_CNT, 19);
    packet[2] = 0;
    packet[3] = VIF_PAIR(0, VIF_DIRECT(18));
    packet += 4;
    packet[0] = GIF_TAG(17, 1, 0, 0, kGIF_PACKED, 1);
    packet[1] = kGIF_AD;
    packet[2] = GS_FRAME(texturePage, 256 / 64, kGS_PSMCT32, 0);
    packet[3] = kGS_FRAME_1;
    packet[4] = (ulong)(depthPage | 0x1000000) | ((ulong)1 << 32);
    packet[5] = kGS_ZBUF_1;
    packet[6] = 0x00FF000000FF0000UL;       // 256 x 256
    packet[7] = kGS_SCISSOR_1;
    packet[8] = GS_TEST_DEPTH(kGS_ZTST_ALWAYS);
    packet[9] = kGS_TEST_1;
    packet[10] = 0;
    packet[11] = kGS_XYOFFSET_1;
    packet[12] = 0x2A;                      // the source, whatever its alpha
    packet[13] = kGS_ALPHA_1;
    packet[14] = 0x0000008000000080UL;
    packet[15] = kGS_TEXA;
    packet[16] = 0;
    packet[17] = kGS_TEX1_1;
    packet[18] = (int64_t)displayBlock | (int64_t)displayWidth64 << 14 | 0x2A8000000L;  // 1024 x 1024, decal
    packet[19] = kGS_TEX0_1;
    packet[20] = 0x116;                     // a sprite, textured by UV
    packet[21] = kGS_PRIM;
    union {
        float f;
        int i;
    } q;
    q.f = 1.0f;
    packet[22] = ((ulong)q.i << 32) | 0x80808080UL;
    packet[23] = kGS_RGBAQ;
    packet += 24;
    int displayHeight = mDisplayHeight;
    int displayWidth = mDisplayWidth;
    packet[0] = 0x80008;
    packet[1] = kGS_UV;
    packet[2] = GS_XYZ(0, 0, 0xFFFF);
    packet[3] = kGS_XYZ2;
    packet[4] = (int64_t)(displayWidth * 16 - 8) | (int64_t)(displayHeight * 16 - 8) << 16;
    packet[5] = kGS_UV;
    packet[6] = GS_XYZ(256 * 16, 256 * 16, 0xFFFF);
    packet[7] = kGS_XYZ2;
    packet += 8;
    packet[0] = 0;
    packet[1] = kGS_TEXFLUSH;
    packet[2] = GS_SCISSOR(mScissor);
    packet[3] = kGS_SCISSOR_1;
    packet += 4;
    ulong* end = SPRMan->flushBufferTo(packet, 4);
    mVifCursor = end;
    AddDMAToWorld(start, end, false);
    mSkipNextPageFlip = 1;
    mVifCursor += 2;
    PopDrawState();
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", setTextureFilter__15cPS2GraphicsManiiiii);
#ifdef SKIP_ASM
void cPS2GraphicsMan::setTextureFilter(int idx, int mmin, int mmag, int lodL, int k)
{
    mTexMan->setTextureFilter(idx, mmin, mmag, lodL, k);
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", SetNewTextureData__15cPS2GraphicsManiPC5SHAPEi);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" unsigned int unpack(void* src, void* dst);

// Gives a texture another shape's picture (AddTexture). This one may be packed: then it is unpacked on the way.
void cPS2GraphicsMan::SetNewTextureData(int textureId, const SHAPE* objp, int copyMem)
{
    SHAPEIMAGE* shape = (SHAPEIMAGE*)objp;
    int texelFormat = 0;
    char* clut = 0;
    int clutFormat = 0;
    unsigned int type = *(unsigned char*)shape;
    switch (type) {
    case kSHAPE_PAL4: {
        texelFormat = GM_TEXEL_INDEX4;
        int next = shape->next;
        clutFormat = 1;
        char* palette = next ? (char*)shape + next : 0;
        int swizzled = shape->flags & 0x2000;
        if (swizzled) texelFormat = GM_TEXEL_INDEX4S;
        if (((SHAPEIMAGE*)palette)->flags & 0x1000)
            clut = palette + ((SHAPEIMAGE*)palette)->dataoffset;
        else
            clut = palette + sizeof(SHAPE);
        break;
    }
    case kSHAPE_PAL8: {
        texelFormat = GM_TEXEL_INDEX8;
        int next = shape->next;
        clutFormat = 1;
        char* palette = next ? (char*)shape + next : 0;
        int swizzled = shape->flags & 0x2000;
        if (swizzled) texelFormat = GM_TEXEL_INDEX8S;
        if (((SHAPEIMAGE*)palette)->flags & 0x1000)
            clut = palette + ((SHAPEIMAGE*)palette)->dataoffset;
        else
            clut = palette + sizeof(SHAPE);
        break;
    }
    case kSHAPE_RGB15:
        texelFormat = GM_TEXEL_ARGB1555;
        break;
    case kSHAPE_RGB32:
        texelFormat = GM_TEXEL_ARGB8888;
        break;
    }
    int wasPacked = 0;
    char* unpacked = 0;
    char* afterHeader = (char*)&shape->dataoffset;
    unsigned int flags;
    char* pixels;
    unsigned char* bytes = (unsigned char*)shape;
    if (bytes[16] == kREFPACK_TYPE && bytes[17] == kREFPACK_MAGIC) {
        unsigned int size = (bytes[18] << 16 | bytes[19] << 8 | bytes[20]) + sizeof(SHAPE);
        wasPacked = 1;
        unpacked = (char*)operator_new(size, "unpack", 0x80000100, 0);
        MEM_move((unsigned char*)unpacked, (unsigned char*)shape, sizeof(SHAPE));
        char* unpackedPixels = unpacked + sizeof(SHAPE);
        unpack(afterHeader, unpackedPixels);
        *(unsigned char*)unpacked &= 0x7F;
        if (((SHAPEIMAGE*)unpacked)->flags & 0x1000) {
            pixels = unpacked + ((SHAPEIMAGE*)unpacked)->dataoffset;
            flags = shape->flags;
        } else {
            pixels = unpacked + sizeof(SHAPE);
            flags = shape->flags;
        }
    } else {
        if (shape->flags & 0x1000)
            pixels = (char*)shape + shape->dataoffset;
        else
            pixels = afterHeader;
        flags = shape->flags;
    }
    SetNewTextureData1(textureId, pixels, shape->width, shape->height, flags >> 28, texelFormat, clutFormat, clut,
                             copyMem);
    if (wasPacked) {
        MEM_free(unpacked);
    }
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", SetNewTextureData1__15cPS2GraphicsManiPCcUiUiUiiiT2i);
#ifdef SKIP_ASM
void cPS2GraphicsMan::SetNewTextureData1(int texId, const char* pixels, unsigned int width, unsigned int height,
                                         unsigned int mipCount, int texelFormat, int clutFormat, const char* clutData,
                                         int copyData)
{
    mTexMan->SetNewTextureData(texId, (void*)pixels, width, height, mipCount, texelFormat, clutFormat,
                               (void*)clutData, copyData);
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", LockFrameToTexture__15cPS2GraphicsManii);
#ifdef SKIP_ASM
// What follows is drawn into a texture of AddLockedFrameTexture's, until RestoreFrameLock.
bool cPS2GraphicsMan::LockFrameToTexture(int idx, int)
{
    ulong* start = mVifCursor;
    ulong* packet = UNCACHED(start);
    mTexMan->LockFrameToTexture(idx, &packet);
    ulong* end = PHYSICAL(packet);
    mVifCursor = end;
    AddDMAToWorld(start, end, false);
    mVifCursor += 2;
    return true;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", RestoreFrameLock__15cPS2GraphicsMan);
#ifdef SKIP_ASM
bool cPS2GraphicsMan::RestoreFrameLock()
{
    ulong* start = mVifCursor;
    ulong* packet = UNCACHED(start);
    packet[0] = DMA_TAG(kDMATag_CNT, 6);
    packet[1] = 0;
    packet[2] = VIF_PAIR(0, VIF_CODE(kVIF_FLUSH, 0, 0));
    packet[3] = VIF_PAIR(0, VIF_DIRECT(5));
    packet[4] = GIF_TAG(4, 1, 0, 0, kGIF_PACKED, 1);
    packet[5] = kGIF_AD;
    packet[6] = (ulong)mCurrentFrameBufferPage | ((ulong)mFrameBufferWidth << 16)
                | ((ulong)mCurrentFBFormat << 24);
    packet[7] = kGS_FRAME_1;
    packet[8] = GS_SCISSOR(mScissor);
    packet[9] = kGS_SCISSOR_1;
    packet[10] = GS_SCISSOR(mScissor);
    packet[11] = kGS_SCISSOR_2;
    packet[12] = GS_XYOFFSET_CENTRED(mFBWidth, mFBHeight);
    packet[13] = kGS_XYOFFSET_1;
    packet += 14;
    ulong* end = PHYSICAL(packet);
    mVifCursor = end;
    AddDMAToWorld(start, end, true);
    mVifCursor += 2;
    return false;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", writeFrameRegPacket__15cPS2GraphicsManPPUlii);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// Sets a context's frame buffer with the bits @p frameMask protected.
void cPS2GraphicsMan::writeFrameRegPacket(ulong** pp, int frameMask, int mode)
{
    ulong* packet = *pp;
    switch (mode) {
    case kGS_Context1:
        packet[1] = VIF_PAIR(VIF_CODE(kVIF_FLUSH, 0, 0), VIF_DIRECT(1));
        packet[2] = GIF_TAG(1, 1, 0, 0, kGIF_PACKED, 1);
        packet[3] = kGIF_AD;
        packet[0] = 0;
        packet[4] = GS_FRAME(mCurrentFrameBufferPage, mFrameBufferWidth,
                             mCurrentFBFormat, frameMask);
        packet[5] = kGS_FRAME_1;
        break;
    case kGS_Context2:
        packet[1] = VIF_PAIR(VIF_CODE(kVIF_FLUSH, 0, 0), VIF_DIRECT(2));
        packet[2] = GIF_TAG(1, 1, 0, 0, kGIF_PACKED, 1);
        packet[3] = kGIF_AD;
        packet[0] = 0;
        packet[4] = GS_FRAME(mCurrentFrameBufferPage, mFrameBufferWidth,
                             mCurrentFBFormat, frameMask);
        packet[5] = kGS_FRAME_2;
        break;
    default:
        *pp = packet;
        return;
    }
    packet += 6;
    *pp = packet;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", AddLockedFrameTexture__15cPS2GraphicsManiii);
#ifdef SKIP_ASM
int cPS2GraphicsMan::AddLockedFrameTexture(int width, int height, int texelFormat)
{
    return mTexMan->AddLockedFrameTexture(width, height, texelFormat);
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", AddProjectiveTexture__15cPS2GraphicsManRC8t4VectorRC8t4MatrixT2fi);
#ifdef SKIP_ASM
void cPS2GraphicsMan::AddProjectiveTexture(const t4Vector& pos, const t4Matrix& clipMat, const t4Matrix& projMat,
                                           float intensity, int i)
{
    mProjTextures[mNumShdw].mShdwProjPos = pos;
    Mat4CopySwappedVolatile(&mProjTextures[mNumShdw].mShdwClipMat, &clipMat);
    Mat4CopySwappedVolatile(&mProjTextures[mNumShdw].mShdwProjMat, &projMat);
    mProjTextures[mNumShdw].mShdwIntensity = intensity;
    mProjTextures[mNumShdw].mShdwTexID = i;
    mNumShdw++;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", ShadowClearLockTexture__15cPS2GraphicsManiRC5tARGB);
#ifdef SKIP_ASM
// Fills a texture with one colour.
void cPS2GraphicsMan::ShadowClearLockTexture(int idx, const tARGB& color)
{
    ulong* start = mVifCursor;
    ulong* packet = UNCACHED(start);
    mTexMan->ShadowClearLockTexture(idx, color, &packet);
    ulong* end = PHYSICAL(packet);
    mVifCursor = end;
    AddDMAToWorld(start, end, true);
    mVifCursor += 2;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", GetTextureWidth__15cPS2GraphicsMani);
#ifdef SKIP_ASM
int cPS2GraphicsMan::GetTextureWidth(int idx)
{
    return 1 << mTexMan->m_pTexInfo[idx].pTexInfo->mTEX0Bits.TW;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", GetTextureHeight__15cPS2GraphicsMani);
#ifdef SKIP_ASM
int cPS2GraphicsMan::GetTextureHeight(int idx)
{
    return 1 << mTexMan->m_pTexInfo[idx].pTexInfo->mTEX0Bits.TH;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", computeMatrices__15cPS2GraphicsMan);
#ifdef SKIP_ASM
// Works out the matrices that depend on the camera and on the projection, and makes them the defer manager's view.
void cPS2GraphicsMan::computeMatrices()
{
    mMatricesValid = 1;
    Mat4CopyVolatile(mScreenWorld, mScreenMatrix * *mCurrentView);
    Mat4CopyVolatile(mWorld, *mCurrentView);
    Mat4CopyVolatile(mGuardBandMatrix, mView * mWorld);
    Mat4CopyVolatile(mNetMatrix, mViewProj * mWorld);
    mpDeferMan->findOrAddViewState((const tDeferViewState*)&mWorld);
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", GetOutCode__15cPS2GraphicsManRC8t4Vector);
#ifdef SKIP_ASM
// projOutCode for a point of the world.
int cPS2GraphicsMan::GetOutCode(const t4Vector& point)
{
    updateNetMat();
    t4Vector screen = mScreenWorld * point;
    int code = 0;
    float invW = 1.0f / screen.w;
    screen.x *= invW;
    screen.y *= invW;
    screen.w = invW;
    if (screen.x < mClipMin.x) {
        code |= kClip_Left;
    }
    if (mClipMax.x < screen.x) {
        code |= kClip_Right;
    }
    if (screen.y < mClipMin.y) {
        code |= kClip_Top;
    }
    if (mClipMax.y < screen.y) {
        code |= kClip_Bottom;
    }
    float z = screen.z;
    if (invW < 0.0f) {
        code ^= kClip_Behind;
    } else {
        if (mClipMin.z < z) {
            code |= kClip_Near;
        }
        if (z < mClipMax.z) {
            code |= kClip_Far;
        }
    }
    return code;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", GetScreenCoord__15cPS2GraphicsManRC8t4Vector);
#ifdef SKIP_ASM
static inline int clampDepth(int depth)
{
    int far = 0xFFFFFF;
    int result;
    if (depth >= 0) {
        result = depth;
        if (result > far) {
            result = far;
        }
    } else {
        result = 0;
    }
    return result;
}

// (By number, as here, gcc keeps the address of each.)
static inline float& component(t4Vector& v, int i)
{
    return (&v.x)[i];
}

// Where a point is on the screen, in whole pixels from the top left.
t4Vector cPS2GraphicsMan::GetScreenCoord(const t4Vector& point)
{
    updateNetMat();
    t4Vector screen = projectToScreen(point);
    component(screen, 0) = (float)(int)(component(screen, 0) - (2048.0f - (float)(mFBWidth >> 1)));
    component(screen, 1) = (float)(int)(component(screen, 1) - (2048.0f - (float)(mFBHeight >> 1)));
    component(screen, 2) = (float)clampDepth((int)component(screen, 2));
    return screen;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", ClipBoundBox__15cPS2GraphicsManRC6t4vectT1RC8t4Matrix);
#ifdef SKIP_ASM
// Whether a box is in view, by its eight corners, which VU0 transforms.
int cPS2GraphicsMan::ClipBoundBox(const t4vect& minp, const t4vect& maxp, const t4Matrix& mat)
{
    int vi1Result;
    int vi2Result;
#if EE_INLINE_ASM
    __asm__ __volatile__(
        "lqc2      $vf15, 0x0(%2)\n"
        "lqc2      $vf16, 0x0(%3)\n"
        "lqc2      $vf10, 0x0(%4)\n"
        "lqc2      $vf11, 0x10(%4)\n"
        "lqc2      $vf12, 0x20(%4)\n"
        "lqc2      $vf13, 0x30(%4)\n"
        "ctc2.ni   %5, $vi27\n"
        "vnop\n"
        "vnop\n"
        "vcallmsr  $vi27\n"
        "cfc2.i    %0, $vi1\n"
        "cfc2.ni   %1, $vi2\n"
        : "=r"(vi1Result), "=r"(vi2Result)
        : "r"(&minp), "r"(&maxp), "r"(&mat), "r"((unsigned int)D_570 >> 3));
#else
    Vu0BoxClipCodes codes = Vu0ClipBox(mat, minp, maxp);
    vi1Result = codes.anyCorner;
    vi2Result = codes.everyCorner;
#endif /* EE_INLINE_ASM */
    if (vi2Result != 0) {
        return GM_CLIPCODE_OUTSIDE;
    }
    if (vi1Result != 0) {
        return GM_CLIPCODE_CROSSING;
    }
    return GM_CLIPCODE_INSIDE;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", projectToScreen__15cPS2GraphicsManRC8t4Vector);
#ifdef SKIP_ASM
// To the GS's coordinates: x and y in pixels around 2048, z the depth.
t4Vector cPS2GraphicsMan::projectToScreen(const t4Vector& point)
{
    t4Vector result;
#if EE_INLINE_ASM
    __asm__ __volatile__(
        "lqc2      $vf10, 0x0(%1)\n"
        "lqc2      $vf1, 0x0(%2)\n"
        "lqc2      $vf2, 0x10(%2)\n"
        "lqc2      $vf3, 0x20(%2)\n"
        "lqc2      $vf4, 0x30(%2)\n"
        "lqc2      $vf5, %3\n"
        "lqc2      $vf6, %4\n"
        "vmulax.xyzw  ACC, $vf1, $vf10x\n"
        "vmadday.xyzw ACC, $vf2, $vf10y\n"
        "vmaddaz.xyzw ACC, $vf3, $vf10z\n"
        "vmaddw.xyzw  $vf11, $vf4, $vf10w\n"
        "vdiv      Q, $vf0w, $vf11w\n"
        "vwaitq\n"
        "vmulq.xyzw   $vf12, $vf11, Q\n"
        "vmula.xyzw   ACC, $vf5, $vf12\n"
        "vmaddw.xyzw  $vf13, $vf6, $vf0w\n"
        "sqc2      $vf13, %0\n"
        : "=m"(result)
        : "r"(&point), "r"((char*)&mNetMatrix),
          "m"(mScreenScale),
          "m"(mScreenOffset));
#else
    t4Vector clip = mNetMatrix * point;
    float invW = 1.0f / clip.w;
    result.x = mScreenScale.x * (clip.x * invW) + mScreenOffset.x;
    result.y = mScreenScale.y * (clip.y * invW) + mScreenOffset.y;
    result.z = mScreenScale.z * (clip.z * invW) + mScreenOffset.z;
    result.w = mScreenScale.w * (clip.w * invW) + mScreenOffset.w;
#endif /* EE_INLINE_ASM */
    return result;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", transformByNetMatrix__15cPS2GraphicsManRC8t4Vector);
#ifdef SKIP_ASM
// (Nothing uses it.)
t4Vector cPS2GraphicsMan::transformByNetMatrix(const t4Vector& point)
{
#if EE_INLINE_ASM
    char* mat = (char*)&mNetMatrix;
    t4Vector result;
    __asm__ __volatile__(
        ".set push\n"
        ".set noreorder\n"
        "lqc2         $vf10, %1\n"
        "lqc2         $vf1, 0x0(%2)\n"
        "lqc2         $vf2, 0x10(%2)\n"
        "lqc2         $vf3, 0x20(%2)\n"
        "lqc2         $vf4, 0x30(%2)\n"
        "vmulax.xyzw  ACC, $vf1, $vf10x\n"
        "vmadday.xyzw ACC, $vf2, $vf10y\n"
        "vmaddaz.xyzw ACC, $vf3, $vf10z\n"
        "vmaddw.xyzw  $vf11, $vf4, $vf10w\n"
        "sqc2         $vf11, %0\n"
        ".set pop\n"
        : "=m"(result)
        : "m"(point), "r"(mat)
        : "memory");
    return result;
#else
    t4Matrix* mat = &mNetMatrix;
    t4Vector result;
    result.x = mat->row[0].x * point.x + mat->row[1].x * point.y
        + mat->row[2].x * point.z + mat->row[3].x * point.w;
    result.y = mat->row[0].y * point.x + mat->row[1].y * point.y
        + mat->row[2].y * point.z + mat->row[3].y * point.w;
    result.z = mat->row[0].z * point.x + mat->row[1].z * point.y
        + mat->row[2].z * point.z + mat->row[3].z * point.w;
    result.w = mat->row[0].w * point.x + mat->row[1].w * point.y
        + mat->row[2].w * point.z + mat->row[3].w * point.w;
    return result;
#endif /* EE_INLINE_ASM */
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", CheckProjectiveTexturesHits__15cPS2GraphicsManRC8t4VectorT1);
#ifdef SKIP_ASM
// Which of the projected textures may fall on a box, a bit for each.
unsigned int cPS2GraphicsMan::CheckProjectiveTexturesHits(const t4Vector& boxMin, const t4Vector& boxMax)
{
    unsigned int mask = 0;
    for (unsigned int i = 0; i < mNumShdw; i++) {
        if (ClipBoundBox(boxMin, boxMax, mProjTextures[i].mShdwClipMat) != GM_CLIPCODE_OUTSIDE) {
            mask |= 1 << i;
        }
    }
    return mask;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", vif_appendMatrixUpload);
#ifdef SKIP_ASM
// Unpacks a matrix to 0x05 of the models' input, for the texture's coordinates.
extern "C" void vif_appendMatrixUpload(const t4Matrix* mat, ulong** pp)
{
    ulong* packet = *pp;
    *(quadword*)packet = DMA_TAG(kDMATag_CNT, 5);
    packet[3] = VIF_PAIR(0, VIF_UNPACK_QUADS(4, VIF_DOUBLE_BUFFER | 0x05));
    packet[2] = 0;
    Mat4CopySwappedVolatile((t4Matrix*)(packet + 4), mat);
    *pp = packet + 12;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", vif_appendHeaderAndDataUpload);
#ifdef SKIP_ASM
extern "C" void vif_appendHeaderAndDataUpload(const t4vect* src, void* self, const t4vect* hdr, ulong** pp)
{
    ulong* packet = *pp;
    int i;
    packet[0] = DMA_TAG(kDMATag_CNT, 15);
    packet[1] = 0;
    packet[2] = 0;
    packet[3] = VIF_PAIR(0, VIF_UNPACK_QUADS(3, VIF_DOUBLE_BUFFER | 0x09));
    ((t4vect*)(packet + 4))[0] = hdr[0];
    ((t4vect*)(packet + 4))[1] = hdr[1];
    ((t4vect*)(packet + 4))[2] = hdr[2];
    packet[10] = 0;
    packet[11] = VIF_PAIR(0, VIF_UNPACK_QUADS(10, VIF_DOUBLE_BUFFER | 0x0F));
    packet += 12;
    for (i = 0; i < 10; i++) {
        ((t4vect*)packet)[i] = src[i];
    }
    packet += 20;
    *pp = packet;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", vif_appendObjectConstants);
#ifdef SKIP_ASM
/**
 * What the models' program needs to know of an object, before its vertices: the transform and the flags, and as they
 * ask for them the texture's matrix and the lighting.
 *
 * @param mat       from the object's space to the world, with the vertices' scale in it
 * @param hdr       the same without
 * @param extraMat  the texture's matrix, or 0
 * @param src       the lighting (tIrradianceInfo), ten quadwords
 * @param flags     1: lit
 */
extern "C" void vif_appendObjectConstants(void* self, const t4Matrix* mat, const t4Matrix* hdr, const t4Vector* scale,
                                          const t4Matrix* extraMat, const t4vect* src, int flags, ulong** pp)
{
    ulong* packet = *pp;
    *(quadword*)packet = DMA_TAG(kDMATag_CNT, 6);
    packet[2] = VIF_CODE(kVIF_STMASK, 0, 0);
    packet[3] = VIF_PAIR(VIF_PACK_EVENLY, VIF_UNPACK_QUADS(5, VIF_DOUBLE_BUFFER));
    Mat4CopySwappedVolatile((t4Matrix*)(packet + 4), mat);
    packet[12] = 0;
    packet[13] = (ulong)flags << 32;
    packet += 14;
    if (extraMat != 0) {
        vif_appendMatrixUpload(extraMat, &packet);
    }
    if (flags & 1) {
        t4vect translation = mat->row[3];
        vif_appendHeaderAndDataUpload(src, &translation, hdr->row, &packet);
    }
    *pp = packet;
}
#endif

INCLUDE_ASM("render/ps2graphicsman", cPS2GraphicsMan_RenderModel);

//100%
INCLUDE_ASM("render/ps2graphicsman", GetMeshQuad__15cPS2GraphicsManPC15tInstanceRecordiP8t3VectorP8t2VectorP5tARGB);
#ifdef SKIP_ASM
// A vertex's colour in a mesh's packets.
struct tPacked5551 {
    unsigned short r : 5;
    unsigned short g : 5;
    unsigned short b : 5;
    unsigned short a : 1;
};

// The four corners of a mesh that is a quad, read back out of its packets.
void cPS2GraphicsMan::GetMeshQuad(const tInstanceRecord* instance, int mesh, t3Vector* pos, t2Vector* uv, tARGB* col)
{
    struct tModel {
        char unk_00[0x8];
        tMeshHeirarchyRecord* mMeshes;      // 0x08
        char unk_0C[0xC];
        t3Vector mVertexScale;              // 0x18
        int mDmaOffset;                     // 0x24
    };
    tModel* model = (tModel*)instance->m_Model;
    char* packets = *(char**)((char*)model->mMeshes[mesh].m_Mesh->m_pContexts[0] + 0x4);
    char* data = *(char**)(packets + model->mDmaOffset + 0x4);
    short* texCoords = (short*)(data + 0x80);
    short* positions = (short*)(data + 0xA0);
    tPacked5551* colours = (tPacked5551*)(*(char**)(packets + *(int*)((char*)instance + 0x98) + 0x14) + 0x10);
    t3Vector scale;
    t3Vector modelScale = model->mVertexScale;
    scale.x = modelScale.x * (1.0f / 32767.0f);
    scale.y = modelScale.y * (1.0f / 32767.0f);
    scale.z = modelScale.z * (1.0f / 32767.0f);
    int i;
    for (i = 0; i < 4; i++) {
        pos[i].x = (float)positions[0] * scale.x;
        pos[i].y = (float)positions[1] * scale.y;
        pos[i].z = (float)positions[2] * scale.z;
        positions += 3;
        uv[i].x = (float)texCoords[0] * (1.0f / 4096.0f);
        uv[i].y = (float)texCoords[1] * (1.0f / 4096.0f);
        texCoords += 2;
        col->R = (float)colours->r * (1.0f / 31.0f);
        col->G = (float)colours->g * (1.0f / 31.0f);
        col->B = (float)colours->b * (1.0f / 31.0f);
        col->A = (float)colours->a;
        colours++;
        col++;
    }
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", RenderParticleEmitter__15cPS2GraphicsManRC16tParticleEmitter);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// The particles exist only on VU1, which makes them out of the emitter's parameters and its random seed.
void cPS2GraphicsMan::RenderParticleEmitter(const tParticleEmitter& emitter)
{
    if (cRenderToggles::m_DisableStaticEmitters != 0)
        return;
    PushDrawState();
    SetVifCodeState(kVifCode_Particles);
    SetDmaDataPtr(0);
    SetAlphaSort(GM_SORT_TRANSLUCENT, 0);
    SetDrawLayer(GM_DRAWLAYER_FX);
    ulong* start = mVifCursor;
    ulong* packet = SPRMan->claimBuffer(start, -1, 0);
    packet[0] = DMA_TAG(kDMATag_CNT, 23);
    packet[1] = 0;
    packet[2] = 0;
    packet[3] = VIF_PAIR(0, VIF_UNPACK_QUADS(21, VIF_DOUBLE_BUFFER));
    packet += 4;
    copyQuads(packet, &emitter, 21);
    packet[0] = VIF_PAIR(0, VIF_MSCAL(D_0));
    packet[1] = VIF_PAIR(0, VIF_CODE(kVIF_FLUSH, 0, 0));
    packet += 2;
    mVifCursor = SPRMan->flushBufferTo(packet, 4);
    updateNetMat();
    ulong* end = mVifCursor;
    AddDMAToWorld(start, end, false);
    mVifCursor += 2;
    PopDrawState();
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", RenderDynamicParticleEmitter__15cPS2GraphicsManPC15cDynamicEmitter);
#ifdef SKIP_ASM
// Which part of a moving emitter's trail a packet has, for the program.
struct tEmitterPart {
    int mNumPoints;
    int mParticlesPerPoint;
    float mfParticlesPerPoint;
    float mTime;                    // of the first
} __attribute__((aligned(16)));

static inline int ringIndex(int i, int first, int size)
{
    return (i + first) % size;
}

/**
 * Draws a moving emitter: it leaves points behind (sub-emitters: a position and a velocity, in a ring of which the
 * oldest is overwritten), and VU1 makes the particles between each and the next. Up to 64 points go in a packet, and
 * with them the first of the next packet, or the last of all once more.
 */
void cPS2GraphicsMan::RenderDynamicParticleEmitter(const cDynamicEmitter* obj)
{
    if (cRenderToggles::m_DisableDynamicEmitters != 0)
        return;
    SetVifCodeState(kVifCode_Particles);
    SetDmaDataPtr(0);
    updateNetMat();
    int numPoints = obj->m_numSubEmitters;
    tEmitterPart part;
    int done = 0;
    part.mParticlesPerPoint = obj->m_emitter.NumParticles / numPoints;
    part.mfParticlesPerPoint = (float)part.mParticlesPerPoint;
    int numPackets = numPoints / 64 + 1;
    for (int i = 0; i < numPackets; i++) {
        ulong* start = mVifCursor;
        ulong* packet = SPRMan->claimBuffer(start, -1, 0);
        packet[0] = DMA_TAG(kDMATag_CNT, 154);
        packet[1] = 0;
        packet[2] = 0;
        packet[3] = VIF_PAIR(0, VIF_UNPACK_QUADS(152, VIF_DOUBLE_BUFFER));
        part.mTime = part.mfParticlesPerPoint * (float)(i * 64) * obj->m_emitter.TimeStep;
        int count = obj->m_numSubEmitters - done;
        if (count >= 65)
            count = 64;
        part.mNumPoints = count;
        packet += 4;
        copyQuads(packet, &obj->m_emitter, 21);
        copyQuads(packet, &part, 1);
        int oldest = obj->m_subEmitterId + 1;
        int ringSize = obj->m_numSubEmitters;
        int first = (done + oldest) % ringSize;
        done += part.mNumPoints;
        int wrapped = first + part.mNumPoints - ringSize;
        if (wrapped < 0)
            wrapped = 0;
        int straight = first + part.mNumPoints - first;
        if (ringSize - first < straight)
            straight = ringSize - first;
        int unused = 64 - straight - wrapped;
        t4Vector* nextPosition;
        t4Vector* nextVelocity;
        if (done < ringSize) {
            int next = ringIndex(done, oldest, ringSize);
            nextVelocity = obj->m_velocities + next;
            nextPosition = obj->m_positions + next;
        } else {
            int next = ringIndex(done - 1, oldest, ringSize);
            nextVelocity = obj->m_velocities + next;
            nextPosition = obj->m_positions + next;
        }
        copyQuads(packet, obj->m_positions + first, straight);
        if (wrapped > 0)
            copyQuads(packet, obj->m_positions, wrapped);
        copyQuads(packet, nextPosition, 1);
        packet += unused * 2;
        copyQuads(packet, obj->m_velocities + first, straight);
        if (wrapped > 0)
            copyQuads(packet, obj->m_velocities, wrapped);
        copyQuads(packet, nextVelocity, 1);
        packet += unused * 2;
        packet[0] = VIF_PAIR(0, VIF_MSCAL(D_510));
        packet[1] = VIF_PAIR(0, VIF_CODE(kVIF_FLUSH, 0, 0));
        packet += 2;
        ulong* end = SPRMan->flushBufferTo(packet, 4);
        mVifCursor = end;
        AddDMAToWorld(start, end, false);
        mVifCursor += 2;
    }
    SetVifCodeState(kVifCode_None);
    SetDmaDataPtr(0);
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", RenderDynamicParticleEmitter1__15cPS2GraphicsManPC21cDynamicColourEmitter);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// The same with a colour for each point, so only 43 of them in a packet.
void cPS2GraphicsMan::RenderDynamicParticleEmitter1(const cDynamicColourEmitter* obj)
{
    if (cRenderToggles::m_DisableDynamicEmitters != 0)
        return;
    SetVifCodeState(kVifCode_Particles);
    SetDmaDataPtr(0);
    updateNetMat();
    int numPoints = obj->m_numSubEmitters;
    tEmitterPart part;
    int done = 0;
    part.mParticlesPerPoint = obj->m_emitter.NumParticles / numPoints;
    part.mfParticlesPerPoint = (float)part.mParticlesPerPoint;
    int numPackets = numPoints / 43 + 1;
    unsigned int program = (unsigned int)(obj->m_IsAvalanche != 0 ? D_F10 : D_A00) >> 3;
    for (int i = 0; i < numPackets; i++) {
        ulong* start = mVifCursor;
        ulong* packet = SPRMan->claimBuffer(start, -1, 0);
        packet[0] = DMA_TAG(kDMATag_CNT, 124);
        packet[1] = 0;
        packet[2] = 0;
        packet[3] = VIF_PAIR(0, VIF_UNPACK_QUADS(110, VIF_DOUBLE_BUFFER));
        part.mTime = part.mfParticlesPerPoint * (float)(i * 43) * obj->m_emitter.TimeStep;
        int count = obj->m_numSubEmitters - done;
        if (count >= 44)
            count = 43;
        part.mNumPoints = count;
        packet += 4;
        copyQuads(packet, &obj->m_emitter, 21);
        copyQuads(packet, &part, 1);
        int oldest = obj->m_subEmitterId + 1;
        int ringSize = obj->m_numSubEmitters;
        int first = (done + oldest) % ringSize;
        done += part.mNumPoints;
        int wrapped = first + part.mNumPoints - ringSize;
        if (wrapped < 0)
            wrapped = 0;
        int straight = first + part.mNumPoints - first;
        if (ringSize - first < straight)
            straight = ringSize - first;
        int unused = 43 - straight - wrapped;
        t4Vector* nextPosition;
        t4Vector* nextVelocity;
        tPackedRGBA* nextColour;
        if (done < ringSize) {
            int next = ringIndex(done, oldest, ringSize);
            nextPosition = obj->m_positions + next;
            nextVelocity = obj->m_velocities + next;
            nextColour = obj->m_colours + next;
        } else {
            int next = ringIndex(done - 1, oldest, ringSize);
            nextPosition = obj->m_positions + next;
            nextVelocity = obj->m_velocities + next;
            nextColour = obj->m_colours + next;
        }
        copyQuads(packet, obj->m_positions + first, straight);
        if (wrapped > 0)
            copyQuads(packet, obj->m_positions, wrapped);
        copyQuads(packet, nextPosition, 1);
        packet += unused * 2;
        copyQuads(packet, obj->m_velocities + first, straight);
        if (wrapped > 0)
            copyQuads(packet, obj->m_velocities, wrapped);
        copyQuads(packet, nextVelocity, 1);
        packet += unused * 2;
        packet[0] = 0;
        packet[1] = VIF_PAIR(0, VIF_CODE(kVIF_UNPACK | kVIF_UNPACK_V4_8, 44, VIF_DOUBLE_BUFFER | 0x4000 | 0x6E));
        packet += 2;
        tPackedRGBA colours[44];
        MEM_copy(colours, obj->m_colours + first, straight * sizeof(tPackedRGBA));
        if (wrapped > 0)
            MEM_copy(colours + straight, obj->m_colours, wrapped * sizeof(tPackedRGBA));
        colours[straight + wrapped] = *nextColour;
        copyQuads(packet, colours, 11);
        packet[0] = VIF_PAIR(0, VIF_START(program));
        packet[1] = VIF_PAIR(0, VIF_CODE(kVIF_FLUSH, 0, 0));
        packet += 2;
        ulong* end = SPRMan->flushBufferTo(packet, 4);
        mVifCursor = end;
        AddDMAToWorld(start, end, false);
        mVifCursor += 2;
    }
    SetVifCodeState(kVifCode_None);
    SetDmaDataPtr(0);
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", RenderSnowBoxFlakes__15cPS2GraphicsManRC12tSnowBoxData);
#ifdef SKIP_ASM
// Falling snow: a box of flakes that moves with the camera. VU1 makes the flakes out of the box's random seeds.
void cPS2GraphicsMan::RenderSnowBoxFlakes(const tSnowBoxData& snowBoxData)
{
    SetVifCodeState(kVifCode_Snow);
    SetDmaDataPtr(0);
    SetAlphaSort(GM_SORT_TRANSLUCENT, 0);
    updateNetMat();
    tRenderMatrix boxToScreen = mViewProj * snowBoxData.mSnowBoxToWorldMatrix;
    ulong* start = mVifCursor;
    ulong* packet = SPRMan->claimBuffer(start, -1, 0);
    packet[0] = DMA_TAG(kDMATag_CNT, 13);
    packet[1] = 0;
    packet[2] = 0;
    packet[3] = VIF_PAIR(0, VIF_UNPACK_QUADS(11, VIF_DOUBLE_BUFFER));
    packet += 4;
    t4Vector uv0;
    uv0.x = 0.0f;
    uv0.y = 0.0f;
    uv0.z = 0.0f;
    uv0.w = 0.0f;
    t4Vector uv1;
    uv1.x = 1.0f;
    uv1.y = 1.0f;
    uv1.z = 0.0f;
    uv1.w = 0.0f;
    copyQuads(packet, &boxToScreen, 4);
    copyQuads(packet, &uv0, 1);
    copyQuads(packet, &uv1, 1);
    copyQuads(packet, &snowBoxData, 5);
    packet[0] = VIF_PAIR(0, VIF_MSCAL(D_0));
    packet[1] = VIF_PAIR(0, VIF_CODE(kVIF_FLUSH, 0, 0));
    packet += 2;
    ulong* end = SPRMan->flushBufferTo(packet, 4);
    mVifCursor = end;
    AddDMAToWorld(start, end, false);
    mVifCursor += 2;
    SetAlphaSort(GM_SORT_OPAQUE, 0);
    SetVifCodeState(kVifCode_None);
    SetDmaDataPtr(0);
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", RenderSnowBoxFluffs__15cPS2GraphicsManRC12tSnowBoxData);
#ifdef SKIP_ASM
// The same with the program for larger ones.
void cPS2GraphicsMan::RenderSnowBoxFluffs(const tSnowBoxData& snowBoxData)
{
    SetVifCodeState(kVifCode_Snow);
    SetDmaDataPtr(0);
    SetAlphaSort(GM_SORT_TRANSLUCENT, 0);
    updateNetMat();
    tRenderMatrix boxToScreen = mViewProj * snowBoxData.mSnowBoxToWorldMatrix;
    ulong* start = mVifCursor;
    ulong* packet = SPRMan->claimBuffer(start, -1, 0);
    packet[0] = DMA_TAG(kDMATag_CNT, 13);
    packet[1] = 0;
    packet[2] = 0;
    packet[3] = VIF_PAIR(0, VIF_UNPACK_QUADS(11, VIF_DOUBLE_BUFFER));
    packet += 4;
    t4Vector uv0;
    uv0.x = 0.0f;
    uv0.y = 0.0f;
    uv0.z = 0.0f;
    uv0.w = 0.0f;
    t4Vector uv1;
    uv1.x = 1.0f;
    uv1.y = 1.0f;
    uv1.z = 0.0f;
    uv1.w = 0.0f;
    copyQuads(packet, &boxToScreen, 4);
    copyQuads(packet, &uv0, 1);
    copyQuads(packet, &uv1, 1);
    copyQuads(packet, &snowBoxData, 5);
    packet[0] = VIF_PAIR(0, VIF_MSCAL(D_408));
    packet[1] = VIF_PAIR(0, VIF_CODE(kVIF_FLUSH, 0, 0));
    packet += 2;
    ulong* end = SPRMan->flushBufferTo(packet, 4);
    mVifCursor = end;
    AddDMAToWorld(start, end, false);
    mVifCursor += 2;
    SetAlphaSort(GM_SORT_OPAQUE, 0);
    SetVifCodeState(kVifCode_None);
    SetDmaDataPtr(0);
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", RenderLineStrip__15cPS2GraphicsManiPC9tBxVertexi);
#ifdef SKIP_ASM
// A packet of line strips being built.
struct cLineStripPacket {
    ulong** mWhere;                 // 0x00  the cursor it was opened on
    ulong* mCursor;                 // 0x04
    ulong* mStart;                  // 0x08  0 before the first strip
    ulong* mStripTags;              // 0x0C  the open strip's, 0 before the first
    int mNumVerts;                  // 0x10  in the open strip

    cLineStripPacket(ulong** where);
    ~cLineStripPacket();
    void beginStrip(const tBxVertex* vertex, const t4Vector* screen);
    void addVertex(const tBxVertex* vertex, const t4Vector* screen);
    void closeStrip();
};

// Draws lines, cut off where they leave the view: the strip goes on where they come back in.
void cPS2GraphicsMan::RenderLineStrip(int n, const tBxVertex* verts, int)
{
    const tBxVertex* vertex = verts;
    t4Vector previous;
    int previousCode;
    int i;

    updateNetMat();
    previousCode = -1;
    cLineStripPacket packet(&mVifCursor);
    for (i = 0; i < n; i++, vertex++) {
        t4Vector current = mScreenWorld * vertex->p;
        int code = 0;
        current.w = 1.0f / current.w;
        current.x *= current.w;
        current.y *= current.w;
        if (current.x < mClipMin.x) code |= kClip_Left;
        if (mClipMax.x < current.x) code |= kClip_Right;
        if (current.y < mClipMin.y) code |= kClip_Top;
        if (mClipMax.y < current.y) code |= kClip_Bottom;
        if (current.w < 0.0f) {
            code ^= kClip_Behind;
        } else {
            if (current.z > mClipMin.z) code |= kClip_Near;
            if (current.z < mClipMax.z) code |= kClip_Far;
        }
        if (code == 0) {
            if (previousCode == 0) {
                packet.addVertex(vertex, &current);
            } else if (i != 0) {
                int codes[2];
                tBxVertex ends[2];
                t4Vector points[2];
                points[0] = previous;
                ends[0] = vertex[-1];
                codes[0] = previousCode;
                points[1] = current;
                ends[1] = *vertex;
                codes[1] = code;
                clipLineSegment(ends, points, codes);
                packet.beginStrip(&ends[0], &points[0]);
                packet.addVertex(vertex, &current);
            } else {
                packet.beginStrip(vertex, &current);
            }
        } else if (previousCode == 0) {
            tBxVertex ends[2];
            t4Vector points[2];
            int codes[2];
            points[0] = previous;
            ends[0] = vertex[-1];
            codes[0] = previousCode;
            points[1] = current;
            ends[1] = *vertex;
            codes[1] = code;
            clipLineSegment(ends, points, codes);
            packet.addVertex(&ends[1], &points[1]);
        } else if ((previousCode & code) == 0) {
            tBxVertex ends[2];
            t4Vector points[2];
            int codes[2];
            points[0] = previous;
            ends[0] = vertex[-1];
            codes[0] = previousCode;
            points[1] = current;
            ends[1] = *vertex;
            codes[1] = code;
            if (clipLineSegment(ends, points, codes)) {
                packet.beginStrip(&ends[0], &points[0]);
                packet.addVertex(&ends[1], &points[1]);
            }
        }
        previous = current;
        previousCode = code;
    }
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", RenderSpline__15cPS2GraphicsManRC8t4MatrixRC5tARGBi);
#ifdef SKIP_ASM
// A cubic curve as @p n points, which VU1 works out.
void cPS2GraphicsMan::RenderSpline(const t4Matrix& BezMat, const tARGB& col, int n)
{
    SetVifCodeState(kVifCode_Models);
    SetDmaDataPtr(0);
    updateNetMat();
    ulong* start = mVifCursor;
    ulong* packet = UNCACHED(start);
    packet[0] = DMA_TAG(kDMATag_CNT, 10);
    packet[1] = 0;
    packet[2] = 0;
    packet[3] = VIF_PAIR(0, VIF_UNPACK_QUADS(8, VIF_DOUBLE_BUFFER));
    packet[4] = GIF_TAG(1, 0, 1, 2, kGIF_PACKED, 1);
    packet[5] = kGIF_AD;
    packet[6] = GS_RGBAQ((int)(col.R * 128.0f), (int)(col.G * 128.0f), (int)(col.B * 128.0f), (int)(col.A * 128.0f),
                         kFloatOneBits);
    packet[7] = kGS_RGBAQ;
    packet[8] = GIF_TAG(n, 1, 1, 2, kGIF_PACKED, 1);
    packet[9] = kGIF_XYZF2;
    Mat4Copy((t4Matrix*)(packet + 10), &BezMat);
    packet[18] = n;
    packet[19] = 0;
    packet[20] = 0;
    packet[21] = VIF_PAIR(0, VIF_MSCAL(D_3BF0));
    packet += 22;
    mVifCursor = PHYSICAL(packet);
    ulong* end = mVifCursor;
    AddDMAToWorld(start, end, false);
    mVifCursor += 2;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", DrawSphere__15cPS2GraphicsManP8t4VectorPffi);
#ifdef SKIP_ASM
extern t4Vector cPS2GraphicsMan_DrawSphere_circleTable[];
extern int cPS2GraphicsMan_DrawSphere_initFlag;

// Draws a circle where a sphere is, for debugging. @p segs: only every so many of its 16 points, 0 to choose by the
// distance.
void cPS2GraphicsMan::DrawSphere(t4Vector* pos, float* col, float radius, int segs)
{
    t4Matrix viewMat;
    int step;
    int i;
    int k;

    Mat4Copy(&viewMat, (t4Matrix*)GetView());
    t4Vector viewCenter = viewMat * *pos;
    if (3000.0f < viewCenter.z) {
        return;
    }
    if (segs > 0) {
        step = segs;
    } else if (2000.0f < viewCenter.z) {
        step = 4;
    } else if (750.0f < viewCenter.z) {
        step = 2;
    } else {
        step = 1;
    }
    if (cPS2GraphicsMan_DrawSphere_initFlag == 0) {
        SET_VECTOR(cPS2GraphicsMan_DrawSphere_circleTable[0], 0.0f, 1.0f, 0.0f, 0.0f);
        SET_VECTOR(cPS2GraphicsMan_DrawSphere_circleTable[1], 0.38f, 0.92f, 0.0f, 0.0f);
        SET_VECTOR(cPS2GraphicsMan_DrawSphere_circleTable[2], 0.71f, 0.71f, 0.0f, 0.0f);
        SET_VECTOR(cPS2GraphicsMan_DrawSphere_circleTable[3], 0.92f, 0.38f, 0.0f, 0.0f);
        SET_VECTOR(cPS2GraphicsMan_DrawSphere_circleTable[4], 1.0f, 0.0f, 0.0f, 0.0f);
        SET_VECTOR(cPS2GraphicsMan_DrawSphere_circleTable[5], 0.92f, -0.38f, 0.0f, 0.0f);
        SET_VECTOR(cPS2GraphicsMan_DrawSphere_circleTable[6], 0.71f, -0.71f, 0.0f, 0.0f);
        SET_VECTOR(cPS2GraphicsMan_DrawSphere_circleTable[7], 0.38f, -0.92f, 0.0f, 0.0f);
        SET_VECTOR(cPS2GraphicsMan_DrawSphere_circleTable[8], 0.0f, -1.0f, 0.0f, 0.0f);
        SET_VECTOR(cPS2GraphicsMan_DrawSphere_circleTable[9], -0.38f, -0.92f, 0.0f, 0.0f);
        SET_VECTOR(cPS2GraphicsMan_DrawSphere_circleTable[10], -0.71f, -0.71f, 0.0f, 0.0f);
        SET_VECTOR(cPS2GraphicsMan_DrawSphere_circleTable[11], -0.92f, -0.38f, 0.0f, 0.0f);
        SET_VECTOR(cPS2GraphicsMan_DrawSphere_circleTable[12], -1.0f, 0.0f, 0.0f, 0.0f);
        SET_VECTOR(cPS2GraphicsMan_DrawSphere_circleTable[13], -0.92f, 0.38f, 0.0f, 0.0f);
        SET_VECTOR(cPS2GraphicsMan_DrawSphere_circleTable[14], -0.71f, 0.71f, 0.0f, 0.0f);
        SET_VECTOR(cPS2GraphicsMan_DrawSphere_circleTable[15], -0.38f, 0.92f, 0.0f, 0.0f);
        cPS2GraphicsMan_DrawSphere_initFlag = 1;
    }
    m_pCurrentDrawState->m_textureState.m_texid[0] = sTextureState::kNoTexture;
    SetBlendMode(GM_SRCxONE__DSTxZERO, 0);
    PushView();
    IdentityView();

    tBxVertex verts[17];
    i = 0;
    for (k = 0; k < 16; k += step) {
        verts[i].r = (int)(col[1] * 128.0f);
        verts[i].g = (int)(col[2] * 128.0f);
        verts[i].b = (int)(col[3] * 128.0f);
        verts[i].a = (int)(col[0] * 128.0f);
        t4Vector circlePoint = viewCenter + cPS2GraphicsMan_DrawSphere_circleTable[k] * radius;
        verts[i].p = circlePoint;
        i++;
    }
    verts[i].r = (int)(col[1] * 128.0f);
    verts[i].g = (int)(col[2] * 128.0f);
    verts[i].b = (int)(col[3] * 128.0f);
    verts[i].a = (int)(col[0] * 128.0f);
    t4Vector circlePoint = viewCenter + cPS2GraphicsMan_DrawSphere_circleTable[0] * radius;
    verts[i].p = circlePoint;
    i++;
    RenderLineStrip(i, verts, 0);
    SetBlendMode(GM_SRCxONE__DSTxZERO, 0);
    PopView();
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", intc_handleVblankStart);
#ifdef SKIP_ASM
// The interrupt of a vertical blank.
extern "C" int intc_handleVblankStart(int cause, void* graphicsMan)
{
    if (cause != kINTC_VBLANK_S) {
#if EE_INLINE_ASM
        __asm__ __volatile__("break 0");
#else
        PlatBreak(0);
#endif /* EE_INLINE_ASM */
    }
    ((cPS2GraphicsMan*)graphicsMan)->handleVblank();
#if EE_INLINE_ASM
    __asm__ __volatile__("sync.l\n\tei");
#else
    PlatSyncMemory();
    PlatEnableInterrupts();
#endif /* EE_INLINE_ASM */
    return 1;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", handleVblank__15cPS2GraphicsMan);
#ifdef SKIP_ASM
// Every vertical blank: once the frame is drawn and the last has been shown long enough, wakes the thread to flip.
void cPS2GraphicsMan::handleVblank()
{
    int vblanks = ++mVblankCounter;
    if (mKickState == kKick_Phase2Done) {
        if (vblanks >= mMinFlipWait) {
            mKickState = kKick_FlipDue;
            mVblankCounter = 0;
            iSignalSema(mKickSema);
        }
    }
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", dmac_handleVif1End);
#ifdef SKIP_ASM
// The interrupt of the end of a DMA to VIF1.
extern "C" int dmac_handleVif1End(int cause, void* graphicsMan)
{
    if (cause != kDMAC_VIF1) {
#if EE_INLINE_ASM
        __asm__ __volatile__("break 0");
#else
        PlatBreak(0);
#endif /* EE_INLINE_ASM */
    }
    ((cPS2GraphicsMan*)graphicsMan)->handleVif1DmaEnd();
#if EE_INLINE_ASM
    __asm__ __volatile__("sync.l\n\tei");
#else
    PlatSyncMemory();
    PlatEnableInterrupts();
#endif /* EE_INLINE_ASM */
    return 1;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", handleVif1DmaEnd__15cPS2GraphicsMan);
#ifdef SKIP_ASM
void cPS2GraphicsMan::handleVif1DmaEnd()
{
    if (mKickState == kKick_Phase1Sent) {
        mKickState = kKick_Phase1Done;
        iSignalSema(mKickSema);
    } else if (mKickState == kKick_Phase2Sent) {
        mKickState = kKick_Phase2Done;
    }
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", claimBuildBuffer__15cPS2GraphicsMan);
#ifdef SKIP_ASM
// Whether the next frame can be built: false while the half of the packet buffers it is to go in is still being sent.
bool cPS2GraphicsMan::claimBuildBuffer()
{
    volatile int* states = mBufState;
    volatile int* state = &states[mBuildIndex];
    if (*state == kBuf_Free || *state == kBuf_Building) {
        if (*state == kBuf_Free) {
            *state = kBuf_Building;
        }
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", isKickIdle__15cPS2GraphicsMan);
#ifdef SKIP_ASM
bool cPS2GraphicsMan::isKickIdle()
{
    return (volatile unsigned int)mKickState == kKick_Idle;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", dma_runKickThread__FPv);
#ifdef SKIP_ASM
void* dma_runKickThread(void* self)
{
    return ((cPS2GraphicsMan*)self)->runDmaKickThread();
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", runDmaKickThread__15cPS2GraphicsMan);
#ifdef SKIP_ASM
/**
 * The thread that sends the frames. A frame goes in two halves, so that the lens effects can work on the picture
 * between them; the interrupts of the DMA's end and of the vertical blank move mKickState on and wake the thread.
 */
void* cPS2GraphicsMan::runDmaKickThread()
{
    for (;;) {
        WaitSema(mKickSema);
        WaitSema(mQueueMutex);
        if (mKickState == kKick_FlipDue) {
            mBufState[mInFlightIndex] = kBuf_Free;
            mKickState = kKick_Idle;
            flipDisplayBuffers(1, 0);
        }
        if (mKickState == kKick_Idle && mBufState[mQueuedIndex] == kBuf_Queued) {
            while (D1_CHCR & kCHCR_Start) {
            }
            while (D2_CHCR & kCHCR_Start) {
            }
            while (VIF1_STAT & kVIF1STAT_Busy) {
            }
            while ((GS_CSR & kGS_CSR_FIFO_MASK) != kGS_CSR_FIFO_EMPTY) {
            }
            mInFlightIndex = mQueuedIndex;
            mBufState[mInFlightIndex] = kBuf_Sending;
            mKickState = kKick_Phase1Sent;
            mInFlightVif2 = mQueuedVif2;
            mInFlightGif2 = mQueuedGif2;
            FlushCache(0);
            while (D8_CHCR & kCHCR_Start) {
            }
            VIF1_FIFO = vifMaskPath3Quad;       // the textures wait until the drawing lets them
            GIF_MODE = kGIFMODE_IMT;
            while (VIF1_STAT & kVIF1STAT_Busy) {
            }
            while ((GS_CSR & kGS_CSR_FIFO_MASK) != kGS_CSR_FIFO_EMPTY) {
            }
            D2_TADR = (int)mQueuedGif1;
            D2_CHCR = kCHCR_ChainToGif;
            D1_TADR = (int)mQueuedVif1;
            D1_CHCR = kCHCR_ChainToVif1;
        } else if (mKickState == kKick_Phase1Done) {
            if (mPhase2Callback) {
                mPhase2Callback(mPhase2CallbackArg);
            }
            VIF1_FIFO = vifMaskPath3Quad;
            GIF_MODE = kGIFMODE_IMT;
            while (VIF1_STAT & kVIF1STAT_Busy) {
            }
            while ((GS_CSR & kGS_CSR_FIFO_MASK) != kGS_CSR_FIFO_EMPTY) {
            }
            D2_TADR = (int)mInFlightGif2;
            D2_CHCR = kCHCR_ChainToGif;
            mKickState = kKick_Phase2Sent;
            D1_TADR = (int)mInFlightVif2;
            D1_CHCR = kCHCR_ChainToVif1;
        }
        SignalSema(mQueueMutex);
    }
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", flipDisplayBuffers__15cPS2GraphicsManii);
#ifdef SKIP_ASM
static inline int clampInt(int value, int low, int high)
{
    return value < low ? low : (value > high ? high : value);
}

// A pixel's place in the GS's space, from the middle of the screen.
static inline int gsCoord(int pixels)
{
    return (pixels << 4) + 0x8000;
}

/**
 * Shows the frame that was drawn, and prepares the buffer for the next: clears it and sets the registers that stay the
 * same all frame.
 *
 * With the filter on the two buffers do not change places: the picture is copied from the one to the other, with the
 * brightness, the fade and the size of the display.
 *
 * @param en1        0: the screen stays black
 * @param waitVsync  nonzero: only at the next vertical blank
 */
void cPS2GraphicsMan::flipDisplayBuffers(int en1, int waitVsync)
{
    ulong* packet;
    int count;

    count = ++mCurrentFrameCount;
    if (mSkipNextPageFlip != 0) {
        mSkipNextPageFlip = 0;
    } else {
        if (mFilterEnabled == 0 && (count & 1) == 0) {
            mCurrentFrameBufferPage = mDisplayBufferPage;
            mDisplayBufferAddress = mDrawBufferPage;
        } else {
            mCurrentFrameBufferPage = mDrawBufferPage;
            mDisplayBufferAddress = mDisplayBufferPage;
        }
    }

    while (D1_CHCR & kCHCR_Start) {
    }
    while (D2_CHCR & kCHCR_Start) {
    }
    while (D8_CHCR & kCHCR_Start) {
    }
    while (VIF1_STAT & kVIF1STAT_Busy) {
    }
    while ((GS_CSR & kGS_CSR_FIFO_MASK) != kGS_CSR_FIFO_EMPTY) {
    }
    if (waitVsync != 0) {
        GS_CSR = kCSR_VSINT;
        while (!(GS_CSR & kCSR_VSINT)) {
        }
        GS_CSR;
    }

    {
        ulong pmode = (unsigned int)en1;
        GS_PMODE = pmode | ((ulong)1 << 5) | ((ulong)0xFF << 8);
    }
    GS_SMODE2 = (ulong)mInterlace | ((ulong)mFieldMode << 1);
    GS_DISPFB1 = (ulong)mDisplayBufferAddress | ((ulong)mDisplayBufferWidth << 9) | ((ulong)mDisplayFormat << 15);
    // DISPLAY1: where on the TV the picture starts, how much each pixel is widened, and the size.
    if (mDTV != 0) {
        int w = mDisplayWidth;
        int displayHeight = mDisplayHeight;
        GS_DISPLAY1 = (ulong)((int)(m_screenOffset[0] * 4.0f + -43.0f) + 344)
                      | ((ulong)((int)(12.0f - m_screenOffset[1] * 2.0f) + 35) << 12) | ((ulong)(1550 / w - 1) << 23)
                      | ((ulong)(w * (1550 / w) - 1) << 32) | ((ulong)(displayHeight - 1) << 44);
    } else {
        int fieldMul = 1;
        if (mInterlace != 0) {
            fieldMul = mFieldMode == kGS_FFMD_FRAME ? 2 : 1;
        }
        GS_DISPLAY1 = (ulong)(m_screenOffset[0] * 8.0f + 5.0f + 636.0f)
                      | ((ulong)(50.0f - m_screenOffset[1] * 2.0f) << 12) | ((ulong)mMagH << 23)
                      | ((ulong)mMagV << 27) | ((ulong)2560 << 32) | ((ulong)((mFBHeight - 1) * fieldMul) << 44);
    }
    GS_BGCOLOR = 0;

    packet = UNCACHED(flipPacketBuffer);

    if (mFilterEnabled != 0) {
        packet[0] = GIF_TAG(11, 0, 0, 0, kGIF_PACKED, 1);
        packet[1] = kGIF_AD;
        packet[2] = GS_FRAME(mDisplayBufferAddress, mDisplayBufferWidth, mDisplayFormat, 0xFF000000);
        packet[3] = kGS_FRAME_1;
        packet[4] = 0x61;               // bilinear
        packet[5] = kGS_TEX1_1;
        packet[6] = (ulong)(mCurrentFrameBufferPage << 5) | ((ulong)mFrameBufferWidth << 14)
                    | ((ulong)mCurrentFBFormat << 20) | ((ulong)10 << 26) | ((ulong)9 << 30);   // 1024 x 512
        packet[7] = kGS_TEX0_1;
        packet[8] = ((ulong)0x80 << 32) | 0x64;     // over black, by its alpha
        packet[9] = kGS_ALPHA_1;
        packet[10] = 5;                 // clamp both ways
        packet[11] = kGS_CLAMP_1;
        packet[12] = ((ulong)(mDisplayWidth - 1) << 16) | ((ulong)(mDisplayHeight - 1) << 48);
        packet[13] = kGS_SCISSOR_1;
        packet[14] = ((ulong)(mDisplayWidth - 1) << 16) | ((ulong)(mDisplayHeight - 1) << 48);
        packet[15] = kGS_SCISSOR_2;
        packet[16] = GS_XYOFFSET_CENTRED(mDisplayWidth, mDisplayHeight);
        packet[17] = kGS_XYOFFSET_1;
        packet[18] = (ulong)mCurrentZBufferPage | ((ulong)(mCurrentZBFormat - 0x30) << 24) | ((ulong)1 << 32);
        packet[19] = kGS_ZBUF_1;
        packet[20] = GS_TEST_DEPTH(kGS_ZTST_ALWAYS);
        packet[21] = kGS_TEST_1;
        packet[22] = 0;
        packet[23] = kGS_TEXFLUSH;
        {
            int blend = mScreenAlpha != kGSAlphaOne;
            packet[24] = GIF_TAG(1, 0, 0, 0, kGIF_REGLIST, 2);
            packet[25] = 0x10;          // PRIM RGBAQ
            packet[26] = ((ulong)blend << 6) | 0x11E;       // sprites, textured by UV
        }
        {
            int red = clampInt((int)((float)mBrightnessColour[0] * mScreenBrightness), 0, 255);
            int green = clampInt((int)((float)mBrightnessColour[1] * mScreenBrightness), 0, 255);
            int blue = clampInt((int)((float)mBrightnessColour[2] * mScreenBrightness), 0, 255);
            union {
                float f;
                int i;
            } q;
            q.f = 1.0f;
            packet[27] = GS_RGBAQ(red, green, blue, mScreenAlpha, q.i);
        }
        {
            // In sprites 32 pixels wide: one large one would be slower, for its texture does not fit the GS's cache.
            unsigned int w = mDisplayWidth;
            int stripW = 32;
            int n = w / stripW;
            int du = (mFBWidth / n) << 4;
            int x0 = gsCoord(-(w >> 1));
            int ybase = 0x8000 - ((mDisplayHeight >> 1) << 4);
            int y0;
            int uoff;
            int xoff;
            int yoff;
            int x;
            int stripU0;
            int stripU1;
            int stripV1;
            int y1;
            int i;
            if (mDTV != 0) {
                uoff = 8;
                xoff = 0;
                yoff = 0;
            } else {
                uoff = 0;
                xoff = -8;
                yoff = -8;
            }
            y0 = yoff + ybase;
            x = xoff + x0;
            stripV1 = ((mFBHeight - 1) << 4) + 8;
            y1 = y0 + ((mDisplayHeight - 1) << 4);
            stripU0 = uoff;
            stripU1 = stripU0 + du;
            packet[28] = GIF_TAG(n + 1, 0, 0, 0, kGIF_REGLIST, 4);
            packet[29] = 0x5353;        // UV XYZ2, UV XYZ2
            packet += 30;
            for (i = 0; i < n; i++) {
                packet[0] = (ulong)stripU0 | ((ulong)8 << 16);
                packet[1] = (ulong)x | ((ulong)y0 << 16);
                packet[2] = (ulong)stripU1 | ((ulong)stripV1 << 16);
                packet[3] = (ulong)(x + 0x200) | ((ulong)y1 << 16);
                x += 0x200;
                stripU0 += du;
                stripU1 += du;
                packet += 4;
            }
            // and the last line of the display
            packet[0] = (ulong)uoff | ((ulong)((mFBHeight << 4) - 8) << 16);
            packet[1] = (ulong)(unsigned int)gsCoord(-(mDisplayWidth >> 1))
                        | ((ulong)(((mDisplayHeight >> 1) << 4) + 0x7FE8) << 16) | ((ulong)0x8000 << 32);
            packet[2] = (ulong)(mFBWidth << 4) | ((ulong)((mFBHeight << 4) - 8) << 16);
            packet[3] = (ulong)(((mDisplayWidth >> 1) << 4) + 0x8000)
                        | ((ulong)(((mDisplayHeight >> 1) << 4) + 0x7FF8) << 16) | ((ulong)0x8000 << 32);
            packet += 4;
        }
    }

    packet[0] = GIF_TAG(16, 1, 0, 0, kGIF_PACKED, 1);
    packet[1] = kGIF_AD;
    packet[2] = (ulong)mCurrentFrameBufferPage | ((ulong)mFrameBufferWidth << 16) | ((ulong)mCurrentFBFormat << 24);
    packet[3] = kGS_FRAME_1;
    packet[4] = GS_FRAME(mCurrentFrameBufferPage, mFrameBufferWidth, mCurrentFBFormat, 0xFF000000);
    packet[5] = kGS_FRAME_2;
    packet[6] = (ulong)mCurrentZBufferPage | ((ulong)(mCurrentZBFormat - 0x30) << 24);
    packet[7] = kGS_ZBUF_1;
    packet[8] = (ulong)mCurrentZBufferPage | ((ulong)(mCurrentZBFormat - 0x30) << 24);
    packet[9] = kGS_ZBUF_2;
    packet[10] = GS_XYOFFSET_CENTRED(mFBWidth, mFBHeight);
    packet[11] = kGS_XYOFFSET_1;
    packet[12] = GS_XYOFFSET_CENTRED(mFBWidth, mFBHeight);
    packet[13] = kGS_XYOFFSET_2;
    packet[14] = 0;
    packet[15] = kGS_FBA_1;
    packet[16] = 0;
    packet[17] = kGS_FBA_2;
    packet[18] = ((ulong)0x80 << 32) | 0x80;
    packet[19] = kGS_TEXA;
    packet[20] = 1;
    packet[21] = kGS_PRMODECONT;
    packet[22] = 1;
    packet[23] = kGS_COLCLAMP;
    packet[24] = (unsigned int)mDither;
    packet[25] = kGS_DTHE;
    packet[26] = mDitherMatrix;
    packet[27] = kGS_DIMX;
    packet[28] = 0;
    packet[29] = kGS_PABE;
    packet[30] = 0;
    packet[31] = kGS_SCANMSK;
    packet[32] = 0;
    packet[33] = kGS_TEXFLUSH;
    packet += 34;
    {
        // Clears the frame and the depth, in sprites 32 pixels wide.
        unsigned int w = mFBWidth;
        unsigned int h = mFBHeight;
        int n = w >> 5;
        int top = 0x800 - (h >> 1);
        int x = (0x800 - (w >> 1)) << 4;
        int y0 = top << 4;
        int y1 = (h + top) << 4;
        packet[0] = GIF_TAG(n * 2 + 4, 1, 0, 0, kGIF_PACKED, 1);
        packet[1] = kGIF_AD;
        packet[2] = GS_TEST_DEPTH(kGS_ZTST_ALWAYS);
        packet[3] = kGS_TEST_1;
        packet[4] = 6;                  // sprites
        packet[5] = kGS_PRIM;
        packet[6] = (ulong)(mClearColour | 0x80000000) | ((ulong)kFloatOneBits << 32);
        packet[7] = kGS_RGBAQ;
        packet += 8;
        for (; n != 0; n--) {
            packet[0] = (ulong)x | ((ulong)y0 << 16);
            packet[1] = kGS_XYZ2;
            packet[2] = (ulong)(x + 0x200) | ((ulong)y1 << 16);
            packet[3] = kGS_XYZ2;
            x += 0x200;
            packet += 4;
        }
    }
    packet[0] = GS_TEST_DEPTH(kGS_ZTST_GEQUAL) | 0xAD;      // and an alpha over 10
    packet[1] = kGS_TEST_1;
    packet += 2;
    packet[0] = GIF_TAG(2, 1, 0, 0, kGIF_PACKED, 1);
    packet[1] = kGIF_AD;
    packet[2] = GS_SCISSOR(mScissor);
    packet[3] = kGS_SCISSOR_1;
    packet[4] = GS_SCISSOR(mScissor);
    packet[5] = kGS_SCISSOR_2;
    packet += 6;
    {
        unsigned int size = (char*)PHYSICAL(packet) - (char*)flipPacketBuffer;
#if EE_INLINE_ASM
        __asm__ __volatile__("sync.l"); // PORT: EE memory barrier before the DMA kick
#else
        PlatSyncMemory();
#endif /* EE_INLINE_ASM */
        dma_sendGifNormal((unsigned int)flipPacketBuffer, size >> 4, 6);
    }
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", uploadImageToDrawBuffer__15cPS2GraphicsManiiiii);
#ifdef SKIP_ASM
int cPS2GraphicsMan::uploadImageToDrawBuffer(int destX, int destY, int width, int height, int src)
{
    FlushCache(0);
    uploadImage(src, mCurrentFrameBufferPage << 5, width, height, mFBWidth, mCurrentFBFormat, destX, destY);
    return 1;
}
#endif
//100%
INCLUDE_ASM("render/ps2graphicsman", uploadImage__15cPS2GraphicsManiiiiiiii);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
// Copies an image into the GS's memory, in pieces small enough for one DMA tag each.
void cPS2GraphicsMan::uploadImage(int src, int dbp, int w, int height, int dbw, int psm, int dsax, int dsay)
{
    int rowBytes = 0;
    ulong* packet = (ulong*)0x70000000;
    ulong destination;
    int id = kDMATag_REF;

    switch (psm) {
    case kGS_PSMCT32:
        rowBytes = w << 2;
        break;
    case kGS_PSMCT24:
        rowBytes = w * 3;
        break;
    case kGS_PSMCT16:
    case kGS_PSMCT16S:
        rowBytes = w << 1;
        break;
    case kGS_PSMT8:
        rowBytes = w;
        break;
    case kGS_PSMT4:
        rowBytes = w >> 1;
        break;
    }

    while (D2_CHCR & kCHCR_Start) {
    }
    destination = ((ulong)dbp << 32) | ((ulong)(dbw >> 6) << 48) | ((ulong)psm << 56);

    do {
        int rows;
        int quads;
        ulong* dmaTag = packet + 16;
        rows = 0x7FFF0 / rowBytes;
        if (height < rows) {
            rows = height;
        }
        packet[0] = DMA_TAG(kDMATag_CNT, 7);
        packet[1] = 0;
        packet[2] = GIF_TAG(5, 0, 0, 0, kGIF_PACKED, 1);
        packet[3] = kGIF_AD;
        packet[4] = destination;
        packet[5] = kGS_BITBLTBUF;
        packet[6] = ((ulong)dsax << 32) | ((ulong)dsay << 48);
        packet[7] = kGS_TRXPOS;
        packet[9] = kGS_TRXREG;
        packet[10] = 0;
        packet[11] = kGS_TEXFLUSH;
        packet[12] = 0;
        packet[13] = kGS_TRXDIR;
        packet[8] = w | ((ulong)rows << 32);
        height -= rows;
        quads = (rowBytes * rows) >> 4;
        packet[14] = quads | 0x8000 | ((ulong)kGIF_IMAGE << 58);
        packet[15] = 0;
        ulong address = (ulong)src << 32;
        *dmaTag = quads | (height != 0 ? address | ((ulong)id << 28) : address);    // the last: REFE
        dsay += rows;
        packet[17] = 0;
        packet += 18;
        src += rowBytes * rows;
    } while (height != 0);

    dma_sendGifChain(0x70000000, 6);
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", clipLineSegment__15cPS2GraphicsManP9tBxVertexP8t4VectorPi);
#ifdef SKIP_ASM
// Moves vertex @p k to where it is cut off, @p t of the way from the first to the second.
static inline void clipVertex(tBxVertex* verts, int k, float t)
{
    verts[k].u = verts[0].u + t * (verts[1].u - verts[0].u);
    verts[k].v = verts[0].v + t * (verts[1].v - verts[0].v);
    verts[k].r = (int)((float)verts[0].r + t * (float)(verts[1].r - verts[0].r));
    verts[k].g = (int)((float)verts[0].g + t * (float)(verts[1].g - verts[0].g));
    verts[k].b = (int)((float)verts[0].b + t * (float)(verts[1].b - verts[0].b));
    verts[k].a = (int)((float)verts[0].a + t * (float)(verts[1].a - verts[0].a));
}

/**
 * Cuts a line off at the sides of the view, one side after the other: near, far, top, bottom, left, right.
 *
 * @param points  its two ends on the screen (w is 1 / the distance)
 * @param codes   which sides they are off (projOutCode)
 * @return false: nothing is left of it
 */
bool cPS2GraphicsMan::clipLineSegment(tBxVertex* verts, t4Vector* points, int* codes)
{
    int unionCodes = codes[0] | codes[1];

    if (unionCodes & kClip_Near) {
        float w0 = points[0].w;
        float plane = mClipMin.w;
        float frac = (w0 - plane) / (w0 - points[1].w);
        int k = (codes[0] & kClip_Near) == 0;
        float dx = frac * (points[0].x - points[1].x);
        float dy = frac * (points[0].y - points[1].y);
        float t = frac * points[1].w / plane;       // along the line itself, not its picture
        points[k].x = points[0].x - dx;
        points[k].y = points[0].y - dy;
        points[k].z = mClipMin.z;
        points[k].w = mClipMin.w;
        clipVertex(verts, k, t);
        codes[k] = 0;
        if (points[k].x < mClipMin.x) codes[k] |= kClip_Left;
        if (points[k].x > mClipMax.x) codes[k] |= kClip_Right;
        if (points[k].y < mClipMin.y) codes[k] |= kClip_Top;
        if (points[k].y > mClipMax.y) codes[k] |= kClip_Bottom;
        if (codes[0] & codes[1]) return false;
        unionCodes = codes[0] | codes[1];
    }
    if (unionCodes & kClip_Far) {
        float w0 = points[0].w;
        float plane = mClipMax.w;
        float frac = (w0 - plane) / (w0 - points[1].w);
        int k = (codes[0] & kClip_Far) == 0;
        float dx = frac * (points[0].x - points[1].x);
        float dy = frac * (points[0].y - points[1].y);
        float t = frac * points[1].w / plane;
        points[k].x = points[0].x - dx;
        points[k].y = points[0].y - dy;
        points[k].z = mClipMax.z;
        points[k].w = mClipMax.w;
        clipVertex(verts, k, t);
        codes[k] = 0;
        if (points[k].x < mClipMin.x) codes[k] |= kClip_Left;
        if (points[k].x > mClipMax.x) codes[k] |= kClip_Right;
        if (points[k].y < mClipMin.y) codes[k] |= kClip_Top;
        if (points[k].y > mClipMax.y) codes[k] |= kClip_Bottom;
        if (codes[0] & codes[1]) return false;
        unionCodes = codes[0] | codes[1];
    }
    if (unionCodes & kClip_Top) {
        float frac = (points[0].y - mClipMin.y) / (points[0].y - points[1].y);
        int k = (codes[0] & kClip_Top) == 0;
        float dx = frac * (points[0].x - points[1].x);
        float dz = frac * (points[0].z - points[1].z);
        float dw = frac * (points[0].w - points[1].w);
        points[k].x = points[0].x - dx;
        points[k].y = mClipMin.y;
        points[k].z = points[0].z - dz;
        points[k].w = points[0].w - dw;
        clipVertex(verts, k, frac);
        codes[k] = 0;
        if (points[k].x < mClipMin.x) codes[k] |= kClip_Left;
        if (points[k].x > mClipMax.x) codes[k] |= kClip_Right;
        if (codes[0] & codes[1]) return false;
        unionCodes = codes[0] | codes[1];
    }
    if (unionCodes & kClip_Bottom) {
        float frac = (points[0].y - mClipMax.y) / (points[0].y - points[1].y);
        int k = (codes[0] & kClip_Bottom) == 0;
        float dx = frac * (points[0].x - points[1].x);
        float dz = frac * (points[0].z - points[1].z);
        float dw = frac * (points[0].w - points[1].w);
        points[k].x = points[0].x - dx;
        points[k].y = mClipMax.y;
        points[k].z = points[0].z - dz;
        points[k].w = points[0].w - dw;
        clipVertex(verts, k, frac);
        codes[k] = 0;
        if (points[k].x < mClipMin.x) codes[k] |= kClip_Left;
        if (points[k].x > mClipMax.x) codes[k] |= kClip_Right;
        if (codes[0] & codes[1]) return false;
        unionCodes = codes[0] | codes[1];
    }
    if (unionCodes & kClip_Left) {
        float plane = mClipMin.x;
        float frac = (points[0].x - plane) / (points[0].x - points[1].x);
        int k = (codes[0] & kClip_Left) == 0;
        float dy = frac * (points[0].y - points[1].y);
        float dz = frac * (points[0].z - points[1].z);
        float dw = frac * (points[0].w - points[1].w);
        points[k].x = plane;
        points[k].y = points[0].y - dy;
        points[k].z = points[0].z - dz;
        points[k].w = points[0].w - dw;
        clipVertex(verts, k, frac);
        codes[k] = 0;
    }
    if (unionCodes & kClip_Right) {
        float plane = mClipMax.x;
        float frac = (points[0].x - plane) / (points[0].x - points[1].x);
        int k = (codes[0] & kClip_Right) == 0;
        float dy = frac * (points[0].y - points[1].y);
        float dz = frac * (points[0].z - points[1].z);
        float dw = frac * (points[0].w - points[1].w);
        points[k].x = plane;
        points[k].y = points[0].y - dy;
        points[k].z = points[0].z - dz;
        points[k].w = points[0].w - dw;
        clipVertex(verts, k, frac);
        codes[k] = 0;
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", __16cLineStripPacketPPUl);
#ifdef SKIP_ASM
cLineStripPacket::cLineStripPacket(ulong** where)
{
    mWhere = where;
    mCursor = UNCACHED(*where);
    mStart = 0;
    mStripTags = 0;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", closeStrip__16cLineStripPacket);
#ifdef SKIP_ASM
void cLineStripPacket::closeStrip()
{
    if (mNumVerts & 1) {
        *mCursor++ = 0;
    }
    mStripTags[0] = GIF_TAG(1, 0, 0, 0, kGIF_REGLIST, 1);
    mStripTags[1] = kGIF_PRIM;
    mStripTags[2] = 0x4A;           // a line strip, smooth and blended
    mStripTags[3] = 0;
    mStripTags[4] = GIF_TAG(mNumVerts, 1, 0, 0, kGIF_REGLIST, 3);
    mStripTags[5] = 0x521;          // RGBAQ ST XYZ2
    mStripTags += 6;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", _$_16cLineStripPacket);
#ifdef SKIP_ASM
// Submits the packet, if anything is in it.
cLineStripPacket::~cLineStripPacket()
{
    if (mStart != 0) {
        if (mStripTags != 0)
            closeStrip();
        int quads = (mCursor - mStart) / 2;
        mStart[0] = DMA_TAG(kDMATag_CNT, quads - 1);
        mStart[1] = 0;
        mStart[2] = 0;
        mStart[3] = VIF_PAIR(0, VIF_DIRECT((unsigned int)quads - 2));
        ulong* start = PHYSICAL(mStart);
        ulong* end = PHYSICAL(mCursor);
        mCursor = end;
        mStart = start;
        cGraphicsMan_TheGraphicsMan->AddDMAToWorld(start, end, false);
        mCursor += 2;
        *mWhere = mCursor;
    }
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", addVertex__16cLineStripPacketPC9tBxVertexPC8t4Vector);
#ifdef SKIP_ASM
void cLineStripPacket::addVertex(const tBxVertex* vertex, const t4Vector* screen)
{
    mCursor[0] = GS_RGBAQ(vertex->r, vertex->g, vertex->b, vertex->a, *(int*)&screen->w);
    union {
        float f;
        int i;
    } s, t;
    s.f = vertex->u * screen->w;
    t.f = vertex->v * screen->w;
    mCursor[1] = GS_ST(s.i, t.i);
    mCursor[2] = GS_XYZ((int)screen->x, (int)screen->y, (int)(screen->z * screen->w));
    mCursor += 3;
    mNumVerts++;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("render/ps2graphicsman", beginStrip__16cLineStripPacketPC9tBxVertexPC8t4Vector);
#ifdef SKIP_ASM
void cLineStripPacket::beginStrip(const tBxVertex* vertex, const t4Vector* screen)
{
    if (mStart == 0) {
        ulong* start = mCursor;
        mStart = start;
        mCursor = start + 4;
    } else if (mStripTags != 0) {
        closeStrip();
    }
    ulong* tags = mCursor;
    mNumVerts = 0;
    mStripTags = tags;
    mCursor = tags + 6;
    addVertex(vertex, screen);
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", __12cPS2GridMeshiiP15cPS2GraphicsManUi);
#ifdef SKIP_ASM
cPS2GridMesh::cPS2GridMesh(int width, int height, cPS2GraphicsMan* graphicsMan, unsigned int memType)
{
    int stripLen = width * 2;
    int numStrips = height - 1;
    m_iNumStrip = numStrips;
    m_iStripLen = stripLen;
    m_pGfxMan = graphicsMan;
    mScale = 20000.0f;
    mPosToShort = 32767.0f / 20000.0f;
    m_iWidth = width;
    m_iHeight = height;
    int size = splitIntoBatches(numStrips, stripLen);
    char* memory = (char*)operator_new(size * 2 + (m_iNumStrip << 5), "GridMeshMem", memType, 0);
    m_pMem = memory;
    if (memory == 0) {
        mbOK = 0;
    } else {
        char* rest = memory + size;
        int tableLen = m_iNumStrip;
        mPacketBuffer[1] = rest;
        rest += size;
        mStripTable[0] = (tGridMeshStrip*)rest;
        mbOK = 1;
        rest += tableLen * sizeof(tGridMeshStrip);
        mStripTable[1] = (tGridMeshStrip*)rest;
        mPacketBuffer[0] = memory;
        layOutPackets(tableLen, m_iStripLen, mStripTable[0], memory);
        layOutPackets(m_iNumStrip, m_iStripLen, mStripTable[1], mPacketBuffer[1]);
        m_bUpdate = 0;
        mScreenBuffer = -1;
    }
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", _$_9cGridMesh);
#ifdef SKIP_ASM
cGridMesh::~cGridMesh()
{
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("render/ps2graphicsman", _$_12cPS2GridMesh);
#ifdef SKIP_ASM
cPS2GridMesh::~cPS2GridMesh()
{
    if (m_pMem != 0) {
        cMemMan_free(m_pMem);
    }
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", Update__12cPS2GridMeshP8t3Vector);
#ifdef SKIP_ASM
// The Updates write into the buffer that is not on the screen. Strip i is between the rows i and i + 1 of the grid, its
// vertices from the one and the other in turn.
void cPS2GridMesh::Update(t3Vector* verts)
{
    int buffer = mScreenBuffer == 0;
    for (int i = 0; i < m_iNumStrip; i++) {
        int width = m_iWidth;
        tGridMeshStrip* strip = &mStripTable[buffer][i];
        int row = i * width;
        int nextRow = row + width;
        int k = 0;
        int j = 0;
        if (j < m_iWidth) {
            t3Vector* lower = &verts[nextRow];
            t3Vector* upper = &verts[row];
            do {
                storePosition(strip->mPositions, k, upper);
                storePosition(strip->mPositions, k + 1, lower);
                k += 2;
                upper++;
                lower++;
                j++;
            } while (j < m_iWidth);
        }
    }
    m_bUpdate = 1;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", Update__12cPS2GridMeshP8t2Vector);
#ifdef SKIP_ASM
void cPS2GridMesh::Update(t2Vector* uvs)
{
    int buffer = mScreenBuffer == 0;
    for (int i = 0; i < m_iNumStrip; i++) {
        int width = m_iWidth;
        tGridMeshStrip* strip = &mStripTable[buffer][i];
        int row = i * width;
        int nextRow = row + width;
        int k = 0;
        int j = 0;
        if (j < m_iWidth) {
            // (Integer sums: &uvs[row] swaps the operands.)
            t2Vector* lower = (t2Vector*)((nextRow << 3) + (int)uvs);
            t2Vector* upper = (t2Vector*)((row << 3) + (int)uvs);
            do {
                storeUV(strip->mUVs, k, &upper->x);
                storeUV(strip->mUVs, k + 1, &lower->x);
                k += 2;
                upper++;
                lower++;
                j++;
            } while (j < m_iWidth);
        }
    }
    m_bUpdate = 1;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", Update__12cPS2GridMeshP8t3VectorP5tARGB);
#ifdef SKIP_ASM
void cPS2GridMesh::Update(t3Vector* verts, tARGB* colours)
{
    int buffer = mScreenBuffer == 0;
    for (int i = 0; i < m_iNumStrip; i++) {
        tGridMeshStrip* strip = &mStripTable[buffer][i];
        int width = m_iWidth;
        int row = i * width;
        int nextRow = row + width;
        int k = 0;
        int j = 0;
        if (j < m_iWidth) {
            t3Vector* lower = &verts[nextRow];
            t3Vector* upper = &verts[row];
            tARGB* lowerColour = (tARGB*)((nextRow << 4) + (int)colours);
            tARGB* upperColour = (tARGB*)((row << 4) + (int)colours);
            do {
                storeColour(strip->mColours, k, &upperColour->A);
                storePosition(strip->mPositions, k, upper);
                storeColour(strip->mColours, k + 1, &lowerColour->A);
                storePosition(strip->mPositions, k + 1, lower);
                k += 2;
                upper++;
                upperColour++;
                lower++;
                lowerColour++;
                j++;
            } while (j < m_iWidth);
        }
    }
    m_bUpdate = 1;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", Update__12cPS2GridMeshPfN21);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// The first of these fills both buffers.
void cPS2GridMesh::Update(float* verts, float* colors, float* uvs)
{
    int first = 0;
    if (mScreenBuffer < 0) {
        mScreenBuffer = 0;
        first = 1;
    }
    int buffer = mScreenBuffer == 0;
    int i;
    for (i = 0; i < m_iNumStrip; i++) {
        tGridMeshStrip* strip = &mStripTable[buffer][i];
        int upper = i * m_iWidth;
        int lower = upper + m_iWidth;
        int k = 0;
        for (int j = 0; j < m_iWidth; j++) {
            storeUV(strip->mUVs, k, uvs + upper * 2);
            storeColour(strip->mColours, k, colors + upper * 4);
            storePosition(strip->mPositions, k, (t3Vector*)(verts + upper * 3));
            storeUV(strip->mUVs, k + 1, uvs + lower * 2);
            storeColour(strip->mColours, k + 1, colors + lower * 4);
            storePosition(strip->mPositions, k + 1, (t3Vector*)(verts + lower * 3));
            k += 2;
            upper++;
            lower++;
        }
    }
    if (first) {
        buffer = 0;
        for (i = 0; i < m_iNumStrip; i++) {
            tGridMeshStrip* strip = &mStripTable[buffer][i];
            int upper = i * m_iWidth;
            int lower = upper + m_iWidth;
            int k = 0;
            for (int j = 0; j < m_iWidth; j++) {
                storeUV(strip->mUVs, k, uvs + upper * 2);
                storeColour(strip->mColours, k, colors + upper * 4);
                storePosition(strip->mPositions, k, (t3Vector*)(verts + upper * 3));
                storeUV(strip->mUVs, k + 1, uvs + lower * 2);
                storeColour(strip->mColours, k + 1, colors + lower * 4);
                storePosition(strip->mPositions, k + 1, (t3Vector*)(verts + lower * 3));
                k += 2;
                upper++;
                lower++;
            }
        }
    }
    m_bUpdate = 1;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", storePosition__12cPS2GridMeshPsiP8t3Vector);
#ifdef SKIP_ASM
void cPS2GridMesh::storePosition(short* out, int i, t3Vector* src)
{
    float scale = mPosToShort;
    t3Vector scaled;
    scaled.x = src->x * scale;
    scaled.y = src->y * scale;
    scaled.z = src->z * scale;
    int j = i * 3;
    out[j] = (short)scaled.x;
    out[j + 1] = (short)scaled.y;
    out[j + 2] = (short)scaled.z;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", storeColour__12cPS2GridMeshPUsiPCf);
#ifdef SKIP_ASM
static inline float clampFloat(float x, float low, float high)
{
    if (x >= low) {
        return MinOf(x, high);
    }
    return low;
}

// @p colour: alpha, red, green, blue. Five bits each, and one for any alpha at all.
void cPS2GridMesh::storeColour(unsigned short* buf, int idx, const float* colour)
{
    unsigned char red = (int)(clampFloat(colour[1], 0.0f, 1.0f) * 32.0f);
    unsigned char green = (int)(clampFloat(colour[2], 0.0f, 1.0f) * 32.0f);
    unsigned char blue = (int)(clampFloat(colour[3], 0.0f, 1.0f) * 32.0f);
    unsigned char alpha = (int)(clampFloat(colour[0], 0.0f, 1.0f) * 32.0f);
    if (red > 31) red = 31;
    if (green > 31) green = 31;
    if (blue > 31) blue = 31;
    if (alpha > 0) alpha = 1;
    buf[idx] = (alpha << 15) | (blue << 10) | (green << 5) | red;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", storeUV__12cPS2GridMeshP8sShortUViPf);
#ifdef SKIP_ASM
void cPS2GridMesh::storeUV(sShortUV* dst, int idx, float* src)
{
    dst[idx].u = (short)(src[0] * 4096.0f);
    dst[idx].v = (short)(src[1] * 4096.0f);
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", Render__12cPS2GridMeshPC8t4MatrixPC20tMaterialBlockRecordT1);
#ifdef SKIP_ASM
void cPS2GridMesh::Render(const t4Matrix* meshMatrix, const tMaterialBlockRecord* materialBlock,
                          const t4Matrix* texMatrix)
{
    Render(meshMatrix, materialBlock->GetMaterialRecordList()[0]->m_sTexture, texMatrix);
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", Render__12cPS2GridMeshPC8t4MatrixiT1);
#ifdef SKIP_ASM
static inline tRenderMatrix scaleRows(const t4Matrix& m, const t4Vector& scale)
{
    tRenderMatrix scaled;
#if EE_INLINE_ASM
    __asm__ __volatile__(
        "lqc2      $vf1, 0x0(%2)\n"
        "lqc2      $vf4, 0x0(%1)\n"
        "lqc2      $vf5, 0x10(%1)\n"
        "lqc2      $vf6, 0x20(%1)\n"
        "lqc2      $vf7, 0x30(%1)\n"
        "vmulx.xyzw $vf8, $vf4, $vf1x\n"
        "vmuly.xyzw $vf9, $vf5, $vf1y\n"
        "vmulz.xyzw $vf10, $vf6, $vf1z\n"
        "vmulw.xyzw $vf11, $vf7, $vf1w\n"
        "sqc2      $vf8, 0x0(%0)\n"
        "sqc2      $vf9, 0x10(%0)\n"
        "sqc2      $vf10, 0x20(%0)\n"
        "sqc2      $vf11, 0x30(%0)\n"
        :
        : "r"(&scaled), "r"(&m), "r"(&scale)
        : "memory");
#else
    for (int i = 0; i < 4; i++) {
        scaled.row[i].x = m.row[i].x * scale[i];
        scaled.row[i].y = m.row[i].y * scale[i];
        scaled.row[i].z = m.row[i].z * scale[i];
        scaled.row[i].w = m.row[i].w * scale[i];
    }
#endif /* EE_INLINE_ASM */
    return scaled;
}

// Calls the packets of the buffer filled last.
void cPS2GridMesh::Render(const t4Matrix* meshMatrix, int texId, const t4Matrix* texMatrix)
{
    if (m_bUpdate) {
        m_bUpdate = 0;
        mScreenBuffer = (mScreenBuffer + 1) & 1;
    }
    m_pGfxMan->updateNetMat();
    m_pGfxMan->SetVifCodeState(kVifCode_Models);
    m_pGfxMan->SetDmaDataPtr(0);
    m_pGfxMan->m_pCurrentDrawState->m_textureState.m_texid[0] = texId;
    ulong* end = m_pGfxMan->mVifCursor;
    tRenderMatrix matrix = *meshMatrix;
    float range = mScale;
    t4Vector scale;
    scale.x = range;
    scale.y = range;
    scale.z = range;
    scale.w = 1.0f;
    tRenderMatrix scaledMatrix = scaleRows(*meshMatrix, scale);
    ulong* packet = SPRMan->claimBuffer(end, -1, 0);
    vif_appendObjectConstants(m_pGfxMan, &scaledMatrix, &matrix, &scale, texMatrix, 0, texMatrix ? 34 : 32, &packet);
    packet[0] = DMA_CALL(mPacketBuffer[mScreenBuffer]);
    packet[1] = 0;
    packet += 2;
    end = SPRMan->flushBufferTo(packet, 4);
    ulong* start = m_pGfxMan->mVifCursor;
    m_pGfxMan->AddDMAToWorld(start, end, false);
    m_pGfxMan->mVifCursor = end + 2;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", splitIntoBatches__12cPS2GridMeshii);
#ifdef SKIP_ASM
// FAKEMATCH: stand-in locals `hdrNext = 2` / `hdrFirst = 0x1D` set the hoisted constants' allocation order; plain literals 99.89%. Byte-identical and behaves like the plain form; landed marked under the 2026-11-14
// ruling (portable, behaviour-preserving steering only); replace it when an honest spelling matches.
#define QUADWORDS(bytes) (((bytes) & 15 ? 1 : 0) + (bytes) / 16)

/**
 * Shares the strips out into batches that fit VU1's memory (under 219 quadwords: a header, and for each strip its
 * length and its vertices, three each).
 *
 * @return the size of a buffer for their packets, in bytes
 */
int cPS2GridMesh::splitIntoBatches(int numStrips, int stripLen)
{
    int stripSize = stripLen * 3 + 1;
    int hdrNext = 2;
    int hdrFirst = 29;
    mNumBatches = 0;
    mBatches[0].mNumStrips = 0;
    mBatches[0].mNumVerts = 0;
    do {
        if (mNumBatches == 0) {
            mBatches[mNumBatches].mSize = hdrFirst;
        } else {
            mBatches[mNumBatches].mSize = hdrNext;
        }
        mBatches[mNumBatches].mSize += mBatches[mNumBatches].mNumStrips;
        mBatches[mNumBatches].mSize += mBatches[mNumBatches].mNumVerts * 3;
        int size = mBatches[mNumBatches].mSize + stripSize;
        if (size < 219) {
            mBatches[mNumBatches].mSize = size;
            numStrips--;
            mBatches[mNumBatches].mNumStrips++;
            mBatches[mNumBatches].mNumVerts += stripLen;
            if (numStrips == 0) {
                mNumBatches++;
            }
        } else {
            mNumBatches++;
            mBatches[mNumBatches].mNumStrips = 0;
            mBatches[mNumBatches].mNumVerts = 0;
        }
    } while (numStrips > 0);
    mPacketQuadwords = 1;
    for (int i = 0; i < mNumBatches; i++) {
        int quads = 6;
        quads += QUADWORDS(mBatches[i].mNumStrips * 2);     // the lengths
        quads += 1;
        quads += QUADWORDS(mBatches[i].mNumVerts * 4);      // the texture coordinates
        quads += 1;
        quads += QUADWORDS(mBatches[i].mNumVerts * 2);      // the colours
        quads += 1;
        quads += QUADWORDS(mBatches[i].mNumVerts * 6);      // the positions
        quads += 1;
        mPacketQuadwords += quads;
    }
    mPacketQuadwords += 2;
    return mPacketQuadwords << 4;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", layOutPackets__12cPS2GridMeshiiP14tGridMeshStripPc);
#ifdef SKIP_ASM
static inline ulong unpackTo(int address, int numFlags, int command)
{
    return (ulong)(address | numFlags | (command << 24)) << 32;
}

// (The same as QUADWORDS, in the other order.)
#define QUADWORDS_OF(bytes) ((bytes) / 16 + (((bytes) & 0xF) != 0))

/**
 * Writes one buffer's packets, all but the vertices: the Updates put those in, where @p strips says. They are sent in
 * 16 bits a number (the colour in 16 in all), and the program makes strips of a batch by their lengths.
 */
void cPS2GridMesh::layOutPackets(int numStrips, int stripLen, tGridMeshStrip* strips, char* buffer)
{
    ulong* packet = (ulong*)buffer;
    unsigned int firstProgram = (unsigned int)D_2320 >> 3;
    unsigned int nextProgram = (unsigned int)D_2358 >> 3;
    MEM_fill(packet, 0, mPacketQuadwords << 4);
    packet[0] = DMA_TAG(kDMATag_CNT, mPacketQuadwords - 3);
    packet[1] = 0;
    packet += 2;
    int prim = 0xB9;        // PRIM 0x5C with the bit that says there is one
    ulong numRegisters = 3;
    ulong registers = 0x412;    // ST RGBAQ XYZF2
    int strip = 0;
    for (int i = 0; i < mNumBatches; i++) {
        int base = 0x1B;    // the first batch comes behind the object's constants
        if (i != 0) {
            base = 0;
        }
        packet[0] = VIF_PAIR(VIF_PACK_EVENLY, VIF_CODE(kVIF_STMOD, 0, 0));
        packet[1] = VIF_PAIR(0, VIF_CODE(kVIF_STROW, 0, 0));    // 1 for what the vertices leave out
        packet[2] = VIF_PAIR(kFloatOneBits, kFloatOneBits);
        packet[3] = VIF_PAIR(kFloatOneBits, kFloatOneBits);
        packet += 4;
        packet[0] = VIF_PAIR(0, VIF_CODE(kVIF_ITOP, 0, 0));
        packet[1] = (ulong)(unsigned int)(base | VIF_UNPACK_QUADS(2, VIF_DOUBLE_BUFFER)) << 32;
        packet[2] = mBatches[i].mNumVerts | 0x8000 | ((ulong)prim << 46) | (numRegisters << 60);
        packet[3] = registers;
        packet[4] = mBatches[i].mNumStrips;
        packet[5] = mBatches[i].mNumVerts;
        packet[6] = 0;
        packet[7] = unpackTo(base + 2, (mBatches[i].mNumStrips << 16) | VIF_DOUBLE_BUFFER,
                             kVIF_UNPACK | kVIF_UNPACK_V2_8);
        packet += 8;
        short* lengths = (short*)packet;
        for (int j = 0; j < mBatches[i].mNumStrips; j++) {
            *lengths++ = stripLen;
        }
        packet += QUADWORDS_OF(mBatches[i].mNumStrips * 2) * 2;
        int header = mBatches[i].mNumStrips + 2;
        int positionAddr = base + header;
        int uvAddr = positionAddr + mBatches[i].mNumVerts;
        int colourAddr = uvAddr + mBatches[i].mNumVerts;
        packet[0] = VIF_PAIR(VIF_CODE(kVIF_STMASK, 0, 0), VIF_MASK_ZW_FROM_ROW);
        packet[1] = unpackTo(uvAddr, (mBatches[i].mNumVerts << 16) | VIF_DOUBLE_BUFFER,
                             kVIF_UNPACK | 0x10 | kVIF_UNPACK_V2_16);
        packet += 2;
        char* uvs = (char*)packet;
        packet += QUADWORDS_OF(mBatches[i].mNumVerts * 4) * 2;
        packet[0] = VIF_PAIR(VIF_CODE(kVIF_STMASK, 0, 0), VIF_MASK_W_FROM_ROW);
        packet[1] = unpackTo(positionAddr, (mBatches[i].mNumVerts << 16) | VIF_DOUBLE_BUFFER,
                             kVIF_UNPACK | 0x10 | kVIF_UNPACK_V3_16);
        packet += 2;
        char* positions = (char*)packet;
        packet += QUADWORDS_OF(mBatches[i].mNumVerts * 6) * 2;
        packet[0] = VIF_PAIR(0, VIF_PACK_EVENLY);
        packet[1] = unpackTo(colourAddr, (mBatches[i].mNumVerts << 16) | VIF_DOUBLE_BUFFER,
                             kVIF_UNPACK | kVIF_UNPACK_V4_5);
        packet += 2;
        char* colours = (char*)packet;
        packet += QUADWORDS_OF(mBatches[i].mNumVerts * 2) * 2;
        if (i == 0) {
            packet[0] = 0;
            packet[1] = VIF_PAIR(0, VIF_START(firstProgram));
            packet += 2;
        } else {
            packet[0] = 0;
            packet[1] = VIF_PAIR(0, VIF_START(nextProgram));
            packet += 2;
        }
        for (int j = 0; j < mBatches[i].mNumStrips; j++) {
            strips[strip].mNumVerts = stripLen;
            strips[strip].mPositions = (short*)(positions + j * stripLen * 6);
            strips[strip].mUVs = (sShortUV*)(uvs + j * stripLen * 4);
            strips[strip].mColours = (unsigned short*)(colours + j * stripLen * 2);
            strip++;
        }
    }
    packet[0] = DMA_TAG(kDMATag_RET, 1);
    packet[1] = 0;
    packet[2] = 0;
    packet[3] = VIF_PAIR(0, VIF_PACK_EVENLY);
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", list_pushFront);
#ifdef SKIP_ASM
// (Nothing uses these two. cGarbageMan has its link at 0, not at 8.)
struct tListNode {
    int unk_0;                      // 0x0
    sVEntry<void(void*, int)>* mVtable; // 0x4
    tListNode* mNext;               // 0x8
};

extern "C" void list_pushFront(tListNode* node, tListNode** head)
{
    node->mNext = *head;
    *head = node;
}
#endif
//100%
INCLUDE_ASM("render/ps2graphicsman", list_deleteAll);
#ifdef SKIP_ASM
extern "C" void list_deleteAll(tListNode* head)
{
    tListNode* node = head;
    if (node != 0) {
        do {
            tListNode* next = node->mNext;
            if (node != 0) {
                sVEntry<void(void*, int)>* vtable = node->mVtable;
                vtable[1].fn(vthis(node, vtable[1]), 3);
            }
            node = next;
        } while (node != 0);
    }
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", UpdateFullScreenEffects__15cPS2GraphicsMani);
#ifdef SKIP_ASM
void cPS2GraphicsMan::UpdateFullScreenEffects(int view)
{
    copyDepthFog(view);
    copyScreenTint(view);
    copyLightGlow(view);
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", RenderFullScreenEffects__15cPS2GraphicsMani);
#ifdef SKIP_ASM
// Notes what the full-screen effects need of a view; the defer manager's buildDmaChains draws them.
void cPS2GraphicsMan::RenderFullScreenEffects(int i)
{
    Mat4CopyVolatile(&mViewScreenMatrix[i], &mScreenMatrix);
    mViewScissor[i] = mScissor;
    mNumViews = i + 1;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", SetLensFXCallBack__15cPS2GraphicsManPvT1);
#ifdef SKIP_ASM
void cPS2GraphicsMan::SetLensFXCallBack(void* callback, void* callbackArg)
{
    mPhase2Callback = (void (*)(void*))callback;
    mPhase2CallbackArg = callbackArg;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", ResolveCharModel__15cPS2GraphicsManP15tMdfModelHeaderPcPiRiP17tMdfBlendedMatrixPf);
#ifdef SKIP_ASM
/**
 * Makes a character's part ready to draw, once its data is in memory: offsets become pointers, texture names their ids,
 * a bone's number within the part its number in the whole skeleton.
 *
 * Each vertex is skinned with one of a list of blended matrices. The parts of a character share one list, so that what
 * two of them have in common is worked out once a frame.
 *
 * @param partBoneOffset  the number of each part's first bone
 * @param numBlendedMats  how long the shared list is; it grows
 */
void cPS2GraphicsMan::ResolveCharModel(tMdfModelHeader* inModel, char* modelData, int* partBoneOffset,
                                       int& numBlendedMats, tMdfBlendedMatrix* blendedMats, float* morphWeights)
{
    inModel->mBlendedMatrices = (tMdfBlendedMatrix*)(modelData + inModel->mOffsetBlendedMatrices);
    inModel->mMatrixBlocks = (tMpfMatrixBlock*)(modelData + inModel->mOffsetMatrixBlocks);
    char* bones = modelData + inModel->mOffsetBones;
    tMdfMesh* meshes = (tMdfMesh*)(modelData + inModel->mOffsetMeshes);
    inModel->mMorphWeights = morphWeights;
    for (int i = 0; i < inModel->mNumMatrixBlocks; i++)
        inModel->mMatrixBlocks[i].mMatrixIds = (int*)(modelData + (int)inModel->mMatrixBlocks[i].mMatrixIds);
    for (int i = 0; i < inModel->mNumMeshes; i++) {
        meshes[i].mBatches = (tMpfBatch*)(modelData + (int)meshes[i].mBatches);
        for (int j = 0; j < meshes[i].mNumBatches; j++) {
            meshes[i].mBatches[j].mPackets = (tMpfPacket*)(modelData + (int)meshes[i].mBatches[j].mPackets);
            for (int k = 0; k < meshes[i].mBatches[j].mNumPackets; k++) {
                meshes[i].mBatches[j].mPackets[k].mPacket =
                    modelData + (int)meshes[i].mBatches[j].mPackets[k].mPacket;
                // an offset from the packet
                meshes[i].mBatches[j].mPackets[k].mMorphs =
                    (unsigned short*)((int)meshes[i].mBatches[j].mPackets[k].mMorphs
                                      + (int)meshes[i].mBatches[j].mPackets[k].mPacket);
            }
        }
        tMdfMaterial* material = (tMdfMaterial*)modelData + meshes[i].mTexture;
        char* texture = material->mTexture;
        char* environment = material->mEnvironment;
        if (material->mEnvironment[0])
            meshes[i].mGloss = (int)(material->mGloss * 128.0f);
        else
            meshes[i].mGloss = 0;
        if (strncmp(texture, "alph", 4) == 0 || (texture[0] == 'e' && texture[1] == 'a'))
            meshes[i].mFlags |= tMdfMesh::kTransparent;
        int map = 0;
        if (environment[0] != 0) {
            if (environment[0] == 'e' && environment[1] == 'n' && environment[2] == 'v') {
                unsigned char digit = environment[3];
                if ((unsigned)(digit - '0') < 10)
                    map = (char)digit - '0';
            }
        }
        meshes[i].mTexture = GetTextureID(texture);
        meshes[i].mEnvironment = map;
    }
    for (int i = 0; i < inModel->mNumBones; i++) {
        tMdfBone* bone = (tMdfBone*)(bones + i * sizeof(tMdfBone));
        if (bone->mParentId >= 0)
            bone->mParentId = partBoneOffset[bone->mParentPartId] + bone->mParentId;
    }
    for (int i = 0; i < inModel->mNumBlendedMatrices; i++) {
        tMdfBlendedMatrix* blended = &inModel->mBlendedMatrices[i];
        blended->m_matrixList = (tMdfBlendedMatrixComponent*)(modelData + (int)blended->m_matrixList);
        for (int j = 0; j < blended->m_iNumMatrices; j++)
            blended->m_matrixList[j].m_iMatrixId += partBoneOffset[blended->m_matrixList[j].m_iPartId];
        AddBlendedMatrix(blended);
        for (int k = 0;; k++) {
            if (k == numBlendedMats) {
                blendedMats[numBlendedMats].m_iNumMatrices = blended->m_iNumMatrices;
                blendedMats[numBlendedMats].m_matrixList = blended->m_matrixList;
                blendedMats[numBlendedMats].m_iMatrixId = numBlendedMats;
                blended->m_iMatrixId = numBlendedMats;
                numBlendedMats++;
                goto next;
            }
            if (areBlendedMatricesEqual(blended, &blendedMats[k], 0, 0, 0)) {
                blended->m_iMatrixId = k;
                goto next;
            }
        }
    next:;
    }
    for (int i = 0; i < inModel->mNumMatrixBlocks; i++) {
        tMpfMatrixBlock* block = &inModel->mMatrixBlocks[i];
        for (int j = 0; j < block->mNumMatrices; j++)
            block->mMatrixIds[j] = inModel->mBlendedMatrices[block->mMatrixIds[j]].m_iMatrixId;
    }
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", GenerateBlendedMatrices__15cPS2GraphicsManPC8t4MatrixPiPC17tMdfBlendedMatrixiP8t4Matrix);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
#if EE_INLINE_ASM
// These four work on one sum in the vector unit's registers, vf1 to vf4 its rows and I the weights' scale.
static inline void setWeightScale(int bits)
{
    __asm__ volatile("ctc2.ni    %0, $vi21\n" : : "r"(bits) : "$21");
}

static inline void blendFirst(const t4Matrix* m, int weight)
{
    __asm__ volatile(
        "qmtc2.ni   %4, $vf5\n"
        "vitof0.x   $vf5, $vf5\n"
        "lqc2       $vf1, %0\n"
        "lqc2       $vf2, %1\n"
        "vmuli.x    $vf5, $vf5, I\n"
        "lqc2       $vf3, %2\n"
        "lqc2       $vf4, %3\n"
        "vmulx.xyzw $vf1, $vf1, $vf5x\n"
        "vmulx.xyzw $vf2, $vf2, $vf5x\n"
        "vmulx.xyzw $vf3, $vf3, $vf5x\n"
        "vmulx.xyzw $vf4, $vf4, $vf5x\n"
        : : "m"(m->row[0]), "m"(m->row[1]), "m"(m->row[2]), "m"(m->row[3]), "r"(weight));
}

static inline void blendNext(const t4Matrix* m, int weight)
{
    __asm__ volatile(
        "qmtc2.ni   %4, $vf5\n"
        "vitof0.x   $vf5, $vf5\n"
        "lqc2       $vf6, %0\n"
        "lqc2       $vf7, %1\n"
        "vmuli.x    $vf5, $vf5, I\n"
        "lqc2       $vf8, %2\n"
        "lqc2       $vf9, %3\n"
        "vmulaw.xyzw ACC, $vf1, $vf0w\n"
        "vmaddx.xyzw $vf1, $vf6, $vf5x\n"
        "vmulaw.xyzw ACC, $vf2, $vf0w\n"
        "vmaddx.xyzw $vf2, $vf7, $vf5x\n"
        "vmulaw.xyzw ACC, $vf3, $vf0w\n"
        "vmaddx.xyzw $vf3, $vf8, $vf5x\n"
        "vmulaw.xyzw ACC, $vf4, $vf0w\n"
        "vmaddx.xyzw $vf4, $vf9, $vf5x\n"
        : : "m"(m->row[0]), "m"(m->row[1]), "m"(m->row[2]), "m"(m->row[3]), "r"(weight));
}

static inline void storeBlended(t4Matrix* m)
{
    __asm__ volatile(
        "sqc2       $vf1, %0\n"
        "sqc2       $vf2, %1\n"
        "sqc2       $vf3, %2\n"
        "sqc2       $vf4, %3\n"
        : "=m"(m->row[0]), "=m"(m->row[1]), "=m"(m->row[2]), "=m"(m->row[3]));
}
#endif /* EE_INLINE_ASM */

/**
 * Works out the blended matrices of a character's pose: each a sum of its bones' matrices, by weights in hundredths.
 *
 * @param blendedmatlist  where to put them, 0 for the scratchpad (where DrawCharModel takes them from)
 */
void cPS2GraphicsMan::GenerateBlendedMatrices(const t4Matrix* matlist, int* partBoneOffsets,
                                              const tMdfBlendedMatrix* blendedMatrixTranslationTable, int n,
                                              t4Matrix* blendedmatlist)
{
    t4Matrix* out = blendedmatlist;
    if (out == 0) {
        out = (t4Matrix*)mpScratchpad;
    }
#if EE_INLINE_ASM
    setWeightScale(0x3C23D70A);     // 0.01
    int i;
    for (i = 0; i < n; i++) {
        t4Matrix* to = out++;
        const tMdfBlendedMatrix* blended = &blendedMatrixTranslationTable[i];
        const tMdfBlendedMatrixComponent* component = blended->m_matrixList;
        const t4Matrix* bone = &matlist[component->m_iMatrixId];
        blendFirst(bone, component->m_iWeight);
        int count = blended->m_iNumMatrices;
        component++;
        int k;
        for (k = 1; k < count; k++) {
            const t4Matrix* nextBone = &matlist[component->m_iMatrixId];
            blendNext(nextBone, component->m_iWeight);
            component++;
        }
        storeBlended(to);
    }
#else
    const float weightScale = 0.01f;
    for (int i = 0; i < n; i++) {
        const tMdfBlendedMatrix* blended = &blendedMatrixTranslationTable[i];
        const tMdfBlendedMatrixComponent* component = blended->m_matrixList;
        t4Matrix sum;
        float* to = &sum.row[0].x;
        const float* bone = &matlist[component->m_iMatrixId].row[0].x;
        float weight = (float)component->m_iWeight * weightScale;
        for (int j = 0; j < 16; j++) {
            to[j] = bone[j] * weight;
        }
        for (int k = 1; k < blended->m_iNumMatrices; k++) {
            component++;
            bone = &matlist[component->m_iMatrixId].row[0].x;
            weight = (float)component->m_iWeight * weightScale;
            for (int j = 0; j < 16; j++) {
                to[j] += bone[j] * weight;
            }
        }
        *out++ = sum;
    }
#endif /* EE_INLINE_ASM */
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", update__15cPS2GraphicsMan);
#ifdef SKIP_ASM
void cPS2GraphicsMan::update()
{
    cGraphicsMan::update();
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", drawTrailRibbons__15cPS2GraphicsManP15BoardTrailInfoTiiiiff);
#ifdef SKIP_ASM
// A ribbon between two of its rings for each trail, all as visible as each other.
void cPS2GraphicsMan::drawTrailRibbons(BoardTrailInfoT* strips, int n, int firstRing, int secondRing,
                                       int textured, float alphaScale, float alphaStep)
{
    for (; n > 0; n--, strips++) {
        if (strips->stripLength >= 2) {
            sendTrailRibbon(strips->verts, strips->startIndex, strips->stripLength, firstRing, secondRing, textured,
                            alphaScale, alphaStep);
        }
    }
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", drawTrailRibbonsOwnAlpha__15cPS2GraphicsManP15BoardTrailInfoTiiii);
#ifdef SKIP_ASM
// The same as visible as the trail itself, which fades out along its length.
void cPS2GraphicsMan::drawTrailRibbonsOwnAlpha(BoardTrailInfoT* strips, int n, int firstRing, int secondRing,
                                               int textured)
{
    for (; n > 0; n--, strips++) {
        if (strips->stripLength >= 2) {
            sendTrailRibbon(strips->verts, strips->startIndex, strips->stripLength, firstRing, secondRing, textured,
                            strips->alphaMultiplier, strips->alphaDelta);
        }
    }
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", RenderMultipleBoardTrails__15cPS2GraphicsManP15BoardTrailInfoTi);
#ifdef SKIP_ASM
// (As plain ints gcc reads them before what stands above is stored; retail does not.)
struct tTrailOption {
    int mValue;
};
extern tTrailOption cBoardTrail_m_Texture;          // an index into _EffectTexMap
extern tTrailOption cBoardTrail_m_DrawFixupLayer;

/**
 * Draws the board trails: ribbons between the rings of a trail's vertices, 0 and 1 the groove, 2 to 5 its banks. Where
 * trails cross or fold over themselves each pixel must be drawn once, so the groove is first marked in the frame
 * buffer's alpha bit, and the textured passes test it.
 */
void cPS2GraphicsMan::RenderMultipleBoardTrails(BoardTrailInfoT* strips, int n)
{
    SetDefaultDrawState();
    SetDrawLayer(GM_DRAWLAYER_TRAIL);
    SetVifCodeState(kVifCode_Models);
    SetDmaDataPtr(0);
    updateNetMat();
    SetDepthMask(1);
    SetPixelTest(GM_DEPTH_ALWAYS, GM_ATEST_NONE, 0);
    SetBlendMode(GM_SRCxSRC_ALPHA__DSTxONE_MINUS_SRC_ALPHA, 0);
    SetTexture(_EffectTexMap[cBoardTrail_m_Texture.mValue], 0);

    int width = GetScreenWidth();
    cPS2DMABuffer* packet = (cPS2DMABuffer*)cPS2ScratchPad::freeSpace;
    unsigned int frame = mCurrentFrameBufferPage;
    unsigned int depth = mCurrentZBufferPage;
    ulong* start = mVifCursor;
    MEM_fill(packet, 0, sizeof(cPS2DMABuffer));

    // Clear the marks: write alpha only, whatever the depth.
    packet->beginPacket(mVifCursor);
    packet->beginRegisters();
    packet->addRegister(GS_FRAME(frame, width / 64, kGS_PSMCT32, 0xFFFFFF), kGS_FRAME_1);
    packet->addRegister(GS_ZBUF(depth, kGS_PSMZ24, 1), kGS_ZBUF_1);
    packet->addRegister(GS_TEST_DEPTH(kGS_ZTST_ALWAYS), kGS_TEST_1);
    packet->endRegisters();
    packet->beginUnpack(4);
    packet->addQuad(mGuardScale);
    packet->addQuad(mGuardOffset);
    packet->endUnpack();
    mVifCursor = packet->endPacket();
    drawTrailRibbons(strips, n, 0, 1, 0, 0.0f, 0.0f);

    // Mark the grooves where the snow is not hidden (FBA sets the bit).
    packet->beginPacket(mVifCursor);
    packet->addFlush();
    packet->beginRegisters();
    packet->addRegister(GS_TEST_DEPTH(kGS_ZTST_GEQUAL), kGS_TEST_1);
    packet->addRegister(1, kGS_FBA_1);
    packet->endRegisters();
    mVifCursor = packet->endPacket();
    drawTrailRibbons(strips, n, 0, 1, 0, 0.0f, 0.0f);

    // Push the depth of the marked pixels to the back, so that the banks behind them show.
    packet->beginPacket(mVifCursor);
    packet->addFlush();
    packet->beginRegisters();
    packet->addRegister(GS_ZBUF(depth, kGS_PSMZ24, 0), kGS_ZBUF_1);
    packet->addRegister(GS_TEST_MARKED(kGS_ZTST_ALWAYS), kGS_TEST_1);
    packet->addRegister(0, kGS_FBA_1);
    packet->endRegisters();
    packet->beginUnpack(4);
    {
        t4Vector scale;
        t4Vector offset;
        scale.x = mGuardScale.x;
        scale.y = mGuardScale.y;
        scale.z = 0.0f;
        scale.w = mGuardScale.w;
        offset.x = mGuardOffset.x;
        offset.y = mGuardOffset.y;
        offset.z = 0.0f;
        offset.w = mGuardOffset.w;
        packet->addQuad(scale);
        packet->addQuad(offset);
    }
    packet->endUnpack();
    mVifCursor = packet->endPacket();
    drawTrailRibbons(strips, n, 0, 1, 0, 0.0f, 0.0f);

    // The banks, in colour.
    packet->beginPacket(mVifCursor);
    packet->addFlush();
    packet->beginRegisters();
    packet->addRegister(GS_FRAME(frame, width / 64, kGS_PSMCT32, 0), kGS_FRAME_1);
    packet->addRegister(GS_TEST_DEPTH(kGS_ZTST_GEQUAL), kGS_TEST_1);
    if (cBoardTrail_m_DrawFixupLayer.mValue) {
        packet->addRegister(1, kGS_FBA_1);
    }
    packet->endRegisters();
    packet->beginUnpack(4);
    packet->addQuad(mGuardScale);
    packet->addQuad(mGuardOffset);
    packet->endUnpack();
    mVifCursor = packet->endPacket();
    drawTrailRibbonsOwnAlpha(strips, n, 2, 0, 1);
    drawTrailRibbonsOwnAlpha(strips, n, 0, 3, 1);
    drawTrailRibbonsOwnAlpha(strips, n, 3, 4, 1);
    drawTrailRibbonsOwnAlpha(strips, n, 4, 1, 1);
    drawTrailRibbonsOwnAlpha(strips, n, 1, 5, 1);

    if (cBoardTrail_m_DrawFixupLayer.mValue) {
        // The groove itself, where no bank has covered it.
        packet->beginPacket(mVifCursor);
        packet->addFlush();
        packet->beginRegisters();
        packet->addRegister(GS_TEST_UNMARKED(kGS_ZTST_GEQUAL), kGS_TEST_1);
        packet->addRegister(0, kGS_FBA_1);
        packet->endRegisters();
        mVifCursor = packet->endPacket();
        drawTrailRibbonsOwnAlpha(strips, n, 0, 1, 1);

        packet->beginPacket(mVifCursor);
        packet->addFlush();
        packet->beginRegisters();
        packet->addRegister(GS_TEST_DEPTH(kGS_ZTST_GEQUAL), kGS_TEST_1);
        packet->endRegisters();
        mVifCursor = packet->endPacket();
    }

    ulong* end = mVifCursor;
    AddDMAToWorld(start, end, false);
    mVifCursor += 2;
    SetVifCodeState(kVifCode_None);
    SetDmaDataPtr(0);
    SetDefaultDrawState();
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", sendTrailRibbon__15cPS2GraphicsManPP9tBxVertexiiiiiff);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// The two vertices that end a ribbon, -1 while it goes on.
struct tLastVertices {
    int mFirst;
    int mSecond;
};
extern const tLastVertices D_004A43A8[];
enum { kTrailRingVerts = 54 };

/**
 * Sends a ribbon, up to 36 vertices of each side at a time. The vertices stay where they are and the packet points to
 * them, in two parts where a ring's end is crossed; the last two are copied, for they move while the trail grows.
 *
 * @param alpha      at the ribbon's start
 * @param alphaStep  added to it from each vertex to the next
 */
void cPS2GraphicsMan::sendTrailRibbon(tBxVertex** rings, int start, int count, int firstRing, int secondRing,
                                      int textured, float alpha, float alphaStep)
{
    unsigned int program = (trailRibbonFirstFlag ? (unsigned int)D_3A00 : (unsigned int)D_3A08) >> 3;
    int primBits;
    int64_t registers;
    trailRibbonFirstFlag = 0;
    if (textured) {
        primBits = 0x5C;
        registers = 0x412;      // ST RGBAQ XYZF2
    } else {
        primBits = 4;
        registers = 0x41F;      // nothing, RGBAQ XYZF2
    }
    ulong* packet = UNCACHED(mVifCursor);
    if (count != 0) {
        do {
            ulong prim = ((ulong)primBits << 47) | ((ulong)0x8000 << 31);
            int batchCount = count < 37 ? count : 36;
            int untilEnd = kTrailRingVerts - start;
            int headCount = batchCount < untilEnd ? batchCount : untilEnd;
            int wrapCount = batchCount - headCount;
            tLastVertices last = D_004A43A8[0];
            if (wrapCount < 0) {
                wrapCount = 0;
            }
            if (count <= batchCount) {
                last.mFirst = (start + batchCount - 2) % kTrailRingVerts;
                last.mSecond = (start + batchCount - 1) % kTrailRingVerts;
                if (wrapCount >= 2) {
                    wrapCount -= 2;
                } else {
                    int trimmedHead = headCount - 2;
                    headCount = trimmedHead + wrapCount;
                    wrapCount = 0;
                }
            }
            unsigned int unpack = VIF_UNPACK_QUADS(0, 0);
            packet[0] = DMA_TAG(kDMATag_CNT, 3);
            packet[3] = VIF_PAIR(0, VIF_UNPACK_QUADS(2, VIF_DOUBLE_BUFFER));
            packet[4] = (ulong)((batchCount * 2) | 0x8000) | prim | ((ulong)3 << 60);
            packet[6] = (int64_t)(batchCount * 3) | ((int64_t)batchCount << 32);
            packet[7] = *(unsigned int*)&alphaStep | ((ulong)*(unsigned int*)&alpha << 32);
            packet[1] = 0;
            packet[2] = VIF_PAIR(0, VIF_PACK_EVENLY);
            packet[5] = registers;
            packet += 8;
            unsigned int address = 2;
            if (headCount != 0) {
                packet[0] = DMA_TAG(kDMATag_CNT, 1);
                packet[1] = 0;
                packet[2] = VIF_PAIR(0, VIF_PACK_EVENLY);
                int quads = headCount * 3;
                unsigned int size = (quads << 16) | VIF_DOUBLE_BUFFER;
                packet[3] = VIF_PAIR(0, (address | size) | unpack);
                packet[4] = (ulong)DMA_TAG(kDMATag_REF, quads) | ((ulong)(unsigned int)&rings[firstRing][start] << 32);
                packet[5] = 0;
                address = quads + 2;
                packet += 6;
            }
            if (wrapCount != 0) {
                packet[0] = DMA_TAG(kDMATag_CNT, 1);
                packet[1] = 0;
                packet[2] = VIF_PAIR(0, VIF_PACK_EVENLY);
                int quads = wrapCount * 3;
                unsigned int size = (quads << 16) | VIF_DOUBLE_BUFFER;
                packet[3] = VIF_PAIR(0, (address | size) | unpack);
                packet[4] = (ulong)DMA_TAG(kDMATag_REF, quads) | ((ulong)(unsigned int)rings[firstRing] << 32);
                packet[5] = 0;
                address += quads;
                packet += 6;
            }
            if (last.mFirst >= 0) {
                packet[0] = DMA_TAG(kDMATag_CNT, 7);
                packet[1] = 0;
                packet[2] = VIF_PAIR(0, VIF_PACK_EVENLY);
                unsigned int target = address | (6 << 16) | VIF_DOUBLE_BUFFER;
                packet[3] = VIF_PAIR(0, target | unpack);
                address += 6;
                packet += 4;
                *(tBxVertex*)packet = rings[firstRing][last.mFirst];
                packet += 6;
                *(tBxVertex*)packet = rings[firstRing][last.mSecond];
                packet += 6;
            }
            if (headCount != 0) {
                packet[0] = DMA_TAG(kDMATag_CNT, 1);
                packet[1] = 0;
                packet[2] = VIF_PAIR(0, VIF_PACK_EVENLY);
                int quads = headCount * 3;
                unsigned int size = (quads << 16) | VIF_DOUBLE_BUFFER;
                packet[3] = VIF_PAIR(0, (address | size) | unpack);
                packet[4] = (ulong)DMA_TAG(kDMATag_REF, quads) | ((ulong)(unsigned int)&rings[secondRing][start] << 32);
                packet[5] = 0;
                address += quads;
                packet += 6;
            }
            if (wrapCount != 0) {
                packet[0] = DMA_TAG(kDMATag_CNT, 1);
                packet[1] = 0;
                packet[2] = VIF_PAIR(0, VIF_PACK_EVENLY);
                int quads = wrapCount * 3;
                unsigned int size = (quads << 16) | VIF_DOUBLE_BUFFER;
                packet[3] = VIF_PAIR(0, (address | size) | unpack);
                packet[4] = (ulong)DMA_TAG(kDMATag_REF, quads) | ((ulong)(unsigned int)rings[secondRing] << 32);
                packet[5] = 0;
                address += quads;
                packet += 6;
            }
            if (last.mFirst >= 0) {
                packet[0] = DMA_TAG(kDMATag_CNT, 7);
                packet[1] = 0;
                packet[2] = VIF_PAIR(0, VIF_PACK_EVENLY);
                unsigned int target = address | (6 << 16) | VIF_DOUBLE_BUFFER;
                packet[3] = VIF_PAIR(0, target | unpack);
                packet += 4;
                *(tBxVertex*)packet = rings[secondRing][last.mFirst];
                packet += 6;
                *(tBxVertex*)packet = rings[secondRing][last.mSecond];
                packet += 6;
            }
            packet[0] = DMA_TAG(kDMATag_CNT, 1);
            packet[1] = 0;
            packet[2] = 0;
            packet[3] = VIF_PAIR(0, VIF_START(program));
            packet += 4;
            alpha += alphaStep * (float)batchCount;
            count -= batchCount;
            if (count > 0) {
                count += 1;             // the next starts with the last of these
                start = (start + batchCount - 1) % kTrailRingVerts;
            }
        } while (count != 0);
    }
    mVifCursor = PHYSICAL(packet);
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", RenderBoardWake__15cPS2GraphicsManPP16tBoardWakeVertexiiiiff);
#ifdef SKIP_ASM
// Draws the snow a board throws up: a ribbon between each row of its vertices and the next.
void cPS2GraphicsMan::RenderBoardWake(tBoardWakeVertex** verts, int numSegmentsWide, int startIndex, int numIndices,
                                      int stripLength, float alphaMultiplier, float alphaDelta)
{
    SetVifCodeState(kVifCode_Models);
    SetDmaDataPtr(0);
    updateNetMat();
    ulong* start = mVifCursor;
    MEM_fill(cPS2ScratchPad::freeSpace, 0, sizeof(cPS2DMABuffer));
    int i;
    for (i = 0; i < numSegmentsWide - 1; i++) {
        sendWakeRibbon((tBxVertex**)verts, startIndex, numIndices, stripLength, i, i + 1, alphaMultiplier, alphaDelta);
    }
    ulong* end = mVifCursor;
    AddDMAToWorld(start, end, false);
    mVifCursor += 2;
    SetVifCodeState(kVifCode_None);
    SetDmaDataPtr(0);
    SetDefaultDrawState();
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", sendWakeRibbon__15cPS2GraphicsManPP9tBxVertexiiiiiff);
#ifdef SKIP_ASM
static inline unsigned int unpackQuads(int address, int count, int doubleBuffer, unsigned int command)
{
    return address | ((count << 16) | (doubleBuffer << 15)) | command;
}

/**
 * Sends a ribbon between two rows of vertices, up to 36 of each at a time; a row is a ring of @p ring vertices.
 *
 * Retail bug: the first vertex is copied, and the packets after the first copy vertex 1 instead: one more than they
 * say.
 */
void cPS2GraphicsMan::sendWakeRibbon(tBxVertex** strips, int start, int ring, int count, int firstRow, int secondRow,
                                     float alphaStart, float dt)
{
    unsigned int program = (unsigned int)(wakeRibbonFirstFlag ? D_3A00 : D_3A08) >> 3;
    int prim = 0x5C;
    ulong registers = 0x412;        // ST RGBAQ XYZF2
    int first = 1;
    ulong* packet = UNCACHED(mVifCursor);
    wakeRibbonFirstFlag = 0;
    while (count != 0) {
        int n = count < 37 ? count : 36;
        int headCount = ring - start;
        if (n < headCount) {
            headCount = n;
        }
        int copied = 1;
        int wrapCount = n - headCount;
        if (wrapCount < 0) {
            wrapCount = 0;
        }
        if (first) {
            copied = start;
            headCount--;
            start++;
        }
        unsigned int unpack = VIF_UNPACK_QUADS(0, 0);
        packet[0] = DMA_TAG(kDMATag_CNT, 3);
        packet[1] = 0;
        packet[2] = VIF_PAIR(0, VIF_PACK_EVENLY);
        packet[3] = VIF_PAIR(0, unpackQuads(0, 2, 1, unpack));
        packet[4] = GIF_TAG(n * 2, 1, 1, prim, kGIF_PACKED, 3);
        packet[5] = registers;
        packet[6] = (ulong)(n * 3) | ((ulong)n << 32);
        packet[7] = (ulong)*(unsigned int*)&dt | ((ulong)*(unsigned int*)&alphaStart << 32);
        packet += 8;
        int address = 2;
        if (copied >= 0) {
            packet[0] = DMA_TAG(kDMATag_CNT, 4);
            packet[1] = 0;
            packet[2] = VIF_PAIR(0, VIF_PACK_EVENLY);
            packet[3] = VIF_PAIR(0, unpackQuads(address, 3, 1, unpack));
            address += 3;
            packet += 4;
            *(tBxVertex*)packet = strips[firstRow][copied];
            packet += 6;
        }
        if (headCount != 0) {
            int quads = headCount * 3;
            packet[0] = DMA_TAG(kDMATag_CNT, 1);
            packet[1] = 0;
            packet[2] = VIF_PAIR(0, VIF_PACK_EVENLY);
            packet[3] = VIF_PAIR(0, unpackQuads(address, quads, 1, unpack));
            address += quads;
            packet[4] = (ulong)DMA_TAG(kDMATag_REF, quads) | ((ulong)(unsigned int)&strips[firstRow][start] << 32);
            packet[5] = 0;
            packet += 6;
        }
        if (wrapCount != 0) {
            int quads = wrapCount * 3;
            packet[0] = DMA_TAG(kDMATag_CNT, 1);
            packet[1] = 0;
            packet[2] = VIF_PAIR(0, VIF_PACK_EVENLY);
            packet[3] = VIF_PAIR(0, unpackQuads(address, quads, 1, unpack));
            address += quads;
            packet[4] = (ulong)DMA_TAG(kDMATag_REF, quads) | ((ulong)(unsigned int)strips[firstRow] << 32);
            packet[5] = 0;
            packet += 6;
        }
        if (copied >= 0) {
            packet[0] = DMA_TAG(kDMATag_CNT, 4);
            packet[1] = 0;
            packet[2] = VIF_PAIR(0, VIF_PACK_EVENLY);
            packet[3] = VIF_PAIR(0, unpackQuads(address, 3, 1, unpack));
            address += 3;
            packet += 4;
            *(tBxVertex*)packet = strips[secondRow][copied];
            packet += 6;
        }
        if (headCount != 0) {
            int quads = headCount * 3;
            packet[0] = DMA_TAG(kDMATag_CNT, 1);
            packet[1] = 0;
            packet[2] = VIF_PAIR(0, VIF_PACK_EVENLY);
            packet[3] = VIF_PAIR(0, unpackQuads(address, quads, 1, unpack));
            address += quads;
            packet[4] = (ulong)DMA_TAG(kDMATag_REF, quads) | ((ulong)(unsigned int)&strips[secondRow][start] << 32);
            packet[5] = 0;
            packet += 6;
        }
        if (wrapCount != 0) {
            int quads = wrapCount * 3;
            packet[0] = DMA_TAG(kDMATag_CNT, 1);
            packet[1] = 0;
            packet[2] = VIF_PAIR(0, VIF_PACK_EVENLY);
            packet[3] = VIF_PAIR(0, unpackQuads(address, quads, 1, unpack));
            address += quads;
            packet[4] = (ulong)DMA_TAG(kDMATag_REF, quads) | ((ulong)(unsigned int)strips[secondRow] << 32);
            packet[5] = 0;
            packet += 6;
        }
        packet[0] = DMA_TAG(kDMATag_CNT, 1);
        packet[1] = 0;
        packet[2] = 0;
        packet[3] = VIF_PAIR(0, VIF_START(program));
        packet += 4;
        count -= n;
        alphaStart += dt * (float)n;
        if (count > 0) {
            start = (start + n - 1) % ring;
            count++;                    // the next starts with the last of these
            first = 0;
        }
    }
    mVifCursor = PHYSICAL(packet);
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", GetTexel__15cPS2GraphicsManUiffi);
#ifdef SKIP_ASM
static inline int textureWidth(const tTexInfo* tex) { return 1 << tex->mTEX0Bits.TW; }
static inline int textureHeight(const tTexInfo* tex) { return 1 << tex->mTEX0Bits.TH; }

static inline int clampTexel(int c, int size) { return c < 0 ? 0 : (size < c ? size : c); }

// Into B, G, R, A, each 0 to 255.
static inline void unpackTexel(t4vect& texel, int colour)
{
    texel.w = (float)((colour >> 24) & 0xFF);
    texel.x = (float)((colour >> 16) & 0xFF);
    texel.y = (float)((colour >> 8) & 0xFF);
    texel.z = (float)(colour & 0xFF);
}

// A texture's colour at a point, between its four nearest texels. @p u and @p v repeat. (INDEX8S and INDEX4S textures
// lie in memory as the GS keeps them, not row after row.)
tARGB cPS2GraphicsMan::GetTexel(unsigned int textureId, float u, float v, int)
{
    tTexInfo* tex = mTexMan->m_pTexInfo[textureId].pTexInfo;
    if (tex == 0) {
        return tARGB(1.0f, 1.0f, 0.0f, 1.0f);
    }
    u -= (float)(int)u;
    v -= (float)(int)v;
    u *= (float)textureWidth(tex);
    v *= (float)textureHeight(tex);
    unsigned char* texels = (unsigned char*)tex->mpTexels;
    float u0 = u - 0.5f;
    float u1 = u + 0.5f;
    float v0 = v - 0.5f;
    float v1 = v + 0.5f;
    if (u0 < 0.0f) {
        u0 = 0.0f;
    } else if ((float)textureWidth(tex) < u0) {
        u0 = (float)textureWidth(tex);
    }
    if (u1 < 0.0f) {
        u1 = 0.0f;
    } else if ((float)textureWidth(tex) < u1) {
        u1 = (float)textureWidth(tex);
    }
    if (v0 < 0.0f) {
        v0 = 0.0f;
    } else if ((float)textureHeight(tex) < v0) {
        v0 = (float)textureHeight(tex);
    }
    if (v1 < 0.0f) {
        v1 = 0.0f;
    } else if ((float)textureHeight(tex) < v1) {
        v1 = (float)textureHeight(tex);
    }

    // The footprint's columns, then its rows.
    int coord[4];
    coord[0] = clampTexel((int)u0, textureWidth(tex));
    coord[1] = clampTexel((int)u1, textureWidth(tex));
    coord[2] = clampTexel((int)v0, textureHeight(tex));
    coord[3] = clampTexel((int)v1, textureHeight(tex));

    int colour = 0x7FFFFFFF;
    t4Vector texel[4];
    for (int i = 0; i < 4; i++) {
        int bit;
        int x = coord[i >> 1];
        int y = coord[(i & 1) + 2];
        int format = tex->mFormat;
        if (format == GM_TEXEL_ARGB8888) {
            colour = *(int*)(texels + (y * textureWidth(tex) + x) * 4);
        } else if (format == GM_TEXEL_INDEX8S) {
            int column = ((x >> 7) << 6) + (((x & 0x70) >> 1) + ((x & 7) ^ ((y & 2) << 1) ^ (y & 4)));
            int row = ((y >> 6) << 5) + (((y & 0x3C) >> 1) + (y & 1));
            int low = ((x & 8) << 1) + ((y & 2) << 2);
            y = row;
            x = column;
            bit = (((y * textureWidth(tex)) / 2 + x) << 5) + low;
            unsigned int entry = texels[bit >> 3];
            // The CLUT's entries have bits 3 and 4 of their numbers swapped.
            int index = (entry & 7) | ((entry & 8) << 1) | ((entry & 0x10) >> 1) | (entry & 0xE0);
            colour = *(int*)((char*)tex->mCLUTData + index * 4);
        } else if (format == GM_TEXEL_INDEX4S) {
            int column = ((x >> 7) << 6) + (((y & 0x70) >> 1) + ((x & 7) ^ ((y & 2) << 1) ^ (y & 4)));
            int row = ((y >> 7) << 5) + ((((x & 0x60) >> 2) + ((y & 0xC) >> 1)) + (y & 1));
            int low = (x & 0x18) + ((y & 2) << 1);
            y = row;
            x = column;
            bit = (((y * textureWidth(tex)) / 2 + x) << 5) + low;
            unsigned int index = texels[bit >> 3];
            if (bit & 4) {
                index >>= 4;
            } else {
                index &= 0xF;
            }
            colour = *(int*)((char*)tex->mCLUTData + index * 4);
        }
        unpackTexel(texel[i], colour);
    }

    // The bilinear weights: where the point is between the texels.
    float fu = u0 - (float)(int)u0;
    float fv = v0 - (float)(int)v0;
    texel[0] = Vec4Add(Vec4Add(Vec4Add(Vec4Scale(texel[0], (1.0f - fu) * (1.0f - fv)),
                                       Vec4Scale(texel[1], (1.0f - fu) * fv)),
                               Vec4Scale(texel[2], fu * (1.0f - fv))),
                       Vec4Scale(texel[3], fu * fv));
    float scale = 1.0f / 255.0f;
    tARGB result(texel[0].w * scale, texel[0].z * scale, texel[0].y * scale, texel[0].x * scale);
    return result;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", SetScreenClearColour__15cPS2GraphicsManRC4tRGB);
#ifdef SKIP_ASM
void cPS2GraphicsMan::SetScreenClearColour(const tRGB& col)
{
    float k = 255.0f;
    int packed = fptoui(col.R * k);
    packed |= (int)fptoui(col.G * k) << 8;
    packed |= (int)fptoui(col.B * k) << 16;
    mClearColour = packed;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", loadexecpurge__15cPS2GraphicsMan);
#ifdef SKIP_ASM
// Before another program is loaded: nothing may interrupt it on this one's behalf.
void cPS2GraphicsMan::loadexecpurge()
{
    DisableIntc(kINTC_VBLANK_S);
    RemoveIntcHandler(kINTC_VBLANK_S, mIntcHandlerId);
    DisableDmac(kDMAC_VIF1);
    RemoveDmacHandler(0, mDmacHandlerId);
}
#endif
