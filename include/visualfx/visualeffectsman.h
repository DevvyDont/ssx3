#ifndef VISUALFX_VISUALEFFECTSMAN_H
#define VISUALFX_VISUALEFFECTSMAN_H
#pragma interface

// cVisualEffectsMan and the effects it has. An effect's values are static members, which the debug menus change; for
// each view commonUpdate fills in what the world painter says about the place (cRenderStateMan). The names are EA's
// (docs/classes/visualeffectsman.md).

#include "layout.h"
#include "vtable.h"
#include "visualfx/renderstateman.h" // eRenderStateQueryId
#include "bx/memman.h"
#include "bx/math3d.h"
#include "render/argb.h"

struct t4Matrix;

struct cVisualEffect {
    virtual ~cVisualEffect() {}   // 1
    virtual void update();      // 2
    virtual void render();      // 3
    virtual void deferredRender();   // 4
    static void update_2();
    static void render_2();
    static void deferredRender_2();
};

CHECK_SIZE(cVisualEffect, 0x4);
RETAIL_VTABLE_ALIAS("_vt$13cVisualEffect", "cVisualEffect_vtbl")

struct cRenderToggles : cVisualEffect {
    virtual ~cRenderToggles();
    virtual void update();   // 2
    static int* AIUpdatesPerRender();
    static int* DisplayRenderStats();
    static int* ResetStats();
    static int* UseSmallTexture0();
    static int* UseSmallTexture1();
    static int* DisablePatches();
    static int* DisablePatchReflection();
    static int* DisablePatchShadow();
    static int* DisableSparkles();
    static int* DisableLineStrips();
    static int* DisableTriStrips();
    static int* DisableTransformStrips();
    static int* DisableMeshes();
    static int* DisableMeshReflection();
    static int* DisableStaticEmitters();
    static int* DisableDynamicEmitters();
    static int* DisableDynamicColourEmitters();
    static int* DisableSprites();
    static int* Disable3DSprites();
    static int* DisableTextureRects();
    static int* DisablePlayerStrips();
    static int* DisableShadows();
    static int* DisableBoardTrail();
    static int* DisableAIBoardTrail();
    static int* DisableVisibilityRects();
    static int* DisableSnowFall();
    static int* DisableBoardWake();
    static int* DisableSkyBox();
    static int* DisableCharacterSpecular();
    static int* DisableAIVisualFX();
    static int* DisableBoundingBoxes();
    static int* UseReflectionVector();
    static int* DisableHUD();
    static int* TestTunnel();
    static int* ParticleSizeScale();
    static int* TestSurfaceTypes();
    static int* SoftwareDynamicParticleSystems();
    static int* TempInt();
    static int* Prog2x();
    static int* Prog2y();
    static int* Prog2z();
    static int* Prog2w();
    static int* DebugInfo();
    static int* DebugNISMemInfo();
    static int* DebugGameModeInfo();
    static int* ProfileIndividualFX();
    static int* ShowSurfaceTypes();

    static float m_ParticleSizeScale __asm__("cRenderToggles_m_ParticleSizeScale");
    static float m_Prog2w __asm__("cRenderToggles_m_Prog2w");
    static float m_Prog2x __asm__("cRenderToggles_m_Prog2x");
    static float m_Prog2y __asm__("cRenderToggles_m_Prog2y");
    static float m_Prog2z __asm__("cRenderToggles_m_Prog2z");
    static int m_AIUpdatesPerRender __asm__("cRenderToggles_m_AIUpdatesPerRender");
    static int m_DebugGameModeInfo __asm__("cRenderToggles_m_DebugGameModeInfo");
    static int m_DebugInfo __asm__("cRenderToggles_m_DebugInfo");
    static int m_DebugNISMemInfo __asm__("cRenderToggles_m_DebugNISMemInfo");
    static int m_Disable3DSprites __asm__("cRenderToggles_m_Disable3DSprites");
    static int m_DisableAIBoardTrail __asm__("cRenderToggles_m_DisableAIBoardTrail");
    static int m_DisableAIVisualFX __asm__("cRenderToggles_m_DisableAIVisualFX");
    static int m_DisableBoardTrail __asm__("cRenderToggles_m_DisableBoardTrail");
    static int m_DisableBoardWake __asm__("cRenderToggles_m_DisableBoardWake");
    static int m_DisableBoundingBoxes __asm__("cRenderToggles_m_DisableBoundingBoxes");
    static int m_DisableCharacterSpecular __asm__("cRenderToggles_m_DisableCharacterSpecular");
    static int m_DisableDynamicColourEmitters __asm__("cRenderToggles_m_DisableDynamicColourEmitters");
    static int m_DisableDynamicEmitters __asm__("cRenderToggles_m_DisableDynamicEmitters");
    static int m_DisableHUD __asm__("cRenderToggles_m_DisableHUD");
    static int m_DisableLineStrips __asm__("cRenderToggles_m_DisableLineStrips");
    static int m_DisableMeshReflection __asm__("cRenderToggles_m_DisableMeshReflection");
    static int m_DisableMeshes __asm__("cRenderToggles_m_DisableMeshes");
    static int m_DisablePatchReflection __asm__("cRenderToggles_m_DisablePatchReflection");
    static int m_DisablePatchShadow __asm__("cRenderToggles_m_DisablePatchShadow");
    static int m_DisablePatches __asm__("cRenderToggles_m_DisablePatches");
    static int m_DisablePlayerStrips __asm__("cRenderToggles_m_DisablePlayerStrips");
    static int m_DisableShadows __asm__("cRenderToggles_m_DisableShadows");
    static int m_DisableSkyBox __asm__("cRenderToggles_m_DisableSkyBox");
    static int m_DisableSnowFall __asm__("cRenderToggles_m_DisableSnowFall");
    static int m_DisableSparkles __asm__("cRenderToggles_m_DisableSparkles");
    static int m_DisableSprites __asm__("cRenderToggles_m_DisableSprites");
    static int m_DisableStaticEmitters __asm__("cRenderToggles_m_DisableStaticEmitters");
    static int m_DisableTextureRects __asm__("cRenderToggles_m_DisableTextureRects");
    static int m_DisableTransformStrips __asm__("cRenderToggles_m_DisableTransformStrips");
    static int m_DisableTriStrips __asm__("cRenderToggles_m_DisableTriStrips");
    static int m_DisableVisibilityRects __asm__("cRenderToggles_m_DisableVisibilityRects");
    static int m_DisplayRenderStats __asm__("cRenderToggles_m_DisplayRenderStats");
    static int m_ProfileIndividualFX __asm__("cRenderToggles_m_ProfileIndividualFX");
    static int m_ResetStats __asm__("cRenderToggles_m_ResetStats");
    static int m_ShowSurfaceTypes __asm__("cRenderToggles_m_ShowSurfaceTypes");
    static int m_SoftwareDynamicParticleSystems __asm__("cRenderToggles_m_SoftwareDynamicParticleSystems");
    static int m_TempInt __asm__("cRenderToggles_m_TempInt");
    static int m_TestSurfaceTypes __asm__("cRenderToggles_m_TestSurfaceTypes");
    static int m_TestTunnel __asm__("cRenderToggles_m_TestTunnel");
    static int m_UseReflectionVector __asm__("cRenderToggles_m_UseReflectionVector");
    static int m_UseSmallTexture0 __asm__("cRenderToggles_m_UseSmallTexture0");
    static int m_UseSmallTexture1 __asm__("cRenderToggles_m_UseSmallTexture1");
};
RETAIL_VTABLE_ALIAS("_vt$14cRenderToggles", "cRenderToggles_vtbl")
struct cVisualEffectsTest : cVisualEffect {
    virtual ~cVisualEffectsTest();
    virtual void update();   // 2
    virtual void render();   // 3
    static int* HUDEnable();
    static int* ShowCurrentElement();
    static int* HUDPrint();
    static int* CurrElement();
    static int* PositionX();
    static int* PositionY();
    static int* SizeX();
    static int* SizeY();
    static int* ScaleX();
    static int* ScaleY();
    static int* Alpha();
    static int* Red();
    static int* Green();
    static int* Blue();
    static int* LayerOffset();
    static int* Enable();
    static int* LayerId();

