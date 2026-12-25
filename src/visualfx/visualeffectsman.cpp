#include "common.h"
#include "worldpainter/worldpainterquery.h"
#include "visualfx/renderstateman.h"
#include "main/game.h"
#include "ai/rider.h"
#include "visualfx/visualeffectsman.h"
#include "visualfx/aivisualeffectsman.h"
#include "visualfx/avalanche.h"
#include "ai/riderhandler.h"
#include "render/ps2graphicsman.h"
#include "main/ssxapp.h"
#include "replay/replay.h"
#include "ai/ai.h"
#include "fe/ovstate.h"

//100%
INCLUDE_ASM("visualfx/visualeffectsman", visualEffectsMan);
#ifdef SKIP_ASM
/**
 * Returns the visual effects manager (gVisualEffectsMan), which cVisualEffectsMan_cVisualEffectsMan records.
 *
 * Nothing in the retail code references it.
 *
 * @return the manager
 */
extern "C" cVisualEffectsMan* visualEffectsMan(void) {
    return gVisualEffectsMan;
}
#endif

//100%
INCLUDE_ASM("visualfx/visualeffectsman", cVisualEffectsMan_cVisualEffectsMan);
#ifdef SKIP_ASM
struct sShadowCfg_002EFF98 {
    int texIndex;
};
extern sShadowCfg_002EFF98 cBoardTrail_m_Texture;

/**
 * Constructs the visual-effects manager base: empty effect slots, default effect textures, global pointer.
 *
 * g++ sets the vtable (+0x44); the constructor clears the 17 effect-object slots, stores 0x37 in
 * cBoardTrail_m_Texture and 0x30 in cLightGlow::m_Texture and makes itself the manager gVisualEffectsMan. On the
 * graphics manager it sets view 6's specular, patch specular, snow sparkle and rim texture ids (0x2E, 0x31, 0x44,
 * 0x2F) and zeroes views 6 and 7 of the per-view arrays m_isInNIS through m_ScreenTintOffsetB.
 */
cVisualEffectsMan::cVisualEffectsMan()
    : m_RenderToggles(0), m_VisualEffectsTest(0), m_LightGlow(0), m_Plants(0), m_DepthFog(0), m_HeightFog(0),
      m_DetailSystem(0), m_ScreenTint(0), m_Shadow(0), m_SnowSurface(0), m_BoardTrail(0), m_Flags(0),
      m_PowerUpFXToggles(0), m_SnowfallToggles(0), m_SplashToggles(0), m_Tube(0), m_PathArrow(0)
{
    cBoardTrail_m_Texture.texIndex = 55;
    cLightGlow::m_Texture = 0x30;
    gVisualEffectsMan = this;
    cGraphicsMan* graphicsMan = cGraphicsMan_TheGraphicsMan;
    graphicsMan->m_SpecularTextureId[6] = 46;
    graphicsMan->m_PatchSpecularTextureId[6] = 49;
    graphicsMan->m_RimTextureId[6] = 47;
    graphicsMan->m_SnowSparkleTextureId[6] = 68;
    graphicsMan->m_isInNIS[6] = 0;
    graphicsMan->m_isInNIS[7] = 0;
    graphicsMan->m_SnowSparkleDensity[6] = 0.0f;
    graphicsMan->m_SnowSparkleDensity[7] = 0.0f;
    graphicsMan->m_DrawDistance[6] = 0.0f;
    graphicsMan->m_DrawDistance[7] = 0.0f;
    graphicsMan->m_FogDensity[6] = 0.0f;
    graphicsMan->m_FogDensity[7] = 0.0f;
    graphicsMan->m_FogColourR[6] = 0.0f;
    graphicsMan->m_FogColourR[7] = 0.0f;
    graphicsMan->m_FogColourG[6] = 0.0f;
    graphicsMan->m_FogColourG[7] = 0.0f;
    graphicsMan->m_FogColourB[6] = 0.0f;
    graphicsMan->m_FogColourB[7] = 0.0f;
    graphicsMan->m_FogNear[6] = 0.0f;
    graphicsMan->m_FogNear[7] = 0.0f;
    graphicsMan->m_FogFar[6] = 0.0f;
    graphicsMan->m_FogFar[7] = 0.0f;
    graphicsMan->m_ScreenTintScaleR[6] = 0.0f;
    graphicsMan->m_ScreenTintScaleR[7] = 0.0f;
    graphicsMan->m_ScreenTintScaleG[6] = 0.0f;
    graphicsMan->m_ScreenTintScaleG[7] = 0.0f;
    graphicsMan->m_ScreenTintScaleB[6] = 0.0f;
    graphicsMan->m_ScreenTintScaleB[7] = 0.0f;
    graphicsMan->m_ScreenTintOffsetR[6] = 0.0f;
    graphicsMan->m_ScreenTintOffsetR[7] = 0.0f;
    graphicsMan->m_ScreenTintOffsetG[6] = 0.0f;
    graphicsMan->m_ScreenTintOffsetG[7] = 0.0f;
    graphicsMan->m_ScreenTintOffsetB[6] = 0.0f;
    graphicsMan->m_ScreenTintOffsetB[7] = 0.0f;
}
#endif

