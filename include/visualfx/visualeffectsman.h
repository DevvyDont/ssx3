#ifndef VISUALFX_VISUALEFFECTSMAN_H
#define VISUALFX_VISUALEFFECTSMAN_H
#pragma interface

// cVisualEffectsMan: the manager of the screen / world visual effects. It holds one small cVisualEffect object per
// effect system (render toggles, light glow, plants, depth and height fog, detail textures, screen tint, shadow, snow
// surface, board trail, flags, power-up / snowfall / splash toggles, tube, path arrow); most of their state is static.
// An abstract base (update and render are pure virtuals, func_00411530) whose ctor clears the 17 slots, sets default
// effect texture ids on the graphics manager and makes the object the current manager (gVisualEffectsMan, returned by
// visualEffectsMan()); commonUpdate copies one camera's render-state values into the effect statics and the graphics
// manager's per-view arrays. cVisualEffectsMan_construct builds the platform class cPS2VisualEffectsMan, whose ctor
// allocates the 17 objects (4 bytes each) and whose update / render call each one's slots 2 / 3 (then commonUpdate per
// camera). cGame_load wraps the result in a cVisualEffectsObjNode (main/gameobjnodes.h).
// EA's source: d:/ssx/code/source/visualfx/visualeffectsman.cpp (July 2003 preview assert strings). Retail methods:
// unit visualfx/renderstateman (0x002EFF90 visualEffectsMan .. 0x002F00A0 commonUpdate, 0x002F0510 construct),
// visualfx/worldlightman (0x002F8310, the base dtor) and, for cPS2VisualEffectsMan, seg/seg_1F1548 (0x002F0548 ctor ..
// 0x002F0CD0 render).
//
// Sizes: cVisualEffectsMan 0x48 and cPS2VisualEffectsMan 0x48 (it adds no members): [R] cVisualEffectsMan_construct
// does cMemMan_alloc(72, "PS2VisualEffectsMan") + cPS2VisualEffectsMan_cPS2VisualEffectsMan; both ctors write
// 0x0-0x44. On Tour: cVisualEffectsMan 0x48 (the same 17 pointers at 0x0-0x40), cPSPVisualEffectsMan 0x48 (no members).
// No base class; g++ 2.95 puts the vptr after the class's data: 0x44. Vtables (3 slots: 1 dtor, 2 update, 3 render):
// cVisualEffectsMan_vtbl 0x00487DA0 (slots 2 / 3 pure), cPS2VisualEffectsMan_vtbl 0x00487D28.
//
// Real classes (cPS2VisualEffectsMan : cVisualEffectsMan). cVisualEffectsMan's destructor is inline (the PS2 one
// inlines it); its out-of-line copy cVisualEffectsMan__cVisualEffectsMan stays a C function. Evidence tags:
//   [R] retail ctors cVisualEffectsMan_cVisualEffectsMan (clears 0x0-0x40) and cPS2VisualEffectsMan_cPS2VisualEffectsMan
//       (cMemMan_alloc(4, "<name>") per slot: the tags are On Tour's member names without "m_"), the dtors and the
//       72-byte allocation;
//   [P] tools/layout_xlate.py pairs three cPS2VisualEffectsMan methods: 0x0-0x40 preview == retail; no inline
//       accessors;
//   [U] how retail code uses the field;
//   [O] SSX On Tour's DWARF (class cVisualEffectsMan 0x48: m_RenderToggles .. m_PathArrow; cPSPVisualEffectsMan).

#include "layout.h"
#include "vtable.h"
#include "bx/memman.h"

// The base of the 17 effect objects: [O] On Tour class cVisualEffect (size 0x4, the vptr only; ~cVisualEffect,
// update, render). [R] every effect's destructor stores cVisualEffect_vtbl before freeing (render/font.cpp) and the
// effects are 4-byte allocations holding their own vtable (the cPS2VisualEffectsMan ctor); the manager's dtor, update
// and render call their slots 1, 2 and 3. The destructor is inline (every effect's destructor inlines it); retail's
// out-of-line copies cVisualEffect__cVisualEffect and cVisualEffect__cVisualEffect_2 stay C functions.
struct cVisualEffect {
    virtual ~cVisualEffect() {}   // 1 [O]; [U] the manager's dtor deletes each effect through it
    virtual void update() __asm__("cVisualEffect_update__FPv");      // 2 [O]; [U] cPS2VisualEffectsMan_update
    virtual void render() __asm__("cVisualEffect_render__FPv");      // 3 [O]; [U] cPS2VisualEffectsMan_render
    virtual void deferredRender() __asm__("cVisualEffect_deferredRender__FPv");   // 4 [R] cVisualEffect_vtbl
    static void update_2() __asm__("cVisualEffect_update_2");
    static void render_2() __asm__("cVisualEffect_render_2");
    static void deferredRender_2() __asm__("cVisualEffect_deferredRender_2");
};