    static int m_Alpha __asm__("cVisualEffectsTest_m_Alpha");
    static int m_Blue __asm__("cVisualEffectsTest_m_Blue");
    static int m_CurrElement __asm__("cVisualEffectsTest_m_CurrElement");
    static int m_Enable __asm__("cVisualEffectsTest_m_Enable");
    static int m_Green __asm__("cVisualEffectsTest_m_Green");
    static int m_HUDEnable __asm__("cVisualEffectsTest_m_HUDEnable");
    static int m_HUDPrint __asm__("cVisualEffectsTest_m_HUDPrint");
    static int m_LayerId __asm__("cVisualEffectsTest_m_LayerId");
    static int m_LayerOffset __asm__("cVisualEffectsTest_m_LayerOffset");
    static int m_PositionX __asm__("cVisualEffectsTest_m_PositionX");
    static int m_PositionY __asm__("cVisualEffectsTest_m_PositionY");
    static int m_Red __asm__("cVisualEffectsTest_m_Red");
    static int m_ScaleX __asm__("cVisualEffectsTest_m_ScaleX");
    static int m_ScaleY __asm__("cVisualEffectsTest_m_ScaleY");
    static int m_ShowCurrentElement __asm__("cVisualEffectsTest_m_ShowCurrentElement");
    static int m_SizeX __asm__("cVisualEffectsTest_m_SizeX");
    static int m_SizeY __asm__("cVisualEffectsTest_m_SizeY");
};
RETAIL_VTABLE_ALIAS("_vt$18cVisualEffectsTest", "cVisualEffectsTest_vtbl")
struct cLightGlow : cVisualEffect { virtual ~cLightGlow(); 

    static float m_ColourAmbient __asm__("cLightGlow_m_ColourAmbient");
    static float m_ColourPower __asm__("cLightGlow_m_ColourPower");
    static float m_ColourScale __asm__("cLightGlow_m_ColourScale");
    static float m_Cutoff __asm__("cLightGlow_m_Cutoff");
    static float m_FadeRate __asm__("cLightGlow_m_FadeRate");
    static float m_IntensityA __asm__("cLightGlow_m_IntensityA");
    static float m_IntensityB __asm__("cLightGlow_m_IntensityB");
    static float m_IntensityG __asm__("cLightGlow_m_IntensityG");
    static float m_IntensityR __asm__("cLightGlow_m_IntensityR");
    static float m_IntensityScale __asm__("cLightGlow_m_IntensityScale");
    static float m_PS2CopyIntensity __asm__("cLightGlow_m_PS2CopyIntensity");
    static float m_PS2FrameDstScale __asm__("cLightGlow_m_PS2FrameDstScale");
    static float m_PS2FrameSrcScale __asm__("cLightGlow_m_PS2FrameSrcScale");
    static float m_PS2IntensityTex0 __asm__("cLightGlow_m_PS2IntensityTex0");
    static float m_PS2IntensityTex1 __asm__("cLightGlow_m_PS2IntensityTex1");
    static float m_PS2IntensityTex2 __asm__("cLightGlow_m_PS2IntensityTex2");
    static float m_PS2IntensityTex3 __asm__("cLightGlow_m_PS2IntensityTex3");
    static float m_PS2JitterTex __asm__("cLightGlow_m_PS2JitterTex");
    static float m_PS2MinIntensity __asm__("cLightGlow_m_PS2MinIntensity");
    static float m_PS2ModIntensity __asm__("cLightGlow_m_PS2ModIntensity");
    static float m_Size __asm__("cLightGlow_m_Size");
    static float m_SizeAmbient __asm__("cLightGlow_m_SizeAmbient");
    static float m_SizePower __asm__("cLightGlow_m_SizePower");
    static float m_SizeScale __asm__("cLightGlow_m_SizeScale");
    static int m_ClearAlpha __asm__("cLightGlow_m_ClearAlpha");
    static int m_Enable __asm__("cLightGlow_m_Enable");
    static int m_OverrideWP __asm__("cLightGlow_m_OverrideWP");
    static int m_PS2CaptureSize __asm__("cLightGlow_m_PS2CaptureSize");
    static int m_PS2ShowTextures __asm__("cLightGlow_m_PS2ShowTextures");
    static int m_Texture __asm__("cLightGlow_m_Texture");
};
RETAIL_VTABLE_ALIAS("_vt$10cLightGlow", "cLightGlow_vtbl")
struct cPlants : cVisualEffect {
    virtual ~cPlants();
    virtual void update();   // 2
    static int* Enable();
    static int* SwayAmplitude();
    static int* SwayOffset();
    static int* BranchAmplitude();
    static int* RotationAmplitude();
    static int* PositionScale();
    static int* SwayFrequency();
    static int* RotationFrequency();
    static int* BranchFrequency();
    static int* SwayDirection();
    static int* BranchDirection();

