#include "common.h"
#include "render/bxps2tex.h"
#include "render/ps2scratchpad.h"
#include "bx/math3d.h"
#include "render/2drender.h"
#include "render/ps2lightman.h"
#include "render/font.h"
#include "render/ps2graphicsman.h"
#include "visualfx/visualeffectsman.h"
#include "bx/bxutil.h"
#include "bx/memory.h"
#include "render/lightman.h"

//100%
INCLUDE_ASM("render/screentint", cPS2GraphicsMan_copyScreenTint);
#ifdef SKIP_ASM
/**
 * Copies the screen-tint colour and fill tweak values into the graphics manager's tint entry for view @p idx.
 *
 * Writes cScreenTint::m_ColourR/G/B and cScreenTint::m_FillR/G/B to the 0x18-byte entry at +0x6CA4 + @p idx * 0x18.
 * Callers: cPS2GraphicsMan_queueScreenTintPass (when cScreenTint::m_OverrideWP is set) and
 * cPS2GraphicsMan_UpdateFullScreenEffects.
 *
 * @param idx  the view index
 */
void cPS2GraphicsMan::copyScreenTint(int idx)
{
    float* entry = mScreenTint[idx];
    entry[0] = cScreenTint::m_ColourR;
    entry[1] = cScreenTint::m_ColourG;
    entry[2] = cScreenTint::m_ColourB;
    entry[3] = cScreenTint::m_FillR;
    entry[4] = cScreenTint::m_FillG;
    entry[5] = cScreenTint::m_FillB;
}
#endif

//100%
INCLUDE_ASM("render/screentint", cPS2GraphicsMan_queueScreenTintPass);
#ifdef SKIP_ASM
// PORT: cPS2ScratchPad_flushBufferTo is declared void in this unit, but it returns its tail call's
// value and this caller uses it; bind an int-returning view to the same symbol.
extern "C" int cPS2ScratchPad_flushBufferTo_r(void* self, int end, int arg) __asm__("cPS2ScratchPad_flushBufferTo");

/**
 * Queues the screen-tint full-screen pass for view @p idx on the scratchpad DMA ring.
 *
 * Returns at once unless cScreenTint::m_Enable; refreshes the entry first (cPS2GraphicsMan_copyScreenTint) when
 * cScreenTint::m_OverrideWP is set, and skips the neutral setting colour (1, 1, 1) with fill (0, 0, 0). Otherwise it
 * claims a buffer (cPS2ScratchPad_claimBuffer), lets func_003905E8 write the pass, flushes it
 * (cPS2ScratchPad_flushBufferTo, result into *@p addr) and calls
 * cTextureMan_appendFixedPacketRef(mTexMan, @p pkt). Caller: cPS2DeferManager_buildDmaChains.
 *
 * @param idx  the view index
 * @param pkt  passed to cTextureMan_appendFixedPacketRef
 * @param addr  in/out: the DMA ring's current main-memory address
 */
void cPS2GraphicsMan::queueScreenTintPass(int idx, void* pkt, int* addr)
{
    if (cScreenTint::m_Enable == 0) {
        return;
    }
    if (cScreenTint::m_OverrideWP != 0) {
        copyScreenTint(idx);
    }
    float* tint = mScreenTint[idx];
    if (tint[0] == 1.0f && tint[1] == 1.0f && tint[2] == 1.0f && tint[3] == 0.0f && tint[4] == 0.0f && tint[5] == 0.0f) {
        return;
    }
    cPS2ScratchPad* ring = (cPS2ScratchPad*)SPRMan;
    int mark = ring->claimBuffer(*addr, -1, 0);
    func_003905E8(this, idx, &mark);
    *addr = cPS2ScratchPad_flushBufferTo_r(ring, mark, 4);
    mTexMan->appendFixedPacketRef((ulong**)pkt);
}
#endif

INCLUDE_ASM("render/screentint", func_003905E8);

//100%
INCLUDE_ASM("render/screentint", cRenderToggles_update);
#ifdef SKIP_ASM
/**
 * Passes cRenderToggles::m_AIUpdatesPerRender (menu "AI Frames per Render Frame") to vtable slot 16
 * (cGraphicsMan_SetAIUpdatesPerRender) and clears cRenderToggles::m_ResetStats (menu
 * "Reset Stats") when it is set.
 *
 * Slot 2 of vtable cRenderToggles_vtbl (the object allocated as "RenderToggles").
 */
