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
#include "render/ps2graphicsman.h"
#include "render/bxps2tex.h"
#include "render/ps2scratchpad.h"
#include "animation/animdatabase.h"
#include "bx/mathconst.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "bx/ps2main.h"
#include "ealib/mem.h"
#include "ealib/timer.h"
#include "libc.h"
#include "render/bxps2intc.h"
#include "sce/eekernel.h"
#include "sce/libgraph.h"
#include "seg/libgcc.h"
#include "bx/math3d.h"

#ifdef SKIP_ASM
void* operator new[](unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");
struct sGifQuad {
    unsigned int w[4];
} __attribute__((aligned(16)));

extern "C" void dma_sendGifNormal(unsigned int madr, int qwc, int flags);
extern "C" void dma_sendGifChain(unsigned int tadr, int flags);
inline void* operator new[](unsigned int, void* p) { return p; }

extern "C" void MEM_fill(void* dst, int c, int n);
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", cDetailSystem_cDetailSystem__FPv);
#ifdef SKIP_ASM
/**
 * Constructs the detail-system visual effect (the terrain sparkle effect); it has no data of its own.
 *
 * cPS2VisualEffectsMan_cPS2VisualEffectsMan allocates it (4 bytes, "DetailSystem") as its object 6.
 */
cDetailSystem::cDetailSystem()
{
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", cDetailSystem_update__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: the detail-system effect's per-frame update (slot 2 of cDetailSystem_vtbl).
 */
void cDetailSystem::update()
{
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", cGraphicsMan_construct);
#ifdef SKIP_ASM
/**
 * Creates the renderer: allocates 0x75E0 bytes tagged "PS2GraphicsMan" and constructs a cPS2GraphicsMan in them.
 *
 * cPS2GraphicsMan_cPS2GraphicsMan stores the instance in cGraphicsMan_TheGraphicsMan. cSSXApp::init calls it.
 *
 * @return the new cPS2GraphicsMan
 */
extern "C" void* cGraphicsMan_construct(void)
{
    return cPS2GraphicsMan_cPS2GraphicsMan((cPS2GraphicsMan*)cMemMan_alloc(30176, "PS2GraphicsMan", 0, 0));
}
#endif

/**
 * Initialises the PS2 renderer: kick thread and semaphores, interrupt handlers, texture and defer managers.
 *
 * Hand-checked from the asm only (no C body yet): it calls a run of setup functions (sceDmaGetChan, vu0_uploadProgramChainA,
 * vu0_uploadProgramChainB, ...), allocates two objects with operator_new, creates two semaphores and the kick thread (CreateSema,
 * CreateThread, StartThread), calls DisableIntc, AddIntcHandler2, EnableIntc, DisableDmac, AddDmacHandler2 and
 * EnableDmac (the interrupt-handler setup that Purge undoes), then allocates the texture manager (cMemMan_alloc +
 * cTextureMan::init) and the defer manager and sets up the default render state. cPS2GraphicsMan::Purge undoes these steps.
 */
INCLUDE_ASM("render/ps2graphicsman", cPS2GraphicsMan_Init);

//100%
INCLUDE_ASM("render/ps2graphicsman", Purge__15cPS2GraphicsMan);
#ifdef SKIP_ASM
/**
 * Shuts the PS2 renderer down, undoing cPS2GraphicsMan_Init.
 *
 * Calls DisableIntc(2) and removes the INTC 2 handler (mIntcHandlerId), calls DisableDmac(1) and removes the DMAC 0
 * handler (mDmacHandlerId), terminates and deletes the kick thread (mKickThreadId), deletes mKickSema and mQueueMutex,
 * deletes the defer manager (mpDeferMan), purges and deletes the texture manager (cTextureMan::purgeAll, mTexMan), and
 * finally calls tIntcHandlerTable_shutdown on the render queue cPS2GraphicsMan::intcHandlerTable.
 */
void cPS2GraphicsMan::Purge()
{
    DisableIntc(2);
    RemoveIntcHandler(2, mIntcHandlerId);
    DisableDmac(1);
    RemoveDmacHandler(0, mDmacHandlerId);
    TerminateThread(mKickThreadId);
    DeleteThread(mKickThreadId);
    DeleteSema(mKickSema);
    DeleteSema(mQueueMutex);
    operator_delete((int*)mpDeferMan);
    mTexMan->purgeAll();
    operator_delete((int*)mTexMan);
    tIntcHandlerTable_shutdown(cPS2GraphicsMan::intcHandlerTable);
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", GetDisplayMode__15cPS2GraphicsManiiUiUiii);
#ifdef SKIP_ASM
struct sPartTexEntA4 {
    char pad_0x00[0x88];
    int width;          // 0x88
    int height;         // 0x8C
    int psm;            // 0x90
    int clutPsm;        // 0x94
    int fmt;            // 0x98
    char pad_0x9C[4];
    int id;             // 0xA0
};

/**
 * Returns the index of the display mode matching a resolution and pixel formats, or -1.
 *
 * Walks the NumDisplayModes 0xA4-byte entries of DisplayModes. An entry matches when its width (+0x88), height (+0x8C)
 * and id (+0xA0) equal @p width, @p height and @p id, its frame-buffer format (+0x90) fits @p bpp (32 -> kGS_PSMCT32,
 * 24 -> kGS_PSMCT24, 16 -> kGS_PSMCT16), its second buffer format (+0x94) fits @p clutBpp the same way, and @p fmt is
 * 24 with a z-buffer format (+0x98) of kGS_PSMZ24. Likely bugs: case 16 of the @p bpp switch falls through into the 24
 * test, so a 16-bit request also accepts 24-bit modes; and any @p fmt other than 24 can never match. Slot 123 of
 * cPS2GraphicsMan_vtbl; cPS2GraphicsMan::SetDisplayMode calls it.
 *
 * @param width  the screen width
 * @param height  the screen height
 * @param bpp  frame-buffer bits per pixel (16, 24 or 32)
 * @param clutBpp  bits per pixel of the second buffer format (16, 24 or 32)
 * @param fmt  z-buffer bits; only 24 can match
 * @param id  the mode id (+0xA0) to match
 * @return the matching mode index, or -1
 */
int cPS2GraphicsMan::GetDisplayMode(int width, int height, unsigned int bpp, unsigned int clutBpp, int fmt, int id)
{
    int i;
    sPartTexEntA4* displayMode = (sPartTexEntA4*)DisplayModes;
    for (i = 0; i < NumDisplayModes; i++, displayMode++) {
        if (displayMode->width == width && displayMode->height == height && displayMode->id == id) {
            int ok1 = 0;
            int ok2 = 0;
            int ok3 = 0;
            switch (bpp) {
            case 16:
                if (displayMode->psm == kGS_PSMCT16) ok1 = 1; else ok1 = 0;
            case 24:
                if (displayMode->psm == kGS_PSMCT24) ok1 = 1;
                break;
            case 32:
                if (displayMode->psm == kGS_PSMCT32) ok1 = 1; else ok1 = 0;
                break;
            }
            switch (clutBpp) {
            case 16:
                if (displayMode->clutPsm == kGS_PSMCT16) ok2 = 1; else ok2 = 0;
                break;
            case 24:
                if (displayMode->clutPsm == kGS_PSMCT24) ok2 = 1; else ok2 = 0;
                break;
            case 32:
                if (displayMode->clutPsm == kGS_PSMCT32) ok2 = 1; else ok2 = 0;
                break;
            }
            if (fmt == 24) {
                if (displayMode->fmt == kGS_PSMZ24) ok3 = 1; else ok3 = 0;
            }
            if (ok1 && ok2 && ok3) {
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
/**
 * Switches to the display mode that matches a resolution and pixel formats.
 *
 * Finds the mode with the virtual GetDisplayMode (the arguments are passed on unchanged), then sets it with the virtual
 * SetDisplayMode1. Slot 122 of cPS2GraphicsMan_vtbl; SetDTV calls it.
 *
 * @param width  the screen width
 * @param height  the screen height
 * @param bpp  frame-buffer bits per pixel (16, 24 or 32)
 * @param clutBpp  bits per pixel of the second buffer format (16, 24 or 32)
 * @param fmt  z-buffer bits; only 24 can match
 * @param id  the mode id to match
 * @return SetDisplayMode1's result, or false when no mode matches
 */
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
/**
 * Switches the display to mode @p idx of DisplayModes unless it is already CurrentDisplayMode.
 *
 * Calls cPS2GraphicsMan::applyDisplayMode with the mode record's words at +0x80 to +0x98 (two addresses, width, height and three pixel
 * formats), 0, the +0x9C flag and its inverse, and the id at +0xA0, then stores @p idx in CurrentDisplayMode. Slot 4 of
 * cPS2GraphicsMan_vtbl.
 *
 * @param idx  the display-mode index (records of 0xA4 bytes)
 * @return 1, always
 */
bool cPS2GraphicsMan::SetDisplayMode1(int idx)
{
    if (CurrentDisplayMode == idx) {
        return true;
    }
    applyDisplayMode(((unsigned int)(DisplayModes)[idx].mDisplayWidth),
                     ((unsigned int)(DisplayModes)[idx].mDisplayHeight),
                     ((unsigned int)(DisplayModes)[idx].mFrameWidth),
                     ((unsigned int)(DisplayModes)[idx].mFrameHeight),
                     ((unsigned int)(DisplayModes)[idx].mDisplayPSM), ((unsigned int)(DisplayModes)[idx].mFramePSM),
                     ((unsigned int)(DisplayModes)[idx].mZBufferPSM), 0,
                     (*(bool*)&DisplayModes[idx].mInterlace) ? 1 : 0, (*(bool*)&DisplayModes[idx].mInterlace) ? 0 : 1,
                     DisplayModes[idx].mDTV);
    CurrentDisplayMode = idx;
    return true;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", GetDisplayModeName__15cPS2GraphicsMani);
#ifdef SKIP_ASM
/**
 * Returns the name of display mode @p mode: the start of DisplayModes[@p mode] (0xA4-byte entries). @p mode is not
 * range-checked.
 *
 * @param mode  the display mode index (On Tour mode)
 * @return the mode's name string
 */
const char* cPS2GraphicsMan::GetDisplayModeName(int mode)
{
    return (char*)&DisplayModes[mode];
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", SetDTV__15cPS2GraphicsManb);
#ifdef SKIP_ASM
/**
 * Switches the digital TV output: calls the virtual SetDisplayMode with a 512 x 448 mode (0x200, 0x1C0, 0x18, 0x20,
 * 0x18) and @p enable as the mode id.
 *
 * @param enable  true to enable DTV output (On Tour: void SetDTV(bool Enable))
 */
void cPS2GraphicsMan::SetDTV(bool enable)
{
    SetDisplayMode(0x200, 0x1C0, 0x18, 0x20, 0x18, enable);
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", PushViewport__15cPS2GraphicsMan);
#ifdef SKIP_ASM
extern "C" void cPS2GraphicsMan_sViewportStack_operatorE(sViewportStack* dst, sViewportStack* src);

/**
 * Pushes the viewport stack: saves the scissor, the DeferMan scissor index, the screen, world, view, guard-band,
 * view-projection and net matrices, the guard and screen scales and offsets, and the clip bounds (mClipMin /
 * mClipMax) into mViewportStack[mViewportDepth], then increments mViewportDepth and copies the entry into the new top
 * (cPS2GraphicsMan_sViewportStack_operatorE). No overflow check.
 */
void cPS2GraphicsMan::PushViewport()
{
    sViewportStack* viewportStack = &((&mViewportStack[0]))[mViewportDepth];
    *(tDeferViewPort*)&viewportStack->mScissor[0] = *(tDeferViewPort*)&mScissor[0];
    viewportStack->mDeferScissorIndex = mpDeferMan->mActivePortIndex;
    viewportStack->mPerspFar = mPerspFar;
    viewportStack->mPerspFov = mPerspFov;
    Mat4CopySwappedVolatile((&viewportStack->mScreenMatrix), (&mScreenMatrix));
    viewportStack->mClipMin = mClipMin;
    viewportStack->mClipMax = mClipMax;
    Mat4CopySwappedVolatile((&viewportStack->mWorld), (&mWorld));
    Mat4CopySwappedVolatile((&viewportStack->mView), (&mView));
    Mat4CopySwappedVolatile((&viewportStack->mGuardBandMatrix), (&mGuardBandMatrix));
    viewportStack->mGuardScale = mGuardScale;
    viewportStack->mGuardOffset = mGuardOffset;
    Mat4CopySwappedVolatile((&viewportStack->mViewProj), (&mViewProj));
    Mat4CopySwappedVolatile((&viewportStack->mNetMatrix), (&mNetMatrix));
    viewportStack->mScreenScale = mScreenScale;
    viewportStack->mScreenOffset = mScreenOffset;
    viewportStack->mSortZFar = mSortZFar;
    viewportStack->mSortZScale = mSortZScale;
    mViewportDepth++;
    cPS2GraphicsMan_sViewportStack_operatorE(&((&mViewportStack[0]))[mViewportDepth], viewportStack);
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", PopViewport__15cPS2GraphicsMan);
#ifdef SKIP_ASM
extern "C" void cPS2DeferManager_findOrAddScissor(void* table, void* key);

/**
 * Pops the viewport stack: decrements mViewportDepth and restores everything PushViewport saved.
 *
 * The scissor is re-registered with DeferMan (cPS2DeferManager_findOrAddScissor) when the saved scissor index is kNoActivePort, otherwise
 * the index is put back. Clears mMatricesValid.
 */
void cPS2GraphicsMan::PopViewport()
{
    mViewportDepth--;
    sViewportStack* viewportStack = &((&mViewportStack[0]))[mViewportDepth];
    *(tDeferViewPort*)&mScissor[0] = *(tDeferViewPort*)&viewportStack->mScissor[0];
    if (viewportStack->mDeferScissorIndex == cPS2DeferManager::kNoActivePort) {
        cPS2DeferManager_findOrAddScissor((char*)mpDeferMan, (tDeferViewPort*)&mScissor[0]);
    } else {
        mpDeferMan->mActivePortIndex = viewportStack->mDeferScissorIndex;
    }
    mPerspFar = viewportStack->mPerspFar;
    mPerspFov = viewportStack->mPerspFov;
    Mat4CopySwappedVolatile((&mScreenMatrix), (&viewportStack->mScreenMatrix));
    mClipMin = viewportStack->mClipMin;
    mClipMax = viewportStack->mClipMax;
    Mat4CopySwappedVolatile((&mWorld), (&viewportStack->mWorld));
    Mat4CopySwappedVolatile((&mView), (&viewportStack->mView));
    Mat4CopySwappedVolatile((&mGuardBandMatrix), (&viewportStack->mGuardBandMatrix));
    mGuardScale = viewportStack->mGuardScale;
    mGuardOffset = viewportStack->mGuardOffset;
    Mat4CopySwappedVolatile((&mViewProj), (&viewportStack->mViewProj));
    Mat4CopySwappedVolatile((&mNetMatrix), (&viewportStack->mNetMatrix));
    mScreenScale = viewportStack->mScreenScale;
    mScreenOffset = viewportStack->mScreenOffset;
    mSortZFar = viewportStack->mSortZFar;
    mSortZScale = viewportStack->mSortZScale;
    mMatricesValid = 0;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", setClippedScissor__15cPS2GraphicsManffff);
#ifdef SKIP_ASM
/**
 * Clips a rectangle to the screen and stores it as the scissor box (mScissor).
 *
 * Gets the screen size from the renderer's virtual slots 10 and 11 (cPS2GraphicsMan::GetScreenWidth/Height). A negative
 * @p x or @p y is moved to 0 and the width or height shrinks by the same amount; mScissor[0] and [1] become the origin
 * clamped to width - 1 / height - 1, and [2] and [3] the size clamped to what is left of the screen (0 when negative).
 * cPS2GraphicsMan::SetViewportWindow and cPS2GraphicsMan::SetViewportPerspective call it.
 *
 * @param x  the left edge in pixels
 * @param y  the top edge in pixels
 * @param w  the width in pixels
 * @param rectHeight  the height in pixels
 */
void cPS2GraphicsMan::setClippedScissor(float x, float y, float w, float rectHeight)
{
    cPS2GraphicsMan* self = this;
    int width = self->GetScreenWidth();
    int height = self->GetScreenHeight();
    if (x < 0.0f) {
        w += x;
        x = 0.0f;
    }
    if (y < 0.0f) {
        rectHeight += y;
        y = 0.0f;
    }
    int ix = (int)x;
    self->mScissor[0] = ix < width - 1 ? ix : width - 1;
    int iy = (int)y;
    self->mScissor[1] = iy < height - 1 ? iy : height - 1;
    int iw = (int)w;
    int maxw = width - self->mScissor[0];
    int rw;
    if (iw >= 0) {
        rw = maxw < iw ? maxw : iw;
    } else {
        rw = 0;
    }
    self->mScissor[2] = rw;
    int ih = (int)rectHeight;
    int maxh = height - self->mScissor[1];
    int rh;
    if (ih >= 0) {
        rh = maxh < ih ? maxh : ih;
    } else {
        rh = 0;
    }
    self->mScissor[3] = rh;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("render/ps2graphicsman", SetViewportWindow__15cPS2GraphicsManffffi);
#ifdef SKIP_ASM
/**
 * Sets the current viewport rectangle, kept inside the TV safe band, and updates the scissor.
 *
 * When mTVDisplayFormat.mDisplayFormat is 0 to 2, @p y is raised to at least mfTVYOffset * the slot 11 screen height
 * and @p rectHeight is limited to mfTVYScale * that height (the height, not the bottom edge, so a raised top moves the
 * bottom down). Stores the rectangle in mViewportStack[mViewportDepth], then calls cPS2GraphicsMan::setClippedScissor and
 * cPS2DeferManager_findOrAddScissor(mpDeferMan, mScissor). Slot 23 of cPS2GraphicsMan_vtbl.
 *
 * @param x  the left edge
 * @param y  the top edge
 * @param w  the width
 * @param rectHeight  the height
 */
void cPS2GraphicsMan::SetViewportWindow(float x, float y, float w, float rectHeight, int)
{
    int height = GetScreenHeight();
    int mode = mTVDisplayFormat.mDisplayFormat;
    if (mode < 3) {
        if (mode >= 0) {
            float fh = (float)height;
            float top = mTVDisplayFormat.mfTVYOffset * fh;
            if (y < top) {
                y = top;
            }
            float bottom = mTVDisplayFormat.mfTVYScale * fh;
            if (bottom < rectHeight) {
                rectHeight = bottom;
            }
        }
    }
    ((&mViewportStack[0]))[mViewportDepth].mWindow[0] = x;
    ((&mViewportStack[0]))[mViewportDepth].mWindow[1] = y;
    ((&mViewportStack[0]))[mViewportDepth].mWindow[2] = w;
    ((&mViewportStack[0]))[mViewportDepth].mWindow[3] = rectHeight;
    this->setClippedScissor(x, y, w, rectHeight);
    cPS2DeferManager_findOrAddScissor(((void*)mpDeferMan), mScissor);
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", cPS2GraphicsMan_GetViewportWindow);
#ifdef SKIP_ASM
struct sPartVec4i {
    float x, y, z, w;
};

/**
 * Returns the current viewport's window rectangle.
 *
 * Reads the four floats at the start of mViewportStack[mViewportDepth] (0x230-byte entries from +0x6D20; depth at
 * +0x10DC), truncates each to an integer and stores them back as floats in @p out. The truncation means a fractional
 * window comes back rounded toward zero.
 *
 * @param out  the rectangle to fill (the hidden struct-return pointer)
 * @return @p out
 */
#if RETAIL_VTABLES
extern "C" sPartVec4i* cPS2GraphicsMan_GetViewportWindow(sPartVec4i* out, cPS2GraphicsMan* self)
{
    int i = self->mViewportDepth;
    float* window = &self->mViewportStack[i].mWindow[0];
    int x = (int)window[0];
    int y = (int)window[1];
    int z = (int)window[2];
    int w = (int)window[3];
    out->x = (float)x;
    out->y = (float)y;
    out->z = (float)z;
    out->w = (float)w;
    return out;
}
#else
/**
 * Returns the current viewport's window rectangle, each edge truncated toward zero (the host build's member form: a
 * tRect by value, as cGraphicsMan's slot 28 declares it).
 */
tRect cPS2GraphicsMan::GetViewportWindow()
{
    float* window = mViewportStack[mViewportDepth].mWindow;
    tRect rect;
    rect.X = (float)(int)window[0];
    rect.Y = (float)(int)window[1];
    rect.W = (float)(int)window[2];
    rect.H = (float)(int)window[3];
    return rect;
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", GetViewportFOV__15cPS2GraphicsMan);
#ifdef SKIP_ASM
/**
 * Returns the current viewport's field of view (mProjParams[2] of viewport stack entry mViewportDepth).
 *
 * @return the field of view
 */
float cPS2GraphicsMan::GetViewportFOV()
{
    int i = mViewportDepth;
    return mViewportStack[i].mProjParams[2];
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", GetViewportPerspective__15cPS2GraphicsManRfN21);
#ifdef SKIP_ASM
/**
 * Reads the current viewport's perspective (On Tour GetViewportPerspective(float& fov, float& minz, float& maxz)).
 *
 * The viewport entry stores them as mProjParams[0] = near, [1] = far, [2] = field of view.
 *
 * @param fov  receives the field of view (mProjParams[2])
 * @param minz  receives the near distance (mProjParams[0])
 * @param maxz  receives the far distance (mProjParams[1])
 */
void cPS2GraphicsMan::GetViewportPerspective(float& fov, float& minz, float& maxz)
{
    sViewportStack* viewportStack = &((&mViewportStack[0]))[mViewportDepth];
    fov = viewportStack->mProjParams[2];
    minz = viewportStack->mProjParams[0];
    maxz = viewportStack->mProjParams[1];
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", SetViewportPerspective__15cPS2GraphicsManfff);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// 4x4 float matrix (POD, 16-byte aligned).
struct sPtMatrix_6C58 {
    float m[4][4];
} __attribute__((aligned(16)));

// Scales a projection pair by the active letterbox mode's factors.
static inline void ClampScale6C58(cPS2GraphicsMan* self, float& x, float& y)
{
    int mode = self->mTVDisplayFormat.mDisplayFormat;
    if (mode < 3) {
        if (mode >= 0) {
            x *= self->mTVDisplayFormat.mfXAspectAdjust;
            y *= self->mTVDisplayFormat.mfYAspectAdjust;
        }
    }
}

/**
 * Sets a perspective projection with field-of-view angle @p fov for the current viewport.
 *
 * Marks the stack entry perspective (mProjectionType = 0) and stores @p zNear, @p zFar and @p fov in it and in
 * mPerspFar/mPerspFov. The viewport rectangle comes from mViewportStack[mViewportDepth] (x, y, w, h); the depth range
 * is 2^24 - 1 when mCurrentZBFormat is 0x31 (24-bit Z), else 65535, and offX/offY = 32768 - 8 * the slot 10/11 screen
 * width/height place the screen in the GS's 4096 space (1/16 pixels). The horizontal scale is (w / 2) / tan(@p fov) and
 * the vertical one that times the screen's height * 4/3 / width; when mTVDisplayFormat.mDisplayFormat is 0 to 2 both
 * are multiplied by mfXAspectAdjust and mfYAspectAdjust.
 *
 * It writes mScreenMatrix (with the entry's depth bias mZBias in the z offset), the screen bounds mClipMin/mClipMax
 * (w = 1 / zNear and 1 / zFar), mViewProj, mScreenScale/mScreenOffset and the guard-band
 * mView/mGuardScale/mGuardOffset, clears mMatricesValid, sets the scissor (cPS2GraphicsMan::setClippedScissor), mSortZFar = 40000 and
 * mSortZScale = (1023, ..., 1023 / 40000). Slot 25 of cPS2GraphicsMan_vtbl.
 *
 * @param fov  the field-of-view angle (radians) whose tangent sets the scale
 * @param zNear  the near plane
 * @param zFar  the far plane
 */
void cPS2GraphicsMan::SetViewportPerspective(float fov, float zNear, float zFar)
{
    sViewportStack* viewEntry = &((&mViewportStack[0]))[mViewportDepth];
    viewEntry->mProjectionType = 0;
    viewEntry->mProjParams[0] = zNear;
    viewEntry->mProjParams[1] = zFar;
    viewEntry->mProjParams[2] = fov;
#if RETAIL_VTABLES
    // PORT: int-arithmetic view address (as in cPS2GraphicsMan::GetViewportFOV); the typed views[i] reads score 94-95%.
    char* viewBase = (char*)this + mViewportDepth * 0x230;
    float x = *(float*)(viewBase + 0x6D20);
    float y = *(float*)(viewBase + 0x6D24);
    float w = *(float*)(viewBase + 0x6D28);
    float viewHeight = *(float*)(viewBase + 0x6D2C);
#else
    float x = viewEntry->mWindow[0];
    float y = viewEntry->mWindow[1];
    float w = viewEntry->mWindow[2];
    float viewHeight = viewEntry->mWindow[3];
#endif /* RETAIL_VTABLES */
    float zlo, zhi, zscale;
    if (mCurrentZBFormat == kGS_PSMZ24) {
        zscale = 16777215.0f;
        zlo = -8388467.5f;
        zhi = 8388467.5f;
    } else {
        zscale = 65535.0f;
        zlo = -32767.5f;
        zhi = 32767.5f;
    }
    mPerspFar = zFar;
    mPerspFov = fov;
    unsigned height = GetScreenHeight();
    unsigned width = GetScreenWidth();
    float aspect = (float)height * 1.3333334f / (float)width;
    float sinFov, cosFov;
    fSinCos(fov, sinFov, cosFov);
    float sx = (w * 0.5f) / (sinFov / cosFov);
    float sy = sx * aspect;
    ClampScale6C58(this, sx, sy);
    float offX = 32768.0f - (float)(GetScreenWidth() * 8);
    float offY = 32768.0f - (float)(GetScreenHeight() * 8);
    float zA = (-zscale * zNear) / (zFar - zNear);
    (*(sPtMatrix_6C58*)&mScreenMatrix).m[0][0] = sx * 16.0f;
    (*(sPtMatrix_6C58*)&mScreenMatrix).m[1][0] = 0.0f;
    (*(sPtMatrix_6C58*)&mScreenMatrix).m[2][0] = (w * 0.5f + x) * 16.0f + offX;
    (*(sPtMatrix_6C58*)&mScreenMatrix).m[3][0] = 0.0f;
    (*(sPtMatrix_6C58*)&mScreenMatrix).m[0][1] = 0.0f;
    (*(sPtMatrix_6C58*)&mScreenMatrix).m[1][1] = -sy * 16.0f;
    (*(sPtMatrix_6C58*)&mScreenMatrix).m[2][1] = (viewHeight * 0.5f + y) * 16.0f + offY;
    (*(sPtMatrix_6C58*)&mScreenMatrix).m[3][1] = 0.0f;
    (*(sPtMatrix_6C58*)&mScreenMatrix).m[0][2] = 0.0f;
    (*(sPtMatrix_6C58*)&mScreenMatrix).m[1][2] = 0.0f;
    (*(sPtMatrix_6C58*)&mScreenMatrix).m[2][2] = zA;
    float zB = -zFar * zA + viewEntry->mZBias;
    (*(sPtMatrix_6C58*)&mScreenMatrix).m[3][2] = zB;
    (*(sPtMatrix_6C58*)&mScreenMatrix).m[0][3] = 0.0f;
    (*(sPtMatrix_6C58*)&mScreenMatrix).m[1][3] = 0.0f;
    (*(sPtMatrix_6C58*)&mScreenMatrix).m[2][3] = 1.0f;
    (*(sPtMatrix_6C58*)&mScreenMatrix).m[3][3] = 0.0f;
    ((float*)&(mClipMin).x)[0] = x * 16.0f + offX;
    ((float*)&(mClipMin).x)[1] = y * 16.0f + offY;
    ((float*)&(mClipMin).x)[2] = zA * zNear + zB;
    ((float*)&(mClipMax).x)[0] = (x + w) * 16.0f + offX;
    ((float*)&(mClipMax).x)[1] = (y + viewHeight) * 16.0f + offY;
    ((float*)&(mClipMax).x)[2] = zA * zFar + zB;
    ((float*)&(mClipMin).x)[3] = 1.0f / zNear;
    ((float*)&(mClipMax).x)[3] = 1.0f / zFar;
    mMatricesValid = 0;
    float aspect2 = aspect * (w / viewHeight);
    float px = 1.0f / tanf(fov);
    float py = 1.0f / tanf(fov) * aspect2;
    ClampScale6C58(this, px, py);
    float sw = (float)GetScreenWidth();
    float cx = (w * 0.5f - sw * 0.5f) + x;
    float sh = (float)GetScreenHeight();
    float cy = (viewHeight * 0.5f - sh * 0.5f) + y;
    float zz = (zFar + zNear) / (zFar - zNear);
    float zw = -(2.0f * zFar * zNear) / (zFar - zNear);
    (*(sPtMatrix_6C58*)&mViewProj).m[0][0] = px;
    (*(sPtMatrix_6C58*)&mViewProj).m[0][1] = 0.0f;
    (*(sPtMatrix_6C58*)&mViewProj).m[0][2] = 0.0f;
    (*(sPtMatrix_6C58*)&mViewProj).m[0][3] = 0.0f;
    (*(sPtMatrix_6C58*)&mViewProj).m[1][0] = 0.0f;
    (*(sPtMatrix_6C58*)&mViewProj).m[1][1] = py;
    (*(sPtMatrix_6C58*)&mViewProj).m[1][2] = 0.0f;
    (*(sPtMatrix_6C58*)&mViewProj).m[1][3] = 0.0f;
    (*(sPtMatrix_6C58*)&mViewProj).m[2][0] = 0.0f;
    (*(sPtMatrix_6C58*)&mViewProj).m[2][1] = 0.0f;
    (*(sPtMatrix_6C58*)&mViewProj).m[2][2] = zz;
    (*(sPtMatrix_6C58*)&mViewProj).m[2][3] = 1.0f;
    (*(sPtMatrix_6C58*)&mViewProj).m[3][0] = 0.0f;
    (*(sPtMatrix_6C58*)&mViewProj).m[3][1] = 0.0f;
    (*(sPtMatrix_6C58*)&mViewProj).m[3][2] = zw;
    (*(sPtMatrix_6C58*)&mViewProj).m[3][3] = 0.0f;
    ((float*)&(mScreenScale).x)[0] = w * 0.5f;
    ((float*)&(mScreenScale).x)[1] = -(viewHeight * 0.5f);
    ((float*)&(mScreenScale).x)[2] = zlo;
    ((float*)&(mScreenScale).x)[3] = 0.0f;
    ((float*)&(mScreenOffset).x)[0] = cx + 2047.5f;
    ((float*)&(mScreenOffset).x)[1] = cy + 2047.5f;
    ((float*)&(mScreenOffset).x)[2] = zhi + viewEntry->mZBias;
    ((float*)&(mScreenOffset).x)[3] = 0.0f;
    float gw = 2048.0f - 2.0f * AbsF(cx);
    float gh = 2048.0f - 2.0f * AbsF(cy);
    (*(sPtMatrix_6C58*)&mView).m[0][0] = (w / gw) * px;
    (*(sPtMatrix_6C58*)&mView).m[0][1] = 0.0f;
    (*(sPtMatrix_6C58*)&mView).m[0][2] = 0.0f;
    (*(sPtMatrix_6C58*)&mView).m[0][3] = 0.0f;
    (*(sPtMatrix_6C58*)&mView).m[1][0] = 0.0f;
    (*(sPtMatrix_6C58*)&mView).m[1][1] = (viewHeight / gh) * py;
    (*(sPtMatrix_6C58*)&mView).m[1][2] = 0.0f;
    (*(sPtMatrix_6C58*)&mView).m[1][3] = 0.0f;
    (*(sPtMatrix_6C58*)&mView).m[2][0] = 0.0f;
    (*(sPtMatrix_6C58*)&mView).m[2][1] = 0.0f;
    (*(sPtMatrix_6C58*)&mView).m[2][2] = zz;
    (*(sPtMatrix_6C58*)&mView).m[2][3] = 1.0f;
    (*(sPtMatrix_6C58*)&mView).m[3][0] = 0.0f;
    (*(sPtMatrix_6C58*)&mView).m[3][1] = 0.0f;
    (*(sPtMatrix_6C58*)&mView).m[3][2] = zw;
    (*(sPtMatrix_6C58*)&mView).m[3][3] = 0.0f;
    ((float*)&(mGuardScale).x)[0] = gw * 0.5f;
    ((float*)&(mGuardScale).x)[1] = -(gh * 0.5f);
    ((float*)&(mGuardScale).x)[2] = zlo;
    ((float*)&(mGuardScale).x)[3] = 0.0f;
    ((float*)&(mGuardOffset).x)[0] = cx + 2047.5f;
    ((float*)&(mGuardOffset).x)[1] = cy + 2047.5f;
    ((float*)&(mGuardOffset).x)[2] = zhi + viewEntry->mZBias;
    ((float*)&(mGuardOffset).x)[3] = 0.0f;
    setClippedScissor(x, y, w, viewHeight);
    mSortZFar = 40000.0f;
    ((float*)&(mSortZScale).x)[0] = 1023.0f;
    ((float*)&(mSortZScale).x)[1] = 0.0f;
    ((float*)&(mSortZScale).x)[2] = 0.0f;
    ((float*)&(mSortZScale).x)[3] = 1023.0f / 40000.0f;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", SetViewportZBias__15cPS2GraphicsManfRC8t4Vector);
#ifdef SKIP_ASM
// (t4Vector, the t4Vector with constructors, is defined with cPlayerShadow::AddShadow above.)





extern "C" void computeMatrices__15cPS2GraphicsMan(cPS2GraphicsMan* self);

static inline float DepthOffset7278(cPS2GraphicsMan* self, const t4Vector& pos, float dist)
{
    if (dist != 0.0f) {
    t4Vector dir(self->mCurrentView->row[0].z, self->mCurrentView->row[1].z, self->mCurrentView->row[2].z, 0.0f);
    t4Vector a = self->mNetMatrix * pos;
    t4Vector c = self->mNetMatrix * (pos + dir * dist);
    float za = a.z / a.w;
    float zc = c.z / c.w;
    if (-1.0f <= za && za <= 1.0f && -1.0f <= zc && zc <= 1.0f) {
        return self->mScreenScale.z * (zc - za);
    }
    }
    return 0.0f;
}

/**
 * Sets a depth bias for the current viewport from a world position and a world-space distance.
 *
 * Updates the clip matrices first when they are stale. The offset comes from DepthOffset7278(); when it differs from
 * the viewport's stored depth it is saved there and added to 32767.5 (8388467.5 when the mode word is kGS_PSMZ24) to
 * give the two Z constants at +0x58F8 and +0x5858, and texReady is cleared so the state is re-sent.
 *
 * @param pos  the world position the bias is measured at
 * @param dist  the bias distance in world units
 */
void cPS2GraphicsMan::SetViewportZBias(float dist, const t4Vector& pos)
{
    sViewportStack* view = &((&mViewportStack[0]))[mViewportDepth];
    if (mMatricesValid == 0) {
        computeMatrices();
    }
    float depthOffset = DepthOffset7278(this, pos, dist);
    if (depthOffset != view->mZBias) {
        view->mZBias = depthOffset;
        float k = 32767.5f;
        if (mCurrentZBFormat == kGS_PSMZ24) {
            k = 8388467.5f;
        }
        mScreenOffset.z = k + depthOffset;
        mGuardOffset.z = k + view->mZBias;
        mMatricesValid = 0;
    }
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", SetViewportOrthographic__15cPS2GraphicsManffffffii);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// 4x4 float matrix (POD, 16-byte aligned).
struct sPtMatrix_7458 {
    float m[4][4];
} __attribute__((aligned(16)));

// Four floats as an aligned array (indexed access; same bytes as t4Vector).
struct sPtQuadF_7458 {
    float v[4];
} __attribute__((aligned(16)));

// PORT: SN abs.s asm helper (PS2 FPU).
// Depth-buffer range of the current Z format (0x31 = 24-bit Z).
static inline void ZScale7458(cPS2GraphicsMan* self, float& zscale)
{
    if (self->mCurrentZBFormat == 0x31) {
        zscale = 16777215.0f;
    } else {
        zscale = 65535.0f;
    }
}

/**
 * Sets an orthographic projection mapping the box from (@p cx, @p cy), @p fx wide and @p fy high, onto the current
 * viewport.
 *
 * Marks the stack entry orthographic (mProjectionType = 1) and stores @p zNear and @p zFar in it. The viewport
 * rectangle comes from mViewportStack[mViewportDepth] (x, y, w, h); the depth range is 2^24 - 1 when mCurrentZBFormat
 * is 0x31 (24-bit Z), else 65535, and offX/offY = 32768 - 8 * the slot 10/11 screen width/height place the screen in
 * the GS's 4096 space (1/16 pixels). It writes mScreenMatrix (scale w / @p fx * 16 and h / @p fy * 16, depth -range /
 * (zFar - zNear)), the screen bounds mClipMin/mClipMax, mViewProj (2 / @p fx, 2 / @p fy, offset -1), mScreenScale and
 * mScreenOffset, and the guard-band mView, mGuardScale and mGuardOffset, and clears mMatricesValid.
 *
 * Then cPS2GraphicsMan::setClippedScissor sets the scissor to the viewport, mSortZFar = 40000 and mSortZScale = (1023, 0, 0, 1023 / 40000).
 * Slot 26 of cPS2GraphicsMan_vtbl.
 *
 * @param cx  the box's left edge
 * @param cy  the box's top edge
 * @param fx  the box width
 * @param fy  the box height
 * @param zNear  the near depth
 * @param zFar  the far depth
 */
void cPS2GraphicsMan::SetViewportOrthographic(float cx, float cy, float fx, float fy, float zNear, float zFar, int, int)
{
    sViewportStack* viewEntry = &((&mViewportStack[0]))[mViewportDepth];
    viewEntry->mProjectionType = 1;
    viewEntry->mProjParams[0] = zNear;
    viewEntry->mProjParams[1] = zFar;
#if RETAIL_VTABLES
    // PORT: int-arithmetic view address, as in the perspective sibling cPS2GraphicsMan::SetViewportPerspective.
    char* viewBase = (char*)this + mViewportDepth * 0x230;
    float x = *(float*)(viewBase + 0x6D20);
    float y = *(float*)(viewBase + 0x6D24);
    float w = *(float*)(viewBase + 0x6D28);
    float viewHeight = *(float*)(viewBase + 0x6D2C);
#else
    float x = viewEntry->mWindow[0];
    float y = viewEntry->mWindow[1];
    float w = viewEntry->mWindow[2];
    float viewHeight = viewEntry->mWindow[3];
#endif /* RETAIL_VTABLES */
    float zscale;
    ZScale7458(this, zscale);
    float offX = 32768.0f - (float)(GetScreenWidth() * 8);
    float offY = 32768.0f - (float)(GetScreenHeight() * 8);
    float sx = w / fx * 16.0f;
    float sy = viewHeight / fy * 16.0f;

    float zA = -zscale / (zFar - zNear);
    float zB = -zFar * zA;
    (*(sPtMatrix_6C58*)&mScreenMatrix).m[0][0] = sx;
    (*(sPtMatrix_6C58*)&mScreenMatrix).m[1][0] = 0.0f;
    (*(sPtMatrix_6C58*)&mScreenMatrix).m[2][0] = 0.0f;
    (*(sPtMatrix_6C58*)&mScreenMatrix).m[3][0] = x * 16.0f - sx * cx + offX;
    (*(sPtMatrix_6C58*)&mScreenMatrix).m[0][1] = 0.0f;
    (*(sPtMatrix_6C58*)&mScreenMatrix).m[1][1] = sy;
    (*(sPtMatrix_6C58*)&mScreenMatrix).m[2][1] = 0.0f;
    (*(sPtMatrix_6C58*)&mScreenMatrix).m[3][1] = y * 16.0f - sy * cy + offY;
    (*(sPtMatrix_6C58*)&mScreenMatrix).m[0][2] = 0.0f;
    (*(sPtMatrix_6C58*)&mScreenMatrix).m[1][2] = 0.0f;
    (*(sPtMatrix_6C58*)&mScreenMatrix).m[2][2] = zA;
    (*(sPtMatrix_6C58*)&mScreenMatrix).m[3][2] = zB;
    (*(sPtMatrix_6C58*)&mScreenMatrix).m[0][3] = 0.0f;
    (*(sPtMatrix_6C58*)&mScreenMatrix).m[1][3] = 0.0f;
    (*(sPtMatrix_6C58*)&mScreenMatrix).m[2][3] = 0.0f;
    (*(sPtMatrix_6C58*)&mScreenMatrix).m[3][3] = 1.0f;
    ((float*)&(mClipMin).x)[0] = x * 16.0f + offX;
    ((float*)&(mClipMin).x)[1] = y * 16.0f + offY;
    ((float*)&(mClipMin).x)[2] = zA * zNear + zB;
    ((float*)&(mClipMin).x)[3] = 1.0f;
    ((float*)&(mClipMax).x)[0] = (x + w) * 16.0f + offX;
    ((float*)&(mClipMax).x)[1] = (y + viewHeight) * 16.0f + offY;
    ((float*)&(mClipMax).x)[2] = zA * zFar + zB;
    ((float*)&(mClipMax).x)[3] = 1.0f;
    mMatricesValid = 0;
    float zlo, zhi;
    if (mCurrentZBFormat == kGS_PSMZ24) {
        zlo = -8388467.5f;
        zhi = 8388467.5f;
    } else {
        zlo = -32767.5f;
        zhi = 32767.5f;
    }
    float px = 2.0f / fx;
    float py = 2.0f / fy;
    float sw = (float)GetScreenWidth();
    float ox = (w * 0.5f - sw * 0.5f) + x;
    float sh = (float)GetScreenHeight();
    float oy = (viewHeight * 0.5f - sh * 0.5f) + y;
    float zz = 2.0f / (zFar - zNear);
    float zw = -(zFar + zNear) / (zFar - zNear);
    (*(sPtMatrix_6C58*)&mViewProj).m[0][0] = px;
    (*(sPtMatrix_6C58*)&mViewProj).m[0][1] = 0.0f;
    (*(sPtMatrix_6C58*)&mViewProj).m[0][2] = 0.0f;
    (*(sPtMatrix_6C58*)&mViewProj).m[0][3] = 0.0f;
    (*(sPtMatrix_6C58*)&mViewProj).m[1][0] = 0.0f;
    (*(sPtMatrix_6C58*)&mViewProj).m[1][1] = py;
    (*(sPtMatrix_6C58*)&mViewProj).m[1][2] = 0.0f;
    (*(sPtMatrix_6C58*)&mViewProj).m[1][3] = 0.0f;
    (*(sPtMatrix_6C58*)&mViewProj).m[2][0] = 0.0f;
    (*(sPtMatrix_6C58*)&mViewProj).m[2][1] = 0.0f;
    (*(sPtMatrix_6C58*)&mViewProj).m[2][2] = zz;
    (*(sPtMatrix_6C58*)&mViewProj).m[2][3] = 0.0f;
    (*(sPtMatrix_6C58*)&mViewProj).m[3][0] = -1.0f;
    (*(sPtMatrix_6C58*)&mViewProj).m[3][1] = -1.0f;
    (*(sPtMatrix_6C58*)&mViewProj).m[3][2] = zw;
    (*(sPtMatrix_6C58*)&mViewProj).m[3][3] = 1.0f;
    ((float*)&(mScreenScale).x)[0] = w * 0.5f;
    ((float*)&(mScreenScale).x)[1] = viewHeight * 0.5f;
    ((float*)&(mScreenScale).x)[2] = zlo;
    ((float*)&(mScreenScale).x)[3] = 0.0f;
    float tx = (ox + 2047.5f) - cx * w / fx;
    float ty = (oy + 2047.5f) - cy * viewHeight / fy;
    ((float*)&(mScreenOffset).x)[0] = tx;
    ((float*)&(mScreenOffset).x)[1] = ty;
    ((float*)&(mScreenOffset).x)[2] = zhi;
    ((float*)&(mScreenOffset).x)[3] = 0.0f;
    float gw = 2048.0f - 2.0f * AbsF(ox);
    float gh = 2048.0f - 2.0f * AbsF(oy);
    float gx = w / gw;
    float gy = viewHeight / gh;
    (*(sPtMatrix_6C58*)&mView).m[0][0] = gx * px;
    (*(sPtMatrix_6C58*)&mView).m[0][1] = 0.0f;
    (*(sPtMatrix_6C58*)&mView).m[0][2] = 0.0f;
    (*(sPtMatrix_6C58*)&mView).m[0][3] = 0.0f;
    (*(sPtMatrix_6C58*)&mView).m[1][0] = 0.0f;
    (*(sPtMatrix_6C58*)&mView).m[1][1] = gy * py;
    (*(sPtMatrix_6C58*)&mView).m[1][2] = 0.0f;
    (*(sPtMatrix_6C58*)&mView).m[1][3] = 0.0f;
    (*(sPtMatrix_6C58*)&mView).m[2][0] = 0.0f;
    (*(sPtMatrix_6C58*)&mView).m[2][1] = 0.0f;
    (*(sPtMatrix_6C58*)&mView).m[2][2] = zz;
    (*(sPtMatrix_6C58*)&mView).m[2][3] = 0.0f;
    (*(sPtMatrix_6C58*)&mView).m[3][0] = -gx;
    (*(sPtMatrix_6C58*)&mView).m[3][1] = -gy;
    (*(sPtMatrix_6C58*)&mView).m[3][2] = zw;
    (*(sPtMatrix_6C58*)&mView).m[3][3] = 1.0f;
    ((float*)&(mGuardScale).x)[0] = gw * 0.5f;
    ((float*)&(mGuardScale).x)[1] = gh * 0.5f;
    ((float*)&(mGuardScale).x)[2] = zlo;
    ((float*)&(mGuardScale).x)[3] = 0.0f;
    ((float*)&(mGuardOffset).x)[0] = tx;
    ((float*)&(mGuardOffset).x)[1] = ty;
    ((float*)&(mGuardOffset).x)[2] = zhi;
    ((float*)&(mGuardOffset).x)[3] = 0.0f;
    this->setClippedScissor(x, y, w, viewHeight);
    mSortZFar = 40000.0f;
    ((float*)&(mSortZScale).x)[0] = 1023.0f;
    ((float*)&(mSortZScale).x)[1] = 0.0f;
    ((float*)&(mSortZScale).x)[2] = 0.0f;
    ((float*)&(mSortZScale).x)[3] = 1023.0f / 40000.0f;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", SetTVDisplayFormat__15cPS2GraphicsMani);
#ifdef SKIP_ASM
/**
 * Sets the TV display format (mTVDisplayFormat) from a format number.
 *
 * Stores @p mode in mDisplayFormat, then: 0 (GM_FULLSCREEN) sets mfTVYOffset 0 and mfTVYScale, mfXAspectAdjust,
 * mfYAspectAdjust 1; 1 (GM_WIDESCREEN, letterboxed) sets the offset 0.125 and the three scales 0.75; 2 (GM_ANIMORPHIC)
 * sets mfXAspectAdjust 0.75, the offset 0 and the other two 1. Other values change only mDisplayFormat. Slot 40 of
 * cPS2GraphicsMan_vtbl.
 *
 * @param mode  the display format (GMDisplayFormat): 0 full screen, 1 widescreen (letterbox), 2 anamorphic
 */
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
/**
 * Sets the TV display format by copying the 0x14-byte tTVDisplayFormat @p src into mTVDisplayFormat.
 *
 * Slot 41 of cPS2GraphicsMan_vtbl.
 *
 * @param src  the format to copy (mode, y offset and scale, x and y aspect adjust)
 */
void cPS2GraphicsMan::SetTVDisplayFormat1(const tTVDisplayFormat& src)
{
    mTVDisplayFormat = src;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", DrawFrame__15cPS2GraphicsMan);
#ifdef SKIP_ASM
struct sRect_7A10 {
    float x, y, w, h;
    sRect_7A10(float ax, float ay, float aw, float ah) : x(ax), y(ay), w(aw), h(ah) {}
};


extern "C" void cPS2DeferManager_buildDmaChains(void* ring, unsigned int* a, int* x, unsigned int* b, int* y);
extern "C" void InvalidDCache(unsigned int start, unsigned int end);

// old-style g++ 2.x vtable entry
struct sVEnt_7A10 {
    short delta;
    short index;
    void (*fn)(void*, const sRect_7A10&, int);
};

// Resets the viewport to the whole screen: SetViewportWindow1 (slot 24) with (0, 0, screen width, screen height).
static inline void ResetViewport_7A10(cPS2GraphicsMan* gfx)
{
#if RETAIL_VTABLES
    sVEnt_7A10* vt = (sVEnt_7A10*)VPTR_OF(cGraphicsMan, gfx);
    void (**pf)(void*, const sRect_7A10&, int) = &vt[24].fn;
    (*pf)(vthis(gfx, vt[24]), sRect_7A10(0.0f, 0.0f, (float)gfx->GetScreenWidth(), (float)gfx->GetScreenHeight()), 1);
#else
    tRect whole;
    whole.X = 0.0f;
    whole.Y = 0.0f;
    whole.W = (float)gfx->GetScreenWidth();
    whole.H = (float)gfx->GetScreenHeight();
    gfx->SetViewportWindow1(whole, 1);
#endif /* RETAIL_VTABLES */
}

/**
 * Ends the frame: queues this frame's packets for the kick thread and switches to the other packet buffer.
 *
 * Resets the viewport to the whole screen (SetViewportWindow1) and calls RestoreFrameLock, then
 * cPS2DeferManager_buildDmaChains on the render ring; waits on mQueueMutex (+0x5ACC), stores the packet-buffer words at
 * +0x5AA4..+0x5AB4, signals mQueueMutex and mKickSema (+0x5AC8), swaps the double-buffered packet pointers around
 * +0x5A00..+0x5A24, calls InvalidDCache on the new buffer ranges, resets the draw state to
 * sDrawState_s_defaultDrawState, calls cPS2DeferManager::resetFrame on the ring and resets the viewport again.
 */
void cPS2GraphicsMan::DrawFrame()
{
    cPS2GraphicsMan* gfxBase = this;
    ResetViewport_7A10(this);
    RestoreFrameLock();
    unsigned int vif1 = gfxBase->mVifCursor;
    unsigned int gif1 = gfxBase->mGifCursor;
    int vif2;
    int gif2;
    cPS2DeferManager_buildDmaChains(gfxBase->mpDeferMan, (unsigned int*)(&gfxBase->mVifCursor), &vif2, (unsigned int*)(&gfxBase->mGifCursor), &gif2);
    WaitSema(gfxBase->mQueueMutex);
    // bufState[2] (+0x5A90) and queuedIndex (+0x5AA4) are shared with the DMA kick thread
    // (cPS2GraphicsMan::runDmaKickThread) and the VIF1 DMA interrupt: volatile, like cPS2GraphicsMan::claimBuildBuffer's bufState.
    volatile int* bufState = (volatile int*)(&gfxBase->mBufState[0]);
    gfxBase->mQueuedIndex = gfxBase->mBuildIndex;
    volatile int* state = &bufState[gfxBase->mQueuedIndex];
    gfxBase->mQueuedVif1 = vif1;
    gfxBase->mQueuedVif2 = vif2;
    gfxBase->mQueuedGif1 = gif1;
    gfxBase->mQueuedGif2 = gif2;
    *state = cPS2GraphicsMan::kBuf_Queued;
    SignalSema(gfxBase->mQueueMutex);
    SignalSema(gfxBase->mKickSema);
    gfxBase->mBuildIndex = gfxBase->mBuildIndex == 0;
    gfxBase->mGifBuildIndex = gfxBase->mGifBuildIndex == 0;
    gfxBase->mVifCursor = gfxBase->mVifHalfStart = gfxBase->mVifBuffBase + gfxBase->mBuildIndex * 0xCCC80;
    gfxBase->mGifCursor = gfxBase->mGifHalfStart = gfxBase->mGifBuffBase + gfxBase->mGifBuildIndex * 0x26600;
    InvalidDCache(gfxBase->mVifCursor, gfxBase->mVifCursor + 0xCCC80);
    InvalidDCache(gfxBase->mGifCursor, gfxBase->mGifCursor + 0x26600);
    *gfxBase->m_pCurrentDrawState = sDrawState::s_defaultDrawState;
    gfxBase->mpDeferMan->resetFrame();
    gfxBase->mTexMan->func_003673D0();
    ResetViewport_7A10(this);
    func_00361F90(cPS2GraphicsMan::intcHandlerTable);
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", cPS2GraphicsMan_DrawSprite);
#ifdef SKIP_ASM
// PORT: 128-bit GPR quadword (TImode); the PC port needs a 16-byte struct.
typedef int cQuad_7CF0 __attribute__((mode(TI)));


// Guard-band outcode of a projected point (as cPS2GraphicsMan::GetOutCode).
static inline int ClipCode_7CF0(cPS2GraphicsMan* self, const t4Vector& v)
{
    int code = 0;
    if (v.x < self->mClipMin.x) {
        code |= 2;
    }
    if (self->mClipMax.x < v.x) {
        code |= 1;
    }
    if (v.y < self->mClipMin.y) {
        code |= 8;
    }
    if (self->mClipMax.y < v.y) {
        code |= 4;
    }
    if (v.w < 0.0f) {
        code ^= 0x2F;
    } else {
        if (v.z > self->mClipMin.z) {
            code |= 0x20;
        }
        if (v.z < self->mClipMax.z) {
            code |= 0x10;
        }
    }
    return code;
}

/**
 * Draws a screen-facing textured sprite centred on a world position.
 *
 * Projects @p pos with the clip matrix, divides by w, scales @p size by the projection's x and y scale, and returns
 * early when both corners fall outside the same clip plane; otherwise it emits the sprite with the given UVs and
 * colour.
 *
 * @param pos  the sprite centre in world space
 * @param size  the half width and half height
 * @param uv0  the top-left texture coordinate
 * @param uv1  the bottom-right texture coordinate
 * @param col  the colour
 */
// PORT: uncached (0x30000000) pointers held in int.
// Emits one screen-aligned sprite (GS SPRITE, ST + RGBAQ + two XYZ2) centred on pos.
extern "C" void cPS2GraphicsMan_DrawSprite(cPS2GraphicsMan* self, t4Vector* pos, float* size, int* uv0, int* uv1,
    float* col)
{
    if (self->mMatricesValid == 0) {
        self->computeMatrices();
    }
    t4Vector clipPos = self->mScreenWorld * *pos;
    float sw = size[0];
    float sh = size[1];
    float w = 1.0f / clipPos.w;
    float sx = self->mScreenMatrix.row[0].x * sw;
    float sy = self->mScreenMatrix.row[1].y * sh;
    clipPos.x *= w;
    clipPos.y *= w;
    clipPos.w = w;
    t4Vector halfSize;
    halfSize.x = sx * w;
    halfSize.y = sy * w;
    halfSize.z = 0.0f;
    halfSize.w = 0.0f;
    t4Vector lo = clipPos - halfSize;
    t4Vector hi = clipPos + halfSize;
    if (ClipCode_7CF0(self, lo) & ClipCode_7CF0(self, hi)) {
        return;
    }

    float gsQ = 1.0f;
    unsigned int buf = self->mVifCursor;
    // ORIGINAL-PTR: the GIF packet and the defer record are written through the EE's uncached-accelerated alias
    // (address | 0x30000000, a hardware address segment)
    ulong* packet = (ulong*)(buf | 0x30000000);
    *(cQuad_7CF0*)packet = 0x10000005;
    packet[2] = 0;
    packet[3] = (ulong)0x50000004 << 32;
    packet[4] = ((ulong)0x64000000 << 32) | 0x8001;
    packet[5] = 0x525120;
    packet[6] = 94;
    packet[7] = (ulong)uv0[0] | ((ulong)uv0[1] << 32);
    packet[8] = (ulong)(int)(col[1] * 128.0f) | ((ulong)(int)(col[2] * 128.0f) << 8) |
           ((ulong)(int)(col[3] * 128.0f) << 16) | ((ulong)(int)(col[0] * 128.0f) << 24) |
           ((ulong)*(unsigned int*)&gsQ << 32);
    packet[9] = (ulong)(int)lo.x | ((ulong)(int)lo.y << 16) | ((ulong)(int)(lo.z * lo.w) << 32);
    packet[10] = (ulong)uv1[0] | ((ulong)uv1[1] << 32);
    packet[11] = (ulong)(int)hi.x | ((ulong)(int)hi.y << 16) | ((ulong)(int)(hi.z * hi.w) << 32);
    packet += 12;
    unsigned int next = (unsigned int)packet & 0x0FFFFFFF;
    self->mVifCursor = next;
    cPS2DeferManager* ring = self->mpDeferMan;
    sDrawState* rs = self->m_pCurrentDrawState;
    if (ring->mNumSubmitDMA < 2600) {
        rs->m_bitGroups[2] = ((int)rs->m_bitGroups[2] & ~0x1F) | (ring->mActivePortIndex & 0x1F);
        int key = ring->mActiveViewIndex;
        tDeferSubmit* ringEntry =
            (tDeferSubmit*)((ring->mNumSubmitDMA++ << 7) + ((unsigned int)ring->mSubmits | 0x30000000));
        ringEntry->mDrawState = *rs;
        ringEntry->mPacket = buf;
        ringEntry->mTail = next;
        ringEntry->mViewIndex = key;
        ringEntry->mContinuation = 0;
    }
    self->mVifCursor += 0x10;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", cPS2GraphicsMan_DrawRotatedSprite);
#ifdef SKIP_ASM
static inline void Rot_81A0(t4Vector* out, const t4Matrix* m, const t4Vector& v)
{
    float x = v.x * m->row[0].x + v.y * m->row[0].y;
    float y = v.x * m->row[1].x + v.y * m->row[1].y;
    float z = v.x * m->row[2].x + v.y * m->row[2].y;
    float w = v.x * m->row[3].x + v.y * m->row[3].y;
    out->x = x;
    out->y = y;
    out->z = z;
    out->w = w;
}



/**
 * Draws a camera-facing textured sprite rotated about its centre.
 *
 * Builds the two corner axes from the sine and cosine of @p angle (fSinCos) in camera space, scales them by @p
 * size, projects the centre and both axis ends, and forms the four corners from the differences; @p count is the number
 * of passes.
 *
 * @param pos  the sprite centre in world space
 * @param size  the half width and half height
 * @param uv0  the top-left texture coordinate
 * @param uv1  the bottom-right texture coordinate
 * @param col  the colour
 * @param count  the number of passes (On Tour numPass)
 * @param angle  the rotation in radians
 */
// PORT: uncached (0x30000000) pointers held in int.
// Emits count camera-facing rotated sprites (GS tri-strip quads) centred on pos.
extern "C" void cPS2GraphicsMan_DrawRotatedSprite(cPS2GraphicsMan* self, const t4Vector* pos, float* size, int* uv0,
    int* uv1, float* col, int count, float angle)
{
    if (self->mMatricesValid == 0) {
        self->computeMatrices();
    }
    float gsQ = 1.0f;
    t4Vector center = self->GetScreenCoord(*pos);
    float sinAngle, cosAngle;
    fSinCos(angle, sinAngle, cosAngle);
    t4Vector axisU;
    t4Vector axisV(cosAngle, sinAngle, 0.0f, 0.0f);
    Rot_81A0(&axisU, self->mCurrentView, axisV);
    Rot_81A0(&axisV, self->mCurrentView, t4Vector(-axisV.y, axisV.x, axisV.z, axisV.w));
    t4Vector edgeU = *pos + axisU * size[0];
    t4Vector edgeV = *pos + axisV * size[1];
    edgeU.w = gsQ;
    edgeV.w = gsQ;
    t4Vector halfU = self->GetScreenCoord(edgeU) - center;
    t4Vector halfV = self->GetScreenCoord(edgeV) - center;
    t4Vector corner0 = center - halfU - halfV;
    t4Vector corner1 = center + halfU - halfV;
    t4Vector corner2 = center - halfU + halfV;
    t4Vector corner3 = center + halfU + halfV;

    unsigned int buf = self->mVifCursor;
    // ORIGINAL-PTR: the GIF packet and the defer record are written through the EE's uncached-accelerated alias
    // (address | 0x30000000, a hardware address segment)
    ulong* packet = (ulong*)(buf | 0x30000000);
    int xoff = (0x800 - (((unsigned int)self->mFBWidth) >> 1)) << 4;
    int yoff = (0x800 - (((unsigned int)self->mFBHeight) >> 1)) << 4;
    int x0 = xoff + (int)(corner0.x * 16.0f);
    int y0 = yoff + (int)(corner0.y * 16.0f);
    int x1 = xoff + (int)(corner1.x * 16.0f);
    int y1 = yoff + (int)(corner1.y * 16.0f);
    int x2 = xoff + (int)(corner2.x * 16.0f);
    int y2 = yoff + (int)(corner2.y * 16.0f);
    int x3 = xoff + (int)(corner3.x * 16.0f);
    int y3 = yoff + (int)(corner3.y * 16.0f);
    int z = (int)center.z;
    int cr = (int)(col[1] * 128.0f);
    int cg = (int)(col[2] * 128.0f);
    int cb = (int)(col[3] * 128.0f);
    int ca = (int)(col[0] * 128.0f);
    for (int i = 0; i < count; i++) {
        packet[0] = 0x10000007;
        packet[1] = 0;
        packet[2] = 0;
        packet[3] = (ulong)0x50000006 << 32;
        packet[4] = ((ulong)0xA4000000 << 32) | 0x8001;
        packet[5] = 0x5252525210;
        packet[6] = 84;
        packet[7] = (ulong)cr | ((ulong)cg << 8) | ((ulong)cb << 16) | ((ulong)ca << 24) |
                    ((ulong)*(unsigned int*)&gsQ << 32);
        packet[8] = (ulong)uv0[0] | ((ulong)uv0[1] << 32);
        packet[9] = (ulong)x0 | ((ulong)y0 << 16) | ((ulong)z << 32);
        packet[10] = (ulong)uv1[0] | ((ulong)uv0[1] << 32);
        packet[11] = (ulong)x1 | ((ulong)y1 << 16) | ((ulong)z << 32);
        packet[12] = (ulong)uv0[0] | ((ulong)uv1[1] << 32);
        packet[13] = (ulong)x2 | ((ulong)y2 << 16) | ((ulong)z << 32);
        packet[14] = (ulong)uv1[0] | ((ulong)uv1[1] << 32);
        packet[15] = (ulong)x3 | ((ulong)y3 << 16) | ((ulong)z << 32);
        packet += 16;
    }
    unsigned int next = (unsigned int)packet & 0x0FFFFFFF;
    self->mVifCursor = next;
    cPS2DeferManager* ring = self->mpDeferMan;
    sDrawState* rs = self->m_pCurrentDrawState;
    if (ring->mNumSubmitDMA < 2600) {
        rs->m_bitGroups[2] = (((int)rs->m_bitGroups[2]) & ~0x1F) | (ring->mActivePortIndex & 0x1F);
        int key = ring->mActiveViewIndex;
        tDeferSubmit* ringEntry = (tDeferSubmit*)((ring->mNumSubmitDMA++ << 7) + ((unsigned int)((&ring->mSubmits[0])) | 0x30000000));
        ringEntry->mDrawState = *rs;
        ringEntry->mPacket = buf;
        ringEntry->mTail = next;
        ringEntry->mViewIndex = key;
        ringEntry->mContinuation = 0;
    }
    self->mVifCursor += 0x10;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", DrawString3D__15cPS2GraphicsManR5cFontffPCcffffRC5tARGBf);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
#include "bx/math3d.h"
struct sPtRenderState {
    int m_bitGroups[4];             // 0x00 [O] sDrawState::m_bitGroups (the draw state's bit words)
    short tex;
    short pad;
};

// One 0x80-byte entry of the graphics manager's draw ring (ring at 0x18F0): its render state, packet buffer, link
// and sort key.
struct sPtRingEnt {
    sPtRenderState rs;       // 0x00
    unsigned int buf;        // 0x14
    unsigned int next;       // 0x18
    short key;               // 0x1C
    short flag;              // 0x1E
    char pad_0x20[0x60];
};

union uPtFloatBits {
    float f;
    int i;
};

typedef int cQuad128_CF0 __attribute__((mode(TI)));

static inline int Bits_CF0(float f)
{
    uPtFloatBits u;
    u.f = f;
    return u.i;
}




// Homogeneous position (w given) with a const-reference ctor: its stores, w included, go straight to the stack
// slot, where the by-value t4Vector ctor keeps `this` in a register for a constant w.
struct t4VectorRefInit : t4Vector {
    t4VectorRefInit(const float& ax, const float& ay, const float& az, const float& aw)
    {
        x = ax;
        y = ay;
        z = az;
        w = aw;
    }
};

// Stores a two-float pair (uv, half size); both values are computed before either store.
static inline void Set2_8808(float* d, float a, float b)
{
    d[0] = a;
    d[1] = b;
}

// Glyph lookup: direct index for [first, last], binary search above, default glyph if not found.
static inline tGlyph* Find8808(cFont* f, int c)
{
    if (c < f->FirstCode)
        return 0;
    if (c <= f->LastLinearCode)
        return (f->Glyphs) + c - f->FirstCode;
    int lo = f->LastLinearCode - f->FirstCode;
    int hi = f->NumGlyphs;
    do {
        int mid = (lo + hi) >> 1;
        tGlyph* p = f->Glyphs + mid;
        if (c == p->code)
            return p;
        if (c < p->code)
            hi = mid;
        else
            lo = mid + 1;
    } while (lo < hi);
    return (f->MissingGlyph);
}

/**
 * Draws string @p text in @p font as one textured sprite per glyph, queued as a single GS packet.
 *
 * Rebuilds the matrices first (cPS2GraphicsMan::computeMatrices) when mMatricesValid is 0. Each character's glyph is found by code (direct
 * index from FirstCode to LastLinearCode, then a binary search, else MissingGlyph). When the current viewport is
 * orthographic (word +0x20 of mViewportStack[mViewportDepth] non-zero) the corners are scaled and offset by
 * mScreenMatrix directly; otherwise each glyph's centre goes through mScreenWorld with a perspective divide and the
 * half-size is scaled by 1/w. UVs are the glyph's u/v times @p su and @p sv, and @p x advances by the glyph advance
 * times @p sx.
 *
 * The packet at mVifCursor (uncached) holds a DMA cnt tag, a VIF DIRECT code, PRIM 0x56 (sprite, textured, blended)
 * with RGBAQ R, G, B = @p color's R, G, B * 204, A = its A * 128, Q = 1, and a REGLIST GIF tag of ST/XYZ2 pairs. Then,
 * while mpDeferMan holds fewer than 2600 entries, a 0x80-byte entry is appended to it with the current draw state
 * (*m_pCurrentDrawState, low 5 bits of its third word from the manager's mActivePortIndex), the packet's start and
 * end and the view index mActiveViewIndex. mVifCursor moves past the packet. Slot 80 of cPS2GraphicsMan_vtbl.
 *
 * @param font  the font (cFont layout)
 * @param text  the zero-terminated string
 * @param color  the colour {a, r, g, b} in 0..1
 * @param x  the left edge
 * @param y  the top edge
 * @param sx  horizontal scale
 * @param sy  vertical scale
 * @param su  texture u scale
 * @param sv  texture v scale
 * @param z  the depth
 */
// PORT: PS2-only GS packet build and VU0 inline asm; uncached (0x30000000) pointers.
void cPS2GraphicsMan::DrawString3D(cFont& font, float x, float y, const char* text, float sx, float sy, float su,
                                   float sv, const tARGB& color, float z)
{
    if (mMatricesValid == 0) {
        computeMatrices();
    }
    unsigned int buf = mVifCursor;
    // ORIGINAL-PTR: the GIF packet and the defer record are written through the EE's uncached-accelerated alias
    // (address | 0x30000000, a hardware address segment)
    ulong* packetHead = (ulong*)(buf | 0x30000000);
    ulong* glyphOut = packetHead + 10;
    int nloop = 0;
    if (((&mViewportStack[0]))[mViewportDepth].mProjectionType != 0) {
        float vz = mScreenMatrix.row[2].z * z + mScreenMatrix.row[3].z;
        t4Vector cornerMin;
        t4Vector cornerMax;
        cornerMin.z = vz;
        cornerMin.w = 1.0f;
        cornerMax.z = vz;
        cornerMax.w = 1.0f;
        for (; *text; text++) {
            tGlyph* glyphRec = Find8808(&font, (unsigned char)*text);
            if (glyphRec) {
                nloop++;
                float uv0[2];
                float uv1[2];
                Set2_8808(uv0, glyphRec->u * su, glyphRec->v * sv);
                Set2_8808(uv1, (glyphRec->u + glyphRec->width) * su, (glyphRec->v + glyphRec->height) * sv);
                cornerMin.x = (x + glyphRec->xoffset * sx) * mScreenMatrix.row[0].x + mScreenMatrix.row[3].x;
                cornerMin.y = (y + glyphRec->yoffset * sy) * mScreenMatrix.row[1].y + mScreenMatrix.row[3].y;
                cornerMax.x = cornerMin.x + glyphRec->width * sx * mScreenMatrix.row[0].x;
                cornerMax.y = cornerMin.y + glyphRec->height * sy * mScreenMatrix.row[1].y;
                glyphOut[0] = Bits_CF0(uv0[0]) | ((int64_t)Bits_CF0(uv0[1]) << 32);
                glyphOut[1] = (int)cornerMin.x | ((int64_t)(int)cornerMin.y << 16) | ((int64_t)(int)cornerMin.z << 32);
                glyphOut[2] = Bits_CF0(uv1[0]) | ((int64_t)Bits_CF0(uv1[1]) << 32);
                glyphOut[3] = (int)cornerMax.x | ((int64_t)(int)cornerMax.y << 16) | ((int64_t)(int)cornerMax.z << 32);
                glyphOut += 4;
                x += glyphRec->advance * sx;
            }
        }
    } else {
        for (; *text; text++) {
            tGlyph* glyphRec = Find8808(&font, (unsigned char)*text);
            if (glyphRec) {
                nloop++;
                float uv0[2];
                float uv1[2];
                float size[2];
                Set2_8808(uv0, glyphRec->u * su, glyphRec->v * sv);
                Set2_8808(uv1, (glyphRec->u + glyphRec->width) * su, (glyphRec->v + glyphRec->height) * sv);
                Set2_8808(size, glyphRec->width * sx * 0.5f, glyphRec->height * sy * 0.5f);
                t4VectorRefInit pos(x + glyphRec->xoffset * sx + size[0], y + glyphRec->yoffset * sy + size[1], z,
                    1.0f);
                t4Vector projCentre = mScreenWorld * pos;
                float inv = 1.0f / projCentre.w;
                projCentre.x *= inv;
                projCentre.y *= inv;
                float dx = mScreenMatrix.row[0].x * size[0] * inv;
                projCentre.w = inv;
                float dy = mScreenMatrix.row[1].y * size[1] * inv;
                t4Vector halfExtent(dx, dy, 0.0f, 0.0f);
                t4Vector cornerMin = projCentre - halfExtent;
                t4Vector cornerMax = projCentre + halfExtent;
                glyphOut[0] = Bits_CF0(uv0[0]) | ((int64_t)Bits_CF0(uv0[1]) << 32);
                glyphOut[1] = (int)cornerMin.x | ((int64_t)(int)cornerMin.y << 16) |
                              ((int64_t)(int)(cornerMin.z * cornerMin.w) << 32);
                glyphOut[2] = Bits_CF0(uv1[0]) | ((int64_t)Bits_CF0(uv1[1]) << 32);
                glyphOut[3] = (int)cornerMax.x | ((int64_t)(int)cornerMax.y << 16) |
                              ((int64_t)(int)(cornerMax.z * cornerMax.w) << 32);
                glyphOut += 4;
                x += glyphRec->advance * sx;
            }
        }
    }
    packetHead[0] = (nloop * 2 + 4) | 0x10000000;
    packetHead[1] = 0;
    packetHead[2] = 0;
    packetHead[3] = (ulong)((nloop * 2 + 3) | 0x50000000U) << 32;
    packetHead[4] = 0x2400000000000001UL;
    packetHead[5] = 0x10;
    packetHead[6] = 86;
    packetHead[7] = (int64_t)(int)(color.R * 204.0f) | ((int64_t)(int)(color.G * 204.0f) << 8) |
           ((int64_t)(int)(color.B * 204.0f) << 16) | ((int64_t)(int)(color.A * 128.0f) << 24) |
           ((int64_t)Bits_CF0(1.0f) << 32);
    packetHead[8] = (ulong)(nloop | 0x8000) | ((ulong)34816 << 47);
    packetHead[9] = 21074;
    unsigned int next = (unsigned int)glyphOut & 0x0FFFFFFF;
    cPS2DeferManager* ring = mpDeferMan;
    sDrawState* rs = m_pCurrentDrawState;
    mVifCursor = next + 0x10;
    if (ring->mNumSubmitDMA < 2600) {
        rs->m_bitGroups[2] = ((int)rs->m_bitGroups[2] & ~0x1F) | (ring->mActivePortIndex & 0x1F);
        int key = ring->mActiveViewIndex;
        tDeferSubmit* ringEntry = (tDeferSubmit*)((ring->mNumSubmitDMA++ << 7)
            + ((unsigned int)ring->mSubmits | 0x30000000));
        ringEntry->mDrawState = *rs;
        ringEntry->mPacket = buf;
        ringEntry->mTail = next;
        ringEntry->mViewIndex = key;
        ringEntry->mContinuation = 0;
    }
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", DrawString3D1__15cPS2GraphicsManR5cFontffPCUsffffRC5tARGBf);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
#include "bx/math3d.h"


// One 0x80-byte entry of the graphics manager's draw ring (ring at 0x18F0): its render state, packet buffer, link
// and sort key.


// The graphics manager draw ring (cPS2GraphicsMan + 0x18F0): entry count, then the 0x80-byte entries from 0x80.




extern "C" ulong* claimBuffer__14cPS2ScratchPadUiii(int dma, unsigned int buf, int a2, int a3);
extern "C" unsigned int flushBufferTo__14cPS2ScratchPadPci(int dma, ulong* p, int a2);
extern int SPRMan_view __asm__("SPRMan");
typedef int cQuad128_CF0 __attribute__((mode(TI)));








// Homogeneous position (w given) with a const-reference ctor: its stores, w included, go straight to the stack
// slot, where the by-value t4Vector ctor keeps `this` in a register for a constant w.
struct sPtPos9028 : t4Vector {
    sPtPos9028(const float& ax, const float& ay, const float& az, const float& aw)
    {
        x = ax;
        y = ay;
        z = az;
        w = aw;
    }
};

// Stores a two-float pair (uv, half size); both values are computed before either store.
static inline void Set2_9028(float* d, float a, float b)
{
    d[0] = a;
    d[1] = b;
}

// Glyph lookup: direct index for [first, last], binary search above, default glyph if not found.
static inline tGlyph* Find9028(cFont* f, int c)
{
    if (c < f->FirstCode)
        return 0;
    if (c <= f->LastLinearCode)
        return (f->Glyphs) + c - f->FirstCode;
    int lo = f->LastLinearCode - f->FirstCode;
    int hi = f->NumGlyphs;
    do {
        int mid = (lo + hi) >> 1;
        tGlyph* p = f->Glyphs + mid;
        if (c == p->code)
            return p;
        if (c < p->code)
            hi = mid;
        else
            lo = mid + 1;
    } while (lo < hi);
    return (f->MissingGlyph);
}

/**
 * Draws the 16-bit character string @p wideText in @p font as one textured sprite per glyph, queued as a single GS packet.
 *
 * The wide-character twin of cPS2GraphicsMan::DrawString3D (slot 80). Rebuilds the matrices first (cPS2GraphicsMan::computeMatrices) when
 * mMatricesValid is 0. Each character's glyph is found by code (direct index from the font's first to last linear code,
 * then a binary search, else the default glyph). When the current viewport is orthographic (word +0x20 of
 * mViewportStack[mViewportDepth] non-zero) the corners are scaled and offset by mScreenMatrix directly; otherwise each
 * glyph's centre goes through mScreenWorld with a perspective divide and its half-size is scaled by 1/w. UVs are the
 * glyph's u/v times @p su and @p sv, and @p x advances by the glyph advance times @p sx.
 *
 * The packet at mVifCursor (uncached) holds a DMA cnt tag, a VIF DIRECT code, PRIM 0x56 (sprite, textured, blended)
 * with RGBAQ R, G, B = @p color's R, G, B * 204, A = its A * 128, Q = 1, and a REGLIST GIF tag of ST/XYZ2 pairs. Then,
 * while mpDeferMan holds fewer than 2600 entries, a 0x80-byte entry is appended with the current draw state (low 5 bits
 * of its third word from the manager's mActivePortIndex), the packet's start and end and the view index
 * mActiveViewIndex. mVifCursor moves past the packet. Slot 81 of cPS2GraphicsMan_vtbl.
 *
 * @param font  the font (cFont layout)
 * @param wideText  the zero-terminated 16-bit character string
 * @param color  the colour {a, r, g, b} in 0..1
 * @param x  the left edge
 * @param y  the top edge
 * @param sx  horizontal scale
 * @param sy  vertical scale
 * @param su  texture u scale
 * @param sv  texture v scale
 * @param z  the depth
 */
// PORT: PS2-only GS packet build and VU0 inline asm; uncached (0x30000000) pointers.
void cPS2GraphicsMan::DrawString3D1(cFont& font, float x, float y, const unsigned short* wideText, float sx, float sy,
                                    float su, float sv, const tARGB& color, float z)
{
    if (mMatricesValid == 0) {
        computeMatrices();
    }
    unsigned int buf = mVifCursor;
    ulong* packetHead = claimBuffer__14cPS2ScratchPadUiii(SPRMan_view, buf, -1, 0);
    ulong* packetCursor = packetHead + 10;
    int nloop = 0;
    if (((&mViewportStack[0]))[mViewportDepth].mProjectionType != 0) {
        float vz = mScreenMatrix.row[2].z * z + mScreenMatrix.row[3].z;
        t4Vector topLeft;
        t4Vector bottomRight;
        topLeft.z = vz;
        topLeft.w = 1.0f;
        bottomRight.z = vz;
        bottomRight.w = 1.0f;
        for (; *wideText; wideText++) {
            tGlyph* glyphInfo = Find9028(&font, *wideText);
            if (glyphInfo) {
                nloop++;
                float uv0[2];
                float uv1[2];
                Set2_9028(uv0, glyphInfo->u * su, glyphInfo->v * sv);
                Set2_9028(uv1, (glyphInfo->u + glyphInfo->width) * su, (glyphInfo->v + glyphInfo->height) * sv);
                topLeft.x = (x + glyphInfo->xoffset * sx) * mScreenMatrix.row[0].x + mScreenMatrix.row[3].x;
                topLeft.y = (y + glyphInfo->yoffset * sy) * mScreenMatrix.row[1].y + mScreenMatrix.row[3].y;
                bottomRight.x = topLeft.x + glyphInfo->width * sx * mScreenMatrix.row[0].x;
                bottomRight.y = topLeft.y + glyphInfo->height * sy * mScreenMatrix.row[1].y;
                packetCursor[0] = Bits_CF0(uv0[0]) | ((int64_t)Bits_CF0(uv0[1]) << 32);
                packetCursor[1] = (int)topLeft.x | ((int64_t)(int)topLeft.y << 16) | ((int64_t)(int)topLeft.z << 32);
                packetCursor[2] = Bits_CF0(uv1[0]) | ((int64_t)Bits_CF0(uv1[1]) << 32);
                packetCursor[3] = (int)bottomRight.x | ((int64_t)(int)bottomRight.y << 16) |
                                  ((int64_t)(int)bottomRight.z << 32);
                packetCursor += 4;
                x += glyphInfo->advance * sx;
            }
        }
    } else {
        for (; *wideText; wideText++) {
            tGlyph* glyphInfo = Find9028(&font, *wideText);
            if (glyphInfo) {
                nloop++;
                float uv0[2];
                float uv1[2];
                float size[2];
                Set2_9028(uv0, glyphInfo->u * su, glyphInfo->v * sv);
                Set2_9028(uv1, (glyphInfo->u + glyphInfo->width) * su, (glyphInfo->v + glyphInfo->height) * sv);
                Set2_9028(size, glyphInfo->width * sx * 0.5f, glyphInfo->height * sy * 0.5f);
                sPtPos9028 pos(x + glyphInfo->xoffset * sx + size[0], y + glyphInfo->yoffset * sy + size[1], z, 1.0f);
                t4Vector screenCentre = mScreenWorld * pos;
                float inv = 1.0f / screenCentre.w;
                screenCentre.x *= inv;
                screenCentre.y *= inv;
                float dx = mScreenMatrix.row[0].x * size[0] * inv;
                screenCentre.w = inv;
                float dy = mScreenMatrix.row[1].y * size[1] * inv;
                t4Vector halfExtent(dx, dy, 0.0f, 0.0f);
                t4Vector topLeft = screenCentre - halfExtent;
                t4Vector bottomRight = screenCentre + halfExtent;
                packetCursor[0] = Bits_CF0(uv0[0]) | ((int64_t)Bits_CF0(uv0[1]) << 32);
                packetCursor[1] = (int)topLeft.x | ((int64_t)(int)topLeft.y << 16) |
                                  ((int64_t)(int)(topLeft.z * topLeft.w) << 32);
                packetCursor[2] = Bits_CF0(uv1[0]) | ((int64_t)Bits_CF0(uv1[1]) << 32);
                packetCursor[3] = (int)bottomRight.x | ((int64_t)(int)bottomRight.y << 16) |
                                  ((int64_t)(int)(bottomRight.z * bottomRight.w) << 32);
                packetCursor += 4;
                x += glyphInfo->advance * sx;
            }
        }
    }
    packetHead[0] = (nloop * 2 + 4) | 0x10000000;
    packetHead[1] = 0;
    packetHead[2] = 0;
    packetHead[3] = (ulong)((nloop * 2 + 3) | 0x50000000U) << 32;
    packetHead[4] = 0x2400000000000001UL;
    packetHead[5] = 0x10;
    packetHead[6] = 86;
    packetHead[7] = (int64_t)(int)(color.R * 204.0f) | ((int64_t)(int)(color.G * 204.0f) << 8) |
           ((int64_t)(int)(color.B * 204.0f) << 16) | ((int64_t)(int)(color.A * 128.0f) << 24) |
           ((int64_t)Bits_CF0(1.0f) << 32);
    packetHead[8] = (ulong)(nloop | 0x8000) | ((ulong)34816 << 47);
    packetHead[9] = 21074;
    unsigned int next = flushBufferTo__14cPS2ScratchPadPci(SPRMan_view, packetCursor, 4);
    cPS2DeferManager* ring = mpDeferMan;
    sPtRenderState* rs = ((sPtRenderState*)m_pCurrentDrawState);
    mVifCursor = next + 0x10;
    if (ring->mNumSubmitDMA < 2600) {
        rs->m_bitGroups[2] = (rs->m_bitGroups[2] & ~0x1F) | (ring->mActivePortIndex & 0x1F);
        int key = ring->mActiveViewIndex;
        sPtRingEnt* deferEntry = (sPtRingEnt*)((ring->mNumSubmitDMA++ << 7)
            + ((unsigned int)ring->mSubmits | 0x30000000));
        deferEntry->rs = *rs;
        deferEntry->buf = buf;
        deferEntry->next = next;
        deferEntry->key = key;
        deferEntry->flag = 0;
    }
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", RenderTriStrip__15cPS2GraphicsManiP9tBxVertexi);
#ifdef SKIP_ASM
struct sPtEnt_9860 {
    sDrawState rs;                  // 0x00
    unsigned int buf;               // 0x14
    unsigned int next;              // 0x18
    short key;                      // 0x1C
    short flag;                     // 0x1E
    char pad_0x20[0x60];
};




extern char D_12B0[];
extern char D_12B8[];

static inline void QueueRecord_9860(cPS2GraphicsMan* self, unsigned int buf, unsigned int next, int flag)
{
    cPS2DeferManager* ring = self->mpDeferMan;
    sDrawState* rs = self->m_pCurrentDrawState;
    if (ring->mNumSubmitDMA < 0xA28) {
        rs->m_bitGroups[2] = (((int)rs->m_bitGroups[2]) & ~0x1F) | (ring->mActivePortIndex & 0x1F);
        int key = ring->mActiveViewIndex;
        sPtEnt_9860* e = (sPtEnt_9860*)((ring->mNumSubmitDMA++ << 7) + ((unsigned int)((sPtEnt_9860*)&ring->mSubmits[0]) | 0x30000000));
        e->rs = *rs;
        e->buf = buf;
        e->next = next;
        e->key = key;
        e->flag = flag;
    }
}

/**
 * Draws a triangle strip.
 *
 * Picks the VU program (D_12B0 once after cPS2GraphicsMan::triStripFirstFlag is set, else D_12B8) and the textured or
 * untextured primitive from the top draw state, then copies the vertices into DMA packets of at most 72 vertices; each
 * new chunk starts again two vertices back so the strip stays connected. Packets that would overflow the buffer are
 * flushed with cPS2ScratchPad::flushBufferTo. The bool argument On Tour has (isstatic) is not read.
 *
 * @param numVerts  the number of vertices (On Tour numverts)
 * @param src  the vertices
 */
// PORT: uncached (0x30000000) pointers and VU microprogram addresses held in int; 64-bit GS words are `ulong`.
void cPS2GraphicsMan::RenderTriStrip(int numVerts, tBxVertex* src, int)
{
    unsigned int prog;
    if (cPS2GraphicsMan::triStripFirstFlag) {
        prog = (unsigned int)D_12B0 >> 3;
    } else {
        prog = (unsigned int)D_12B8 >> 3;
    }
    cPS2GraphicsMan::triStripFirstFlag = 0;
    m_pCurrentDrawState->m_bitGroups[0] = (((int)(m_pCurrentDrawState)->m_bitGroups[0]) & ~0x3C0) | 0xC0;
    (*(int*)&m_pCurrentDrawState->m_bitGroups[3]) &= 0xC0000000;
    if (mMatricesValid == 0) {
        this->computeMatrices();
    }
    int prim;
    ulong regs;
    if (m_pCurrentDrawState->m_textureState.m_texid[0] >= 0) {
        prim = 92;
        regs = 1042;
    } else {
        prim = 76;
        regs = 1055;
    }
    int dma = SPRMan_view;
    unsigned int buf = mVifCursor;
    ulong* packet = claimBuffer__14cPS2ScratchPadUiii(dma, buf, -1, 0);
    int qwc = ((cPS2ScratchPad*)dma)->mBlockSize;
    ulong* end = (ulong*)((char*)packet + qwc * 16);
    for (; numVerts >= 3; ) {
        int k = numVerts < 73 ? numVerts : 72;
        int vertQwords = k * 3;
        numVerts -= k;
        if (packet + (vertQwords + 5) * 2 >= end) {
            int sz = qwc * 16;
            unsigned int newBufAddr = flushBufferTo__14cPS2ScratchPadPci(dma, packet, 4);
            mVifCursor = newBufAddr;
            packet = claimBuffer__14cPS2ScratchPadUiii(dma, newBufAddr, -1, 0);
            end = (ulong*)((char*)packet + sz);
        }
        packet[0] = (vertQwords + 4) | 0x10000000;
        packet[1] = 0;
        packet[2] = 0;
        packet[3] = (ulong)(unsigned int)(((vertQwords + 2) << 16) | 0x6C008000) << 32;
        packet[4] = (ulong)k | ((ulong)1 << 15) | ((ulong)1 << 46) | ((ulong)prim << 47) | ((ulong)3 << 60);
        packet[5] = regs;
        packet[6] = (int64_t)k * 3;
        packet[7] = 0;
        packet += 8;
        tBxVertex* dstVert = (tBxVertex*)packet;
        int i = k;
        while (i--) {
            *dstVert++ = *src++;
        }
        numVerts += 2;
        src -= 2;
        packet = (ulong*)((tBxVertex*)packet + k);
        packet[0] = 0;
        packet[1] = (ulong)(prog | 0x14000000) << 32;
        packet += 2;
    }
    unsigned int next = flushBufferTo__14cPS2ScratchPadPci(dma, packet, 4);
    mVifCursor = next;
    QueueRecord_9860(this, buf, next, 0);
    mVifCursor += 0x10;
    (*(int*)&m_pCurrentDrawState->m_bitGroups[0]) &= ~0x3C0;
    (*(int*)&m_pCurrentDrawState->m_bitGroups[3]) &= 0xC0000000;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", RenderIndexedTriList__15cPS2GraphicsManiiPCUcPC8t3VectorPC8t2VectorPC5tARGBRC8t3Vector);
#ifdef SKIP_ASM
// A matrix that is copied through VU0's registers.
struct sMat_9BD0 {
    t4vect row[4];

    sMat_9BD0() {}
    sMat_9BD0(const sMat_9BD0& other) { Mat4CopyVolatile(this, &other); }
    sMat_9BD0& operator=(const sMat_9BD0& other)
    {
        Mat4CopyVolatile(this, &other);
        return *this;
    }
};

extern int cPS2ScratchPad_freeSpace;
extern t4Matrix t4mat_Identity;

static inline int FloatBits_9BD0(float f)
{
    union {
        float f;
        int i;
    } bits;
    bits.f = f;
    return bits.i;
}

/** The matrix that takes a point through @p b and then to the screen. */
static inline sMat_9BD0 ToScreen_9BD0(cPS2GraphicsMan* self, const sMat_9BD0& b)
{
    sMat_9BD0 d;
    Mat4MulVolatile(&d, &self->mScreenWorld, &b);
    return d;
}

/**
 * Draws an indexed triangle list, transformed on the EE.
 *
 * Builds the transform in the scratchpad (cPS2ScratchPad_freeSpace): moved by @p Offset, then mScreenWorld
 * (computed first when mMatricesValid is 0). Each indexed vertex goes through it, is divided by w and written at
 * mVifCursor (uncached) as GIF REGLIST data, after a DMA cnt tag, a VIF DIRECT and an A+D GIF tag that sets PRIM (0x5B:
 * Gouraud, blended, textured triangles; 0x4B untextured). With a texture in the top draw state a vertex is ST, RGBAQ
 * (the colour halved, Q = 1) and XYZ2; without one it is RGBAQ (only alpha halved) and XYZ2. The packet is queued on
 * the defer manager.
 *
 * Likely a bug: with a texture the packet's size counts three vertices a triangle, but only one is read and written.
 *
 * @param NumTris  the number of triangles
 * @param Indices  the vertex numbers
 * @param P  the vertices' positions
 * @param UV  their texture coordinates
 * @param Color  their colours, 0 to 255
 * @param Offset  added to every position
 */
// PORT: uncached (0x30000000) packet pointers held in int; 64-bit GS words are `ulong`.
void cPS2GraphicsMan::RenderIndexedTriList(int NumTris, int, const unsigned char* Indices, const t3Vector* P,
                                           const t2Vector* UV, const tARGB* Color, const t3Vector& Offset)
{
    m_pCurrentDrawState->m_bitGroups[0] = ((int)m_pCurrentDrawState->m_bitGroups[0] & ~0x3C0) | 0xC0;
    *(int*)&m_pCurrentDrawState->m_bitGroups[3] &= 0xC0000000;
    if (mMatricesValid == 0) {
        computeMatrices();
    }
    sMat_9BD0* screenLocal = (sMat_9BD0*)cPS2ScratchPad_freeSpace;
    *screenLocal = *(sMat_9BD0*)&t4mat_Identity;
    ((t4Matrix*)screenLocal)->translate(t4Vector(Offset, 1.0f));
    *screenLocal = ToScreen_9BD0(this, *screenLocal);

    unsigned int buf = mVifCursor;
    ulong* packet = (ulong*)(buf | 0x30000000);
    if (m_pCurrentDrawState->m_textureState.m_texid[0] >= 0) {
        // Three doublewords a vertex, rounded up to a quadword.
        int qwords = NumTris * 3 * 3 / 2 + ((NumTris * 3) & 1);
        unsigned int direct = (qwords + 3) | 0x50000000;
        packet[0] = (qwords + 4) | 0x10000000;
        packet[1] = 0;
        packet[2] = 0;
        packet[3] = (ulong)direct << 32;
        packet[4] = ((ulong)0x10000000 << 32) | 1;
        packet[5] = 0xE;
        packet[6] = 0x5B;
        packet[7] = 0;
        packet[8] = (ulong)(NumTris | 0x8000) | ((ulong)0x9400 << 48);
        packet[9] = 0x512512512UL;
        packet += 10;
        for (int i = 0; i < NumTris; i++) {
            int idx = Indices[i];
            const int* uv = (const int*)&UV[idx];
            const tARGB* colour = &Color[idx];
            t4Vector screen = Mat4MulVec((const t4Matrix*)screenLocal, t4Vector(P[idx], 1.0f));
            Vec4DivInPlace(screen, screen.w);
            packet[0] = (int64_t)uv[0] | ((int64_t)uv[1] << 32);
            packet[1] = (int64_t)(int)(colour->R * 0.5f) | ((int64_t)(int)(colour->G * 0.5f) << 8)
                        | ((int64_t)(int)(colour->B * 0.5f) << 16) | ((int64_t)(int)(colour->A * 0.5f) << 24)
                        | ((int64_t)FloatBits_9BD0(1.0f) << 32);
            packet[2] = (int64_t)(int)screen.x | ((int64_t)(int)screen.y << 16) | ((int64_t)(int)screen.z << 32);
            packet += 3;
        }
        if (NumTris & 1) {
            *packet++ = 0;
        }
    } else {
        unsigned int direct = (NumTris * 3 + 3) | 0x50000000;
        packet[0] = (NumTris * 3 + 4) | 0x10000000;
        packet[1] = 0;
        packet[2] = 0;
        packet[3] = (ulong)direct << 32;
        packet[4] = ((ulong)0x10000000 << 32) | 1;
        packet[5] = 0xE;
        packet[6] = 0x4B;
        packet[7] = 0;
        packet[8] = (ulong)(NumTris | 0x8000) | ((ulong)0x64 << 56);
        packet[9] = 0x515151;
        packet += 10;
        for (int i = 0; i < NumTris * 3; i++) {
            int idx = Indices[i];
            const tARGB* colour = &Color[idx];
            t4Vector screen = Mat4MulVec((const t4Matrix*)screenLocal, t4Vector(P[idx], 1.0f));
            Vec4DivInPlace(screen, screen.w);
            packet[0] = (int64_t)(int)colour->R | ((int64_t)(int)colour->G << 8) | ((int64_t)(int)colour->B << 16)
                        | ((int64_t)(int)(colour->A * 0.5f) << 24) | ((int64_t)FloatBits_9BD0(1.0f) << 32);
            packet[1] = (int64_t)(int)screen.x | ((int64_t)(int)screen.y << 16) | ((int64_t)(int)screen.z << 32);
            packet += 2;
        }
    }
    unsigned int next = (unsigned int)packet & 0x0FFFFFFF;
    mVifCursor = next;
    QueueRecord_9860(this, buf, next, 0);
    mVifCursor += 0x10;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", beginTriStripPacket__15cPS2GraphicsMani);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// 4x4 float matrix (POD, 16-byte aligned).
struct sPtMatrix_A260 {
    float m[4][4];
} __attribute__((aligned(16)));




static inline ulong gsPrim_A260(int prim)
{
    return ((ulong)prim << 47) | ((ulong)0x8000 << 31);
}

/**
 * Opens a GS triangle-strip packet of @p n vertices for the caller to fill and returns where the vertices go.
 *
 * Sets bits 6-9 of the current draw state's first word to 3 and clears the low 30 bits of its fourth word, and rebuilds
 * the matrices (cPS2GraphicsMan::computeMatrices) when mMatricesValid is 0. At mVifCursor (remembered in mStripPacketStart, the packet
 * cursor in mStripCursor) it writes a DMA cnt tag (n * 3 + 4 qwords), a VIF UNPACK header and a PACKED GIF tag for @p n
 * loops of three registers: PRIM 0x5C (Gouraud, textured, blended tri strip) with ST, RGBAQ, XYZ2 when the draw state
 * has a texture, else PRIM 0x4C with NOP, RGBAQ, XYZ2. After the n * 3 quadwords of vertex space it adds a VIF MSCAL of
 * the VU1 program at D_12B0 when the flag cPS2GraphicsMan::triStripFirstFlag is set (clearing it) or D_12B8 otherwise.
 * cPS2GraphicsMan::endTriStripPacket closes the packet. cSpeedBoostFX::render uses the pair.
 *
 * @param n  the number of vertices
 * @return the vertex area: @p n entries of three quadwords (ST or unused, RGBAQ, XYZ2)
 */
// PORT: PS2-only GS packet build (DMA tag + GIF tag + PRIM/TEX registers).
ulong* cPS2GraphicsMan::beginTriStripPacket(int n)
{
    unsigned int addr = (cPS2GraphicsMan::triStripFirstFlag ? (unsigned int)D_12B0 : (unsigned int)D_12B8) >> 3;
    int primType;
    int64_t regList;
    cPS2GraphicsMan::triStripFirstFlag = 0;
    ((sPtRenderState*)m_pCurrentDrawState)->m_bitGroups[0]
            = (((sPtRenderState*)m_pCurrentDrawState)->m_bitGroups[0] & ~0x3C0) | 0xC0;
    ((sPtRenderState*)m_pCurrentDrawState)->m_bitGroups[3] &= 0xC0000000;
    if (mMatricesValid == 0) {
        computeMatrices();
    }
    if (((sPtRenderState*)m_pCurrentDrawState)->tex >= 0) {
        primType = 92;
        regList = 1042;
    } else {
        primType = 76;
        regList = 1055;
    }
    unsigned int buf = mVifCursor;
    mStripPacketStart = buf;
    (*(ulong**)&mStripCursor) = claimBuffer__14cPS2ScratchPadUiii(SPRMan_view, buf, -1, 0);
    ((ulong*)mStripCursor)[0] = (n * 3 + 4) | 0x10000000;
    ((ulong*)mStripCursor)[1] = 0;
    ((ulong*)mStripCursor)[2] = 0;
    ((ulong*)mStripCursor)[3] = (ulong)((n * 3 + 2) << 16 | 0x6C008000U) << 32;
    ((ulong*)mStripCursor)[4] = (ulong)(n | 0x8000) | gsPrim_A260(primType)
            | ((ulong)0xC000 << 46);
    ((ulong*)mStripCursor)[5] = regList;
    ((ulong*)mStripCursor)[6] = (int64_t)n * 3;
    ((ulong*)mStripCursor)[7] = 0;
    ulong* verts = ((ulong*)mStripCursor) + 8;
    (*(ulong**)&mStripCursor) = verts + n * 6;
    ((ulong*)mStripCursor)[0] = 0;
    ((ulong*)mStripCursor)[1] = (ulong)(addr | 0x14000000) << 32;
    (*(ulong**)&mStripCursor) += 2;
    return verts;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", endTriStripPacket__15cPS2GraphicsMan);
#ifdef SKIP_ASM
struct sPtEnt_A430 {
    sDrawState rs;                  // 0x00
    unsigned int buf;               // 0x14
    unsigned int next;              // 0x18
    short key;                      // 0x1C
    short flag;                     // 0x1E
    char pad_0x20[0x60];
};




/**
 * Closes the packet opened by cPS2GraphicsMan::beginTriStripPacket and queues it in the deferred draw list.
 *
 * Ends the packet at mStripCursor with cPS2ScratchPad::flushBufferTo (DMA channel SPRMan) and moves mVifCursor there. While
 * mpDeferMan holds fewer than 2600 entries it appends a 0x80-byte entry with the current draw state (low 5 bits of its
 * third word from the manager's mActivePortIndex), the packet's start (mStripPacketStart) and end and the view index
 * mActiveViewIndex. Then mVifCursor skips 0x10 bytes, bits 6-9 of the draw state's first word and the low 30 bits of
 * its fourth word are cleared, and mStripPacketStart/mStripCursor are reset to 0. cSpeedBoostFX::render calls it after
 * filling the vertices.
 */
// PORT: uncached (0x30000000) pointers held in int.
void cPS2GraphicsMan::endTriStripPacket()
{
    unsigned int next = flushBufferTo__14cPS2ScratchPadPci(SPRMan_view, ((ulong*)mStripCursor), 4);
    mVifCursor = next;
    unsigned int buf = mStripPacketStart;
    cPS2DeferManager* ring = mpDeferMan;
    sDrawState* rs = m_pCurrentDrawState;
    if (ring->mNumSubmitDMA < 2600) {
        rs->m_bitGroups[2] = (((int)rs->m_bitGroups[2]) & ~0x1F) | (ring->mActivePortIndex & 0x1F);
        int key = ring->mActiveViewIndex;
        sPtEnt_A430* deferEntry = (sPtEnt_A430*)((ring->mNumSubmitDMA++ << 7) + ((unsigned int)((sPtEnt_A430*)&ring->mSubmits[0]) | 0x30000000));
        deferEntry->rs = *rs;
        deferEntry->buf = buf;
        deferEntry->next = next;
        deferEntry->key = key;
        deferEntry->flag = 0;
    }
    mVifCursor += 0x10;
    (*(int*)&m_pCurrentDrawState->m_bitGroups[0]) &= ~0x3C0;
    (*(int*)&m_pCurrentDrawState->m_bitGroups[3]) &= 0xC0000000;
    mStripPacketStart = 0;
    mStripCursor = 0;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", CreateGridMesh__15cPS2GraphicsManiii);
#ifdef SKIP_ASM
// PORT: EA's placement form of operator new (bx/bxnew: the tagged cMemMan allocation).

/**
 * Creates a grid mesh of the given size.
 *
 * Allocates 460 bytes tagged str_cPS2GridMesh with @p flags and constructs a cPS2GridMesh there (cPS2GridMesh::cPS2GridMesh, given
 * @p width, @p height, the manager and @p flags). When bit 30 of @p flags is set it calls the mesh's virtual slot 2 (On
 * Tour cPSPGridMesh::IsOk) and, if that fails, deletes the mesh (slot 1 with flags 3) and returns 0.
 *
 * @param width           the grid width
 * @param height          the grid height
 * @param flags           the memory flags (On Tour memtype)
 * @return the new mesh, or 0
 */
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
// From peak3project's fork (github.com/peak3project/ssx3).
#include "bx/math3d.h"
// One 0x80-byte entry of the graphics manager's draw ring (ring at 0x18F0): its render state, packet buffer, link
// and sort key.
// The graphics manager draw ring (cPS2GraphicsMan + 0x18F0): entry count, then the 0x80-byte entries from 0x80.
struct sPtQuadF {
    float v[4];
} __attribute__((aligned(16)));
extern char D_80[];
extern char D_70[];
extern char D_398[];



// One matrix list of a model chunk: count + bone indices.
struct sMtxList_A610 {
    int count;
    int* index;
};

// A DMA reference: packet address + data (each data block starts with its qword count).
struct sDmaRef_A610 {
    unsigned int addr;
    unsigned short* data;
};

struct sSub_A610 {
    sDmaRef_A610* refs;
    int count;
};

struct sChunk_A610 {
    unsigned int flags;         // 0x0
    int tex;                    // 0x4
    short texSlot;              // 0x8
    unsigned char alpha;        // 0xA
    char pad_0xB;
    int numSubs;                // 0xC
    sSub_A610* subs;            // 0x10
};

struct sMdl_A610 {
    char pad_0x0[0x20];
    int chunkOfs;               // 0x20
    char pad_0x24[0x3C - 0x24];
    sMtxList_A610* lists;       // 0x3C
    float* lodW;                // 0x40
    char pad_0x44[0x4];
    short numChunks;            // 0x48
    char pad_0x4A[0x50 - 0x4A];
    short numLods;              // 0x50
};



// PORT: PS2-only VU0 inline asm (matrix * vector, clamp, depth read back from vi1).
static inline int Depth_A610(cPS2GraphicsMan* self, t4Vector v)
{
    int64_t r;
    if (self->mMatricesValid == 0) {
        self->computeMatrices();
    }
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
        : "=&r"(r)
        : "m"(*(sPtQuadF*)&self->mSortZScale), "m"(v), "r"((&self->mNetMatrix))
        : "memory");
#else
    t4Vector viewPoint = self->mNetMatrix * v;
    float depth = MinOf(MaxOf(viewPoint.w * self->mSortZScale.w, 0.0f), self->mSortZScale.x);
    r = (int)depth & 0xFFFF; // vmtir keeps the low 16 bits: VU0 integer registers are 16-bit
#endif /* EE_INLINE_ASM */
    return (int)r;
}

// Inline copy of cPS2GraphicsMan_SetBlendMatrices: uploads the list's matrices and calls the skinning program.
static inline void UploadMtx_A610(sMtxList_A610* list, t4Matrix* mats, ulong** cur)
{
    int n = list->count;
    int* idx = list->index;
    ulong* p = *cur;
    p[0] = (n * 4 + 2) | 0x10000000;
    p[1] = 0;
    p[2] = (ulong)0x8000 << 45;
    p[3] = ((ulong)(unsigned int)((n << 18) | 0x6C000011) << 32) | 0x1000101;
    p += 4;
    for (int i = 0; i < n; i++) {
        Mat4CopyVolatile(p, &mats[idx[i]]);
        p += 8;
    }
    p[0] = ((ulong)n << 32) | 0x600103FF;
    p[1] = (ulong)(((unsigned int)D_80 >> 3) | 0x14000000) | ((ulong)(((unsigned int)D_70 >> 3) | 0x14000000) << 32);
    p += 2;
    *cur = p;
}

// Sets the width-bit field at shift in a render-state word.
static inline void SetField_A610(unsigned int& w, int shift, int width, int v)
{
    int mask = ((1 << width) - 1) << shift;
    w = ((int)w & ~mask) | ((v << shift) & mask);
}

static inline void SetTest_A610(cPS2GraphicsMan* self)
{
    if (cRenderToggles::m_DisableCharacterSpecular == 0) {
        SetField_A610(self->m_pCurrentDrawState->m_bitGroups[1], 7, 5, 0x11);
    } else {
        SetField_A610(self->m_pCurrentDrawState->m_bitGroups[1], 7, 5, 3);
    }
}

static inline void SetTex_A610(cPS2GraphicsMan* self, int t)
{
    self->m_pCurrentDrawState->m_textureState.m_texid[0] = t;
}

static inline void SetTex2_A610(cPS2GraphicsMan* self, int t)
{
    self->m_pCurrentDrawState->m_textureState.m_texid[1] = t;
}

#define MIN_A610(a, b) ((a) < (b) ? (a) : (b))

/**
 * Draws a skinned character model.
 *
 * Unless cRenderToggles::m_DisablePlayerStrips is set: pushes the draw state, starts the batch with slot 124
 * (cPS2GraphicsMan::InitCharMatrices, InitCharMatrices) and walks the model's chunks, binding each chunk's texture and
 * emitting its geometry with the bone matrices. With @p shadow set it changes the draw state for the shadow pass
 * (alpha and Z-test fields) and skips the per-chunk material flags.
 *
 * @param mdfheader  the model header
 * @param base  the model data the header's offsets are relative to
 * @param shadow  non-zero for the shadow pass
 */
// PORT: PS2-only DMA/VIF packet build; uncached (0x30000000) pointers held in int.
void cPS2GraphicsMan::DrawCharModel(const tMdfModelHeader* mdfheader, const char* base, float, int shadow, int)
{
    sMdl_A610* mdl = (sMdl_A610*)mdfheader;
    if (cRenderToggles::m_DisablePlayerStrips == 0) {
        m_pCurrentDrawState[1] = *(m_pCurrentDrawState);
        (m_pCurrentDrawState)++;
        InitCharMatrices(1.0f);
        if (mMatricesValid == 0) {
            computeMatrices();
        }
        int matIdx = 0;
        sChunk_A610* chunk = (sChunk_A610*)(base + mdl->chunkOfs);
        t4Matrix* bones = ((t4Matrix*)mpScratchpad);
        SetTex2_A610(this, mCharSpecTexID[chunk->texSlot]);
        SetField_A610(m_pCurrentDrawState->m_bitGroups[0], 4, 2, 3);
        int z = MIN_A610(0x400, Depth_A610(this, bones->row[3]) + 0x10);
        if (shadow) {
            SetField_A610(m_pCurrentDrawState->m_bitGroups[0], 20, 8, 0);
            SetField_A610(m_pCurrentDrawState->m_bitGroups[1], 2, 5, 7);
            SetTest_A610(this);
            SetField_A610(m_pCurrentDrawState->m_bitGroups[1], 0, 2, 2);
            SetField_A610(m_pCurrentDrawState->m_bitGroups[2], 10, 19, z);
            SetField_A610(m_pCurrentDrawState->m_bitGroups[1], 23, 2, 1);
            SetField_A610(m_pCurrentDrawState->m_bitGroups[1], 20, 2, 0);
            SetField_A610(m_pCurrentDrawState->m_bitGroups[1], 12, 8, 20);
        }
        for (int i = 0; i < mdl->numChunks; i++) {
            setTextureFunction(chunk->tex, 3);
            SetTex_A610(this, chunk->tex);
            if (!shadow) {
                if (chunk->flags & 0x8000) {
                    SetField_A610(m_pCurrentDrawState->m_bitGroups[1], 2, 5, 5);
                    SetField_A610(m_pCurrentDrawState->m_bitGroups[0], 20, 8, chunk->alpha);
                    SetField_A610(m_pCurrentDrawState->m_bitGroups[1], 7, 5, 0xC);
                    SetField_A610(m_pCurrentDrawState->m_bitGroups[1], 0, 2, 2);
                    SetField_A610(m_pCurrentDrawState->m_bitGroups[2], 10, 19, z);
                    SetField_A610(m_pCurrentDrawState->m_bitGroups[1], 23, 2, 1);
                    SetField_A610(m_pCurrentDrawState->m_bitGroups[1], 20, 2, 3);
                    SetField_A610(m_pCurrentDrawState->m_bitGroups[1], 12, 8, 92);
                } else {
                    SetField_A610(m_pCurrentDrawState->m_bitGroups[1], 2, 5, 1);
                    SetField_A610(m_pCurrentDrawState->m_bitGroups[0], 20, 8, 0);
                    SetTest_A610(this);
                    SetField_A610(m_pCurrentDrawState->m_bitGroups[1], 0, 2, 0);
                    SetField_A610(m_pCurrentDrawState->m_bitGroups[2], 10, 19, 0);
                    SetField_A610(m_pCurrentDrawState->m_bitGroups[1], 23, 2, 1);
                    SetField_A610(m_pCurrentDrawState->m_bitGroups[1], 20, 2, 0);
                    SetField_A610(m_pCurrentDrawState->m_bitGroups[1], 12, 8, 20);
                }
            }
            if (chunk->flags & 1) {
                unsigned int buf = mVifCursor;
                ulong* packet = (ulong*)(buf | 0x30000000);
                sMtxList_A610* list = &mdl->lists[matIdx];
                sSub_A610* send = chunk->subs + chunk->numSubs;
                for (sSub_A610* subMesh = chunk->subs; subMesh != send; list++, subMesh++) {
                    UploadMtx_A610(list, bones, &packet);
                    packet[0] = ((ulong)subMesh->refs->addr << 32) | 0x50000000;
                    packet[1] = 0;
                    packet += 2;
                }
                unsigned int next = (unsigned int)packet & 0x0FFFFFFF;
                cPS2DeferManager* ring = mpDeferMan;
                mVifCursor = next;
                sDrawState* rs = m_pCurrentDrawState;
                if (ring->mNumSubmitDMA < 2600) {
                    rs->m_bitGroups[2] = (((int)rs->m_bitGroups[2]) & ~0x1F) | (ring->mActivePortIndex & 0x1F);
                    int key = ring->mActiveViewIndex;
                    sPtRingEnt* ringEntry = (sPtRingEnt*)((ring->mNumSubmitDMA++ << 7)
                        + ((unsigned int)ring->mSubmits | 0x30000000));
                    *(sDrawState*)&ringEntry->rs = *rs;
                    ringEntry->buf = buf;
                    ringEntry->next = next;
                    ringEntry->key = key;
                    ringEntry->flag = 0;
                }
                mVifCursor += 0x10;
            } else if (chunk->flags & 0x100) {
                unsigned int buf = mVifCursor;
                unsigned int prog = (unsigned int)D_398 >> 3;
                ulong* packet = (ulong*)(buf | 0x30000000);
                int nlod = mdl->numLods;
                float* w = mdl->lodW;
                int found = 0;
                for (int j = 0; j < nlod; j++) {
                    if (w[j] > 0.01f) {
                        found = 1;
                        break;
                    }
                }
                if (found) {
                    // scale stays a variable: the target rematerialises its bits per branch arm and carries them in a register
                    // into the second element (a literal folds into one 64-bit constant).
                    float scale = 12800.0f;
                    sMtxList_A610* list = &mdl->lists[matIdx];
                    sSub_A610* send = chunk->subs + chunk->numSubs;
                    for (sSub_A610* subMesh = chunk->subs; subMesh != send; list++, subMesh++) {
                        UploadMtx_A610(list, bones, &packet);
                        int n = subMesh->count;
                        sDmaRef_A610* dmaRef = subMesh->refs;
                        int even = (n & 1) == 0;
                        for (int k = 0; k < n; k += 2, dmaRef++) {
                            unsigned short* firstRefData = dmaRef->data;
                            packet[0] = ((ulong)dmaRef->addr << 32) | 0x50000000;
                            packet[1] = 0;
                            packet[2] = ((ulong)(unsigned int)firstRefData << 32) | 0x50000001;
                            packet[3] = 0;
                            packet[4] = (ulong)0x640180B4 << 32;
                            if (w[0] < 0.0f) {
                                packet[5] = (ulong)*(int*)&scale << 32;
                            } else {
                                packet[5] = (int64_t)*(int*)&w[0] | ((ulong)*(int*)&scale << 32);
                            }
                            packet += 6;
                            if (even || k < n - 1) {
                                dmaRef++;
                            }
                            unsigned short* secondRefData = dmaRef->data;
                            packet[0] = ((ulong)dmaRef->addr << 32) | 0x50000000;
                            packet[1] = 0;
                            packet[2] = ((ulong)(unsigned int)secondRefData << 32) | 0x50000001;
                            packet[3] = 0;
                            packet[4] = ((ulong)0x640180B4 << 32) | 0x11000000;
                            if (w[0] < 0.0f) {
                                packet[5] = (ulong)*(int*)&scale << 32;
                            } else {
                                packet[5] = (int64_t)*(int*)&w[0] | ((ulong)*(int*)&scale << 32);
                            }
                            packet += 6;
                            for (int j = 1; j < nlod; j++) {
                                firstRefData += (*firstRefData + 1) * 8;
                                secondRefData += (*secondRefData + 1) * 8;
                                if (w[j] > 0.01f) {
                                    packet[0] = ((ulong)(unsigned int)firstRefData << 32) | 0x50000001;
                                    packet[1] = 0;
                                    packet[2] = (ulong)0x640180B4 << 32;
                                    packet[3] = (int64_t)*(int*)&w[j] | ((ulong)*(int*)&scale << 32);
                                    packet[4] = ((ulong)(unsigned int)secondRefData << 32) | 0x50000001;
                                    packet[5] = 0;
                                    packet[6] = (ulong)0x640180B4 << 32;
                                    packet[7] = (int64_t)*(int*)&w[j] | ((ulong)*(int*)&scale << 32);
                                    packet += 8;
                                }
                            }
                            packet[0] = 0x10000001;
                            packet[1] = 0;
                            packet[2] = ((ulong)(prog | 0x14000000) << 32) | 0x11000000;
                            packet[3] = ((ulong)(prog | 0x14000000) << 32) | 0x11000000;
                            packet += 4;
                        }
                    }
                } else {
                    sMtxList_A610* list = &mdl->lists[matIdx];
                    sSub_A610* send = chunk->subs + chunk->numSubs;
                    for (sSub_A610* subMesh = chunk->subs; subMesh != send; list++, subMesh++) {
                        UploadMtx_A610(list, bones, &packet);
                        sDmaRef_A610* dmaRef = subMesh->refs;
                        sDmaRef_A610* end = dmaRef + subMesh->count;
                        packet[0] = ((ulong)dmaRef->addr << 32) | 0x50000000;
                        packet[1] = 0;
                        packet += 2;
                        for (dmaRef++; dmaRef != end; dmaRef++) {
                            packet[0] = ((ulong)dmaRef->addr << 32) | 0x50000001;
                            packet[1] = 0;
                            packet[2] = (ulong)0x11000000 << 32;
                            packet[3] = (ulong)(prog | 0x14000000) << 32;
                            packet += 4;
                        }
                        packet[0] = 0x10000001;
                        packet[1] = 0;
                        packet[2] = (ulong)0x11000000 << 32;
                        packet[3] = (ulong)(prog | 0x14000000) << 32;
                        packet += 4;
                    }
                }
                unsigned int next = (unsigned int)packet & 0x0FFFFFFF;
                cPS2DeferManager* ring = mpDeferMan;
                mVifCursor = next;
                sDrawState* rs = m_pCurrentDrawState;
                if (ring->mNumSubmitDMA < 2600) {
                    rs->m_bitGroups[2] = (((int)rs->m_bitGroups[2]) & ~0x1F) | (ring->mActivePortIndex & 0x1F);
                    int key = ring->mActiveViewIndex;
                    sPtRingEnt* ringEntry = (sPtRingEnt*)((ring->mNumSubmitDMA++ << 7)
                        + ((unsigned int)ring->mSubmits | 0x30000000));
                    *(sDrawState*)&ringEntry->rs = *rs;
                    ringEntry->buf = buf;
                    ringEntry->next = next;
                    ringEntry->key = key;
                    ringEntry->flag = 0;
                }
                mVifCursor += 0x10;
            }
            matIdx += chunk->numSubs;
            chunk++;
        }
        (m_pCurrentDrawState)--;
        SetField_A610(m_pCurrentDrawState->m_bitGroups[0], 6, 4, 0);
        SetField_A610(m_pCurrentDrawState->m_bitGroups[3], 0, 30, 0);
    }
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", DrawCharShadowModel__15cPS2GraphicsManPC15tMdfModelHeaderPCcRC5tARGB);
#ifdef SKIP_ASM
struct sPtRS_B548 {
    int m_bitGroups[4];             // 0x00 [O] sDrawState::m_bitGroups (the draw state's bit words)
    short tex;
    short tex2;
};

struct sPtEnt_B548 {
    sPtRS_B548 rs;                  // 0x00
    unsigned int buf;               // 0x14
    unsigned int next;              // 0x18
    short key;                      // 0x1C
    short flag;                     // 0x1E
    char pad_0x20[0x60];
};


struct sMat_B548 {
    float m[4][4];
} __attribute__((aligned(16)));


struct sTrk_B548 {
    int n;
    int* idx;
};

struct sRef_B548 {
    unsigned int* p;
    int pad;
};

struct sBone_B548 {
    int flags;
    int name;
    int x8;
    int ntracks;
    sRef_B548* refs;
};

struct sMdl_B548 {
    char pad0[0x20];
    int bonesOffset;                // 0x20 [U] the bone table's offset from the model data
                                    //      (cPS2GraphicsMan::ResolveCharModel)
    char pad24[0x18];
    sTrk_B548* tracks;              // 0x3C
    char pad40[8];
    short nbones;                   // 0x48
};


// PORT: PS2-only VU0 inline asm (64-byte matrix copy).
static inline void CopyMtx_B548(void* dst, const sMat_B548* src)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        "lqc2      $vf1, 0x0(%0)\n"
        "lqc2      $vf2, 0x10(%0)\n"
        "lqc2      $vf3, 0x20(%0)\n"
        "lqc2      $vf4, 0x30(%0)\n"
        "sqc2      $vf1, 0x0(%1)\n"
        "sqc2      $vf2, 0x10(%1)\n"
        "sqc2      $vf3, 0x20(%1)\n"
        "sqc2      $vf4, 0x30(%1)\n"
        :
        : "r"(src), "r"(dst)
        : "memory");
#else
    __builtin_memcpy(&*(t4Matrix*)dst, &*src, sizeof(t4Matrix));
#endif /* EE_INLINE_ASM */
}

static inline void AddMats_B548(ulong** pp, sMat_B548* mats, int n, int* idx)
{
    ulong* q = *pp;
    q[0] = (int64_t)(((n << 2) + 2) | 0x10000000);
    q[1] = 0;
    q[2] = (ulong)0x8000 << 45;
    q[3] = ((ulong)(unsigned int)((n << 18) | 0x6C000011) << 32) | 0x1000101;
    q += 4;
    for (int k = 0; k < n; k++) {
        CopyMtx_B548(q, &mats[idx[k]]);
        q += 8;
    }
    q[0] = ((ulong)n << 32) | 0x600103FF;
    q[1] = (ulong)(((unsigned int)D_80 >> 3) | 0x14000000)
           | ((ulong)(((unsigned int)D_70 >> 3) | 0x14000000) << 32);
    q += 2;
    *pp = q;
}

static inline void BoneHeader_B548(ulong** pp, const tARGB& col)
{
    float one = 1.0f;
    (*pp)[1] = 0;
    (*pp)[2] = 0;
    (*pp)[3] = (ulong)0x50000002 << 32 | 0x11000000;
    (*pp)[4] = (ulong)0x10000000 << 32 | 0x8001;
    (*pp)[5] = 0xE;
    (*pp)[6] = (ulong)(int)(col.R * 128.0f) | ((ulong)(int)(col.G * 128.0f) << 8)
             | ((ulong)(int)(col.B * 128.0f) << 16) | ((ulong)(int)(col.A * 128.0f) << 24)
             | ((ulong)*(unsigned int*)&one << 32);
    (*pp)[7] = 1;
    *pp += 8;
}

static inline void QueueRecord_B548(cPS2GraphicsMan* self, unsigned int buf, unsigned int next, int flag)
{
    cPS2DeferManager* ring = self->mpDeferMan;
    sPtRS_B548* rs = ((sPtRS_B548*)self->m_pCurrentDrawState);
    if (ring->mNumSubmitDMA < 0xA28) {
        rs->m_bitGroups[2] = (rs->m_bitGroups[2] & ~0x1F) | (ring->mActivePortIndex & 0x1F);
        int key = ring->mActiveViewIndex;
        sPtEnt_B548* e = (sPtEnt_B548*)((ring->mNumSubmitDMA++ << 7) + ((unsigned int)((sPtEnt_B548*)&ring->mSubmits[0]) | 0x30000000));
        e->rs = *rs;
        e->buf = buf;
        e->next = next;
        e->key = key;
        e->flag = flag;
    }
}

/**
 * Draws a character model as a flat-coloured shadow.
 *
 * Sets the top draw state for the shadow (no textures, fixed blend and test fields) and, for each bone flagged in the
 * model, writes a header in @p col and the matrices of its tracks into the packet.
 *
 * @param baseModel  the model header
 * @param base  the model data the header's offsets are relative to
 * @param col  the shadow colour
 */
// PORT: uncached (0x30000000) pointers and VU microprogram addresses held in int; 64-bit GS words are `ulong`.
void cPS2GraphicsMan::DrawCharShadowModel(const tMdfModelHeader* baseModel, const char* base, const tARGB& col)
{
    unsigned int buf = mVifCursor;
    ulong* packet = (ulong*)(buf | 0x30000000);
    ((sPtRS_B548*)m_pCurrentDrawState)->m_bitGroups[0] |= 0x30;
    ((sPtRS_B548*)m_pCurrentDrawState)->m_bitGroups[1]
            = (((sPtRS_B548*)m_pCurrentDrawState)->m_bitGroups[1] & ~0x7C) | 4;
    int cnt = 0;
    ((sPtRS_B548*)m_pCurrentDrawState)->m_bitGroups[1]
            = (((sPtRS_B548*)m_pCurrentDrawState)->m_bitGroups[1] & ~0xF80) | 0x580;
    ((sPtRS_B548*)m_pCurrentDrawState)->m_bitGroups[0]
            = (((sPtRS_B548*)m_pCurrentDrawState)->m_bitGroups[0] & 0xF00FFFFF) | 0x06400000;
    ((sPtRS_B548*)m_pCurrentDrawState)->m_bitGroups[1]
            = (((sPtRS_B548*)m_pCurrentDrawState)->m_bitGroups[1] & 0xFE7FFFFF) | 0x01000000;
    ((sPtRS_B548*)m_pCurrentDrawState)->m_bitGroups[1]
            = (((sPtRS_B548*)m_pCurrentDrawState)->m_bitGroups[1] & 0xFFCFFFFF) | 0x00300000;
    ((sPtRS_B548*)m_pCurrentDrawState)->m_bitGroups[1]
            = (((sPtRS_B548*)m_pCurrentDrawState)->m_bitGroups[1] & 0xFFF00FFF) | 0x00014000;
    ((sPtRS_B548*)m_pCurrentDrawState)->tex = -1;
    ((sPtRS_B548*)m_pCurrentDrawState)->tex2 = -1;
    sBone_B548* bone = (sBone_B548*)(base + ((sMdl_B548*)baseModel)->bonesOffset);
    for (int i = 0; i < ((sMdl_B548*)baseModel)->nbones; i++, bone++) {
        if (bone->flags & 1) {
            packet[0] = 0x10000003;
            BoneHeader_B548(&packet, col);
            sTrk_B548* tr = &((sMdl_B548*)baseModel)->tracks[cnt];
            for (int j = 0; j < bone->ntracks; j++, tr++) {
                AddMats_B548(&packet, ((sMat_B548*)mpScratchpad), tr->n, tr->idx);
                packet[0] = ((ulong)*bone->refs[j].p << 32) | 0x50000000;
                packet[1] = 0;
                packet += 2;
            }
        }
        cnt += bone->ntracks;
    }
    unsigned int next = (unsigned int)packet & 0x0FFFFFFF;
    mVifCursor = next;
    QueueRecord_B548(this, buf, next, 1);
    mVifCursor += 0x10;
    ((sPtRS_B548*)m_pCurrentDrawState)->m_bitGroups[0] &= ~0x3C0;
    ((sPtRS_B548*)m_pCurrentDrawState)->m_bitGroups[3] &= 0xC0000000;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", SetShadowCharMatrices__15cPS2GraphicsManRC8t4MatrixRC8t4VectorT2);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// PORT: PS2-only GS packet build; uncached (0x30000000) pointers held in int and 128-bit qword copies.
typedef int cQuad128_BA50 __attribute__((mode(TI)));

struct sRS_BA50 {
    int m_bitGroups[4];             // 0x00 [O] sDrawState::m_bitGroups (the draw state's bit words)
};

/**
 * Sends the shadow projection matrix plus its scale and translation to VU1.
 *
 * Writes a GIF header, the four rows of @p mat and the qwords @p sscale and @p strans at the packet address (+0x5A00), advances
 * it, and sets the top render state's mode to 7 (0x1C0) pointing at the packet.
 *
 * @param mat  the shadow projection matrix
 * @param sscale  the shadow scale
 * @param strans  the shadow translation
 */
void cPS2GraphicsMan::SetShadowCharMatrices(const t4Matrix& mat, const t4Vector& sscale, const t4Vector& strans)
{
    unsigned int buf = mVifCursor;
    ulong* packet = (ulong*)(buf | 0x30000000);
    packet[0] = 0x60000007;
    packet[2] = (ulong)0x8000 << 45;
    packet[3] = (ulong)55308 << 47;
    packet[1] = 0;
    Mat4CopyVolatile(packet + 4, &mat);
    ((t4Vector*)packet)[6] = sscale;
    ((t4Vector*)packet)[7] = strans;
    packet += 16;
    mVifCursor = (unsigned int)packet & 0x0FFFFFFF;
    sRS_BA50* rs = (sRS_BA50*)m_pCurrentDrawState;
    rs->m_bitGroups[0] = (rs->m_bitGroups[0] & ~0x3C0) | 0x1C0;
    sRS_BA50* rs2 = (sRS_BA50*)m_pCurrentDrawState;
    rs2->m_bitGroups[3] = (rs2->m_bitGroups[3] & 0xC0000000) | (buf & 0x3FFFFFFF);
}
#endif

INCLUDE_ASM("render/ps2graphicsman", func_0037BB10);

//100%
INCLUDE_ASM("render/ps2graphicsman", gs_calcBufferBlocks);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// Pages used by a w x h buffer of the given GS pixel format (32-bit pages are 64x32, 16-bit 64x64).
static inline int pages_37BC40(int psm, int bw, int h)
{
    switch (psm) {
    case 0:
    case 1:
    case 48:
    case 49:
        return bw * ((h + 31) >> 5);
    case 2:
    case 10:
    case 50:
    case 58:
        return bw * ((h + 63) >> 6);
    }
    return 0;
}

static inline int zpages_37BC40(int psm, int bw, int h)
{
    switch (psm) {
    case 48:
    case 49:
        return bw * ((h + 31) >> 5);
    case 50:
    case 58:
        return bw * ((h + 63) >> 6);
    }
    return 0;
}

/**
 * Returns the GS memory, in 256-byte blocks, that three @p w x @p height buffers need: two colour buffers of formats
 * @p fbPsm and @p texPsm and a z buffer of format @p zPsm.
 *
 * Each buffer takes (w + 63) / 64 page columns times its row of pages: 32 rows of pixels per page for 32/24-bit formats
 * (PSMCT32, PSMCT24, PSMZ32, PSMZ24) and 64 for 16-bit ones (PSMCT16, PSMCT16S, PSMZ16, PSMZ16S); any other format
 * counts 0, and the z buffer only accepts the PSMZ formats. The page total is multiplied by 32 (blocks per 8 KB page).
 * Its only caller is func_0037BB10, which lists the display modes.
 *
 * @param w  buffer width in pixels
 * @param height  buffer height in pixels
 * @param fbPsm  GS pixel format of the first colour buffer
 * @param texPsm  GS pixel format of the second colour buffer
 * @param zPsm  GS z format of the z buffer
 * @return the total size in 256-byte blocks
 */
extern "C" int gs_calcBufferBlocks(void* self, int w, int height, int fbPsm, int texPsm, int zPsm)
{
    int bw = (w + 63) >> 6;
    int fb = pages_37BC40(fbPsm, bw, height);
    int tex = pages_37BC40(texPsm, bw, height);
    int z = zpages_37BC40(zPsm, bw, height);
    return (fb + tex + z) << 5;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", gs_isZFormatCompatible);
#ifdef SKIP_ASM
/**
 * Tells whether colour format @p psmA (eGSPixelStorage) can be used with z format @p psmB.
 *
 * 32-bit, 24-bit and PSMCT16S colour (0, 1, 10) and PSMZ32/24/16S (48, 49, 58) go with PSMZ32, PSMZ24 or PSMZ16S;
 * PSMCT16 and PSMZ16 (2, 50) go only with PSMZ16. cPS2GraphicsMan::applyDisplayMode checks the draw-buffer and z formats with it.
 *
 * @param psmA  the colour (or z) format
 * @param psmB  the z format
 * @return true when the pair is allowed
 */
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" bool gs_isZFormatCompatible(void* self, int psmA, int psmB)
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
extern "C" void freeAllHeapBlocks__11cTextureMan(int gs);
extern "C" int allocLockedPages__11cTextureMani(int gs, int size);
extern "C" void flipDisplayBuffers__15cPS2GraphicsManii(cPS2GraphicsMan* self, int arg1, int arg2);


/**
 * Sets a GS display mode: checks the formats, stores the display and frame buffer settings, lays out VRAM again and
 * resets the GS.
 *
 * Returns false at once when gs_isZFormatCompatible rejects @p psm2 with @p zpsm. Otherwise stores @p displayWidth x @p
 * displayHeight as the display size (mDisplayWidth, mDisplayHeight), @p w x @p bufferHeight as the frame buffer size
 * (mFBWidth, mFBHeight), @p psm as the display format (mDisplayFormat), @p psm2 as mCurrentFBFormat, @p zpsm as
 * mCurrentZBFormat, @p interlaceMode and @p fieldMode in mInterlace and mFieldMode, 2 in mOutputMode (the output mode)
 * and @p flag in mDTV; clears mCurrentFrameCount and the vertical magnification (mMagV), and sets the horizontal one
 * (mMagH) from the display width: 256 -> 9, 320 -> 7, 384 -> 6, 512 -> 4, 640 -> 3 (other widths leave it unchanged).
 * It computes the buffer widths in 64-pixel units (mFrameBufferWidth, mDisplayBufferWidth), the page counts of the
 * display, draw and z buffers (mDisplayPages, mDrawPages, mZBufferPages: pages of 64 x 32 pixels for 32/24-bit formats,
 * 64 x 64 for 16-bit ones) and the dither flag mDither (1 for a 16-bit display format).
 *
 * Then it empties the texture manager's VRAM heaps (cTextureMan::freeAllHeapBlocks), allocates the draw, display and z buffers in that
 * order (cTextureMan::allocLockedPages; their pages go to mDrawBufferPage, mDisplayBufferPage and mCurrentZBufferPage) and sets up the
 * texture manager's second heap (cTextureMan::initTempHeap): from the draw buffer over a1 * a2 + 2 * w * h words when both colour
 * formats are PSMCT24, from the display buffer over a1 * a2 + w * h when only the display format is, else from the z
 * buffer over w * h. Finally it flushes the data cache, waits for the next vertical sync on GS CSR (0x12001000), calls
 * sceGsResetGraph(@p resetMode, @p interlaceMode, @p flag ? 80 : 2, @p fieldMode) and TIMER_setHblankRate(@p flag ? 3 : 1),
 * and sets the display registers with cPS2GraphicsMan::flipDisplayBuffers(self, 0, 1). cPS2GraphicsMan::SetDisplayMode1 calls it.
 *
 * @param displayWidth  display width in pixels
 * @param displayHeight  display height in pixels
 * @param w  frame (draw) buffer width in pixels
 * @param bufferHeight  frame buffer height in pixels
 * @param psm  GS pixel format of the display buffer
 * @param psm2  GS pixel format of the draw buffer
 * @param zpsm  GS z format of the z buffer
 * @param resetMode  first argument of the GS reset call sceGsResetGraph
 * @param interlaceMode  interlace setting (mInterlace), passed on to sceGsResetGraph
 * @param fieldMode  field/frame setting (mFieldMode), passed on to sceGsResetGraph
 * @param flag  nonzero for output mode 80 (0x50) instead of 2 and TIMER_setHblankRate(3) instead of 1; kept in mDTV
 * @return true when the mode was set, false when the draw and z formats do not go together
 */
bool cPS2GraphicsMan::applyDisplayMode(unsigned int displayWidth, unsigned int displayHeight, unsigned int w,
                                       unsigned int bufferHeight, unsigned int psm, unsigned int psm2,
                                       unsigned int zpsm, short resetMode, short interlaceMode, short fieldMode,
                                       int flag)
{
    if (!gs_isZFormatCompatible((this), psm2, zpsm))
        return false;

    mDisplayHeight = (int)displayHeight;
    mFBWidth = (int)w;
    mFBHeight = (int)bufferHeight;
    mCurrentFBFormat = (int)psm2;
    mDisplayFormat = (int)psm;
    mCurrentZBFormat = (int)zpsm;
    mInterlace = interlaceMode;
    mFieldMode = fieldMode;
    mCurrentFrameCount = 0;
    mDisplayWidth = (int)displayWidth;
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

    mFrameBufferWidth = (int)(((unsigned int)mFBWidth + 0x3F) >> 6);
    mDisplayBufferWidth = (int)(((unsigned int)mDisplayWidth + 0x3F) >> 6);

    switch ((unsigned int)mDisplayFormat) {
    case kGS_PSMCT32:
    case kGS_PSMCT24:
    case kGS_PSMZ32:
    case kGS_PSMZ24:
        mDither = 0;
        mDisplayPages = (unsigned int)mDisplayBufferWidth * (((unsigned int)mDisplayHeight
                + 0x1F) >> 5);
        break;
    case kGS_PSMCT16:
    case kGS_PSMCT16S:
    case kGS_PSMZ16:
    case kGS_PSMZ16S:
        mDither = 1;
        mDisplayPages = (unsigned int)mDisplayBufferWidth * (((unsigned int)mDisplayHeight
                + 0x3F) >> 6);
        break;
    }

    switch ((unsigned int)mCurrentFBFormat) {
    case kGS_PSMCT32:
    case kGS_PSMCT24:
    case kGS_PSMZ32:
    case kGS_PSMZ24:
        mDrawPages = (unsigned int)mFrameBufferWidth * (((unsigned int)mFBHeight + 0x1F) >> 5);
        break;
    case kGS_PSMCT16:
    case kGS_PSMCT16S:
    case kGS_PSMZ16:
    case kGS_PSMZ16S:
        mDrawPages = (unsigned int)mFrameBufferWidth * (((unsigned int)mFBHeight + 0x3F) >> 6);
        break;
    }

    switch ((unsigned int)mCurrentZBFormat) {
    case kGS_PSMZ32:
    case kGS_PSMZ24:
        mZBufferPages = (unsigned int)mFrameBufferWidth * (((unsigned int)mFBHeight + 0x1F) >> 5);
        break;
    case kGS_PSMZ16:
    case kGS_PSMZ16S:
        mZBufferPages = (unsigned int)mFrameBufferWidth * (((unsigned int)mFBHeight + 0x3F) >> 6);
        break;
    }

    int gs = (int)mTexMan;
    freeAllHeapBlocks__11cTextureMan(gs);
    mDrawBufferPage = allocLockedPages__11cTextureMani(gs, mDrawPages << 13);
    mDisplayBufferPage = allocLockedPages__11cTextureMani(gs, mDisplayPages << 13);
    mCurrentZBufferPage = allocLockedPages__11cTextureMani(gs, mZBufferPages << 13);

    // PORT: reads psm and psm2 as one 64-bit word.
    if (*(int64_t*)(unsigned int*)&mDisplayFormat == ((int64_t)kGS_PSMCT24 << 32 | kGS_PSMCT24))
        mTexMan->initTempHeap(mDrawBufferPage << 11,
                (unsigned int)mDisplayWidth * (unsigned int)mDisplayHeight
                        + (unsigned int)mFBWidth * (unsigned int)mFBHeight * 2);
    else if ((unsigned int)mDisplayFormat == kGS_PSMCT24)
        mTexMan->initTempHeap(mDisplayBufferPage << 11,
                (unsigned int)mDisplayWidth * (unsigned int)mDisplayHeight
                        + (unsigned int)mFBWidth * (unsigned int)mFBHeight);
    else
        mTexMan->initTempHeap(mCurrentZBufferPage << 11, (unsigned int)mFBWidth * (unsigned int)mFBHeight);

    FlushCache(0);
    *(volatile int64_t*)0x12001000 = 8;
    while (!(*(volatile int64_t*)0x12001000 & 8)) {
    }
    *(volatile int64_t*)0x12001000;

    sceGsResetGraph(resetMode, mInterlace, flag ? 80 : mOutputMode, mFieldMode);
    TIMER_setHblankRate(flag ? 3 : 1);
    flipDisplayBuffers(0, 1);
    return true;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", setDitherMatrix__15cPS2GraphicsManPi);
#ifdef SKIP_ASM
// The GS DIMX register (names: the GS manual's DIMX fields DM00 .. DM33, each followed by a reserved bit).
struct sPtBits_C198 {
    ulong DM00 : 3;
    ulong DM00Reserved : 1;
    ulong DM01 : 3;
    ulong DM01Reserved : 1;
    ulong DM02 : 3;
    ulong DM02Reserved : 1;
    ulong DM03 : 3;
    ulong DM03Reserved : 1;
    ulong DM10 : 3;
    ulong DM10Reserved : 1;
    ulong DM11 : 3;
    ulong DM11Reserved : 1;
    ulong DM12 : 3;
    ulong DM12Reserved : 1;
    ulong DM13 : 3;
    ulong DM13Reserved : 1;
    ulong DM20 : 3;
    ulong DM20Reserved : 1;
    ulong DM21 : 3;
    ulong DM21Reserved : 1;
    ulong DM22 : 3;
    ulong DM22Reserved : 1;
    ulong DM23 : 3;
    ulong DM23Reserved : 1;
    ulong DM30 : 3;
    ulong DM30Reserved : 1;
    ulong DM31 : 3;
    ulong DM31Reserved : 1;
    ulong DM32 : 3;
    ulong DM32Reserved : 1;
    ulong DM33 : 3;
    ulong DM33Reserved : 1;
};

/**
 * Packs a 4 x 4 dither matrix into the GS DIMX register value mDitherMatrix.
 *
 * Entry n of @p src goes into bits 4n to 4n + 2 and bit 4n + 3 is cleared (DIMX holds sixteen 3-bit entries, DM00 to
 * DM33, one nibble apart). cPS2GraphicsMan_Init calls it.
 *
 * @param src  the 16 dither values, row by row (only the low 3 bits are kept)
 */
void cPS2GraphicsMan::setDitherMatrix(int* src)
{
    (*(sPtBits_C198*)&mDitherMatrix).DM00 = src[0];
    (*(sPtBits_C198*)&mDitherMatrix).DM01 = src[1];
    (*(sPtBits_C198*)&mDitherMatrix).DM02 = src[2];
    (*(sPtBits_C198*)&mDitherMatrix).DM03 = src[3];
    (*(sPtBits_C198*)&mDitherMatrix).DM10 = src[4];
    (*(sPtBits_C198*)&mDitherMatrix).DM11 = src[5];
    (*(sPtBits_C198*)&mDitherMatrix).DM12 = src[6];
    (*(sPtBits_C198*)&mDitherMatrix).DM13 = src[7];
    (*(sPtBits_C198*)&mDitherMatrix).DM20 = src[8];
    (*(sPtBits_C198*)&mDitherMatrix).DM21 = src[9];
    (*(sPtBits_C198*)&mDitherMatrix).DM22 = src[10];
    (*(sPtBits_C198*)&mDitherMatrix).DM23 = src[11];
    (*(sPtBits_C198*)&mDitherMatrix).DM30 = src[12];
    (*(sPtBits_C198*)&mDitherMatrix).DM31 = src[13];
    (*(sPtBits_C198*)&mDitherMatrix).DM32 = src[14];
    (*(sPtBits_C198*)&mDitherMatrix).DM33 = src[15];
    (*(sPtBits_C198*)&mDitherMatrix).DM00Reserved = 0;
    (*(sPtBits_C198*)&mDitherMatrix).DM01Reserved = 0;
    (*(sPtBits_C198*)&mDitherMatrix).DM02Reserved = 0;
    (*(sPtBits_C198*)&mDitherMatrix).DM03Reserved = 0;
    (*(sPtBits_C198*)&mDitherMatrix).DM10Reserved = 0;
    (*(sPtBits_C198*)&mDitherMatrix).DM11Reserved = 0;
    (*(sPtBits_C198*)&mDitherMatrix).DM12Reserved = 0;
    (*(sPtBits_C198*)&mDitherMatrix).DM13Reserved = 0;
    (*(sPtBits_C198*)&mDitherMatrix).DM20Reserved = 0;
    (*(sPtBits_C198*)&mDitherMatrix).DM21Reserved = 0;
    (*(sPtBits_C198*)&mDitherMatrix).DM22Reserved = 0;
    (*(sPtBits_C198*)&mDitherMatrix).DM23Reserved = 0;
    (*(sPtBits_C198*)&mDitherMatrix).DM30Reserved = 0;
    (*(sPtBits_C198*)&mDitherMatrix).DM31Reserved = 0;
    (*(sPtBits_C198*)&mDitherMatrix).DM32Reserved = 0;
    (*(sPtBits_C198*)&mDitherMatrix).DM33Reserved = 0;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", setBrightnessColour__15cPS2GraphicsManP4tRGB);
#ifdef SKIP_ASM
static inline float clamp_C570(float x, float hi)
{
    return x >= 0.0f ? MinOf(x, hi) : 0.0f;
}


/**
 * Sets the screen brightness colour: mBrightnessColour[0..2] = @p colour's r, g and b, each clamped to 0..1 and times
 * 128, converted with fptoui (float to unsigned).
 *
 * cPS2GraphicsMan::flipDisplayBuffers multiplies these into the colour of the sprites that copy the draw buffer to the display buffer.
 * cPS2GraphicsMan_Init calls it.
 *
 * @param colour  the brightness per channel (1.0 = full)
 */
void cPS2GraphicsMan::setBrightnessColour(tRGB* colour)
{
    float one = 1.0f;
    mBrightnessColour[0] = fptoui(clamp_C570(colour->R, one) * 128.0f);
    mBrightnessColour[1] = fptoui(clamp_C570(colour->G, one) * 128.0f);
    mBrightnessColour[2] = fptoui(clamp_C570(colour->B, one) * 128.0f);
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", cPS2GraphicsMan_getBrightnessColour);
#ifdef SKIP_ASM
struct sRGB_C638 {
    float x, y, z;
    sRGB_C638() {}
    sRGB_C638(const sRGB_C638& o) { x = o.x; y = o.y; z = o.z; }
};

/**
 * Returns the screen brightness colour: mBrightnessColour[0..2] divided by 128 (the inverse of cPS2GraphicsMan::setBrightnessColour).
 *
 * @return the r, g and b brightness, 1.0 = full
 */
extern "C" sRGB_C638 cPS2GraphicsMan_getBrightnessColour(cPS2GraphicsMan* self)
{
    sRGB_C638 colour;
    colour.x = (float)(unsigned int)self->mBrightnessColour[0] * 0.0078125f;
    colour.y = (float)(unsigned int)self->mBrightnessColour[1] * 0.0078125f;
    colour.z = (float)(unsigned int)self->mBrightnessColour[2] * 0.0078125f;
    return colour;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", setScreenFade__15cPS2GraphicsManf);
#ifdef SKIP_ASM
static inline float clamp_C720(float x, float hi)
{
    return x >= 0.0f ? MinOf(x, hi) : 0.0f;
}

/**
 * Sets the screen alpha mScreenAlpha to (1 - @p alpha clamped to 0..1) * 128, converted with fptoui.
 *
 * cPS2GraphicsMan::flipDisplayBuffers uses it as the alpha of the sprites that copy the draw buffer to the display buffer and turns blending
 * on when it is not 128. cPS2GraphicsMan_Init and cSpeedBoostFX__cSpeedBoostFX (with 0, i.e. 128) call it.
 *
 * @param alpha  the amount to fade the screen (0 = none, 1 = full)
 */
void cPS2GraphicsMan::setScreenFade(float alpha)
{
    mScreenAlpha = fptoui((1.0f - clamp_C720(alpha, 1.0f)) * 128.0f);
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", getScreenFade__15cPS2GraphicsMan);
#ifdef SKIP_ASM
/**
 * Returns the screen fade set by cPS2GraphicsMan::setScreenFade: 1 - mScreenAlpha / 128.
 *
 * @return the fade amount (0 = none)
 */
float cPS2GraphicsMan::getScreenFade()
{
    unsigned int rawAlpha = (unsigned int)mScreenAlpha;
    return 1.0f - (float)rawAlpha * 0.0078125f;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", InitTextures__15cPS2GraphicsMani);
#ifdef SKIP_ASM
/**
 * Clears the texture table mTextureAdded (0x1F40 bytes) and sets the texture manager's memory type
 * (cTextureMan::SetTextureMemType).
 *
 * @param memtype  the memory type for textures (On Tour memtype)
 */
void cPS2GraphicsMan::InitTextures(int memtype)
{
    MEM_fill(&mTextureAdded[0], 0, 8000);
    mTexMan->SetTextureMemType(memtype);
}
#endif


//100%
INCLUDE_ASM("render/ps2graphicsman", PlatformUploadTextures__15cPS2GraphicsMan);
#ifdef SKIP_ASM
/**
 * Makes the staged texture table current.
 *
 * MEM_copy()s 8000 bytes (0x1F40) from mTextureAdded to mTextureUploaded. Called by cGraphicsMan::UploadTextures()
 * through slot 121.
 */
void cPS2GraphicsMan::PlatformUploadTextures()
{
    MEM_copy(&mTextureUploaded[0], &mTextureAdded[0], 8000);
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", PlatformPurgeTextures__15cPS2GraphicsMan);
#ifdef SKIP_ASM
/**
 * Removes every loaded texture: for each of the 2000 slots with a non-zero mTextureUploaded entry calls virtual slot 50
 * (the remove) with its index.
 */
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
/**
 * Passes a memory type to the texture manager (cTextureMan::SetTextureMemType).
 *
 * @param memType  the texture memory type
 */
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

static inline int clampZ_C8C0(int v, int lo, int hi)
{
    return v < lo ? lo : (v > hi ? hi : v);
}
/**
 * Registers a texture from an EA shape record: works out its texel and CLUT formats and passes it on to vtable slot 47
 * (cPS2GraphicsMan::AddTexture1).
 *
 * The record is On Tour's SHAPE: type is the pixel format and next the offset to the next record (the palette);
 * flags bit 0x1000 means the texels sit at dataoffset (else right after the 16-byte header), bit 0x2000 picks the
 * swizzled format, and its top four bits are the mipmap count. Type kSHAPE_PAL4 gives texel format 11 (12 when
 * swizzled) and kSHAPE_PAL8 gives 9 (10), both with CLUT format 1 and the palette record's texels; kSHAPE_RGB15 gives 2
 * and kSHAPE_RGB32 gives 0, without a CLUT. A palettised record whose offset is 0 would make the palette record null
 * and be dereferenced.
 *
 * For a mipmapped record with a non-zero centerx it then computes k = -16 * log2(240 / (centerx / 16384)), clamped to
 * -2047..-135, and calls cPS2GraphicsMan::setTextureFilter(this, id, 5, 1, 0, k). Slot 46 of cPS2GraphicsMan_vtbl.
 *
 * @param pShp  the shape record
 * @param textureName  the texture name, passed through
 * @param lockType  the lock type, passed through
 * @param copyMem  the copy-memory flag, passed through
 * @param bindId  the bind id, passed through
 * @return the texture id slot 47 returns
 */
int cPS2GraphicsMan::AddTexture(const SHAPE* pShp, const char* textureName, int lockType, int copyMem, int bindId)
{
    const SHAPEIMAGE* src = (const SHAPEIMAGE*)pShp;
    int fmt = 0;
    int cls = 0;
    void* pal = 0;
    void* data;
    unsigned int type = *(unsigned char*)src;
    // ORIGINAL-PTR: a SHAPE file blob: the palette shape starts next bytes after this one, and the pixels start
    // dataoffset bytes into a shape (flag 0x1000) or right after its 16-byte header
    switch (type) {
    case kSHAPE_PAL4: {
        const SHAPEIMAGE* base = src->next ? (const SHAPEIMAGE*)((char*)src + src->next) : 0;
        fmt = 11;
        if (src->flags & 0x2000) fmt = 0xC;
        cls = 1;
        if (base->flags & 0x1000)
            pal = (char*)base + base->dataoffset;
        else
            pal = (char*)&base->dataoffset;
        break;
    }
    case kSHAPE_PAL8: {
        const SHAPEIMAGE* base = src->next ? (const SHAPEIMAGE*)((char*)src + src->next) : 0;
        fmt = 9;
        if (src->flags & 0x2000) fmt = 10;
        cls = 1;
        if (base->flags & 0x1000)
            pal = (char*)base + base->dataoffset;
        else
            pal = (char*)&base->dataoffset;
        break;
    }
    case kSHAPE_RGB15:
        fmt = 2;
        break;
    case kSHAPE_RGB32:
        fmt = 0;
        break;
    default:
        break;
    }
    unsigned int flags = src->flags;
    data = (char*)&src->dataoffset;
    if (flags & 0x1000)
        data = (char*)src + src->dataoffset;
    int textureId = AddTexture1((const char*)data, (const char*)textureName, src->width, src->height,
        flags >> 28, fmt, cls, (const char*)pal, lockType, copyMem, bindId);
    if ((src->flags & 0xF0000000) != 0 && src->centerx != 0) {
        double lodValue = fptodp(240.0f / ((float)src->centerx * (1.0f / 16384.0f)));
        lodValue = log(lodValue);
        lodValue = dpmul(lodValue, 1.4426950408889634);
        lodValue = dpsub(0.0, lodValue);
        lodValue = dpmul(lodValue, 16.0);
        int k = dptoli(lodValue);
        k = clampZ_C8C0(k, -0x7FF, -135);
        setTextureFilter(textureId, 5, 1, 0, k);
    }
    return textureId;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", AddTexture1__15cPS2GraphicsManPCcT1UiUiUiiiT1iii);
#ifdef SKIP_ASM
/**
 * Creates a texture in the texture manager (cTextureMan::AddTexture on mTexMan) and marks its id in mTextureAdded.
 *
 * All eleven arguments go through unchanged; mTextureAdded[id] is set to 1. Slot 47 of cPS2GraphicsMan_vtbl;
 * cPS2GraphicsMan::AddTexture calls it through the vtable.
 *
 * @param pixels  the texel data
 * @param name  the texture name
 * @param width  the width in texels
 * @param height  the height in texels
 * @param mipmapCount  the mipmap count
 * @param texelFormat  the texel format
 * @param clutFormat  the CLUT format
 * @param clutData  the CLUT data
 * @param lockType  the lock type
 * @param copyMem  the copy-memory flag
 * @param bindId  the bind id
 * @return the new texture id
 */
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
/**
 * Removes texture @p idx from the texture manager (cTextureMan::RemoveTexture) and clears its slot in mTextureUploaded.
 *
 * @param idx  the texture id (On Tour texid)
 */
void cPS2GraphicsMan::RemoveTexture(int idx)
{
    mTexMan->RemoveTexture(idx);
    mTextureUploaded[idx] = 0;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", IsValidTexture__15cPS2GraphicsMani);
#ifdef SKIP_ASM
// PORT: 64-bit `ulong` bitfield (GS TEX0 register layout)
struct sGsTex0 {
    ulong TBP0 : 14;
    ulong TBW : 6;
    ulong PSM : 6;
    ulong TW : 4;
    ulong TH : 4;
    ulong TCC : 1;
    ulong TFX : 2;
    ulong CBP : 14;
    ulong CPSM : 4;
    ulong CSM : 1;
    ulong CSA : 5;
    ulong CLD : 3;
};

struct sPartTex {
    char pad[0x38];
    sGsTex0 tex0;
};

struct sPartTexTable {
    int pad[2];
    sPartTex* entries[2000];
};

/**
 * Tells whether a texture id is usable: negative ids count as valid (no texture), ids below 2000 are valid when the
 * texture manager has an entry, larger ids are not.
 *
 * @param idx  the texture id (On Tour texid)
 * @return 1 if valid, else 0
 */
bool cPS2GraphicsMan::IsValidTexture(int idx)
{
    sPartTexTable* texTable = (sPartTexTable*)mTexMan;
    int valid;
    if (idx >= 0) {
        if (idx < 2000) {
            valid = texTable->entries[idx] != 0;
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
/**
 * Sets a texture's texture function (TEX0.TFX): forwards to cTextureMan::setTextureFunction on mTexMan.
 *
 * cPS2GraphicsMan::DrawCharModel calls it with TFX 3 (highlight 2).
 *
 * @param idx  the texture id
 * @param tfx  the texture function
 */
void cPS2GraphicsMan::setTextureFunction(int idx, int tfx)
{
    mTexMan->setTextureFunction(idx, tfx);
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", CreateScreenGrabTexture__15cPS2GraphicsManR17tScreenGrabHandleUiUi);
#ifdef SKIP_ASM
/**
 * Creates a screen-grab texture: stores the texture id returned by virtual slot 52 (@p width, @p height, 0) in the handle's
 * second word.
 *
 * @param out  the tScreenGrabHandle to fill
 * @param width  the texture width (On Tour width)
 * @param height  the texture height (On Tour height)
 */
void cPS2GraphicsMan::CreateScreenGrabTexture(tScreenGrabHandle& out, unsigned int width, unsigned int height)
{
    out.mTextureId = AddLockedFrameTexture(width, height, 0);
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", RemoveScreenGrabTexture__15cPS2GraphicsManR17tScreenGrabHandle);
#ifdef SKIP_ASM
/**
 * Releases a screen-grab texture: when the handle's texture id is not kNoScreenGrab (-1), frees it in the texture
 * manager (cTextureMan::unlockTexture), removes it (virtual slot 50) and sets the id to kNoScreenGrab.
 *
 * @param item  the tScreenGrabHandle to release
 */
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
#include "bx/math3d.h"

typedef int cQuad128_CC98 __attribute__((mode(TI)));

/**
 * Copies the current frame buffer into a screen-grab texture.
 *
 * Pushes the render state, looks up the texture named by @p obj[1] in the texture table, and builds a GS packet that
 * points FRAME at that texture and draws the display buffer into it as a textured sprite, then restores the scissor and
 * queues the packet on the render ring.
 *
 * @param screenGrabHandle  the screen grab (its mTextureId names the texture)
 */
void cPS2GraphicsMan::TakeScreenGrab(const tScreenGrabHandle& screenGrabHandle)
{
    m_pCurrentDrawState[1] = *m_pCurrentDrawState;
    m_pCurrentDrawState++;
    tTexInfo* tex = mTexMan->m_pTexInfo[screenGrabHandle.mTextureId].pTexInfo;
    m_pCurrentDrawState->m_bitGroups[0] = (int)m_pCurrentDrawState->m_bitGroups[0] & ~0x3C0;
    m_pCurrentDrawState->m_bitGroups[3] &= 0xC0000000;
    unsigned int buf = mVifCursor;
    int textureBlock = tex->mTexAddr / 32;
    int dispBlock = mDisplayBufferAddress << 5;
    int dispBufferWidth = mDisplayBufferWidth;
    unsigned int zbufPage = mCurrentZBufferPage;
    ulong* packet = claimBuffer__14cPS2ScratchPadUiii(SPRMan_view, buf, -1, 0);
    *(cQuad128_CC98*)packet = 0x10000013;
    packet[2] = 0;
    packet[3] = 0x5000001200000000UL;
    packet += 4;
    packet[0] = 0x1000000000008011UL;
    packet[1] = 0xE;
    packet[2] = (int64_t)textureBlock | 0x40000;
    packet[3] = 76;
    packet[4] = (ulong)(zbufPage | 0x1000000) | 0x100000000UL;
    packet[5] = 78;
    packet[6] = 0xff000000ff0000UL;
    packet[7] = 0x40;
    packet[8] = 0x30000;
    packet[9] = 71;
    packet[10] = 0;
    packet[11] = 0x18;
    packet[12] = 42;
    packet[13] = 66;
    packet[14] = 0x8000000080UL;
    packet[15] = 59;
    packet[16] = 0;
    packet[17] = 20;
    packet[18] = (int64_t)dispBlock | (int64_t)dispBufferWidth << 14 | 0x2a8000000L;
    packet[19] = 6;
    packet[20] = 278;
    packet[21] = 0;
    uPtFloatBits one;
    one.f = 1.0f;
    packet[22] = ((ulong)one.i << 32) | 0x80808080UL;
    packet[23] = 1;
    packet += 24;
    int dispHeight = mDisplayHeight;
    int dispWidth = mDisplayWidth;
    packet[0] = 0x80008;
    packet[1] = 3;
    packet[2] = 0xffff00000000UL;
    packet[3] = 5;
    packet[4] = (int64_t)(dispWidth * 16 - 8) | (int64_t)(dispHeight * 16 - 8) << 16;
    packet[5] = 3;
    packet[6] = 0xffff10001000UL;
    packet[7] = 5;
    packet += 8;
    packet[0] = 0;
    packet[1] = 0x3f;
    packet[2] = (ulong)mScissor[0] | (ulong)(mScissor[0] + (mScissor[2] - 1)) << 16 | (ulong)mScissor[1] << 32 |
                (ulong)(mScissor[1] + (mScissor[3] - 1)) << 48;
    packet[3] = 0x40;
    packet += 4;
    unsigned int next = flushBufferTo__14cPS2ScratchPadPci(SPRMan_view, packet, 4);
    mVifCursor = next;
    cPS2DeferManager* ring = mpDeferMan;
    sDrawState* rs = m_pCurrentDrawState;
    if (ring->mNumSubmitDMA < 2600) {
        rs->m_bitGroups[2] = ((int)rs->m_bitGroups[2] & ~0x1F) | (ring->mActivePortIndex & 0x1F);
        int key = ring->mActiveViewIndex;
        tDeferSubmit* ringEntry = (tDeferSubmit*)((ring->mNumSubmitDMA++ << 7)
            + ((unsigned int)ring->mSubmits | 0x30000000));
        ringEntry->mDrawState = *rs;
        ringEntry->mPacket = buf;
        ringEntry->mTail = next;
        ringEntry->mViewIndex = key;
        ringEntry->mContinuation = 0;
    }
    mSkipNextPageFlip = 1;
    mVifCursor += 0x10;
    m_pCurrentDrawState--;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", setTextureFilter__15cPS2GraphicsManiiiii);
#ifdef SKIP_ASM
/**
 * Sets a texture's filtering (TEX1 MMIN, MMAG, L and K): forwards to cTextureMan::setTextureFilter on mTexMan.
 *
 * cPS2GraphicsMan::AddTexture calls it with MMIN 5, MMAG 1, L 0 and a K it computes; the tile constructor in
 * movie/ps2/ps2videodriver
 * (SSX_VD_PS2_SINGLE_BUFFERD::SSX_VD_PS2_SINGLE_BUFFERD) calls it with zeros.
 *
 * @param idx  the texture id
 * @param mmin  the minifying filter (MMIN)
 * @param mmag  the magnifying filter (MMAG)
 * @param lodL  the LOD shift (L)
 * @param k  the LOD offset (K)
 */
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

/**
 * Replaces the texels of texture @p textureId with an EA shape record's, unpacking a compressed record first.
 *
 * Formats as in cPS2GraphicsMan::AddTexture: kSHAPE_PAL4 gives texel format 11 (12 swizzled), kSHAPE_PAL8 gives 9 (10),
 * both with CLUT format 1 and the next record's palette; kSHAPE_RGB15 gives 2 and kSHAPE_RGB32 gives 0. When the bytes
 * after the header start kREFPACK_TYPE kREFPACK_MAGIC (0x10 0xFB: a packed stream whose 24-bit size follows) it
 * allocates size + 0x10 bytes (label str_unpack), copies the header, unpacks the data with unpack, clears bit 7 of the
 * type byte and uses the copy, freeing it with MEM_free afterwards.
 *
 * Calls vtable slot 49 (cPS2GraphicsMan::SetNewTextureData1) with (@p textureId, texels, width, height, mipmap count, texel format, CLUT format,
 * palette, @p copyMem). Slot 48 of cPS2GraphicsMan_vtbl.
 *
 * @param textureId  the texture id
 * @param objp  the shape record
 * @param copyMem  the copy-memory flag, passed through
 */
void cPS2GraphicsMan::SetNewTextureData(int textureId, const SHAPE* objp, int copyMem)
{
    cPS2GraphicsMan* self = this;
    SHAPEIMAGE* obj = (SHAPEIMAGE*)objp;
    int mode = 0;
    char* extra = 0;
    int flagB = 0;
    unsigned int type = *(unsigned char*)obj;
    // ORIGINAL-PTR: a SHAPE file blob: the palette shape starts next bytes after this one, the pixels start
    // dataoffset bytes into a shape (flag 0x1000) or right after its 16-byte header, and a packed shape's stream
    // header is read byte by byte
    switch (type) {
    case kSHAPE_PAL4: {
        mode = 11;
        int w = obj->next;
        flagB = 1;
        char* sub = w ? (char*)obj + w : 0;
        int hi = obj->flags & 0x2000;
        if (hi) mode = 0xC;
        if (((SHAPEIMAGE*)sub)->flags & 0x1000)
            extra = sub + *(int*)(sub + 0x10);
        else
            extra = sub + 0x10;
        break;
    }
    case kSHAPE_PAL8: {
        mode = 9;
        int w = obj->next;
        flagB = 1;
        char* sub = w ? (char*)obj + w : 0;
        int hi = obj->flags & 0x2000;
        if (hi) mode = 10;
        if (((SHAPEIMAGE*)sub)->flags & 0x1000)
            extra = sub + *(int*)(sub + 0x10);
        else
            extra = sub + 0x10;
        break;
    }
    case kSHAPE_RGB15:
        mode = 2;
        break;
    case kSHAPE_RGB32:
        mode = 0;
        break;
    }
    int allocated = 0;
    char* unpackedCopy = 0;
    char* afterHeader = (char*)&obj->dataoffset;
    unsigned int fC;
    char* data;
    unsigned char* ob = (unsigned char*)obj;
    if (ob[16] == kREFPACK_TYPE && ob[17] == kREFPACK_MAGIC) {
        unsigned int size = (ob[18] << 16 | ob[19] << 8 | ob[20]) + 0x10;
        allocated = 1;
        unpackedCopy = (char*)operator_new(size, "unpack", 0x80000100, 0);
        MEM_move((unsigned char*)unpackedCopy, (unsigned char*)obj, 0x10);
        char* payload = unpackedCopy + 0x10;
        unpack(afterHeader, payload);
        *(unsigned char*)unpackedCopy &= 0x7F;
        if (((SHAPEIMAGE*)unpackedCopy)->flags & 0x1000) {
            data = unpackedCopy + *(int*)(unpackedCopy + 0x10);
            fC = obj->flags;
        } else {
            data = unpackedCopy + 0x10;
            fC = obj->flags;
        }
    } else {
        if (obj->flags & 0x1000)
            data = (char*)obj + obj->dataoffset;
        else
            data = afterHeader;
        fC = obj->flags;
    }
    self->SetNewTextureData1(textureId, data, obj->width, obj->height, fC >> 28, mode, flagB, extra, copyMem);
    if (allocated) {
        MEM_free(unpackedCopy);
    }
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", SetNewTextureData1__15cPS2GraphicsManiPCcUiUiUiiiT2i);
#ifdef SKIP_ASM
/**
 * Replaces a texture's pixels and CLUT from raw data: forwards all arguments to cTextureMan::SetNewTextureData on mTexMan.
 *
 * cTextureMan::SetNewTextureData copies @p pixels and @p clutData into the texture's own buffers when @p copyData is set and drops its VRAM copy so
 * it is uploaded again; the size and format arguments are not used there.
 *
 * @param texId  the texture id
 * @param pixels  the new pixel data, or 0
 * @param width  width in texels (unused)
 * @param height  height in texels (unused)
 * @param mipCount  mip level count (unused)
 * @param texelFormat  texel format (unused)
 * @param clutFormat  CLUT format (unused)
 * @param clutData  the new CLUT, or 0
 * @param copyData  nonzero to copy the data into the texture's buffers
 */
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
/**
 * Redirects drawing into a locked texture.
 *
 * Builds a GS packet with cTextureMan::LockFrameToTexture that sets FRAME, the scissor and XYOFFSET for texture @p idx, and queues it on
 * the render ring.
 *
 * @param idx  the texture id from cPS2GraphicsMan::AddLockedFrameTexture()
 * @return 1
 */
// PORT: uncached (0x30000000) pointers held in int.
// Uploads texture idx into the uncached buffer and queues a ring entry for it.
bool cPS2GraphicsMan::LockFrameToTexture(int idx, int)
{
    unsigned int buf = mVifCursor;
    unsigned int packetAddr = buf | 0x30000000;
    mTexMan->LockFrameToTexture(idx, (ulong**)&packetAddr);
    unsigned int next = packetAddr & 0x0FFFFFFF;
    mVifCursor = next;
    cPS2DeferManager* ring = mpDeferMan;
    sDrawState* rs = m_pCurrentDrawState;
    if (ring->mNumSubmitDMA < 2600) {
        rs->m_bitGroups[2] = (((int)rs->m_bitGroups[2]) & ~0x1F) | (ring->mActivePortIndex & 0x1F);
        int key = ring->mActiveViewIndex;
        // ORIGINAL-PTR: the GS packet and the defer record are written through the EE's uncached-accelerated alias
        // (address | 0x30000000, a hardware address segment), so the index is added to the aliased address
        tDeferSubmit* ringEntry = (tDeferSubmit*)((ring->mNumSubmitDMA++ << 7) + ((unsigned int)((&ring->mSubmits[0])) | 0x30000000));
        ringEntry->mDrawState = *rs;
        ringEntry->mPacket = buf;
        ringEntry->mTail = next;
        ringEntry->mViewIndex = key;
        ringEntry->mContinuation = 0;
    }
    mVifCursor += 0x10;
    return true;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", RestoreFrameLock__15cPS2GraphicsMan);
#ifdef SKIP_ASM
/**
 * Points drawing back at the normal frame buffer after cPS2GraphicsMan::LockFrameToTexture().
 *
 * Writes a GS packet that restores FRAME (base, width, pixel format), the scissor from the screen rectangle and
 * XYOFFSET to the screen centre, and queues it. Returns 0, where On Tour's bool version presumably reports success.
 *
 * @return 0
 */
// PORT: 64-bit `ulong` GS packet words; uncached (0x30000000) pointers held in int.
bool cPS2GraphicsMan::RestoreFrameLock()
{
    unsigned int buf = mVifCursor;
    // ORIGINAL-PTR: the GS packet and the defer record are written through the EE's uncached-accelerated alias
    // (address | 0x30000000, a hardware address segment)
    ulong* packet = (ulong*)(buf | 0x30000000);
    packet[0] = 0x10000006;
    packet[1] = 0;
    packet[2] = (ulong)34816 << 45;
    packet[3] = (ulong)0x50000005 << 32;
    packet[4] = ((ulong)0x10000000 << 32) | 0x8004;
    packet[5] = 0xE;
    packet[6] = (ulong)((unsigned int)mCurrentFrameBufferPage) | ((ulong)((unsigned int)mFrameBufferWidth) << 16) | ((ulong)((unsigned int)mCurrentFBFormat) << 24);
    packet[7] = 76;
    packet[8] = (ulong)mScissor[0] | ((ulong)(mScissor[0] + (mScissor[2] - 1)) << 16) | ((ulong)mScissor[1] << 32) | ((ulong)(mScissor[1] + (mScissor[3] - 1)) << 48);
    packet[9] = 0x40;
    packet[10] = (ulong)mScissor[0] | ((ulong)(mScissor[0] + (mScissor[2] - 1)) << 16) | ((ulong)mScissor[1] << 32) | ((ulong)(mScissor[1] + (mScissor[3] - 1)) << 48);
    packet[11] = 65;
    packet[12] = (ulong)((0x800 - (((unsigned int)mFBWidth) >> 1)) << 4) | ((ulong)((0x800 - (((unsigned int)mFBHeight) >> 1)) << 4) << 32);
    packet[13] = 0x18;
    packet += 14;
    unsigned int next = (unsigned int)packet & 0x0FFFFFFF;
    cPS2DeferManager* ring = mpDeferMan;
    sDrawState* rs = m_pCurrentDrawState;
    mVifCursor = next;
    int one = 1;
    if (ring->mNumSubmitDMA < 2600) {
        rs->m_bitGroups[2] = (((int)rs->m_bitGroups[2]) & ~0x1F) | (ring->mActivePortIndex & 0x1F);
        int key = ring->mActiveViewIndex;
        tDeferSubmit* ringEntry = (tDeferSubmit*)((ring->mNumSubmitDMA++ << 7) + ((unsigned int)((&ring->mSubmits[0])) | 0x30000000));
        ringEntry->mDrawState = *rs;
        ringEntry->mContinuation = one;
        ringEntry->mTail = next;
        ringEntry->mViewIndex = key;
        ringEntry->mPacket = buf;
    }
    mVifCursor += 0x10;
    return false;
}
#endif


//100%
INCLUDE_ASM("render/ps2graphicsman", writeFrameRegPacket__15cPS2GraphicsManPPUlii);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Appends a GS packet that sets FRAME_1 (@p mode 0) or FRAME_2 (@p mode 1) to the draw buffer with frame mask
 * @p frameMask; any other @p mode writes nothing.
 *
 * The packet is a zero DMA word pair, VIF FLUSH and DIRECT, an A+D GIF tag and the FRAME value: the draw buffer page
 * (+0x5A84), mFrameBufferWidth and mCurrentFBFormat, with FBMSK = @p frameMask. Advances *@p pp by six words. Likely
 * bug: the DIRECT code covers 1 quadword in mode 0 but 2 in mode 1, although both send a GIF tag and one register
 * quadword. Nothing in the retail code references it.
 *
 * @param pp  the packet cursor
 * @param frameMask  the FBMSK bits (1 = do not write that bit)
 * @param mode  kGS_Context1 (0) or kGS_Context2 (1)
 */
void cPS2GraphicsMan::writeFrameRegPacket(ulong** pp, int frameMask, int mode)
{
    ulong* packet = *pp;
    switch (mode) {
    case kGS_Context1:
        packet[1] = ((ulong)0x50000001 << 32) | 0x11000000;
        packet[2] = ((ulong)0x10000000 << 32) | 0x8001;
        packet[3] = 0xE;
        packet[0] = 0;
        packet[4] = (ulong)(unsigned int)mCurrentFrameBufferPage | ((ulong)(unsigned int)mFrameBufferWidth << 16) | ((ulong)(unsigned int)mCurrentFBFormat << 24) | ((ulong)frameMask << 32);
        packet[5] = 76;
        break;
    case kGS_Context2:
        packet[1] = ((ulong)0x50000002 << 32) | 0x11000000;
        packet[2] = ((ulong)0x10000000 << 32) | 0x8001;
        packet[3] = 0xE;
        packet[0] = 0;
        packet[4] = (ulong)(unsigned int)mCurrentFrameBufferPage | ((ulong)(unsigned int)mFrameBufferWidth << 16) | ((ulong)(unsigned int)mCurrentFBFormat << 24) | ((ulong)frameMask << 32);
        packet[5] = 77;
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
/**
 * Creates a texture the frame can later be rendered into.
 *
 * Calls cTextureMan::AddLockedFrameTexture on the texture manager (mTexMan, +0x18F4), which allocates the "LockTex"
 * texture.
 *
 * @param width  the texture width
 * @param height  the texture height
 * @param texelFormat  the texel format (On Tour texeltype)
 * @return the new texture id
 */
int cPS2GraphicsMan::AddLockedFrameTexture(int width, int height, int texelFormat)
{
    return mTexMan->AddLockedFrameTexture(width, height, texelFormat);
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", AddProjectiveTexture__15cPS2GraphicsManRC8t4VectorRC8t4MatrixT2fi);
#ifdef SKIP_ASM
/**
 * Appends a projected texture to mProjTextures and increments mNumShdw (On Tour AddProjectiveTexture(pos,
 * clipMat, projMat, intensity, texid)). There is no bound check on the 8-entry array.
 *
 * @param pos  the projector position (mShdwProjPos)
 * @param clipMat  the clip matrix (mShdwClipMat)
 * @param projMat  the projection matrix (mShdwProjMat)
 * @param intensity  the intensity (mShdwIntensity)
 * @param i  the texture id (On Tour texid; mShdwTexID)
 */
void cPS2GraphicsMan::AddProjectiveTexture(const t4Vector& pos, const t4Matrix& clipMat, const t4Matrix& projMat,
                                           float intensity, int i)
{
    ((&mProjTextures[0]))[mNumShdw].mShdwProjPos = pos;
    Mat4CopySwappedVolatile(&((&mProjTextures[0]))[mNumShdw].mShdwClipMat, &clipMat);
    Mat4CopySwappedVolatile(&((&mProjTextures[0]))[mNumShdw].mShdwProjMat, &projMat);
    ((&mProjTextures[0]))[mNumShdw].mShdwIntensity = intensity;
    ((&mProjTextures[0]))[mNumShdw].mShdwTexID = i;
    mNumShdw++;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", ShadowClearLockTexture__15cPS2GraphicsManiRC5tARGB);
#ifdef SKIP_ASM
extern "C" void cTextureMan_ShadowClearLockTexture_D800(void* texset, int idx, const tARGB& color, unsigned int* buf)
    __asm__("ShadowClearLockTexture__11cTextureManiPfPPUl");

// Release-build assert: expands to an empty do { } while (0); its loop notes keep the target's scheduling.
#define ASSERT_D800(cond) do { } while (0)

/**
 * Clears a locked shadow texture to a colour.
 *
 * Builds a packet with cTextureMan::ShadowClearLockTexture that draws a full-size sprite of @p color over texture @p idx, and queues it on
 * the render ring.
 *
 * @param idx  the texture id
 * @param color  the clear colour
 */
// PORT: uncached (0x30000000) pointers held in int.
// Like cPS2GraphicsMan::LockFrameToTexture for the two-argument upload; the queued entry is flagged.
void cPS2GraphicsMan::ShadowClearLockTexture(int idx, const tARGB& color)
{
    unsigned int buf = mVifCursor;
    unsigned int packetAddr = buf | 0x30000000;
    cTextureMan_ShadowClearLockTexture_D800(((void*)mTexMan), idx, color, &packetAddr);
    unsigned int next = packetAddr & 0x0FFFFFFF;
    mVifCursor = next;
    cPS2DeferManager* ring = mpDeferMan;
    sDrawState* rs = m_pCurrentDrawState;
    if (ring->mNumSubmitDMA < 2600) {
        rs->m_bitGroups[2] = (((int)rs->m_bitGroups[2]) & ~0x1F) | (ring->mActivePortIndex & 0x1F);
        int key = ring->mActiveViewIndex;
        // ORIGINAL-PTR: the GS packet and the defer record are written through the EE's uncached-accelerated alias
        // (address | 0x30000000, a hardware address segment), so the index is added to the aliased address
        tDeferSubmit* ringEntry =
            (tDeferSubmit*)((ring->mNumSubmitDMA++ << 7) + ((unsigned int)((&ring->mSubmits[0])) | 0x30000000));
        ASSERT_D800(ringEntry != 0);
        ringEntry->mDrawState = *rs;
        ringEntry->mPacket = buf;
        ringEntry->mTail = next;
        ringEntry->mViewIndex = key;
        ringEntry->mContinuation = 1;
    }
    mVifCursor += 0x10;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", GetTextureWidth__15cPS2GraphicsMani);
#ifdef SKIP_ASM
/**
 * Returns the width of texture @p idx: 1 << TW from its GS TEX0 register. @p idx is not range-checked.
 *
 * @param idx  the texture id (On Tour texid)
 * @return the width in texels
 */
// PORT: 64-bit `ulong` bitfield (GS TEX0 register layout)
int cPS2GraphicsMan::GetTextureWidth(int idx)
{
    sPartTexTable* texTable = (sPartTexTable*)mTexMan;
    return 1 << texTable->entries[idx]->tex0.TW;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", GetTextureHeight__15cPS2GraphicsMani);
#ifdef SKIP_ASM
/**
 * Returns the height of texture @p idx: 1 << TH from its GS TEX0 register. @p idx is not range-checked.
 *
 * @param idx  the texture id (On Tour texid)
 * @return the height in texels
 */
// PORT: 64-bit `ulong` bitfield (GS TEX0 register layout)
int cPS2GraphicsMan::GetTextureHeight(int idx)
{
    sPartTexTable* texTable = (sPartTexTable*)mTexMan;
    return 1 << texTable->entries[idx]->tex0.TH;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", computeMatrices__15cPS2GraphicsMan);
#ifdef SKIP_ASM
extern "C" void cPS2DeferManager_findOrAddViewState(void* ring, t4Matrix* m);

/**
 * Recomputes the cached transform matrices from the current view matrix and sets mMatricesValid to 1.
 *
 * With VU0 (row vectors, so the left matrix applies first): mScreenWorld = *mCurrentView x mScreenMatrix; mWorld =
 * *mCurrentView; mGuardBandMatrix = mWorld x mView; mNetMatrix = mWorld x mViewProj (each product goes through a stack
 * copy). Then hands mWorld to the defer manager with cPS2DeferManager_findOrAddViewState on mpDeferMan. cPS2GraphicsMan::updateNetMat calls it
 * when mMatricesValid is 0, and many draw paths in render/particle and render/ps2bezierman call it directly.
 *
 */
void cPS2GraphicsMan::computeMatrices()
{
    mMatricesValid = 1;
    t4Matrix copy;
    t4Matrix product;
    Mat4MulVolatile(&product, ((&mScreenMatrix)), mCurrentView);
    Mat4CopyVolatile(&copy, &product);
    Mat4CopyVolatile(((&mScreenWorld)), &copy);
    Mat4CopyVolatile(((&mWorld)), mCurrentView);
    Mat4MulVolatile(&product, ((&mView)), ((&mWorld)));
    Mat4CopyVolatile(&copy, &product);
    Mat4CopyVolatile(((&mGuardBandMatrix)), &copy);
    Mat4MulVolatile(&product, ((&mViewProj)), ((&mWorld)));
    Mat4CopyVolatile(&copy, &product);
    Mat4CopyVolatile(((&mNetMatrix)), &copy);
    cPS2DeferManager_findOrAddViewState(mpDeferMan, ((&mWorld)));
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", GetOutCode__15cPS2GraphicsManRC8t4Vector);
#ifdef SKIP_ASM
/**
 * Computes the clip outcode of a point against the current screen bounds.
 *
 * Refreshes the matrices if mMatricesValid is clear (cPS2GraphicsMan::computeMatrices), transforms @p point by mScreenWorld and divides x
 * and y by w. Bits: 2 / 1 for x below mClipMin.x / above mClipMax.x, 8 / 4 for y below / above, and when w is
 * positive 0x20 for z above mClipMin.z and 0x10 for z below mClipMax.z (z is not divided by w). A point behind the
 * eye (w < 0) has its code xor'd with 0x2F.
 *
 * @param point  the world-space point (On Tour point)
 * @return the outcode bits (0 = inside)
 */
int cPS2GraphicsMan::GetOutCode(const t4Vector& point)
{
    if (mMatricesValid == 0) {
        this->computeMatrices();
    }
    t4Vector screenPos = (mScreenWorld) * point;
    int code = 0;
    float w = 1.0f / screenPos.w;
    screenPos.x *= w;
    screenPos.y *= w;
    screenPos.w = w;
    if (screenPos.x < mClipMin.x) {
        code |= 2;
    }
    if (mClipMax.x < screenPos.x) {
        code |= 1;
    }
    if (screenPos.y < mClipMin.y) {
        code |= 8;
    }
    if (mClipMax.y < screenPos.y) {
        code |= 4;
    }
    float z = screenPos.z;
    if (w < 0.0f) {
        code ^= 0x2F;
    } else {
        if (mClipMin.z < z) {
            code |= 0x20;
        }
        if (z < mClipMax.z) {
            code |= 0x10;
        }
    }
    return code;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", cPS2GraphicsMan_GetScreenCoord);
#ifdef SKIP_ASM
struct sPtVecDD20 {
    float x, y, z, w;
    float& X() { return x; }
    float& Y() { return y; }
    float& Z() { return z; }
} __attribute__((aligned(16)));


// cPS2GraphicsMan::projectToScreen is defined later in this unit with its own vector type; bind a view.
extern "C" sPtVecDD20 cPS2GraphicsMan_projectToScreen_DD20(void* self, const sPtVecDD20* p) __asm__("projectToScreen__15cPS2GraphicsManP8t4Vector");

static inline int clampDD20(int n)
{
    int hi = 0xFFFFFF;
    int r;
    if (n >= 0) {
        r = n;
        if (r > hi) {
            r = hi;
        }
    } else {
        r = 0;
    }
    return r;
}

/**
 * Projects a world point to screen coordinates.
 *
 * Refreshes the clip matrices when stale, projects @p point (cPS2GraphicsMan_projectToScreen_DD20), subtracts the GS offset (2048 minus
 * half the screen size) from x and y and truncates them to whole pixels, and clamps z to the depth range.
 *
 * @param point  the world-space point
 * @return the screen position (x, y in pixels, z the depth)
 */
extern "C" sPtVecDD20 cPS2GraphicsMan_GetScreenCoord(cPS2GraphicsMan* self, const sPtVecDD20* point)
{
    if (self->mMatricesValid == 0) {
        self->computeMatrices();
    }
    sPtVecDD20 screen = cPS2GraphicsMan_projectToScreen_DD20(self, point);
    screen.X() = (float)(int)(screen.X() - (2048.0f - (float)(((unsigned int)self->mFBWidth) >> 1)));
    screen.Y() = (float)(int)(screen.Y() - (2048.0f - (float)(((unsigned int)self->mFBHeight) >> 1)));
    screen.Z() = (float)clampDD20((int)screen.Z());
    return screen;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", ClipBoundBox__15cPS2GraphicsManRC6t4vectT1RC8t4Matrix);
#ifdef SKIP_ASM
// VU0 microprogram entry (micro-memory address 0x570; resolved via undefined_syms_auto.txt)
extern char D_570[];

/**
 * Classifies a bounding box against the view with the VU0 microprogram at D_570 (On Tour ClipBoundBox(iMinp, iMaxp,
 * iMat), returning GMClipCodes).
 *
 * @param minp  the box's minimum corner
 * @param maxp  the box's maximum corner
 * @param mat  the box's transform
 * @return GM_CLIPCODE_OUTSIDE when the microprogram's second result is set, else GM_CLIPCODE_CROSSING when its first
 *         is set, else GM_CLIPCODE_INSIDE
 */
// PORT: PS2-only VU0 microprogram call (lqc2/ctc2/vcallmsr/cfc2); other builds call Vu0ClipBox
// (include/vu0prog.h).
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
INCLUDE_ASM("render/ps2graphicsman", projectToScreen__15cPS2GraphicsManP8t4Vector);
#ifdef SKIP_ASM
/**
 * Projects @p point to the screen: transforms it by mNetMatrix with VU0, divides by w, then multiplies by mScreenScale
 * and adds mScreenOffset.
 *
 * cPS2GraphicsMan_GetScreenCoord calls it.
 *
 * @param point  the point to project
 * @return the projected point
 */
// PORT: PS2-only VU0 macro-mode asm; the PC port needs a C version.
t4Vector cPS2GraphicsMan::projectToScreen(t4Vector* point)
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
        : "r"(point), "r"((char*)&mNetMatrix),
          "m"(mScreenScale),
          "m"(mScreenOffset));
#else
    t4Vector clip = mNetMatrix * *point;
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
INCLUDE_ASM("render/ps2graphicsman", transformByNetMatrix__15cPS2GraphicsManP8t4Vector);
#ifdef SKIP_ASM
/**
 * Transforms @p point by mNetMatrix with VU0 and returns the result, without the divide by w.
 *
 * Nothing in the retail code references it.
 *
 * @param point  the point to transform
 * @return the transformed (homogeneous) point
 */
// PORT: PS2-only VU0 inline asm; the PC port needs a C fallback (4x4 matrix * vector).
t4Vector cPS2GraphicsMan::transformByNetMatrix(t4Vector* point)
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
        : "m"(*point), "r"(mat)
        : "memory");
    return result;
#else
    t4Matrix* mat = &mNetMatrix;
    t4Vector result;
    result.x = mat->row[0].x * point->x + mat->row[1].x * point->y
        + mat->row[2].x * point->z + mat->row[3].x * point->w;
    result.y = mat->row[0].y * point->x + mat->row[1].y * point->y
        + mat->row[2].y * point->z + mat->row[3].y * point->w;
    result.z = mat->row[0].z * point->x + mat->row[1].z * point->y
        + mat->row[2].z * point->z + mat->row[3].z * point->w;
    result.w = mat->row[0].w * point->x + mat->row[1].w * point->y
        + mat->row[2].w * point->z + mat->row[3].w * point->w;
    return result;
#endif /* EE_INLINE_ASM */
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", CheckProjectiveTexturesHits__15cPS2GraphicsManRC8t4VectorT1);
#ifdef SKIP_ASM
/**
 * Returns a bit mask of the projective textures whose clip volume a box is not outside of (GM_CLIPCODE_OUTSIDE).
 *
 * For each of the mNumShdw entries of mProjTextures it calls ClipBoundBox (virtual slot 93) with @p boxMin, @p
 * boxMax and the entry's mShdwClipMat and sets bit i when the result is not
 * GM_CLIPCODE_OUTSIDE. cPS2BezierMan::testProjectiveTextureHits in render/ps2bezierman calls it.
 *
 * @param boxMin  the box's minimum corner
 * @param boxMax  the box's maximum corner
 * @return the mask, bit i for projective texture i
 */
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
// PORT: 128-bit GPR quadword (TImode); the PC port needs a 16-byte struct.
typedef int cPartQuad128 __attribute__((mode(TI)));

/**
 * Appends a 4 x 4 matrix as a VIF upload: a DMA cnt tag (5 quadwords), a VIF UNPACK V4-32 of 4 quadwords to VU address
 * 5 (TOPS-relative) and the matrix @p mat.
 *
 * Advances *@p pp by 6 quadwords. vif_appendObjectConstants calls it for its optional second matrix.
 *
 * @param mat  the matrix to send (16-byte aligned)
 * @param pp  the packet cursor
 */
// PORT: 64-bit `ulong` packet words.
extern "C" void vif_appendMatrixUpload(void* mat, char** pp)
{
    char* packet = *pp;
    *(cPartQuad128*)packet = 0x10000005;
    *(ulong*)(packet + 0x18) = (ulong)0x6C048005 << 32;
    *(ulong*)(packet + 0x10) = 0;
    Mat4CopySwappedVolatile(packet + 0x20, mat);
    *pp = packet + 0x60;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", vif_appendHeaderAndDataUpload);
#ifdef SKIP_ASM
struct sPartPktQuad {
    int w[4];
} __attribute__((aligned(16)));

/**
 * Appends two VIF uploads: 3 header quadwords from @p hdr to VU address 9 and 10 quadwords from @p src to VU address 15
 * (both UNPACK V4-32, TOPS-relative), under one DMA cnt tag of 15 quadwords.
 *
 * Advances *@p pp by 16 quadwords. The second parameter is not used (vif_appendObjectConstants passes the translation row of its
 * matrix there). vif_appendObjectConstants calls it when bit 0 of its flags is set.
 *
 * @param src  the 10 quadwords to send
 * @param hdr  the 3 header quadwords to send
 * @param pp  the packet cursor
 */
// PORT: 64-bit `ulong` packet words.
extern "C" void vif_appendHeaderAndDataUpload(sPartPktQuad* src, void* self, sPartPktQuad* hdr, char** pp)
{
    char* packet = *pp;
    int i;
    *(ulong*)(packet + 0x0) = 0x1000000F;
    *(ulong*)(packet + 0x8) = 0;
    *(ulong*)(packet + 0x10) = 0;
    *(ulong*)(packet + 0x18) = (ulong)0x6C038009 << 32;
    ((sPartPktQuad*)(packet + 0x20))[0] = hdr[0];
    ((sPartPktQuad*)(packet + 0x20))[1] = hdr[1];
    ((sPartPktQuad*)(packet + 0x20))[2] = hdr[2];
    *(ulong*)(packet + 0x50) = 0;
    *(ulong*)(packet + 0x58) = (ulong)0x6C0A800F << 32;
    packet += 0x60;
    for (i = 0; i < 10; i++) {
        ((sPartPktQuad*)packet)[i] = src[i];
    }
    packet += 0xA0;
    *pp = packet;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", vif_appendObjectConstants);
#ifdef SKIP_ASM
/**
 * Appends the per-object VU constants for a draw: a matrix and a flags word, plus optional extra uploads.
 *
 * Writes a DMA cnt tag (6 quadwords), VIF STMASK 0 / STCYCL 1,1 and UNPACK V4-32 of 5 quadwords to VU address 0
 * (TOPS-relative), the matrix @p mat (copied with VU0) and a quadword whose w is @p flags. When @p extraMat is not 0 it
 * appends that matrix with vif_appendMatrixUpload; when bit 0 of @p flags is set it appends @p hdr and @p src with
 * vif_appendHeaderAndDataUpload. @p scale is not used. cPS2GraphicsMan_RenderModel and cPS2GridMesh::Render (cPS2GridMesh's render,
 * which passes its texture matrix as @p extraMat) call it.
 *
 * @param mat  the object matrix
 * @param hdr  3 quadwords for vif_appendHeaderAndDataUpload
 * @param scale  not used (cPS2GridMesh::Render passes its mesh scale vector here)
 * @param extraMat  an optional second matrix, or 0
 * @param src  10 quadwords for vif_appendHeaderAndDataUpload
 * @param flags  the flags word sent to the VU; bit 0 adds the vif_appendHeaderAndDataUpload upload
 * @param pp  the packet cursor
 */
// PORT: 64-bit `ulong` packet words.
extern "C" void vif_appendObjectConstants(void* self, sPartPktQuad* mat, sPartPktQuad* hdr, int scale, void* extraMat,
                              sPartPktQuad* src, int flags, char** pp)
{
    char* packet = *pp;
    *(cPartQuad128*)packet = 0x10000006;
    *(ulong*)(packet + 0x10) = 0x20000000;
    *(ulong*)(packet + 0x18) = 0x6C05800001000101;
    Mat4CopySwappedVolatile(packet + 0x20, mat);
    *(ulong*)(packet + 0x60) = 0;
    *(ulong*)(packet + 0x68) = (ulong)flags << 32;
    packet += 0x70;
    if (extraMat != 0) {
        vif_appendMatrixUpload(extraMat, &packet);
    }
    if (flags & 1) {
        sPartPktQuad translation = mat[3];
        vif_appendHeaderAndDataUpload(src, &translation, hdr, &packet);
    }
    *pp = packet;
}
#endif

INCLUDE_ASM("render/ps2graphicsman", cPS2GraphicsMan_RenderModel);

//100%
INCLUDE_ASM("render/ps2graphicsman", GetMeshQuad__15cPS2GraphicsManPC15tInstanceRecordiP8t3VectorP8t2VectorP5tARGB);
#ifdef SKIP_ASM
struct sCol0380 {
    unsigned short r : 5;
    unsigned short g : 5;
    unsigned short b : 5;
    unsigned short a : 1;
};

struct sEnt0380 {
    int f0;
    char* node;
    int f8;
    int fC;
};

struct sMdl0380 {
    char pad_0x0[0x8];
    sEnt0380* ents;         // 0x8
    char pad_0xC[0xC];
    t3Vector scale;         // 0x18
    int dataOff;            // 0x24
};

/**
 * Reads the four corners of a quad mesh of an instance (On Tour GetMeshQuad(pInstance, mesh, vert, uv, rgb)).
 *
 * Finds the mesh's vertex data through the instance's model (+0x80); positions are the 16-bit values times scale /
 * 32767, texture coordinates the 16-bit values / 4096, colours r, g, b / 31 with alpha copied raw.
 *
 * @param obj  the tInstanceRecord
 * @param idx  the mesh index
 * @param pos  receives 4 x (x, y, z)
 * @param uv  receives 4 x (u, v)
 * @param col  receives 4 x (a, r, g, b)
 */
void cPS2GraphicsMan::GetMeshQuad(const tInstanceRecord* obj, int idx, t3Vector* pos, t2Vector* uv, tARGB* col)
{
    sMdl0380* mdl = (sMdl0380*)obj->m_Model;
    char* base = *(char**)(*(char**)(*(char**)(mdl->ents[idx].node + 0x20)) + 0x4);
    char* data = *(char**)(base + mdl->dataOff + 0x4);
    short* texCoords = (short*)(data + 0x80);
    short* positions = (short*)(data + 0xA0);
    sCol0380* colours = (sCol0380*)(*(char**)(base + *(int*)(((char*)obj) + 0x98) + 0x14) + 0x10);
    t3Vector k;
    t3Vector modelScale = mdl->scale;
    k.x = modelScale.x * (1.0f / 32767.0f);
    k.y = modelScale.y * (1.0f / 32767.0f);
    k.z = modelScale.z * (1.0f / 32767.0f);
    int i;
    for (i = 0; i < 4; i++) {
        pos[i].x = (float)positions[0] * k.x;
        pos[i].y = (float)positions[1] * k.y;
        pos[i].z = (float)positions[2] * k.z;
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
struct sPtEnt_0518 {
    sDrawState rs;                  // 0x00
    unsigned int buf;               // 0x14
    unsigned int next;              // 0x18
    short key;                      // 0x1C
    short flag;                     // 0x1E
    char pad_0x20[0x60];
};

extern char D_0[];

static inline void CopyQuads_0518(ulong** pp, const void* srcp, int n)
{
    const t4Vector* src = (const t4Vector*)srcp;
    t4Vector* d = (t4Vector*)*pp;
    t4Vector* end = d + n;
    while (d != end) {
        *d++ = *src++;
    }
    *pp = (ulong*)d;
}

/**
 * Draws a static particle system.
 *
 * Does nothing while cRenderToggles::m_DisableStaticEmitters is set. Pushes the render state with the particle mode,
 * copies 21 qwords of @p obj (the tParticleEmitter) into a packet followed by a VIF call of the microprogram, queues
 * it on the render ring and pops the state.
 *
 * @param emitter  the particle emitter
 */
void cPS2GraphicsMan::RenderParticleEmitter(const tParticleEmitter& emitter)
{
    if (cRenderToggles::m_DisableStaticEmitters != 0)
        return;
    m_pCurrentDrawState[1] = *m_pCurrentDrawState;
    m_pCurrentDrawState++;
    m_pCurrentDrawState->m_bitGroups[0] = ((int)m_pCurrentDrawState->m_bitGroups[0] & ~0x3C0) | 0x100;
    m_pCurrentDrawState->m_bitGroups[3] &= 0xC0000000;
    m_pCurrentDrawState->m_bitGroups[1] = ((int)m_pCurrentDrawState->m_bitGroups[1] & ~3) | 2;
    m_pCurrentDrawState->m_bitGroups[2] &= 0xE00003FF;
    m_pCurrentDrawState->m_bitGroups[2] = ((int)m_pCurrentDrawState->m_bitGroups[2] & ~0x3E0) | 0xE0;
    unsigned int buf = mVifCursor;
    ulong* packet = claimBuffer__14cPS2ScratchPadUiii(SPRMan_view, buf, -1, 0);
    packet[0] = 0x10000017;
    packet[1] = 0;
    packet[2] = 0;
    packet[3] = (ulong)55339 << 47;
    packet += 4;
    CopyQuads_0518(&packet, &emitter, 21);
    packet[0] = (ulong)(((unsigned int)D_0 >> 3) | 0x14000000) << 32;
    packet[1] = (ulong)34816 << 45;
    packet += 2;
    mVifCursor = flushBufferTo__14cPS2ScratchPadPci(SPRMan_view, packet, 4);
    if (mMatricesValid == 0) {
        computeMatrices();
    }
    cPS2DeferManager* ring = mpDeferMan;
    unsigned int next = mVifCursor;
    sDrawState* rs = m_pCurrentDrawState;
    if (ring->mNumSubmitDMA < 2600) {
        rs->m_bitGroups[2] = ((int)rs->m_bitGroups[2] & ~0x1F) | (ring->mActivePortIndex & 0x1F);
        int key = ring->mActiveViewIndex;
        sPtEnt_0518* ringEntry = (sPtEnt_0518*)((ring->mNumSubmitDMA++ << 7) + ((unsigned int)((sPtEnt_0518*)&ring->mSubmits[0]) | 0x30000000));
        ringEntry->rs = *rs;
        ringEntry->buf = buf;
        ringEntry->next = next;
        ringEntry->key = key;
        ringEntry->flag = 0;
    }
    mVifCursor += 0x10;
    m_pCurrentDrawState--;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", RenderDynamicParticleEmitter__15cPS2GraphicsManPC15cDynamicEmitter);
#ifdef SKIP_ASM
struct sPtEnt_07A0 {
    sDrawState rs;                  // 0x00
    unsigned int buf;               // 0x14
    unsigned int next;              // 0x18
    short key;                      // 0x1C
    short flag;                     // 0x1E
    char pad_0x20[0x60];
};


struct sQuad_07A0 {
    unsigned int w[4];
} __attribute__((aligned(16)));



struct sHdr_07A0 {
    int seg;
    int step;
    float fstep;
    float v;
} __attribute__((aligned(16)));

extern char D_510[];

static inline int Wrap_07A0(int i, int start, int m)
{
    return (i + start) % m;
}

static inline void CopyQuads_07A0(ulong** pp, const void* srcp, int n)
{
    const sQuad_07A0* src = (const sQuad_07A0*)srcp;
    sQuad_07A0* d = (sQuad_07A0*)*pp;
    sQuad_07A0* end = d + n;
    while (d != end) {
        *d++ = *src++;
    }
    *pp = (ulong*)d;
}

/**
 * Uploads a dynamic emitter's sub-emitter trail to VU1 in blocks of 64 and queues each block for drawing.
 *
 * Returns at once when cRenderToggles::m_DisableDynamicEmitters (menu "Disable Dynamic Emitters") is set. Sets bits
 * 6-9 of the draw state's first word to 4 and keeps only the top two bits of its fourth, rebuilding the matrices first
 * (cPS2GraphicsMan::computeMatrices) when mMatricesValid is 0. For each block of up to 64 of the m_numSubEmitters
 * entries (n / 64 + 1 blocks) it claims a scratchpad ring buffer (cPS2ScratchPad::claimBuffer at mVifCursor) and writes
 * a DMA/VIF header, the 21 quadwords of m_emitter, a block header {count, NumParticles / m_numSubEmitters, its float,
 * that float * first index * TimeStep}, the block's m_positions entries (oldest first from m_subEmitterId + 1,
 * wrapping) plus the next entry, padding to 64, the same for m_velocities, and a VIF MSCAL of the microprogram at
 * D_510.
 *
 * It flushes the buffer (cPS2ScratchPad::flushBufferTo) and stores the result in mVifCursor; while mpDeferMan holds fewer than 2600
 * entries, a 0x80-byte entry is appended to it with the current draw state (*m_pCurrentDrawState, low 5 bits of its
 * third word from the manager's mActivePortIndex), the packet's start and end and the view index mActiveViewIndex;
 * and it advances mVifCursor by 0x10. Finally it clears the draw-state bits it set. When m_numSubEmitters is a
 * multiple of 64 the last block is empty but still sent. Slot 83 of cPS2GraphicsMan_vtbl.
 *
 * @param obj  the emitter (cBaseClass_DynamicEmitter layout)
 */
// PORT: uncached (0x30000000) pointers and VU microprogram addresses held in int; 64-bit GS words are `ulong`.
void cPS2GraphicsMan::RenderDynamicParticleEmitter(const cDynamicEmitter* obj)
{
    if (cRenderToggles::m_DisableDynamicEmitters != 0)
        return;
    m_pCurrentDrawState->m_bitGroups[0] = (((int)(m_pCurrentDrawState)->m_bitGroups[0]) & ~0x3C0) | 0x100;
    (*(int*)&m_pCurrentDrawState->m_bitGroups[3]) &= 0xC0000000;
    if (mMatricesValid == 0) {
        this->computeMatrices();
    }
    int n = obj->m_numSubEmitters;
    sHdr_07A0 hdr;
    int done = 0;
    hdr.step = obj->m_emitter.NumParticles / n;
    hdr.fstep = (float)hdr.step;
    int nb = n / 64 + 1;
    for (int i = 0; i < nb; i++) {
        unsigned int buf = mVifCursor;
        ulong* writePtr = claimBuffer__14cPS2ScratchPadUiii(SPRMan_view, buf, -1, 0);
        writePtr[0] = 0x1000009A;
        writePtr[1] = 0;
        writePtr[2] = 0;
        writePtr[3] = (ulong)55601 << 47;
        hdr.v = hdr.fstep * (float)(i * 64) * obj->m_emitter.TimeStep;
        int seg = obj->m_numSubEmitters - done;
        if (seg >= 65)
            seg = 0x40;
        hdr.seg = seg;
        writePtr += 4;
        CopyQuads_07A0(&writePtr, ((sQuad_07A0*)&obj->m_emitter), 21);
        CopyQuads_07A0(&writePtr, &hdr, 1);
        int wrap = obj->m_subEmitterId + 1;
        int ringSize = obj->m_numSubEmitters;
        int firstIndex = (done + wrap) % ringSize;
        done += hdr.seg;
        int over = firstIndex + hdr.seg - ringSize;
        if (over < 0)
            over = 0;
        int first = firstIndex + hdr.seg - firstIndex;
        if (ringSize - firstIndex < first)
            first = ringSize - firstIndex;
        int skipQuads = 0x40 - first - over;
        sQuad_07A0* lastA;
        sQuad_07A0* lastB;
        if (done < ringSize) {
            int lastIndex = Wrap_07A0(done, wrap, ringSize);
            lastB = ((sQuad_07A0*)obj->m_velocities) + lastIndex;
            lastA = ((sQuad_07A0*)obj->m_positions) + lastIndex;
        } else {
            int lastIndex = Wrap_07A0(done - 1, wrap, ringSize);
            lastB = ((sQuad_07A0*)obj->m_velocities) + lastIndex;
            lastA = ((sQuad_07A0*)obj->m_positions) + lastIndex;
        }
        CopyQuads_07A0(&writePtr, ((sQuad_07A0*)obj->m_positions) + firstIndex, first);
        if (over > 0)
            CopyQuads_07A0(&writePtr, ((sQuad_07A0*)obj->m_positions), over);
        CopyQuads_07A0(&writePtr, lastA, 1);
        writePtr = (ulong*)((sQuad_07A0*)writePtr + skipQuads);
        CopyQuads_07A0(&writePtr, ((sQuad_07A0*)obj->m_velocities) + firstIndex, first);
        if (over > 0)
            CopyQuads_07A0(&writePtr, ((sQuad_07A0*)obj->m_velocities), over);
        CopyQuads_07A0(&writePtr, lastB, 1);
        writePtr = (ulong*)((sQuad_07A0*)writePtr + skipQuads);
        writePtr[0] = (ulong)(((unsigned int)D_510 >> 3) | 0x14000000) << 32;
        writePtr[1] = (ulong)34816 << 45;
        writePtr += 2;
        unsigned int next = flushBufferTo__14cPS2ScratchPadPci(SPRMan_view, writePtr, 4);
        mVifCursor = next;
        cPS2DeferManager* ring = mpDeferMan;
        sDrawState* rs = m_pCurrentDrawState;
        if (ring->mNumSubmitDMA < 2600) {
            rs->m_bitGroups[2] = (((int)rs->m_bitGroups[2]) & ~0x1F) | (ring->mActivePortIndex & 0x1F);
            int key = ring->mActiveViewIndex;
            sPtEnt_07A0* deferEntry = (sPtEnt_07A0*)((ring->mNumSubmitDMA++ << 7)
                    + ((unsigned int)((sPtEnt_07A0*)&ring->mSubmits[0]) | 0x30000000));
            deferEntry->rs = *rs;
            deferEntry->buf = buf;
            deferEntry->next = next;
            deferEntry->key = key;
            deferEntry->flag = 0;
        }
        mVifCursor += 0x10;
    }
    (*(int*)&m_pCurrentDrawState->m_bitGroups[0]) &= ~0x3C0;
    (*(int*)&m_pCurrentDrawState->m_bitGroups[3]) &= 0xC0000000;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", RenderDynamicParticleEmitter1__15cPS2GraphicsManPC21cDynamicColourEmitter);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
#include "bx/math3d.h"

struct sPtSegHdr {
    int seg;
    int step;
    float fstep;
    float v;
} __attribute__((aligned(16)));

// Copies n packet quadwords to *pp and advances it.
static inline void CopyQuads(ulong** pp, const void* srcp, int n)
{
    const sGifQuad* src = (const sGifQuad*)srcp;
    sGifQuad* d = (sGifQuad*)*pp;
    sGifQuad* end = d + n;
    while (d != end) {
        *d++ = *src++;
    }
    *pp = (ulong*)d;
}
static inline int wrapIndex(int i, int start, int m)
{
    return (i + start) % m;
}

extern char D_A00[];
extern char D_F10[];

/**
 * Uploads a coloured dynamic emitter's sub-emitter trail to VU1 in blocks of 43 and queues each block for drawing.
 *
 * Returns at once when cRenderToggles::m_DisableDynamicEmitters (menu "Disable Dynamic Emitters") is set. Sets bits
 * 6-9 of the draw state's first word to 4 and keeps only the top two bits of its fourth, rebuilding the matrices first
 * (cPS2GraphicsMan::computeMatrices) when mMatricesValid is 0. Works like cPS2GraphicsMan::RenderDynamicParticleEmitter
 * with blocks of 43 entries (n / 43 + 1 blocks) and, after the positions and velocities, a VIF code and the block's
 * 4-byte m_colours entries (wrapping, plus the next one) as 11 quadwords. The microprogram is D_F10 when m_IsAvalanche
 * is set, else D_A00.
 *
 * Each block is flushed (cPS2ScratchPad::flushBufferTo) into mVifCursor and, while mpDeferMan holds fewer than 2600 entries, a
 * 0x80-byte entry is appended to it with the current draw state (*m_pCurrentDrawState, low 5 bits of its third word
 * from the manager's mActivePortIndex), the packet's start and end and the view index mActiveViewIndex. Slot 84 of
 * cPS2GraphicsMan_vtbl.
 *
 * @param obj  the emitter (cDynamicColourEmitter layout)
 */
// PORT: uncached (0x30000000) pointers and VU microprogram addresses held in int; 64-bit GS words are `ulong`.
void cPS2GraphicsMan::RenderDynamicParticleEmitter1(const cDynamicColourEmitter* obj)
{
    if (cRenderToggles::m_DisableDynamicEmitters != 0)
        return;
    m_pCurrentDrawState->m_bitGroups[0] = ((int)m_pCurrentDrawState->m_bitGroups[0] & ~0x3C0) | 0x100;
    m_pCurrentDrawState->m_bitGroups[3] &= 0xC0000000;
    if (mMatricesValid == 0) {
        computeMatrices();
    }
    int n = obj->m_numSubEmitters;
    sPtSegHdr hdr;
    int done = 0;
    hdr.step = obj->m_emitter.NumParticles / n;
    hdr.fstep = (float)hdr.step;
    int nb = n / 43 + 1;
    unsigned int prog = (unsigned int)(obj->m_IsAvalanche != 0 ? D_F10 : D_A00) >> 3;
    for (int i = 0; i < nb; i++) {
        unsigned int buf = mVifCursor;
        ulong* writePtr = claimBuffer__14cPS2ScratchPadUiii(SPRMan_view, buf, -1, 0);
        writePtr[0] = 0x1000007C;
        writePtr[1] = 0;
        writePtr[2] = 0;
        writePtr[3] = (ulong)55517 << 47;
        hdr.v = hdr.fstep * (float)(i * 43) * obj->m_emitter.TimeStep;
        int seg = obj->m_numSubEmitters - done;
        if (seg >= 44)
            seg = 43;
        hdr.seg = seg;
        writePtr += 4;
        CopyQuads(&writePtr, &obj->m_emitter, 21);
        CopyQuads(&writePtr, &hdr, 1);
        int wrap = obj->m_subEmitterId + 1;
        int ringSize = obj->m_numSubEmitters;
        int firstIndex = (done + wrap) % ringSize;
        done += hdr.seg;
        int over = firstIndex + hdr.seg - ringSize;
        if (over < 0)
            over = 0;
        int first = firstIndex + hdr.seg - firstIndex;
        if (ringSize - firstIndex < first)
            first = ringSize - firstIndex;
        int skipQuads = 43 - first - over;
        t4Vector* lastA;
        t4Vector* lastB;
        tPackedRGBA* lastC;
        if (done < ringSize) {
            int lastIndex = wrapIndex(done, wrap, ringSize);
            lastA = obj->m_positions + lastIndex;
            lastB = obj->m_velocities + lastIndex;
            lastC = obj->m_colours + lastIndex;
        } else {
            int lastIndex = wrapIndex(done - 1, wrap, ringSize);
            lastA = obj->m_positions + lastIndex;
            lastB = obj->m_velocities + lastIndex;
            lastC = obj->m_colours + lastIndex;
        }
        CopyQuads(&writePtr, obj->m_positions + firstIndex, first);
        if (over > 0)
            CopyQuads(&writePtr, obj->m_positions, over);
        CopyQuads(&writePtr, lastA, 1);
        writePtr = (ulong*)((sGifQuad*)writePtr + skipQuads);
        CopyQuads(&writePtr, obj->m_velocities + firstIndex, first);
        if (over > 0)
            CopyQuads(&writePtr, obj->m_velocities, over);
        CopyQuads(&writePtr, lastB, 1);
        writePtr = (ulong*)((sGifQuad*)writePtr + skipQuads);
        writePtr[0] = 0;
        writePtr[1] = (ulong)0x6E2CC06E << 32;
        writePtr += 2;
        tPackedRGBA cols[44];
        MEM_copy(cols, obj->m_colours + firstIndex, first * 4);
        if (over > 0)
            MEM_copy(cols + first, obj->m_colours, over * 4);
        cols[first + over] = *lastC;
        CopyQuads(&writePtr, cols, 11);
        writePtr[0] = (ulong)(prog | 0x14000000) << 32;
        writePtr[1] = (ulong)34816 << 45;
        writePtr += 2;
        unsigned int next = flushBufferTo__14cPS2ScratchPadPci(SPRMan_view, writePtr, 4);
        mVifCursor = next;
        cPS2DeferManager* ring = mpDeferMan;
        sDrawState* rs = m_pCurrentDrawState;
        if (ring->mNumSubmitDMA < 2600) {
            rs->m_bitGroups[2] = ((int)rs->m_bitGroups[2] & ~0x1F) | (ring->mActivePortIndex & 0x1F);
            int key = ring->mActiveViewIndex;
            tDeferSubmit* deferEntry = (tDeferSubmit*)((ring->mNumSubmitDMA++ << 7) + ((unsigned int)ring->mSubmits
                    | 0x30000000));
            deferEntry->mDrawState = *rs;
            deferEntry->mPacket = buf;
            deferEntry->mTail = next;
            deferEntry->mViewIndex = key;
            deferEntry->mContinuation = 0;
        }
        mVifCursor += 0x10;
    }
    m_pCurrentDrawState->m_bitGroups[0] = (int)m_pCurrentDrawState->m_bitGroups[0] & ~0x3C0;
    m_pCurrentDrawState->m_bitGroups[3] &= 0xC0000000;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", RenderSnowBoxFlakes__15cPS2GraphicsManRC12tSnowBoxData);
#ifdef SKIP_ASM
struct sPtEnt_1310 {
    sDrawState rs;                  // 0x00
    unsigned int buf;               // 0x14
    unsigned int next;              // 0x18
    short key;                      // 0x1C
    short flag;                     // 0x1E
    char pad_0x20[0x60];
};


struct sQuad_1310 {
    unsigned int w[4];
} __attribute__((aligned(16)));

struct sMat_1310 {
    float m[4][4];
    sMat_1310() {}
    sMat_1310(const sMat_1310& s)
    {
        Mat4CopyVolatile(this, &s);
    }
} __attribute__((aligned(16)));





// PORT: PS2-only VU0 inline asm (4x4 matrix product).
static inline sMat_1310 MulMat_1310(const sMat_1310& a, const sMat_1310& b)
{
#if EE_INLINE_ASM
    sMat_1310 d;
    __asm__ __volatile__(
        "lqc2      $vf4, 0x0(%1)\n"
        "lqc2      $vf5, 0x10(%1)\n"
        "lqc2      $vf6, 0x20(%1)\n"
        "lqc2      $vf7, 0x30(%1)\n"
        "lqc2      $vf8, 0x0(%2)\n"
        "lqc2      $vf9, 0x10(%2)\n"
        "lqc2      $vf10, 0x20(%2)\n"
        "lqc2      $vf11, 0x30(%2)\n"
        "vmulax.xyzw ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw $vf12, $vf7, $vf8w\n"
        "vmulax.xyzw ACC, $vf4, $vf9x\n"
        "vmadday.xyzw ACC, $vf5, $vf9y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf9z\n"
        "vmaddw.xyzw $vf13, $vf7, $vf9w\n"
        "vmulax.xyzw ACC, $vf4, $vf10x\n"
        "vmadday.xyzw ACC, $vf5, $vf10y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf10z\n"
        "vmaddw.xyzw $vf14, $vf7, $vf10w\n"
        "vmulax.xyzw ACC, $vf4, $vf11x\n"
        "vmadday.xyzw ACC, $vf5, $vf11y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf11z\n"
        "vmaddw.xyzw $vf15, $vf7, $vf11w\n"
        "sqc2      $vf12, 0x0(%0)\n"
        "sqc2      $vf13, 0x10(%0)\n"
        "sqc2      $vf14, 0x20(%0)\n"
        "sqc2      $vf15, 0x30(%0)\n"
        :
        : "r"(&d), "r"(&a), "r"(&b)
        : "memory");
    return d;
#else
    sMat_1310 d;
    sMat_1310 result;
    for (int i = 0; i < 4; i++) {
        result.m[i][0] = a.m[0][0] * b.m[i][0] + a.m[1][0] * b.m[i][1] + a.m[2][0] * b.m[i][2] + a.m[3][0] * b.m[i][3];
        result.m[i][1] = a.m[0][1] * b.m[i][0] + a.m[1][1] * b.m[i][1] + a.m[2][1] * b.m[i][2] + a.m[3][1] * b.m[i][3];
        result.m[i][2] = a.m[0][2] * b.m[i][0] + a.m[1][2] * b.m[i][1] + a.m[2][2] * b.m[i][2] + a.m[3][2] * b.m[i][3];
        result.m[i][3] = a.m[0][3] * b.m[i][0] + a.m[1][3] * b.m[i][1] + a.m[2][3] * b.m[i][2] + a.m[3][3] * b.m[i][3];
    }
    d = result;
    return d;
#endif /* EE_INLINE_ASM */
}

static inline void CopyQuads_1310(ulong** pp, const void* srcp, int n)
{
    const sQuad_1310* src = (const sQuad_1310*)srcp;
    sQuad_1310* d = (sQuad_1310*)*pp;
    sQuad_1310* end = d + n;
    while (d != end) {
        *d++ = *src++;
    }
    *pp = (ulong*)d;
}

/**
 * Draws the falling snow flakes of a snow box.
 *
 * Sets the snow render mode, multiplies the box matrix with the view (+0x5860) and writes the flake packet.
 * cSnowBox_render calls it for snow-box type 0; cPS2GraphicsMan::RenderSnowBoxFluffs is the fluff variant.
 *
 * @param obj  the snow box data
 */
// PORT: uncached (0x30000000) pointers and VU microprogram addresses held in int; 64-bit GS words are `ulong`.
void cPS2GraphicsMan::RenderSnowBoxFlakes(const tSnowBoxData& obj)
{
    m_pCurrentDrawState->m_bitGroups[0] = (((int)(m_pCurrentDrawState)->m_bitGroups[0]) & ~0x3C0) | 0x140;
    (*(int*)&m_pCurrentDrawState->m_bitGroups[3]) &= 0xC0000000;
    m_pCurrentDrawState->m_bitGroups[1] = (((int)(m_pCurrentDrawState)->m_bitGroups[1]) & ~3) | 2;
    (*(int*)&m_pCurrentDrawState->m_bitGroups[2]) &= 0xE00003FF;
    if (mMatricesValid == 0) {
        this->computeMatrices();
    }
    sMat_1310 xform = MulMat_1310(*(sMat_1310*)&mViewProj, (*(sMat_1310*)&obj.mSnowBoxToWorldMatrix));
    unsigned int buf = mVifCursor;
    ulong* packet = claimBuffer__14cPS2ScratchPadUiii(SPRMan_view, buf, -1, 0);
    packet[0] = 0x1000000D;
    packet[1] = 0;
    packet[2] = 0;
    packet[3] = (ulong)55319 << 47;
    packet += 4;
    t4Vector zeroVec;
    zeroVec.x = 0.0f;
    zeroVec.y = 0.0f;
    zeroVec.z = 0.0f;
    zeroVec.w = 0.0f;
    t4Vector onesXY;
    onesXY.x = 1.0f;
    onesXY.y = 1.0f;
    onesXY.z = 0.0f;
    onesXY.w = 0.0f;
    CopyQuads_1310(&packet, (const sQuad_1310*)&xform, 4);
    CopyQuads_1310(&packet, (const sQuad_1310*)&zeroVec, 1);
    CopyQuads_1310(&packet, (const sQuad_1310*)&onesXY, 1);
    CopyQuads_1310(&packet, ((sQuad_1310*)&obj.mParticleOffset), 5);
    packet[0] = (ulong)(((unsigned int)D_0 >> 3) | 0x14000000) << 32;
    packet[1] = (ulong)34816 << 45;
    packet += 2;
    unsigned int next = flushBufferTo__14cPS2ScratchPadPci(SPRMan_view, packet, 4);
    mVifCursor = next;
    cPS2DeferManager* ring = mpDeferMan;
    sDrawState* rs = m_pCurrentDrawState;
    if (ring->mNumSubmitDMA < 2600) {
        rs->m_bitGroups[2] = (((int)rs->m_bitGroups[2]) & ~0x1F) | (ring->mActivePortIndex & 0x1F);
        int key = ring->mActiveViewIndex;
        sPtEnt_1310* ringEntry = (sPtEnt_1310*)((ring->mNumSubmitDMA++ << 7) + ((unsigned int)((sPtEnt_1310*)&ring->mSubmits[0]) | 0x30000000));
        ringEntry->rs = *rs;
        ringEntry->buf = buf;
        ringEntry->next = next;
        ringEntry->key = key;
        ringEntry->flag = 0;
    }
    mVifCursor += 0x10;
    (*(int*)&m_pCurrentDrawState->m_bitGroups[1]) &= ~3;
    (*(int*)&m_pCurrentDrawState->m_bitGroups[2]) &= 0xE00003FF;
    (*(int*)&m_pCurrentDrawState->m_bitGroups[0]) &= ~0x3C0;
    (*(int*)&m_pCurrentDrawState->m_bitGroups[3]) &= 0xC0000000;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", RenderSnowBoxFluffs__15cPS2GraphicsManRC12tSnowBoxData);
#ifdef SKIP_ASM
struct sPtEnt_16F0 {
    sDrawState rs;                  // 0x00
    unsigned int buf;               // 0x14
    unsigned int next;              // 0x18
    short key;                      // 0x1C
    short flag;                     // 0x1E
    char pad_0x20[0x60];
};


struct sQuad_16F0 {
    unsigned int w[4];
} __attribute__((aligned(16)));

struct sMat_16F0 {
    float m[4][4];
    sMat_16F0() {}
    sMat_16F0(const sMat_16F0& s)
    {
        Mat4CopyVolatile(this, &s);
    }
} __attribute__((aligned(16)));




extern char D_408[];

// PORT: PS2-only VU0 inline asm (4x4 matrix product).
static inline sMat_16F0 MulMat_16F0(const sMat_16F0& a, const sMat_16F0& b)
{
#if EE_INLINE_ASM
    sMat_16F0 d;
    __asm__ __volatile__(
        "lqc2      $vf4, 0x0(%1)\n"
        "lqc2      $vf5, 0x10(%1)\n"
        "lqc2      $vf6, 0x20(%1)\n"
        "lqc2      $vf7, 0x30(%1)\n"
        "lqc2      $vf8, 0x0(%2)\n"
        "lqc2      $vf9, 0x10(%2)\n"
        "lqc2      $vf10, 0x20(%2)\n"
        "lqc2      $vf11, 0x30(%2)\n"
        "vmulax.xyzw ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw $vf12, $vf7, $vf8w\n"
        "vmulax.xyzw ACC, $vf4, $vf9x\n"
        "vmadday.xyzw ACC, $vf5, $vf9y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf9z\n"
        "vmaddw.xyzw $vf13, $vf7, $vf9w\n"
        "vmulax.xyzw ACC, $vf4, $vf10x\n"
        "vmadday.xyzw ACC, $vf5, $vf10y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf10z\n"
        "vmaddw.xyzw $vf14, $vf7, $vf10w\n"
        "vmulax.xyzw ACC, $vf4, $vf11x\n"
        "vmadday.xyzw ACC, $vf5, $vf11y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf11z\n"
        "vmaddw.xyzw $vf15, $vf7, $vf11w\n"
        "sqc2      $vf12, 0x0(%0)\n"
        "sqc2      $vf13, 0x10(%0)\n"
        "sqc2      $vf14, 0x20(%0)\n"
        "sqc2      $vf15, 0x30(%0)\n"
        :
        : "r"(&d), "r"(&a), "r"(&b)
        : "memory");
    return d;
#else
    sMat_16F0 d;
    sMat_16F0 result;
    for (int i = 0; i < 4; i++) {
        result.m[i][0] = a.m[0][0] * b.m[i][0] + a.m[1][0] * b.m[i][1] + a.m[2][0] * b.m[i][2] + a.m[3][0] * b.m[i][3];
        result.m[i][1] = a.m[0][1] * b.m[i][0] + a.m[1][1] * b.m[i][1] + a.m[2][1] * b.m[i][2] + a.m[3][1] * b.m[i][3];
        result.m[i][2] = a.m[0][2] * b.m[i][0] + a.m[1][2] * b.m[i][1] + a.m[2][2] * b.m[i][2] + a.m[3][2] * b.m[i][3];
        result.m[i][3] = a.m[0][3] * b.m[i][0] + a.m[1][3] * b.m[i][1] + a.m[2][3] * b.m[i][2] + a.m[3][3] * b.m[i][3];
    }
    d = result;
    return d;
#endif /* EE_INLINE_ASM */
}

static inline void CopyQuads_16F0(ulong** pp, const void* srcp, int n)
{
    const sQuad_16F0* src = (const sQuad_16F0*)srcp;
    sQuad_16F0* d = (sQuad_16F0*)*pp;
    sQuad_16F0* end = d + n;
    while (d != end) {
        *d++ = *src++;
    }
    *pp = (ulong*)d;
}

/**
 * Draws the snow fluff (larger soft flakes) of a snow box.
 *
 * The same setup as cPS2GraphicsMan::RenderSnowBoxFlakes: snow render mode, box matrix times the view (+0x5860), then
 * the packet. cSnowBox_render calls it for snow-box type 1.
 *
 * @param obj  the snow box data
 */
// PORT: uncached (0x30000000) pointers and VU microprogram addresses held in int; 64-bit GS words are `ulong`.
void cPS2GraphicsMan::RenderSnowBoxFluffs(const tSnowBoxData& obj)
{
    m_pCurrentDrawState->m_bitGroups[0] = (((int)(m_pCurrentDrawState)->m_bitGroups[0]) & ~0x3C0) | 0x140;
    (*(int*)&m_pCurrentDrawState->m_bitGroups[3]) &= 0xC0000000;
    m_pCurrentDrawState->m_bitGroups[1] = (((int)(m_pCurrentDrawState)->m_bitGroups[1]) & ~3) | 2;
    (*(int*)&m_pCurrentDrawState->m_bitGroups[2]) &= 0xE00003FF;
    if (mMatricesValid == 0) {
        this->computeMatrices();
    }
    sMat_16F0 xform = MulMat_16F0(*(sMat_16F0*)&mViewProj, (*(sMat_16F0*)&obj.mSnowBoxToWorldMatrix));
    unsigned int buf = mVifCursor;
    ulong* packet = claimBuffer__14cPS2ScratchPadUiii(SPRMan_view, buf, -1, 0);
    packet[0] = 0x1000000D;
    packet[1] = 0;
    packet[2] = 0;
    packet[3] = (ulong)55319 << 47;
    packet += 4;
    t4Vector zeroVec;
    zeroVec.x = 0.0f;
    zeroVec.y = 0.0f;
    zeroVec.z = 0.0f;
    zeroVec.w = 0.0f;
    t4Vector onesXY;
    onesXY.x = 1.0f;
    onesXY.y = 1.0f;
    onesXY.z = 0.0f;
    onesXY.w = 0.0f;
    CopyQuads_16F0(&packet, (const sQuad_16F0*)&xform, 4);
    CopyQuads_16F0(&packet, (const sQuad_16F0*)&zeroVec, 1);
    CopyQuads_16F0(&packet, (const sQuad_16F0*)&onesXY, 1);
    CopyQuads_16F0(&packet, ((sQuad_16F0*)&obj.mParticleOffset), 5);
    packet[0] = (ulong)(((unsigned int)D_408 >> 3) | 0x14000000) << 32;
    packet[1] = (ulong)34816 << 45;
    packet += 2;
    unsigned int next = flushBufferTo__14cPS2ScratchPadPci(SPRMan_view, packet, 4);
    mVifCursor = next;
    cPS2DeferManager* ring = mpDeferMan;
    sDrawState* rs = m_pCurrentDrawState;
    if (ring->mNumSubmitDMA < 2600) {
        rs->m_bitGroups[2] = (((int)rs->m_bitGroups[2]) & ~0x1F) | (ring->mActivePortIndex & 0x1F);
        int key = ring->mActiveViewIndex;
        sPtEnt_16F0* ringEntry = (sPtEnt_16F0*)((ring->mNumSubmitDMA++ << 7) + ((unsigned int)((sPtEnt_16F0*)&ring->mSubmits[0]) | 0x30000000));
        ringEntry->rs = *rs;
        ringEntry->buf = buf;
        ringEntry->next = next;
        ringEntry->key = key;
        ringEntry->flag = 0;
    }
    mVifCursor += 0x10;
    (*(int*)&m_pCurrentDrawState->m_bitGroups[1]) &= ~3;
    (*(int*)&m_pCurrentDrawState->m_bitGroups[2]) &= 0xE00003FF;
    (*(int*)&m_pCurrentDrawState->m_bitGroups[0]) &= ~0x3C0;
    (*(int*)&m_pCurrentDrawState->m_bitGroups[3]) &= 0xC0000000;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", RenderLineStrip__15cPS2GraphicsManiPC9tBxVertexi);
#ifdef SKIP_ASM
struct sPartGsCtx;
struct sPartGsVtx;
struct sPartGsPos;
extern void lineStripPacket_close_1AD0(void* ctx, int mode) __asm__("lineStripPacket_close");

struct sMat1AD0 {
    t4Vector r[4];
};

struct sVtx1AD0 {
    t4Vector st;
    t4Vector rgba;
    t4Vector pos;
    sVtx1AD0() {}
};

struct sCtx1AD0 {
    int w[5];
};

extern "C" bool clipLineSegment__15cPS2GraphicsManP9tBxVertexP8t4VectorPi(void* self, sVtx1AD0* v, t4Vector* p, int* codes);

/**
 * Draws a line strip of @p n vertices, clipping each segment to the guard band.
 *
 * Recomputes the matrices (cPS2GraphicsMan::computeMatrices) when mMatricesValid is 0 and opens a packet builder on mVifCursor
 * (lineStripPacket_open). Each position is transformed by mScreenWorld; x and y are divided by w (whose reciprocal is kept as
 * Q) and get clip codes against the guard band mClipMin / mClipMax (x 2/1, y 8/4, z 0x20/0x10; a negative w flips
 * them). A segment with both ends inside extends the open strip (lineStripPacket_addVertex); one that enters or leaves the band is
 * clipped with cPS2GraphicsMan::clipLineSegment and the inside part is drawn, starting a new strip (lineStripPacket_beginStrip) where it enters; a
 * segment with both ends outside but not on the same side is clipped and drawn as a strip of its own if anything is
 * left. Finally the builder is closed and its packet queued on the defer manager (lineStripPacket_close). cPS2GraphicsMan_vtbl
 * slot 73.
 *
 * @param n  number of vertices
 * @param verts  the vertices (0x30 bytes each: s, t, colour r, g, b, a as ints, position)
 */
void cPS2GraphicsMan::RenderLineStrip(int n, const tBxVertex* verts, int)
{
    sVtx1AD0* vtx = (sVtx1AD0*)verts;
    t4Vector prev;
    sCtx1AD0 ctx;
    int i;
    int prevCode;

    if (mMatricesValid == 0) {
        computeMatrices();
    }
    prevCode = -1;
    lineStripPacket_open(&ctx, (unsigned int*)(&mVifCursor));
    for (i = 0; i < n; i++, vtx++) {
        t4Vector cur = *(const t4Matrix*)(sMat1AD0*)(&mScreenWorld) * vtx->pos;
        int code = 0;
        cur.w = 1.0f / cur.w;
        cur.x *= cur.w;
        cur.y *= cur.w;
        if (cur.x < mClipMin.x) code |= 2;
        if (mClipMax.x < cur.x) code |= 1;
        if (cur.y < mClipMin.y) code |= 8;
        if (mClipMax.y < cur.y) code |= 4;
        if (cur.w < 0.0f) {
            code ^= 0x2F;
        } else {
            if (cur.z > mClipMin.z) code |= 0x20;
            if (cur.z < mClipMax.z) code |= 0x10;
        }
        if (code == 0) {
            if (prevCode == 0) {
                lineStripPacket_addVertex((sPartGsCtx*)&ctx, (sPartGsVtx*)vtx, (sPartGsPos*)&cur);
            } else if (i != 0) {
                int codes[2];
                sVtx1AD0 edgeVerts[2];
                t4Vector edgePoints[2];
                edgePoints[0] = prev;
                edgeVerts[0] = *(sVtx1AD0*)((int)vtx - sizeof(sVtx1AD0));
                codes[0] = prevCode;
                edgePoints[1] = cur;
                edgeVerts[1] = *vtx;
                codes[1] = code;
                clipLineSegment((tBxVertex*)edgeVerts, (t4Vector*)edgePoints, codes);
                lineStripPacket_beginStrip((sPartGsCtx*)&ctx, (sPartGsVtx*)&edgeVerts[0], (sPartGsPos*)&edgePoints[0]);
                lineStripPacket_addVertex((sPartGsCtx*)&ctx, (sPartGsVtx*)vtx, (sPartGsPos*)&cur);
            } else {
                lineStripPacket_beginStrip((sPartGsCtx*)&ctx, (sPartGsVtx*)vtx, (sPartGsPos*)&cur);
            }
        } else if (prevCode == 0) {
            sVtx1AD0 edgeVerts[2];
            t4Vector edgePoints[2];
            int codes[2];
            edgePoints[0] = prev;
            edgeVerts[0] = *(sVtx1AD0*)((int)vtx - sizeof(sVtx1AD0));
            codes[0] = prevCode;
            edgePoints[1] = cur;
            edgeVerts[1] = *vtx;
            codes[1] = code;
            clipLineSegment((tBxVertex*)edgeVerts, (t4Vector*)edgePoints, codes);
            lineStripPacket_addVertex((sPartGsCtx*)&ctx, (sPartGsVtx*)&edgeVerts[1], (sPartGsPos*)&edgePoints[1]);
        } else if ((prevCode & code) == 0) {
            sVtx1AD0 edgeVerts[2];
            t4Vector edgePoints[2];
            int codes[2];
            edgePoints[0] = prev;
            edgeVerts[0] = *(sVtx1AD0*)((int)vtx - sizeof(sVtx1AD0));
            codes[0] = prevCode;
            edgePoints[1] = cur;
            edgeVerts[1] = *vtx;
            codes[1] = code;
            if (clipLineSegment((tBxVertex*)edgeVerts, (t4Vector*)edgePoints, codes)) {
                lineStripPacket_beginStrip((sPartGsCtx*)&ctx, (sPartGsVtx*)&edgeVerts[0], (sPartGsPos*)&edgePoints[0]);
                lineStripPacket_addVertex((sPartGsCtx*)&ctx, (sPartGsVtx*)&edgeVerts[1], (sPartGsPos*)&edgePoints[1]);
            }
        }
        prev = cur;
        prevCode = code;
    }
    lineStripPacket_close_1AD0(&ctx, 2);
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", RenderSpline__15cPS2GraphicsManRC8t4MatrixRC5tARGBi);
#ifdef SKIP_ASM
extern char D_3BF0[];


/**
 * Draws a cubic spline on PS2: writes a GIF/VIF packet with the colour (scaled by 128), the point count and @p BezMat into
 * the uncached render buffer, and records it as a DeferMan entry while the entry count is below 0xA28.
 *
 * @param BezMat  the Bezier basis matrix (On Tour BezMat)
 * @param col  the colour as four floats a, r, g, b in 0..1
 * @param n  the number of points
 */
// PORT: uncached (0x30000000) pointers held in int; 64-bit GS words are `unsigned long`.
void cPS2GraphicsMan::RenderSpline(const t4Matrix& BezMat, const tARGB& col, int n)
{
    m_pCurrentDrawState->m_bitGroups[0] = (((int)(m_pCurrentDrawState)->m_bitGroups[0]) & ~0x3C0) | 0xC0;
    (*(int*)&m_pCurrentDrawState->m_bitGroups[3]) &= 0xC0000000;
    if (mMatricesValid == 0) {
        computeMatrices();
    }
    unsigned int buf = mVifCursor;
    ulong* packet = (ulong*)(buf | 0x30000000);
    packet[0] = 0x1000000A;
    packet[1] = 0;
    packet[2] = 0;
    packet[3] = (ulong)55313 << 47;
    packet[4] = ((ulong)0x10014000 << 32) | 1;
    packet[5] = 0xE;
    packet[6] = (int64_t)(int)(col.R * 128.0f) | ((int64_t)(int)(col.G * 128.0f) << 8) |
                ((int64_t)(int)(col.B * 128.0f) << 16) |
                ((int64_t)(int)(col.A * 128.0f) << 24) | ((ulong)kFloatOneBits << 32);
    packet[7] = 1;
    packet[8] = (ulong)(n | 0x8000) | ((ulong)32778 << 45);
    packet[9] = 4;
    Mat4Copy((t4Matrix*)(packet + 10), &BezMat);
    packet[18] = n;
    packet[19] = 0;
    packet[20] = 0;
    packet[21] = (ulong)(((unsigned int)D_3BF0 >> 3) | 0x14000000) << 32;
    packet += 22;
    mVifCursor = (unsigned int)packet & 0x0FFFFFFF;
    cPS2DeferManager* ring = mpDeferMan;
    unsigned int next = mVifCursor;
    sDrawState* rs = m_pCurrentDrawState;
    if (ring->mNumSubmitDMA < 2600) {
        rs->m_bitGroups[2] = (((int)rs->m_bitGroups[2]) & ~0x1F) | (ring->mActivePortIndex & 0x1F);
        int key = ring->mActiveViewIndex;
        tDeferSubmit* ringEntry = (tDeferSubmit*)((ring->mNumSubmitDMA++ << 7) + ((unsigned int)((&ring->mSubmits[0])) | 0x30000000));
        ringEntry->mDrawState = *rs;
        ringEntry->mPacket = buf;
        ringEntry->mTail = next;
        ringEntry->mViewIndex = key;
        ringEntry->mContinuation = 0;
    }
    mVifCursor += 0x10;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", DrawSphere__15cPS2GraphicsManP8t4VectorPffi);
#ifdef SKIP_ASM
extern t4Vector cPS2GraphicsMan_DrawSphere_circleTable[];
extern int cPS2GraphicsMan_DrawSphere_initFlag;

/**
 * Draws a debug sphere as a camera-facing circle.
 *
 * Transforms @p pos by the view matrix (virtual GetView, slot 35) and returns when its view depth is more than 3000.
 * @p segs > 0 sets the step through the 16-point circle table; otherwise the step is 4 beyond 2000 units, 2 beyond 750
 * and 1 nearer. The first call fills the static unit-circle table cPS2GraphicsMan_DrawSphere_circleTable (flag cPS2GraphicsMan_DrawSphere_initFlag).
 *
 * Sets the current draw state untextured (texture id -1, bits 0x7C of its word 1 to 4), pushes the view and loads the
 * identity (slots 31 and 37), then builds the points centre + table[k] * radius in view space, closed back to the
 * first, coloured from @p col (A, R, G, B scaled by 128), and draws them with slot 73 (cPS2GraphicsMan::RenderLineStrip) before popping
 * the view (slot 32).
 *
 * @param pos     the centre
 * @param col     the colour, four floats A, R, G, B (On Tour tARGB)
 * @param radius  the radius
 * @param segs    the detail step, or 0 to pick it from the distance
 */
void cPS2GraphicsMan::DrawSphere(t4Vector* pos, float* col, float radius, int segs)
{
    t4Matrix viewMat;
    int step;
    int i;
    int k;

    Mat4Copy(&viewMat, (t4Matrix *)GetView());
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
        cPS2GraphicsMan_DrawSphere_circleTable[0].x = 0.0f;
        cPS2GraphicsMan_DrawSphere_circleTable[0].y = 1.0f;
        cPS2GraphicsMan_DrawSphere_circleTable[0].z = 0.0f;
        cPS2GraphicsMan_DrawSphere_circleTable[0].w = 0.0f;
        cPS2GraphicsMan_DrawSphere_circleTable[1].x = 0.38f;
        cPS2GraphicsMan_DrawSphere_circleTable[1].y = 0.92f;
        cPS2GraphicsMan_DrawSphere_circleTable[1].z = 0.0f;
        cPS2GraphicsMan_DrawSphere_circleTable[1].w = 0.0f;
        cPS2GraphicsMan_DrawSphere_circleTable[2].x = 0.71f;
        cPS2GraphicsMan_DrawSphere_circleTable[2].y = 0.71f;
        cPS2GraphicsMan_DrawSphere_circleTable[2].z = 0.0f;
        cPS2GraphicsMan_DrawSphere_circleTable[2].w = 0.0f;
        cPS2GraphicsMan_DrawSphere_circleTable[3].x = 0.92f;
        cPS2GraphicsMan_DrawSphere_circleTable[3].y = 0.38f;
        cPS2GraphicsMan_DrawSphere_circleTable[3].z = 0.0f;
        cPS2GraphicsMan_DrawSphere_circleTable[3].w = 0.0f;
        cPS2GraphicsMan_DrawSphere_circleTable[4].x = 1.0f;
        cPS2GraphicsMan_DrawSphere_circleTable[4].y = 0.0f;
        cPS2GraphicsMan_DrawSphere_circleTable[4].z = 0.0f;
        cPS2GraphicsMan_DrawSphere_circleTable[4].w = 0.0f;
        cPS2GraphicsMan_DrawSphere_circleTable[5].x = 0.92f;
        cPS2GraphicsMan_DrawSphere_circleTable[5].y = -0.38f;
        cPS2GraphicsMan_DrawSphere_circleTable[5].z = 0.0f;
        cPS2GraphicsMan_DrawSphere_circleTable[5].w = 0.0f;
        cPS2GraphicsMan_DrawSphere_circleTable[6].x = 0.71f;
        cPS2GraphicsMan_DrawSphere_circleTable[6].y = -0.71f;
        cPS2GraphicsMan_DrawSphere_circleTable[6].z = 0.0f;
        cPS2GraphicsMan_DrawSphere_circleTable[6].w = 0.0f;
        cPS2GraphicsMan_DrawSphere_circleTable[7].x = 0.38f;
        cPS2GraphicsMan_DrawSphere_circleTable[7].y = -0.92f;
        cPS2GraphicsMan_DrawSphere_circleTable[7].z = 0.0f;
        cPS2GraphicsMan_DrawSphere_circleTable[7].w = 0.0f;
        cPS2GraphicsMan_DrawSphere_circleTable[8].x = 0.0f;
        cPS2GraphicsMan_DrawSphere_circleTable[8].y = -1.0f;
        cPS2GraphicsMan_DrawSphere_circleTable[8].z = 0.0f;
        cPS2GraphicsMan_DrawSphere_circleTable[8].w = 0.0f;
        cPS2GraphicsMan_DrawSphere_circleTable[9].x = -0.38f;
        cPS2GraphicsMan_DrawSphere_circleTable[9].y = -0.92f;
        cPS2GraphicsMan_DrawSphere_circleTable[9].z = 0.0f;
        cPS2GraphicsMan_DrawSphere_circleTable[9].w = 0.0f;
        cPS2GraphicsMan_DrawSphere_circleTable[10].x = -0.71f;
        cPS2GraphicsMan_DrawSphere_circleTable[10].y = -0.71f;
        cPS2GraphicsMan_DrawSphere_circleTable[10].z = 0.0f;
        cPS2GraphicsMan_DrawSphere_circleTable[10].w = 0.0f;
        cPS2GraphicsMan_DrawSphere_circleTable[11].x = -0.92f;
        cPS2GraphicsMan_DrawSphere_circleTable[11].y = -0.38f;
        cPS2GraphicsMan_DrawSphere_circleTable[11].z = 0.0f;
        cPS2GraphicsMan_DrawSphere_circleTable[11].w = 0.0f;
        cPS2GraphicsMan_DrawSphere_circleTable[12].x = -1.0f;
        cPS2GraphicsMan_DrawSphere_circleTable[12].y = 0.0f;
        cPS2GraphicsMan_DrawSphere_circleTable[12].z = 0.0f;
        cPS2GraphicsMan_DrawSphere_circleTable[12].w = 0.0f;
        cPS2GraphicsMan_DrawSphere_circleTable[13].x = -0.92f;
        cPS2GraphicsMan_DrawSphere_circleTable[13].y = 0.38f;
        cPS2GraphicsMan_DrawSphere_circleTable[13].z = 0.0f;
        cPS2GraphicsMan_DrawSphere_circleTable[13].w = 0.0f;
        cPS2GraphicsMan_DrawSphere_circleTable[14].x = -0.71f;
        cPS2GraphicsMan_DrawSphere_circleTable[14].y = 0.71f;
        cPS2GraphicsMan_DrawSphere_circleTable[14].z = 0.0f;
        cPS2GraphicsMan_DrawSphere_circleTable[14].w = 0.0f;
        cPS2GraphicsMan_DrawSphere_circleTable[15].x = -0.38f;
        cPS2GraphicsMan_DrawSphere_circleTable[15].y = 0.92f;
        cPS2GraphicsMan_DrawSphere_circleTable[15].z = 0.0f;
        cPS2GraphicsMan_DrawSphere_circleTable[15].w = 0.0f;
        cPS2GraphicsMan_DrawSphere_initFlag = 1;
    }
    m_pCurrentDrawState->m_textureState.m_texid[0] = -1;
    m_pCurrentDrawState->m_bitGroups[1] = (((int)(m_pCurrentDrawState)->m_bitGroups[1]) & ~0x7C) | 4;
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
    m_pCurrentDrawState->m_bitGroups[1] = (((int)(m_pCurrentDrawState)->m_bitGroups[1]) & ~0x7C) | 4;
    PopView();
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", intc_handleVblankStart);
#ifdef SKIP_ASM
extern "C" void handleVblank__15cPS2GraphicsMan(cPS2GraphicsMan* arg);

/**
 * Handles the VBlank-start interrupt: runs cPS2GraphicsMan::handleVblank on the graphics manager and returns 1.
 *
 * cPS2GraphicsMan_Init installs it as the INTC handler for cause 2 with the graphics manager as its argument (handler
 * id in mIntcHandlerId). Any other @p cause hits a break 0 trap. It re-enables interrupts (sync.l; ei) before
 * returning.
 *
 * @param cause  the interrupt cause (must be 2)
 * @param graphicsMan  the cPS2GraphicsMan the handler was installed with
 * @return 1
 */
extern "C" int intc_handleVblankStart(int cause, void* graphicsMan)
{
    if (cause != kINTC_VBLANK_S) {
        // PORT: PS2-only debug trap (assert).
#if EE_INLINE_ASM
        __asm__ __volatile__("break 0");
#else
        PlatBreak(0);
#endif /* EE_INLINE_ASM */
    }
    ((cPS2GraphicsMan*)graphicsMan)->handleVblank();
    // PORT: PS2-only: re-enable interrupts (EI).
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
/**
 * Counts a vertical blank and, once a finished frame has waited mMinFlipWait blanks, wakes the DMA kick thread to flip.
 *
 * Increments mVblankCounter. When mKickState is 4 (both DMA phases done) and the counter has reached mMinFlipWait, sets
 * mKickState to 5, clears the counter and signals mKickSema (iSignalSema). Called from the VBlank handler
 * intc_handleVblankStart.
 */
void cPS2GraphicsMan::handleVblank()
{
    int vblanks = ++mVblankCounter;
    if (mKickState == cPS2GraphicsMan::kKick_Phase2Done) {
        if (vblanks >= mMinFlipWait) {
            mKickState = cPS2GraphicsMan::kKick_FlipDue;
            mVblankCounter = 0;
            iSignalSema(mKickSema);
        }
    }
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", dmac_handleVif1End);
#ifdef SKIP_ASM
extern "C" void handleVif1DmaEnd__15cPS2GraphicsMan(cPS2GraphicsMan* arg);

/**
 * Handles the end of a VIF1 DMA transfer: runs cPS2GraphicsMan::handleVif1DmaEnd on the graphics manager and returns 1.
 *
 * cPS2GraphicsMan_Init installs it as the DMAC handler for channel 1 (VIF1) with the graphics manager as its argument
 * (handler id in mDmacHandlerId). Any other @p cause hits a break 0 trap. It re-enables interrupts (sync.l; ei) before
 * returning.
 *
 * @param cause  the DMA channel that finished (must be 1)
 * @param graphicsMan  the cPS2GraphicsMan the handler was installed with
 * @return 1
 */
extern "C" int dmac_handleVif1End(int cause, void* graphicsMan)
{
    if (cause != kDMAC_VIF1) {
        // PORT: PS2-only debug trap (assert).
#if EE_INLINE_ASM
        __asm__ __volatile__("break 0");
#else
        PlatBreak(0);
#endif /* EE_INLINE_ASM */
    }
    ((cPS2GraphicsMan*)graphicsMan)->handleVif1DmaEnd();
    // PORT: PS2-only: re-enable interrupts (EI).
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
/**
 * Advances the frame's DMA state when a VIF1 transfer ends.
 *
 * mKickState 1 (first phase sent) becomes 2 and mKickSema is signalled (iSignalSema) so the kick thread starts the
 * second phase; 3 (second phase sent) becomes 4, after which cPS2GraphicsMan::handleVblank waits for the flip. Called from the VIF1 DMA
 * handler dmac_handleVif1End.
 */
void cPS2GraphicsMan::handleVif1DmaEnd()
{
    if (mKickState == cPS2GraphicsMan::kKick_Phase1Sent) {
        mKickState = cPS2GraphicsMan::kKick_Phase1Done;
        iSignalSema(mKickSema);
    } else if (mKickState == cPS2GraphicsMan::kKick_Phase2Sent) {
        mKickState = cPS2GraphicsMan::kKick_Phase2Done;
    }
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", claimBuildBuffer__15cPS2GraphicsMan);
#ifdef SKIP_ASM
/**
 * Tells whether the packet buffer being built (mBufState[mBuildIndex]) is free or already being built, marking a free
 * one as being built (kBuf_Free -> kBuf_Building); false while it is queued or being sent.
 *
 * cPS2GraphicsMan::IsRenderReady returns its result.
 *
 * @return true when rendering into the buffer may start
 */
bool cPS2GraphicsMan::claimBuildBuffer()
{
    volatile int* arr = (volatile int*)(&mBufState[0]);
    volatile int* bufState = &arr[mBuildIndex];
    if (*bufState == cPS2GraphicsMan::kBuf_Free || *bufState == cPS2GraphicsMan::kBuf_Building) {
        if (*bufState == cPS2GraphicsMan::kBuf_Free) {
            *bufState = cPS2GraphicsMan::kBuf_Building;
        }
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", isKickIdle__15cPS2GraphicsMan);
#ifdef SKIP_ASM
/**
 * Tells whether no frame is being sent (mKickState is kKick_Idle).
 *
 * cPS2GraphicsMan::IsRenderIdle returns its result.
 *
 * @return true when the DMA kick state is idle
 */
bool cPS2GraphicsMan::isKickIdle()
{
    return (volatile unsigned int)mKickState == cPS2GraphicsMan::kKick_Idle;
}
#endif

extern "C" void* runDmaKickThread__15cPS2GraphicsMan(cPS2GraphicsMan* self);

//100%
INCLUDE_ASM("render/ps2graphicsman", dma_runKickThread__FPv);
#ifdef SKIP_ASM
/**
 * Entry point of the DMA kick thread: runs cPS2GraphicsMan::runDmaKickThread on the graphics manager, which never returns.
 *
 * cPS2GraphicsMan_Init creates the thread with this entry and its stack in mKickThreadStack and starts it with the
 * graphics manager as its argument.
 *
 * @return never returns
 */
void* dma_runKickThread(void* self)
{
    return ((cPS2GraphicsMan*)self)->runDmaKickThread();
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", runDmaKickThread__15cPS2GraphicsMan);
#ifdef SKIP_ASM
/**
 * Runs the DMA kick thread: sends each queued frame to the GS in two VIF1 + GIF DMA phases and flips the display when
 * it is done.
 *
 * Loops forever: waits on mKickSema, then takes mQueueMutex. When mKickState is 5 (frame sent and the flip wait over)
 * it frees the in-flight buffer (mBufState[mInFlightIndex] = 0), sets the state to 0 and flips with cPS2GraphicsMan::flipDisplayBuffers(self,
 * 1, 0). When idle and the queued buffer is ready (mBufState[mQueuedIndex] == 2) it waits for the VIF1 and GIF
 * channels, VIF1 and the GS FIFO to go idle, makes that buffer the in-flight one (state 3), copies its second-phase
 * addresses (mInFlightVif2, mInFlightGif2), sets mKickState to 1, flushes the cache, pushes the quadword
 * cPS2GraphicsMan::vifMaskPath3Quad into the VIF1 FIFO, sets GIF_MODE to 4 and starts the GIF (mQueuedGif1) and VIF1
 * (mQueuedVif1) chain DMAs. When mKickState is 2 (first phase done) it calls mPhase2Callback(mPhase2CallbackArg) if
 * set, does the same FIFO/GIF_MODE setup, starts the second-phase chains and sets the state to 3. Then releases
 * mQueueMutex. The interrupt handlers (cPS2GraphicsMan::handleVif1DmaEnd, cPS2GraphicsMan::handleVblank) move the state
 * on and signal mKickSema.
 *
 * @param selfp  the cPS2GraphicsMan
 * @return never returns
 */
// Renderer_DmaKickThread in REF structs/render.md.
// PORT: PS2 hardware registers (D1/D2/D8 CHCR+TADR, VIF1 FIFO/STAT, GIF_MODE, GS CSR).
void* cPS2GraphicsMan::runDmaKickThread()
{
    cPS2GraphicsMan* self = this;
    for (;;) {
        WaitSema(self->mKickSema);
        WaitSema(self->mQueueMutex);
        if (self->mKickState == cPS2GraphicsMan::kKick_FlipDue) {
            self->mBufState[self->mInFlightIndex] = cPS2GraphicsMan::kBuf_Free;
            self->mKickState = cPS2GraphicsMan::kKick_Idle;
            self->flipDisplayBuffers(1, 0);
        }
        if (self->mKickState == cPS2GraphicsMan::kKick_Idle
            && self->mBufState[self->mQueuedIndex] == cPS2GraphicsMan::kBuf_Queued) {
            while (*(volatile int*)0x10009000 & 0x100) {
            }
            while (*(volatile int*)0x1000A000 & 0x100) {
            }
            while (*(volatile int*)0x10003C00 & 0x1F000003) {
            }
            while ((*(volatile int64_t*)0x12001000 & kGS_CSR_FIFO_MASK) != kGS_CSR_FIFO_EMPTY) {
            }
            self->mInFlightIndex = self->mQueuedIndex;
            self->mBufState[self->mInFlightIndex] = cPS2GraphicsMan::kBuf_Sending;
            self->mKickState = cPS2GraphicsMan::kKick_Phase1Sent;
            self->mInFlightVif2 = self->mQueuedVif2;
            self->mInFlightGif2 = self->mQueuedGif2;
            FlushCache(0);
            while (*(volatile int*)0x1000D000 & 0x100) {
            }
            *(t4Vector*)0x10005000 = cPS2GraphicsMan::vifMaskPath3Quad;
            *(volatile int*)0x10003010 = 4;
            while (*(volatile int*)0x10003C00 & 0x1F000003) {
            }
            while ((*(volatile int64_t*)0x12001000 & kGS_CSR_FIFO_MASK) != kGS_CSR_FIFO_EMPTY) {
            }
            *(volatile int*)0x1000A030 = self->mQueuedGif1;
            *(volatile int*)0x1000A000 = 261;
            *(volatile int*)0x10009030 = self->mQueuedVif1;
            *(volatile int*)0x10009000 = 389;
        } else if (self->mKickState == cPS2GraphicsMan::kKick_Phase1Done) {
            if (self->mPhase2Callback) {
                self->mPhase2Callback(self->mPhase2CallbackArg);
            }
            *(t4Vector*)0x10005000 = cPS2GraphicsMan::vifMaskPath3Quad;
            *(volatile int*)0x10003010 = 4;
            while (*(volatile int*)0x10003C00 & 0x1F000003) {
            }
            while ((*(volatile int64_t*)0x12001000 & kGS_CSR_FIFO_MASK) != kGS_CSR_FIFO_EMPTY) {
            }
            *(volatile int*)0x1000A030 = self->mInFlightGif2;
            *(volatile int*)0x1000A000 = 261;
            self->mKickState = cPS2GraphicsMan::kKick_Phase2Sent;
            *(volatile int*)0x10009030 = self->mInFlightVif2;
            *(volatile int*)0x10009000 = 389;
        }
        SignalSema(self->mQueueMutex);
    }
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", flipDisplayBuffers__15cPS2GraphicsManii);
#ifdef SKIP_ASM
// PORT: PS2 hardware registers (DMA CHCR, VIF1_STAT, GS privileged PMODE/SMODE2/DISPFB1/DISPLAY1/BGCOLOR/CSR),
// an uncached-accelerated packet buffer (| 0x30000000) and 64-bit `ulong` GS packet words (8 bytes on EE).
// The `(ulong)float` casts in DISPLAY1 compile to libgcc's __fixunssfdi (func_00411340).
// PS2GraphicsMan fields (no shared header yet; names from refs/ssx3-rust docs/investigation/structs/render.md):
// 0x0/0x4 screenOffset x/y, 0xF44 forceDisplayFlip, 0x5900 scissor x,y,w,h (u16), 0x59D0 dither, 0x59E0 dimx (u64),
// 0x59E8 blitToDisplay, 0x59EC brightness r,g,b, 0x59F8 alpha, 0x59FC brightness scale, 0x5A30/0x5A34 fbWidth/Height,
// 0x5A38 displayPsm, 0x5A3C drawPsm, 0x5A40 zPsm, 0x5A44 interlace, 0x5A46 ffmd, 0x5A4C progressive, 0x5A50 fbw,
// 0x5A54/0x5A58 dispWidth/Height, 0x5A5C dispFbw, 0x5A60 magv, 0x5A64 magh, 0x5A74 vsyncFlipCount, 0x5A78/0x5A7C fbp0/1,
// 0x5A80 zbp, 0x5A84 drawFbp, 0x5A88 dispFbp.


static inline int clamp_382AF0(int v, int lo, int hi)
{
    return v < lo ? lo : (v > hi ? hi : v);
}

// GS primitive coordinate: 12.4 fixed point, centred on 2048.
static inline int gsCoord_382AF0(int v)
{
    return (v << 4) + 0x8000;
}

/**
 * Flips the display buffers, programs the CRTC registers and sends the per-frame GS setup packet.
 *
 * Increments mCurrentFrameCount. Unless mSkipNextPageFlip is set (it is then cleared), picks the buffers: with
 * mFilterEnabled clear and an even count the draw page (mCurrentFrameBufferPage) is mDisplayBufferPage and the display
 * page (mDisplayBufferAddress) mDrawBufferPage, otherwise the other way round. Waits for the VIF1, GIF and fromSPR DMA
 * channels, VIF1 and the GS FIFO to go idle, and for the next vertical sync when @p waitVsync is set. Writes PMODE (EN1
 * = @p en1, MMOD 1, ALP 0xFF), SMODE2 (interlace mInterlace, field mode mFieldMode), DISPFB1 (display page,
 * mDisplayBufferWidth width, mDisplayFormat format), DISPLAY1 (position from m_screenOffset; in progressive mode, mDTV,
 * the magnification fits the display width into 1550 clocks, else MAGH mMagH, MAGV mMagV and a height doubled in
 * interlaced field mode) and BGCOLOR 0.
 *
 * Then builds a GS packet in cPS2GraphicsMan::flipPacketBuffer (uncached accelerated): when mFilterEnabled is set, a
 * pass that copies the draw buffer into the display buffer as 32-pixel-wide textured sprite strips coloured by the
 * brightness mBrightnessColour times mScreenBrightness and alpha mScreenAlpha (blended when not 128); the draw context
 * (FRAME_1/2, ZBUF_1/2, XYOFFSET_1/2, FBA, TEXA, PRMODECONT, COLCLAMP, DTHE from mDither, DIMX from mDitherMatrix,
 * PABE, SCANMSK, TEXFLUSH); a clear of the frame and z buffer in 32-pixel sprite strips with mClearColour (z test
 * always); TEST_1 0x500AD (alpha greater than 10, z GEQUAL); and SCISSOR_1/2 from mScissor. Sends it with
 * dma_sendGifNormal. The kick thread cPS2GraphicsMan::runDmaKickThread, cPS2GraphicsMan::applyDisplayMode and
 * cPS2GraphicsMan::PageFlip call it.
 *
 * @param vself  the cPS2GraphicsMan
 * @param en1  PMODE.EN1: 1 to enable read circuit 1
 * @param waitVsync  nonzero to wait for a vertical sync before writing the registers
 */
// Renderer_SetDisplayRegs in REF structs/render.md.
void cPS2GraphicsMan::flipDisplayBuffers(int en1, int waitVsync)
{
    ulong* gsPacket;
    int count;

    count = ++mCurrentFrameCount;
    if (mSkipNextPageFlip != 0) {
        mSkipNextPageFlip = 0;
    } else {
        if (mFilterEnabled == 0 && (count & 1) == 0) {
            mCurrentFrameBufferPage = (int)((unsigned int)mDisplayBufferPage);
            mDisplayBufferAddress = (int)((unsigned int)mDrawBufferPage);
        } else {
            mCurrentFrameBufferPage = (int)((unsigned int)mDrawBufferPage);
            mDisplayBufferAddress = (int)((unsigned int)mDisplayBufferPage);
        }
    }

    while (*(volatile int*)0x10009000 & 0x100) { // D1_CHCR.STR (VIF1)
    }
    while (*(volatile int*)0x1000A000 & 0x100) { // D2_CHCR.STR (GIF)
    }
    while (*(volatile int*)0x1000D000 & 0x100) { // D8_CHCR.STR (fromSPR)
    }
    while (*(volatile int*)0x10003C00 & 0x1F000003) { // VIF1_STAT
    }
    while ((*(volatile ulong*)0x12001000 & kGS_CSR_FIFO_MASK) != kGS_CSR_FIFO_EMPTY) { // GS CSR.FIFO empty
    }
    if (waitVsync != 0) {
        *(volatile ulong*)0x12001000 = 8; // CSR.VSINT
        while (!(*(volatile ulong*)0x12001000 & 8)) {
        }
        *(volatile ulong*)0x12001000;
    }

    // PMODE: EN1, MMOD 1, ALP 0xFF
    {
        ulong pmode = (unsigned int)en1;
        *(volatile ulong*)0x12000000 = pmode | ((ulong)1 << 5) | ((ulong)0xFF << 8);
    }
    // SMODE2: INT, FFMD
    *(volatile ulong*)0x12000020 = (ulong)mInterlace | ((ulong)mFieldMode << 1);
    // DISPFB1: FBP, FBW, PSM
    *(volatile ulong*)0x12000070 = (ulong)(unsigned int)mDisplayBufferAddress
                                 | ((ulong)(unsigned int)mDisplayBufferWidth << 9)
                                 | ((ulong)(unsigned int)mDisplayFormat << 15);
    // DISPLAY1: DX, DY, MAGH, MAGV, DW, DH
    if (mDTV != 0) {
        int w = (unsigned int)mDisplayWidth;
        int displayHeight = (unsigned int)mDisplayHeight;
        *(volatile ulong*)0x12000080 = (ulong)((int)(m_screenOffset[0] * 4.0f + -43.0f) + 344)
                                     | ((ulong)((int)(12.0f - m_screenOffset[1] * 2.0f) + 35) << 12)
                                     | ((ulong)(1550 / w - 1) << 23)
                                     | ((ulong)(w * (1550 / w) - 1) << 32)
                                     | ((ulong)(displayHeight - 1) << 44);
    } else {
        int fieldMul = 1;
        if (mInterlace != 0) {
            fieldMul = mFieldMode == kGS_FFMD_FRAME ? 2 : 1;
        }
        *(volatile ulong*)0x12000080 = (ulong)(m_screenOffset[0] * 8.0f + 5.0f + 636.0f)
                                     | ((ulong)(50.0f - m_screenOffset[1] * 2.0f) << 12)
                                     | ((ulong)(unsigned int)mMagH << 23)
                                     | ((ulong)(unsigned int)mMagV << 27)
                                     | ((ulong)2560 << 32)
                                     | ((ulong)(((unsigned int)mFBHeight - 1) * fieldMul) << 44);
    }
    // BGCOLOR
    *(volatile ulong*)0x120000E0 = 0;

    gsPacket = (ulong*)((unsigned int)cPS2GraphicsMan::flipPacketBuffer | 0x30000000);

    if (mFilterEnabled != 0) {
        // Copy the draw buffer into the display buffer: GIFtag (11 x A+D)
        gsPacket[0] = ((ulong)1 << 60) | 11;
        gsPacket[1] = 0xE;
        gsPacket[2] = (ulong)(unsigned int)mDisplayBufferAddress
                | ((ulong)(unsigned int)mDisplayBufferWidth << 16)
             | ((ulong)(unsigned int)mDisplayFormat << 24) | ((ulong)0xFF000000 << 32);
        gsPacket[3] = 76; // FRAME_1 (display buffer)
        gsPacket[4] = 97;
        gsPacket[5] = 20; // TEX1_1
        gsPacket[6] = (ulong)((unsigned int)mCurrentFrameBufferPage << 5) | ((ulong)(unsigned int)mFrameBufferWidth << 14)
             | ((ulong)(unsigned int)mCurrentFBFormat << 20) | ((ulong)10 << 26) | ((ulong)9 << 30);
        gsPacket[7] = 6; // TEX0_1 (draw buffer)
        gsPacket[8] = ((ulong)0x80 << 32) | 0x64;
        gsPacket[9] = 66; // ALPHA_1
        gsPacket[10] = 5;
        gsPacket[11] = 8; // CLAMP_1
        gsPacket[12] = ((ulong)((unsigned int)mDisplayWidth - 1) << 16)
                | ((ulong)((unsigned int)mDisplayHeight - 1) << 48);
        gsPacket[13] = 0x40; // SCISSOR_1
        gsPacket[14] = ((ulong)((unsigned int)mDisplayWidth - 1) << 16)
                | ((ulong)((unsigned int)mDisplayHeight - 1) << 48);
        gsPacket[15] = 65; // SCISSOR_2
        gsPacket[16] = (ulong)((0x800 - ((unsigned int)mDisplayWidth >> 1)) << 4)
              | ((ulong)((0x800 - ((unsigned int)mDisplayHeight >> 1)) << 4) << 32);
        gsPacket[17] = 0x18; // XYOFFSET_1
        gsPacket[18] = (ulong)(unsigned int)mCurrentZBufferPage | ((ulong)((unsigned int)mCurrentZBFormat - 0x30) << 24) | ((ulong)1 << 32);
        gsPacket[19] = 78; // ZBUF_1
        gsPacket[20] = 0x30000;
        gsPacket[21] = 71; // TEST_1
        gsPacket[22] = 0;
        gsPacket[23] = 0x3F; // TEXFLUSH
        {
            int abe = (unsigned int)mScreenAlpha != kGSAlphaOne;
            // GIFtag: 1 loop, REGLIST {PRIM, RGBAQ}
            gsPacket[24] = ((ulong)2 << 60) | ((ulong)1 << 58) | 1;
            gsPacket[25] = 0x10;
            gsPacket[26] = ((ulong)abe << 6) | 0x11E; // sprite, IIP, TME, FST
        }
        {
            int scaledRed = clamp_382AF0((int)((float)(unsigned int)mBrightnessColour[0]
                    * mScreenBrightness), 0, 255);
            int scaledGreen = clamp_382AF0((int)((float)(unsigned int)mBrightnessColour[1]
                    * mScreenBrightness), 0, 255);
            int scaledBlue = clamp_382AF0((int)((float)(unsigned int)mBrightnessColour[2]
                    * mScreenBrightness), 0, 255);
            union { float f; int i; } unitQ;
            unitQ.f = 1.0f;
            gsPacket[27] = (ulong)scaledRed | ((ulong)scaledGreen << 8) | ((ulong)scaledBlue << 16)
                    | ((ulong)(unsigned int)mScreenAlpha << 24)
                  | ((ulong)unitQ.i << 32);
        }
        {
            // Vertical sprite strips, 32 pixels wide.
            unsigned int w = (unsigned int)mDisplayWidth;
            int stripW = 32;
            int n = w / stripW;
            int du = ((unsigned int)mFBWidth / n) << 4;
            int x0 = gsCoord_382AF0(-(w >> 1));
            int ybase = 0x8000 - (((unsigned int)mDisplayHeight >> 1) << 4);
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
            stripV1 = (((unsigned int)mFBHeight - 1) << 4) + 8;
            y1 = y0 + (((unsigned int)mDisplayHeight - 1) << 4);
            stripU0 = uoff;
            stripU1 = stripU0 + du;
            // GIFtag: n + 1 loops, REGLIST {UV, XYZ2, UV, XYZ2}
            gsPacket[28] = (ulong)(n + 1) | ((ulong)1 << 58) | ((ulong)4 << 60);
            gsPacket[29] = 21331;
            gsPacket += 30;
            for (i = 0; i < n; i++) {
                gsPacket[0] = (ulong)stripU0 | ((ulong)8 << 16);
                gsPacket[1] = (ulong)x | ((ulong)y0 << 16);
                gsPacket[2] = (ulong)stripU1 | ((ulong)stripV1 << 16);
                gsPacket[3] = (ulong)(x + 0x200) | ((ulong)y1 << 16);
                x += 0x200;
                stripU0 += du;
                stripU1 += du;
                gsPacket += 4;
            }
            gsPacket[0] = (ulong)uoff | ((ulong)(((unsigned int)mFBHeight << 4) - 8) << 16);
            gsPacket[1] = (ulong)(unsigned int)gsCoord_382AF0(-((unsigned int)mDisplayWidth >> 1))
                 | ((ulong)((((unsigned int)mDisplayHeight >> 1) << 4) + 32744) << 16) | ((ulong)0x8000 << 32);
            gsPacket[2] = (ulong)((unsigned int)mFBWidth << 4) | ((ulong)(((unsigned int)mFBHeight << 4) - 8) << 16);
            gsPacket[3] = (ulong)((((unsigned int)mDisplayWidth >> 1) << 4) + 0x8000)
                 | ((ulong)((((unsigned int)mDisplayHeight >> 1) << 4) + 0x7FF8) << 16) | ((ulong)0x8000 << 32);
            gsPacket += 4;
        }
    }

    // Draw context: GIFtag (16 x A+D, EOP)
    gsPacket[0] = ((ulong)1 << 60) | 0x8000 | 16;
    gsPacket[1] = 0xE;
    gsPacket[2] = (ulong)(unsigned int)mCurrentFrameBufferPage | ((ulong)(unsigned int)mFrameBufferWidth << 16)
         | ((ulong)(unsigned int)mCurrentFBFormat << 24);
    gsPacket[3] = 76; // FRAME_1
    gsPacket[4] = (ulong)(unsigned int)mCurrentFrameBufferPage | ((ulong)(unsigned int)mFrameBufferWidth << 16)
         | ((ulong)(unsigned int)mCurrentFBFormat << 24) | ((ulong)0xFF000000 << 32);
    gsPacket[5] = 77; // FRAME_2
    gsPacket[6] = (ulong)(unsigned int)mCurrentZBufferPage | ((ulong)((unsigned int)mCurrentZBFormat - 0x30) << 24);
    gsPacket[7] = 78; // ZBUF_1
    gsPacket[8] = (ulong)(unsigned int)mCurrentZBufferPage | ((ulong)((unsigned int)mCurrentZBFormat - 0x30) << 24);
    gsPacket[9] = 79; // ZBUF_2
    gsPacket[10] = (ulong)((0x800 - ((unsigned int)mFBWidth >> 1)) << 4)
          | ((ulong)((0x800 - ((unsigned int)mFBHeight >> 1)) << 4) << 32);
    gsPacket[11] = 0x18; // XYOFFSET_1
    gsPacket[12] = (ulong)((0x800 - ((unsigned int)mFBWidth >> 1)) << 4)
          | ((ulong)((0x800 - ((unsigned int)mFBHeight >> 1)) << 4) << 32);
    gsPacket[13] = 25; // XYOFFSET_2
    gsPacket[14] = 0;
    gsPacket[15] = 74; // FBA_1
    gsPacket[16] = 0;
    gsPacket[17] = 75; // FBA_2
    gsPacket[18] = ((ulong)0x80 << 32) | 0x80;
    gsPacket[19] = 59; // TEXA
    gsPacket[20] = 1;
    gsPacket[21] = 26; // PRMODECONT
    gsPacket[22] = 1;
    gsPacket[23] = 70; // COLCLAMP
    gsPacket[24] = (unsigned int)mDither;
    gsPacket[25] = 69; // DTHE
    gsPacket[26] = mDitherMatrix;
    gsPacket[27] = 68; // DIMX
    gsPacket[28] = 0;
    gsPacket[29] = 73; // PABE
    gsPacket[30] = 0;
    gsPacket[31] = 34; // SCANMSK
    gsPacket[32] = 0;
    gsPacket[33] = 0x3F; // TEXFLUSH
    gsPacket += 34;
    {
        // Brightness pass: sprite strips over the frame, 32 pixels wide.
        unsigned int tw = (unsigned int)mFBWidth;
        unsigned int th = (unsigned int)mFBHeight;
        int n = tw >> 5;
        int oy = 0x800 - (th >> 1);
        int x = (0x800 - (tw >> 1)) << 4;
        int y0 = oy << 4;
        int y1 = (th + oy) << 4;
        // GIFtag: 2n + 4 x A+D, EOP
        gsPacket[0] = (ulong)(n * 2 + 4) | 0x8000 | ((ulong)1 << 60);
        gsPacket[1] = 0xE;
        gsPacket[2] = 0x30000;
        gsPacket[3] = 71; // TEST_1
        gsPacket[4] = 6;
        gsPacket[5] = 0; // PRIM: sprite
        gsPacket[6] = (ulong)(mClearColour | 0x80000000) | ((ulong)kFloatOneBits << 32);
        gsPacket[7] = 1; // RGBAQ
        gsPacket += 8;
        for (; n != 0; n--) {
            gsPacket[0] = (ulong)x | ((ulong)y0 << 16);
            gsPacket[1] = 5; // XYZ2
            gsPacket[2] = (ulong)(x + 0x200) | ((ulong)y1 << 16);
            gsPacket[3] = 5; // XYZ2
            x += 0x200;
            gsPacket += 4;
        }
    }
    gsPacket[0] = 0x500AD;
    gsPacket[1] = 71; // TEST_1
    gsPacket += 2;
    // GIFtag (2 x A+D, EOP): SCISSOR_1/2 from the scissor rect
    gsPacket[0] = ((ulong)1 << 60) | 0x8000 | 2;
    gsPacket[1] = 0xE;
    gsPacket[2] = (ulong)mScissor[0]
         | ((ulong)(mScissor[0] + (mScissor[2] - 1)) << 16)
         | ((ulong)mScissor[1] << 32)
         | ((ulong)(mScissor[1] + (mScissor[3] - 1)) << 48);
    gsPacket[3] = 0x40;
    gsPacket[4] = (ulong)mScissor[0]
         | ((ulong)(mScissor[0] + (mScissor[2] - 1)) << 16)
         | ((ulong)mScissor[1] << 32)
         | ((ulong)(mScissor[1] + (mScissor[3] - 1)) << 48);
    gsPacket[5] = 65;
    gsPacket += 6;
    {
        unsigned int size = ((unsigned int)gsPacket & 0x0FFFFFFF) - (unsigned int)cPS2GraphicsMan::flipPacketBuffer;
#if EE_INLINE_ASM
        __asm__ __volatile__("sync.l"); // PORT: EE memory barrier before the DMA kick
#else
        PlatSyncMemory();
#endif /* EE_INLINE_ASM */
        dma_sendGifNormal((unsigned int)cPS2GraphicsMan::flipPacketBuffer, size >> 4, 6);
    }
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", uploadImageToDrawBuffer__15cPS2GraphicsManiiiii);
#ifdef SKIP_ASM
/**
 * Uploads an image from main memory into the current draw buffer at (@p destX, @p destY) and returns 1.
 *
 * Flushes the data cache and calls gs_uploadImage with the draw buffer (mCurrentFrameBufferPage << 5 blocks), mFBWidth
 * and mCurrentFBFormat. Nothing in the retail code references it.
 *
 * @param destX  destination x in pixels
 * @param destY  destination y in pixels
 * @param width  image width in pixels
 * @param height  image height in pixels
 * @param src  address of the pixels
 * @return 1
 */
int cPS2GraphicsMan::uploadImageToDrawBuffer(int destX, int destY, int width, int height, int src)
{
    FlushCache(0);
    gs_uploadImage(this, src, mCurrentFrameBufferPage << 5, width, height, mFBWidth, mCurrentFBFormat, destX, destY);
    return 1;
}
#endif
//100%
INCLUDE_ASM("render/ps2graphicsman", gs_uploadImage);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
// Uploads an image to GS memory: works out bytes per row from the pixel format, waits for DMA, then builds
// GIF/DMA packets in scratchpad in chunks of at most 0x7FFF0 bytes and kicks the transfer.

/**
 * Uploads an image to GS memory with GIF image transfers built in the scratchpad, in chunks of at most 0x7FFF0 bytes.
 *
 * Bytes per row come from @p psm (PSMCT32 4, PSMCT24 3, PSMCT16/16S 2, PSMT8 1, PSMT4 1/2; other formats give 0). Waits
 * for the GIF DMA channel, then writes at 0x70000000 per chunk: a DMA cnt tag, an A+D GIF tag with BITBLTBUF (@p dbp,
 * @p dbw / 64, @p psm), TRXPOS (@p dsax, @p dsay), TRXREG (@p w x rows), TEXFLUSH and TRXDIR 0, an IMAGE GIF tag, and a
 * DMA ref (or refe on the last chunk) to the rows of @p src. Kicks the chain with dma_sendGifChain(0x70000000, 6).
 * cPS2GraphicsMan::uploadImageToDrawBuffer calls it.
 *
 * @param src  address of the pixels
 * @param dbp  destination base pointer, in 256-byte blocks
 * @param w  width in pixels
 * @param height  height in pixels
 * @param dbw  destination buffer width in pixels
 * @param psm  GS pixel format of the data (eGSPixelStorage)
 * @param dsax  destination x
 * @param dsay  destination y
 */
extern "C" void gs_uploadImage(void* self, int src, int dbp, int w, int height, int dbw, int psm, int dsax, int dsay)
{
    int bpr = 0;
    ulong* packet = (ulong*)0x70000000;
    ulong bitbltbuf;
    int id = 3;

    switch (psm) {
    case kGS_PSMCT32:
        bpr = w << 2;
        break;
    case kGS_PSMCT24:
        bpr = w * 3;
        break;
    case kGS_PSMCT16:
    case kGS_PSMCT16S:
        bpr = w << 1;
        break;
    case kGS_PSMT8:
        bpr = w;
        break;
    case kGS_PSMT4:
        bpr = w >> 1;
        break;
    }

    while (*(volatile int*)0x1000A000 & 0x100) {
    }
    bitbltbuf = ((ulong)dbp << 32) | ((ulong)(dbw >> 6) << 48) | ((ulong)psm << 56);

    do {
        int rows;
        int qwc;
        ulong* dmaTag = packet + 16;
        rows = 0x7FFF0 / bpr;
        if (height < rows) {
            rows = height;
        }
        packet[0] = 0x10000007;
        packet[1] = 0;
        packet[2] = 0x1000000000000005;
        packet[3] = 0xE;
        packet[4] = bitbltbuf;
        packet[5] = 80;
        packet[6] = ((ulong)dsax << 32) | ((ulong)dsay << 48);
        packet[7] = 81;
        packet[9] = 82;
        packet[10] = 0;
        packet[11] = 0x3F;
        packet[12] = 0;
        packet[13] = 83;
        packet[8] = w | ((ulong)rows << 32);
        height -= rows;
        qwc = (bpr * rows) >> 4;
        packet[14] = qwc | 0x8000 | 0x0800000000000000;
        packet[15] = 0;
        ulong srcHi = (ulong)src << 32;
        *dmaTag = qwc | (height != 0 ? srcHi | ((ulong)id << 28) : srcHi);
        dsay += rows;
        packet[17] = 0;
        packet += 18;
        src += bpr * rows;
    } while (height != 0);

    dma_sendGifChain(0x70000000, 6);
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", clipLineSegment__15cPS2GraphicsManP9tBxVertexP8t4VectorPi);
#ifdef SKIP_ASM
/**
 * Clips the segment between two projected points to the guard band, moving the outside end(s) onto it, and returns
 * false when nothing is left.
 *
 * @p codes holds the two ends' clip codes from cPS2GraphicsMan::RenderLineStrip. For each plane crossed (far 0x20 and near 0x10 in w, then
 * y min 8 and max 4, then x min 2 and max 1, bounds from mClipMin / mClipMax) the end outside is moved to the crossing:
 * x, y, z and w of @p points are interpolated and s, t and the four colour ints of @p verts are interpolated with the
 * same fraction (for the w planes the fraction is corrected by the w ratio); that end's codes are recomputed, and it
 * returns false as soon as both ends are outside the same plane. cPS2GraphicsMan::RenderLineStrip calls it.
 *
 * @param verts  the two vertices (s, t, colour), updated in place
 * @param points  the two projected points, updated in place
 * @param codes  the two clip codes, updated in place
 * @return true when part of the segment is inside, false when it is all outside
 */
bool cPS2GraphicsMan::clipLineSegment(tBxVertex* verts, t4Vector* points, int* codes)
{
    int unionCodes = codes[0] | codes[1];

    if (unionCodes & 0x20) {
        float w0 = points[0].w;
        float plane = mClipMin.w;
        float frac = (w0 - plane) / (w0 - points[1].w);
        int k = (codes[0] & 0x20) == 0;
        float dx = frac * (points[0].x - points[1].x);
        float dy = frac * (points[0].y - points[1].y);
        float tv = frac * points[1].w / plane;
        points[k].x = points[0].x - dx;
        points[k].y = points[0].y - dy;
        points[k].z = mClipMin.z;
        points[k].w = mClipMin.w;
        verts[k].u = verts[0].u + tv * (verts[1].u - verts[0].u);
        verts[k].v = verts[0].v + tv * (verts[1].v - verts[0].v);
        *(int*)&((unsigned int*)&verts[k].r)[0] = (int)((float)((unsigned int*)&verts[0].r)[0] + tv * (float)(((unsigned int*)&verts[1].r)[0] - ((unsigned int*)&verts[0].r)[0]));
        *(int*)&((unsigned int*)&verts[k].r)[1] = (int)((float)((unsigned int*)&verts[0].r)[1] + tv * (float)(((unsigned int*)&verts[1].r)[1] - ((unsigned int*)&verts[0].r)[1]));
        *(int*)&((unsigned int*)&verts[k].r)[2] = (int)((float)((unsigned int*)&verts[0].r)[2] + tv * (float)(((unsigned int*)&verts[1].r)[2] - ((unsigned int*)&verts[0].r)[2]));
        *(int*)&((unsigned int*)&verts[k].r)[3] = (int)((float)((unsigned int*)&verts[0].r)[3] + tv * (float)(((unsigned int*)&verts[1].r)[3] - ((unsigned int*)&verts[0].r)[3]));
        codes[k] = 0;
        if (points[k].x < mClipMin.x) codes[k] |= 2;
        if (points[k].x > mClipMax.x) codes[k] |= 1;
        if (points[k].y < mClipMin.y) codes[k] |= 8;
        if (points[k].y > mClipMax.y) codes[k] |= 4;
        if (codes[0] & codes[1]) return false;
        unionCodes = codes[0] | codes[1];
    }
    if (unionCodes & 0x10) {
        float w0 = points[0].w;
        float plane = mClipMax.w;
        float frac = (w0 - plane) / (w0 - points[1].w);
        int k = (codes[0] & 0x10) == 0;
        float dx = frac * (points[0].x - points[1].x);
        float dy = frac * (points[0].y - points[1].y);
        float tv = frac * points[1].w / plane;
        points[k].x = points[0].x - dx;
        points[k].y = points[0].y - dy;
        points[k].z = mClipMax.z;
        points[k].w = mClipMax.w;
        verts[k].u = verts[0].u + tv * (verts[1].u - verts[0].u);
        verts[k].v = verts[0].v + tv * (verts[1].v - verts[0].v);
        *(int*)&((unsigned int*)&verts[k].r)[0] = (int)((float)((unsigned int*)&verts[0].r)[0] + tv * (float)(((unsigned int*)&verts[1].r)[0] - ((unsigned int*)&verts[0].r)[0]));
        *(int*)&((unsigned int*)&verts[k].r)[1] = (int)((float)((unsigned int*)&verts[0].r)[1] + tv * (float)(((unsigned int*)&verts[1].r)[1] - ((unsigned int*)&verts[0].r)[1]));
        *(int*)&((unsigned int*)&verts[k].r)[2] = (int)((float)((unsigned int*)&verts[0].r)[2] + tv * (float)(((unsigned int*)&verts[1].r)[2] - ((unsigned int*)&verts[0].r)[2]));
        *(int*)&((unsigned int*)&verts[k].r)[3] = (int)((float)((unsigned int*)&verts[0].r)[3] + tv * (float)(((unsigned int*)&verts[1].r)[3] - ((unsigned int*)&verts[0].r)[3]));
        codes[k] = 0;
        if (points[k].x < mClipMin.x) codes[k] |= 2;
        if (points[k].x > mClipMax.x) codes[k] |= 1;
        if (points[k].y < mClipMin.y) codes[k] |= 8;
        if (points[k].y > mClipMax.y) codes[k] |= 4;
        if (codes[0] & codes[1]) return false;
        unionCodes = codes[0] | codes[1];
    }
    if (unionCodes & 8) {
        float frac = (points[0].y - mClipMin.y) / (points[0].y - points[1].y);
        int k = (codes[0] & 8) == 0;
        float dx = frac * (points[0].x - points[1].x);
        float dz = frac * (points[0].z - points[1].z);
        float dw = frac * (points[0].w - points[1].w);
        points[k].x = points[0].x - dx;
        points[k].y = mClipMin.y;
        points[k].z = points[0].z - dz;
        points[k].w = points[0].w - dw;
        verts[k].u = verts[0].u + frac * (verts[1].u - verts[0].u);
        verts[k].v = verts[0].v + frac * (verts[1].v - verts[0].v);
        *(int*)&((unsigned int*)&verts[k].r)[0] = (int)((float)((unsigned int*)&verts[0].r)[0] + frac * (float)(((unsigned int*)&verts[1].r)[0] - ((unsigned int*)&verts[0].r)[0]));
        *(int*)&((unsigned int*)&verts[k].r)[1] = (int)((float)((unsigned int*)&verts[0].r)[1] + frac * (float)(((unsigned int*)&verts[1].r)[1] - ((unsigned int*)&verts[0].r)[1]));
        *(int*)&((unsigned int*)&verts[k].r)[2] = (int)((float)((unsigned int*)&verts[0].r)[2] + frac * (float)(((unsigned int*)&verts[1].r)[2] - ((unsigned int*)&verts[0].r)[2]));
        *(int*)&((unsigned int*)&verts[k].r)[3] = (int)((float)((unsigned int*)&verts[0].r)[3] + frac * (float)(((unsigned int*)&verts[1].r)[3] - ((unsigned int*)&verts[0].r)[3]));
        codes[k] = 0;
        if (points[k].x < mClipMin.x) codes[k] |= 2;
        if (points[k].x > mClipMax.x) codes[k] |= 1;
        if (codes[0] & codes[1]) return false;
        unionCodes = codes[0] | codes[1];
    }
    if (unionCodes & 4) {
        float frac = (points[0].y - mClipMax.y) / (points[0].y - points[1].y);
        int k = (codes[0] & 4) == 0;
        float dx = frac * (points[0].x - points[1].x);
        float dz = frac * (points[0].z - points[1].z);
        float dw = frac * (points[0].w - points[1].w);
        points[k].x = points[0].x - dx;
        points[k].y = mClipMax.y;
        points[k].z = points[0].z - dz;
        points[k].w = points[0].w - dw;
        verts[k].u = verts[0].u + frac * (verts[1].u - verts[0].u);
        verts[k].v = verts[0].v + frac * (verts[1].v - verts[0].v);
        *(int*)&((unsigned int*)&verts[k].r)[0] = (int)((float)((unsigned int*)&verts[0].r)[0] + frac * (float)(((unsigned int*)&verts[1].r)[0] - ((unsigned int*)&verts[0].r)[0]));
        *(int*)&((unsigned int*)&verts[k].r)[1] = (int)((float)((unsigned int*)&verts[0].r)[1] + frac * (float)(((unsigned int*)&verts[1].r)[1] - ((unsigned int*)&verts[0].r)[1]));
        *(int*)&((unsigned int*)&verts[k].r)[2] = (int)((float)((unsigned int*)&verts[0].r)[2] + frac * (float)(((unsigned int*)&verts[1].r)[2] - ((unsigned int*)&verts[0].r)[2]));
        *(int*)&((unsigned int*)&verts[k].r)[3] = (int)((float)((unsigned int*)&verts[0].r)[3] + frac * (float)(((unsigned int*)&verts[1].r)[3] - ((unsigned int*)&verts[0].r)[3]));
        codes[k] = 0;
        if (points[k].x < mClipMin.x) codes[k] |= 2;
        if (points[k].x > mClipMax.x) codes[k] |= 1;
        if (codes[0] & codes[1]) return false;
        unionCodes = codes[0] | codes[1];
    }
    if (unionCodes & 2) {
        float plane = mClipMin.x;
        float frac = (points[0].x - plane) / (points[0].x - points[1].x);
        int k = (codes[0] & 2) == 0;
        float dy = frac * (points[0].y - points[1].y);
        float dz = frac * (points[0].z - points[1].z);
        float dw = frac * (points[0].w - points[1].w);
        points[k].x = plane;
        points[k].y = points[0].y - dy;
        points[k].z = points[0].z - dz;
        points[k].w = points[0].w - dw;
        verts[k].u = verts[0].u + frac * (verts[1].u - verts[0].u);
        verts[k].v = verts[0].v + frac * (verts[1].v - verts[0].v);
        *(int*)&((unsigned int*)&verts[k].r)[0] = (int)((float)((unsigned int*)&verts[0].r)[0] + frac * (float)(((unsigned int*)&verts[1].r)[0] - ((unsigned int*)&verts[0].r)[0]));
        *(int*)&((unsigned int*)&verts[k].r)[1] = (int)((float)((unsigned int*)&verts[0].r)[1] + frac * (float)(((unsigned int*)&verts[1].r)[1] - ((unsigned int*)&verts[0].r)[1]));
        *(int*)&((unsigned int*)&verts[k].r)[2] = (int)((float)((unsigned int*)&verts[0].r)[2] + frac * (float)(((unsigned int*)&verts[1].r)[2] - ((unsigned int*)&verts[0].r)[2]));
        *(int*)&((unsigned int*)&verts[k].r)[3] = (int)((float)((unsigned int*)&verts[0].r)[3] + frac * (float)(((unsigned int*)&verts[1].r)[3] - ((unsigned int*)&verts[0].r)[3]));
        codes[k] = 0;
    }
    if (unionCodes & 1) {
        float plane = mClipMax.x;
        float frac = (points[0].x - plane) / (points[0].x - points[1].x);
        int k = (codes[0] & 1) == 0;
        float dy = frac * (points[0].y - points[1].y);
        float dz = frac * (points[0].z - points[1].z);
        float dw = frac * (points[0].w - points[1].w);
        points[k].x = plane;
        points[k].y = points[0].y - dy;
        points[k].z = points[0].z - dz;
        points[k].w = points[0].w - dw;
        verts[k].u = verts[0].u + frac * (verts[1].u - verts[0].u);
        verts[k].v = verts[0].v + frac * (verts[1].v - verts[0].v);
        *(int*)&((unsigned int*)&verts[k].r)[0] = (int)((float)((unsigned int*)&verts[0].r)[0] + frac * (float)(((unsigned int*)&verts[1].r)[0] - ((unsigned int*)&verts[0].r)[0]));
        *(int*)&((unsigned int*)&verts[k].r)[1] = (int)((float)((unsigned int*)&verts[0].r)[1] + frac * (float)(((unsigned int*)&verts[1].r)[1] - ((unsigned int*)&verts[0].r)[1]));
        *(int*)&((unsigned int*)&verts[k].r)[2] = (int)((float)((unsigned int*)&verts[0].r)[2] + frac * (float)(((unsigned int*)&verts[1].r)[2] - ((unsigned int*)&verts[0].r)[2]));
        *(int*)&((unsigned int*)&verts[k].r)[3] = (int)((float)((unsigned int*)&verts[0].r)[3] + frac * (float)(((unsigned int*)&verts[1].r)[3] - ((unsigned int*)&verts[0].r)[3]));
        codes[k] = 0;
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", lineStripPacket_open);
#ifdef SKIP_ASM
/**
 * Starts a packet builder that writes at the packet cursor *@p src: stores @p src, the cursor as an
 * uncached-accelerated address (| 0x30000000), and no packet and no open strip.
 *
 * cPS2GraphicsMan::RenderLineStrip opens one on mVifCursor; lineStripPacket_close closes it.
 *
 * @param src  where the packet cursor lives (mVifCursor)
 * @return the builder
 */
extern "C" void* lineStripPacket_open(void* self, unsigned int* src)
{
    *(unsigned int**)((char*)self + 0x0) = src;
    *(unsigned int*)((char*)self + 0x4) = *src | 0x30000000;
    *(int*)((char*)self + 0x8) = 0;
    *(int*)((char*)self + 0xC) = 0;
    return self;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", lineStripPacket_closeStrip);
#ifdef SKIP_ASM
/**
 * Closes the builder's open line strip: pads it to a quadword and fills in its two GIF tags.
 *
 * When the vertex count (+0x10) is odd one 64-bit zero is appended. At the strip's reserved slot (+0xC) it writes a
 * REGLIST tag for PRIM with value 0x4A (Gouraud, alpha-blended line strip) and a REGLIST tag of count loops of RGBAQ,
 * ST, XYZ2 with EOP, then advances the slot past them. lineStripPacket_beginStrip and lineStripPacket_close call it.
 */
// PORT: 64-bit `ulong` packet words.
extern "C" void lineStripPacket_closeStrip(void* self)
{
    if (*(int*)((char*)self + 0x10) & 1) {
        *(*(ulong**)((char*)self + 0x4))++ = 0;
    }
    *(ulong*)(*(char**)((char*)self + 0xC) + 0x0) = ((ulong)0x14000000 << 32) | 1;
    *(ulong*)(*(char**)((char*)self + 0xC) + 0x8) = 0;
    *(ulong*)(*(char**)((char*)self + 0xC) + 0x10) = 74;
    *(ulong*)(*(char**)((char*)self + 0xC) + 0x18) = 0;
    *(ulong*)(*(char**)((char*)self + 0xC) + 0x20) =
        (*(int*)((char*)self + 0x10) | 0x8000) | ((ulong)53248 << 46);
    *(ulong*)(*(char**)((char*)self + 0xC) + 0x28) = 1313;
    *(char**)((char*)self + 0xC) += 0x30;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", lineStripPacket_close);
#ifdef SKIP_ASM
struct sPtRS_4E50 {
    int m_bitGroups[4];             // 0x00 [O] sDrawState::m_bitGroups (the draw state's bit words); [U] word 2
                                    //      bits 0..4 = key
    short tex;
    short pad;
};

struct sPtEnt_4E50 {
    sPtRS_4E50 rs;                  // 0x00
    unsigned int buf;               // 0x14
    unsigned int next;              // 0x18
    short key;                      // 0x1C
    short flag;                     // 0x1E
    char pad_0x20[0x60];
};

struct sPtGfx_4E50 {
    char pad_0x0[0xE84];
    sPtRS_4E50* top;                // 0xE84
    char pad_0xE88[0x18F0 - 0xE88];
    cPS2DeferManager* ring;         // 0x18F0
};

struct sPktBuilder_4E50 {
    unsigned int* where;            // 0x0
    unsigned int cur;               // 0x4 (uncached)
    unsigned int start;             // 0x8 (uncached)
    int open;                       // 0xC
};

extern sPtGfx_4E50* cGraphicsMan_TheGraphicsMan_4E50 __asm__("cGraphicsMan_TheGraphicsMan");

/**
 * Closes a packet builder: finishes its packet and queues it on the defer manager, then frees the builder when bit 0 of
 * @p flags is set.
 *
 * When a packet was started (+0x8): closes the open strip (lineStripPacket_closeStrip), writes a DMA cnt tag and a VIF DIRECT code
 * covering the packet at its start, and, while the defer manager (mpDeferMan) holds fewer than 2600 entries, adds a
 * 0x80-byte entry with a copy of *m_pCurrentDrawState (its low 5 bits of word +0x8 set from the defer manager's scissor
 * index mActivePortIndex), the packet's start and end (physical addresses), the manager's view index
 * (mActiveViewIndex) and flag 0. It then moves the cursor one quadword on and writes it back to the cursor it was
 * opened on. cPS2GraphicsMan::RenderLineStrip calls it with 2.
 *
 * @param flags  bit 0: delete the builder afterwards
 */
// PORT: uncached (0x30000000) pointers held in int; 64-bit GS words are `ulong`.
extern "C" void lineStripPacket_close(sPktBuilder_4E50* self, int flags)
{
    if (self->start != 0) {
        if (self->open != 0)
            lineStripPacket_closeStrip(self);
        ulong* tagWords = (ulong*)self->start;
        int qwc = ((ulong*)self->cur - tagWords) / 2;
        tagWords[0] = (qwc - 1) | 0x10000000;
        ((ulong*)self->start)[1] = 0;
        ((ulong*)self->start)[2] = 0;
        unsigned int n = qwc;
        ((ulong*)self->start)[3] = (ulong)((n - 2) | 0x50000000) << 32;
        unsigned int buf = self->start & 0x0FFFFFFF;
        unsigned int next = self->cur & 0x0FFFFFFF;
        self->cur = next;
        self->start = buf;
        sPtGfx_4E50* graphicsMan = cGraphicsMan_TheGraphicsMan_4E50;
        cPS2DeferManager* ring = graphicsMan->ring;
        sPtRS_4E50* rs = graphicsMan->top;
        if (ring->mNumSubmitDMA < 2600) {
            rs->m_bitGroups[2] = (rs->m_bitGroups[2] & ~0x1F) | (ring->mActivePortIndex & 0x1F);
            int key = ring->mActiveViewIndex;
            sPtEnt_4E50* deferEntry = (sPtEnt_4E50*)((ring->mNumSubmitDMA++ << 7)
                + ((unsigned int)ring->mSubmits | 0x30000000));
            deferEntry->rs = *rs;
            deferEntry->buf = buf;
            deferEntry->next = next;
            deferEntry->key = key;
            deferEntry->flag = 0;
        }
        self->cur += 0x10;
        *self->where = self->cur;
    }
    if (flags & 1)
        operator_delete((int*)self);
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", lineStripPacket_addVertex);
#ifdef SKIP_ASM
// The line-strip packet builder (lineStripPacket_close's sPktBuilder_4E50 names the same words; names ours, from use).
struct sPartGsCtx {
    int where;           // 0x0 [U] where lineStripPacket_close stores the final cursor
    ulong* p;            // 0x4
    int packetStart;     // 0x8 [U] the packet's DMA / VIF header, 0 before the first strip
    int stripTags;       // 0xC [U] the open strip's tags, 0 when none is open
    int count;           // 0x10
};

struct sPartGsVtx {
    float s;             // 0x0
    float t;             // 0x4
    int field_0x8;
    int field_0xc;
    unsigned int r;      // 0x10
    unsigned int g;      // 0x14
    unsigned int b;      // 0x18
    unsigned int a;      // 0x1c
};

struct sPartGsPos {
    float x, y, z, q;
};

/**
 * Appends one vertex to the open line strip: RGBAQ, ST and XYZ2, and counts it.
 *
 * RGBAQ takes the vertex's r, g, b, a and Q = @p pos's q; ST = (s * q, t * q); XYZ2 = (int x, int y, int (z * q)).
 * cPS2GraphicsMan::RenderLineStrip and lineStripPacket_beginStrip call it.
 *
 * @param ctx  the packet builder
 * @param vtx  the vertex (s, t, colour)
 * @param pos  the projected position (x, y, z and q = 1 / w)
 */
// PORT: 64-bit `ulong` GS packet words; float bits reinterpreted via *(int*)&f.
extern "C" void lineStripPacket_addVertex(sPartGsCtx* ctx, sPartGsVtx* vtx, sPartGsPos* pos)
{
    ctx->p[0] = (ulong)vtx->r | ((ulong)vtx->g << 8) | ((ulong)vtx->b << 16) | ((ulong)vtx->a << 24)
              | ((ulong)*(int*)&pos->q << 32);
    union { float f; int i; } us, ut;
    us.f = vtx->s * pos->q;
    ut.f = vtx->t * pos->q;
    ctx->p[1] = (ulong)us.i | ((ulong)ut.i << 32);
    ctx->p[2] = (ulong)(int)pos->x | ((ulong)(int)pos->y << 16) | ((ulong)(int)(pos->z * pos->q) << 32);
    ctx->p += 3;
    ctx->count++;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("render/ps2graphicsman", lineStripPacket_beginStrip);
#ifdef SKIP_ASM
/**
 * Starts a new line strip in the packet builder at the given vertex.
 *
 * When the builder has no packet yet, reserves two quadwords for its DMA and VIF header (+0x8); otherwise closes the
 * open strip (lineStripPacket_closeStrip). Reserves three quadwords for the new strip's tags (+0xC), resets the vertex count and
 * appends the vertex with lineStripPacket_addVertex. cPS2GraphicsMan::RenderLineStrip calls it.
 *
 * @param ctx  the packet builder
 * @param stripVertex  the first vertex (s, t, colour)
 * @param pos  its projected position
 */
// PORT: packet pointers held in int fields (packetStart / stripTags).
extern "C" void lineStripPacket_beginStrip(sPartGsCtx* ctx, sPartGsVtx* stripVertex, sPartGsPos* pos)
{
    if (ctx->packetStart == 0) {
        ulong* packetStart = ctx->p;
        ctx->packetStart = (int)packetStart;
        ctx->p = packetStart + 4;
    } else if (ctx->stripTags != 0) {
        lineStripPacket_closeStrip(ctx);
    }
    ulong* stripTags = ctx->p;
    ctx->count = 0;
    ctx->stripTags = (int)stripTags;
    ctx->p = stripTags + 6;
    lineStripPacket_addVertex(ctx, stripVertex, pos);
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", __12cPS2GridMeshiiP15cPS2GraphicsManUi);
#ifdef SKIP_ASM
// PORT: operator_new__FUi really takes (size, tag, flags, d); bound by asm label
extern "C" int cPS2GridMesh_splitIntoBatches(void* self, int rows, int pitch);


/**
 * Constructs a grid mesh of @p w x @p gridHeight vertices drawn as h - 1 strips, with two vertex buffers to update and draw in
 * turn.
 *
 * g++ sets the vtable cPS2GridMesh_vtbl; the body sets the size (+0x190, +0x192), the strip count (+0x1BC = h - 1), the vertices per strip
 * (+0x1C0 = 2w), @p graphicsMan (+0x1C4), the range 20000 (+0x194) and the position scale 32767 / 20000 (+0x198). cPS2GridMesh_splitIntoBatches
 * gives one buffer's packet size; one allocation tagged "GridMeshMem" with @p allocFlags (+0x19C) holds the two buffers
 * (+0x1AC, +0x1B0) and two strip tables of 16 bytes per strip (+0x1B4, +0x1B8). On success it sets the OK flag +0x1C8
 * to 1, lays out each buffer's packets with layOutPackets, clears the updated flag (+0x1A4) and sets the buffer index
 * (+0x1A0) to -1; when the allocation fails the OK flag is 0. cPS2GraphicsMan::CreateGridMesh calls it on a 460-byte
 * block tagged "cPS2GridMesh".
 *
 * @param w  vertices per row
 * @param gridHeight  number of rows of vertices
 * @param graphicsMan  the graphics manager that draws it
 * @param allocFlags  memory flags for the buffer allocation
 */
cPS2GridMesh::cPS2GridMesh(int w, int gridHeight, cPS2GraphicsMan* graphicsMan, unsigned int allocFlags)
{
    int pitch = w * 2;
    int rows = gridHeight - 1;
    m_iNumStrip = rows;
    m_iStripLen = pitch;
    m_pGfxMan = graphicsMan;
    mScale = 20000.0f;
    mPosToShort = 1.63835f;
    m_iWidth = w;
    m_iHeight = gridHeight;
    int size = cPS2GridMesh_splitIntoBatches(this, rows, pitch);
    char* buf = (char*)operator_new(size * 2 + (m_iNumStrip << 5), "GridMeshMem", allocFlags, 0);
    m_pMem = buf;
    if (buf == 0) {
        mbOK = 0;
    } else {
        char* bufCursor = buf + size;
        int rowCount = m_iNumStrip;
        mPacketBuffer[1] = bufCursor;
        bufCursor += size;
        mStripTable[0] = (tGridMeshStrip*)bufCursor;
        mbOK = 1;
        bufCursor += rowCount * 16;
        mStripTable[1] = (tGridMeshStrip*)bufCursor;
        mPacketBuffer[0] = buf;
        layOutPackets(rowCount, m_iStripLen, mStripTable[0], buf);
        layOutPackets(m_iNumStrip, m_iStripLen, mStripTable[1], mPacketBuffer[1]);
        m_bUpdate = 0;
        mScreenBuffer = -1;
    }
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", _$_9cGridMesh);
#ifdef SKIP_ASM
/**
 * Destroys a grid mesh's base part. The inline cGarbageMan destructor stores the base vtable cGarbageMan_vtbl (+0x4;
 * g++ drops this class's own store under it) and g++ frees the object when bit 0 of its flags is set.
 *
 * Slot 1 of the abstract grid-mesh vtable (whose other slots are pure virtual, apart from cGridMesh::SetScale);
 * the cPS2GridMesh destructor calls it.
 */
cGridMesh::~cGridMesh()
{
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("render/ps2graphicsman", _$_12cPS2GridMesh);
#ifdef SKIP_ASM
/**
 * Destroys a grid mesh: g++ stores its vtable cPS2GridMesh_vtbl; it frees its buffer (m_pMem, cMemMan_free) when it
 * has one; then g++ runs the base destructor (~cGridMesh) with the same flags.
 *
 * Slot 1 of the grid-mesh vtable cPS2GridMesh_vtbl.
 */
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
extern "C" void storePosition__12cPS2GridMeshPsiP8t3Vector(cPS2GridMesh* self, short* out, int i, t3Vector* v);

/**
 * Updates the mesh's vertex positions: writes them into the strips of the buffer not in use and marks the mesh updated.
 *
 * For each strip i (the rows of vertices i and i + 1) of the strip table mStripTable picked by the buffer index
 * (mScreenBuffer; the other buffer), stores the positions of row i and row i + 1 alternately with cPS2GridMesh::storePosition (scaled
 * to shorts). Sets the updated flag m_bUpdate, so the next render swaps buffers. Slot 3 of the grid-mesh vtable
 * cPS2GridMesh_vtbl.
 *
 * @param verts  the grid positions, row by row (x, y, z floats)
 */
void cPS2GridMesh::Update(t3Vector* verts)
{
    int idx = mScreenBuffer == 0;
    for (int i = 0; i < m_iNumStrip; i++) {
        int w = m_iWidth;
        tGridMeshStrip* row = &mStripTable[idx][i];
        int base = i * w;
        int next = base + w;
        int k = 0;
        int j = 0;
        if (j < m_iWidth) {
            t3Vector* lowerVert = &verts[next];
            t3Vector* upperVert = &verts[base];
            do {
                this->storePosition(row->mPositions, k, upperVert);
                this->storePosition(row->mPositions, k + 1, lowerVert);
                k += 2;
                upperVert++;
                lowerVert++;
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
/**
 * Updates the mesh's texture coordinates: writes them into the strips of the buffer not in use and marks the mesh
 * updated.
 *
 * For each strip i, picked as in cPS2GridMesh::Update, stores the u, v of row i and row i + 1 alternately with cPS2GridMesh::storeUV
 * (fixed point, 4096 = 1.0). Sets the updated flag m_bUpdate. Slot 4 of the grid-mesh vtable cPS2GridMesh_vtbl.
 *
 * @param uvs  the grid texture coordinates, row by row (u, v floats)
 */
void cPS2GridMesh::Update(t2Vector* uvs)
{
    int idx = mScreenBuffer == 0;
    for (int i = 0; i < m_iNumStrip; i++) {
        int w = m_iWidth;
        tGridMeshStrip* row = &mStripTable[idx][i];
        int base = i * w;
        int next = base + w;
        int k = 0;
        int j = 0;
        if (j < m_iWidth) {
            // PORT: pointers in int (retail adds the offset first; &uvs[next] adds uvs first).
            t2Vector* lowerUv = (t2Vector*)((next << 3) + (int)uvs);
            t2Vector* upperUv = (t2Vector*)((base << 3) + (int)uvs);
            do {
                storeUV(row->mUVs, k, (float*)upperUv);
                storeUV(row->mUVs, k + 1, (float*)lowerUv);
                k += 2;
                upperUv++;
                lowerUv++;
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
/**
 * Updates the mesh's vertex positions and colours: writes them into the strips of the buffer not in use and marks the
 * mesh updated.
 *
 * For each strip i, picked as in cPS2GridMesh::Update, stores the colour (cPS2GridMesh::storeColour, 16-bit) and
 * position (cPS2GridMesh::storePosition) of row i and row i + 1 alternately. Sets the updated flag m_bUpdate. Slot 5 of
 * the grid-mesh vtable cPS2GridMesh_vtbl.
 *
 * @param pos  the grid positions, row by row (x, y, z floats)
 * @param col  the grid colours, row by row (a, r, g, b floats, 0..1)
 */
void cPS2GridMesh::Update(t3Vector* pos, tARGB* col)
{
    int back = mScreenBuffer == 0;
    for (int i = 0; i < m_iNumStrip; i++) {
        tGridMeshStrip* strip = &mStripTable[back][i];
        int n = m_iWidth;
        int rowStart = i * n;
        int nextRowStart = rowStart + n;
        int k = 0;
        int j = 0;
        if (j < m_iWidth) {
            t3Vector* nextPos = &pos[nextRowStart];
            t3Vector* curPos = &pos[rowStart];
            tARGB* nextCol = (tARGB*)((nextRowStart << 4) + (int)col);  // PORT: pointer in int
            tARGB* curCol = (tARGB*)((rowStart << 4) + (int)col);  // PORT: pointer in int
            do {
                this->storeColour(strip->mColours, k, ((float*)&curCol->A));
                this->storePosition(strip->mPositions, k, (t3Vector*)curPos);
                this->storeColour(strip->mColours, k + 1, ((float*)&nextCol->A));
                this->storePosition(strip->mPositions, k + 1, (t3Vector*)nextPos);
                k += 2;
                curPos++;
                curCol++;
                nextPos++;
                nextCol++;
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

extern "C" void cPS2GridMesh_storePosition_vt(void* self, void* dst, int idx, float* src) __asm__("storePosition__12cPS2GridMeshPsiP8t3Vector");


/**
 * Updates the mesh's positions, colours and texture coordinates; on the first call fills both buffers.
 *
 * When the buffer index (mScreenBuffer) is still -1 it becomes 0 and the call counts as the first. For each strip of
 * the buffer not in use it stores, for row i and row i + 1 alternately, the uv (cPS2GridMesh::storeUV), colour (cPS2GridMesh::storeColour)
 * and position (cPS2GridMesh::storePosition); on the first call it then fills buffer 0's strips the same way. Sets the updated flag
 * m_bUpdate. Slot 6 of the grid-mesh vtable cPS2GridMesh_vtbl.
 *
 * @param verts  the grid positions, row by row (x, y, z floats)
 * @param colors  the grid colours, row by row (a, r, g, b floats, 0..1)
 * @param uvs  the grid texture coordinates, row by row (u, v floats)
 */
void cPS2GridMesh::Update(float* verts, float* colors, float* uvs)
{
    int first = 0;
    if (mScreenBuffer < 0) {
        mScreenBuffer = 0;
        first = 1;
    }
    int z = mScreenBuffer == 0;
    int rowIndex;
    for (rowIndex = 0; rowIndex < m_iNumStrip; rowIndex++) {
        tGridMeshStrip* strip = &mStripTable[z][rowIndex];
        int topIdx = rowIndex * m_iWidth;
        int bottomIdx = topIdx + m_iWidth;
        int idx = 0;
        for (int col = 0; col < m_iWidth; col++) {
            storeUV(strip->mUVs, idx, uvs + topIdx * 2);
            storeColour(strip->mColours, idx, colors + topIdx * 4);
            cPS2GridMesh_storePosition_vt(this, strip->mPositions, idx, verts + topIdx * 3);
            storeUV(strip->mUVs, idx + 1, uvs + bottomIdx * 2);
            storeColour(strip->mColours, idx + 1, colors + bottomIdx * 4);
            cPS2GridMesh_storePosition_vt(this, strip->mPositions, idx + 1, verts + bottomIdx * 3);
            idx += 2;
            topIdx++;
            bottomIdx++;
        }
    }
    // First update: fill the other buffer too. The binary has a second copy of the loop sharing the
    // row counter (one spill slot) and indexing rows[z] with z reset to 0, so it is written out here.
    if (first) {
        z = 0;
        for (rowIndex = 0; rowIndex < m_iNumStrip; rowIndex++) {
            tGridMeshStrip* strip = &mStripTable[z][rowIndex];
            int topIdx = rowIndex * m_iWidth;
            int bottomIdx = topIdx + m_iWidth;
            int idx = 0;
            for (int col = 0; col < m_iWidth; col++) {
                storeUV(strip->mUVs, idx, uvs + topIdx * 2);
                storeColour(strip->mColours, idx, colors + topIdx * 4);
                cPS2GridMesh_storePosition_vt(this, strip->mPositions, idx, verts + topIdx * 3);
                storeUV(strip->mUVs, idx + 1, uvs + bottomIdx * 2);
                storeColour(strip->mColours, idx + 1, colors + bottomIdx * 4);
                cPS2GridMesh_storePosition_vt(this, strip->mPositions, idx + 1, verts + bottomIdx * 3);
                idx += 2;
                topIdx++;
                bottomIdx++;
            }
        }
    }
    m_bUpdate = 1;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", storePosition__12cPS2GridMeshPsiP8t3Vector);
#ifdef SKIP_ASM
/**
 * Stores vertex @p i of a strip as three shorts: @p src's x, y and z times the mesh's position scale (+0x198, 32767 /
 * range).
 *
 * The grid-mesh updates (cPS2GridMesh::Update, cPS2GridMesh::Update, cPS2GridMesh::Update) call it.
 *
 * @param out  the strip's position array (3 shorts per vertex)
 * @param i  the vertex index within the strip
 * @param src  the position
 */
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
static inline float partClampf(float x, float lo, float hi)
{
    if (x >= lo) {
        return MinOf(x, hi);
    }
    return lo;
}

/**
 * Stores vertex @p idx's colour as a 16-bit value: 5 bits each of red, green and blue and a 1-bit alpha.
 *
 * Each channel of @p colour is clamped to 0..1, times 32, capped at 31; alpha is 1 when its 0..1 value times 32 is at
 * least 1. The grid-mesh colour updates (cPS2GridMesh::Update, cPS2GridMesh::Update) call it.
 *
 * @param buf  the strip's colour array
 * @param idx  the vertex index within the strip
 * @param colour  the colour as a, r, g, b floats
 */
void cPS2GridMesh::storeColour(unsigned short* buf, int idx, const float* colour)
{
    unsigned char red = (int)(partClampf(colour[1], 0.0f, 1.0f) * 32.0f);
    unsigned char green = (int)(partClampf(colour[2], 0.0f, 1.0f) * 32.0f);
    unsigned char blue = (int)(partClampf(colour[3], 0.0f, 1.0f) * 32.0f);
    unsigned char alpha = (int)(partClampf(colour[0], 0.0f, 1.0f) * 32.0f);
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
/**
 * Stores vertex @p idx's texture coordinates as two shorts: @p src's u and v times 4096.
 *
 * The grid-mesh uv updates (cPS2GridMesh::Update, cPS2GridMesh::Update) call it.
 *
 * @param dst  the strip's uv array
 * @param idx  the vertex index within the strip
 * @param src  the u, v floats
 */
void cPS2GridMesh::storeUV(sShortUV* dst, int idx, float* src)
{
    dst[idx].u = (short)(src[0] * 4096.0f);
    dst[idx].v = (short)(src[1] * 4096.0f);
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", Render__12cPS2GridMeshPC8t4MatrixPC20tMaterialBlockRecordT1);
#ifdef SKIP_ASM
/**
 * Draws the mesh with a material's texture: calls the texture-id Render (virtual slot 8, cPS2GridMesh::Render) with
 * @p meshMatrix, the texture
 * id of @p materialBlock's first material (m_sTexture) and @p texMatrix.
 *
 * Slot 7 of the grid-mesh vtable cPS2GridMesh_vtbl.
 *
 * @param meshMatrix  the object matrix
 * @param materialBlock  the material list (On Tour const tMaterialBlockRecord* material)
 * @param texMatrix  passed on as cPS2GridMesh::Render's last argument (a texture matrix, or 0)
 */
void cPS2GridMesh::Render(const t4Matrix* meshMatrix, const tMaterialBlockRecord* materialBlock,
                          const t4Matrix* texMatrix)
{
    Render(meshMatrix, materialBlock->GetMaterialRecordList()[0]->m_sTexture, texMatrix);
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", Render__12cPS2GridMeshPC8t4MatrixiT1);
#ifdef SKIP_ASM
struct sMat_5C10 {
    float m[4][4];
    sMat_5C10() {}
    sMat_5C10(const sMat_5C10& s)
    {
        Mat4CopyVolatile(this, &s);
    }
} __attribute__((aligned(16)));


// PORT: PS2-only VU0 inline asm (scale the rows of a 4x4 matrix by a vector).
static inline sMat_5C10 ScaleMat_5C10(const sMat_5C10& m, const t4Vector& v)
{
#if EE_INLINE_ASM
    sMat_5C10 d;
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
        : "r"(&d), "r"(&m), "r"(&v)
        : "memory");
    return d;
#else
    sMat_5C10 d;
    sMat_5C10 result;
    result.m[0][0] = m.m[0][0] * v.x;
    result.m[0][1] = m.m[0][1] * v.x;
    result.m[0][2] = m.m[0][2] * v.x;
    result.m[0][3] = m.m[0][3] * v.x;
    result.m[1][0] = m.m[1][0] * v.y;
    result.m[1][1] = m.m[1][1] * v.y;
    result.m[1][2] = m.m[1][2] * v.y;
    result.m[1][3] = m.m[1][3] * v.y;
    result.m[2][0] = m.m[2][0] * v.z;
    result.m[2][1] = m.m[2][1] * v.z;
    result.m[2][2] = m.m[2][2] * v.z;
    result.m[2][3] = m.m[2][3] * v.z;
    result.m[3][0] = m.m[3][0] * v.w;
    result.m[3][1] = m.m[3][1] * v.w;
    result.m[3][2] = m.m[3][2] * v.w;
    result.m[3][3] = m.m[3][3] * v.w;
    d = result;
    return d;
#endif /* EE_INLINE_ASM */
}

extern "C" void vif_appendObjectConstants_5C10(cPS2GraphicsMan* gfx, sMat_5C10* m, sMat_5C10* hdr, t4Vector* scale,
                                               const t4Matrix* texMatrix, int a5, int prim, char** pp)
    __asm__("vif_appendObjectConstants");

/**
 * Draws the mesh with texture @p texId: queues a call of its current vertex buffer on the defer manager.
 *
 * When the mesh was updated since the last draw (m_bUpdate) it clears the flag and swaps the buffer index
 * (mScreenBuffer). Recomputes the matrices (cPS2GraphicsMan::computeMatrices) when mMatricesValid is 0. Sets the
 * current draw state's (m_pCurrentDrawState) bits 6-9 of word 0 to 3, clears the low 30 bits of word +0xC and sets its
 * texture to @p texId. Opens a packet at mVifCursor (cPS2ScratchPad::claimBuffer on SPRMan) and writes
 * vif_appendObjectConstants's VU constants: *@p meshMatrix scaled by the mesh range (mScale) in x, y and z, the
 * unscaled matrix, @p texMatrix as the extra matrix, and flags 34 when @p texMatrix is set else 32; then a DMA call to
 * the current buffer (mPacketBuffer[mScreenBuffer]). Closes the packet (cPS2ScratchPad::flushBufferTo), adds a
 * 0x80-byte defer manager entry as lineStripPacket_close does (when fewer than 2600) and moves mVifCursor past it. Slot
 * 8 of the grid-mesh vtable cPS2GridMesh_vtbl.
 *
 * @param meshMatrix  the object matrix
 * @param texId  the texture id
 * @param texMatrix  a texture matrix (sent to the VU), or 0
 */
// PORT: uncached (0x30000000) pointers held in int; 64-bit GS words are `ulong`.
void cPS2GridMesh::Render(const t4Matrix* meshMatrix, int texId, const t4Matrix* texMatrix)
{
    const sMat_5C10* mat = (const sMat_5C10*)meshMatrix;
    if (m_bUpdate) {
        m_bUpdate = 0;
        mScreenBuffer = (mScreenBuffer + 1) & 1;
    }
    if (m_pGfxMan->mMatricesValid == 0) {
        m_pGfxMan->computeMatrices();
    }
    m_pGfxMan->m_pCurrentDrawState->m_bitGroups[0] =
        ((int)m_pGfxMan->m_pCurrentDrawState->m_bitGroups[0] & ~0x3C0) | 0xC0;
    m_pGfxMan->m_pCurrentDrawState->m_bitGroups[3] &= 0xC0000000;
    m_pGfxMan->m_pCurrentDrawState->m_textureState.m_texid[0] = texId;
    unsigned int addr = m_pGfxMan->mVifCursor;
    sMat_5C10 baseMatrix = *mat;
    float meshRange = mScale;
    t4Vector sc;
    sc.x = meshRange;
    sc.y = meshRange;
    sc.z = meshRange;
    sc.w = 1.0f;
    sMat_5C10 scaledMatrix = ScaleMat_5C10(*mat, sc);
    char* packetCursor = (char*)claimBuffer__14cPS2ScratchPadUiii(SPRMan_view, addr, -1, 0);
    vif_appendObjectConstants_5C10(m_pGfxMan, &scaledMatrix, &baseMatrix, &sc, texMatrix, 0, texMatrix ? 34 : 0x20,
                                   &packetCursor);
    *(ulong*)packetCursor = ((ulong)(unsigned int)mPacketBuffer[mScreenBuffer] << 32) | 0x50000000;
    *(ulong*)(packetCursor + 8) = 0;
    packetCursor += 0x10;
    addr = flushBufferTo__14cPS2ScratchPadPci(SPRMan_view, (ulong*)packetCursor, 4);
    cPS2DeferManager* ring = m_pGfxMan->mpDeferMan;
    sDrawState* rs = m_pGfxMan->m_pCurrentDrawState;
    unsigned int cur = m_pGfxMan->mVifCursor;
    if (ring->mNumSubmitDMA < 2600) {
        rs->m_bitGroups[2] = ((int)rs->m_bitGroups[2] & ~0x1F) | (ring->mActivePortIndex & 0x1F);
        int key = ring->mActiveViewIndex;
        tDeferSubmit* deferEntry = (tDeferSubmit*)((ring->mNumSubmitDMA++ << 7)
            + ((unsigned int)ring->mSubmits | 0x30000000));
        deferEntry->mDrawState = *rs;
        deferEntry->mPacket = cur;
        deferEntry->mTail = addr;
        deferEntry->mViewIndex = key;
        deferEntry->mContinuation = 0;
    }
    m_pGfxMan->mVifCursor = addr + 0x10;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", cPS2GridMesh_splitIntoBatches);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
// FAKEMATCH: stand-in locals `hdrNext = 2` / `hdrFirst = 0x1D` set the hoisted constants' allocation order; plain literals 99.89%. Byte-identical and behaves like the plain form; landed marked under the 2026-11-14
// ruling (portable, behaviour-preserving steering only); replace it when an honest spelling matches.
struct sStrip_5EB0 {
    int len;    // 0x0
    int n;      // 0x4
    int m;      // 0x8
};

struct sPkt_5EB0 {
    char pad_0x0[0xC];
    sStrip_5EB0 s[32];      // 0xC
    int count;              // 0x18C
    char pad_0x190[0x1A8 - 0x190];
    int total;              // 0x1A8
};

#define QW_5EB0(b) (((b) & 15 ? 1 : 0) + (b) / 16)

int cPS2GridMesh_splitIntoBatches_impl(sPkt_5EB0* self, int n, int m) __asm__("cPS2GridMesh_splitIntoBatches");
/**
 * Splits the mesh's @p n strips of @p stripVerts vertices into VU batches and returns the size in bytes of one vertex buffer's
 * packet.
 *
 * A batch takes strips while its size estimate stays below 219: a header (29 for the first batch, 2 for later ones)
 * plus 1 per strip and 3 per vertex. Each batch's estimate, strip count and vertex count go in the table at +0xC (12
 * bytes per batch) and the batch count at +0x18C. The total (+0x1A8) is 1 + 2 quadwords plus, per batch, 6 + 4
 * quadwords of tags and the quadword-rounded sizes of the strip lengths (2 bytes each), uvs (4), colours (2) and
 * positions (6 per vertex). The grid-mesh constructor cPS2GridMesh::cPS2GridMesh calls it.
 *
 * @param n  number of strips
 * @param stripVerts  vertices per strip
 * @return the packet size in bytes (total quadwords * 16)
 */
int cPS2GridMesh_splitIntoBatches_impl(sPkt_5EB0* self, int n, int stripVerts)
{
    int add = stripVerts * 3 + 1;
    int hdrNext = 2;
    int hdrFirst = 29;
    self->count = 0;
    self->s[0].n = 0;
    self->s[0].m = 0;
    do {
        if (self->count == 0) {
            self->s[self->count].len = hdrFirst;
        } else {
            self->s[self->count].len = hdrNext;
        }
        self->s[self->count].len += self->s[self->count].n;
        self->s[self->count].len += self->s[self->count].m * 3;
        int len = self->s[self->count].len + add;
        if (len < 219) {
            self->s[self->count].len = len;
            n--;
            self->s[self->count].n++;
            self->s[self->count].m += stripVerts;
            if (n == 0) {
                self->count++;
            }
        } else {
            self->count++;
            self->s[self->count].n = 0;
            self->s[self->count].m = 0;
        }
    } while (n > 0);
    self->total = 1;
    for (int i = 0; i < self->count; i++) {
        int batchQwords = 6;
        batchQwords += QW_5EB0(self->s[i].n * 2);
        batchQwords += 1;
        batchQwords += QW_5EB0(self->s[i].m * 4);
        batchQwords += 1;
        batchQwords += QW_5EB0(self->s[i].m * 2);
        batchQwords += 1;
        batchQwords += QW_5EB0(self->s[i].m * 6);
        batchQwords += 1;
        self->total += batchQwords;
    }
    self->total += 2;
    return self->total << 4;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", func_00386128);
#ifdef SKIP_ASM
extern char D_2320[];
extern char D_2358[];
extern "C" void MEM_fill(void* dst, int c, int n);

// A VIF code in a doubleword's upper word: UNPACK @p cmd to VU address @p addr, @p numFlags = num << 16 | FLG.
static inline ulong VifUnpack_6128(int addr, int numFlags, int cmd)
{
    return (ulong)(addr | numFlags | (cmd << 24)) << 32;
}

// The quadwords that hold @p bytes bytes, rounded up.
#define QUADWORDS_6128(bytes) ((bytes) / 16 + (((bytes) & 0xF) != 0))

/**
 * Lays out one buffer's packets: everything but the vertices, whose places go in the strip table @p strips.
 *
 * The buffer starts with its DMA tag. Each batch (mBatches) then has the GIF tag for its triangle strips (PRIM 0x5C:
 * textured, Gouraud, blended; registers ST, RGBAQ, XYZF2), the strips' lengths, and one UNPACK each for the texture
 * coordinates, the colours and the positions; the Update functions fill those in later. It ends with the start of a VU1
 * program, D_2320 for the first batch and D_2358 for the others. A RET tag closes the buffer.
 *
 * @param numStrips  not used
 * @param stripLen  vertices per strip
 * @param strips  out: per strip, its length and where its positions, texture coordinates and colours go
 * @param buffer  the packet buffer, mPacketQuadwords long
 */
void cPS2GridMesh::layOutPackets(int numStrips, int stripLen, tGridMeshStrip* strips, char* buffer)
{
    ulong* packet = (ulong*)buffer;
    unsigned int firstProgram = (unsigned int)D_2320 >> 3;
    unsigned int nextProgram = (unsigned int)D_2358 >> 3;
    MEM_fill(packet, 0, mPacketQuadwords << 4);
    packet[0] = (mPacketQuadwords - 3) | 0x10000000;
    packet[1] = 0;
    packet += 2;
    // The GIF tag's fields: PRIM with its PRE bit below, NREG and REGS.
    int prim = 0xB9;
    ulong nreg = 3;
    ulong regs = 0x412;
    int strip = 0;
    for (int i = 0; i < mNumBatches; i++) {
        int base = 0x1B;
        if (i != 0) {
            base = 0;
        }
        packet[0] = 0x0500000001000101;
        packet[1] = 0x3000000000000000;
        packet[2] = 0x3F8000003F800000;
        packet[3] = 0x3F8000003F800000;
        packet += 4;
        packet[0] = 0x0400000000000000;
        packet[1] = (ulong)(unsigned int)(base | 0x6C028000) << 32;
        packet[2] = mBatches[i].mNumVerts | 0x8000 | ((ulong)prim << 46) | (nreg << 60);
        packet[3] = regs;
        packet[4] = mBatches[i].mNumStrips;
        packet[5] = mBatches[i].mNumVerts;
        packet[6] = 0;
        packet[7] = VifUnpack_6128(base + 2, (mBatches[i].mNumStrips << 16) | 0x8000, 0x66);
        packet += 8;
        short* lengths = (short*)packet;
        for (int j = 0; j < mBatches[i].mNumStrips; j++) {
            *lengths++ = stripLen;
        }
        packet += QUADWORDS_6128(mBatches[i].mNumStrips * 2) * 2;
        int header = mBatches[i].mNumStrips + 2;
        int positionAddr = base + header;
        int uvAddr = positionAddr + mBatches[i].mNumVerts;
        int colourAddr = uvAddr + mBatches[i].mNumVerts;
        packet[0] = 0x5050505020000000;
        packet[1] = VifUnpack_6128(uvAddr, (mBatches[i].mNumVerts << 16) | 0x8000, 0x75);
        packet += 2;
        char* uvs = (char*)packet;
        packet += QUADWORDS_6128(mBatches[i].mNumVerts * 4) * 2;
        packet[0] = 0x4040404020000000;
        packet[1] = VifUnpack_6128(positionAddr, (mBatches[i].mNumVerts << 16) | 0x8000, 0x79);
        packet += 2;
        char* positions = (char*)packet;
        packet += QUADWORDS_6128(mBatches[i].mNumVerts * 6) * 2;
        packet[0] = (ulong)0x1000101 << 32;
        packet[1] = VifUnpack_6128(colourAddr, (mBatches[i].mNumVerts << 16) | 0x8000, 0x6F);
        packet += 2;
        char* colours = (char*)packet;
        packet += QUADWORDS_6128(mBatches[i].mNumVerts * 2) * 2;
        if (i == 0) {
            packet[0] = 0;
            packet[1] = (ulong)(firstProgram | 0x14000000) << 32;
            packet += 2;
        } else {
            packet[0] = 0;
            packet[1] = (ulong)(nextProgram | 0x14000000) << 32;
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
    packet[0] = 0x60000001;
    packet[1] = 0;
    packet[2] = 0;
    packet[3] = (ulong)0x1000101 << 32;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", list_pushFront);
#ifdef SKIP_ASM
/**
 * Pushes @p node onto the front of the singly linked list at *@p head (link at +0x8).
 *
 * Nothing in the retail code references it.
 *
 * @param node  the object to add
 * @param head  the list head
 */
extern "C" void list_pushFront(void *node, void **head) {
    (*(void **)((char*)(node) + 8)) = (void *) *head;
    *head = node;
}
#endif
//100%
INCLUDE_ASM("render/ps2graphicsman", list_deleteAll);
#ifdef SKIP_ASM
/**
 * Deletes every object of the singly linked list starting at @p head (link at +0x8), calling each one's virtual
 * destructor (vtable at +0x4, slot 1) with flags 3.
 *
 * The next link is read before each delete. Nothing in the retail code references it.
 *
 * @param head  the first object, or 0
 */
extern "C" void list_deleteAll(void* head)
{
    void* node = head;
    if (node != 0) {
        do {
            void* next = *(void**)((char*)node + 8);
            if (node != 0) {
                sVEntry<void(void*, int)>* vt = *(sVEntry<void(void*, int)>**)((char*)node + 4);
                vt[1].fn(vthis(node, vt[1]), 3);
            }
            node = next;
        } while (node != 0);
    }
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", UpdateFullScreenEffects__15cPS2GraphicsMani);
#ifdef SKIP_ASM
/**
 * Updates the full-screen effects of a view: cPS2GraphicsMan::copyDepthFog, cPS2GraphicsMan::copyScreenTint and cPS2GraphicsMan::copyLightGlow, each with @p view.
 *
 * @param view  the view index (On Tour View)
 */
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
// The 8-byte scissor rectangle (x, y, w, h halfwords) as the two words retail copies it in.
struct sPartPair {
    int a, b;
};

// Copies one view's scissor rectangle into another, as two words.
static inline void CopyScissor(unsigned short* dst, const unsigned short* src)
{
    *(sPartPair*)dst = *(const sPartPair*)src;
}

// PORT: PS2-only VU0 asm (lqc2/sqc2 matrix copy).
static inline void CopyMatrix_FSE(const t4Matrix* src, t4Matrix* dst)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        "lqc2      $vf1, 0x0(%0)\n"
        "lqc2      $vf2, 0x10(%0)\n"
        "lqc2      $vf3, 0x20(%0)\n"
        "lqc2      $vf4, 0x30(%0)\n"
        "sqc2      $vf1, 0x0(%1)\n"
        "sqc2      $vf2, 0x10(%1)\n"
        "sqc2      $vf3, 0x20(%1)\n"
        "sqc2      $vf4, 0x30(%1)\n"
        :
        : "r"(src), "r"(dst)
        : "memory");
#else
    *dst = *src;
#endif /* EE_INLINE_ASM */
}

/**
 * Records view @p i for the full-screen effects rather than drawing anything: copies mScreenMatrix to
 * mViewScreenMatrix[i] and the scissor to mViewScissor[i], and sets mNumViews = i + 1.
 *
 * @param i  the view index (On Tour View)
 */
void cPS2GraphicsMan::RenderFullScreenEffects(int i)
{
    // the helper's argument forms &mViewScreenMatrix[i] index first, as retail does
    CopyMatrix_FSE(&mScreenMatrix, &mViewScreenMatrix[i]);
    CopyScissor(mViewScissor[i], mScissor);
    mNumViews = i + 1;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", SetLensFXCallBack__15cPS2GraphicsManPvT1);
#ifdef SKIP_ASM
/**
 * Sets the per-frame callback that the DMA kick thread (cPS2GraphicsMan::runDmaKickThread) calls with @p callbackArg before sending each
 * frame's second DMA phase: mPhase2Callback = @p callback, mPhase2CallbackArg = @p callbackArg.
 *
 * cPS2GraphicsMan_vtbl slot 117; cLensFxMan_cLensFxMan installs cLensFxMan__drawFrameCallBack__FPv with it.
 *
 * @param callback  the function to call, or 0
 * @param callbackArg  the argument passed to it
 */
void cPS2GraphicsMan::SetLensFXCallBack(void* callback, void* callbackArg)
{
    mPhase2Callback = (void (*)(void*))callback;
    mPhase2CallbackArg = callbackArg;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", ResolveCharModel__15cPS2GraphicsManP15tMdfModelHeaderPcPiRiP17tMdfBlendedMatrixPf);
#ifdef SKIP_ASM
struct sKey_66F0 {
    int v;
    int d;
};

struct sTrack_66F0 {
    sKey_66F0* keys;
    int n;
};

struct sBone_66F0 {
    int flags;
    int name;
    short env;
    short alpha;
    int ntracks;
    sTrack_66F0* tracks;
};


struct sRef_66F0 {
    int n;
    int* idx;
};


// The model header (On Tour tMdfModelHeader, 0x50; its DWARF lists no members): field names ours, from use.
struct sMdl_66F0 {
    char pad0[0x18];
    int matsOffset;                 // 0x18 [U] the 0x50-byte material records' offset from the model data
    char pad1c[4];
    int bonesOffset;                // 0x20 [U] the bone table's offset
    char pad24[0xC];
    int refsOffset;                 // 0x30 [U] the reference table's offset (resolved into refs)
    int blendsOffset;               // 0x34 [U] the blended-matrix table's offset (resolved into blends)
    tMdfBlendedMatrix* blends;
    sRef_66F0* refs;
    float* morphWeights;            // 0x40 [U] stored from the last argument ([O] ResolveCharModel's
                                    //      float* morphWeights)
    short nblends;
    short nrefs;
    short nbones;
    short nmats;
};

/**
 * Fixes up a loaded character model: turns its offsets into pointers, resolves bone textures and shares the blended
 * matrices.
 *
 * Relocates the model's blend table (+0x34), reference table (+0x30), material block (+0x18) and bones (+0x20) against
 * @p base, with every bone's animation tracks and keys, and stores @p morphWeights at +0x40. Each bone reads its
 * 32-byte name record: an alpha, flag 0x8000 for names starting with str_alph (4 chars) or "ea", an environment-map
 * number from an "envN" second name (+0x10), and the name itself is replaced by cGraphicsMan::GetTextureID's result.
 * Material matrix indices and blend indices are rebased by @p tbl; each blended matrix is registered
 * (cGraphicsMan::AddBlendedMatrix) and matched against the caller's list (areBlendedMatricesEqual) or appended to it,
 * and the reference table is remapped to the shared indices. cPS2GraphicsMan vtable slot 109.
 *
 * @param baseInModel      the model header (tMdfModelHeader*)
 * @param base   the model data the offsets are relative to
 * @param tbl    per-part bone offsets (On Tour partBoneOffset)
 * @param count  in/out: number of entries in @p slots (On Tour numBlendedMats)
 * @param slots  the shared blended-matrix list (On Tour blendedMats)
 * @param morphWeights  stored in the model at +0x40 (On Tour: float* morphWeights)
 */
void cPS2GraphicsMan::ResolveCharModel(tMdfModelHeader* baseInModel, char* base, int* tbl, int& count,
                                       tMdfBlendedMatrix* slots, float* morphWeights)
{
    sMdl_66F0* inModel = (sMdl_66F0*)baseInModel;
    inModel->blends = (tMdfBlendedMatrix*)(base + inModel->blendsOffset);
    inModel->refs = (sRef_66F0*)(base + inModel->refsOffset);
    char* mats = base + inModel->matsOffset;
    sBone_66F0* bones = (sBone_66F0*)(base + inModel->bonesOffset);
    inModel->morphWeights = morphWeights;
    for (int i = 0; i < inModel->nrefs; i++)
        inModel->refs[i].idx = (int*)(base + (int)inModel->refs[i].idx);
    for (int i = 0; i < inModel->nbones; i++) {
        bones[i].tracks = (sTrack_66F0*)(base + (int)bones[i].tracks);
        for (int j = 0; j < bones[i].ntracks; j++) {
            bones[i].tracks[j].keys = (sKey_66F0*)(base + (int)bones[i].tracks[j].keys);
            for (int k = 0; k < bones[i].tracks[j].n; k++) {
                bones[i].tracks[j].keys[k].v = (int)base + bones[i].tracks[j].keys[k].v;
                bones[i].tracks[j].keys[k].d += bones[i].tracks[j].keys[k].v;
            }
        }
        char* nameRecord = base + bones[i].name * 32;
        char* secondName = nameRecord + 0x10;
        if (nameRecord[0x10])
            bones[i].alpha = (int)(*(float*)(nameRecord + 0x14) * 128.0f);
        else
            bones[i].alpha = 0;
        if (strncmp(nameRecord, "alph", 4) == 0 || (nameRecord[0] == 'e' && nameRecord[1] == 'a'))
            bones[i].flags |= 0x8000;
        int env = 0;
        if (secondName[0] != 0) {
            if (secondName[0] == 'e' && secondName[1] == 'n' && secondName[2] == 'v') {
                unsigned char envDigit = secondName[3];
                if ((unsigned)(envDigit - '0') < 10)
                    env = (char)envDigit - '0';
            }
        }
        bones[i].name = GetTextureID(nameRecord);
        bones[i].env = env;
    }
    for (int i = 0; i < inModel->nmats; i++) {
        short* mt = (short*)(mats + i * 0x50);
        if (mt[9] >= 0)
            mt[9] = tbl[mt[8]] + mt[9];
    }
    for (int i = 0; i < inModel->nblends; i++) {
        tMdfBlendedMatrix* blendEntry = &inModel->blends[i];
        (*(unsigned char**)&blendEntry->m_matrixList) = (unsigned char*)(base + (int)((unsigned char*)blendEntry->m_matrixList));
        for (int j = 0; j < blendEntry->m_iNumMatrices; j++)
            ((unsigned char*)blendEntry->m_matrixList)[j * 4 + 2] += tbl[((unsigned char*)blendEntry->m_matrixList)[j * 4 + 3]];
        AddBlendedMatrix(blendEntry);
        for (int k = 0;; k++) {
            if (k == count) {
                slots[count].m_iNumMatrices = blendEntry->m_iNumMatrices;
                (*(unsigned char**)&slots[count].m_matrixList) = ((unsigned char*)blendEntry->m_matrixList);
                slots[count].m_iMatrixId = count;
                blendEntry->m_iMatrixId = count;
                count++;
                goto next;
            }
            if (areBlendedMatricesEqual(blendEntry, &slots[k], 0, 0, 0)) {
                blendEntry->m_iMatrixId = k;
                goto next;
            }
        }
    next:;
    }
    for (int i = 0; i < inModel->nrefs; i++) {
        sRef_66F0* refEntry = &inModel->refs[i];
        for (int j = 0; j < refEntry->n; j++)
            refEntry->idx[j] = inModel->blends[refEntry->idx[j]].m_iMatrixId;
    }
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", GenerateBlendedMatrices__15cPS2GraphicsManPC8t4MatrixPiPC17tMdfBlendedMatrixiP8t4Matrix);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
struct sBlendMtx_6BD0 {
    float m[16];
} __attribute__((aligned(16)));

struct sBlendLink_6BD0 {
    short w;
    unsigned char idx;
    unsigned char pad;
};

struct sBlendEnt_6BD0 {
    int count;
    sBlendLink_6BD0* links;
    int pad;
};

#if EE_INLINE_ASM
// The helpers below keep their state in VU0 registers (I, vf1-vf4) between calls: PS2-only (the host does their
// work in the caller).
// PORT: PS2-only VU0 inline asm (set the I register).
static inline void setI_6BD0(int bits)
{
    __asm__ volatile("ctc2.ni    %0, $vi21\n" : : "r"(bits) : "$21");
}

// PORT: PS2-only VU0 inline asm (first weighted matrix, kept in vf1-vf4).
static inline void blendFirst_6BD0(const sBlendMtx_6BD0* m, int w)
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
        : : "m"(m->m[0]), "m"(m->m[4]), "m"(m->m[8]), "m"(m->m[12]), "r"(w));
}

// PORT: PS2-only VU0 inline asm (accumulate next weighted matrix into vf1-vf4).
static inline void blendAdd_6BD0(const sBlendMtx_6BD0* m, int w)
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
        : : "m"(m->m[0]), "m"(m->m[4]), "m"(m->m[8]), "m"(m->m[12]), "r"(w));
}

// PORT: PS2-only VU0 inline asm (store vf1-vf4).
static inline void blendStore_6BD0(sBlendMtx_6BD0* d)
{
    __asm__ volatile(
        "sqc2       $vf1, %0\n"
        "sqc2       $vf2, %1\n"
        "sqc2       $vf3, %2\n"
        "sqc2       $vf4, %3\n"
        : "=m"(d->m[0]), "=m"(d->m[4]), "=m"(d->m[8]), "=m"(d->m[12]));
}
#endif /* EE_INLINE_ASM */

/**
 * Builds skinning matrices as weighted sums of bone matrices.
 *
 * For each of @p n entries, sums its links' matrices from @p matlist (index and weight per link) into one matrix with
 * VU0; the VU0 I register is set to 0.01 first. Output goes to @p blendedmatlist, or to mpScratchpad when
 * @p blendedmatlist is null.
 *
 * @param matlist  the bone matrices (On Tour matlist)
 * @param partBoneOffsets  not read (On Tour partBoneOffsets)
 * @param blendedMatrixTranslationTable  the blend table: per output matrix a link count and (index, weight) links
 * @param n  the number of matrices to build (On Tour numMatrices)
 * @param blendedmatlist  the output array, or null for the scratchpad (On Tour blendedmatlist)
 */
void cPS2GraphicsMan::GenerateBlendedMatrices(const t4Matrix* matlist, int* partBoneOffsets,
                                              const tMdfBlendedMatrix* blendedMatrixTranslationTable, int n,
                                              t4Matrix* blendedmatlist)
{
    sBlendMtx_6BD0* mats = (sBlendMtx_6BD0*)matlist;
    sBlendEnt_6BD0* ents = (sBlendEnt_6BD0*)blendedMatrixTranslationTable;
    sBlendMtx_6BD0* out = (sBlendMtx_6BD0*)blendedmatlist;
    if (out == 0) {
        out = (sBlendMtx_6BD0*)mpScratchpad;
    }
#if EE_INLINE_ASM
    setI_6BD0(0x3C23D70A);
    int i;
    for (i = 0; i < n; i++) {
        sBlendMtx_6BD0* dst = out++;
        sBlendEnt_6BD0* entry = &ents[i];
        sBlendLink_6BD0* link = entry->links;
        const sBlendMtx_6BD0* bone = &mats[link->idx];
        blendFirst_6BD0(bone, link->w);
        int cnt = entry->count;
        link++;
        int k;
        for (k = 1; k < cnt; k++) {
            const sBlendMtx_6BD0* nextBone = &mats[link->idx];
            blendAdd_6BD0(nextBone, link->w);
            link++;
        }
        blendStore_6BD0(dst);
    }
#else
    const float kWeightScale = 0.01f; // a link's weight is a percentage
    for (int i = 0; i < n; i++) {
        const sBlendEnt_6BD0* entry = &ents[i];
        const sBlendLink_6BD0* link = entry->links;
        sBlendMtx_6BD0 sum;
        float weight = (float)link->w * kWeightScale;
        for (int j = 0; j < 16; j++) {
            sum.m[j] = mats[link->idx].m[j] * weight;
        }
        for (int k = 1; k < entry->count; k++) {
            link++;
            weight = (float)link->w * kWeightScale;
            for (int j = 0; j < 16; j++) {
                sum.m[j] += mats[link->idx].m[j] * weight;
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
/**
 * Per-frame graphics update: calls the base cGraphicsMan::update (empty).
 */
void cPS2GraphicsMan::update()
{
    cGraphicsMan::update();
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", drawTrailRibbons__15cPS2GraphicsManP15BoardTrailInfoTiiiiff);
#ifdef SKIP_ASM
extern "C" void cPS2GraphicsMan_sendTrailRibbon(void* self, tBxVertex** verts, int startIndex, int count,
                                                int firstRing, int secondRing, int textured, float alphaScale,
                                                float alphaStep);

/**
 * Draws the ribbon between rings @p firstRing and @p secondRing of each of @p n board trails with cPS2GraphicsMan_sendTrailRibbon, with the same alpha
 * values for every trail.
 *
 * Each 0x14-byte trail entry gives the table of vertex rings (+0x0), the start index (+0x4) and the vertex count (+0x8;
 * the C names the first two verts and cols); trails with fewer than 2 vertices are skipped. cPS2GraphicsMan::RenderMultipleBoardTrails calls it for
 * its untextured passes.
 *
 * @param strips  the trail entries
 * @param n  number of trails
 * @param firstRing  index of the ring for the ribbon's first edge
 * @param secondRing  index of the ring for its second edge
 * @param textured  nonzero for a textured strip
 * @param alphaScale  alpha multiplier passed for every trail
 * @param alphaStep  alpha step per vertex passed for every trail
 */
void cPS2GraphicsMan::drawTrailRibbons(BoardTrailInfoT* strips, int n, int firstRing, int secondRing,
                                       int textured, float alphaScale, float alphaStep)
{
    for (; n > 0; n--, strips++) {
        if (strips->stripLength >= 2) {
            cPS2GraphicsMan_sendTrailRibbon(this, strips->verts, strips->startIndex, strips->stripLength, firstRing,
                                            secondRing, textured, alphaScale, alphaStep);
        }
    }
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", drawTrailRibbonsOwnAlpha__15cPS2GraphicsManP15BoardTrailInfoTiiii);
#ifdef SKIP_ASM
/**
 * Draws the ribbon between rings @p firstRing and @p secondRing of each of @p n board trails with cPS2GraphicsMan_sendTrailRibbon, using each trail's
 * own alpha multiplier and step (+0xC, +0x10).
 *
 * Trails with fewer than 2 vertices are skipped. cPS2GraphicsMan::RenderMultipleBoardTrails calls it for its textured passes.
 *
 * @param strips  the trail entries (0x14 bytes: ring table, start index, vertex count, two floats)
 * @param n  number of trails
 * @param firstRing  index of the ring for the ribbon's first edge
 * @param secondRing  index of the ring for its second edge
 * @param textured  nonzero for a textured strip
 */
void cPS2GraphicsMan::drawTrailRibbonsOwnAlpha(BoardTrailInfoT* strips, int n, int firstRing, int secondRing,
                                               int textured)
{
    for (; n > 0; n--, strips++) {
        if (strips->stripLength >= 2) {
            cPS2GraphicsMan_sendTrailRibbon(this, strips->verts, strips->startIndex, strips->stripLength, firstRing,
                                            secondRing, textured, strips->alphaMultiplier, strips->alphaDelta);
        }
    }
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", RenderMultipleBoardTrails__15cPS2GraphicsManP15BoardTrailInfoTi);
#ifdef SKIP_ASM
// PS2GraphicsMan::DrawShadowVolume (REF structs/render.md slot 89): multi-pass destination-alpha
// shadow. Each pass builds a DMA CNT packet in the uncached scratch buffer: optional VIF FLUSH,
// a DIRECT GIF A+D block setting FRAME/ZBUF/TEST/FBA, an optional UNPACK of the guard band,
// then draws the strips through cPS2GraphicsMan::drawTrailRibbons / cPS2GraphicsMan::drawTrailRibbonsOwnAlpha.
// PORT: uncached (0x30000000) packet pointers held in int; ulong is 64-bit (GIF/VIF words).

struct sRS_6E78 {
    int m_bitGroups[4];             // 0x00 [O] sDrawState::m_bitGroups (the draw state's bit words)
    short tex;
    short pad;
};


struct sQ_6E78 {
    int w[4];
} __attribute__((aligned(16)));


struct sEnt_6E78 {
    sRS_6E78 rs;                    // 0x00
    unsigned int buf;               // 0x14
    unsigned int next;              // 0x18
    short key;                      // 0x1C
    short flag;                     // 0x1E
    char pad_0x20[0x60];
};


struct sPkt_6E78 {
    ulong* cur;                     // 0x00 next free quad
    ulong* dma;                     // 0x04 open DMA tag
    ulong* vif;                     // 0x08 open VIF code quad
    ulong* gif;                     // 0x0C open GIF tag
    int pad_0x10[2];
    int cl;                         // 0x18
    int wl;                         // 0x1C
    int fmt;                        // 0x20
    int addr;                       // 0x24
    int flg;                        // 0x28
    unsigned int state;             // 0x2C
};

struct sShadowCfg_6E78 {
    int texIndex;
};
extern sShadowCfg_6E78 cBoardTrail_m_Texture;
struct sShadowOpt_6E78 {
    int fba;
};
extern sShadowOpt_6E78 cBoardTrail_m_DrawFixupLayer;
extern int cPS2ScratchPad_freeSpace;
extern sRS_6E78 sDrawState_s_defaultDrawState_rs6E78 __asm__("sDrawState_s_defaultDrawState");

static inline void DmaBegin_6E78(sPkt_6E78* pkt, unsigned int addr)
{
    ulong* p = (ulong*)(addr | 0x30000000);
    pkt->state = 0;
    pkt->dma = p;
    pkt->cur = p + 2;
    pkt->cl = 1;
    pkt->wl = 1;
    pkt->fmt = 0xC;
    pkt->addr = 0;
}

static inline void Flush_6E78(sPkt_6E78* pkt)
{
    pkt->cur[0] = 0;
    pkt->cur[1] = (ulong)0x11000000 << 32;
    pkt->cur += 2;
}

static inline void GifBegin_6E78(sPkt_6E78* pkt)
{
    pkt->state = 6;
    ulong* p = pkt->cur;
    pkt->vif = p;
    pkt->gif = p + 2;
    pkt->cur = p + 4;
}

static inline void AddReg_6E78(sPkt_6E78* pkt, ulong data, ulong reg)
{
    pkt->cur[0] = data;
    pkt->cur[1] = reg;
    pkt->cur += 2;
}

static inline void GifEnd_6E78(sPkt_6E78* pkt)
{
    pkt->state &= ~4;
    pkt->gif[0] = (ulong)(((int)pkt->cur - (int)pkt->gif - 16) / 16 | 0x8000) | ((ulong)1 << 60);
    pkt->gif[1] = 0xE;
}

static inline void DirectEnd_6E78(sPkt_6E78* pkt)
{
    int size = (int)pkt->cur - (int)pkt->vif;
    pkt->vif[0] = 0;
    pkt->vif[1] = (ulong)(unsigned int)(((size - 16) / 16 & 0xFF) | 0x50000000) << 32;
    pkt->state = 0;
}

static inline void UnpackBegin_6E78(sPkt_6E78* pkt)
{
    pkt->state = 1;
    ulong* p = pkt->cur;
    pkt->addr = 4;
    pkt->vif = p;
    pkt->cur = p + 2;
    pkt->flg = 0;
}

static inline void AddQuad_6E78(sPkt_6E78* pkt, const t4Vector& q)
{
    *(t4Vector*)pkt->cur = q;
    pkt->cur += 2;
}

static inline void UnpackEnd_6E78(sPkt_6E78* pkt)
{
    pkt->state = 0;
    int size = (int)pkt->cur - (int)pkt->vif;
    pkt->vif[0] = (ulong)0x01000101 << 32;
    int num = (size - 16) / 16 & 0xFF;
    ulong* dst = pkt->vif + 1;
    *dst = (ulong)(pkt->addr | (pkt->flg ? 0x8000 : 0) | num << 16 | 0x6C000000) << 32;
}

static inline void DmaEnd_6E78(sPkt_6E78* pkt, cPS2GraphicsMan* self)
{
    pkt->dma[0] = ((pkt->cur - pkt->dma) / 2 - 1) | 0x10000000;
    pkt->dma[1] = 0;
    ulong* p = pkt->cur;
    pkt->cur = 0;
    self->mVifCursor = (unsigned int)p & 0x0FFFFFFF;
}

/**
 * Draws @p n board trails as a multi-pass destination-alpha effect and queues the passes on the defer manager.
 *
 * Resets the current draw state (m_pCurrentDrawState) to sDrawState_s_defaultDrawState, sets its layer and blend bits
 * and its texture to _EffectTexMap[cBoardTrail_m_Texture], recomputes the matrices (cPS2GraphicsMan::computeMatrices) when mMatricesValid is 0 and
 * reads the screen width (virtual slot 10). Each pass is a DMA packet at mVifCursor built through cPS2ScratchPad_freeSpace (VIF
 * FLUSH, A+D GS registers, optionally mGuardScale / mGuardOffset unpacked to the VU), followed by trail draws: 1) FRAME
 * writing alpha only, z writes masked, z test always, guard band, ribbon 0-1 untextured (cPS2GraphicsMan::drawTrailRibbons); 2) z test
 * GEQUAL with FBA_1 on, ribbon 0-1 again; 3) z writes on, destination alpha test, FBA_1 off, guard band with z = 0,
 * ribbon 0-1 again; 4) full FRAME, z GEQUAL, FBA_1 when cBoardTrail_m_DrawFixupLayer is set, guard band, then the textured ribbons 2-0,
 * 0-3, 3-4, 4-1 and 1-5 with each trail's alpha (cPS2GraphicsMan::drawTrailRibbonsOwnAlpha). When cBoardTrail_m_DrawFixupLayer is set a last pass (destination alpha
 * test with z GEQUAL, FBA_1 off) draws ribbon 0-1 textured and then restores the z GEQUAL test. Adds one defer manager
 * entry for all of it (when fewer than 2600), moves mVifCursor on and restores the default draw state.
 * cPS2GraphicsMan_vtbl slot 89.
 *
 * @param strips  the trails (0x14 bytes each: ring table, start index, vertex count, alpha, alpha step)
 * @param n  number of trails
 */
void cPS2GraphicsMan::RenderMultipleBoardTrails(BoardTrailInfoT* strips, int n)
{
    *((sRS_6E78*)m_pCurrentDrawState) = sDrawState_s_defaultDrawState_rs6E78;
    ((sRS_6E78*)m_pCurrentDrawState)->m_bitGroups[2] = (((sRS_6E78*)m_pCurrentDrawState)->m_bitGroups[2] & ~0x3E0)
            | 0x60;
    ((sRS_6E78*)m_pCurrentDrawState)->m_bitGroups[0] = (((sRS_6E78*)m_pCurrentDrawState)->m_bitGroups[0] & ~0x3C0)
            | 0xC0;
    ((sRS_6E78*)m_pCurrentDrawState)->m_bitGroups[3] &= 0xC0000000;
    if (mMatricesValid == 0) {
        this->computeMatrices();
    }
    ((sRS_6E78*)m_pCurrentDrawState)->m_bitGroups[1]
            = (((sRS_6E78*)m_pCurrentDrawState)->m_bitGroups[1] & ~0x400000) | 0x400000;
    ((sRS_6E78*)m_pCurrentDrawState)->m_bitGroups[1]
            = (((sRS_6E78*)m_pCurrentDrawState)->m_bitGroups[1] & ~0x1800000) | 0x1000000;
    ((sRS_6E78*)m_pCurrentDrawState)->m_bitGroups[1] &= ~0x300000;
    ((sRS_6E78*)m_pCurrentDrawState)->m_bitGroups[1] &= ~0xFF000;
    ((sRS_6E78*)m_pCurrentDrawState)->m_bitGroups[1] = (((sRS_6E78*)m_pCurrentDrawState)->m_bitGroups[1] & ~0x7C)
            | 0x14;
    int tex = _EffectTexMap[cBoardTrail_m_Texture.texIndex];
    ((sRS_6E78*)m_pCurrentDrawState)->tex = tex;

    int width = GetScreenWidth();
    sPkt_6E78* pkt = (sPkt_6E78*)cPS2ScratchPad_freeSpace;
    unsigned int fbp = ((unsigned int)mCurrentFrameBufferPage);
    unsigned int zbp = ((unsigned int)mCurrentZBufferPage);
    unsigned int start = mVifCursor;
    MEM_fill(pkt, 0, 0x30);

    // pass 1: alpha-only FRAME, ZBUF masked, TEST ztst always; guard band
    {
        ulong* packetBase = (ulong*)(mVifCursor | 0x30000000);
        pkt->dma = packetBase;
        pkt->cur = packetBase + 2;
        pkt->cl = 1;
        pkt->wl = 1;
        pkt->fmt = 0xC;
        pkt->addr = 0;
    }
    GifBegin_6E78(pkt);
    AddReg_6E78(pkt, (ulong)fbp | ((ulong)(width / 64) << 16) | ((ulong)0xFFFFFF << 32), 76);
    AddReg_6E78(pkt, (ulong)(zbp | 0x1000000) | ((ulong)1 << 32), 78);
    AddReg_6E78(pkt, 0x30000, 71);
    GifEnd_6E78(pkt);
    DirectEnd_6E78(pkt);
    UnpackBegin_6E78(pkt);
    AddQuad_6E78(pkt, mGuardScale);
    AddQuad_6E78(pkt, mGuardOffset);
    UnpackEnd_6E78(pkt);
    DmaEnd_6E78(pkt, this);
    this->drawTrailRibbons(strips, n, 0, 1, 0, 0.0f, 0.0f);

    // pass 2: TEST ztst gequal, FBA on
    DmaBegin_6E78(pkt, mVifCursor);
    Flush_6E78(pkt);
    GifBegin_6E78(pkt);
    AddReg_6E78(pkt, 0x50000, 71);
    AddReg_6E78(pkt, 1, 74);
    GifEnd_6E78(pkt);
    DirectEnd_6E78(pkt);
    DmaEnd_6E78(pkt, this);
    this->drawTrailRibbons(strips, n, 0, 1, 0, 0.0f, 0.0f);

    // pass 3: ZBUF unmasked, destination-alpha test, FBA off; guard band without depth
    DmaBegin_6E78(pkt, mVifCursor);
    Flush_6E78(pkt);
    GifBegin_6E78(pkt);
    AddReg_6E78(pkt, (ulong)(zbp | 0x1000000), 78);
    AddReg_6E78(pkt, 0x3C000, 71);
    AddReg_6E78(pkt, 0, 74);
    GifEnd_6E78(pkt);
    DirectEnd_6E78(pkt);
    UnpackBegin_6E78(pkt);
    {
        t4Vector flatGuardScale;
        t4Vector flatGuardOffset;
        flatGuardScale.x = (mGuardScale).x;
        flatGuardScale.y = (mGuardScale).y;
        flatGuardScale.z = 0.0f;
        flatGuardScale.w = (mGuardScale).w;
        flatGuardOffset.x = (mGuardOffset).x;
        flatGuardOffset.y = (mGuardOffset).y;
        flatGuardOffset.z = 0.0f;
        flatGuardOffset.w = (mGuardOffset).w;
        AddQuad_6E78(pkt, flatGuardScale);
        AddQuad_6E78(pkt, flatGuardOffset);
    }
    UnpackEnd_6E78(pkt);
    DmaEnd_6E78(pkt, this);
    this->drawTrailRibbons(strips, n, 0, 1, 0, 0.0f, 0.0f);

    // pass 4: full FRAME, TEST ztst gequal, FBA if enabled; then the edges
    DmaBegin_6E78(pkt, mVifCursor);
    Flush_6E78(pkt);
    GifBegin_6E78(pkt);
    AddReg_6E78(pkt, (ulong)fbp | ((ulong)(width / 64) << 16), 76);
    AddReg_6E78(pkt, 0x50000, 71);
    if (cBoardTrail_m_DrawFixupLayer.fba) {
        AddReg_6E78(pkt, 1, 74);
    }
    GifEnd_6E78(pkt);
    DirectEnd_6E78(pkt);
    UnpackBegin_6E78(pkt);
    AddQuad_6E78(pkt, mGuardScale);
    AddQuad_6E78(pkt, mGuardOffset);
    UnpackEnd_6E78(pkt);
    DmaEnd_6E78(pkt, this);
    drawTrailRibbonsOwnAlpha(strips, n, 2, 0, 1);
    drawTrailRibbonsOwnAlpha(strips, n, 0, 3, 1);
    drawTrailRibbonsOwnAlpha(strips, n, 3, 4, 1);
    drawTrailRibbonsOwnAlpha(strips, n, 4, 1, 1);
    drawTrailRibbonsOwnAlpha(strips, n, 1, 5, 1);

    if (cBoardTrail_m_DrawFixupLayer.fba) {
        DmaBegin_6E78(pkt, mVifCursor);
        Flush_6E78(pkt);
        GifBegin_6E78(pkt);
        AddReg_6E78(pkt, 0x54000, 71);
        AddReg_6E78(pkt, 0, 74);
        GifEnd_6E78(pkt);
        DirectEnd_6E78(pkt);
        DmaEnd_6E78(pkt, this);
        drawTrailRibbonsOwnAlpha(strips, n, 0, 1, 1);

        DmaBegin_6E78(pkt, mVifCursor);
        Flush_6E78(pkt);
        GifBegin_6E78(pkt);
        AddReg_6E78(pkt, 0x50000, 71);
        GifEnd_6E78(pkt);
        DirectEnd_6E78(pkt);
        DmaEnd_6E78(pkt, this);
    }

    cPS2DeferManager* ring = mpDeferMan;
    unsigned int next = mVifCursor;
    sRS_6E78* rs = ((sRS_6E78*)m_pCurrentDrawState);
    if (ring->mNumSubmitDMA < 2600) {
        rs->m_bitGroups[2] = (rs->m_bitGroups[2] & ~0x1F) | (ring->mActivePortIndex & 0x1F);
        int key = ring->mActiveViewIndex;
        sEnt_6E78* deferEntry = (sEnt_6E78*)((ring->mNumSubmitDMA++ << 7)
            + ((unsigned int)ring->mSubmits | 0x30000000));
        deferEntry->rs = *rs;
        deferEntry->buf = start;
        deferEntry->next = next;
        deferEntry->key = key;
        deferEntry->flag = 0;
    }
    mVifCursor += 0x10;
    ((sRS_6E78*)m_pCurrentDrawState)->m_bitGroups[0] &= ~0x3C0;
    ((sRS_6E78*)m_pCurrentDrawState)->m_bitGroups[3] &= 0xC0000000;
    *((sRS_6E78*)m_pCurrentDrawState) = sDrawState_s_defaultDrawState_rs6E78;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", cPS2GraphicsMan_sendTrailRibbon);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
struct sPtGfx_7EC0 {
    char pad_0x0[0x5A00];
    unsigned int bufAddr;           // 0x5A00
};

struct sPair_7EC0 {
    int a;
    int b;
};

struct sVtx_7EC0 {
    sGifQuad q[3];                // 0x30 bytes
};

extern sPair_7EC0 D_004A43A8[];
extern char D_3A00[];
extern char D_3A08[];

// PORT: uncached (0x30000000) GIF/DMA packet pointers; 64-bit GS words are `ulong`.
void cPS2GraphicsMan_sendTrailRibbon_impl(sPtGfx_7EC0* self, sVtx_7EC0** tbl, int start, int n, int ia, int ib, int flag, float fa, float fb) __asm__("cPS2GraphicsMan_sendTrailRibbon");
/**
 * Sends one board-trail ribbon to VU1: the triangle strip between vertex rings @p ia and @p ib of @p tbl, @p n vertices
 * from index @p start, in batches of up to 36 vertices.
 *
 * Each ring holds 54 vertices of 3 quadwords and the index wraps at 54. Per batch it writes at mVifCursor: a header
 * unpacked to the VU (a GIF tag for 2 * count vertices with PRIM 0x5C and registers ST, RGBAQ, XYZ2 when @p flag is
 * set, else PRIM 4 and NOP, RGBAQ, XYZ2; the counts; the current alpha @p fa and step @p fb); for ring @p ia then ring
 * @p ib, DMA ref UNPACKs of the vertices from @p start up to the ring end and of any that wrap round to index 0, and on
 * the last batch the last two vertices copied inline; then a VIF MSCAL of the VU1 program at D_3A00 when
 * cPS2GraphicsMan::trailRibbonFirstFlag was set (it is cleared) or D_3A08 otherwise. Batches overlap by one vertex and
 * @p fa grows by @p fb per vertex. The cursor is stored back to mVifCursor. cPS2GraphicsMan::drawTrailRibbons and
 * cPS2GraphicsMan::drawTrailRibbonsOwnAlpha call it.
 *
 * @param tbl  the trail's table of vertex rings
 * @param start  index of the first vertex in the rings
 * @param n  number of vertices
 * @param ia  index of the ring for the strip's first edge
 * @param ib  index of the ring for its second edge
 * @param flag  nonzero for a textured, Gouraud, blended strip; zero for a flat untextured one
 * @param fa  alpha multiplier for the first vertex
 * @param fb  alpha step per vertex
 */
void cPS2GraphicsMan_sendTrailRibbon_impl(sPtGfx_7EC0* self, sVtx_7EC0** tbl, int start, int n, int ia, int ib, int flag, float fa, float fb)
{
    unsigned int addr = (cPS2GraphicsMan::trailRibbonFirstFlag ? (unsigned int)D_3A00 : (unsigned int)D_3A08) >> 3;
    int primBits;
    int64_t regList;
    cPS2GraphicsMan::trailRibbonFirstFlag = 0;
    if (flag) {
        primBits = 92;
        regList = 1042;
    } else {
        primBits = 4;
        regList = 1055;
    }
    ulong* packetCursor = (ulong*)(self->bufAddr | 0x30000000);
    if (n != 0) {
        do {
            ulong prim = ((ulong)primBits << 47) | ((ulong)0x8000 << 31);
            int batchCount = n < 37 ? n : 36;
            int lim = 54 - start;
            int headCount = batchCount < lim ? batchCount : lim;
            int wrapCount = batchCount - headCount;
            sPair_7EC0 lastPair = D_004A43A8[0];
            if (wrapCount < 0) {
                wrapCount = 0;
            }
            if (n <= batchCount) {
                lastPair.a = (start + batchCount - 2) % 54;
                lastPair.b = (start + batchCount - 1) % 54;
                if (wrapCount >= 2) {
                    wrapCount -= 2;
                } else {
                    int trimmedHead = headCount - 2;
                    headCount = trimmedHead + wrapCount;
                    wrapCount = 0;
                }
            }
            unsigned int unpackCmd = 0x6C000000;
            packetCursor[0] = 0x10000003;
            packetCursor[3] = (ulong)55301 << 47;
            packetCursor[4] = (ulong)((batchCount * 2) | 0x8000) | prim | ((ulong)0xC000 << 46);
            packetCursor[6] = (int64_t)(batchCount * 3) | ((int64_t)batchCount << 32);
            packetCursor[7] = *(unsigned int*)&fb | ((ulong)*(unsigned int*)&fa << 32);
            packetCursor[1] = 0;
            packetCursor[2] = (ulong)0x1000101 << 32;
            packetCursor[5] = regList;
            packetCursor += 8;
            unsigned int vuAddr = 2;
            if (headCount != 0) {
                packetCursor[0] = 0x10000001;
                packetCursor[1] = 0;
                packetCursor[2] = (ulong)0x1000101 << 32;
                int headQwords = headCount * 3;
                unsigned int hm = (headQwords << 16) | 0x8000;
                packetCursor[3] = (ulong)((vuAddr | hm) | unpackCmd) << 32;
                packetCursor[4] = (ulong)(headQwords | 0x30000000) |
                                  ((ulong)(unsigned int)((int)tbl[ia] + start * 0x30) << 32);
                packetCursor[5] = 0;
                vuAddr = headQwords + 2;
                packetCursor += 6;
            }
            if (wrapCount != 0) {
                packetCursor[0] = 0x10000001;
                packetCursor[1] = 0;
                packetCursor[2] = (ulong)0x1000101 << 32;
                int wrapQwords = wrapCount * 3;
                unsigned int hr = (wrapQwords << 16) | 0x8000;
                packetCursor[3] = (ulong)((vuAddr | hr) | unpackCmd) << 32;
                packetCursor[4] = (ulong)(wrapQwords | 0x30000000) | ((ulong)(unsigned int)tbl[ia] << 32);
                packetCursor[5] = 0;
                vuAddr += wrapQwords;
                packetCursor += 6;
            }
            if (lastPair.a >= 0) {
                packetCursor[0] = 0x10000007;
                packetCursor[1] = 0;
                packetCursor[2] = (ulong)0x1000101 << 32;
                unsigned int lo = vuAddr | 0x68000;
                packetCursor[3] = (ulong)(lo | unpackCmd) << 32;
                vuAddr += 6;
                packetCursor += 4;
                *(sVtx_7EC0*)packetCursor = tbl[ia][lastPair.a];
                packetCursor += 6;
                *(sVtx_7EC0*)packetCursor = tbl[ia][lastPair.b];
                packetCursor += 6;
            }
            if (headCount != 0) {
                packetCursor[0] = 0x10000001;
                packetCursor[1] = 0;
                packetCursor[2] = (ulong)0x1000101 << 32;
                int headQwords = headCount * 3;
                unsigned int hm = (headQwords << 16) | 0x8000;
                packetCursor[3] = (ulong)((vuAddr | hm) | unpackCmd) << 32;
                packetCursor[4] = (ulong)(headQwords | 0x30000000) |
                                  ((ulong)(unsigned int)((int)tbl[ib] + start * 0x30) << 32);
                packetCursor[5] = 0;
                vuAddr += headQwords;
                packetCursor += 6;
            }
            if (wrapCount != 0) {
                packetCursor[0] = 0x10000001;
                packetCursor[1] = 0;
                packetCursor[2] = (ulong)0x1000101 << 32;
                int wrapQwords = wrapCount * 3;
                unsigned int hr = (wrapQwords << 16) | 0x8000;
                packetCursor[3] = (ulong)((vuAddr | hr) | unpackCmd) << 32;
                packetCursor[4] = (ulong)(wrapQwords | 0x30000000) | ((ulong)(unsigned int)tbl[ib] << 32);
                packetCursor[5] = 0;
                vuAddr += wrapQwords;
                packetCursor += 6;
            }
            if (lastPair.a >= 0) {
                packetCursor[0] = 0x10000007;
                packetCursor[1] = 0;
                packetCursor[2] = (ulong)0x1000101 << 32;
                unsigned int lo2 = vuAddr | 0x68000;
                packetCursor[3] = (ulong)(lo2 | unpackCmd) << 32;
                packetCursor += 4;
                *(sVtx_7EC0*)packetCursor = tbl[ib][lastPair.a];
                packetCursor += 6;
                *(sVtx_7EC0*)packetCursor = tbl[ib][lastPair.b];
                packetCursor += 6;
            }
            packetCursor[0] = 0x10000001;
            packetCursor[1] = 0;
            packetCursor[2] = 0;
            packetCursor[3] = (ulong)(addr | 0x14000000) << 32;
            packetCursor += 4;
            fa += fb * (float)batchCount;
            n -= batchCount;
            if (n > 0) {
                n += 1;
                start = (start + batchCount - 1) % 54;
            }
        } while (n != 0);
    }
    self->bufAddr = (unsigned int)packetCursor & 0x0FFFFFFF;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", RenderBoardWake__15cPS2GraphicsManPP16tBoardWakeVertexiiiiff);
#ifdef SKIP_ASM
extern "C" void sendWakeRibbon__15cPS2GraphicsManPP9tBxVertexiiiiiff(cPS2GraphicsMan* self, tBoardWakeVertex** verts, int start, int ring,
                                               int count, int i0, int i1, float f0, float f1);

/**
 * Draws a board's snow wake.
 *
 * Sets the wake render mode, clears the 0x30-byte scratch at cPS2ScratchPad_freeSpace and calls cPS2GraphicsMan::sendWakeRibbon for each pair of
 * adjacent segments (0-1, 1-2, ...), then queues the packet on the render ring.
 *
 * @param verts  the wake vertices, one array per segment
 * @param numSegmentsWide  the number of segments across
 * @param startIndex  the first index
 * @param numIndices  the number of indices
 * @param stripLength  the strip length
 * @param alphaMultiplier  the alpha multiplier
 * @param alphaDelta  the alpha change along the strip
 */
// PORT: uncached (0x30000000) pointers held in int.
void cPS2GraphicsMan::RenderBoardWake(tBoardWakeVertex** verts, int numSegmentsWide, int startIndex, int numIndices,
                                      int stripLength, float alphaMultiplier, float alphaDelta)
{
    m_pCurrentDrawState->m_bitGroups[0] = (((int)(m_pCurrentDrawState)->m_bitGroups[0]) & ~0x3C0) | 0xC0;
    (*(int*)&m_pCurrentDrawState->m_bitGroups[3]) &= 0xC0000000;
    if (mMatricesValid == 0) {
        computeMatrices();
    }
    unsigned int buf = mVifCursor;
    MEM_fill((void*)cPS2ScratchPad_freeSpace, 0, 0x30);
    int i;
    for (i = 0; i < numSegmentsWide - 1; i++) {
        sendWakeRibbon((tBxVertex**)verts, startIndex, numIndices, stripLength, i, i + 1, alphaMultiplier, alphaDelta);
    }
    cPS2DeferManager* ring = mpDeferMan;
    unsigned int next = mVifCursor;
    sDrawState* rs = m_pCurrentDrawState;
    if (ring->mNumSubmitDMA < 2600) {
        rs->m_bitGroups[2] = (((int)rs->m_bitGroups[2]) & ~0x1F) | (ring->mActivePortIndex & 0x1F);
        int key = ring->mActiveViewIndex;
        tDeferSubmit* ringEntry = (tDeferSubmit*)((ring->mNumSubmitDMA++ << 7) + ((unsigned int)((&ring->mSubmits[0])) | 0x30000000));
        ringEntry->mDrawState = *rs;
        ringEntry->mPacket = buf;
        ringEntry->mTail = next;
        ringEntry->mViewIndex = key;
        ringEntry->mContinuation = 0;
    }
    mVifCursor += 0x10;
    (*(int*)&m_pCurrentDrawState->m_bitGroups[0]) &= ~0x3C0;
    (*(int*)&m_pCurrentDrawState->m_bitGroups[3]) &= 0xC0000000;
    *(m_pCurrentDrawState) = sDrawState::s_defaultDrawState;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", sendWakeRibbon__15cPS2GraphicsManPP9tBxVertexiiiiiff);
#ifdef SKIP_ASM
// VIF UNPACK V4-32 code: VU address, qword count, FLG bit.
static inline unsigned int Unpack_85E0(int addr, int num, int flg, unsigned int cmd)
{
    return addr | ((num << 16) | (flg << 15)) | cmd;
}

/**
 * Sends one board-wake ribbon to VU1: the textured strip between vertex rows @p firstRow and @p secondRow of @p strips, @p count
 * vertices from index @p start of rings of @p ring vertices, in batches of up to 36.
 *
 * Per batch it writes at mVifCursor: a header unpacked to the VU (a GIF tag for 2 * n vertices with PRIM 0x5C and
 * registers ST, RGBAQ, XYZ2; the counts; @p dt and @p alphaStart); for row @p firstRow then row @p secondRow one vertex copied inline, then
 * DMA ref UNPACKs of the vertices from @p start up to the ring end and of any that wrap round to index 0; then a VIF
 * MSCAL of the VU1 program at D_3A00 when cPS2GraphicsMan::wakeRibbonFirstFlag was set (it is cleared) or D_3A08
 * otherwise. The inline vertex is vertex @p start on the first batch (which then starts one later) but always vertex 1
 * on later batches, so those send one vertex more than the header counts; the k >= 0 tests guarding it are always true
 * (looks unintended). Batches overlap by one vertex and @p alphaStart grows by @p dt per vertex. The cursor is stored
 * back to mVifCursor. cPS2GraphicsMan::RenderBoardWake calls it for each pair of neighbouring rows.
 *
 * @param strips  the wake's table of vertex rows (3 quadwords per vertex)
 * @param start  index of the first vertex
 * @param ring  number of vertices in each row's ring
 * @param count  number of vertices to draw
 * @param firstRow  index of the strip's first row
 * @param secondRow  index of its second row
 * @param alphaStart  alpha multiplier for the first vertex
 * @param dt  alpha step per vertex
 */
// PORT: uncached (0x30000000) pointers and VU microprogram addresses held in int; 64-bit VIF/GIF words are `ulong`.
void cPS2GraphicsMan::sendWakeRibbon(tBxVertex** strips, int start, int ring, int count, int firstRow, int secondRow,
                                     float alphaStart, float dt)
{
    unsigned int prog = (unsigned int)(cPS2GraphicsMan::wakeRibbonFirstFlag ? D_3A00 : D_3A08) >> 3;
    int prim = 92;
    ulong regs = 1042;
    int first = 1;
    ulong* packetCursor = (ulong*)(mVifCursor | 0x30000000);
    cPS2GraphicsMan::wakeRibbonFirstFlag = 0;
    while (count != 0) {
        int n = count < 37 ? count : 36;
        int headCount = ring - start;
        if (n < headCount) {
            headCount = n;
        }
        int k = 1;
        int wrapCount = n - headCount;
        if (wrapCount < 0) {
            wrapCount = 0;
        }
        if (first) {
            k = start;
            headCount--;
            start++;
        }
        unsigned int unpack = 0x6C000000;
        packetCursor[0] = 0x10000003;
        packetCursor[1] = 0;
        packetCursor[2] = (ulong)0x01000101 << 32;
        packetCursor[3] = (ulong)Unpack_85E0(0, 2, 1, unpack) << 32;
        packetCursor[4] = (ulong)(n * 2) | ((ulong)1 << 15) | ((ulong)1 << 46) | ((ulong)prim << 47) |
               ((ulong)3 << 60);
        packetCursor[5] = regs;
        packetCursor[6] = (ulong)(n * 3) | ((ulong)n << 32);
        packetCursor[7] = (ulong)*(unsigned int*)&dt | ((ulong)*(unsigned int*)&alphaStart << 32);
        packetCursor += 8;
        int addr = 2;
        if (k >= 0) {
            packetCursor[0] = 0x10000004;
            packetCursor[1] = 0;
            packetCursor[2] = (ulong)0x01000101 << 32;
            packetCursor[3] = (ulong)Unpack_85E0(addr, 3, 1, unpack) << 32;
            addr += 3;
            packetCursor += 4;
            *(tBxVertex*)packetCursor = strips[firstRow][k];
            packetCursor += 6;
        }
        if (headCount != 0) {
            int chunkQwords = headCount * 3;
            packetCursor[0] = 0x10000001;
            packetCursor[1] = 0;
            packetCursor[2] = (ulong)0x01000101 << 32;
            packetCursor[3] = (ulong)Unpack_85E0(addr, chunkQwords, 1, unpack) << 32;
            addr += chunkQwords;
            packetCursor[4] = (ulong)(chunkQwords | 0x30000000) | ((ulong)(unsigned int)&strips[firstRow][start] << 32);
            packetCursor[5] = 0;
            packetCursor += 6;
        }
        if (wrapCount != 0) {
            int chunkQwords = wrapCount * 3;
            packetCursor[0] = 0x10000001;
            packetCursor[1] = 0;
            packetCursor[2] = (ulong)0x01000101 << 32;
            packetCursor[3] = (ulong)Unpack_85E0(addr, chunkQwords, 1, unpack) << 32;
            addr += chunkQwords;
            packetCursor[4] = (ulong)(chunkQwords | 0x30000000) | ((ulong)(unsigned int)strips[firstRow] << 32);
            packetCursor[5] = 0;
            packetCursor += 6;
        }
        if (k >= 0) {
            packetCursor[0] = 0x10000004;
            packetCursor[1] = 0;
            packetCursor[2] = (ulong)0x01000101 << 32;
            packetCursor[3] = (ulong)Unpack_85E0(addr, 3, 1, unpack) << 32;
            addr += 3;
            packetCursor += 4;
            *(tBxVertex*)packetCursor = strips[secondRow][k];
            packetCursor += 6;
        }
        if (headCount != 0) {
            int chunkQwords = headCount * 3;
            packetCursor[0] = 0x10000001;
            packetCursor[1] = 0;
            packetCursor[2] = (ulong)0x01000101 << 32;
            packetCursor[3] = (ulong)Unpack_85E0(addr, chunkQwords, 1, unpack) << 32;
            addr += chunkQwords;
            packetCursor[4] = (ulong)(chunkQwords | 0x30000000) |
                              ((ulong)(unsigned int)&strips[secondRow][start] << 32);
            packetCursor[5] = 0;
            packetCursor += 6;
        }
        if (wrapCount != 0) {
            int chunkQwords = wrapCount * 3;
            packetCursor[0] = 0x10000001;
            packetCursor[1] = 0;
            packetCursor[2] = (ulong)0x01000101 << 32;
            packetCursor[3] = (ulong)Unpack_85E0(addr, chunkQwords, 1, unpack) << 32;
            addr += chunkQwords;
            packetCursor[4] = (ulong)(chunkQwords | 0x30000000) | ((ulong)(unsigned int)strips[secondRow] << 32);
            packetCursor[5] = 0;
            packetCursor += 6;
        }
        packetCursor[0] = 0x10000001;
        packetCursor[1] = 0;
        packetCursor[2] = 0;
        packetCursor[3] = (ulong)(prog | 0x14000000) << 32;
        packetCursor += 4;
        count -= n;
        alphaStart += dt * (float)n;
        if (count > 0) {
            start = (start + n - 1) % ring;
            count++;
            first = 0;
        }
    }
    mVifCursor = (unsigned int)packetCursor & 0x0FFFFFFF;
}
#endif

//100%
INCLUDE_ASM("render/ps2graphicsman", cPS2GraphicsMan_GetTexel);
#ifdef SKIP_ASM
// The texture's size in texels (the preview's Tex.Width() / Tex.Height()).
// PORT: 64-bit `ulong` bitfield (GS TEX0 register layout)
static inline int TexWidth_89F0(const tTexInfo* tex) { return 1 << tex->mTEX0Bits.TW; }
static inline int TexHeight_89F0(const tTexInfo* tex) { return 1 << tex->mTEX0Bits.TH; }

static inline int ClampTexel_89F0(int c, int size) { return c < 0 ? 0 : (size < c ? size : c); }

/** Splits a colour word into B, G, R, A, 0 to 255. */
static inline void UnpackTexel_89F0(t4vect& texel, int colour)
{
    texel.w = (float)((colour >> 24) & 0xFF);
    texel.x = (float)((colour >> 16) & 0xFF);
    texel.y = (float)((colour >> 8) & 0xFF);
    texel.z = (float)(colour & 0xFF);
}

/**
 * Reads the colour of a texture at a texture coordinate, bilinearly filtered.
 *
 * Looks the texture up in the texture manager's table (mTexMan); a missing texture gives the colour 1, 1, 0, 1.
 * Otherwise the fractional parts of @p u and @p v are scaled by the texture's width and height, the 2x2 footprint
 * around that point is clamped to 0 .. width / height and its four texels are read: ARGB8888 textures directly, INDEX8S
 * / INDEX4S ones, whose texels lie in the order of a 32-bit upload (GS User's Manual, the block layouts), through their
 * CLUT. Other formats read no texel. The four colours are blended with the bilinear weights and returned as A, R, G, B
 * in 0..1. The filter isn't used.
 *
 * @param textureId  the texture's index
 * @param u  the horizontal texture coordinate; it repeats
 * @param v  the vertical one
 * @return the colour
 */
tARGB cPS2GraphicsMan::GetTexel(unsigned int textureId, float u, float v, int)
{
    tTexInfo* tex = mTexMan->m_pTexInfo[textureId].pTexInfo;
    if (tex == 0) {
        return tARGB(1.0f, 1.0f, 0.0f, 1.0f);
    }
    u -= (float)(int)u;
    v -= (float)(int)v;
    u *= (float)TexWidth_89F0(tex);
    v *= (float)TexHeight_89F0(tex);
    unsigned char* texels = (unsigned char*)tex->mpTexels;
    float u0 = u - 0.5f;
    float u1 = u + 0.5f;
    float v0 = v - 0.5f;
    float v1 = v + 0.5f;
    if (u0 < 0.0f) {
        u0 = 0.0f;
    } else if ((float)TexWidth_89F0(tex) < u0) {
        u0 = (float)TexWidth_89F0(tex);
    }
    if (u1 < 0.0f) {
        u1 = 0.0f;
    } else if ((float)TexWidth_89F0(tex) < u1) {
        u1 = (float)TexWidth_89F0(tex);
    }
    if (v0 < 0.0f) {
        v0 = 0.0f;
    } else if ((float)TexHeight_89F0(tex) < v0) {
        v0 = (float)TexHeight_89F0(tex);
    }
    if (v1 < 0.0f) {
        v1 = 0.0f;
    } else if ((float)TexHeight_89F0(tex) < v1) {
        v1 = (float)TexHeight_89F0(tex);
    }

    // The footprint's columns, then its rows.
    int coord[4];
    coord[0] = ClampTexel_89F0((int)u0, TexWidth_89F0(tex));
    coord[1] = ClampTexel_89F0((int)u1, TexWidth_89F0(tex));
    coord[2] = ClampTexel_89F0((int)v0, TexHeight_89F0(tex));
    coord[3] = ClampTexel_89F0((int)v1, TexHeight_89F0(tex));

    int colour = 0x7FFFFFFF;
    t4Vector texel[4];
    for (int i = 0; i < 4; i++) {
        int bit;
        int x = coord[i >> 1];
        int y = coord[(i & 1) + 2];
        int format = tex->mFormat;
        if (format == GM_TEXEL_ARGB8888) {
            colour = *(int*)(texels + (y * TexWidth_89F0(tex) + x) * 4);
        } else if (format == GM_TEXEL_INDEX8S) {
            int column = ((x >> 7) << 6) + (((x & 0x70) >> 1) + ((x & 7) ^ ((y & 2) << 1) ^ (y & 4)));
            int row = ((y >> 6) << 5) + (((y & 0x3C) >> 1) + (y & 1));
            int low = ((x & 8) << 1) + ((y & 2) << 2);
            y = row;
            x = column;
            bit = (((y * TexWidth_89F0(tex)) / 2 + x) << 5) + low;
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
            bit = (((y * TexWidth_89F0(tex)) / 2 + x) << 5) + low;
            unsigned int index = texels[bit >> 3];
            if (bit & 4) {
                index >>= 4;
            } else {
                index &= 0xF;
            }
            colour = *(int*)((char*)tex->mCLUTData + index * 4);
        }
        UnpackTexel_89F0(texel[i], colour);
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
/**
 * Sets the screen clear colour: mClearColour (+0x6AE0) = the colour's r, g, b times 255 converted (fptoui) and
 * packed as 0x00BBGGRR.
 *
 * @param col  the colour (R, G, B in 0..1)
 */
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
/**
 * Removes the renderer's interrupt handlers before another executable is loaded.
 *
 * Calls DisableIntc(2) and removes the INTC 2 handler (+0x5AC0), then DisableDmac(1) and removes the DMAC 0 handler
 * (+0x5AC4): the same first steps as cPS2GraphicsMan::Purge, leaving the threads and memory alone.
 */
void cPS2GraphicsMan::loadexecpurge()
{
    DisableIntc(2);
    RemoveIntcHandler(2, mIntcHandlerId);
    DisableDmac(1);
    RemoveDmacHandler(0, mDmacHandlerId);
}
#endif
