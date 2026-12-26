#ifndef MAIN_DEBUGMENU_H
#define MAIN_DEBUGMENU_H
#pragma interface

// The visual effects' debug menus: a cMenu (util/menu.h) for each effect, whose members are its rows, and two menus
// that link to them. EA's sources are main/visualeffectsmenu.cpp and, for the last two, main/aivisualeffectsmenu.cpp.
//
// Every class has the same shape: the constructor names its rows (a title, a space of 40, then a row for each of the
// effect's settings, which are the effect's own globals) and adds them in order; the destructor is the compiler's own;
// onGainFocus and onLoseFocus only call cMenu's. The names are On Tour's (docs/classes/debugmenu.md).

#include "layout.h"
#include "vtable.h"
#include "util/menu.h"

struct cRenderTogglesMenu : cMenu {
    cNullMenuItem TitleItem;                         // 0x130
    cSpaceMenuItem SpaceItem;                        // 0x14C
    cIntMenuItem AIUpdatesPerRenderItem;             // 0x164
    cIntMenuItem DisplayRenderStatsItem;             // 0x194
    cIntMenuItem ResetStatsItem;                     // 0x1C4
    cIntMenuItem UseSmallTexture0Item;               // 0x1F4
    cIntMenuItem UseSmallTexture1Item;               // 0x224
    cIntMenuItem DisablePatchesItem;                 // 0x254
    cIntMenuItem DisablePatchReflectionItem;         // 0x284
    cIntMenuItem DisablePatchShadowItem;             // 0x2B4
    cIntMenuItem DisableSparklesItem;                // 0x2E4
    cIntMenuItem DisableLineStripsItem;              // 0x314
    cIntMenuItem DisableTriStripsItem;               // 0x344
    cIntMenuItem DisableTransformStripsItem;         // 0x374
    cIntMenuItem DisableMeshesItem;                  // 0x3A4
    cIntMenuItem DisableMeshReflectionItem;          // 0x3D4
    cIntMenuItem DisableStaticEmittersItem;          // 0x404
    cIntMenuItem DisableDynamicEmittersItem;         // 0x434
    cIntMenuItem DisableDynamicColourEmittersItem;   // 0x464
    cIntMenuItem DisableSpritesItem;                 // 0x494
    cIntMenuItem Disable3DSpritesItem;               // 0x4C4
    cIntMenuItem DisableTextureRectsItem;            // 0x4F4
    cIntMenuItem DisablePlayerStripsItem;            // 0x524
    cIntMenuItem DisableShadowsItem;                 // 0x554
    cIntMenuItem DisableBoardTrailItem;              // 0x584
    cIntMenuItem DisableAIBoardTrailItem;            // 0x5B4
    cIntMenuItem DisableVisibilityRectsItem;         // 0x5E4
    cIntMenuItem DisableSnowFallItem;                // 0x614
    cIntMenuItem DisableBoardWakeItem;               // 0x644
    cIntMenuItem DisableSkyBoxItem;                  // 0x674
    cIntMenuItem DisableCharacterSpecularItem;       // 0x6A4
    cIntMenuItem DisableAIVisualFXItem;              // 0x6D4
    cIntMenuItem DisableBoundingBoxesItem;           // 0x704
    cIntMenuItem UseReflectionVectorItem;            // 0x734
    cIntMenuItem DisableHUDItem;                     // 0x764
    cIntMenuItem TestTunnelItem;                     // 0x794
    cFloatMenuItem ParticleSizeScaleItem;            // 0x7C4
    cIntMenuItem TestSurfaceTypesItem;               // 0x7F8
    cIntMenuItem SoftwareDynamicParticleSystemsItem; // 0x828
    cIntMenuItem TempIntItem;                        // 0x858
    cFloatMenuItem Prog2xItem;                       // 0x888
    cFloatMenuItem Prog2yItem;                       // 0x8BC
    cFloatMenuItem Prog2zItem;                       // 0x8F0
    cFloatMenuItem Prog2wItem;                       // 0x924
    cIntMenuItem DebugInfoItem;                      // 0x958
    cIntMenuItem DebugNISMemInfoItem;                // 0x988
    cIntMenuItem DebugGameModeInfoItem;              // 0x9B8
    cIntMenuItem ProfileIndividualFXItem;            // 0x9E8
    cIntMenuItem ShowSurfaceTypesItem;               // 0xA18

    cRenderTogglesMenu();
    // The cMenu virtuals it overrides (cRenderTogglesMenu_vtbl slots 6 and 7).
    virtual void onGainFocus(cMenuSys* menuSys) { cMenu::onGainFocus(menuSys); }
    virtual void onLoseFocus() { cMenu::onLoseFocus(); }
};

CHECK_OFFSET(cRenderTogglesMenu, TitleItem, 0x130);
CHECK_OFFSET(cRenderTogglesMenu, SpaceItem, 0x14C);
CHECK_OFFSET(cRenderTogglesMenu, AIUpdatesPerRenderItem, 0x164);
CHECK_OFFSET(cRenderTogglesMenu, DisplayRenderStatsItem, 0x194);
CHECK_OFFSET(cRenderTogglesMenu, ResetStatsItem, 0x1C4);
CHECK_OFFSET(cRenderTogglesMenu, UseSmallTexture0Item, 0x1F4);
CHECK_OFFSET(cRenderTogglesMenu, UseSmallTexture1Item, 0x224);
CHECK_OFFSET(cRenderTogglesMenu, DisablePatchesItem, 0x254);
CHECK_OFFSET(cRenderTogglesMenu, DisablePatchReflectionItem, 0x284);
CHECK_OFFSET(cRenderTogglesMenu, DisablePatchShadowItem, 0x2B4);
CHECK_OFFSET(cRenderTogglesMenu, DisableSparklesItem, 0x2E4);
CHECK_OFFSET(cRenderTogglesMenu, DisableLineStripsItem, 0x314);
CHECK_OFFSET(cRenderTogglesMenu, DisableTriStripsItem, 0x344);
CHECK_OFFSET(cRenderTogglesMenu, DisableTransformStripsItem, 0x374);
CHECK_OFFSET(cRenderTogglesMenu, DisableMeshesItem, 0x3A4);
CHECK_OFFSET(cRenderTogglesMenu, DisableMeshReflectionItem, 0x3D4);
CHECK_OFFSET(cRenderTogglesMenu, DisableStaticEmittersItem, 0x404);
CHECK_OFFSET(cRenderTogglesMenu, DisableDynamicEmittersItem, 0x434);
CHECK_OFFSET(cRenderTogglesMenu, DisableDynamicColourEmittersItem, 0x464);
CHECK_OFFSET(cRenderTogglesMenu, DisableSpritesItem, 0x494);
CHECK_OFFSET(cRenderTogglesMenu, Disable3DSpritesItem, 0x4C4);
CHECK_OFFSET(cRenderTogglesMenu, DisableTextureRectsItem, 0x4F4);
CHECK_OFFSET(cRenderTogglesMenu, DisablePlayerStripsItem, 0x524);
CHECK_OFFSET(cRenderTogglesMenu, DisableShadowsItem, 0x554);
CHECK_OFFSET(cRenderTogglesMenu, DisableBoardTrailItem, 0x584);
CHECK_OFFSET(cRenderTogglesMenu, DisableAIBoardTrailItem, 0x5B4);
CHECK_OFFSET(cRenderTogglesMenu, DisableVisibilityRectsItem, 0x5E4);
CHECK_OFFSET(cRenderTogglesMenu, DisableSnowFallItem, 0x614);
CHECK_OFFSET(cRenderTogglesMenu, DisableBoardWakeItem, 0x644);
CHECK_OFFSET(cRenderTogglesMenu, DisableSkyBoxItem, 0x674);
CHECK_OFFSET(cRenderTogglesMenu, DisableCharacterSpecularItem, 0x6A4);
CHECK_OFFSET(cRenderTogglesMenu, DisableAIVisualFXItem, 0x6D4);
CHECK_OFFSET(cRenderTogglesMenu, DisableBoundingBoxesItem, 0x704);
CHECK_OFFSET(cRenderTogglesMenu, UseReflectionVectorItem, 0x734);
CHECK_OFFSET(cRenderTogglesMenu, DisableHUDItem, 0x764);
CHECK_OFFSET(cRenderTogglesMenu, TestTunnelItem, 0x794);
CHECK_OFFSET(cRenderTogglesMenu, ParticleSizeScaleItem, 0x7C4);
CHECK_OFFSET(cRenderTogglesMenu, TestSurfaceTypesItem, 0x7F8);
CHECK_OFFSET(cRenderTogglesMenu, SoftwareDynamicParticleSystemsItem, 0x828);
CHECK_OFFSET(cRenderTogglesMenu, TempIntItem, 0x858);
CHECK_OFFSET(cRenderTogglesMenu, Prog2xItem, 0x888);
CHECK_OFFSET(cRenderTogglesMenu, Prog2yItem, 0x8BC);
CHECK_OFFSET(cRenderTogglesMenu, Prog2zItem, 0x8F0);
CHECK_OFFSET(cRenderTogglesMenu, Prog2wItem, 0x924);
CHECK_OFFSET(cRenderTogglesMenu, DebugInfoItem, 0x958);
CHECK_OFFSET(cRenderTogglesMenu, DebugNISMemInfoItem, 0x988);
CHECK_OFFSET(cRenderTogglesMenu, DebugGameModeInfoItem, 0x9B8);
CHECK_OFFSET(cRenderTogglesMenu, ProfileIndividualFXItem, 0x9E8);
CHECK_OFFSET(cRenderTogglesMenu, ShowSurfaceTypesItem, 0xA18);
CHECK_SIZE(cRenderTogglesMenu, 0xA48);
RETAIL_VTABLE_ALIAS("_vt$18cRenderTogglesMenu", "cRenderTogglesMenu_vtbl")