void cRenderToggles::update()
{
    cPS2GraphicsMan* mgr = cGraphicsMan_TheGraphicsMan;
    mgr->SetAIUpdatesPerRender(cRenderToggles::m_AIUpdatesPerRender);
    if (cRenderToggles::m_ResetStats != 0) {
        cRenderToggles::m_ResetStats = 0;
    }
}
#endif

//100%
INCLUDE_ASM("render/screentint", cScreenTint_update);
#ifdef SKIP_ASM
static inline float RandF_0C60()
{
    union {
        int i;
        float f;
    } u;
    u.i = ((int)BXrand() & 0x7FFFFF) | 0x3F800000;
    return u.f - 1.0f;
}

static inline float RandRange_0C60(float lo, float hi)
{
    return RandF_0C60() * (hi - lo) + lo;
}

/**
 * Runs the lightning flash: counts down to thunder, may start a new flash, and sets the flash brightness and colour for
 * the current frame.
 *
 * Does nothing unless cScreenTint::m_LightningEnable. cScreenTint::m_timeTillThunder (frames until thunder) counts
 * down to 0. While no flash runs (cScreenTint::m_lightningFrame < 0) a random draw below
 * cScreenTint::m_LightningChance squared starts one through DoLightningFlash with
 * a random distance of 2000 to 200000. Otherwise the frame advances (or holds at cScreenTint::m_FrameId when that is a
 * valid frame) and picks the phase: fade in over cScreenTint::m_LightningFadeIn frames to brightness
 * cScreenTint::m_LightningScale (colour cScreenTint::m_LightningColourR..3C), hold for
 * cScreenTint::m_LightningFadeOut, an inverse phase of cScreenTint::m_LightningFadeIn2 at
 * cScreenTint::m_LightningScale2 (colour cScreenTint::m_LightningColour2R..48), and fade out over
 * cScreenTint::m_LightningFadeIn3 from cScreenTint::m_LightningScale3 (colour cScreenTint::m_LightningColour3R..54);
 * after that the frame returns to -1 with the tint colour cScreenTint::m_ColourR/G/B
 * and brightness 0. Each step sets blend mode cScreenTint::m_blendMode = 5.
 *
 * Slot 2 of vtable cScreenTint_vtbl (the object allocated as "ScreenTint").
 */
void cScreenTint::update()
{
    if (cScreenTint::m_LightningEnable == 0) {
        return;
    }
    if (cScreenTint::m_timeTillThunder > 0) {
        cScreenTint::m_timeTillThunder--;
    }
    int lightFrame = cScreenTint::m_lightningFrame;
    int trig = cScreenTint::m_FrameId;
    if (lightFrame < 0) {
        if (RandF_0C60() < cScreenTint::m_LightningChance * cScreenTint::m_LightningChance) {
            DoLightningFlash(RandRange_0C60(0.02f, 2.0f) * 100000.0f);
        }
        return;
    }
    if (trig < 0 || cScreenTint::m_LightningFadeIn + cScreenTint::m_LightningFadeOut
            + cScreenTint::m_LightningFadeIn2 + cScreenTint::m_LightningFadeIn3 < trig) {
        cScreenTint::m_lightningFrame = lightFrame + 1;
    } else {
        cScreenTint::m_lightningFrame = trig;
    }
    int cur = cScreenTint::m_lightningFrame;
    int fadeInFrames = cScreenTint::m_LightningFadeIn;
    if (cur <= fadeInFrames) {
        cScreenTint::m_lightningBrightness = ((float)cur / (float)fadeInFrames) * cScreenTint::m_LightningScale;
        cScreenTint::m_redColour = cScreenTint::m_LightningColourR;
        cScreenTint::m_greenColour = cScreenTint::m_LightningColourG;
        cScreenTint::m_blueColour = cScreenTint::m_LightningColourB;
        cScreenTint::m_blendMode = 5;
    } else if (cur <= fadeInFrames + cScreenTint::m_LightningFadeOut) {
        cScreenTint::m_lightningBrightness = cScreenTint::m_LightningScale;
        cScreenTint::m_redColour = cScreenTint::m_LightningColourR;
        cScreenTint::m_greenColour = cScreenTint::m_LightningColourG;
        cScreenTint::m_blueColour = cScreenTint::m_LightningColourB;
        cScreenTint::m_blendMode = 5;
    } else if (cur <= fadeInFrames + cScreenTint::m_LightningFadeOut + cScreenTint::m_LightningFadeIn2) {
        cScreenTint::m_lightningBrightness = cScreenTint::m_LightningScale2;
        cScreenTint::m_redColour = cScreenTint::m_LightningColour2R;
        cScreenTint::m_greenColour = cScreenTint::m_LightningColour2G;
        cScreenTint::m_blueColour = cScreenTint::m_LightningColour2B;
        cScreenTint::m_blendMode = 5;
    } else if (cur <= fadeInFrames + cScreenTint::m_LightningFadeOut + cScreenTint::m_LightningFadeIn2
            + cScreenTint::m_LightningFadeIn3) {
        cScreenTint::m_lightningBrightness = (1.0f - ((float)cur - (float)fadeInFrames
                                                     - (float)cScreenTint::m_LightningFadeOut
                                                     - (float)cScreenTint::m_LightningFadeIn2)
                                                    / (float)cScreenTint::m_LightningFadeIn3)
                                            * cScreenTint::m_LightningScale3;
        cScreenTint::m_redColour = cScreenTint::m_LightningColour3R;
        cScreenTint::m_greenColour = cScreenTint::m_LightningColour3G;
        cScreenTint::m_blueColour = cScreenTint::m_LightningColour3B;
        cScreenTint::m_blendMode = 5;
    } else {
        cScreenTint::m_lightningFrame = -1;
        cScreenTint::m_redColour = cScreenTint::m_ColourR;
        cScreenTint::m_greenColour = cScreenTint::m_ColourG;
        cScreenTint::m_blueColour = cScreenTint::m_ColourB;
        cScreenTint::m_blendMode = 5;
        cScreenTint::m_lightningBrightness = 0.0f;
    }
}
#endif

