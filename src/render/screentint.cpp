#include "common.h"
#include "bx/bxutil.h"
#include "bx/math3d.h"
#include "render/2drender.h"
#include "render/bxps2tex.h"
#include "render/lightman.h"
#include "render/ps2graphicsman.h"
#include "render/ps2packet.h"
#include "render/ps2scratchpad.h"
#include "visualfx/visualeffectsman.h"

// The tint over a view's picture (each colour multiplied, then something added), and the lightning.

//100%
INCLUDE_ASM("render/screentint", copyScreenTint__15cPS2GraphicsMani);
#ifdef SKIP_ASM
void cPS2GraphicsMan::copyScreenTint(int idx)
{
    float* tint = mScreenTint[idx];
    tint[0] = cScreenTint::m_ColourR;
    tint[1] = cScreenTint::m_ColourG;
    tint[2] = cScreenTint::m_ColourB;
    tint[3] = cScreenTint::m_FillR;
    tint[4] = cScreenTint::m_FillG;
    tint[5] = cScreenTint::m_FillB;
}
#endif

//100%
INCLUDE_ASM("render/screentint", queueScreenTintPass__15cPS2GraphicsManiPPUlT2);
#ifdef SKIP_ASM
void cPS2GraphicsMan::queueScreenTintPass(int idx, ulong** draws, ulong** uploads)
{
    if (cScreenTint::m_Enable == 0) {
        return;
    }
    if (cScreenTint::m_OverrideWP != 0) {
        copyScreenTint(idx);
    }
    float* tint = mScreenTint[idx];
    if (tint[0] == 1.0f && tint[1] == 1.0f && tint[2] == 1.0f && tint[3] == 0.0f && tint[4] == 0.0f &&
        tint[5] == 0.0f) {
        return;
    }
    cPS2ScratchPad* spr = SPRMan;
    ulong* packet = spr->claimBuffer(*uploads, -1, 0);
    writeScreenTint(idx, &packet);
    *uploads = spr->flushBufferTo(packet, 4);
    mTexMan->appendFixedPacketRef(draws);
}
#endif

//100%
INCLUDE_ASM("render/screentint", writeScreenTint__15cPS2GraphicsManiPPUl);
#ifdef SKIP_ASM
// Draws the picture over itself, multiplied, in strips of 32 pixels; then adds the colour, in the same way.
void cPS2GraphicsMan::writeScreenTint(int idx, ulong** pp)
{
    float* tint = mScreenTint[idx];
    int x = mViewScissor[idx].x;
    int y = mViewScissor[idx].y;
    int stripX, u;
    int width = mViewScissor[idx].w;
    int height = mViewScissor[idx].h;
    int framePage = mCurrentFrameBufferPage;
    int zBufferPage = mCurrentZBufferPage;
    int fillR = (int)(tint[3] * 127.5f);
    int fillG = (int)(tint[4] * 127.5f);
    int offsetX = ((0x1000 - width) / 2 + x) << 4;
    int offsetY = ((0x1000 - height) / 2 + y) << 4;
    int fillB = (int)(tint[5] * 127.5f);
    int numStrips = width / 32;
    u = x;
    stripX = x;
    int hasFill = 0;
    if (fillR > 0 || fillG > 0 || fillB > 0) {
        hasFill = 1;
    }
    ulong* packet = *pp;
    packet += 2;
    int tintWrites = numStrips * 4 + 10;
    int fillWrites = numStrips * 2 + 3;
    packet[0] = GIF_TAG(tintWrites + fillWrites * hasFill, 0, 0, 0, kGIF_PACKED, 1);
    packet[1] = kGIF_AD;
    packet[2] = GS_FRAME((unsigned int)framePage, GetScreenWidth() >> 6, kGS_PSMCT32, 0);
    packet[3] = kGS_FRAME_1;
    packet[4] = GS_ZBUF((unsigned int)zBufferPage, kGS_PSMCT24, 1);
    packet[5] = kGS_ZBUF_1;
    packet[6] = GS_TEST_DEPTH(kGS_ZTST_ALWAYS);
    packet[7] = kGS_TEST_1;
    packet[8] = GS_XYOFFSET(offsetX, offsetY);
    packet[9] = kGS_XYOFFSET_1;
    packet[10] = GS_SCISSOR_RECT(x, y, width, height);
    packet[11] = kGS_SCISSOR_1;
    packet[12] = GS_CLAMP_BOTH;
    packet[13] = kGS_CLAMP_1;
    packet[14] = 0;
    packet[15] = kGS_TEX1_1;
    packet[16] = GS_TEX0((unsigned int)(framePage << 5), GetScreenWidth() >> 6, kGS_PSMCT32, 10, 10, kGS_MODULATE);
    packet[17] = kGS_TEX0_1;
    packet[18] = kGSPrim_Sprite | kGSPrim_Textured | kGSPrim_TexelCoords;
    packet[19] = kGS_PRIM;
    packet[20] = GS_RGBAQ((int)(tint[0] * 127.5f), (int)(tint[1] * 127.5f), (int)(tint[2] * 127.5f), 0x80, GS_Q_ONE);
    packet[21] = kGS_RGBAQ;
    packet += 22;
    for (int i = 0; i < numStrips; i++) {
        packet[0] = GS_UV(u * 16 + 8, y * 16 + 8);
        packet[1] = kGS_UV;
        packet[2] = GS_XYZ(offsetX + stripX * 16, offsetY + y * 16, 0xFFFF);
        packet[3] = kGS_XYZ2;
        packet[4] = GS_UV(u * 16 + 32 * 16 + 8, (y + height) * 16 + 8);
        packet[5] = kGS_UV;
        packet[6] = GS_XYZ(offsetX + stripX * 16 + 32 * 16, offsetY + (y + height) * 16, 0xFFFF);
        packet[7] = kGS_XYZ2;
        packet += 8;
        u += 32;
        stripX += 32;
    }
    if (hasFill) {
        packet[0] = GS_ALPHA(kGSBlend_Source, kGSBlend_Zero, kGSBlend_SourceAlpha, kGSBlend_Dest);
        packet[1] = kGS_ALPHA_1;
        packet[2] = kGSPrim_Sprite | kGSPrim_Blended;
        packet[3] = kGS_PRIM;
        packet[4] = GS_RGBAQ(fillR, fillG, fillB, 0x80, GS_Q_ONE);
        packet[5] = kGS_RGBAQ;
        packet += 6;
        u = x;
        for (int i = 0; i < numStrips; i++) {
            packet[0] = GS_XYZ(offsetX + u * 16, offsetY + y * 16, 0xFFFF);
            packet[1] = kGS_XYZ2;
            packet[2] = GS_XYZ(offsetX + u * 16 + 32 * 16, offsetY + (y + height) * 16, 0xFFFF);
            packet[3] = kGS_XYZ2;
            packet += 4;
            u += 32;
        }
    }
    (*pp)[0] = DMA_TAG(kDMATag_CNT, (packet - *pp) / 2 - 1);
    (*pp)[1] = 0;
    writeWholeFrame(packet);
    *pp = packet;
}
#endif