// The HUD elements' test values and the world painter's layer display (0x494).
struct cVisualEffectsTestMenu : cMenu {
    cNullMenuItem TitleItem;             // 0x130
    cSpaceMenuItem SpaceItem;            // 0x14C
    cIntMenuItem HUDEnableItem;          // 0x164
    cIntMenuItem ShowCurrentElementItem; // 0x194
    cIntMenuItem HUDPrintItem;           // 0x1C4
    cIntMenuItem CurrElementItem;        // 0x1F4
    cIntMenuItem PositionXItem;          // 0x224
    cIntMenuItem PositionYItem;          // 0x254
    cIntMenuItem SizeXItem;              // 0x284
    cIntMenuItem SizeYItem;              // 0x2B4
    cIntMenuItem ScaleXItem;             // 0x2E4
    cIntMenuItem ScaleYItem;             // 0x314
    cIntMenuItem AlphaItem;              // 0x344
    cIntMenuItem RedItem;                // 0x374
    cIntMenuItem GreenItem;              // 0x3A4
    cIntMenuItem BlueItem;               // 0x3D4
    cIntMenuItem LayerOffsetItem;        // 0x404
    cIntMenuItem EnableItem;             // 0x434
    cIntMenuItem LayerIdItem;            // 0x464

    cVisualEffectsTestMenu();
    // The cMenu virtuals it overrides (cVisualEffectsTestMenu_vtbl slots 6 and 7).
    virtual void onGainFocus(cMenuSys* menuSys) { cMenu::onGainFocus(menuSys); }
    virtual void onLoseFocus() { cMenu::onLoseFocus(); }
};

CHECK_OFFSET(cVisualEffectsTestMenu, TitleItem, 0x130);
CHECK_OFFSET(cVisualEffectsTestMenu, SpaceItem, 0x14C);
CHECK_OFFSET(cVisualEffectsTestMenu, HUDEnableItem, 0x164);
CHECK_OFFSET(cVisualEffectsTestMenu, ShowCurrentElementItem, 0x194);
CHECK_OFFSET(cVisualEffectsTestMenu, HUDPrintItem, 0x1C4);
CHECK_OFFSET(cVisualEffectsTestMenu, CurrElementItem, 0x1F4);
CHECK_OFFSET(cVisualEffectsTestMenu, PositionXItem, 0x224);
CHECK_OFFSET(cVisualEffectsTestMenu, PositionYItem, 0x254);
CHECK_OFFSET(cVisualEffectsTestMenu, SizeXItem, 0x284);
CHECK_OFFSET(cVisualEffectsTestMenu, SizeYItem, 0x2B4);
CHECK_OFFSET(cVisualEffectsTestMenu, ScaleXItem, 0x2E4);
CHECK_OFFSET(cVisualEffectsTestMenu, ScaleYItem, 0x314);
CHECK_OFFSET(cVisualEffectsTestMenu, AlphaItem, 0x344);
CHECK_OFFSET(cVisualEffectsTestMenu, RedItem, 0x374);
CHECK_OFFSET(cVisualEffectsTestMenu, GreenItem, 0x3A4);
CHECK_OFFSET(cVisualEffectsTestMenu, BlueItem, 0x3D4);
CHECK_OFFSET(cVisualEffectsTestMenu, LayerOffsetItem, 0x404);
CHECK_OFFSET(cVisualEffectsTestMenu, EnableItem, 0x434);
CHECK_OFFSET(cVisualEffectsTestMenu, LayerIdItem, 0x464);
CHECK_SIZE(cVisualEffectsTestMenu, 0x494);
RETAIL_VTABLE_ALIAS("_vt$22cVisualEffectsTestMenu", "cVisualEffectsTestMenu_vtbl")

struct cPlantsMenu : cMenu {
    cNullMenuItem TitleItem;              // 0x130
    cSpaceMenuItem SpaceItem;             // 0x14C
    cIntMenuItem EnableItem;              // 0x164
    cFloatMenuItem SwayAmplitudeItem;     // 0x194
    cFloatMenuItem SwayOffsetItem;        // 0x1C8
    cFloatMenuItem BranchAmplitudeItem;   // 0x1FC
    cFloatMenuItem RotationAmplitudeItem; // 0x230
    cFloatMenuItem PositionScaleItem;     // 0x264
    cIntMenuItem SwayFrequencyItem;       // 0x298
    cFloatMenuItem RotationFrequencyItem; // 0x2C8
    cFloatMenuItem BranchFrequencyItem;   // 0x2FC
    cFloatMenuItem BranchFrequency2Item;  // 0x330
    cFloatMenuItem SwayDirectionItem;     // 0x364
    cFloatMenuItem BranchDirectionItem;   // 0x398

    cPlantsMenu();
    // The cMenu virtuals it overrides (cPlantsMenu_vtbl slots 6 and 7).
    virtual void onGainFocus(cMenuSys* menuSys) { cMenu::onGainFocus(menuSys); }
    virtual void onLoseFocus() { cMenu::onLoseFocus(); }
};

CHECK_OFFSET(cPlantsMenu, TitleItem, 0x130);
CHECK_OFFSET(cPlantsMenu, SpaceItem, 0x14C);
CHECK_OFFSET(cPlantsMenu, EnableItem, 0x164);
CHECK_OFFSET(cPlantsMenu, SwayAmplitudeItem, 0x194);
CHECK_OFFSET(cPlantsMenu, SwayOffsetItem, 0x1C8);
CHECK_OFFSET(cPlantsMenu, BranchAmplitudeItem, 0x1FC);
CHECK_OFFSET(cPlantsMenu, RotationAmplitudeItem, 0x230);
CHECK_OFFSET(cPlantsMenu, PositionScaleItem, 0x264);
CHECK_OFFSET(cPlantsMenu, SwayFrequencyItem, 0x298);
CHECK_OFFSET(cPlantsMenu, RotationFrequencyItem, 0x2C8);
CHECK_OFFSET(cPlantsMenu, BranchFrequencyItem, 0x2FC);
CHECK_OFFSET(cPlantsMenu, BranchFrequency2Item, 0x330);
CHECK_OFFSET(cPlantsMenu, SwayDirectionItem, 0x364);
CHECK_OFFSET(cPlantsMenu, BranchDirectionItem, 0x398);
CHECK_SIZE(cPlantsMenu, 0x3CC);
RETAIL_VTABLE_ALIAS("_vt$11cPlantsMenu", "cPlantsMenu_vtbl")

struct cLightGlowMenu : cMenu {
    cNullMenuItem TitleItem;             // 0x130
    cSpaceMenuItem SpaceItem;            // 0x14C
    cIntMenuItem EnableItem;             // 0x164
    cIntMenuItem OverrideWPItem;         // 0x194
    cIntMenuItem PS2CaptureSizeItem;     // 0x1C4
    cFloatMenuItem PS2MinIntensityItem;  // 0x1F4
    cFloatMenuItem PS2ModIntensityItem;  // 0x228
    cFloatMenuItem PS2CopyIntensityItem; // 0x25C
    cFloatMenuItem PS2FrameSrcScaleItem; // 0x290
    cFloatMenuItem PS2FrameDstScaleItem; // 0x2C4
    cFloatMenuItem PS2IntensityTex0Item; // 0x2F8
    cFloatMenuItem PS2IntensityTex1Item; // 0x32C
    cFloatMenuItem PS2IntensityTex2Item; // 0x360
    cFloatMenuItem PS2IntensityTex3Item; // 0x394
    cFloatMenuItem PS2JitterTexItem;     // 0x3C8
    cIntMenuItem PS2ShowTexturesItem;    // 0x3FC
    cFloatMenuItem SizeItem;             // 0x42C
    cFloatMenuItem CutoffItem;           // 0x460
    cFloatMenuItem ColourPowerItem;      // 0x494
    cFloatMenuItem ColourScaleItem;      // 0x4C8
    cFloatMenuItem ColourAmbientItem;    // 0x4FC
    cFloatMenuItem SizePowerItem;        // 0x530
    cFloatMenuItem SizeScaleItem;        // 0x564
    cFloatMenuItem SizeAmbientItem;      // 0x598
    cFloatMenuItem FadeRateItem;         // 0x5CC
    cIntMenuItem ClearAlphaItem;         // 0x600
    cFloatMenuItem IntensityRItem;       // 0x630
    cFloatMenuItem IntensityGItem;       // 0x664
    cFloatMenuItem IntensityBItem;       // 0x698
    cFloatMenuItem IntensityAItem;       // 0x6CC
    cFloatMenuItem IntensityScaleItem;   // 0x700

    cLightGlowMenu();
    // The cMenu virtuals it overrides (cLightGlowMenu_vtbl slots 6 and 7).
    virtual void onGainFocus(cMenuSys* menuSys) { cMenu::onGainFocus(menuSys); }
    virtual void onLoseFocus() { cMenu::onLoseFocus(); }
};

CHECK_OFFSET(cLightGlowMenu, TitleItem, 0x130);
CHECK_OFFSET(cLightGlowMenu, SpaceItem, 0x14C);
CHECK_OFFSET(cLightGlowMenu, EnableItem, 0x164);
CHECK_OFFSET(cLightGlowMenu, OverrideWPItem, 0x194);
CHECK_OFFSET(cLightGlowMenu, PS2CaptureSizeItem, 0x1C4);
CHECK_OFFSET(cLightGlowMenu, PS2MinIntensityItem, 0x1F4);
CHECK_OFFSET(cLightGlowMenu, PS2ModIntensityItem, 0x228);
CHECK_OFFSET(cLightGlowMenu, PS2CopyIntensityItem, 0x25C);
CHECK_OFFSET(cLightGlowMenu, PS2FrameSrcScaleItem, 0x290);
CHECK_OFFSET(cLightGlowMenu, PS2FrameDstScaleItem, 0x2C4);
CHECK_OFFSET(cLightGlowMenu, PS2IntensityTex0Item, 0x2F8);
CHECK_OFFSET(cLightGlowMenu, PS2IntensityTex1Item, 0x32C);
CHECK_OFFSET(cLightGlowMenu, PS2IntensityTex2Item, 0x360);
CHECK_OFFSET(cLightGlowMenu, PS2IntensityTex3Item, 0x394);
CHECK_OFFSET(cLightGlowMenu, PS2JitterTexItem, 0x3C8);
CHECK_OFFSET(cLightGlowMenu, PS2ShowTexturesItem, 0x3FC);
CHECK_OFFSET(cLightGlowMenu, SizeItem, 0x42C);
CHECK_OFFSET(cLightGlowMenu, CutoffItem, 0x460);
CHECK_OFFSET(cLightGlowMenu, ColourPowerItem, 0x494);
CHECK_OFFSET(cLightGlowMenu, ColourScaleItem, 0x4C8);
CHECK_OFFSET(cLightGlowMenu, ColourAmbientItem, 0x4FC);
CHECK_OFFSET(cLightGlowMenu, SizePowerItem, 0x530);
CHECK_OFFSET(cLightGlowMenu, SizeScaleItem, 0x564);
CHECK_OFFSET(cLightGlowMenu, SizeAmbientItem, 0x598);
CHECK_OFFSET(cLightGlowMenu, FadeRateItem, 0x5CC);
CHECK_OFFSET(cLightGlowMenu, ClearAlphaItem, 0x600);
CHECK_OFFSET(cLightGlowMenu, IntensityRItem, 0x630);
CHECK_OFFSET(cLightGlowMenu, IntensityGItem, 0x664);
CHECK_OFFSET(cLightGlowMenu, IntensityBItem, 0x698);
CHECK_OFFSET(cLightGlowMenu, IntensityAItem, 0x6CC);
CHECK_OFFSET(cLightGlowMenu, IntensityScaleItem, 0x700);
CHECK_SIZE(cLightGlowMenu, 0x734);
RETAIL_VTABLE_ALIAS("_vt$14cLightGlowMenu", "cLightGlowMenu_vtbl")