    static float m_BranchAmplitude __asm__("cPlants_m_BranchAmplitude");
    static float m_BranchDirection __asm__("cPlants_m_BranchDirection");
    static float m_BranchFrequency __asm__("cPlants_m_BranchFrequency");
    static float m_BranchFrequency2 __asm__("cPlants_m_BranchFrequency2");
    static float m_PositionScale __asm__("cPlants_m_PositionScale");
    static float m_RotationAmplitude __asm__("cPlants_m_RotationAmplitude");
    static float m_RotationFrequency __asm__("cPlants_m_RotationFrequency");
    static float m_SwayAmplitude __asm__("cPlants_m_SwayAmplitude");
    static float m_SwayDirection __asm__("cPlants_m_SwayDirection");
    static float m_SwayOffset __asm__("cPlants_m_SwayOffset");
    static int m_Enable __asm__("cPlants_m_Enable");
    static int m_SwayFrequency __asm__("cPlants_m_SwayFrequency");
    static t4Matrix m_meshDeformationMatrixList[] __asm__("cPlants_m_meshDeformationMatrixList");
};
RETAIL_VTABLE_ALIAS("_vt$7cPlants", "cPlants_vtbl")
struct cDepthFog : cVisualEffect { virtual ~cDepthFog(); 

    static float m_Density __asm__("cDepthFog_m_Density");
    static float m_FarPlane __asm__("cDepthFog_m_FarPlane");
    static float m_NearPlane __asm__("cDepthFog_m_NearPlane");
    static float m_XBoxDensityScale __asm__("cDepthFog_m_XBoxDensityScale");
    static int m_Enable __asm__("cDepthFog_m_Enable");
    static int& Enable() { return m_Enable; }
    static int m_Exponent __asm__("cDepthFog_m_Exponent");
    static int m_OverrideWP __asm__("cDepthFog_m_OverrideWP");
    static tARGB m_Colour __asm__("cDepthFog_m_Colour");
    static tARGB& Colour() { return m_Colour; }
};
RETAIL_VTABLE_ALIAS("_vt$9cDepthFog", "cDepthFog_vtbl")
struct cHeightFog : cVisualEffect { virtual ~cHeightFog(); 

    static float m_StartHeight __asm__("cHeightFog_m_StartHeight");
    static float m_Thickness __asm__("cHeightFog_m_Thickness");
    static int m_Enable __asm__("cHeightFog_m_Enable");
};
RETAIL_VTABLE_ALIAS("_vt$10cHeightFog", "cHeightFog_vtbl")
struct cDetailSystem : cVisualEffect {
    cDetailSystem();
    virtual ~cDetailSystem();
    virtual void addPatch();   // 5
    virtual void update();
    static int* Enable();
    static int* SpinScale();
    static int* PS2SparkleCount();
    static int* PS2SparkleSize();
    static int* PS2MinSparkleSize();
    static int* PS2MaxSparkleSize();
    static int* XBoxNumSparkles();
    static int* XBoxSize();
    static int* XBoxMinSize();
    static int* XBoxMaxSize();

    static float m_PS2MaxSparkleSize __asm__("cDetailSystem_m_PS2MaxSparkleSize");
    static float m_PS2MinSparkleSize __asm__("cDetailSystem_m_PS2MinSparkleSize");
    static float m_PS2SparkleCount __asm__("cDetailSystem_m_PS2SparkleCount");
    static float m_PS2SparkleSize __asm__("cDetailSystem_m_PS2SparkleSize");
    static float m_SpinScale __asm__("cDetailSystem_m_SpinScale");
    static float m_XBoxMaxSize __asm__("cDetailSystem_m_XBoxMaxSize");
    static float m_XBoxMinSize __asm__("cDetailSystem_m_XBoxMinSize");
    static float m_XBoxNumSparkles __asm__("cDetailSystem_m_XBoxNumSparkles");
    static float m_XBoxSize __asm__("cDetailSystem_m_XBoxSize");
    static int m_Enable __asm__("cDetailSystem_m_Enable");
};
RETAIL_VTABLE_ALIAS("_vt$13cDetailSystem", "cDetailSystem_vtbl")
struct cScreenTint : cVisualEffect {
    virtual ~cScreenTint();
    virtual void update();   // 2
    virtual void render();   // 3
    static int* Enable();
    static int* OverrideWP();
    static int* DisplayValues();
    static int* ColourR();
    static int* ColourG();
    static int* ColourB();
    static float* FillR();
    static float* FillG();
    static float* FillB();
    static int* XNColourR();
    static int* XNColourG();
    static int* XNColourB();
    static int* XNLerp();
    static int* LightningEnable();
    static int* FrameId();
    static int* LightningChance();
    static int* LightningFadeIn();
    static int* LightningFadeOut();
    static int* LightningScale();
    static int* LightningColourR();
    static int* LightningColourG();
    static int* LightningColourB();
    static int* LightningColour2R();
    static int* LightningColour2G();
    static int* LightningColour2B();
    static int* LightningColour3R();
    static int* LightningColour3G();
    static int* LightningColour3B();
    static int* GammaEnable();
    static int* GammaPower();
    static int* GammaColourR();
    static int* GammaColourG();
    static int* GammaColourB();
    static int* GammaFillR();
    static int* GammaFillG();
    static int* GammaFillB();
    static int Colour();
    static float LightningRedColour();
    static float LightningGreenColour();
    static float LightningBlueColour();
    static void Fill(float value);
    static int* OldGammaEnable();
    static int* OldGammaPower();
    static int* OldGammaColourR();
    static int* OldGammaColourG();
    static int* OldGammaColourB();
    static int* OldGammaFillR();
    static int* OldGammaFillG();
    static int* OldGammaFillB();