//100%
INCLUDE_ASM("render/screentint", update__14cRenderToggles);
#ifdef SKIP_ASM
void cRenderToggles::update()
{
    cGraphicsMan_TheGraphicsMan->SetAIUpdatesPerRender(m_AIUpdatesPerRender);
    if (m_ResetStats != 0) {
        m_ResetStats = 0;
    }
}
#endif

//100%
INCLUDE_ASM("render/screentint", update__11cScreenTint);
#ifdef SKIP_ASM
// Once started a flash goes through its parts by m_lightningFrame: it comes, stays, changes and goes. The menu can hold
// it at a frame of its own (m_FrameId).
void cScreenTint::update()
{
    if (m_LightningEnable == 0) {
        return;
    }
    if (m_timeTillThunder > 0) {
        m_timeTillThunder--;
    }
    int frame = m_lightningFrame;
    int heldFrame = m_FrameId;
    if (frame < 0) {
        if (frand() < m_LightningChance * m_LightningChance) {
            DoLightningFlash(frand(0.02f, 2.0f) * 100000.0f);
        }
        return;
    }
    if (heldFrame < 0 || m_LightningFadeIn + m_LightningFadeOut + m_LightningFadeIn2 + m_LightningFadeIn3 < heldFrame) {
        m_lightningFrame = frame + 1;
    } else {
        m_lightningFrame = heldFrame;
    }
    int cur = m_lightningFrame;
    int fadeInFrames = m_LightningFadeIn;
    if (cur <= fadeInFrames) {
        m_lightningBrightness = ((float)cur / (float)fadeInFrames) * m_LightningScale;
        m_redColour = m_LightningColourR;
        m_greenColour = m_LightningColourG;
        m_blueColour = m_LightningColourB;
        m_blendMode = GM_SRCxSRC_ALPHA__DSTxONE_MINUS_SRC_ALPHA;
    } else if (cur <= fadeInFrames + m_LightningFadeOut) {
        m_lightningBrightness = m_LightningScale;
        m_redColour = m_LightningColourR;
        m_greenColour = m_LightningColourG;
        m_blueColour = m_LightningColourB;
        m_blendMode = GM_SRCxSRC_ALPHA__DSTxONE_MINUS_SRC_ALPHA;
    } else if (cur <= fadeInFrames + m_LightningFadeOut + m_LightningFadeIn2) {
        m_lightningBrightness = m_LightningScale2;
        m_redColour = m_LightningColour2R;
        m_greenColour = m_LightningColour2G;
        m_blueColour = m_LightningColour2B;
        m_blendMode = GM_SRCxSRC_ALPHA__DSTxONE_MINUS_SRC_ALPHA;
    } else if (cur <= fadeInFrames + m_LightningFadeOut + m_LightningFadeIn2 + m_LightningFadeIn3) {
        m_lightningBrightness = (1.0f - ((float)cur - (float)fadeInFrames - (float)m_LightningFadeOut
                                         - (float)m_LightningFadeIn2) / (float)m_LightningFadeIn3) * m_LightningScale3;
        m_redColour = m_LightningColour3R;
        m_greenColour = m_LightningColour3G;
        m_blueColour = m_LightningColour3B;
        m_blendMode = GM_SRCxSRC_ALPHA__DSTxONE_MINUS_SRC_ALPHA;
    } else {
        m_lightningFrame = -1;
        m_redColour = m_ColourR;
        m_greenColour = m_ColourG;
        m_blueColour = m_ColourB;
        m_blendMode = GM_SRCxSRC_ALPHA__DSTxONE_MINUS_SRC_ALPHA;
        m_lightningBrightness = 0.0f;
    }
}
#endif