struct cDepthFogMenu : cMenu {
    cNullMenuItem TitleItem;             // 0x130
    cSpaceMenuItem SpaceItem;            // 0x14C
    cIntMenuItem EnableItem;             // 0x164
    cIntMenuItem OverrideWPItem;         // 0x194
    cFloatMenuItem NearPlaneItem;        // 0x1C4
    cFloatMenuItem FarPlaneItem;         // 0x1F8
    cIntMenuItem ExponentItem;           // 0x22C
    cFloatMenuItem DensityItem;          // 0x25C
    cFloatMenuItem XBoxDensityScaleItem; // 0x290
    cARGBMenuItem ColourItem;            // 0x2C4

    cDepthFogMenu();
    // The cMenu virtuals it overrides (cDepthFogMenu_vtbl slots 6 and 7).
    virtual void onGainFocus(cMenuSys* menuSys) { cMenu::onGainFocus(menuSys); }
    virtual void onLoseFocus() { cMenu::onLoseFocus(); }
};

CHECK_OFFSET(cDepthFogMenu, TitleItem, 0x130);
CHECK_OFFSET(cDepthFogMenu, SpaceItem, 0x14C);
CHECK_OFFSET(cDepthFogMenu, EnableItem, 0x164);
CHECK_OFFSET(cDepthFogMenu, OverrideWPItem, 0x194);
CHECK_OFFSET(cDepthFogMenu, NearPlaneItem, 0x1C4);
CHECK_OFFSET(cDepthFogMenu, FarPlaneItem, 0x1F8);
CHECK_OFFSET(cDepthFogMenu, ExponentItem, 0x22C);
CHECK_OFFSET(cDepthFogMenu, DensityItem, 0x25C);
CHECK_OFFSET(cDepthFogMenu, XBoxDensityScaleItem, 0x290);
CHECK_OFFSET(cDepthFogMenu, ColourItem, 0x2C4);
CHECK_SIZE(cDepthFogMenu, 0x920);
RETAIL_VTABLE_ALIAS("_vt$13cDepthFogMenu", "cDepthFogMenu_vtbl")

struct cHeightFogMenu : cMenu {
    cNullMenuItem TitleItem;         // 0x130
    cSpaceMenuItem SpaceItem;        // 0x14C
    cIntMenuItem EnableItem;         // 0x164
    cFloatMenuItem StartHeightItem;  // 0x194
    cFloatMenuItem ThicknessItem;    // 0x1C8

    cHeightFogMenu();
    // The cMenu virtuals it overrides (cHeightFogMenu_vtbl slots 6 and 7).
    virtual void onGainFocus(cMenuSys* menuSys) { cMenu::onGainFocus(menuSys); }
    virtual void onLoseFocus() { cMenu::onLoseFocus(); }
};

CHECK_OFFSET(cHeightFogMenu, TitleItem, 0x130);
CHECK_OFFSET(cHeightFogMenu, SpaceItem, 0x14C);
CHECK_OFFSET(cHeightFogMenu, EnableItem, 0x164);
CHECK_OFFSET(cHeightFogMenu, StartHeightItem, 0x194);
CHECK_OFFSET(cHeightFogMenu, ThicknessItem, 0x1C8);
CHECK_SIZE(cHeightFogMenu, 0x1FC);
RETAIL_VTABLE_ALIAS("_vt$14cHeightFogMenu", "cHeightFogMenu_vtbl")

struct cDetailSystemMenu : cMenu {
    cNullMenuItem TitleItem;              // 0x130
    cSpaceMenuItem SpaceItem;             // 0x14C
    cIntMenuItem EnableItem;              // 0x164
    cFloatMenuItem SpinScaleItem;         // 0x194
    cFloatMenuItem PS2SparkleCountItem;   // 0x1C8
    cFloatMenuItem PS2SparkleSizeItem;    // 0x1FC
    cFloatMenuItem PS2MinSparkleSizeItem; // 0x230
    cFloatMenuItem PS2MaxSparkleSizeItem; // 0x264
    cFloatMenuItem XBoxNumSparklesItem;   // 0x298
    cFloatMenuItem XBoxSizeItem;          // 0x2CC
    cFloatMenuItem XBoxMinSizeItem;       // 0x300
    cFloatMenuItem XBoxMaxSizeItem;       // 0x334

    cDetailSystemMenu();
    // The cMenu virtuals it overrides (cDetailSystemMenu_vtbl slots 6 and 7).
    virtual void onGainFocus(cMenuSys* menuSys) { cMenu::onGainFocus(menuSys); }
    virtual void onLoseFocus() { cMenu::onLoseFocus(); }
};

CHECK_OFFSET(cDetailSystemMenu, TitleItem, 0x130);
CHECK_OFFSET(cDetailSystemMenu, SpaceItem, 0x14C);
CHECK_OFFSET(cDetailSystemMenu, EnableItem, 0x164);
CHECK_OFFSET(cDetailSystemMenu, SpinScaleItem, 0x194);
CHECK_OFFSET(cDetailSystemMenu, PS2SparkleCountItem, 0x1C8);
CHECK_OFFSET(cDetailSystemMenu, PS2SparkleSizeItem, 0x1FC);
CHECK_OFFSET(cDetailSystemMenu, PS2MinSparkleSizeItem, 0x230);
CHECK_OFFSET(cDetailSystemMenu, PS2MaxSparkleSizeItem, 0x264);
CHECK_OFFSET(cDetailSystemMenu, XBoxNumSparklesItem, 0x298);
CHECK_OFFSET(cDetailSystemMenu, XBoxSizeItem, 0x2CC);
CHECK_OFFSET(cDetailSystemMenu, XBoxMinSizeItem, 0x300);
CHECK_OFFSET(cDetailSystemMenu, XBoxMaxSizeItem, 0x334);
CHECK_SIZE(cDetailSystemMenu, 0x368);
RETAIL_VTABLE_ALIAS("_vt$17cDetailSystemMenu", "cDetailSystemMenu_vtbl")

struct cShellRendererMenu : cMenu {
    cNullMenuItem TitleItem;            // 0x130
    cSpaceMenuItem SpaceItem;           // 0x14C
    cIntMenuItem EnableItem;            // 0x164
    cIntMenuItem ModelTextureIdItem;    // 0x194
    cIntMenuItem ShellTextureIdItem;    // 0x1C4
    cIntMenuItem NearPlaneItem;         // 0x1F4
    cIntMenuItem FarPlaneItem;          // 0x224
    cIntMenuItem DistScaleItem;         // 0x254
    cFloatMenuItem DepthScaleItem;      // 0x284
    cFloatMenuItem DepthBrightnessItem; // 0x2B8
    cIntMenuItem MaxShellsItem;         // 0x2EC

    cShellRendererMenu();
    // The cMenu virtuals it overrides (cShellRendererMenu_vtbl slots 6 and 7).
    virtual void onGainFocus(cMenuSys* menuSys) { cMenu::onGainFocus(menuSys); }
    virtual void onLoseFocus() { cMenu::onLoseFocus(); }
};

CHECK_OFFSET(cShellRendererMenu, TitleItem, 0x130);
CHECK_OFFSET(cShellRendererMenu, SpaceItem, 0x14C);
CHECK_OFFSET(cShellRendererMenu, EnableItem, 0x164);
CHECK_OFFSET(cShellRendererMenu, ModelTextureIdItem, 0x194);
CHECK_OFFSET(cShellRendererMenu, ShellTextureIdItem, 0x1C4);
CHECK_OFFSET(cShellRendererMenu, NearPlaneItem, 0x1F4);
CHECK_OFFSET(cShellRendererMenu, FarPlaneItem, 0x224);
CHECK_OFFSET(cShellRendererMenu, DistScaleItem, 0x254);
CHECK_OFFSET(cShellRendererMenu, DepthScaleItem, 0x284);
CHECK_OFFSET(cShellRendererMenu, DepthBrightnessItem, 0x2B8);
CHECK_OFFSET(cShellRendererMenu, MaxShellsItem, 0x2EC);
CHECK_SIZE(cShellRendererMenu, 0x31C);
RETAIL_VTABLE_ALIAS("_vt$18cShellRendererMenu", "cShellRendererMenu_vtbl")