    static float m_ColourB __asm__("cScreenTint_m_ColourB");
    static float m_ColourG __asm__("cScreenTint_m_ColourG");
    static float m_ColourR __asm__("cScreenTint_m_ColourR");
    static float m_FillB __asm__("cScreenTint_m_FillB");
    static float m_FillG __asm__("cScreenTint_m_FillG");
    static float m_FillR __asm__("cScreenTint_m_FillR");
    static float m_GammaColourB __asm__("cScreenTint_m_GammaColourB");
    static float m_GammaColourG __asm__("cScreenTint_m_GammaColourG");
    static float m_GammaColourR __asm__("cScreenTint_m_GammaColourR");
    static float m_GammaFillB __asm__("cScreenTint_m_GammaFillB");
    static float m_GammaFillG __asm__("cScreenTint_m_GammaFillG");
    static float m_GammaFillR __asm__("cScreenTint_m_GammaFillR");
    static float m_GammaPower __asm__("cScreenTint_m_GammaPower");
    static float m_LightningChance __asm__("cScreenTint_m_LightningChance");
    static float m_LightningColour2B __asm__("cScreenTint_m_LightningColour2B");
    static float m_LightningColour2G __asm__("cScreenTint_m_LightningColour2G");
    static float m_LightningColour2R __asm__("cScreenTint_m_LightningColour2R");
    static float m_LightningColour3B __asm__("cScreenTint_m_LightningColour3B");
    static float m_LightningColour3G __asm__("cScreenTint_m_LightningColour3G");
    static float m_LightningColour3R __asm__("cScreenTint_m_LightningColour3R");
    static float m_LightningColourB __asm__("cScreenTint_m_LightningColourB");
    static float m_LightningColourG __asm__("cScreenTint_m_LightningColourG");
    static float m_LightningColourR __asm__("cScreenTint_m_LightningColourR");
    static float m_LightningScale __asm__("cScreenTint_m_LightningScale");
    static float m_LightningScale2 __asm__("cScreenTint_m_LightningScale2");
    static float m_LightningScale3 __asm__("cScreenTint_m_LightningScale3");
    static float m_XNColourB __asm__("cScreenTint_m_XNColourB");
    static float m_XNColourG __asm__("cScreenTint_m_XNColourG");
    static float m_XNColourR __asm__("cScreenTint_m_XNColourR");
    static float m_XNLerp __asm__("cScreenTint_m_XNLerp");
    static float m_blueColour __asm__("cScreenTint_m_blueColour");
    static float m_flashDistance __asm__("cScreenTint_m_flashDistance");
    static float m_greenColour __asm__("cScreenTint_m_greenColour");
    static float m_lightningBrightness __asm__("cScreenTint_m_lightningBrightness");
    static float m_redColour __asm__("cScreenTint_m_redColour");
    static int m_DisplayValues __asm__("cScreenTint_m_DisplayValues");
    static int m_Enable __asm__("cScreenTint_m_Enable");
    static int m_FrameId __asm__("cScreenTint_m_FrameId");
    static int m_GammaEnable __asm__("cScreenTint_m_GammaEnable");
    static int m_LightningEnable __asm__("cScreenTint_m_LightningEnable");
    static int m_LightningFadeIn __asm__("cScreenTint_m_LightningFadeIn");
    static int m_LightningFadeIn2 __asm__("cScreenTint_m_LightningFadeIn2");
    static int m_LightningFadeIn3 __asm__("cScreenTint_m_LightningFadeIn3");
    static int m_LightningFadeOut __asm__("cScreenTint_m_LightningFadeOut");
    static int m_OldGammaColourB __asm__("cScreenTint_m_OldGammaColourB");
    static int m_OldGammaColourG __asm__("cScreenTint_m_OldGammaColourG");
    static int m_OldGammaColourR __asm__("cScreenTint_m_OldGammaColourR");
    static int m_OldGammaEnable __asm__("cScreenTint_m_OldGammaEnable");
    static int m_OldGammaFillB __asm__("cScreenTint_m_OldGammaFillB");
    static int m_OldGammaFillG __asm__("cScreenTint_m_OldGammaFillG");
    static int m_OldGammaFillR __asm__("cScreenTint_m_OldGammaFillR");
    static int m_OldGammaPower __asm__("cScreenTint_m_OldGammaPower");
    static int m_OverrideWP __asm__("cScreenTint_m_OverrideWP");
    static int m_blendMode __asm__("cScreenTint_m_blendMode");
    static int m_lightningFrame __asm__("cScreenTint_m_lightningFrame");
    static int m_timeTillThunder __asm__("cScreenTint_m_timeTillThunder");
};
RETAIL_VTABLE_ALIAS("_vt$11cScreenTint", "cScreenTint_vtbl")
struct cShadow : cVisualEffect { virtual ~cShadow(); 

    static float m_EndUV __asm__("cShadow_m_EndUV");
    static float m_Intensity __asm__("cShadow_m_Intensity");
    static float m_Length __asm__("cShadow_m_Length");
    static float m_ShadowDirX __asm__("cShadow_m_ShadowDirX");
    static float m_ShadowDirY __asm__("cShadow_m_ShadowDirY");
    static float m_ShadowDirZ __asm__("cShadow_m_ShadowDirZ");
    static float m_StartUV __asm__("cShadow_m_StartUV");
    static int m_Enable __asm__("cShadow_m_Enable");
    static int m_ShowShadowPolys __asm__("cShadow_m_ShowShadowPolys");
};
RETAIL_VTABLE_ALIAS("_vt$7cShadow", "cShadow_vtbl")
struct cSnowSurface : cVisualEffect { virtual ~cSnowSurface(); 

    static float m_Base __asm__("cSnowSurface_m_Base");
    static float m_Bump __asm__("cSnowSurface_m_Bump");
    static float m_MaxColourScale __asm__("cSnowSurface_m_MaxColourScale");
    static float m_MinColourScale __asm__("cSnowSurface_m_MinColourScale");
    static float m_Noise __asm__("cSnowSurface_m_Noise");
    static int m_Enable __asm__("cSnowSurface_m_Enable");
    static int m_EnablePatchReflect __asm__("cSnowSurface_m_EnablePatchReflect");
};
RETAIL_VTABLE_ALIAS("_vt$12cSnowSurface", "cSnowSurface_vtbl")
struct cBoardTrail : cVisualEffect {
    virtual ~cBoardTrail();
    static float& BaseU() { return m_BaseU; }
    static float& InnerU() { return m_InnerU; }
    static float& InnerPositionJitter() { return m_InnerPositionJitter; }
    static float& OuterU() { return m_OuterU; }
    static int& Texture() { return m_Texture; }