//100%
INCLUDE_ASM("render/screentint", DoLightningFlash);
#ifdef SKIP_ASM
extern "C" void DoLightningFlash(float flashDistance)
{
    if (cScreenTint::m_LightningEnable != 0) {
        cScreenTint::m_lightningFrame = 0;
        cScreenTint::m_lightningBrightness = 0.0f;
        cScreenTint::m_flashDistance = flashDistance;
        cScreenTint::m_timeTillThunder = (int)(flashDistance * (60.0f / 33200.0f));   // sound does 332 m a second
    }
}
#endif

//100%
INCLUDE_ASM("render/screentint", PlayThunder);
#ifdef SKIP_ASM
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
INCLUDE_ASM("render/screentint", render__11cScreenTint);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
void cScreenTint::render()
{
    int isFlashing = 0;
    if (m_LightningEnable != 0) {
        if (m_lightningBrightness != 0.0f) {
            isFlashing = 1;
        }
    }
    if (isFlashing) {
        cPS2GraphicsMan* GrMan = cGraphicsMan_TheGraphicsMan;
        GrMan->PushDrawState();
        GrMan->PushViewport();
        GrMan->PushView();
        GrMan->IdentityView();
        float width;
        float left;
        if (GrMan->cGraphicsMan::mNumViews == 1) {
            width = 640.0f;
            left = 0.0f;
        } else {
            width = 320.0f;
            left = 0.0f;
            if (GrMan->mViewIndex != 0) {
                left = width;
            }
        }
        GrMan->SetViewportOrthographic(left, 0.0f, width, 480.0f, 0.0f, 1.0f, 0, 0);
        GrMan->SetDefaultDrawState();
        GrMan->SetDrawLayer(GM_DRAWLAYER_VISIBILITY);
        GrMan->SetDepthMask(1);
        GrMan->SetPixelTest(GM_DEPTH_ALWAYS, GM_ATEST_NONE, 20);
        GrMan->SetBlendMode((eGMBlendMode)m_blendMode, 0);
        GrMan->SetTexture(sTextureState::kNoTexture, 0);
        tBxVertex verts[4];
        t4Vector corner;
        corner.w = 1.0f;
        corner.x = left;
        corner.y = 0.0f;
        corner.z = 0.0f;
        verts[0].p = corner;
        corner.x = left + width;
        corner.y = 0.0f;
        corner.z = 0.0f;
        verts[1].p = corner;
        corner.x = left;
        corner.y = 480.0f;
        corner.z = 0.0f;
        verts[2].p = corner;
        corner.x = left + width;
        corner.y = 480.0f;
        corner.z = 0.0f;
        verts[3].p = corner;
        if (isFlashing) {
            float alpha = m_lightningBrightness;
            int r = (int)(alpha * m_redColour * 255.0f);
            int g = (int)(alpha * m_greenColour * 255.0f);
            int b = (int)(alpha * m_blueColour * 255.0f);
            int a = (int)(alpha * 255.0f);
            for (int i = 0; i < 4; i++) {
                verts[i].r = r;
                verts[i].g = g;
                verts[i].b = b;
                verts[i].a = a;
                verts[i].one = 1.0f;
            }
            GrMan->RenderTriStrip(4, verts, 0);
        }
        GrMan->PopView();
        GrMan->PopViewport();
        GrMan->PopDrawState();
    }
}
#endif
