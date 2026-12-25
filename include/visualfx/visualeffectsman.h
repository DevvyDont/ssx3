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
// camera). cGame::load wraps the result in a cVisualEffectsObjNode (main/gameobjnodes.h).
// EA's source: d:/ssx/code/source/visualfx/visualeffectsman.cpp (July 2003 preview assert strings). Retail methods:
// unit visualfx/visualeffectsman (0x002EFF90 visualEffectsMan .. 0x002F00A0 commonUpdate, 0x002F0510 construct),
// visualfx/all_in_one_visualfx (0x002F8310, the base dtor) and, for cPS2VisualEffectsMan, visualfx/ps2visualeffectsman
// (0x002F0548 ctor ..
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
#include "bx/math3d.h"

struct t4Matrix;
struct tARGB;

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
};
RETAIL_VTABLE_ALIAS("_vt$9cDepthFog", "cDepthFog_vtbl")
struct cHeightFog : cVisualEffect { virtual ~cHeightFog(); 

    static float m_StartHeight __asm__("cHeightFog_m_StartHeight");
    static float m_Thickness __asm__("cHeightFog_m_Thickness");
    static int m_Enable __asm__("cHeightFog_m_Enable");
};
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
struct cBoardTrail : cVisualEffect { virtual ~cBoardTrail(); 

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
struct cSnowfallToggles : cVisualEffect { virtual ~cSnowfallToggles(); 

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
struct cSplashToggles : cVisualEffect { virtual ~cSplashToggles(); 

    static char m_CrystalTintMax[] __asm__("cSplashToggles_m_CrystalTintMax");
    static char m_CrystalTintMin[] __asm__("cSplashToggles_m_CrystalTintMin");
    static char m_DropTintMax[] __asm__("cSplashToggles_m_DropTintMax");
    static char m_DropTintMin[] __asm__("cSplashToggles_m_DropTintMin");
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

    static float m_ScaleHeight __asm__("cTube_m_ScaleHeight");
    static float m_ScaleWidth __asm__("cTube_m_ScaleWidth");
    static int m_B __asm__("cTube_m_B");
    static int m_Enable __asm__("cTube_m_Enable");
    static int m_G __asm__("cTube_m_G");
    static int m_R __asm__("cTube_m_R");
};
RETAIL_VTABLE_ALIAS("_vt$5cTube", "cTube_vtbl")
struct cPathArrow : cVisualEffect {
    cPathArrow() __asm__("cPathArrow_cPathArrow");
    virtual ~cPathArrow();
    virtual void update() __asm__("cPathArrow_update__FPv");
    virtual void render() __asm__("cPathArrow_render__FPv");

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

    static int viewQueryIds __asm__("cPS2VisualEffectsMan_viewQueryIds");
};

CHECK_SIZE(cPS2VisualEffectsMan, 0x48);
RETAIL_VTABLE_ALIAS("_vt$20cPS2VisualEffectsMan", "cPS2VisualEffectsMan_vtbl")

extern char cVisualEffect_vtbl[];
extern void* cTube_vtbl[];
extern void* cVisualEffectsMan_vtbl[];

extern "C" t4Matrix* cPlants_getDeformationMatrix(float* pos);
struct cVisualEffectsMan;
extern "C" cVisualEffectsMan* cVisualEffectsMan_construct();

#endif /* VISUALFX_VISUALEFFECTSMAN_H */