    static float m_BaseNormalOffset __asm__("cBoardTrail_m_BaseNormalOffset");
    static float m_BaseU __asm__("cBoardTrail_m_BaseU");
    static float m_DeepPowderDepthScale __asm__("cBoardTrail_m_DeepPowderDepthScale");
    static float m_Depth2HeightScale __asm__("cBoardTrail_m_Depth2HeightScale");
    static float m_HeightScale __asm__("cBoardTrail_m_HeightScale");
    static float m_InnerNormalOffset __asm__("cBoardTrail_m_InnerNormalOffset");
    static float m_InnerPositionJitter __asm__("cBoardTrail_m_InnerPositionJitter");
    static float m_InnerU __asm__("cBoardTrail_m_InnerU");
    static float m_InnerWidthScale __asm__("cBoardTrail_m_InnerWidthScale");
    static float m_LooseDepthScale __asm__("cBoardTrail_m_LooseDepthScale");
    static float m_OuterNormalOffset __asm__("cBoardTrail_m_OuterNormalOffset");
    static float m_OuterU __asm__("cBoardTrail_m_OuterU");
    static float m_OuterWidthScale __asm__("cBoardTrail_m_OuterWidthScale");
    static float m_PackedDepthScale __asm__("cBoardTrail_m_PackedDepthScale");
    static float m_PowderDepthScale __asm__("cBoardTrail_m_PowderDepthScale");
    static float m_TopBiasBehind __asm__("cBoardTrail_m_TopBiasBehind");
    static float m_TopBiasClear __asm__("cBoardTrail_m_TopBiasClear");
    static float m_TopBiasFront __asm__("cBoardTrail_m_TopBiasFront");
    static int m_Enable __asm__("cBoardTrail_m_Enable");
    static int m_NumFadeSegments __asm__("cBoardTrail_m_NumFadeSegments");
    static int m_UseSliceCaps __asm__("cBoardTrail_m_UseSliceCaps");
    static int m_DrawFixupLayer __asm__("cBoardTrail_m_DrawFixupLayer"); // (an { int } to render/ps2graphicsman.cpp)
    static int m_Texture __asm__("cBoardTrail_m_Texture");
};
RETAIL_VTABLE_ALIAS("_vt$11cBoardTrail", "cBoardTrail_vtbl")
struct cFlags : cVisualEffect { virtual ~cFlags(); 

    static int m_EnableRender __asm__("cFlags_m_EnableRender");
    static int m_EnableUpdate __asm__("cFlags_m_EnableUpdate");
};
RETAIL_VTABLE_ALIAS("_vt$6cFlags", "cFlags_vtbl")
struct cPowerUpFXToggles : cVisualEffect { virtual ~cPowerUpFXToggles(); 

    static float m_SpeedBoostMaxSpeed __asm__("cPowerUpFXToggles_m_SpeedBoostMaxSpeed");
    static float m_SpeedBoostMinSpeed __asm__("cPowerUpFXToggles_m_SpeedBoostMinSpeed");
    static float m_SpeedBoostScreenBlurDecreaseRate __asm__("cPowerUpFXToggles_m_SpeedBoostScreenBlurDecreaseRate");
    static float m_SpeedBoostScreenBlurIncreaseRate __asm__("cPowerUpFXToggles_m_SpeedBoostScreenBlurIncreaseRate");
    static float m_SpeedBoostScreenBlurMaxPercent __asm__("cPowerUpFXToggles_m_SpeedBoostScreenBlurMaxPercent");
    static int m_EnableSpeedBoostFX __asm__("cPowerUpFXToggles_m_EnableSpeedBoostFX");
    static int m_EnableSpeedBoostScreenBlur __asm__("cPowerUpFXToggles_m_EnableSpeedBoostScreenBlur");
    static int m_EnableSpeedBoostStreamers __asm__("cPowerUpFXToggles_m_EnableSpeedBoostStreamers");
    static int m_MinSpeedBoostTimeBeforeBlur __asm__("cPowerUpFXToggles_m_MinSpeedBoostTimeBeforeBlur");
    static int m_SuperUberStateTest __asm__("cPowerUpFXToggles_m_SuperUberStateTest");
    static int m_TestOrangeRibbon __asm__("cPowerUpFXToggles_m_TestOrangeRibbon");
    static int m_TestRedRibbon __asm__("cPowerUpFXToggles_m_TestRedRibbon");
    static int m_TestSpeedBoostRibbon __asm__("cPowerUpFXToggles_m_TestSpeedBoostRibbon");
    static int m_TestTrickBoost __asm__("cPowerUpFXToggles_m_TestTrickBoost");
    static int m_UberStateTest __asm__("cPowerUpFXToggles_m_UberStateTest");
};
RETAIL_VTABLE_ALIAS("_vt$17cPowerUpFXToggles", "cPowerUpFXToggles_vtbl")
struct cSnowfallToggles : cVisualEffect {
    virtual ~cSnowfallToggles();
    static float& SnowFluffItensity() { return m_SnowFluffItensity; }
    static float& SnowFluffWindIntensity() { return m_SnowFluffWindIntensity; }
    static float& SnowGravityMultiplier() { return m_SnowGravityMultiplier; }
    static float& TestFlakeSize() { return m_TestFlakeSize; }
    static float& TestSnowFlurries() { return m_TestSnowFlurries; }
    static float& TestSnowIntensity() { return m_TestSnowIntensity; }
    static float& TestWindIntensity() { return m_TestWindIntensity; }
    static float& TestWindRotation() { return m_TestWindRotation; }
    static int& EnableTest() { return m_EnableTest; }
    static int& TestAdditive() { return m_TestAdditive[0]; }
    static tARGB& SnowFlakeColour() { return m_SnowFlakeColour; }
    static tARGB& SnowFluffColour() { return m_SnowFluffColour; }