//100%
INCLUDE_ASM("render/screentint", DoLightningFlash);
#ifdef SKIP_ASM
/**
 * Starts a lightning flash at distance @p flashDistance when lightning is enabled.
 *
 * Sets the flash frame cScreenTint::m_lightningFrame and brightness cScreenTint::m_lightningBrightness to 0, stores @p
 * flashDistance in cScreenTint::m_flashDistance and sets the thunder
 * countdown cScreenTint::m_timeTillThunder to (int)(@p flashDistance * 0.0018072289). Callers: cScreenTint_update and
 * LightningFunc.
 *
 * @param flashDistance  the flash distance; larger values delay the thunder
 */
extern "C" void DoLightningFlash(float flashDistance)
{
    if (cScreenTint::m_LightningEnable != 0) {
        cScreenTint::m_lightningFrame = 0;
        cScreenTint::m_lightningBrightness = 0.0f;
        cScreenTint::m_flashDistance = flashDistance;
        cScreenTint::m_timeTillThunder = (int)(flashDistance * 0.0018072289f);
    }
}
#endif

//100%
INCLUDE_ASM("render/screentint", PlayThunder);
#ifdef SKIP_ASM
/**
 * Reports once that the thunder of the last lightning flash is due.
 *
 * When cScreenTint::m_LightningEnable is set and the countdown cScreenTint::m_timeTillThunder has reached 0, sets it to
 * -1 and returns true. Caller: cSSXAudio_Update (audio).
 *
 * @return true on the frame the thunder is due, else false
 */