struct cScreenTintMenu : cMenu {
    cNullMenuItem TitleItem;              // 0x130
    cSpaceMenuItem SpaceItem;             // 0x14C
    cIntMenuItem EnableItem;              // 0x164
    cIntMenuItem OverrideWPItem;          // 0x194
    cIntMenuItem DisplayValuesItem;       // 0x1C4
    cFloatMenuItem ColourRItem;           // 0x1F4
    cFloatMenuItem ColourGItem;           // 0x228
    cFloatMenuItem ColourBItem;           // 0x25C
    cFloatMenuItem FillRItem;             // 0x290
    cFloatMenuItem FillGItem;             // 0x2C4
    cFloatMenuItem FillBItem;             // 0x2F8
    cFloatMenuItem XNColourRItem;         // 0x32C
    cFloatMenuItem XNColourGItem;         // 0x360
    cFloatMenuItem XNColourBItem;         // 0x394
    cFloatMenuItem XNLerpItem;            // 0x3C8
    cIntMenuItem LightningEnableItem;     // 0x3FC
    cIntMenuItem FrameIdItem;             // 0x42C
    cFloatMenuItem LightningChanceItem;   // 0x45C
    cIntMenuItem LightningFadeInItem;     // 0x490
    cIntMenuItem LightningFadeOutItem;    // 0x4C0
    cIntMenuItem LightningFadeIn2Item;    // 0x4F0
    cIntMenuItem LightningFadeIn3Item;    // 0x520
    cFloatMenuItem LightningScaleItem;    // 0x550
    cFloatMenuItem LightningScale2Item;   // 0x584
    cFloatMenuItem LightningScale3Item;   // 0x5B8
    cFloatMenuItem LightningColourRItem;  // 0x5EC
    cFloatMenuItem LightningColourGItem;  // 0x620
    cFloatMenuItem LightningColourBItem;  // 0x654
    cFloatMenuItem LightningColour2RItem; // 0x688
    cFloatMenuItem LightningColour2GItem; // 0x6BC
    cFloatMenuItem LightningColour2BItem; // 0x6F0
    cFloatMenuItem LightningColour3RItem; // 0x724
    cFloatMenuItem LightningColour3GItem; // 0x758
    cFloatMenuItem LightningColour3BItem; // 0x78C
    cIntMenuItem GammaEnableItem;         // 0x7C0
    cFloatMenuItem GammaPowerItem;        // 0x7F0
    cFloatMenuItem GammaColourRItem;      // 0x824
    cFloatMenuItem GammaColourGItem;      // 0x858
    cFloatMenuItem GammaColourBItem;      // 0x88C
    cFloatMenuItem GammaFillRItem;        // 0x8C0
    cFloatMenuItem GammaFillGItem;        // 0x8F4
    cFloatMenuItem GammaFillBItem;        // 0x928

    cScreenTintMenu();
    // The cMenu virtuals it overrides (cScreenTintMenu_vtbl slots 6 and 7).
    virtual void onGainFocus(cMenuSys* menuSys) { cMenu::onGainFocus(menuSys); }
    virtual void onLoseFocus() { cMenu::onLoseFocus(); }
};

CHECK_OFFSET(cScreenTintMenu, TitleItem, 0x130);
CHECK_OFFSET(cScreenTintMenu, SpaceItem, 0x14C);
CHECK_OFFSET(cScreenTintMenu, EnableItem, 0x164);
CHECK_OFFSET(cScreenTintMenu, OverrideWPItem, 0x194);
CHECK_OFFSET(cScreenTintMenu, DisplayValuesItem, 0x1C4);
CHECK_OFFSET(cScreenTintMenu, ColourRItem, 0x1F4);
CHECK_OFFSET(cScreenTintMenu, ColourGItem, 0x228);
CHECK_OFFSET(cScreenTintMenu, ColourBItem, 0x25C);
CHECK_OFFSET(cScreenTintMenu, FillRItem, 0x290);
CHECK_OFFSET(cScreenTintMenu, FillGItem, 0x2C4);
CHECK_OFFSET(cScreenTintMenu, FillBItem, 0x2F8);
CHECK_OFFSET(cScreenTintMenu, XNColourRItem, 0x32C);
CHECK_OFFSET(cScreenTintMenu, XNColourGItem, 0x360);
CHECK_OFFSET(cScreenTintMenu, XNColourBItem, 0x394);
CHECK_OFFSET(cScreenTintMenu, XNLerpItem, 0x3C8);
CHECK_OFFSET(cScreenTintMenu, LightningEnableItem, 0x3FC);
CHECK_OFFSET(cScreenTintMenu, FrameIdItem, 0x42C);
CHECK_OFFSET(cScreenTintMenu, LightningChanceItem, 0x45C);
CHECK_OFFSET(cScreenTintMenu, LightningFadeInItem, 0x490);
CHECK_OFFSET(cScreenTintMenu, LightningFadeOutItem, 0x4C0);
CHECK_OFFSET(cScreenTintMenu, LightningFadeIn2Item, 0x4F0);
CHECK_OFFSET(cScreenTintMenu, LightningFadeIn3Item, 0x520);
CHECK_OFFSET(cScreenTintMenu, LightningScaleItem, 0x550);
CHECK_OFFSET(cScreenTintMenu, LightningScale2Item, 0x584);
CHECK_OFFSET(cScreenTintMenu, LightningScale3Item, 0x5B8);
CHECK_OFFSET(cScreenTintMenu, LightningColourRItem, 0x5EC);
CHECK_OFFSET(cScreenTintMenu, LightningColourGItem, 0x620);
CHECK_OFFSET(cScreenTintMenu, LightningColourBItem, 0x654);
CHECK_OFFSET(cScreenTintMenu, LightningColour2RItem, 0x688);
CHECK_OFFSET(cScreenTintMenu, LightningColour2GItem, 0x6BC);
CHECK_OFFSET(cScreenTintMenu, LightningColour2BItem, 0x6F0);
CHECK_OFFSET(cScreenTintMenu, LightningColour3RItem, 0x724);
CHECK_OFFSET(cScreenTintMenu, LightningColour3GItem, 0x758);
CHECK_OFFSET(cScreenTintMenu, LightningColour3BItem, 0x78C);
CHECK_OFFSET(cScreenTintMenu, GammaEnableItem, 0x7C0);
CHECK_OFFSET(cScreenTintMenu, GammaPowerItem, 0x7F0);
CHECK_OFFSET(cScreenTintMenu, GammaColourRItem, 0x824);
CHECK_OFFSET(cScreenTintMenu, GammaColourGItem, 0x858);
CHECK_OFFSET(cScreenTintMenu, GammaColourBItem, 0x88C);
CHECK_OFFSET(cScreenTintMenu, GammaFillRItem, 0x8C0);
CHECK_OFFSET(cScreenTintMenu, GammaFillGItem, 0x8F4);
CHECK_OFFSET(cScreenTintMenu, GammaFillBItem, 0x928);
CHECK_SIZE(cScreenTintMenu, 0x95C);
RETAIL_VTABLE_ALIAS("_vt$15cScreenTintMenu", "cScreenTintMenu_vtbl")

struct cShadowMenu : cMenu {
    cNullMenuItem TitleItem;          // 0x130
    cSpaceMenuItem SpaceItem;         // 0x14C
    cIntMenuItem EnableItem;          // 0x164
    cIntMenuItem ShowShadowPolysItem; // 0x194
    cFloatMenuItem ShadowDirXItem;    // 0x1C4
    cFloatMenuItem ShadowDirYItem;    // 0x1F8
    cFloatMenuItem ShadowDirZItem;    // 0x22C
    cFloatMenuItem LengthItem;        // 0x260
    cFloatMenuItem IntensityItem;     // 0x294
    cFloatMenuItem StartUVItem;       // 0x2C8
    cFloatMenuItem EndUVItem;         // 0x2FC

    cShadowMenu();
    // The cMenu virtuals it overrides (cShadowMenu_vtbl slots 6 and 7).
    virtual void onGainFocus(cMenuSys* menuSys) { cMenu::onGainFocus(menuSys); }
    virtual void onLoseFocus() { cMenu::onLoseFocus(); }
};

CHECK_OFFSET(cShadowMenu, TitleItem, 0x130);
CHECK_OFFSET(cShadowMenu, SpaceItem, 0x14C);
CHECK_OFFSET(cShadowMenu, EnableItem, 0x164);
CHECK_OFFSET(cShadowMenu, ShowShadowPolysItem, 0x194);
CHECK_OFFSET(cShadowMenu, ShadowDirXItem, 0x1C4);
CHECK_OFFSET(cShadowMenu, ShadowDirYItem, 0x1F8);
CHECK_OFFSET(cShadowMenu, ShadowDirZItem, 0x22C);
CHECK_OFFSET(cShadowMenu, LengthItem, 0x260);
CHECK_OFFSET(cShadowMenu, IntensityItem, 0x294);
CHECK_OFFSET(cShadowMenu, StartUVItem, 0x2C8);
CHECK_OFFSET(cShadowMenu, EndUVItem, 0x2FC);
CHECK_SIZE(cShadowMenu, 0x330);
RETAIL_VTABLE_ALIAS("_vt$11cShadowMenu", "cShadowMenu_vtbl")

struct cSnowSurfaceMenu : cMenu {
    cNullMenuItem TitleItem;             // 0x130
    cSpaceMenuItem SpaceItem;            // 0x14C
    cIntMenuItem EnableItem;             // 0x164
    cIntMenuItem EnablePatchReflectItem; // 0x194
    cFloatMenuItem BaseItem;             // 0x1C4
    cFloatMenuItem BumpItem;             // 0x1F8
    cFloatMenuItem NoiseItem;            // 0x22C
    cFloatMenuItem MinColourScaleItem;   // 0x260
    cFloatMenuItem MaxColourScaleItem;   // 0x294

    cSnowSurfaceMenu();
    // The cMenu virtuals it overrides (cSnowSurfaceMenu_vtbl slots 6 and 7).
    virtual void onGainFocus(cMenuSys* menuSys) { cMenu::onGainFocus(menuSys); }
    virtual void onLoseFocus() { cMenu::onLoseFocus(); }
};

CHECK_OFFSET(cSnowSurfaceMenu, TitleItem, 0x130);
CHECK_OFFSET(cSnowSurfaceMenu, SpaceItem, 0x14C);
CHECK_OFFSET(cSnowSurfaceMenu, EnableItem, 0x164);
CHECK_OFFSET(cSnowSurfaceMenu, EnablePatchReflectItem, 0x194);
CHECK_OFFSET(cSnowSurfaceMenu, BaseItem, 0x1C4);
CHECK_OFFSET(cSnowSurfaceMenu, BumpItem, 0x1F8);
CHECK_OFFSET(cSnowSurfaceMenu, NoiseItem, 0x22C);
CHECK_OFFSET(cSnowSurfaceMenu, MinColourScaleItem, 0x260);
CHECK_OFFSET(cSnowSurfaceMenu, MaxColourScaleItem, 0x294);
CHECK_SIZE(cSnowSurfaceMenu, 0x2C8);
RETAIL_VTABLE_ALIAS("_vt$16cSnowSurfaceMenu", "cSnowSurfaceMenu_vtbl")