CHECK_SIZE(cVisualEffect, 0x4);
RETAIL_VTABLE_ALIAS("_vt$13cVisualEffect", "cVisualEffect_vtbl")

// The effects ([O] On Tour's classes of these names, 0x4 each: their tweak values are statics; [R] their own vtables
// cRenderToggles_vtbl .. cTube_vtbl, cDetailSystem_cDetailSystem / cPathArrow_cPathArrow; dtors in render/font.cpp).
struct cRenderToggles : cVisualEffect {
    virtual ~cRenderToggles();
    virtual void update() __asm__("cRenderToggles_update");   // 2
    static int* AIUpdatesPerRender() __asm__("cRenderToggles_AIUpdatesPerRender");
    static int* DisplayRenderStats() __asm__("cRenderToggles_DisplayRenderStats");
    static int* ResetStats() __asm__("cRenderToggles_ResetStats");
    static int* UseSmallTexture0() __asm__("cRenderToggles_UseSmallTexture0");
    static int* UseSmallTexture1() __asm__("cRenderToggles_UseSmallTexture1");
    static int* DisablePatches() __asm__("cRenderToggles_DisablePatches");
    static int* DisablePatchReflection() __asm__("cRenderToggles_DisablePatchReflection");
    static int* DisablePatchShadow() __asm__("cRenderToggles_DisablePatchShadow");
    static int* DisableSparkles() __asm__("cRenderToggles_DisableSparkles");
    static int* DisableLineStrips() __asm__("cRenderToggles_DisableLineStrips");
    static int* DisableTriStrips() __asm__("cRenderToggles_DisableTriStrips");
    static int* DisableTransformStrips() __asm__("cRenderToggles_DisableTransformStrips");
    static int* DisableMeshes() __asm__("cRenderToggles_DisableMeshes");
    static int* DisableMeshReflection() __asm__("cRenderToggles_DisableMeshReflection");
    static int* DisableStaticEmitters() __asm__("cRenderToggles_DisableStaticEmitters");
    static int* DisableDynamicEmitters() __asm__("cRenderToggles_DisableDynamicEmitters");
    static int* DisableDynamicColourEmitters() __asm__("cRenderToggles_DisableDynamicColourEmitters");
    static int* DisableSprites() __asm__("cRenderToggles_DisableSprites");
    static int* Disable3DSprites() __asm__("cRenderToggles_Disable3DSprites");
    static int* DisableTextureRects() __asm__("cRenderToggles_DisableTextureRects");
    static int* DisablePlayerStrips() __asm__("cRenderToggles_DisablePlayerStrips");
    static int* DisableShadows() __asm__("cRenderToggles_DisableShadows");
    static int* DisableBoardTrail() __asm__("cRenderToggles_DisableBoardTrail");
    static int* DisableAIBoardTrail() __asm__("cRenderToggles_DisableAIBoardTrail");
    static int* DisableVisibilityRects() __asm__("cRenderToggles_DisableVisibilityRects");
    static int* DisableSnowFall() __asm__("cRenderToggles_DisableSnowFall");
    static int* DisableBoardWake() __asm__("cRenderToggles_DisableBoardWake");
    static int* DisableSkyBox() __asm__("cRenderToggles_DisableSkyBox");
    static int* DisableCharacterSpecular() __asm__("cRenderToggles_DisableCharacterSpecular");
    static int* DisableAIVisualFX() __asm__("cRenderToggles_DisableAIVisualFX");
    static int* DisableBoundingBoxes() __asm__("cRenderToggles_DisableBoundingBoxes");
    static int* UseReflectionVector() __asm__("cRenderToggles_UseReflectionVector");
    static int* DisableHUD() __asm__("cRenderToggles_DisableHUD");
    static int* TestTunnel() __asm__("cRenderToggles_TestTunnel");
    static int* ParticleSizeScale() __asm__("cRenderToggles_ParticleSizeScale");
    static int* TestSurfaceTypes() __asm__("cRenderToggles_TestSurfaceTypes");
    static int* SoftwareDynamicParticleSystems() __asm__("cRenderToggles_SoftwareDynamicParticleSystems");
    static int* TempInt() __asm__("cRenderToggles_TempInt");
    static int* Prog2x() __asm__("cRenderToggles_Prog2x");
    static int* Prog2y() __asm__("cRenderToggles_Prog2y");
    static int* Prog2z() __asm__("cRenderToggles_Prog2z");
    static int* Prog2w() __asm__("cRenderToggles_Prog2w");
    static int* DebugInfo() __asm__("cRenderToggles_DebugInfo");
    static int* DebugNISMemInfo() __asm__("cRenderToggles_DebugNISMemInfo");
    static int* DebugGameModeInfo() __asm__("cRenderToggles_DebugGameModeInfo");
    static int* ProfileIndividualFX() __asm__("cRenderToggles_ProfileIndividualFX");
    static int* ShowSurfaceTypes() __asm__("cRenderToggles_ShowSurfaceTypes");
};
RETAIL_VTABLE_ALIAS("_vt$14cRenderToggles", "cRenderToggles_vtbl")
struct cVisualEffectsTest : cVisualEffect {
    virtual ~cVisualEffectsTest();
    virtual void update() __asm__("cVisualEffectsTest_update__FPv");   // 2
    virtual void render() __asm__("cVisualEffectsTest_render__FPv");   // 3
    static int* HUDEnable() __asm__("cVisualEffectsTest_HUDEnable");
    static int* ShowCurrentElement() __asm__("cVisualEffectsTest_ShowCurrentElement");
    static int* HUDPrint() __asm__("cVisualEffectsTest_HUDPrint");
    static int* CurrElement() __asm__("cVisualEffectsTest_CurrElement");
    static int* PositionX() __asm__("cVisualEffectsTest_PositionX");
    static int* PositionY() __asm__("cVisualEffectsTest_PositionY");
    static int* SizeX() __asm__("cVisualEffectsTest_SizeX");
    static int* SizeY() __asm__("cVisualEffectsTest_SizeY");
    static int* ScaleX() __asm__("cVisualEffectsTest_ScaleX");
    static int* ScaleY() __asm__("cVisualEffectsTest_ScaleY");
    static int* Alpha() __asm__("cVisualEffectsTest_Alpha");
    static int* Red() __asm__("cVisualEffectsTest_Red");
    static int* Green() __asm__("cVisualEffectsTest_Green");
    static int* Blue() __asm__("cVisualEffectsTest_Blue");
    static int* LayerOffset() __asm__("cVisualEffectsTest_LayerOffset");
    static int* Enable() __asm__("cVisualEffectsTest_Enable");
    static int* LayerId() __asm__("cVisualEffectsTest_LayerId");
};
RETAIL_VTABLE_ALIAS("_vt$18cVisualEffectsTest", "cVisualEffectsTest_vtbl")
struct cLightGlow : cVisualEffect { virtual ~cLightGlow(); };
RETAIL_VTABLE_ALIAS("_vt$10cLightGlow", "cLightGlow_vtbl")
struct cPlants : cVisualEffect {
    virtual ~cPlants();
    virtual void update() __asm__("cPlants_update");   // 2
    static int* Enable() __asm__("cPlants_Enable");
    static int* SwayAmplitude() __asm__("cPlants_SwayAmplitude");
    static int* SwayOffset() __asm__("cPlants_SwayOffset");
    static int* BranchAmplitude() __asm__("cPlants_BranchAmplitude");
    static int* RotationAmplitude() __asm__("cPlants_RotationAmplitude");
    static int* PositionScale() __asm__("cPlants_PositionScale");
    static int* SwayFrequency() __asm__("cPlants_SwayFrequency");
    static int* RotationFrequency() __asm__("cPlants_RotationFrequency");
    static int* BranchFrequency() __asm__("cPlants_BranchFrequency");
    static int* SwayDirection() __asm__("cPlants_SwayDirection");
    static int* BranchDirection() __asm__("cPlants_BranchDirection");
};
RETAIL_VTABLE_ALIAS("_vt$7cPlants", "cPlants_vtbl")
struct cDepthFog : cVisualEffect { virtual ~cDepthFog(); };
RETAIL_VTABLE_ALIAS("_vt$9cDepthFog", "cDepthFog_vtbl")
struct cHeightFog : cVisualEffect { virtual ~cHeightFog(); };
RETAIL_VTABLE_ALIAS("_vt$10cHeightFog", "cHeightFog_vtbl")
struct cDetailSystem : cVisualEffect {
    cDetailSystem() __asm__("cDetailSystem_cDetailSystem__FPv");
    virtual ~cDetailSystem();
    virtual void addPatch() __asm__("cDetailSystem_addPatch__FPv");   // 5
    virtual void update() __asm__("cDetailSystem_update__FPv");
    static int* Enable() __asm__("cDetailSystem_Enable");
    static int* SpinScale() __asm__("cDetailSystem_SpinScale");
    static int* PS2SparkleCount() __asm__("cDetailSystem_PS2SparkleCount");
    static int* PS2SparkleSize() __asm__("cDetailSystem_PS2SparkleSize");
    static int* PS2MinSparkleSize() __asm__("cDetailSystem_PS2MinSparkleSize");
    static int* PS2MaxSparkleSize() __asm__("cDetailSystem_PS2MaxSparkleSize");
    static int* XBoxNumSparkles() __asm__("cDetailSystem_XBoxNumSparkles");
    static int* XBoxSize() __asm__("cDetailSystem_XBoxSize");
    static int* XBoxMinSize() __asm__("cDetailSystem_XBoxMinSize");
    static int* XBoxMaxSize() __asm__("cDetailSystem_XBoxMaxSize");
};
RETAIL_VTABLE_ALIAS("_vt$13cDetailSystem", "cDetailSystem_vtbl")
struct cScreenTint : cVisualEffect {
    virtual ~cScreenTint();
    virtual void update() __asm__("cScreenTint_update");   // 2
    virtual void render() __asm__("cScreenTint_render");   // 3
    static int* Enable() __asm__("cScreenTint_Enable");
    static int* OverrideWP() __asm__("cScreenTint_OverrideWP");
    static int* DisplayValues() __asm__("cScreenTint_DisplayValues");
    static int* ColourR() __asm__("cScreenTint_ColourR");
    static int* ColourG() __asm__("cScreenTint_ColourG");
    static int* ColourB() __asm__("cScreenTint_ColourB");
    static float* FillR() __asm__("cScreenTint_FillR");
    static float* FillG() __asm__("cScreenTint_FillG");
    static float* FillB() __asm__("cScreenTint_FillB");
    static int* XNColourR() __asm__("cScreenTint_XNColourR");
    static int* XNColourG() __asm__("cScreenTint_XNColourG");
    static int* XNColourB() __asm__("cScreenTint_XNColourB");
    static int* XNLerp() __asm__("cScreenTint_XNLerp");
    static int* LightningEnable() __asm__("cScreenTint_LightningEnable");
    static int* FrameId() __asm__("cScreenTint_FrameId");
    static int* LightningChance() __asm__("cScreenTint_LightningChance");
    static int* LightningFadeIn() __asm__("cScreenTint_LightningFadeIn");
    static int* LightningFadeOut() __asm__("cScreenTint_LightningFadeOut");
    static int* LightningScale() __asm__("cScreenTint_LightningScale");
    static int* LightningColourR() __asm__("cScreenTint_LightningColourR");
    static int* LightningColourG() __asm__("cScreenTint_LightningColourG");
    static int* LightningColourB() __asm__("cScreenTint_LightningColourB");
    static int* LightningColour2R() __asm__("cScreenTint_LightningColour2R");
    static int* LightningColour2G() __asm__("cScreenTint_LightningColour2G");
    static int* LightningColour2B() __asm__("cScreenTint_LightningColour2B");
    static int* LightningColour3R() __asm__("cScreenTint_LightningColour3R");
    static int* LightningColour3G() __asm__("cScreenTint_LightningColour3G");
    static int* LightningColour3B() __asm__("cScreenTint_LightningColour3B");
    static int* GammaEnable() __asm__("cScreenTint_GammaEnable");
    static int* GammaPower() __asm__("cScreenTint_GammaPower");
    static int* GammaColourR() __asm__("cScreenTint_GammaColourR");
    static int* GammaColourG() __asm__("cScreenTint_GammaColourG");
    static int* GammaColourB() __asm__("cScreenTint_GammaColourB");
    static int* GammaFillR() __asm__("cScreenTint_GammaFillR");
    static int* GammaFillG() __asm__("cScreenTint_GammaFillG");
    static int* GammaFillB() __asm__("cScreenTint_GammaFillB");
    static int Colour() __asm__("cScreenTint_Colour");
    static float LightningRedColour() __asm__("cScreenTint_LightningRedColour");
    static float LightningGreenColour() __asm__("cScreenTint_LightningGreenColour");
    static float LightningBlueColour() __asm__("cScreenTint_LightningBlueColour");
    static void Fill(float value) __asm__("cScreenTint_Fill");
    static int* OldGammaEnable() __asm__("cScreenTint_OldGammaEnable");
    static int* OldGammaPower() __asm__("cScreenTint_OldGammaPower");
    static int* OldGammaColourR() __asm__("cScreenTint_OldGammaColourR");
    static int* OldGammaColourG() __asm__("cScreenTint_OldGammaColourG");
    static int* OldGammaColourB() __asm__("cScreenTint_OldGammaColourB");
    static int* OldGammaFillR() __asm__("cScreenTint_OldGammaFillR");
    static int* OldGammaFillG() __asm__("cScreenTint_OldGammaFillG");
    static int* OldGammaFillB() __asm__("cScreenTint_OldGammaFillB");
};
RETAIL_VTABLE_ALIAS("_vt$11cScreenTint", "cScreenTint_vtbl")
struct cShadow : cVisualEffect { virtual ~cShadow(); };
RETAIL_VTABLE_ALIAS("_vt$7cShadow", "cShadow_vtbl")
struct cSnowSurface : cVisualEffect { virtual ~cSnowSurface(); };
RETAIL_VTABLE_ALIAS("_vt$12cSnowSurface", "cSnowSurface_vtbl")
struct cBoardTrail : cVisualEffect { virtual ~cBoardTrail(); };
RETAIL_VTABLE_ALIAS("_vt$11cBoardTrail", "cBoardTrail_vtbl")
struct cFlags : cVisualEffect { virtual ~cFlags(); };
RETAIL_VTABLE_ALIAS("_vt$6cFlags", "cFlags_vtbl")
struct cPowerUpFXToggles : cVisualEffect { virtual ~cPowerUpFXToggles(); };
RETAIL_VTABLE_ALIAS("_vt$17cPowerUpFXToggles", "cPowerUpFXToggles_vtbl")
struct cSnowfallToggles : cVisualEffect { virtual ~cSnowfallToggles(); };
RETAIL_VTABLE_ALIAS("_vt$16cSnowfallToggles", "cSnowfallToggles_vtbl")
struct cSplashToggles : cVisualEffect { virtual ~cSplashToggles(); };
RETAIL_VTABLE_ALIAS("_vt$14cSplashToggles", "cSplashToggles_vtbl")
// cTube's constructor and destructor are inline ([R] the PS2 manager's ctor and cSimpleTube's ctor / dtor inline
// them); their out-of-line copies cTube_cTube and _$_5cTube stay C functions.
struct cTube : cVisualEffect {
    cTube() {}
    virtual ~cTube() {}
    virtual void render() __asm__("cTube_render__FPv");
    virtual void update() __asm__("cTube_update__FPv");
    static int* Enable() __asm__("cTube_Enable");
    static int* ScaleWidth() __asm__("cTube_ScaleWidth");
    static int* ScaleHeight() __asm__("cTube_ScaleHeight");
    static int* R() __asm__("cTube_R");
    static int* G() __asm__("cTube_G");
    static int* B() __asm__("cTube_B");
};
RETAIL_VTABLE_ALIAS("_vt$5cTube", "cTube_vtbl")
struct cPathArrow : cVisualEffect {
    cPathArrow() __asm__("cPathArrow_cPathArrow");
    virtual ~cPathArrow();
    virtual void update() __asm__("cPathArrow_update__FPv");
    virtual void render() __asm__("cPathArrow_render__FPv");
};
RETAIL_VTABLE_ALIAS("_vt$10cPathArrow", "cPathArrow_vtbl")