extern "C" bool PlayThunder()
{
    if (cScreenTint::m_LightningEnable != 0 && cScreenTint::m_timeTillThunder == 0) {
        cScreenTint::m_timeTillThunder = -1;
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("render/screentint", cScreenTint_render);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
struct sGs_0F20 {
    unsigned int w0;
    unsigned int f4_0 : 2;
    unsigned int f4_2 : 5;
    unsigned int f4_7 : 5;
    unsigned int f4_12 : 8;
    unsigned int f4_20 : 2;
    unsigned int f4_22 : 1;
    unsigned int f4_23 : 2;
    unsigned int f4_25 : 7;
    unsigned int f8_0 : 5;
    unsigned int f8_5 : 5;
    unsigned int f8_10 : 19;
    unsigned int f8_29 : 3;
    unsigned int wC;
    unsigned int f10 : 16;
    unsigned int f10hi : 16;
    void SetF22(int v) { f4_22 = v; }
    void SetF2(int v) { int* w = (int*)((char*)this + 4); *w = (*w & ~0x7C) | ((v << 2) & 0x7C); }
};



extern sGs_0F20 sDrawState_s_defaultDrawState_0F20 __asm__("sDrawState_s_defaultDrawState");

// A graphics manager's current draw state by bit field, and a push of a copy of it (its draw-state stack).
static inline sGs_0F20* drawState_0F20(cPS2GraphicsMan* graphicsMan)
{
    return (sGs_0F20*)graphicsMan->m_pCurrentDrawState;
}
static inline void pushDrawState_0F20(cPS2GraphicsMan* graphicsMan)
{
    graphicsMan->m_pCurrentDrawState[1] = graphicsMan->m_pCurrentDrawState[0];
    graphicsMan->m_pCurrentDrawState++;
}

/**
 * Draws the lightning flash as a full-screen quad when lightning is enabled and the flash brightness is non-zero.
 *
 * Pushes a draw state copied from sDrawState_s_defaultDrawState with blend mode cScreenTint::m_blendMode and no
 * texture, then PushViewport, PushView and IdentityView, and an orthographic viewport through slot 26
 * (cPS2GraphicsMan_SetViewportOrthographic). The quad is 640 x 480, or the left or right 320-pixel half when mNumViews
 * is not 1 (mViewIndex picks the half). Its colour is brightness * cScreenTint::m_redColour/A4/A8 * 255 with alpha
 * brightness * 255, drawn with slot 71 (cPS2GraphicsMan_RenderTriStrip); then PopView, PopViewport and the draw state
 * is popped. Slot 3 of vtable cScreenTint_vtbl (the object allocated as "ScreenTint").
 */
void cScreenTint::render()
{
    int flag = 0;
    if (cScreenTint::m_LightningEnable != 0) {
        if (cScreenTint::m_lightningBrightness != 0.0f) {
            flag = 1;
        }
    }
    if (flag) {
        cPS2GraphicsMan* ps2GraphicsMan = cGraphicsMan_TheGraphicsMan;
        pushDrawState_0F20(ps2GraphicsMan);
        ps2GraphicsMan->PushViewport();
        ps2GraphicsMan->PushView();
        ps2GraphicsMan->IdentityView();
        float quadWidth;
        float quadLeft;
        if (ps2GraphicsMan->cGraphicsMan::mNumViews == 1) {
            quadWidth = 640.0f;
            quadLeft = 0.0f;
        } else {
            quadWidth = 320.0f;
            quadLeft = 0.0f;
            if (ps2GraphicsMan->mViewIndex != 0) {
                quadLeft = quadWidth;
            }
        }
        ps2GraphicsMan->SetViewportOrthographic(quadLeft, 0.0f, quadWidth, 480.0f, 0.0f, 1.0f, 0, 0);
        *drawState_0F20(ps2GraphicsMan) = sDrawState_s_defaultDrawState_0F20;
        drawState_0F20(ps2GraphicsMan)->f8_5 = 5;
        drawState_0F20(ps2GraphicsMan)->SetF22(1);
        drawState_0F20(ps2GraphicsMan)->f4_23 = 2;
        drawState_0F20(ps2GraphicsMan)->f4_20 = 0;
        drawState_0F20(ps2GraphicsMan)->f4_12 = 20;
        drawState_0F20(ps2GraphicsMan)->SetF2(cScreenTint::m_blendMode);
        *ps2GraphicsMan->m_pCurrentDrawState->m_textureState.m_texid = -1;
        tBxVertex verts[4];
        t4Vector corner;
        corner.x = quadLeft;
        corner.z = 0.0f;
        corner.y = 0.0f;
        corner.w = 1.0f;
        (*(&verts[0].p)) = corner;
        corner.x = quadLeft + quadWidth;
        corner.z = 0.0f;
        corner.y = 0.0f;
        (*(&verts[1].p)) = corner;
        corner.x = quadLeft;
        corner.z = 0.0f;
        corner.y = 480.0f;
        (*(&verts[2].p)) = corner;
        corner.x = quadLeft + quadWidth;
        corner.z = 0.0f;
        corner.y = 480.0f;
        (*(&verts[3].p)) = corner;
        if (flag) {
            float al = cScreenTint::m_lightningBrightness;
            int red = (int)(al * cScreenTint::m_redColour * 255.0f);
            int gg = (int)(al * cScreenTint::m_greenColour * 255.0f);
            int bb = (int)(al * cScreenTint::m_blueColour * 255.0f);
            int aa = (int)(al * 255.0f);
            for (int i = 0; i < 4; i++) {
                verts[i].r = red;
                verts[i].g = gg;
                verts[i].b = bb;
                verts[i].a = aa;
                verts[i].one = 1.0f;
            }
            ps2GraphicsMan->RenderTriStrip(4, verts, 0);
        }
        ps2GraphicsMan->PopView();
        ps2GraphicsMan->PopViewport();
        ps2GraphicsMan->m_pCurrentDrawState--;
    }
}
#endif