struct cBoardTrailMenu : cMenu {
    cNullMenuItem TitleItem;                 // 0x130
    cSpaceMenuItem SpaceItem;                // 0x14C
    cIntMenuItem EnableItem;                 // 0x164
    cFloatMenuItem InnerWidthScaleItem;      // 0x194
    cFloatMenuItem OuterWidthScaleItem;      // 0x1C8
    cFloatMenuItem HeightScaleItem;          // 0x1FC
    cFloatMenuItem Depth2HeightScaleItem;    // 0x230
    cFloatMenuItem PackedDepthScaleItem;     // 0x264
    cFloatMenuItem LooseDepthScaleItem;      // 0x298
    cFloatMenuItem PowderDepthScaleItem;     // 0x2CC
    cFloatMenuItem DeepPowderDepthScaleItem; // 0x300
    cFloatMenuItem TopBiasFrontItem;         // 0x334
    cFloatMenuItem TopBiasBehindItem;        // 0x368
    cFloatMenuItem TopBiasClearItem;         // 0x39C
    cFloatMenuItem InnerPositionJitterItem;  // 0x3D0
    cFloatMenuItem BaseUItem;                // 0x404
    cFloatMenuItem InnerUItem;               // 0x438
    cFloatMenuItem OuterUItem;               // 0x46C
    cFloatMenuItem OuterNormalOffsetItem;    // 0x4A0
    cFloatMenuItem InnerNormalOffsetItem;    // 0x4D4
    cFloatMenuItem BaseNormalOffsetItem;     // 0x508
    cIntMenuItem NumFadeSegmentsItem;        // 0x53C
    cIntMenuItem DrawFixupLayerItem;         // 0x56C
    cIntMenuItem UseSliceCapsItem;           // 0x59C

    cBoardTrailMenu();
    // The cMenu virtuals it overrides (cBoardTrailMenu_vtbl slots 6 and 7).
    virtual void onGainFocus(cMenuSys* menuSys) { cMenu::onGainFocus(menuSys); }
    virtual void onLoseFocus() { cMenu::onLoseFocus(); }
};

CHECK_OFFSET(cBoardTrailMenu, TitleItem, 0x130);
CHECK_OFFSET(cBoardTrailMenu, SpaceItem, 0x14C);
CHECK_OFFSET(cBoardTrailMenu, EnableItem, 0x164);
CHECK_OFFSET(cBoardTrailMenu, InnerWidthScaleItem, 0x194);
CHECK_OFFSET(cBoardTrailMenu, OuterWidthScaleItem, 0x1C8);
CHECK_OFFSET(cBoardTrailMenu, HeightScaleItem, 0x1FC);
CHECK_OFFSET(cBoardTrailMenu, Depth2HeightScaleItem, 0x230);
CHECK_OFFSET(cBoardTrailMenu, PackedDepthScaleItem, 0x264);
CHECK_OFFSET(cBoardTrailMenu, LooseDepthScaleItem, 0x298);
CHECK_OFFSET(cBoardTrailMenu, PowderDepthScaleItem, 0x2CC);
CHECK_OFFSET(cBoardTrailMenu, DeepPowderDepthScaleItem, 0x300);
CHECK_OFFSET(cBoardTrailMenu, TopBiasFrontItem, 0x334);
CHECK_OFFSET(cBoardTrailMenu, TopBiasBehindItem, 0x368);
CHECK_OFFSET(cBoardTrailMenu, TopBiasClearItem, 0x39C);
CHECK_OFFSET(cBoardTrailMenu, InnerPositionJitterItem, 0x3D0);
CHECK_OFFSET(cBoardTrailMenu, BaseUItem, 0x404);
CHECK_OFFSET(cBoardTrailMenu, InnerUItem, 0x438);
CHECK_OFFSET(cBoardTrailMenu, OuterUItem, 0x46C);
CHECK_OFFSET(cBoardTrailMenu, OuterNormalOffsetItem, 0x4A0);
CHECK_OFFSET(cBoardTrailMenu, InnerNormalOffsetItem, 0x4D4);
CHECK_OFFSET(cBoardTrailMenu, BaseNormalOffsetItem, 0x508);
CHECK_OFFSET(cBoardTrailMenu, NumFadeSegmentsItem, 0x53C);
CHECK_OFFSET(cBoardTrailMenu, DrawFixupLayerItem, 0x56C);
CHECK_OFFSET(cBoardTrailMenu, UseSliceCapsItem, 0x59C);
CHECK_SIZE(cBoardTrailMenu, 0x5CC);
RETAIL_VTABLE_ALIAS("_vt$15cBoardTrailMenu", "cBoardTrailMenu_vtbl")

struct cFlagsMenu : cMenu {
    cNullMenuItem TitleItem;         // 0x130
    cSpaceMenuItem SpaceItem;        // 0x14C
    cIntMenuItem EnableUpdateItem;   // 0x164
    cIntMenuItem EnableRenderItem;   // 0x194

    cFlagsMenu();
    // The cMenu virtuals it overrides (cFlagsMenu_vtbl slots 6 and 7).
    virtual void onGainFocus(cMenuSys* menuSys) { cMenu::onGainFocus(menuSys); }
    virtual void onLoseFocus() { cMenu::onLoseFocus(); }
};

CHECK_OFFSET(cFlagsMenu, TitleItem, 0x130);
CHECK_OFFSET(cFlagsMenu, SpaceItem, 0x14C);
CHECK_OFFSET(cFlagsMenu, EnableUpdateItem, 0x164);
CHECK_OFFSET(cFlagsMenu, EnableRenderItem, 0x194);
CHECK_SIZE(cFlagsMenu, 0x1C4);
RETAIL_VTABLE_ALIAS("_vt$10cFlagsMenu", "cFlagsMenu_vtbl")

struct cPowerUpFXTogglesMenu : cMenu {
    cNullMenuItem TitleItem;                             // 0x130
    cSpaceMenuItem SpaceItem;                            // 0x14C
    cIntMenuItem EnableSpeedBoostStreamersItem;          // 0x164
    cIntMenuItem EnableSpeedBoostScreenBlurItem;         // 0x194
    cFloatMenuItem SpeedBoostScreenBlurMaxPercentItem;   // 0x1C4
    cFloatMenuItem SpeedBoostScreenBlurIncreaseRateItem; // 0x1F8
    cFloatMenuItem SpeedBoostScreenBlurDecreaseRateItem; // 0x22C
    cFloatMenuItem SpeedBoostMinSpeedItem;               // 0x260
    cFloatMenuItem SpeedBoostMaxSpeedItem;               // 0x294
    cIntMenuItem MinSpeedBoostTimeBeforeBlurItem;        // 0x2C8
    cIntMenuItem TestTrickBoostItem;                     // 0x2F8
    cIntMenuItem EnableSpeedBoostFXItem;                 // 0x328
    cIntMenuItem UberStateTestItem;                      // 0x358
    cIntMenuItem SuperUberStateTestItem;                 // 0x388
    cIntMenuItem TestSpeedBoostRibbonItem;               // 0x3B8
    cIntMenuItem TestRedRibbonItem;                      // 0x3E8
    cIntMenuItem TestOrangeRibbonItem;                   // 0x418

    cPowerUpFXTogglesMenu();
    // The cMenu virtuals it overrides (cPowerUpFXTogglesMenu_vtbl slots 6 and 7).
    virtual void onGainFocus(cMenuSys* menuSys) { cMenu::onGainFocus(menuSys); }
    virtual void onLoseFocus() { cMenu::onLoseFocus(); }
};

CHECK_OFFSET(cPowerUpFXTogglesMenu, TitleItem, 0x130);
CHECK_OFFSET(cPowerUpFXTogglesMenu, SpaceItem, 0x14C);
CHECK_OFFSET(cPowerUpFXTogglesMenu, EnableSpeedBoostStreamersItem, 0x164);
CHECK_OFFSET(cPowerUpFXTogglesMenu, EnableSpeedBoostScreenBlurItem, 0x194);
CHECK_OFFSET(cPowerUpFXTogglesMenu, SpeedBoostScreenBlurMaxPercentItem, 0x1C4);
CHECK_OFFSET(cPowerUpFXTogglesMenu, SpeedBoostScreenBlurIncreaseRateItem, 0x1F8);
CHECK_OFFSET(cPowerUpFXTogglesMenu, SpeedBoostScreenBlurDecreaseRateItem, 0x22C);
CHECK_OFFSET(cPowerUpFXTogglesMenu, SpeedBoostMinSpeedItem, 0x260);
CHECK_OFFSET(cPowerUpFXTogglesMenu, SpeedBoostMaxSpeedItem, 0x294);
CHECK_OFFSET(cPowerUpFXTogglesMenu, MinSpeedBoostTimeBeforeBlurItem, 0x2C8);
CHECK_OFFSET(cPowerUpFXTogglesMenu, TestTrickBoostItem, 0x2F8);
CHECK_OFFSET(cPowerUpFXTogglesMenu, EnableSpeedBoostFXItem, 0x328);
CHECK_OFFSET(cPowerUpFXTogglesMenu, UberStateTestItem, 0x358);
CHECK_OFFSET(cPowerUpFXTogglesMenu, SuperUberStateTestItem, 0x388);
CHECK_OFFSET(cPowerUpFXTogglesMenu, TestSpeedBoostRibbonItem, 0x3B8);
CHECK_OFFSET(cPowerUpFXTogglesMenu, TestRedRibbonItem, 0x3E8);
CHECK_OFFSET(cPowerUpFXTogglesMenu, TestOrangeRibbonItem, 0x418);
CHECK_SIZE(cPowerUpFXTogglesMenu, 0x448);
RETAIL_VTABLE_ALIAS("_vt$21cPowerUpFXTogglesMenu", "cPowerUpFXTogglesMenu_vtbl")

struct cSnowfallTogglesMenu : cMenu {
    cNullMenuItem TitleItem;                   // 0x130
    cSpaceMenuItem SpaceItem;                  // 0x14C
    cIntMenuItem EnableTestItem;               // 0x164
    cFloatMenuItem TestSnowIntensityItem;      // 0x194
    cFloatMenuItem TestWindIntensityItem;      // 0x1C8
    cFloatMenuItem TestFlakeSizeItem;          // 0x1FC
    cFloatMenuItem TestWindRotationItem;       // 0x230
    cFloatMenuItem TestSnowFlurriesItem;       // 0x264
    cFloatMenuItem SnowGravityMultiplierItem;  // 0x298
    cFloatMenuItem SnowFluffItensityItem;      // 0x2CC
    cFloatMenuItem SnowFluffWindIntensityItem; // 0x300
    cARGBMenuItem SnowFlakeColourItem;         // 0x334
    cARGBMenuItem SnowFluffColourItem;         // 0x990
    cIntMenuItem TestAdditiveItem;             // 0xFEC