struct cVisualEffectsMan {
    cRenderToggles* m_RenderToggles;        // 0x00 [O]; [R] ctor 0; PS2 ctor "RenderToggles" (cRenderToggles_vtbl)
    cVisualEffectsTest* m_VisualEffectsTest; // 0x04 [O]; [R] ctor 0; PS2 ctor "VisualEffectsTest" (cVisualEffectsTest_vtbl)
    cLightGlow* m_LightGlow;                // 0x08 [O]; [R] ctor 0; PS2 ctor "LightGlow" (cLightGlow_vtbl)
    cPlants* m_Plants;                      // 0x0C [O]; [R] ctor 0; PS2 ctor "Plants" (cPlants_vtbl)
    cDepthFog* m_DepthFog;                  // 0x10 [O]; [R] ctor 0; PS2 ctor "DepthFog" (cDepthFog_vtbl)
    cHeightFog* m_HeightFog;                // 0x14 [O]; [R] ctor 0; PS2 ctor "HeightFog" (cHeightFog_vtbl)
    cDetailSystem* m_DetailSystem;          // 0x18 [O]; [R] ctor 0; PS2 ctor "DetailSystem" (cDetailSystem_cDetailSystem)
    cScreenTint* m_ScreenTint;              // 0x1C [O]; [R] ctor 0; PS2 ctor "ScreenTint" (cScreenTint_vtbl)
    cShadow* m_Shadow;                      // 0x20 [O]; [R] ctor 0; PS2 ctor "Shadow" (cShadow_vtbl)
    cSnowSurface* m_SnowSurface;            // 0x24 [O]; [R] ctor 0; PS2 ctor "SnowSurface" (cSnowSurface_vtbl)
    cBoardTrail* m_BoardTrail;              // 0x28 [O]; [R] ctor 0; PS2 ctor "BoardTrail" (cBoardTrail_vtbl)
    cFlags* m_Flags;                        // 0x2C [O]; [R] ctor 0; PS2 ctor "Flags" (cFlags_vtbl)
    cPowerUpFXToggles* m_PowerUpFXToggles;  // 0x30 [O]; [R] ctor 0; PS2 ctor "PowerUpFXToggles" (cPowerUpFXToggles_vtbl)
    cSnowfallToggles* m_SnowfallToggles;    // 0x34 [O]; [R] ctor 0; PS2 ctor "SnowfallToggles" (cSnowfallToggles_vtbl)
    cSplashToggles* m_SplashToggles;        // 0x38 [O]; [R] ctor 0; PS2 ctor "SplashToggles" (cSplashToggles_vtbl)
    cTube* m_Tube;                          // 0x3C [O]; [R] ctor 0; PS2 ctor "Tube" (cTube_vtbl)
    cPathArrow* m_PathArrow;                // 0x40 [O]; [R] ctor 0; PS2 ctor "PathArrow" (cPathArrow_cPathArrow)
    //   the vptr 0x44 [R] cVisualEffectsMan_vtbl (ctor and dtor); [U] cVisualEffectsObjNode calls slots 1-3

