#include "common.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "render/ps2graphicsman.h"
#include "replay/replay.h"
#include "visualfx/fxloader.h"
#include "visualfx/renderstateman.h"
#include "visualfx/visualeffectsman.h"

//100%
INCLUDE_ASM("visualfx/visualeffectsman", visualEffectsMan);
#ifdef SKIP_ASM
extern "C" cVisualEffectsMan* visualEffectsMan(void) {
    return gVisualEffectsMan;
}
#endif

//100%
INCLUDE_ASM("visualfx/visualeffectsman", __17cVisualEffectsMan);
#ifdef SKIP_ASM
cVisualEffectsMan::cVisualEffectsMan()
    : m_RenderToggles(0), m_VisualEffectsTest(0), m_LightGlow(0), m_Plants(0), m_DepthFog(0), m_HeightFog(0),
      m_DetailSystem(0), m_ScreenTint(0), m_Shadow(0), m_SnowSurface(0), m_BoardTrail(0), m_Flags(0),
      m_PowerUpFXToggles(0), m_SnowfallToggles(0), m_SplashToggles(0), m_Tube(0), m_PathArrow(0)
{
    cBoardTrail::Texture() = kEffectTex_BoardTrail;
    cLightGlow::m_Texture = kEffectTex_Glow;
    gVisualEffectsMan = this;
    cGraphicsMan* gfx = cGraphicsMan_TheGraphicsMan;
    gfx->m_SpecularTextureId[eRSCamera0] = kEffectTex_Specular;
    gfx->m_PatchSpecularTextureId[eRSCamera0] = kEffectTex_PatchSpecular;
    gfx->m_RimTextureId[eRSCamera0] = kEffectTex_Rim;
    gfx->m_SnowSparkleTextureId[eRSCamera0] = kEffectTex_Glitter;
    gfx->m_isInNIS[eRSCamera0] = 0;
    gfx->m_isInNIS[eRSCamera1] = 0;
    gfx->m_SnowSparkleDensity[eRSCamera0] = 0.0f;
    gfx->m_SnowSparkleDensity[eRSCamera1] = 0.0f;
    gfx->m_DrawDistance[eRSCamera0] = 0.0f;
    gfx->m_DrawDistance[eRSCamera1] = 0.0f;
    gfx->m_FogDensity[eRSCamera0] = 0.0f;
    gfx->m_FogDensity[eRSCamera1] = 0.0f;
    gfx->m_FogColourR[eRSCamera0] = 0.0f;
    gfx->m_FogColourR[eRSCamera1] = 0.0f;
    gfx->m_FogColourG[eRSCamera0] = 0.0f;
    gfx->m_FogColourG[eRSCamera1] = 0.0f;
    gfx->m_FogColourB[eRSCamera0] = 0.0f;
    gfx->m_FogColourB[eRSCamera1] = 0.0f;
    gfx->m_FogNear[eRSCamera0] = 0.0f;
    gfx->m_FogNear[eRSCamera1] = 0.0f;
    gfx->m_FogFar[eRSCamera0] = 0.0f;
    gfx->m_FogFar[eRSCamera1] = 0.0f;
    gfx->m_ScreenTintScaleR[eRSCamera0] = 0.0f;
    gfx->m_ScreenTintScaleR[eRSCamera1] = 0.0f;
    gfx->m_ScreenTintScaleG[eRSCamera0] = 0.0f;
    gfx->m_ScreenTintScaleG[eRSCamera1] = 0.0f;
    gfx->m_ScreenTintScaleB[eRSCamera0] = 0.0f;
    gfx->m_ScreenTintScaleB[eRSCamera1] = 0.0f;
    gfx->m_ScreenTintOffsetR[eRSCamera0] = 0.0f;
    gfx->m_ScreenTintOffsetR[eRSCamera1] = 0.0f;
    gfx->m_ScreenTintOffsetG[eRSCamera0] = 0.0f;
    gfx->m_ScreenTintOffsetG[eRSCamera1] = 0.0f;
    gfx->m_ScreenTintOffsetB[eRSCamera0] = 0.0f;
    gfx->m_ScreenTintOffsetB[eRSCamera1] = 0.0f;
}
#endif