    cSnowfallTogglesMenu();
    // The cMenu virtuals it overrides (cSnowfallTogglesMenu_vtbl slots 6 and 7).
    virtual void onGainFocus(cMenuSys* menuSys) { cMenu::onGainFocus(menuSys); }
    virtual void onLoseFocus() { cMenu::onLoseFocus(); }
};

CHECK_OFFSET(cSnowfallTogglesMenu, TitleItem, 0x130);
CHECK_OFFSET(cSnowfallTogglesMenu, SpaceItem, 0x14C);
CHECK_OFFSET(cSnowfallTogglesMenu, EnableTestItem, 0x164);
CHECK_OFFSET(cSnowfallTogglesMenu, TestSnowIntensityItem, 0x194);
CHECK_OFFSET(cSnowfallTogglesMenu, TestWindIntensityItem, 0x1C8);
CHECK_OFFSET(cSnowfallTogglesMenu, TestFlakeSizeItem, 0x1FC);
CHECK_OFFSET(cSnowfallTogglesMenu, TestWindRotationItem, 0x230);
CHECK_OFFSET(cSnowfallTogglesMenu, TestSnowFlurriesItem, 0x264);
CHECK_OFFSET(cSnowfallTogglesMenu, SnowGravityMultiplierItem, 0x298);
CHECK_OFFSET(cSnowfallTogglesMenu, SnowFluffItensityItem, 0x2CC);
CHECK_OFFSET(cSnowfallTogglesMenu, SnowFluffWindIntensityItem, 0x300);
CHECK_OFFSET(cSnowfallTogglesMenu, SnowFlakeColourItem, 0x334);
CHECK_OFFSET(cSnowfallTogglesMenu, SnowFluffColourItem, 0x990);
CHECK_OFFSET(cSnowfallTogglesMenu, TestAdditiveItem, 0xFEC);
CHECK_SIZE(cSnowfallTogglesMenu, 0x101C);
RETAIL_VTABLE_ALIAS("_vt$20cSnowfallTogglesMenu", "cSnowfallTogglesMenu_vtbl")

struct cSplashTogglesMenu : cMenu {
    cNullMenuItem TitleItem;                            // 0x130
    cSpaceMenuItem SpaceItem;                           // 0x14C
    cIntMenuItem EnableItem;                            // 0x164
    cIntMenuItem RenderItem;                            // 0x194
    cIntMenuItem NumDropsItem;                          // 0x1C4
    cIntMenuItem NumIceCrystalsItem;                    // 0x1F4
    cFloatMenuItem PercentageIceCrystalItem;            // 0x224
    cFloatMenuItem PercentageIceCrystalSpawnChanceItem; // 0x258
    cIntMenuItem IceCrystalMinGroupingItem;             // 0x28C
    cIntMenuItem IceCrystalMaxGroupingItem;             // 0x2BC
    cIntMenuItem MaxSpawnPerCrystalItem;                // 0x2EC
    cFloatMenuItem FarthestImpactDistanceItem;          // 0x31C
    cFloatMenuItem LowestImpactItensityItem;            // 0x350
    cFloatMenuItem MinimumSnowfallForImpactsItem;       // 0x384
    cFloatMenuItem ImpactMultiplierItem;                // 0x3B8
    cFloatMenuItem LowestSnowfallAmountItem;            // 0x3EC
    cFloatMenuItem SnowfallMultiplierItem;              // 0x420
    cFloatMenuItem MinVelocityForPushoffItem;           // 0x454
    cFloatMenuItem DropMinLifeSpanItem;                 // 0x488
    cFloatMenuItem DropMaxLifeSpanItem;                 // 0x4BC
    cFloatMenuItem DropMinSizeItem;                     // 0x4F0
    cFloatMenuItem DropMaxSizeItem;                     // 0x524
    cFloatMenuItem DropMaxWidthHeightDifferenceItem;    // 0x558
    cFloatMenuItem DropMinVelocityJiggleXItem;          // 0x58C
    cFloatMenuItem DropMaxVelocityJiggleXItem;          // 0x5C0
    cFloatMenuItem DropMinVelocityJiggleYItem;          // 0x5F4
    cFloatMenuItem DropMaxVelocityJiggleYItem;          // 0x628
    cFloatMenuItem DropMinSizeGrowthItem;               // 0x65C
    cFloatMenuItem DropMaxSizeGrowthItem;               // 0x690
    cFloatMenuItem DropMinPushOffSpeedItem;             // 0x6C4
    cFloatMenuItem DropMaxPushOffSpeedItem;             // 0x6F8
    cFloatMenuItem DropMaxVelocityItem;                 // 0x72C
    cFloatMenuItem DropMinVelocityUsageItem;            // 0x760
    cFloatMenuItem DropMaxVelocityUsageItem;            // 0x794
    cFloatMenuItem DropMaxRotationChangeItem;           // 0x7C8
    cARGBMenuItem DropTintMinItem;                      // 0x7FC
    cARGBMenuItem DropTintMaxItem;                      // 0xE58
    cFloatMenuItem CrystalGroupSpacingXItem;            // 0x14B4
    cFloatMenuItem CrystalGroupSpacingYItem;            // 0x14E8
    cFloatMenuItem CrystalMinLifeSpanItem;              // 0x151C
    cFloatMenuItem CrystalMaxLifeSpanItem;              // 0x1550
    cFloatMenuItem CrystalMinSizeItem;                  // 0x1584
    cFloatMenuItem CrystalMaxSizeItem;                  // 0x15B8
    cFloatMenuItem CrystalMaxWidthHeightDifferenceItem; // 0x15EC
    cFloatMenuItem CrystalMinVelocityJiggleXItem;       // 0x1620
    cFloatMenuItem CrystalMaxVelocityJiggleXItem;       // 0x1654
    cFloatMenuItem CrystalMinVelocityJiggleYItem;       // 0x1688
    cFloatMenuItem CrystalMaxVelocityJiggleYItem;       // 0x16BC
    cFloatMenuItem CrystalMinJiggleTimeItem;            // 0x16F0
    cFloatMenuItem CrystalMaxJiggleTimeItem;            // 0x1724
    cFloatMenuItem CrystalMinSizeGrowthItem;            // 0x1758
    cFloatMenuItem CrystalMaxSizeGrowthItem;            // 0x178C
    cFloatMenuItem CrystalMinPushOffSpeedItem;          // 0x17C0
    cFloatMenuItem CrystalMaxPushOffSpeedItem;          // 0x17F4
    cFloatMenuItem CrystalMaxVelocityItem;              // 0x1828
    cFloatMenuItem CrystalMaxRotationChangeItem;        // 0x185C
    cARGBMenuItem CrystalTintMinItem;                   // 0x1890
    cARGBMenuItem CrystalTintMaxItem;                   // 0x1EEC

    cSplashTogglesMenu();
    // The cMenu virtuals it overrides (cSplashTogglesMenu_vtbl slots 6 and 7).
    virtual void onGainFocus(cMenuSys* menuSys) { cMenu::onGainFocus(menuSys); }
    virtual void onLoseFocus() { cMenu::onLoseFocus(); }
};

CHECK_OFFSET(cSplashTogglesMenu, TitleItem, 0x130);
CHECK_OFFSET(cSplashTogglesMenu, SpaceItem, 0x14C);
CHECK_OFFSET(cSplashTogglesMenu, EnableItem, 0x164);
CHECK_OFFSET(cSplashTogglesMenu, RenderItem, 0x194);
CHECK_OFFSET(cSplashTogglesMenu, NumDropsItem, 0x1C4);
CHECK_OFFSET(cSplashTogglesMenu, NumIceCrystalsItem, 0x1F4);
CHECK_OFFSET(cSplashTogglesMenu, PercentageIceCrystalItem, 0x224);
CHECK_OFFSET(cSplashTogglesMenu, PercentageIceCrystalSpawnChanceItem, 0x258);
CHECK_OFFSET(cSplashTogglesMenu, IceCrystalMinGroupingItem, 0x28C);
CHECK_OFFSET(cSplashTogglesMenu, IceCrystalMaxGroupingItem, 0x2BC);
CHECK_OFFSET(cSplashTogglesMenu, MaxSpawnPerCrystalItem, 0x2EC);
CHECK_OFFSET(cSplashTogglesMenu, FarthestImpactDistanceItem, 0x31C);
CHECK_OFFSET(cSplashTogglesMenu, LowestImpactItensityItem, 0x350);
CHECK_OFFSET(cSplashTogglesMenu, MinimumSnowfallForImpactsItem, 0x384);
CHECK_OFFSET(cSplashTogglesMenu, ImpactMultiplierItem, 0x3B8);
CHECK_OFFSET(cSplashTogglesMenu, LowestSnowfallAmountItem, 0x3EC);
CHECK_OFFSET(cSplashTogglesMenu, SnowfallMultiplierItem, 0x420);
CHECK_OFFSET(cSplashTogglesMenu, MinVelocityForPushoffItem, 0x454);
CHECK_OFFSET(cSplashTogglesMenu, DropMinLifeSpanItem, 0x488);
CHECK_OFFSET(cSplashTogglesMenu, DropMaxLifeSpanItem, 0x4BC);
CHECK_OFFSET(cSplashTogglesMenu, DropMinSizeItem, 0x4F0);
CHECK_OFFSET(cSplashTogglesMenu, DropMaxSizeItem, 0x524);
CHECK_OFFSET(cSplashTogglesMenu, DropMaxWidthHeightDifferenceItem, 0x558);
CHECK_OFFSET(cSplashTogglesMenu, DropMinVelocityJiggleXItem, 0x58C);
CHECK_OFFSET(cSplashTogglesMenu, DropMaxVelocityJiggleXItem, 0x5C0);
CHECK_OFFSET(cSplashTogglesMenu, DropMinVelocityJiggleYItem, 0x5F4);
CHECK_OFFSET(cSplashTogglesMenu, DropMaxVelocityJiggleYItem, 0x628);
CHECK_OFFSET(cSplashTogglesMenu, DropMinSizeGrowthItem, 0x65C);
CHECK_OFFSET(cSplashTogglesMenu, DropMaxSizeGrowthItem, 0x690);
CHECK_OFFSET(cSplashTogglesMenu, DropMinPushOffSpeedItem, 0x6C4);
CHECK_OFFSET(cSplashTogglesMenu, DropMaxPushOffSpeedItem, 0x6F8);
CHECK_OFFSET(cSplashTogglesMenu, DropMaxVelocityItem, 0x72C);
CHECK_OFFSET(cSplashTogglesMenu, DropMinVelocityUsageItem, 0x760);
CHECK_OFFSET(cSplashTogglesMenu, DropMaxVelocityUsageItem, 0x794);
CHECK_OFFSET(cSplashTogglesMenu, DropMaxRotationChangeItem, 0x7C8);
CHECK_OFFSET(cSplashTogglesMenu, DropTintMinItem, 0x7FC);
CHECK_OFFSET(cSplashTogglesMenu, DropTintMaxItem, 0xE58);
CHECK_OFFSET(cSplashTogglesMenu, CrystalGroupSpacingXItem, 0x14B4);
CHECK_OFFSET(cSplashTogglesMenu, CrystalGroupSpacingYItem, 0x14E8);
CHECK_OFFSET(cSplashTogglesMenu, CrystalMinLifeSpanItem, 0x151C);
CHECK_OFFSET(cSplashTogglesMenu, CrystalMaxLifeSpanItem, 0x1550);
CHECK_OFFSET(cSplashTogglesMenu, CrystalMinSizeItem, 0x1584);
CHECK_OFFSET(cSplashTogglesMenu, CrystalMaxSizeItem, 0x15B8);
CHECK_OFFSET(cSplashTogglesMenu, CrystalMaxWidthHeightDifferenceItem, 0x15EC);
CHECK_OFFSET(cSplashTogglesMenu, CrystalMinVelocityJiggleXItem, 0x1620);
CHECK_OFFSET(cSplashTogglesMenu, CrystalMaxVelocityJiggleXItem, 0x1654);
CHECK_OFFSET(cSplashTogglesMenu, CrystalMinVelocityJiggleYItem, 0x1688);
CHECK_OFFSET(cSplashTogglesMenu, CrystalMaxVelocityJiggleYItem, 0x16BC);
CHECK_OFFSET(cSplashTogglesMenu, CrystalMinJiggleTimeItem, 0x16F0);
CHECK_OFFSET(cSplashTogglesMenu, CrystalMaxJiggleTimeItem, 0x1724);
CHECK_OFFSET(cSplashTogglesMenu, CrystalMinSizeGrowthItem, 0x1758);
CHECK_OFFSET(cSplashTogglesMenu, CrystalMaxSizeGrowthItem, 0x178C);
CHECK_OFFSET(cSplashTogglesMenu, CrystalMinPushOffSpeedItem, 0x17C0);
CHECK_OFFSET(cSplashTogglesMenu, CrystalMaxPushOffSpeedItem, 0x17F4);
CHECK_OFFSET(cSplashTogglesMenu, CrystalMaxVelocityItem, 0x1828);
CHECK_OFFSET(cSplashTogglesMenu, CrystalMaxRotationChangeItem, 0x185C);
CHECK_OFFSET(cSplashTogglesMenu, CrystalTintMinItem, 0x1890);
CHECK_OFFSET(cSplashTogglesMenu, CrystalTintMaxItem, 0x1EEC);
CHECK_SIZE(cSplashTogglesMenu, 0x2548);
RETAIL_VTABLE_ALIAS("_vt$18cSplashTogglesMenu", "cSplashTogglesMenu_vtbl")