    // Methods bound to their retail symbols by asm labels; the virtuals in cVisualEffectsMan_vtbl's slot order.
    cVisualEffectsMan() __asm__("cVisualEffectsMan_cVisualEffectsMan");
    virtual ~cVisualEffectsMan() {}         // 1
    virtual void update() = 0;              // 2
    virtual void render() = 0;              // 3
    void commonUpdate(int i) __asm__("cVisualEffectsMan_commonUpdate");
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

// cPS2VisualEffectsMan: the PS2 platform class (On Tour's PSP twin is cPSPVisualEffectsMan); adds no members. [U] its
// dtor deletes all 17 objects through their slot 1, update calls each one's slot 2 then commonUpdate per camera, render
// each one's slot 3 (all 17 read; preview == retail per tools/layout_xlate.py).
struct cPS2VisualEffectsMan : cVisualEffectsMan {
    // cVisualEffectsMan: the vptr 0x44 [R] cPS2VisualEffectsMan_vtbl (ctor; dtor, which then stores
    //   cVisualEffectsMan_vtbl); the ctor allocates the 17 effects ([R] the tags are the member names)

    // Methods bound to their retail symbols by asm labels.
    cPS2VisualEffectsMan() __asm__("cPS2VisualEffectsMan_cPS2VisualEffectsMan");
    virtual ~cPS2VisualEffectsMan();        // 1 (_$_20cPS2VisualEffectsMan)
    virtual void update() __asm__("cPS2VisualEffectsMan_update");   // 2
    virtual void render() __asm__("cPS2VisualEffectsMan_render");   // 3
};

CHECK_SIZE(cPS2VisualEffectsMan, 0x48);
RETAIL_VTABLE_ALIAS("_vt$20cPS2VisualEffectsMan", "cPS2VisualEffectsMan_vtbl")

#endif /* VISUALFX_VISUALEFFECTSMAN_H */