    static float m_SnowFluffItensity __asm__("cSnowfallToggles_m_SnowFluffItensity");
    static float m_SnowFluffWindIntensity __asm__("cSnowfallToggles_m_SnowFluffWindIntensity");
    static float m_SnowGravityMultiplier __asm__("cSnowfallToggles_m_SnowGravityMultiplier");
    static float m_TestFlakeSize __asm__("cSnowfallToggles_m_TestFlakeSize");
    static float m_TestSnowFlurries __asm__("cSnowfallToggles_m_TestSnowFlurries");
    static float m_TestSnowIntensity __asm__("cSnowfallToggles_m_TestSnowIntensity");
    static float m_TestWindIntensity __asm__("cSnowfallToggles_m_TestWindIntensity");
    static float m_TestWindRotation __asm__("cSnowfallToggles_m_TestWindRotation");
    static int m_EnableTest __asm__("cSnowfallToggles_m_EnableTest");
    static int m_TestAdditive[1] __asm__("cSnowfallToggles_m_TestAdditive");
    static tARGB m_SnowFlakeColour __asm__("cSnowfallToggles_m_SnowFlakeColour");
    static tARGB m_SnowFluffColour __asm__("cSnowfallToggles_m_SnowFluffColour");
};
RETAIL_VTABLE_ALIAS("_vt$16cSnowfallToggles", "cSnowfallToggles_vtbl")
struct cSplashToggles : cVisualEffect {
    virtual ~cSplashToggles();
    static tARGB& CrystalTintMax() { return m_CrystalTintMax; }
    static tARGB& CrystalTintMin() { return m_CrystalTintMin; }
    static tARGB& DropTintMax() { return m_DropTintMax; }
    static tARGB& DropTintMin() { return m_DropTintMin; }
    static float& CrystalGroupSpacingX() { return m_CrystalGroupSpacingX; }
    static float& CrystalGroupSpacingY() { return m_CrystalGroupSpacingY; }
    static float& CrystalMaxJiggleTime() { return m_CrystalMaxJiggleTime; }
    static float& CrystalMaxLifeSpan() { return m_CrystalMaxLifeSpan; }
    static float& CrystalMaxPushOffSpeed() { return m_CrystalMaxPushOffSpeed; }
    static float& CrystalMaxRotationChange() { return m_CrystalMaxRotationChange; }
    static float& CrystalMaxSize() { return m_CrystalMaxSize; }
    static float& CrystalMaxSizeGrowth() { return m_CrystalMaxSizeGrowth; }
    static float& CrystalMaxVelocity() { return m_CrystalMaxVelocity; }
    static float& CrystalMaxVelocityJiggleX() { return m_CrystalMaxVelocityJiggleX; }
    static float& CrystalMaxVelocityJiggleY() { return m_CrystalMaxVelocityJiggleY; }
    static float& CrystalMaxWidthHeightDifference() { return m_CrystalMaxWidthHeightDifference; }
    static float& CrystalMinJiggleTime() { return m_CrystalMinJiggleTime; }
    static float& CrystalMinLifeSpan() { return m_CrystalMinLifeSpan; }
    static float& CrystalMinPushOffSpeed() { return m_CrystalMinPushOffSpeed; }
    static float& CrystalMinSize() { return m_CrystalMinSize; }
    static float& CrystalMinSizeGrowth() { return m_CrystalMinSizeGrowth; }
    static float& CrystalMinVelocityJiggleX() { return m_CrystalMinVelocityJiggleX; }
    static float& CrystalMinVelocityJiggleY() { return m_CrystalMinVelocityJiggleY; }
    static float& DropMaxLifeSpan() { return m_DropMaxLifeSpan; }
    static float& DropMaxPushOffSpeed() { return m_DropMaxPushOffSpeed; }
    static float& DropMaxRotationChange() { return m_DropMaxRotationChange; }
    static float& DropMaxSize() { return m_DropMaxSize; }
    static float& DropMaxSizeGrowth() { return m_DropMaxSizeGrowth; }
    static float& DropMaxVelocity() { return m_DropMaxVelocity; }
    static float& DropMaxVelocityJiggleX() { return m_DropMaxVelocityJiggleX; }
    static float& DropMaxVelocityJiggleY() { return m_DropMaxVelocityJiggleY; }
    static float& DropMaxVelocityUsage() { return m_DropMaxVelocityUsage; }
    static float& DropMaxWidthHeightDifference() { return m_DropMaxWidthHeightDifference; }
    static float& DropMinLifeSpan() { return m_DropMinLifeSpan; }
    static float& DropMinPushOffSpeed() { return m_DropMinPushOffSpeed; }
    static float& DropMinSize() { return m_DropMinSize; }
    static float& DropMinSizeGrowth() { return m_DropMinSizeGrowth; }
    static float& DropMinVelocityJiggleX() { return m_DropMinVelocityJiggleX; }
    static float& DropMinVelocityJiggleY() { return m_DropMinVelocityJiggleY; }
    static float& DropMinVelocityUsage() { return m_DropMinVelocityUsage; }
    static float& FarthestImpactDistance() { return m_FarthestImpactDistance; }
    static float& ImpactMultiplier() { return m_ImpactMultiplier; }
    static float& LowestImpactItensity() { return m_LowestImpactItensity; }
    static float& LowestSnowfallAmount() { return m_LowestSnowfallAmount; }
    static float& MinVelocityForPushoff() { return m_MinVelocityForPushoff; }
    static float& MinimumSnowfallForImpacts() { return m_MinimumSnowfallForImpacts; }
    static float& PercentageIceCrystal() { return m_PercentageIceCrystal; }
    static float& PercentageIceCrystalSpawnChance() { return m_PercentageIceCrystalSpawnChance; }
    static float& SnowfallMultiplier() { return m_SnowfallMultiplier; }
    static int& Enable() { return m_Enable; }
    static int& IceCrystalMaxGrouping() { return m_IceCrystalMaxGrouping; }
    static int& IceCrystalMinGrouping() { return m_IceCrystalMinGrouping; }
    static int& MaxSpawnPerCrystal() { return m_MaxSpawnPerCrystal; }
    static int& NumDrops() { return m_NumDrops; }
    static int& NumIceCrystals() { return m_NumIceCrystals; }
    static int& Render() { return m_Render; }