struct cTubeMenu : cMenu {
    cNullMenuItem TitleItem;         // 0x130
    cSpaceMenuItem SpaceItem;        // 0x14C
    cIntMenuItem EnableItem;         // 0x164
    cFloatMenuItem ScaleWidthItem;   // 0x194
    cFloatMenuItem ScaleHeightItem;  // 0x1C8
    cIntMenuItem RItem;              // 0x1FC
    cIntMenuItem GItem;              // 0x22C
    cIntMenuItem BItem;              // 0x25C

    cTubeMenu();
    // The cMenu virtuals it overrides (cTubeMenu_vtbl slots 6 and 7).
    virtual void onGainFocus(cMenuSys* menuSys) { cMenu::onGainFocus(menuSys); }
    virtual void onLoseFocus() { cMenu::onLoseFocus(); }
};

CHECK_OFFSET(cTubeMenu, TitleItem, 0x130);
CHECK_OFFSET(cTubeMenu, SpaceItem, 0x14C);
CHECK_OFFSET(cTubeMenu, EnableItem, 0x164);
CHECK_OFFSET(cTubeMenu, ScaleWidthItem, 0x194);
CHECK_OFFSET(cTubeMenu, ScaleHeightItem, 0x1C8);
CHECK_OFFSET(cTubeMenu, RItem, 0x1FC);
CHECK_OFFSET(cTubeMenu, GItem, 0x22C);
CHECK_OFFSET(cTubeMenu, BItem, 0x25C);
CHECK_SIZE(cTubeMenu, 0x28C);
RETAIL_VTABLE_ALIAS("_vt$9cTubeMenu", "cTubeMenu_vtbl")

struct cPathArrowMenu : cMenu {
    cNullMenuItem TitleItem;              // 0x130
    cSpaceMenuItem SpaceItem;             // 0x14C
    cIntMenuItem EnableItem;              // 0x164
    cFloatMenuItem ScaleForwardWidthItem; // 0x194
    cFloatMenuItem ScaleMiddleWidthItem;  // 0x1C8
    cFloatMenuItem ScaleRearWidthItem;    // 0x1FC
    cFloatMenuItem ScaleFowardLengthItem; // 0x230
    cFloatMenuItem ScaleRearLengthItem;   // 0x264
    cFloatMenuItem ScaleHeightItem;       // 0x298
    cIntMenuItem RItem;                   // 0x2CC
    cIntMenuItem GItem;                   // 0x2FC
    cIntMenuItem BItem;                   // 0x32C
    cIntMenuItem AItem;                   // 0x35C
    cFloatMenuItem MoveSpeedItem;         // 0x38C
    cFloatMenuItem DrawSpeedItem;         // 0x3C0
    cFloatMenuItem DistanceItem;          // 0x3F4
    cIntMenuItem PathIdItem;              // 0x428
    cIntMenuItem MaxTickItem;             // 0x458

    cPathArrowMenu();
    // The cMenu virtuals it overrides (cPathArrowMenu_vtbl slots 6 and 7).
    virtual void onGainFocus(cMenuSys* menuSys) { cMenu::onGainFocus(menuSys); }
    virtual void onLoseFocus() { cMenu::onLoseFocus(); }
};

CHECK_OFFSET(cPathArrowMenu, TitleItem, 0x130);
CHECK_OFFSET(cPathArrowMenu, SpaceItem, 0x14C);
CHECK_OFFSET(cPathArrowMenu, EnableItem, 0x164);
CHECK_OFFSET(cPathArrowMenu, ScaleForwardWidthItem, 0x194);
CHECK_OFFSET(cPathArrowMenu, ScaleMiddleWidthItem, 0x1C8);
CHECK_OFFSET(cPathArrowMenu, ScaleRearWidthItem, 0x1FC);
CHECK_OFFSET(cPathArrowMenu, ScaleFowardLengthItem, 0x230);
CHECK_OFFSET(cPathArrowMenu, ScaleRearLengthItem, 0x264);
CHECK_OFFSET(cPathArrowMenu, ScaleHeightItem, 0x298);
CHECK_OFFSET(cPathArrowMenu, RItem, 0x2CC);
CHECK_OFFSET(cPathArrowMenu, GItem, 0x2FC);
CHECK_OFFSET(cPathArrowMenu, BItem, 0x32C);
CHECK_OFFSET(cPathArrowMenu, AItem, 0x35C);
CHECK_OFFSET(cPathArrowMenu, MoveSpeedItem, 0x38C);
CHECK_OFFSET(cPathArrowMenu, DrawSpeedItem, 0x3C0);
CHECK_OFFSET(cPathArrowMenu, DistanceItem, 0x3F4);
CHECK_OFFSET(cPathArrowMenu, PathIdItem, 0x428);
CHECK_OFFSET(cPathArrowMenu, MaxTickItem, 0x458);
CHECK_SIZE(cPathArrowMenu, 0x488);
RETAIL_VTABLE_ALIAS("_vt$14cPathArrowMenu", "cPathArrowMenu_vtbl")

// The menu of the menus above (0x340).
struct cVisualEffectsMainMenu : cMenu {
    cNullMenuItem TitleItem;            // 0x130
    cSpaceMenuItem SpaceItem;           // 0x14C
    cSubMenuItem RenderTogglesItem;     // 0x164
    cSubMenuItem VisualEffectsTestItem; // 0x180
    cSubMenuItem LightGlowItem;         // 0x19C
    cSubMenuItem PlantsItem;            // 0x1B8
    cSubMenuItem DepthFogItem;          // 0x1D4
    cSubMenuItem HeightFogItem;         // 0x1F0
    cSubMenuItem DetailSystemItem;      // 0x20C
    cSubMenuItem ScreenTintItem;        // 0x228
    cSubMenuItem ShadowItem;            // 0x244
    cSubMenuItem SnowSurfaceItem;       // 0x260
    cSubMenuItem BoardTrailItem;        // 0x27C
    cSubMenuItem FlagsItem;             // 0x298
    cSubMenuItem PowerUpFXTogglesItem;  // 0x2B4
    cSubMenuItem SnowfallTogglesItem;   // 0x2D0
    cSubMenuItem SplashTogglesItem;     // 0x2EC
    cSubMenuItem TubeItem;              // 0x308
    cSubMenuItem PathArrowItem;         // 0x324

    cVisualEffectsMainMenu();
    // The cMenu virtuals it overrides (cVisualEffectsMainMenu_vtbl slots 6 and 7).
    virtual void onGainFocus(cMenuSys* menuSys) { cMenu::onGainFocus(menuSys); }
    virtual void onLoseFocus() { cMenu::onLoseFocus(); }
};