//100%
INCLUDE_ASM("visualfx/visualeffectsman", cVisualEffectsMan_commonUpdate);
#ifdef SKIP_ASM
// tARGB (alpha first, then red, green, blue) with a const float& constructor (ctor only).
struct tARGBCtor : tARGB {
    tARGBCtor(const float& ia, const float& ir, const float& ig, const float& ib)
    {
        A = ia;
        R = ir;
        G = ig;
        B = ib;
    }
};


/**
 * Pulls one camera's visual-effect settings from the render-state manager into the effect systems.
 *
 * Unless cDepthFog::m_OverrideWP is set, the fog density, near and far planes and colour come from the matching
 * queries; unless cScreenTint::m_OverrideWP is set, the tint scale and fill colours and the lightning chance do too
 * (lightning is enabled when the game's Replay state is kGamePlayback or cReplay::isRecording says so); unless
 * cLightGlow::m_OverrideWP is set, the light-glow intensities and scales do. The in-NIS flag and the remaining
 * per-camera values are stored per @p i in the graphics context.
 *
 * @param i  which camera's render state to use (On Tour cameraId)
 */
void cVisualEffectsMan::commonUpdate(int i)
{
    cPS2GraphicsMan* ctx = cGraphicsMan_TheGraphicsMan;
    if (cDepthFog::m_OverrideWP == 0) {
        tARGB* dst = &cDepthFog::m_Colour;
        cDepthFog::m_Density = cRenderStateMan::FogDensity(i);
        cDepthFog::m_Exponent = 1;
        cDepthFog::m_NearPlane = cRenderStateMan::FogNear(i);
        cDepthFog::m_FarPlane = cRenderStateMan::FogFar(i);
        float fogRed = cRenderStateMan::FogColourR(i);
        float fogGreen = cRenderStateMan::FogColourG(i);
        float fogBlue = cRenderStateMan::FogColourB(i);
        *dst = tARGBCtor(1.0f, fogRed, fogGreen, fogBlue);
    }
    if (cScreenTint::m_OverrideWP == 0) {
        cScreenTint::m_ColourR = cRenderStateMan::ScreenTintScaleR(i);
        cScreenTint::m_ColourG = cRenderStateMan::ScreenTintScaleG(i);
        cScreenTint::m_ColourB = cRenderStateMan::ScreenTintScaleB(i);
        cScreenTint::m_FillR = cRenderStateMan::ScreenTintOffsetR(i);
        cScreenTint::m_FillG = cRenderStateMan::ScreenTintOffsetG(i);
        cScreenTint::m_FillB = cRenderStateMan::ScreenTintOffsetB(i);
        cScreenTint::m_LightningChance = cRenderStateMan::LightningChance(i);
        int on = 0;
        int* st = *(int**)(*(char**)((char*)SSXApp + 0x84) + 0x28);
        if (*st == kGamePlayback || ((cReplay*)st)->isRecording())
            on = 1;
        cScreenTint::m_LightningEnable = on;
    }
    if (cLightGlow::m_OverrideWP == 0) {
        cLightGlow::m_PS2MinIntensity = cRenderStateMan::LightGlowCutoff(i);
        cLightGlow::m_PS2ModIntensity = cRenderStateMan::LightGlowCutoffScale(i);
        cLightGlow::m_PS2CopyIntensity = cRenderStateMan::LightGlowCopyIntensity(i);
        cLightGlow::m_PS2FrameSrcScale = cRenderStateMan::LightGlowSourceIntensity(i);
        cLightGlow::m_PS2FrameDstScale = cRenderStateMan::LightGlowFrameIntensity(i);
        cLightGlow::m_PS2IntensityTex2 = cRenderStateMan::LightGlowBlend2(i);
        cLightGlow::m_PS2IntensityTex3 = cRenderStateMan::LightGlowBlend3(i);
    }
    ctx->m_isInNIS[i] = cRenderStateMan::m_inNIS;
    ctx->m_SnowSparkleDensity[i] = cRenderStateMan::SnowSparkleDensity(i);
    ctx->m_DrawDistance[i] = cRenderStateMan::DrawDistance(i);
    ctx->m_FogDensity[i] = cRenderStateMan::FogDensity(i);
    ctx->m_FogColourR[i] = cRenderStateMan::FogColourR(i);
    ctx->m_FogColourG[i] = cRenderStateMan::FogColourG(i);
    ctx->m_FogColourB[i] = cRenderStateMan::FogColourB(i);
    ctx->m_FogNear[i] = cRenderStateMan::FogNear(i);
    ctx->m_FogFar[i] = cRenderStateMan::FogFar(i);
    ctx->m_ScreenTintScaleR[i] = cRenderStateMan::ScreenTintScaleR(i);
    ctx->m_ScreenTintScaleG[i] = cRenderStateMan::ScreenTintScaleG(i);
    ctx->m_ScreenTintScaleB[i] = cRenderStateMan::ScreenTintScaleB(i);
    ctx->m_ScreenTintOffsetR[i] = cRenderStateMan::ScreenTintOffsetR(i);
    ctx->m_ScreenTintOffsetG[i] = cRenderStateMan::ScreenTintOffsetG(i);
    ctx->m_ScreenTintOffsetB[i] = cRenderStateMan::ScreenTintOffsetB(i);
}
#endif