    static tARGB m_CrystalTintMax __asm__("cSplashToggles_m_CrystalTintMax");
    static tARGB m_CrystalTintMin __asm__("cSplashToggles_m_CrystalTintMin");
    static tARGB m_DropTintMax __asm__("cSplashToggles_m_DropTintMax");
    static tARGB m_DropTintMin __asm__("cSplashToggles_m_DropTintMin");
    static float m_CrystalGroupSpacingX __asm__("cSplashToggles_m_CrystalGroupSpacingX");
    static float m_CrystalGroupSpacingY __asm__("cSplashToggles_m_CrystalGroupSpacingY");
    static float m_CrystalMaxJiggleTime __asm__("cSplashToggles_m_CrystalMaxJiggleTime");
    static float m_CrystalMaxLifeSpan __asm__("cSplashToggles_m_CrystalMaxLifeSpan");
    static float m_CrystalMaxPushOffSpeed __asm__("cSplashToggles_m_CrystalMaxPushOffSpeed");
    static float m_CrystalMaxRotationChange __asm__("cSplashToggles_m_CrystalMaxRotationChange");
    static float m_CrystalMaxSize __asm__("cSplashToggles_m_CrystalMaxSize");
    static float m_CrystalMaxSizeGrowth __asm__("cSplashToggles_m_CrystalMaxSizeGrowth");
    static float m_CrystalMaxVelocity __asm__("cSplashToggles_m_CrystalMaxVelocity");
    static float m_CrystalMaxVelocityJiggleX __asm__("cSplashToggles_m_CrystalMaxVelocityJiggleX");
    static float m_CrystalMaxVelocityJiggleY __asm__("cSplashToggles_m_CrystalMaxVelocityJiggleY");
    static float m_CrystalMaxWidthHeightDifference __asm__("cSplashToggles_m_CrystalMaxWidthHeightDifference");
    static float m_CrystalMinJiggleTime __asm__("cSplashToggles_m_CrystalMinJiggleTime");
    static float m_CrystalMinLifeSpan __asm__("cSplashToggles_m_CrystalMinLifeSpan");
    static float m_CrystalMinPushOffSpeed __asm__("cSplashToggles_m_CrystalMinPushOffSpeed");
    static float m_CrystalMinSize __asm__("cSplashToggles_m_CrystalMinSize");
    static float m_CrystalMinSizeGrowth __asm__("cSplashToggles_m_CrystalMinSizeGrowth");
    static float m_CrystalMinVelocityJiggleX __asm__("cSplashToggles_m_CrystalMinVelocityJiggleX");
    static float m_CrystalMinVelocityJiggleY __asm__("cSplashToggles_m_CrystalMinVelocityJiggleY");
    static float m_DropMaxLifeSpan __asm__("cSplashToggles_m_DropMaxLifeSpan");
    static float m_DropMaxPushOffSpeed __asm__("cSplashToggles_m_DropMaxPushOffSpeed");
    static float m_DropMaxRotationChange __asm__("cSplashToggles_m_DropMaxRotationChange");
    static float m_DropMaxSize __asm__("cSplashToggles_m_DropMaxSize");
    static float m_DropMaxSizeGrowth __asm__("cSplashToggles_m_DropMaxSizeGrowth");
    static float m_DropMaxVelocity __asm__("cSplashToggles_m_DropMaxVelocity");
    static float m_DropMaxVelocityJiggleX __asm__("cSplashToggles_m_DropMaxVelocityJiggleX");
    static float m_DropMaxVelocityJiggleY __asm__("cSplashToggles_m_DropMaxVelocityJiggleY");
    static float m_DropMaxVelocityUsage __asm__("cSplashToggles_m_DropMaxVelocityUsage");
    static float m_DropMaxWidthHeightDifference __asm__("cSplashToggles_m_DropMaxWidthHeightDifference");
    static float m_DropMinLifeSpan __asm__("cSplashToggles_m_DropMinLifeSpan");
    static float m_DropMinPushOffSpeed __asm__("cSplashToggles_m_DropMinPushOffSpeed");
    static float m_DropMinSize __asm__("cSplashToggles_m_DropMinSize");
    static float m_DropMinSizeGrowth __asm__("cSplashToggles_m_DropMinSizeGrowth");
    static float m_DropMinVelocityJiggleX __asm__("cSplashToggles_m_DropMinVelocityJiggleX");
    static float m_DropMinVelocityJiggleY __asm__("cSplashToggles_m_DropMinVelocityJiggleY");
    static float m_DropMinVelocityUsage __asm__("cSplashToggles_m_DropMinVelocityUsage");
    static float m_FarthestImpactDistance __asm__("cSplashToggles_m_FarthestImpactDistance");
    static float m_ImpactMultiplier __asm__("cSplashToggles_m_ImpactMultiplier");
    static float m_LowestImpactItensity __asm__("cSplashToggles_m_LowestImpactItensity");
    static float m_LowestSnowfallAmount __asm__("cSplashToggles_m_LowestSnowfallAmount");
    static float m_MinVelocityForPushoff __asm__("cSplashToggles_m_MinVelocityForPushoff");
    static float m_MinimumSnowfallForImpacts __asm__("cSplashToggles_m_MinimumSnowfallForImpacts");
    static float m_PercentageIceCrystal __asm__("cSplashToggles_m_PercentageIceCrystal");
    static float m_PercentageIceCrystalSpawnChance __asm__("cSplashToggles_m_PercentageIceCrystalSpawnChance");
    static float m_SnowfallMultiplier __asm__("cSplashToggles_m_SnowfallMultiplier");
    static int m_Enable __asm__("cSplashToggles_m_Enable");
    static int m_IceCrystalMaxGrouping __asm__("cSplashToggles_m_IceCrystalMaxGrouping");
    static int m_IceCrystalMinGrouping __asm__("cSplashToggles_m_IceCrystalMinGrouping");
    static int m_MaxSpawnPerCrystal __asm__("cSplashToggles_m_MaxSpawnPerCrystal");
    static int m_NumDrops __asm__("cSplashToggles_m_NumDrops");
    static int m_NumIceCrystals __asm__("cSplashToggles_m_NumIceCrystals");
    static int m_Render __asm__("cSplashToggles_m_Render");
};
RETAIL_VTABLE_ALIAS("_vt$14cSplashToggles", "cSplashToggles_vtbl")
struct cTube : cVisualEffect {
    cTube() {}
    virtual ~cTube() {}
    virtual void render();
    virtual void update();
    static int* Enable();
    static int* ScaleWidth();
    static int* ScaleHeight();
    static int* R();
    static int* G();
    static int* B();