CHECK_OFFSET(cVisualEffectsMainMenu, TitleItem, 0x130);
CHECK_OFFSET(cVisualEffectsMainMenu, SpaceItem, 0x14C);
CHECK_OFFSET(cVisualEffectsMainMenu, RenderTogglesItem, 0x164);
CHECK_OFFSET(cVisualEffectsMainMenu, VisualEffectsTestItem, 0x180);
CHECK_OFFSET(cVisualEffectsMainMenu, LightGlowItem, 0x19C);
CHECK_OFFSET(cVisualEffectsMainMenu, PlantsItem, 0x1B8);
CHECK_OFFSET(cVisualEffectsMainMenu, DepthFogItem, 0x1D4);
CHECK_OFFSET(cVisualEffectsMainMenu, HeightFogItem, 0x1F0);
CHECK_OFFSET(cVisualEffectsMainMenu, DetailSystemItem, 0x20C);
CHECK_OFFSET(cVisualEffectsMainMenu, ScreenTintItem, 0x228);
CHECK_OFFSET(cVisualEffectsMainMenu, ShadowItem, 0x244);
CHECK_OFFSET(cVisualEffectsMainMenu, SnowSurfaceItem, 0x260);
CHECK_OFFSET(cVisualEffectsMainMenu, BoardTrailItem, 0x27C);
CHECK_OFFSET(cVisualEffectsMainMenu, FlagsItem, 0x298);
CHECK_OFFSET(cVisualEffectsMainMenu, PowerUpFXTogglesItem, 0x2B4);
CHECK_OFFSET(cVisualEffectsMainMenu, SnowfallTogglesItem, 0x2D0);
CHECK_OFFSET(cVisualEffectsMainMenu, SplashTogglesItem, 0x2EC);
CHECK_OFFSET(cVisualEffectsMainMenu, TubeItem, 0x308);
CHECK_OFFSET(cVisualEffectsMainMenu, PathArrowItem, 0x324);
CHECK_SIZE(cVisualEffectsMainMenu, 0x340);
RETAIL_VTABLE_ALIAS("_vt$22cVisualEffectsMainMenu", "cVisualEffectsMainMenu_vtbl")

struct cAvalancheMenu : cMenu {
    cNullMenuItem TitleItem;                        // 0x130
    cSpaceMenuItem SpaceItem;                       // 0x14C
    cIntMenuItem EnableItem;                        // 0x164
    cIntMenuItem RecalcItem;                        // 0x194
    cFloatMenuItem BrightnessItem;                  // 0x1C4
    cIntMenuItem UseLightMapColourItem;             // 0x1F8
    cIntMenuItem UseEndColourItem;                  // 0x228
    cIntMenuItem SquareLerpItem;                    // 0x258
    cIntMenuItem SaveItem;                          // 0x288
    cIntMenuItem LoadItem;                          // 0x2B8
    cFloatMenuItem MinImpactVelocityItem;           // 0x2E8
    cIntMenuItem RenderEmittersItem;                // 0x31C
    cIntMenuItem RenderLinesItem;                   // 0x34C
    cIntMenuItem TriggerItem;                       // 0x37C
    cIntMenuItem UpdateItem;                        // 0x3AC
    cFloatMenuItem UpdateTimeStepItem;              // 0x3DC
    cFloatMenuItem RotationalVelocityScaleItem;     // 0x410
    cFloatMenuItem RandomBounceChanceItem;          // 0x444
    cFloatMenuItem RandomBounceVelocityScaleXYItem; // 0x478
    cFloatMenuItem RandomBounceVelocityScaleZItem;  // 0x4AC
    cFloatMenuItem RandomBounceVelocityScaleItem;   // 0x4E0
    cIntMenuItem AvalancheIdItem;                   // 0x514
    cFloatMenuItem GravityItem;                     // 0x544
    cFloatMenuItem VelocityDampingItem;             // 0x578
    cFloatMenuItem NormalVelocityScaleItem;         // 0x5AC
    cFloatMenuItem ForwardVelocityScaleItem;        // 0x5E0
    cFloatMenuItem NormalToForwardScaleItem;        // 0x614
    cFloatMenuItem MaxVelocityItem;                 // 0x648
    cFloatMenuItem DampingItem;                     // 0x67C
    cIntMenuItem NumParticlesItem;                  // 0x6B0
    cFloatMenuItem DefaultSizeItem;                 // 0x6E0
    cFloatMenuItem PatchColourScaleItem;            // 0x714
    cFloatMenuItem PatchColourScale2Item;           // 0x748
    cFloatMenuItem SeedItem;                        // 0x77C

    cAvalancheMenu();
    // The cMenu virtuals it overrides (cAvalancheMenu_vtbl slots 6 and 7).
    virtual void onGainFocus(cMenuSys* menuSys) { cMenu::onGainFocus(menuSys); }
    virtual void onLoseFocus() { cMenu::onLoseFocus(); }
};

CHECK_OFFSET(cAvalancheMenu, TitleItem, 0x130);
CHECK_OFFSET(cAvalancheMenu, SpaceItem, 0x14C);
CHECK_OFFSET(cAvalancheMenu, EnableItem, 0x164);
CHECK_OFFSET(cAvalancheMenu, RecalcItem, 0x194);
CHECK_OFFSET(cAvalancheMenu, BrightnessItem, 0x1C4);
CHECK_OFFSET(cAvalancheMenu, UseLightMapColourItem, 0x1F8);
CHECK_OFFSET(cAvalancheMenu, UseEndColourItem, 0x228);
CHECK_OFFSET(cAvalancheMenu, SquareLerpItem, 0x258);
CHECK_OFFSET(cAvalancheMenu, SaveItem, 0x288);
CHECK_OFFSET(cAvalancheMenu, LoadItem, 0x2B8);
CHECK_OFFSET(cAvalancheMenu, MinImpactVelocityItem, 0x2E8);
CHECK_OFFSET(cAvalancheMenu, RenderEmittersItem, 0x31C);
CHECK_OFFSET(cAvalancheMenu, RenderLinesItem, 0x34C);
CHECK_OFFSET(cAvalancheMenu, TriggerItem, 0x37C);
CHECK_OFFSET(cAvalancheMenu, UpdateItem, 0x3AC);
CHECK_OFFSET(cAvalancheMenu, UpdateTimeStepItem, 0x3DC);
CHECK_OFFSET(cAvalancheMenu, RotationalVelocityScaleItem, 0x410);
CHECK_OFFSET(cAvalancheMenu, RandomBounceChanceItem, 0x444);
CHECK_OFFSET(cAvalancheMenu, RandomBounceVelocityScaleXYItem, 0x478);
CHECK_OFFSET(cAvalancheMenu, RandomBounceVelocityScaleZItem, 0x4AC);
CHECK_OFFSET(cAvalancheMenu, RandomBounceVelocityScaleItem, 0x4E0);
CHECK_OFFSET(cAvalancheMenu, AvalancheIdItem, 0x514);
CHECK_OFFSET(cAvalancheMenu, GravityItem, 0x544);
CHECK_OFFSET(cAvalancheMenu, VelocityDampingItem, 0x578);
CHECK_OFFSET(cAvalancheMenu, NormalVelocityScaleItem, 0x5AC);
CHECK_OFFSET(cAvalancheMenu, ForwardVelocityScaleItem, 0x5E0);
CHECK_OFFSET(cAvalancheMenu, NormalToForwardScaleItem, 0x614);
CHECK_OFFSET(cAvalancheMenu, MaxVelocityItem, 0x648);
CHECK_OFFSET(cAvalancheMenu, DampingItem, 0x67C);
CHECK_OFFSET(cAvalancheMenu, NumParticlesItem, 0x6B0);
CHECK_OFFSET(cAvalancheMenu, DefaultSizeItem, 0x6E0);
CHECK_OFFSET(cAvalancheMenu, PatchColourScaleItem, 0x714);
CHECK_OFFSET(cAvalancheMenu, PatchColourScale2Item, 0x748);
CHECK_OFFSET(cAvalancheMenu, SeedItem, 0x77C);
CHECK_SIZE(cAvalancheMenu, 0x7B0);
RETAIL_VTABLE_ALIAS("_vt$14cAvalancheMenu", "cAvalancheMenu_vtbl")

// The AI menus' own menu: the avalanche (0x180).
struct cAIVisualEffectsMainMenu : cMenu {
    cNullMenuItem TitleItem;         // 0x130
    cSpaceMenuItem SpaceItem;        // 0x14C
    cSubMenuItem AvalancheItem;      // 0x164

    cAIVisualEffectsMainMenu();
    // The cMenu virtuals it overrides (cAIVisualEffectsMainMenu_vtbl slots 6 and 7).
    virtual void onGainFocus(cMenuSys* menuSys) { cMenu::onGainFocus(menuSys); }
    virtual void onLoseFocus() { cMenu::onLoseFocus(); }
};

CHECK_OFFSET(cAIVisualEffectsMainMenu, TitleItem, 0x130);
CHECK_OFFSET(cAIVisualEffectsMainMenu, SpaceItem, 0x14C);
CHECK_OFFSET(cAIVisualEffectsMainMenu, AvalancheItem, 0x164);
CHECK_SIZE(cAIVisualEffectsMainMenu, 0x180);
RETAIL_VTABLE_ALIAS("_vt$24cAIVisualEffectsMainMenu", "cAIVisualEffectsMainMenu_vtbl")

extern cAvalancheMenu __AvalancheMenu;
extern cBoardTrailMenu __BoardTrailMenu;
extern cDepthFogMenu __DepthFogMenu;
extern cDetailSystemMenu __DetailSystemMenu;
extern cFlagsMenu __FlagsMenu;
extern cHeightFogMenu __HeightFogMenu;
extern cLightGlowMenu __LightGlowMenu;
extern cPathArrowMenu __PathArrowMenu;
extern cPlantsMenu __PlantsMenu;
extern cPowerUpFXTogglesMenu __PowerUpFXTogglesMenu;
extern cRenderTogglesMenu __RenderTogglesMenu;
extern cScreenTintMenu __ScreenTintMenu;
extern cShadowMenu __ShadowMenu;
extern cSnowfallTogglesMenu __SnowfallTogglesMenu;
extern cSnowSurfaceMenu __SnowSurfaceMenu;
extern cSplashTogglesMenu __SplashTogglesMenu;
extern cTubeMenu __TubeMenu;
extern cVisualEffectsTestMenu __VisualEffectsTestMenu;
extern float shellRenderer_depthBrightness;
extern float shellRenderer_depthScale;
extern int kNullNameField_aivisualeffectsmenu;
extern int kNullNameField_aivisualeffectsmenu_word1;
extern int kNullNameField_visualeffectsmenu;
extern int kNullNameField_visualeffectsmenu_word1;
extern int shellRenderer_distScale;
extern int shellRenderer_enableFlag;
extern int shellRenderer_farPlane;
extern int shellRenderer_maxShells;
extern int shellRenderer_modelTextureId;
extern int shellRenderer_nearPlane;
extern int shellRenderer_shellTextureId;

#endif /* MAIN_DEBUGMENU_H */