//100%
INCLUDE_ASM("visualfx/visualeffectsman", commonUpdate__17cVisualEffectsMan19eRenderStateQueryId);
#ifdef SKIP_ASM
// Copies a camera's settings from the world into the effects and the graphics manager, but for those that the debug
// menu has taken over (OverrideWP).
void cVisualEffectsMan::commonUpdate(eRenderStateQueryId i)
{
    cPS2GraphicsMan* gfx = cGraphicsMan_TheGraphicsMan;
    if (cDepthFog::m_OverrideWP == 0) {
        tARGB& colour = cDepthFog::m_Colour;    // through references, as EA's accessors return them
        cDepthFog::m_Density = cRenderStateMan::FogDensity(i);
        cDepthFog::m_Exponent = 1;
        cDepthFog::m_NearPlane = cRenderStateMan::FogNear(i);
        cDepthFog::m_FarPlane = cRenderStateMan::FogFar(i);
        float red = cRenderStateMan::FogColourR(i);
        float green = cRenderStateMan::FogColourG(i);
        float blue = cRenderStateMan::FogColourB(i);
        colour = tARGB(1.0f, red, green, blue);
    }
    if (cScreenTint::m_OverrideWP == 0) {
        cScreenTint::m_ColourR = cRenderStateMan::ScreenTintScaleR(i);
        cScreenTint::m_ColourG = cRenderStateMan::ScreenTintScaleG(i);
        cScreenTint::m_ColourB = cRenderStateMan::ScreenTintScaleB(i);
        cScreenTint::m_FillR = cRenderStateMan::ScreenTintOffsetR(i);
        cScreenTint::m_FillG = cRenderStateMan::ScreenTintOffsetG(i);
        cScreenTint::m_FillB = cRenderStateMan::ScreenTintOffsetB(i);
        float& lightningChance = cScreenTint::m_LightningChance;
        lightningChance = cRenderStateMan::LightningChance(i);
        cReplay* replay = SSXApp->Game->Replay;
        cScreenTint::m_LightningEnable = replay->State == kGamePlayback || replay->isRecording();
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
    gfx->m_isInNIS[i] = cRenderStateMan::m_inNIS;
    gfx->m_SnowSparkleDensity[i] = cRenderStateMan::SnowSparkleDensity(i);
    gfx->m_DrawDistance[i] = cRenderStateMan::DrawDistance(i);
    gfx->m_FogDensity[i] = cRenderStateMan::FogDensity(i);
    gfx->m_FogColourR[i] = cRenderStateMan::FogColourR(i);
    gfx->m_FogColourG[i] = cRenderStateMan::FogColourG(i);
    gfx->m_FogColourB[i] = cRenderStateMan::FogColourB(i);
    gfx->m_FogNear[i] = cRenderStateMan::FogNear(i);
    gfx->m_FogFar[i] = cRenderStateMan::FogFar(i);
    gfx->m_ScreenTintScaleR[i] = cRenderStateMan::ScreenTintScaleR(i);
    gfx->m_ScreenTintScaleG[i] = cRenderStateMan::ScreenTintScaleG(i);
    gfx->m_ScreenTintScaleB[i] = cRenderStateMan::ScreenTintScaleB(i);
    gfx->m_ScreenTintOffsetR[i] = cRenderStateMan::ScreenTintOffsetR(i);
    gfx->m_ScreenTintOffsetG[i] = cRenderStateMan::ScreenTintOffsetG(i);
    gfx->m_ScreenTintOffsetB[i] = cRenderStateMan::ScreenTintOffsetB(i);
}
#endif