    static float m_ScaleHeight __asm__("cTube_m_ScaleHeight");
    static float m_ScaleWidth __asm__("cTube_m_ScaleWidth");
    static int m_B __asm__("cTube_m_B");
    static int m_Enable __asm__("cTube_m_Enable");
    static int m_G __asm__("cTube_m_G");
    static int m_R __asm__("cTube_m_R");
};
RETAIL_VTABLE_ALIAS("_vt$5cTube", "cTube_vtbl")
struct cPathArrow : cVisualEffect {
    cPathArrow();
    virtual ~cPathArrow();
    virtual void update();
    virtual void render();

    static float m_Distance __asm__("cPathArrow_m_Distance");
    static float m_DrawSpeed __asm__("cPathArrow_m_DrawSpeed");
    static float m_MoveSpeed __asm__("cPathArrow_m_MoveSpeed");
    static float m_ScaleForwardWidth __asm__("cPathArrow_m_ScaleForwardWidth");
    static float m_ScaleFowardLength __asm__("cPathArrow_m_ScaleFowardLength");
    static float m_ScaleHeight __asm__("cPathArrow_m_ScaleHeight");
    static float m_ScaleMiddleWidth __asm__("cPathArrow_m_ScaleMiddleWidth");
    static float m_ScaleRearLength __asm__("cPathArrow_m_ScaleRearLength");
    static float m_ScaleRearWidth __asm__("cPathArrow_m_ScaleRearWidth");
    static int m_A __asm__("cPathArrow_m_A");
    static int m_B __asm__("cPathArrow_m_B");
    static int m_Enable __asm__("cPathArrow_m_Enable");
    static int m_G __asm__("cPathArrow_m_G");
    static int m_MaxTick __asm__("cPathArrow_m_MaxTick");
    static int m_PathId __asm__("cPathArrow_m_PathId");
    static int m_R __asm__("cPathArrow_m_R");
    static int m_initialized __asm__("cPathArrow_m_initialized");
};
RETAIL_VTABLE_ALIAS("_vt$10cPathArrow", "cPathArrow_vtbl")

struct cVisualEffectsMan {
    cRenderToggles* m_RenderToggles;        // 0x00
    cVisualEffectsTest* m_VisualEffectsTest; // 0x04
    cLightGlow* m_LightGlow;                // 0x08
    cPlants* m_Plants;                      // 0x0C
    cDepthFog* m_DepthFog;                  // 0x10
    cHeightFog* m_HeightFog;                // 0x14
    cDetailSystem* m_DetailSystem;          // 0x18
    cScreenTint* m_ScreenTint;              // 0x1C
    cShadow* m_Shadow;                      // 0x20
    cSnowSurface* m_SnowSurface;            // 0x24
    cBoardTrail* m_BoardTrail;              // 0x28
    cFlags* m_Flags;                        // 0x2C
    cPowerUpFXToggles* m_PowerUpFXToggles;  // 0x30
    cSnowfallToggles* m_SnowfallToggles;    // 0x34
    cSplashToggles* m_SplashToggles;        // 0x38
    cTube* m_Tube;                          // 0x3C
    cPathArrow* m_PathArrow;                // 0x40

    cVisualEffectsMan();
    virtual ~cVisualEffectsMan() {}         // 1
    virtual void update() = 0;              // 2
    virtual void render() = 0;              // 3
    void commonUpdate(eRenderStateQueryId i);
};

CHECK_OFFSET(cVisualEffectsMan, m_RenderToggles, 0x00);
CHECK_OFFSET(cVisualEffectsMan, m_VisualEffectsTest, 0x04);
CHECK_OFFSET(cVisualEffectsMan, m_LightGlow, 0x08);
CHECK_OFFSET(cVisualEffectsMan, m_Plants, 0x0C);
CHECK_OFFSET(cVisualEffectsMan, m_DepthFog, 0x10);
CHECK_OFFSET(cVisualEffectsMan, m_HeightFog, 0x14);
CHECK_OFFSET(cVisualEffectsMan, m_DetailSystem, 0x18);
CHECK_OFFSET(cVisualEffectsMan, m_ScreenTint, 0x1C);
CHECK_OFFSET(cVisualEffectsMan, m_Shadow, 0x20);
CHECK_OFFSET(cVisualEffectsMan, m_SnowSurface, 0x24);
CHECK_OFFSET(cVisualEffectsMan, m_BoardTrail, 0x28);
CHECK_OFFSET(cVisualEffectsMan, m_Flags, 0x2C);
CHECK_OFFSET(cVisualEffectsMan, m_PowerUpFXToggles, 0x30);
CHECK_OFFSET(cVisualEffectsMan, m_SnowfallToggles, 0x34);
CHECK_OFFSET(cVisualEffectsMan, m_SplashToggles, 0x38);
CHECK_OFFSET(cVisualEffectsMan, m_Tube, 0x3C);
CHECK_OFFSET(cVisualEffectsMan, m_PathArrow, 0x40);
CHECK_SIZE(cVisualEffectsMan, 0x48);
RETAIL_VTABLE_ALIAS("_vt$17cVisualEffectsMan", "cVisualEffectsMan_vtbl")

// cPS2VisualEffectsMan: the PS2 platform class; adds no members.
struct cPS2VisualEffectsMan : cVisualEffectsMan {

    cPS2VisualEffectsMan();
    virtual ~cPS2VisualEffectsMan();
    virtual void update();   // 2
    virtual void render();   // 3

    static eRenderStateQueryId viewQueryIds[2] __asm__("cPS2VisualEffectsMan_viewQueryIds");      // by view
};

CHECK_SIZE(cPS2VisualEffectsMan, 0x48);
RETAIL_VTABLE_ALIAS("_vt$20cPS2VisualEffectsMan", "cPS2VisualEffectsMan_vtbl")

extern char cVisualEffect_vtbl[];
extern void* cTube_vtbl[];
extern void* cVisualEffectsMan_vtbl[];

extern "C" t4Matrix* cPlants_getDeformationMatrix(float* pos);
struct cVisualEffectsMan;
extern "C" cVisualEffectsMan* cVisualEffectsMan_construct();
extern cVisualEffectsMan* gVisualEffectsMan;      // the one there is

#endif /* VISUALFX_VISUALEFFECTSMAN_H */
