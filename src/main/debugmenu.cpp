#include "common.h"
#include "main/debugmenu.h"
#include "placementnew.h"
#include "util/cfm_sav.h"
#include "worldpainter/regiontypes.h"
#include "visualfx/avalanche.h"
#include "visualfx/visualeffectsman.h"

//100%
INCLUDE_ASM("main/debugmenu", cRenderTogglesMenu_cRenderTogglesMenu);
#ifdef SKIP_ASM
extern char str_Render_Toggles_Menu[];
extern char str_AI_Frames_per_Render_Frame[];
extern char str_Display_Render_Stats[];
extern char str_Reset_Stats[];
extern char str_Use_Small_Texture_0[];
extern char str_Use_Small_Texture_1[];
extern char str_Disable_Patches[];
extern char str_Disable_Patch_Reflection[];
extern char str_Disable_Patch_Shadows[];
extern char str_Disable_Sparkles[];
extern char str_Disable_Line_Strips[];
extern char str_Disable_Tri_Strips[];
extern char str_Disable_Transform_Strips[];
extern char str_Disable_Meshes[];
extern char str_Disable_Mesh_Reflection[];
extern char str_Disable_Static_Emitters[];
extern char str_Disable_Dynamic_Emitters[];
extern char str_Disable_Dynamic_Colour_Emitters[];
extern char str_Disable_Sprites[];
extern char str_Disable_3D_Sprites[];
extern char str_Disable_Texture_Rects[];
extern char str_Disable_Player_Strips[];
extern char str_Disable_Shadows[];
extern char str_Disable_Board_Trail[];
extern char str_Disable_AI_Board_Trail[];
extern char str_Disable_Visibility_Rects[];
extern char str_Disable_Snowfall[];
extern char str_Disable_Board_Wake[];
extern char str_Disable_Sky_Box[];
extern char str_Disable_Character_Specular[];
extern char str_Disable_AI_Visual_FX[];
extern char str_Disable_Bounding_Boxes[];
extern char str_Use_Reflection_Vector_for_Sphere_Map[];
extern char str_Disable_HUD_elements[];
extern char str_Test_Tunnel[];
extern char str_Particle_Size_Scale[];
extern char str_Test_Surface_Types[];
extern char str_Software_Based_Dynamic_Systems[];
extern char str_Temp_Int[];
extern char str_Enable_Build_Info[];
extern char str_Enable_NIS_Mem_Usage_Info[];
extern char str_Enable_Gameflow_Info[];
extern char str_Profile_Individual_Effects[];
extern char str_Show_Surface_Types[];
extern char str_PROG2_x[];
extern char str_PROG2_y[];
extern char str_PROG2_z[];
extern char str_PROG2_w[];

/**
 * Builds the "Render Toggles Menu" debug menu: a title, a spacer and 47 int and float items bound to render
 * debug globals: AI frames per render frame, render stats, one "Disable ..." toggle per render pass, test
 * values and the build, NIS-memory and game-flow info overlays.
 */
cRenderTogglesMenu::cRenderTogglesMenu()
    : TitleItem(str_Render_Toggles_Menu), SpaceItem(40),
      AIUpdatesPerRenderItem(0, &cRenderToggles::m_AIUpdatesPerRender, 0, 0x3c, str_AI_Frames_per_Render_Frame),
      DisplayRenderStatsItem(1, &cRenderToggles::m_DisplayRenderStats, 0, 1, str_Display_Render_Stats),
      ResetStatsItem(2, &cRenderToggles::m_ResetStats, 0, 1, str_Reset_Stats),
      UseSmallTexture0Item(3, &cRenderToggles::m_UseSmallTexture0, 0, 1, str_Use_Small_Texture_0),
      UseSmallTexture1Item(4, &cRenderToggles::m_UseSmallTexture1, 0, 1, str_Use_Small_Texture_1),
      DisablePatchesItem(5, &cRenderToggles::m_DisablePatches, 0, 1, str_Disable_Patches),
      DisablePatchReflectionItem(6, &cRenderToggles::m_DisablePatchReflection, 0, 1, str_Disable_Patch_Reflection),
      DisablePatchShadowItem(7, &cRenderToggles::m_DisablePatchShadow, 0, 1, str_Disable_Patch_Shadows),
      DisableSparklesItem(8, &cRenderToggles::m_DisableSparkles, 0, 1, str_Disable_Sparkles),
      DisableLineStripsItem(9, &cRenderToggles::m_DisableLineStrips, 0, 1, str_Disable_Line_Strips),
      DisableTriStripsItem(10, &cRenderToggles::m_DisableTriStrips, 0, 3, str_Disable_Tri_Strips),
      DisableTransformStripsItem(11, &cRenderToggles::m_DisableTransformStrips, 0, 1, str_Disable_Transform_Strips),
      DisableMeshesItem(0xc, &cRenderToggles::m_DisableMeshes, 0, 1, str_Disable_Meshes),
      DisableMeshReflectionItem(13, &cRenderToggles::m_DisableMeshReflection, 0, 1, str_Disable_Mesh_Reflection),
      DisableStaticEmittersItem(0xe, &cRenderToggles::m_DisableStaticEmitters, 0, 1, str_Disable_Static_Emitters),
      DisableDynamicEmittersItem(0xf, &cRenderToggles::m_DisableDynamicEmitters, 0, 1, str_Disable_Dynamic_Emitters),
      DisableDynamicColourEmittersItem(0x10, &cRenderToggles::m_DisableDynamicColourEmitters, 0, 1,
          str_Disable_Dynamic_Colour_Emitters),
      DisableSpritesItem(17, &cRenderToggles::m_DisableSprites, 0, 1, str_Disable_Sprites),
      Disable3DSpritesItem(18, &cRenderToggles::m_Disable3DSprites, 0, 1, str_Disable_3D_Sprites),
      DisableTextureRectsItem(19, &cRenderToggles::m_DisableTextureRects, 0, 1, str_Disable_Texture_Rects),
      DisablePlayerStripsItem(20, &cRenderToggles::m_DisablePlayerStrips, 0, 1, str_Disable_Player_Strips),
      DisableShadowsItem(21, &cRenderToggles::m_DisableShadows, 0, 1, str_Disable_Shadows),
      DisableBoardTrailItem(22, &cRenderToggles::m_DisableBoardTrail, 0, 1, str_Disable_Board_Trail),
      DisableAIBoardTrailItem(23, &cRenderToggles::m_DisableAIBoardTrail, 0, 1, str_Disable_AI_Board_Trail),
      DisableVisibilityRectsItem(0x18, &cRenderToggles::m_DisableVisibilityRects, 0, 1, str_Disable_Visibility_Rects),
      DisableSnowFallItem(25, &cRenderToggles::m_DisableSnowFall, 0, 1, str_Disable_Snowfall),
      DisableBoardWakeItem(26, &cRenderToggles::m_DisableBoardWake, 0, 1, str_Disable_Board_Wake),
      DisableSkyBoxItem(27, &cRenderToggles::m_DisableSkyBox, 0, 1, str_Disable_Sky_Box),
      DisableCharacterSpecularItem(0x1c, &cRenderToggles::m_DisableCharacterSpecular, 0, 1,
          str_Disable_Character_Specular),
      DisableAIVisualFXItem(29, &cRenderToggles::m_DisableAIVisualFX, 0, 1, str_Disable_AI_Visual_FX),
      DisableBoundingBoxesItem(0x1e, &cRenderToggles::m_DisableBoundingBoxes, 0, 1, str_Disable_Bounding_Boxes),
      UseReflectionVectorItem(0x1f, &cRenderToggles::m_UseReflectionVector, 0, 1,
          str_Use_Reflection_Vector_for_Sphere_Map),
      DisableHUDItem(0x20, &cRenderToggles::m_DisableHUD, 0, 1, str_Disable_HUD_elements),
      TestTunnelItem(33, &cRenderToggles::m_TestTunnel, 0, 1, str_Test_Tunnel),
      ParticleSizeScaleItem(34, &cRenderToggles::m_ParticleSizeScale, 1.0f, 2000.0f, str_Particle_Size_Scale),
      TestSurfaceTypesItem(35, &cRenderToggles::m_TestSurfaceTypes, 0, 1, str_Test_Surface_Types),
      SoftwareDynamicParticleSystemsItem(36, &cRenderToggles::m_SoftwareDynamicParticleSystems, 0, 1,
          str_Software_Based_Dynamic_Systems),
      TempIntItem(37, &cRenderToggles::m_TempInt, 0, 20, str_Temp_Int),
      Prog2xItem(38, &cRenderToggles::m_Prog2x, -10.0f, 10.0f, str_PROG2_x),
      Prog2yItem(39, &cRenderToggles::m_Prog2y, -10.0f, 10.0f, str_PROG2_y),
      Prog2zItem(40, &cRenderToggles::m_Prog2z, -10.0f, 10.0f, str_PROG2_z),
      Prog2wItem(41, &cRenderToggles::m_Prog2w, -10.0f, 10.0f, str_PROG2_w),
      DebugInfoItem(42, &cRenderToggles::m_DebugInfo, 0, 1, str_Enable_Build_Info),
      DebugNISMemInfoItem(43, &cRenderToggles::m_DebugNISMemInfo, 0, 1, str_Enable_NIS_Mem_Usage_Info),
      DebugGameModeInfoItem(44, &cRenderToggles::m_DebugGameModeInfo, 0, 1, str_Enable_Gameflow_Info),
      ProfileIndividualFXItem(45, &cRenderToggles::m_ProfileIndividualFX, 0, 1, str_Profile_Individual_Effects),
      ShowSurfaceTypesItem(46, &cRenderToggles::m_ShowSurfaceTypes, 0, 1, str_Show_Surface_Types)
{
    addItem(&TitleItem, -1);
    addItem(&SpaceItem, -1);
    addItem(&AIUpdatesPerRenderItem, -1);
    addItem(&DisplayRenderStatsItem, -1);
    addItem(&ResetStatsItem, -1);
    addItem(&UseSmallTexture0Item, -1);
    addItem(&UseSmallTexture1Item, -1);
    addItem(&DisablePatchesItem, -1);
    addItem(&DisablePatchReflectionItem, -1);
    addItem(&DisablePatchShadowItem, -1);
    addItem(&DisableSparklesItem, -1);
    addItem(&DisableLineStripsItem, -1);
    addItem(&DisableTriStripsItem, -1);
    addItem(&DisableTransformStripsItem, -1);
    addItem(&DisableMeshesItem, -1);
    addItem(&DisableMeshReflectionItem, -1);
    addItem(&DisableStaticEmittersItem, -1);
    addItem(&DisableDynamicEmittersItem, -1);
    addItem(&DisableDynamicColourEmittersItem, -1);
    addItem(&DisableSpritesItem, -1);
    addItem(&Disable3DSpritesItem, -1);
    addItem(&DisableTextureRectsItem, -1);
    addItem(&DisablePlayerStripsItem, -1);
    addItem(&DisableShadowsItem, -1);
    addItem(&DisableBoardTrailItem, -1);
    addItem(&DisableAIBoardTrailItem, -1);
    addItem(&DisableVisibilityRectsItem, -1);
    addItem(&DisableSnowFallItem, -1);
    addItem(&DisableBoardWakeItem, -1);
    addItem(&DisableSkyBoxItem, -1);
    addItem(&DisableCharacterSpecularItem, -1);
    addItem(&DisableAIVisualFXItem, -1);
    addItem(&DisableBoundingBoxesItem, -1);
    addItem(&UseReflectionVectorItem, -1);
    addItem(&DisableHUDItem, -1);
    addItem(&TestTunnelItem, -1);
    addItem(&ParticleSizeScaleItem, -1);
    addItem(&TestSurfaceTypesItem, -1);
    addItem(&SoftwareDynamicParticleSystemsItem, -1);
    addItem(&TempIntItem, -1);
    addItem(&Prog2xItem, -1);
    addItem(&Prog2yItem, -1);
    addItem(&Prog2zItem, -1);
    addItem(&Prog2wItem, -1);
    addItem(&DebugInfoItem, -1);
    addItem(&DebugNISMemInfoItem, -1);
    addItem(&DebugGameModeInfoItem, -1);
    addItem(&ProfileIndividualFXItem, -1);
    addItem(&ShowSurfaceTypesItem, -1);
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cVisualEffectsTestMenu_cVisualEffectsTestMenu);
#ifdef SKIP_ASM
extern char str_Visual_Effects_Test_Menu[];
extern char str_Show_All_HUD_Graphics[];
extern char str_Show_Current_Element[];
extern char str_Output_HUD_Data[];
extern char str_Current_Element_Id[];
extern char str_Position_X[];
extern char str_Position_Y[];
extern char str_Layer_Offset[];
extern char str_World_Painter_Display_Enable[];
extern char str_World_Painter_LayerId[];
extern char str_Size_X[];
extern char str_Size_Y[];
extern char str_Scale_X[];
extern char str_Scale_Y[];
extern char str_Alpha[];
extern char str_Red[];
extern char str_Green[];
extern char str_Blue[];

/**
 * Builds the "Visual Effects Test Menu" debug menu: a title, a spacer and 17 int items for inspecting HUD
 * graphics (show all, current element, output HUD data, its position, size, scale, colour and layer) and the
 * world painter display.
 */
cVisualEffectsTestMenu::cVisualEffectsTestMenu()
    : TitleItem(str_Visual_Effects_Test_Menu), SpaceItem(40),
      HUDEnableItem(0, &cVisualEffectsTest::m_HUDEnable, 0, 1, str_Show_All_HUD_Graphics),
      ShowCurrentElementItem(1, &cVisualEffectsTest::m_ShowCurrentElement, 0, 1, str_Show_Current_Element),
      HUDPrintItem(2, &cVisualEffectsTest::m_HUDPrint, 0, 1, str_Output_HUD_Data),
      CurrElementItem(3, &cVisualEffectsTest::m_CurrElement, 0, 1000, str_Current_Element_Id),
      PositionXItem(4, &cVisualEffectsTest::m_PositionX, -640, 640, str_Position_X),
      PositionYItem(5, &cVisualEffectsTest::m_PositionY, -480, 0x1e0, str_Position_Y),
      SizeXItem(6, &cVisualEffectsTest::m_SizeX, -640, 640, str_Size_X),
      SizeYItem(7, &cVisualEffectsTest::m_SizeY, -640, 640, str_Size_Y),
      ScaleXItem(8, &cVisualEffectsTest::m_ScaleX, -1, 1000, str_Scale_X),
      ScaleYItem(9, &cVisualEffectsTest::m_ScaleY, -1, 1000, str_Scale_Y),
      AlphaItem(10, &cVisualEffectsTest::m_Alpha, -255, 0xff, str_Alpha),
      RedItem(11, &cVisualEffectsTest::m_Red, -255, 0xff, str_Red),
      GreenItem(0xc, &cVisualEffectsTest::m_Green, -255, 0xff, str_Green),
      BlueItem(13, &cVisualEffectsTest::m_Blue, -255, 0xff, str_Blue),
      LayerOffsetItem(0xe, &cVisualEffectsTest::m_LayerOffset, -16, 0x10, str_Layer_Offset),
      EnableItem(0xf, &cVisualEffectsTest::m_Enable, 0, 1, str_World_Painter_Display_Enable),
      LayerIdItem(0x10, &cVisualEffectsTest::m_LayerId, 0, 100, str_World_Painter_LayerId)
{
    addItem(&TitleItem, -1);
    addItem(&SpaceItem, -1);
    addItem(&HUDEnableItem, -1);
    addItem(&ShowCurrentElementItem, -1);
    addItem(&HUDPrintItem, -1);
    addItem(&CurrElementItem, -1);
    addItem(&PositionXItem, -1);
    addItem(&PositionYItem, -1);
    addItem(&SizeXItem, -1);
    addItem(&SizeYItem, -1);
    addItem(&ScaleXItem, -1);
    addItem(&ScaleYItem, -1);
    addItem(&AlphaItem, -1);
    addItem(&RedItem, -1);
    addItem(&GreenItem, -1);
    addItem(&BlueItem, -1);
    addItem(&LayerOffsetItem, -1);
    addItem(&EnableItem, -1);
    addItem(&LayerIdItem, -1);
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cPlantsMenu_cPlantsMenu);
#ifdef SKIP_ASM
extern char str_Plants_Menu[];
extern char str_Sway_Amplitude[];
extern char str_Sway_Offset[];
extern char str_Branch_Amplitude[];
extern char str_Rotation_Amplitude[];
extern char str_Position_Scale[];
extern char str_Sway_Frequency_x_600_Hz[];
extern char str_Rotation_Frequency[];
extern char str_Branch_Frequency_x_600_Hz[];
extern char str_Branch_Frequency_2_x_600_Hz[];
extern char str_Sway_Direction[];
extern char str_Branch_Direction[];
extern char str_Enable[];

/**
 * Builds the "Plants Menu" debug menu: a title, a spacer and an enable switch and 11 items for the plant sway
 * and branch animation (amplitudes, frequencies, directions).
 */
cPlantsMenu::cPlantsMenu()
    : TitleItem(str_Plants_Menu), SpaceItem(40), EnableItem(0, &cPlants::m_Enable, 0, 2, str_Enable),
      SwayAmplitudeItem(1, &cPlants::m_SwayAmplitude, 0.0f, 2.0f, str_Sway_Amplitude),
      SwayOffsetItem(2, &cPlants::m_SwayOffset, -5.0f, 5.0f, str_Sway_Offset),
      BranchAmplitudeItem(3, &cPlants::m_BranchAmplitude, 0.0f, 2.0f, str_Branch_Amplitude),
      RotationAmplitudeItem(4, &cPlants::m_RotationAmplitude, 0.0f, 2.0f, str_Rotation_Amplitude),
      PositionScaleItem(5, &cPlants::m_PositionScale, 0.0f, 1000.0f, str_Position_Scale),
      SwayFrequencyItem(6, &cPlants::m_SwayFrequency, 0, 6000, str_Sway_Frequency_x_600_Hz),
      RotationFrequencyItem(7, &cPlants::m_RotationFrequency, 0.0f, 6000.0f, str_Rotation_Frequency),
      BranchFrequencyItem(8, &cPlants::m_BranchFrequency, 0.0f, 6000.0f, str_Branch_Frequency_x_600_Hz),
      BranchFrequency2Item(9, &cPlants::m_BranchFrequency2, 0.0f, 6000.0f, str_Branch_Frequency_2_x_600_Hz),
      SwayDirectionItem(10, &cPlants::m_SwayDirection, 0.0f, 360.0f, str_Sway_Direction),
      BranchDirectionItem(11, &cPlants::m_BranchDirection, 0.0f, 360.0f, str_Branch_Direction)
{
    addItem(&TitleItem, -1);
    addItem(&SpaceItem, -1);
    addItem(&EnableItem, -1);
    addItem(&SwayAmplitudeItem, -1);
    addItem(&SwayOffsetItem, -1);
    addItem(&BranchAmplitudeItem, -1);
    addItem(&RotationAmplitudeItem, -1);
    addItem(&PositionScaleItem, -1);
    addItem(&SwayFrequencyItem, -1);
    addItem(&RotationFrequencyItem, -1);
    addItem(&BranchFrequencyItem, -1);
    addItem(&BranchFrequency2Item, -1);
    addItem(&SwayDirectionItem, -1);
    addItem(&BranchDirectionItem, -1);
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cLightGlowMenu_cLightGlowMenu);
#ifdef SKIP_ASM
extern char str_Light_Glow_Menu[];
extern char str_Override_World_Painter[];
extern char str_PS2_Capture_Size_2_x[];
extern char str_PS2_Minimum_Intensity_Cutoff[];
extern char str_PS2_Post_Cutoff_Scale[];
extern char str_PS2_Copy_Intensity[];
extern char str_PS2_Frame_Source_Intensity[];
extern char str_PS2_Frame_Blend_Intensity[];
extern char str_PS2_Blend_Texture_0[];
extern char str_PS2_Blend_Texture_1[];
extern char str_PS2_Blend_Texture_2[];
extern char str_PS2_Blend_Texture_3[];
extern char str_PS2_Texture_Jitter[];
extern char str_PS2_Show_Textures[];
extern char str_Colour_Power[];
extern char str_Colour_Scale[];
extern char str_Colour_Ambient[];
extern char str_Size_Power[];
extern char str_Size_Scale[];
extern char str_Size_Ambient[];
extern char str_Fade_Rate[];
extern char str_Background_Alpha[];
extern char str_Intensity_Red[];
extern char str_Intensity_Green[];
extern char str_Intensity_Blue[];
extern char str_Intensity_Alpha[];
extern char str_Intensity_Scale[];
extern char str_Size[];
extern char str_Cutoff[];

/**
 * Builds the "Light Glow Menu" debug menu: a title, a spacer and 29 items for the light glow effect: enable,
 * world painter override, the PS2 capture and blend settings, and glow size, colour and intensity curves.
 */
cLightGlowMenu::cLightGlowMenu()
    : TitleItem(str_Light_Glow_Menu), SpaceItem(40), EnableItem(0, &cLightGlow::m_Enable, 0, 1, str_Enable),
      OverrideWPItem(1, &cLightGlow::m_OverrideWP, 0, 1, str_Override_World_Painter),
      PS2CaptureSizeItem(2, &cLightGlow::m_PS2CaptureSize, 4, 8, str_PS2_Capture_Size_2_x),
      PS2MinIntensityItem(3, &cLightGlow::m_PS2MinIntensity, 0.0f, 2.0f, str_PS2_Minimum_Intensity_Cutoff),
      PS2ModIntensityItem(4, &cLightGlow::m_PS2ModIntensity, 0.0f, 2.0f, str_PS2_Post_Cutoff_Scale),
      PS2CopyIntensityItem(5, &cLightGlow::m_PS2CopyIntensity, 0.0f, 8.0f, str_PS2_Copy_Intensity),
      PS2FrameSrcScaleItem(6, &cLightGlow::m_PS2FrameSrcScale, 0.0f, 2.0f, str_PS2_Frame_Source_Intensity),
      PS2FrameDstScaleItem(7, &cLightGlow::m_PS2FrameDstScale, 0.0f, 2.0f, str_PS2_Frame_Blend_Intensity),
      PS2IntensityTex0Item(8, &cLightGlow::m_PS2IntensityTex0, 0.0f, 2.0f, str_PS2_Blend_Texture_0),
      PS2IntensityTex1Item(9, &cLightGlow::m_PS2IntensityTex1, 0.0f, 2.0f, str_PS2_Blend_Texture_1),
      PS2IntensityTex2Item(10, &cLightGlow::m_PS2IntensityTex2, 0.0f, 2.0f, str_PS2_Blend_Texture_2),
      PS2IntensityTex3Item(11, &cLightGlow::m_PS2IntensityTex3, 0.0f, 2.0f, str_PS2_Blend_Texture_3),
      PS2JitterTexItem(12, &cLightGlow::m_PS2JitterTex, 0.0f, 8.0f, str_PS2_Texture_Jitter),
      PS2ShowTexturesItem(13, &cLightGlow::m_PS2ShowTextures, 0, 1, str_PS2_Show_Textures),
      SizeItem(14, &cLightGlow::m_Size, 0.0f, 64.0f, str_Size),
      CutoffItem(15, &cLightGlow::m_Cutoff, 0.0f, 1.0f, str_Cutoff),
      ColourPowerItem(16, &cLightGlow::m_ColourPower, 0.0f, 4.0f, str_Colour_Power),
      ColourScaleItem(17, &cLightGlow::m_ColourScale, 0.0f, 64.0f, str_Colour_Scale),
      ColourAmbientItem(18, &cLightGlow::m_ColourAmbient, 0.0f, 16.0f, str_Colour_Ambient),
      SizePowerItem(19, &cLightGlow::m_SizePower, 0.0f, 4.0f, str_Size_Power),
      SizeScaleItem(20, &cLightGlow::m_SizeScale, 0.0f, 64.0f, str_Size_Scale),
      SizeAmbientItem(21, &cLightGlow::m_SizeAmbient, 0.0f, 64.0f, str_Size_Ambient),
      FadeRateItem(22, &cLightGlow::m_FadeRate, 0.0f, 1.0f, str_Fade_Rate),
      ClearAlphaItem(23, &cLightGlow::m_ClearAlpha, 0, 255, str_Background_Alpha),
      IntensityRItem(24, &cLightGlow::m_IntensityR, 0.0f, 1.0f, str_Intensity_Red),
      IntensityGItem(25, &cLightGlow::m_IntensityG, 0.0f, 1.0f, str_Intensity_Green),
      IntensityBItem(26, &cLightGlow::m_IntensityB, 0.0f, 1.0f, str_Intensity_Blue),
      IntensityAItem(27, &cLightGlow::m_IntensityA, 0.0f, 1.0f, str_Intensity_Alpha),
      IntensityScaleItem(28, &cLightGlow::m_IntensityScale, 0.0f, 1.0f, str_Intensity_Scale)
{
    addItem(&TitleItem, -1);
    addItem(&SpaceItem, -1);
    addItem(&EnableItem, -1);
    addItem(&OverrideWPItem, -1);
    addItem(&PS2CaptureSizeItem, -1);
    addItem(&PS2MinIntensityItem, -1);
    addItem(&PS2ModIntensityItem, -1);
    addItem(&PS2CopyIntensityItem, -1);
    addItem(&PS2FrameSrcScaleItem, -1);
    addItem(&PS2FrameDstScaleItem, -1);
    addItem(&PS2IntensityTex0Item, -1);
    addItem(&PS2IntensityTex1Item, -1);
    addItem(&PS2IntensityTex2Item, -1);
    addItem(&PS2IntensityTex3Item, -1);
    addItem(&PS2JitterTexItem, -1);
    addItem(&PS2ShowTexturesItem, -1);
    addItem(&SizeItem, -1);
    addItem(&CutoffItem, -1);
    addItem(&ColourPowerItem, -1);
    addItem(&ColourScaleItem, -1);
    addItem(&ColourAmbientItem, -1);
    addItem(&SizePowerItem, -1);
    addItem(&SizeScaleItem, -1);
    addItem(&SizeAmbientItem, -1);
    addItem(&FadeRateItem, -1);
    addItem(&ClearAlphaItem, -1);
    addItem(&IntensityRItem, -1);
    addItem(&IntensityGItem, -1);
    addItem(&IntensityBItem, -1);
    addItem(&IntensityAItem, -1);
    addItem(&IntensityScaleItem, -1);
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cDepthFogMenu_cDepthFogMenu);
#ifdef SKIP_ASM
extern char str_Depth_Fog_Menu[];
extern char str_Near_Plane[];
extern char str_Far_Plane[];
extern char str_Exponent[];
extern char str_Density[];
extern char str_XBox_Skybox_Density_Scale[];
extern char str_Colour[];
extern char cDepthFog_m_Colour[];

/**
 * Builds the "Depth Fog Menu" debug menu: a title, a spacer and 7 items: enable, world painter override, near
 * and far planes, exponent, density, colour and the Xbox skybox density scale.
 */
cDepthFogMenu::cDepthFogMenu()
    : TitleItem(str_Depth_Fog_Menu), SpaceItem(40), EnableItem(0, &cDepthFog::m_Enable, 0, 1, str_Enable),
      OverrideWPItem(1, &cDepthFog::m_OverrideWP, 0, 1, str_Override_World_Painter),
      NearPlaneItem(2, &cDepthFog::m_NearPlane, 1.0f, 100000.0f, str_Near_Plane),
      FarPlaneItem(3, &cDepthFog::m_FarPlane, 1.0f, 100000.0f, str_Far_Plane),
      ExponentItem(4, &cDepthFog::m_Exponent, 0, 2, str_Exponent),
      DensityItem(5, &cDepthFog::m_Density, 0.0f, 100.0f, str_Density),
      XBoxDensityScaleItem(6, &cDepthFog::m_XBoxDensityScale, 0.0f, 1.0f, str_XBox_Skybox_Density_Scale),
      ColourItem(7, str_Colour, (tARGB*)cDepthFog_m_Colour)
{
    addItem(&TitleItem, -1);
    addItem(&SpaceItem, -1);
    addItem(&EnableItem, -1);
    addItem(&OverrideWPItem, -1);
    addItem(&NearPlaneItem, -1);
    addItem(&FarPlaneItem, -1);
    addItem(&ExponentItem, -1);
    addItem(&DensityItem, -1);
    addItem(&XBoxDensityScaleItem, -1);
    addItem(&ColourItem, -1);
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cHeightFogMenu_cHeightFogMenu);
#ifdef SKIP_ASM
extern char str_Height_Fog_Menu[];
extern char str_Start_Height[];
extern char str_Thickness[];

/**
 * Builds the "Height Fog Menu" debug menu: a title, a spacer and an enable switch, start height and
 * thickness.
 */
cHeightFogMenu::cHeightFogMenu()
    : TitleItem(str_Height_Fog_Menu), SpaceItem(40), EnableItem(0, &cHeightFog::m_Enable, 0, 1, str_Enable),
      StartHeightItem(1, &cHeightFog::m_StartHeight, -100000.0f, 100000.0f, str_Start_Height),
      ThicknessItem(2, &cHeightFog::m_Thickness, 0.0001f, 10000.0f, str_Thickness)
{
    addItem(&TitleItem, -1);
    addItem(&SpaceItem, -1);
    addItem(&EnableItem, -1);
    addItem(&StartHeightItem, -1);
    addItem(&ThicknessItem, -1);
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cDetailSystemMenu_cDetailSystemMenu);
#ifdef SKIP_ASM
extern char str_Detail_System_Menu[];
extern char str_Sparkle_Spin_Scale[];
extern char str_PS2_Sparkle_Count[];
extern char str_PS2_Sparkle_World_Size[];
extern char str_PS2_Min_Sparkle_Screen_Size[];
extern char str_PS2_Max_Sparkle_Screen_Size[];
extern char str_XBox_Sparkle_Count[];
extern char str_XBox_World_Size[];
extern char str_XBox_Min_Screen_Size[];
extern char str_XBox_Max_Screen_Size[];

/**
 * Builds the "Detail System Menu" debug menu: a title, a spacer and an enable switch and the sparkle settings
 * for PS2 and Xbox (count, world size, screen size limits).
 */
cDetailSystemMenu::cDetailSystemMenu()
    : TitleItem(str_Detail_System_Menu), SpaceItem(40), EnableItem(0, &cDetailSystem::m_Enable, 0, 1, str_Enable),
      SpinScaleItem(1, &cDetailSystem::m_SpinScale, -1.0f, 1.0f, str_Sparkle_Spin_Scale),
      PS2SparkleCountItem(2, &cDetailSystem::m_PS2SparkleCount, 0.0f, 20.0f, str_PS2_Sparkle_Count),
      PS2SparkleSizeItem(3, &cDetailSystem::m_PS2SparkleSize, 0.0f, 500.0f, str_PS2_Sparkle_World_Size),
      PS2MinSparkleSizeItem(4, &cDetailSystem::m_PS2MinSparkleSize, 0.0f, 100.0f, str_PS2_Min_Sparkle_Screen_Size),
      PS2MaxSparkleSizeItem(5, &cDetailSystem::m_PS2MaxSparkleSize, 0.0f, 100.0f, str_PS2_Max_Sparkle_Screen_Size),
      XBoxNumSparklesItem(6, &cDetailSystem::m_XBoxNumSparkles, 1.0f, 300.0f, str_XBox_Sparkle_Count),
      XBoxSizeItem(7, &cDetailSystem::m_XBoxSize, 0.0f, 500.0f, str_XBox_World_Size),
      XBoxMinSizeItem(8, &cDetailSystem::m_XBoxMinSize, 0.0f, 100.0f, str_XBox_Min_Screen_Size),
      XBoxMaxSizeItem(9, &cDetailSystem::m_XBoxMaxSize, 0.0f, 100.0f, str_XBox_Max_Screen_Size)
{
    addItem(&TitleItem, -1);
    addItem(&SpaceItem, -1);
    addItem(&EnableItem, -1);
    addItem(&SpinScaleItem, -1);
    addItem(&PS2SparkleCountItem, -1);
    addItem(&PS2SparkleSizeItem, -1);
    addItem(&PS2MinSparkleSizeItem, -1);
    addItem(&PS2MaxSparkleSizeItem, -1);
    addItem(&XBoxNumSparklesItem, -1);
    addItem(&XBoxSizeItem, -1);
    addItem(&XBoxMinSizeItem, -1);
    addItem(&XBoxMaxSizeItem, -1);
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cShellRendererMenu_cShellRendererMenu);
#ifdef SKIP_ASM
extern char str_Shell_Renderer_Menu[];
extern char str_Model_Texture_Id[];
extern char str_Shell_Texture_Id[];
extern char str_DistScale[];
extern char str_Depth_Scale[];
extern char str_Depth_Brightness[];
extern char str_Max_Shells[];

/**
 * Builds the "Shell Renderer Menu" debug menu: a title, a spacer and 9 items for the shell renderer: enable,
 * model and shell texture IDs, near and far planes, distance and depth scales, depth brightness and the shell
 * count.
 */
cShellRendererMenu::cShellRendererMenu()
    : TitleItem(str_Shell_Renderer_Menu), SpaceItem(40), EnableItem(0, &shellRenderer_enableFlag, 0, 1, str_Enable),
      ModelTextureIdItem(1, &shellRenderer_modelTextureId, 0, 200, str_Model_Texture_Id),
      ShellTextureIdItem(2, &shellRenderer_shellTextureId, 0, 200, str_Shell_Texture_Id),
      NearPlaneItem(3, &shellRenderer_nearPlane, 1, 10000, str_Near_Plane), FarPlaneItem(4, &shellRenderer_farPlane, 1, 10000, str_Far_Plane),
      DistScaleItem(5, &shellRenderer_distScale, 1, 0x186a0, str_DistScale),
      DepthScaleItem(6, &shellRenderer_depthScale, 1e-05f, 2.0f, str_Depth_Scale),
      DepthBrightnessItem(7, &shellRenderer_depthBrightness, 0.0f, 1.0f, str_Depth_Brightness),
      MaxShellsItem(8, &shellRenderer_maxShells, 1, 0x40, str_Max_Shells)
{
    addItem(&TitleItem, -1);
    addItem(&SpaceItem, -1);
    addItem(&EnableItem, -1);
    addItem(&ModelTextureIdItem, -1);
    addItem(&ShellTextureIdItem, -1);
    addItem(&NearPlaneItem, -1);
    addItem(&FarPlaneItem, -1);
    addItem(&DistScaleItem, -1);
    addItem(&DepthScaleItem, -1);
    addItem(&DepthBrightnessItem, -1);
    addItem(&MaxShellsItem, -1);
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cScreenTintMenu_cScreenTintMenu);
#ifdef SKIP_ASM
extern char str_Screen_Tint_Menu[];
extern char str_Display_Values[];
extern char str_Tint_Red[];
extern char str_Tint_Green[];
extern char str_Tint_Blue[];
extern char str_Fill_Red[];
extern char str_Fill_Green[];
extern char str_Fill_Blue[];
extern char str_XN_Tint_Red[];
extern char str_XN_Tint_Green[];
extern char str_XN_Tint_Blue[];
extern char str_Enable_Lightning[];
extern char str_Frame_Id[];
extern char str_Lightning_Chance[];
extern char str_Flash_Fade_In[];
extern char str_Flash_Sustain[];
extern char str_Inverse_Duration[];
extern char str_Recover_Fade_In[];
extern char str_Flash_Scale[];
extern char str_Inverse_Scale[];
extern char str_Recover_Scale[];
extern char str_Flash_Tint_Red[];
extern char str_Flash_Tint_Green[];
extern char str_Flash_Tint_Blue[];
extern char str_Inverse_Tint_Red[];
extern char str_Inverse_Tint_Green[];
extern char str_Inverse_Tint_Blue[];
extern char str_Recover_Tint_Red[];
extern char str_Recover_Tint_Green[];
extern char str_Recover_Tint_Blue[];
extern char str_Gamma_Enable[];
extern char str_Gamma_Power[];
extern char str_Gamma_Tint_Red[];
extern char str_Gamma_Tint_Green[];
extern char str_Gamma_Tint_Blue[];
extern char str_Gamma_Fill_Red[];
extern char str_Gamma_Fill_Green[];
extern char str_Gamma_Fill_Blue[];
extern char str_XN_Lerp[];

/**
 * Builds the "Screen Tint Menu" debug menu: a title, a spacer and 40 items for the screen tint and fill
 * colours, the lightning flash (chance, fade, sustain, inverse and recover tints) and gamma correction.
 */
cScreenTintMenu::cScreenTintMenu()
    : TitleItem(str_Screen_Tint_Menu), SpaceItem(40), EnableItem(0, &cScreenTint::m_Enable, 0, 1, str_Enable),
      OverrideWPItem(1, &cScreenTint::m_OverrideWP, 0, 1, str_Override_World_Painter),
      DisplayValuesItem(2, &cScreenTint::m_DisplayValues, 0, 1, str_Display_Values),
      ColourRItem(3, &cScreenTint::m_ColourR, 0.0f, 2.0f, str_Tint_Red),
      ColourGItem(4, &cScreenTint::m_ColourG, 0.0f, 2.0f, str_Tint_Green),
      ColourBItem(5, &cScreenTint::m_ColourB, 0.0f, 2.0f, str_Tint_Blue),
      FillRItem(6, &cScreenTint::m_FillR, 0.0f, 1.0f, str_Fill_Red),
      FillGItem(7, &cScreenTint::m_FillG, 0.0f, 1.0f, str_Fill_Green),
      FillBItem(8, &cScreenTint::m_FillB, 0.0f, 1.0f, str_Fill_Blue),
      XNColourRItem(9, &cScreenTint::m_XNColourR, 0.0f, 2.0f, str_XN_Tint_Red),
      XNColourGItem(10, &cScreenTint::m_XNColourG, 0.0f, 2.0f, str_XN_Tint_Green),
      XNColourBItem(11, &cScreenTint::m_XNColourB, 0.0f, 2.0f, str_XN_Tint_Blue),
      XNLerpItem(0xc, &cScreenTint::m_XNLerp, 0.0f, 2.0f, str_XN_Lerp),
      LightningEnableItem(13, &cScreenTint::m_LightningEnable, 0, 1, str_Enable_Lightning),
      FrameIdItem(0xe, &cScreenTint::m_FrameId, -1, 1000, str_Frame_Id),
      LightningChanceItem(0xf, &cScreenTint::m_LightningChance, 0.0f, 1.0f, str_Lightning_Chance),
      LightningFadeInItem(0x10, &cScreenTint::m_LightningFadeIn, 0, 600, str_Flash_Fade_In),
      LightningFadeOutItem(17, &cScreenTint::m_LightningFadeOut, 0, 600, str_Flash_Sustain),
      LightningFadeIn2Item(18, &cScreenTint::m_LightningFadeIn2, 0, 600, str_Inverse_Duration),
      LightningFadeIn3Item(19, &cScreenTint::m_LightningFadeIn3, 0, 600, str_Recover_Fade_In),
      LightningScaleItem(20, &cScreenTint::m_LightningScale, 0.0f, 2.0f, str_Flash_Scale),
      LightningScale2Item(21, &cScreenTint::m_LightningScale2, 0.0f, 2.0f, str_Inverse_Scale),
      LightningScale3Item(22, &cScreenTint::m_LightningScale3, 0.0f, 2.0f, str_Recover_Scale),
      LightningColourRItem(23, &cScreenTint::m_LightningColourR, 0.0f, 2.0f, str_Flash_Tint_Red),
      LightningColourGItem(0x18, &cScreenTint::m_LightningColourG, 0.0f, 2.0f, str_Flash_Tint_Green),
      LightningColourBItem(25, &cScreenTint::m_LightningColourB, 0.0f, 2.0f, str_Flash_Tint_Blue),
      LightningColour2RItem(26, &cScreenTint::m_LightningColour2R, 0.0f, 2.0f, str_Inverse_Tint_Red),
      LightningColour2GItem(27, &cScreenTint::m_LightningColour2G, 0.0f, 2.0f, str_Inverse_Tint_Green),
      LightningColour2BItem(0x1c, &cScreenTint::m_LightningColour2B, 0.0f, 2.0f, str_Inverse_Tint_Blue),
      LightningColour3RItem(29, &cScreenTint::m_LightningColour3R, 0.0f, 2.0f, str_Recover_Tint_Red),
      LightningColour3GItem(0x1e, &cScreenTint::m_LightningColour3G, 0.0f, 2.0f, str_Recover_Tint_Green),
      LightningColour3BItem(0x1f, &cScreenTint::m_LightningColour3B, 0.0f, 2.0f, str_Recover_Tint_Blue),
      GammaEnableItem(0x20, &cScreenTint::m_GammaEnable, 0, 1, str_Gamma_Enable),
      GammaPowerItem(33, &cScreenTint::m_GammaPower, 0.0f, 2.0f, str_Gamma_Power),
      GammaColourRItem(34, &cScreenTint::m_GammaColourR, 0.0f, 2.0f, str_Gamma_Tint_Red),
      GammaColourGItem(35, &cScreenTint::m_GammaColourG, 0.0f, 2.0f, str_Gamma_Tint_Green),
      GammaColourBItem(36, &cScreenTint::m_GammaColourB, 0.0f, 2.0f, str_Gamma_Tint_Blue),
      GammaFillRItem(37, &cScreenTint::m_GammaFillR, 0.0f, 1.0f, str_Gamma_Fill_Red),
      GammaFillGItem(38, &cScreenTint::m_GammaFillG, 0.0f, 1.0f, str_Gamma_Fill_Green),
      GammaFillBItem(39, &cScreenTint::m_GammaFillB, 0.0f, 1.0f, str_Gamma_Fill_Blue)
{
    addItem(&TitleItem, -1);
    addItem(&SpaceItem, -1);
    addItem(&EnableItem, -1);
    addItem(&OverrideWPItem, -1);
    addItem(&DisplayValuesItem, -1);
    addItem(&ColourRItem, -1);
    addItem(&ColourGItem, -1);
    addItem(&ColourBItem, -1);
    addItem(&FillRItem, -1);
    addItem(&FillGItem, -1);
    addItem(&FillBItem, -1);
    addItem(&XNColourRItem, -1);
    addItem(&XNColourGItem, -1);
    addItem(&XNColourBItem, -1);
    addItem(&XNLerpItem, -1);
    addItem(&LightningEnableItem, -1);
    addItem(&FrameIdItem, -1);
    addItem(&LightningChanceItem, -1);
    addItem(&LightningFadeInItem, -1);
    addItem(&LightningFadeOutItem, -1);
    addItem(&LightningFadeIn2Item, -1);
    addItem(&LightningFadeIn3Item, -1);
    addItem(&LightningScaleItem, -1);
    addItem(&LightningScale2Item, -1);
    addItem(&LightningScale3Item, -1);
    addItem(&LightningColourRItem, -1);
    addItem(&LightningColourGItem, -1);
    addItem(&LightningColourBItem, -1);
    addItem(&LightningColour2RItem, -1);
    addItem(&LightningColour2GItem, -1);
    addItem(&LightningColour2BItem, -1);
    addItem(&LightningColour3RItem, -1);
    addItem(&LightningColour3GItem, -1);
    addItem(&LightningColour3BItem, -1);
    addItem(&GammaEnableItem, -1);
    addItem(&GammaPowerItem, -1);
    addItem(&GammaColourRItem, -1);
    addItem(&GammaColourGItem, -1);
    addItem(&GammaColourBItem, -1);
    addItem(&GammaFillRItem, -1);
    addItem(&GammaFillGItem, -1);
    addItem(&GammaFillBItem, -1);
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cShadowMenu_cShadowMenu);
#ifdef SKIP_ASM
extern char str_Shadow_Menu[];
extern char str_Show_Shadow_Polys[];
extern char str_Shadow_Dir_X[];
extern char str_Shadow_Dir_Y[];
extern char str_Shadow_Dir_Z[];
extern char str_Intensity[];
extern char str_Start_UV[];
extern char str_Length[];
extern char str_End_UV[];

/**
 * Builds the "Shadow Menu" debug menu: a title, a spacer and 9 items: enable, show shadow polys, the shadow
 * direction, length, intensity and UV range.
 */
cShadowMenu::cShadowMenu()
    : TitleItem(str_Shadow_Menu), SpaceItem(40), EnableItem(0, &cShadow::m_Enable, 0, 1, str_Enable),
      ShowShadowPolysItem(1, &cShadow::m_ShowShadowPolys, 0, 1, str_Show_Shadow_Polys),
      ShadowDirXItem(2, &cShadow::m_ShadowDirX, -1.0f, 1.0f, str_Shadow_Dir_X),
      ShadowDirYItem(3, &cShadow::m_ShadowDirY, -1.0f, 1.0f, str_Shadow_Dir_Y),
      ShadowDirZItem(4, &cShadow::m_ShadowDirZ, -1.0f, 1.0f, str_Shadow_Dir_Z),
      LengthItem(5, &cShadow::m_Length, 0.1f, 100000.0f, str_Length),
      IntensityItem(6, &cShadow::m_Intensity, 0.0f, 1.0f, str_Intensity),
      StartUVItem(7, &cShadow::m_StartUV, -64.0f, 64.0f, str_Start_UV),
      EndUVItem(8, &cShadow::m_EndUV, -64.0f, 64.0f, str_End_UV)
{
    addItem(&TitleItem, -1);
    addItem(&SpaceItem, -1);
    addItem(&EnableItem, -1);
    addItem(&ShowShadowPolysItem, -1);
    addItem(&ShadowDirXItem, -1);
    addItem(&ShadowDirYItem, -1);
    addItem(&ShadowDirZItem, -1);
    addItem(&LengthItem, -1);
    addItem(&IntensityItem, -1);
    addItem(&StartUVItem, -1);
    addItem(&EndUVItem, -1);
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cSnowSurfaceMenu_cSnowSurfaceMenu);
#ifdef SKIP_ASM
extern char str_Snow_Surface_Menu[];
extern char str_Enable_Patch_Reflect[];
extern char str_Base[];
extern char str_Bump[];
extern char str_Noise[];
extern char str_Min_Colour_Add[];
extern char str_Max_Colour_Scale[];

/**
 * Builds the "Snow Surface Menu" debug menu: a title, a spacer and an enable switch, patch reflection, the
 * colour add and scale limits and base, bump and noise values.
 */
cSnowSurfaceMenu::cSnowSurfaceMenu()
    : TitleItem(str_Snow_Surface_Menu), SpaceItem(40), EnableItem(0, &cSnowSurface::m_Enable, 0, 1, str_Enable),
      EnablePatchReflectItem(1, &cSnowSurface::m_EnablePatchReflect, 0, 1, str_Enable_Patch_Reflect),
      BaseItem(2, &cSnowSurface::m_Base, 0.0f, 32.0f, str_Base),
      BumpItem(3, &cSnowSurface::m_Bump, 0.0f, 32.0f, str_Bump),
      NoiseItem(4, &cSnowSurface::m_Noise, 0.0f, 32.0f, str_Noise),
      MinColourScaleItem(5, &cSnowSurface::m_MinColourScale, 0.0f, 3.0f, str_Min_Colour_Add),
      MaxColourScaleItem(6, &cSnowSurface::m_MaxColourScale, 0.0f, 3.0f, str_Max_Colour_Scale)
{
    addItem(&TitleItem, -1);
    addItem(&SpaceItem, -1);
    addItem(&EnableItem, -1);
    addItem(&EnablePatchReflectItem, -1);
    addItem(&BaseItem, -1);
    addItem(&BumpItem, -1);
    addItem(&NoiseItem, -1);
    addItem(&MinColourScaleItem, -1);
    addItem(&MaxColourScaleItem, -1);
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cBoardTrailMenu_cBoardTrailMenu);
#ifdef SKIP_ASM
extern char str_Board_Trail_Menu[];
extern char str_Inner_Width_Scale[];
extern char str_Outer_Width_Scale[];
extern char str_Height_Scale[];
extern char str_Depth_to_Height_Scale[];
extern char str_Packed_Depth_Scale[];
extern char str_Loose_Depth_Scale[];
extern char str_Powder_Depth_Scale[];
extern char str_Deep_Powder_Depth_Scale[];
extern char str_Top_Bias_Front[];
extern char str_Top_Bias_Behind[];
extern char str_Top_Bias_Clear[];
extern char str_Inner_Position_Jitter[];
extern char str_Outer_Normal_Offset[];
extern char str_Inner_Normal_Offset[];
extern char str_Base_Normal_Offset[];
extern char str_Num_Fade_Segments[];
extern char str_Draw_Fixup_Layer[];
extern char str_Use_Slice_Caps[];
extern char str_Base_U[];
extern char str_Inner_U[];
extern char str_Outer_U[];
struct sShadowOpt_cBoardTrailMenu {
    int fba;
};
extern sShadowOpt_cBoardTrailMenu cBoardTrail_m_DrawFixupLayer;

/**
 * Builds the "Board Trail Menu" debug menu: a title, a spacer and 22 items for the board trail mesh: widths,
 * depth per snow type, top biases, UVs, normal offsets, fade segments and slice caps.
 */
cBoardTrailMenu::cBoardTrailMenu()
    : TitleItem(str_Board_Trail_Menu), SpaceItem(40), EnableItem(0, &cBoardTrail::m_Enable, 0, 0x1, str_Enable),
      InnerWidthScaleItem(1, &cBoardTrail::m_InnerWidthScale, -100.0f, 100.0f, str_Inner_Width_Scale),
      OuterWidthScaleItem(2, &cBoardTrail::m_OuterWidthScale, -1000.0f, 1000.0f, str_Outer_Width_Scale),
      HeightScaleItem(3, &cBoardTrail::m_HeightScale, -20.0f, 20.0f, str_Height_Scale),
      Depth2HeightScaleItem(4, &cBoardTrail::m_Depth2HeightScale, 0.0f, 1.0f, str_Depth_to_Height_Scale),
      PackedDepthScaleItem(5, &cBoardTrail::m_PackedDepthScale, -100.0f, 100.0f, str_Packed_Depth_Scale),
      LooseDepthScaleItem(6, &cBoardTrail::m_LooseDepthScale, -100.0f, 100.0f, str_Loose_Depth_Scale),
      PowderDepthScaleItem(7, &cBoardTrail::m_PowderDepthScale, -1000.0f, 1000.0f, str_Powder_Depth_Scale),
      DeepPowderDepthScaleItem(8, &cBoardTrail::m_DeepPowderDepthScale, -1000.0f, 1000.0f, str_Deep_Powder_Depth_Scale),
      TopBiasFrontItem(9, &cBoardTrail::m_TopBiasFront, -1000.0f, 1000.0f, str_Top_Bias_Front),
      TopBiasBehindItem(10, &cBoardTrail::m_TopBiasBehind, -1000.0f, 1000.0f, str_Top_Bias_Behind),
      TopBiasClearItem(11, &cBoardTrail::m_TopBiasClear, -16777215.0f, 16777215.0f, str_Top_Bias_Clear),
      InnerPositionJitterItem(12, &cBoardTrail::m_InnerPositionJitter, -10.0f, 10.0f, str_Inner_Position_Jitter),
      BaseUItem(13, &cBoardTrail::m_BaseU, 0.0f, 1.0f, str_Base_U),
      InnerUItem(14, &cBoardTrail::m_InnerU, 0.0f, 1.0f, str_Inner_U),
      OuterUItem(15, &cBoardTrail::m_OuterU, 0.0f, 1.0f, str_Outer_U),
      OuterNormalOffsetItem(16, &cBoardTrail::m_OuterNormalOffset, -10.0f, 10.0f, str_Outer_Normal_Offset),
      InnerNormalOffsetItem(17, &cBoardTrail::m_InnerNormalOffset, -10.0f, 10.0f, str_Inner_Normal_Offset),
      BaseNormalOffsetItem(18, &cBoardTrail::m_BaseNormalOffset, -10.0f, 10.0f, str_Base_Normal_Offset),
      NumFadeSegmentsItem(19, &cBoardTrail::m_NumFadeSegments, 0, 0x40, str_Num_Fade_Segments),
      DrawFixupLayerItem(20, &cBoardTrail_m_DrawFixupLayer.fba, 0, 0x1, str_Draw_Fixup_Layer),
      UseSliceCapsItem(21, &cBoardTrail::m_UseSliceCaps, 0, 0x1, str_Use_Slice_Caps)
{
    addItem(&TitleItem, -1);
    addItem(&SpaceItem, -1);
    addItem(&EnableItem, -1);
    addItem(&InnerWidthScaleItem, -1);
    addItem(&OuterWidthScaleItem, -1);
    addItem(&HeightScaleItem, -1);
    addItem(&Depth2HeightScaleItem, -1);
    addItem(&PackedDepthScaleItem, -1);
    addItem(&LooseDepthScaleItem, -1);
    addItem(&PowderDepthScaleItem, -1);
    addItem(&DeepPowderDepthScaleItem, -1);
    addItem(&TopBiasFrontItem, -1);
    addItem(&TopBiasBehindItem, -1);
    addItem(&TopBiasClearItem, -1);
    addItem(&InnerPositionJitterItem, -1);
    addItem(&BaseUItem, -1);
    addItem(&InnerUItem, -1);
    addItem(&OuterUItem, -1);
    addItem(&OuterNormalOffsetItem, -1);
    addItem(&InnerNormalOffsetItem, -1);
    addItem(&BaseNormalOffsetItem, -1);
    addItem(&NumFadeSegmentsItem, -1);
    addItem(&DrawFixupLayerItem, -1);
    addItem(&UseSliceCapsItem, -1);
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cFlagsMenu_cFlagsMenu);
#ifdef SKIP_ASM
extern char str_Flags_Menu[];
extern char str_EnableUpdate[];
extern char str_EnableRender[];

/**
 * Builds the "Flags Menu" debug menu: a title, a spacer and two toggles, EnableUpdate and EnableRender.
 */
cFlagsMenu::cFlagsMenu()
    : TitleItem(str_Flags_Menu), SpaceItem(40), EnableUpdateItem(0, &cFlags::m_EnableUpdate, 0, 1, str_EnableUpdate),
      EnableRenderItem(1, &cFlags::m_EnableRender, 0, 1, str_EnableRender)
{
    addItem(&TitleItem, -1);
    addItem(&SpaceItem, -1);
    addItem(&EnableUpdateItem, -1);
    addItem(&EnableRenderItem, -1);
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cPowerUpFXTogglesMenu_cPowerUpFXTogglesMenu);
#ifdef SKIP_ASM
extern char str_PowerUpFXToggles_Menu[];
extern char str_Enable_Speed_Boost_Streamers[];
extern char str_Enable_Speed_Boost_Screen_Blur[];
extern char str_Max_Screen_Blur_Percent[];
extern char str_Screen_Blur_Transition_On_Rate[];
extern char str_Screen_Blur_Transition_Off_Rate[];
extern char str_Screen_Blur_is_not_active_at_this_speed[];
extern char str_Screen_Blur_is_full_at_this_speed[];
extern char str_Speed_Boost_Time_before_Blur[];
extern char str_Test_Trick_Boost[];
extern char str_Enable_SpeedBoostFX[];
extern char str_Uber_State_Test[];
extern char str_Super_Uber_State_Test[];
extern char str_Test_Speed_Boost_Ribbon[];
extern char str_Test_Red_Ribbon[];
extern char str_Test_Orange_Ribbon[];

/**
 * Builds the "PowerUpFXToggles Menu" debug menu: a title, a spacer and 15 items for the speed-boost effects
 * (streamers, screen blur and its speed range) and test switches for the trick boost, uber states and boost
 * ribbons.
 */
cPowerUpFXTogglesMenu::cPowerUpFXTogglesMenu()
    : TitleItem(str_PowerUpFXToggles_Menu), SpaceItem(40),
      EnableSpeedBoostStreamersItem(0, &cPowerUpFXToggles::m_EnableSpeedBoostStreamers, 0, 1,
          str_Enable_Speed_Boost_Streamers),
      EnableSpeedBoostScreenBlurItem(1, &cPowerUpFXToggles::m_EnableSpeedBoostScreenBlur, 0, 1,
          str_Enable_Speed_Boost_Screen_Blur),
      SpeedBoostScreenBlurMaxPercentItem(2, &cPowerUpFXToggles::m_SpeedBoostScreenBlurMaxPercent, 0.0f, 1.0f,
          str_Max_Screen_Blur_Percent),
      SpeedBoostScreenBlurIncreaseRateItem(3, &cPowerUpFXToggles::m_SpeedBoostScreenBlurIncreaseRate, 0.0f, 60.0f,
          str_Screen_Blur_Transition_On_Rate),
      SpeedBoostScreenBlurDecreaseRateItem(4, &cPowerUpFXToggles::m_SpeedBoostScreenBlurDecreaseRate, 0.0f, 60.0f,
          str_Screen_Blur_Transition_Off_Rate),
      SpeedBoostMinSpeedItem(5, &cPowerUpFXToggles::m_SpeedBoostMinSpeed, 0.0f, 120.0f,
          str_Screen_Blur_is_not_active_at_this_speed),
      SpeedBoostMaxSpeedItem(6, &cPowerUpFXToggles::m_SpeedBoostMaxSpeed, 0.0f, 120.0f,
          str_Screen_Blur_is_full_at_this_speed),
      MinSpeedBoostTimeBeforeBlurItem(7, &cPowerUpFXToggles::m_MinSpeedBoostTimeBeforeBlur, 0, 100,
          str_Speed_Boost_Time_before_Blur),
      TestTrickBoostItem(8, &cPowerUpFXToggles::m_TestTrickBoost, 0, 1, str_Test_Trick_Boost),
      EnableSpeedBoostFXItem(9, &cPowerUpFXToggles::m_EnableSpeedBoostFX, 0, 1, str_Enable_SpeedBoostFX),
      UberStateTestItem(10, &cPowerUpFXToggles::m_UberStateTest, 0, 1, str_Uber_State_Test),
      SuperUberStateTestItem(11, &cPowerUpFXToggles::m_SuperUberStateTest, 0, 1, str_Super_Uber_State_Test),
      TestSpeedBoostRibbonItem(0xc, &cPowerUpFXToggles::m_TestSpeedBoostRibbon, 0, 1, str_Test_Speed_Boost_Ribbon),
      TestRedRibbonItem(13, &cPowerUpFXToggles::m_TestRedRibbon, 0, 1, str_Test_Red_Ribbon),
      TestOrangeRibbonItem(0xe, &cPowerUpFXToggles::m_TestOrangeRibbon, 0, 1, str_Test_Orange_Ribbon)
{
    addItem(&TitleItem, -1);
    addItem(&SpaceItem, -1);
    addItem(&EnableSpeedBoostStreamersItem, -1);
    addItem(&EnableSpeedBoostScreenBlurItem, -1);
    addItem(&SpeedBoostScreenBlurMaxPercentItem, -1);
    addItem(&SpeedBoostScreenBlurIncreaseRateItem, -1);
    addItem(&SpeedBoostScreenBlurDecreaseRateItem, -1);
    addItem(&SpeedBoostMinSpeedItem, -1);
    addItem(&SpeedBoostMaxSpeedItem, -1);
    addItem(&MinSpeedBoostTimeBeforeBlurItem, -1);
    addItem(&TestTrickBoostItem, -1);
    addItem(&EnableSpeedBoostFXItem, -1);
    addItem(&UberStateTestItem, -1);
    addItem(&SuperUberStateTestItem, -1);
    addItem(&TestSpeedBoostRibbonItem, -1);
    addItem(&TestRedRibbonItem, -1);
    addItem(&TestOrangeRibbonItem, -1);
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cSnowfallTogglesMenu_cSnowfallTogglesMenu);
#ifdef SKIP_ASM
extern char str_Snowfall_Toggles[];
extern char str_Enable_Test_Values[];
extern char str_Test_Snowfall_Intensity[];
extern char str_Test_Snowfall_Wind[];
extern char str_Test_Snowflake_Size[];
extern char str_Test_Wind_Rotation[];
extern char str_Test_Snow_Flurries[];
extern char str_Snow_Gravity_Multiplier[];
extern char str_Snow_Fluff_Intensity[];
extern char str_Snow_Fluff_Wind_Intensity[];
extern char str_Snow_Flake_Colour[];
extern char str_Snow_Fluff_Colour[];
extern char str_Test_Additive_Snowfall[];
extern char cSnowfallToggles_m_SnowFlakeColour[];
extern char cSnowfallToggles_m_SnowFluffColour[];
extern int cSnowfallToggles_m_TestAdditive;

/**
 * Builds the "Snowfall Toggles" debug menu: a title, a spacer and 10 test values for snowfall intensity,
 * wind, flake size, flurries, gravity and fluff.
 */
cSnowfallTogglesMenu::cSnowfallTogglesMenu()
    : TitleItem(str_Snowfall_Toggles), SpaceItem(40),
      EnableTestItem(0, &cSnowfallToggles::m_EnableTest, 0, 1, str_Enable_Test_Values),
      TestSnowIntensityItem(1, &cSnowfallToggles::m_TestSnowIntensity, 0.0f, 4.0f, str_Test_Snowfall_Intensity),
      TestWindIntensityItem(2, &cSnowfallToggles::m_TestWindIntensity, 0.0f, 100.0f, str_Test_Snowfall_Wind),
      TestFlakeSizeItem(3, &cSnowfallToggles::m_TestFlakeSize, 0.1f, 10.0f, str_Test_Snowflake_Size),
      TestWindRotationItem(4, &cSnowfallToggles::m_TestWindRotation, 0.0f, 360.0f, str_Test_Wind_Rotation),
      TestSnowFlurriesItem(5, &cSnowfallToggles::m_TestSnowFlurries, 0.0f, 1.0f, str_Test_Snow_Flurries),
      SnowGravityMultiplierItem(6, &cSnowfallToggles::m_SnowGravityMultiplier, -2.0f, 5.0f,
                                str_Snow_Gravity_Multiplier),
      SnowFluffItensityItem(7, &cSnowfallToggles::m_SnowFluffItensity, 0.0f, 1.0f, str_Snow_Fluff_Intensity),
      SnowFluffWindIntensityItem(8, &cSnowfallToggles::m_SnowFluffWindIntensity, 0.0f, 100.0f,
          str_Snow_Fluff_Wind_Intensity),
      SnowFlakeColourItem(9, str_Snow_Flake_Colour, (tARGB*)cSnowfallToggles_m_SnowFlakeColour),
      SnowFluffColourItem(10, str_Snow_Fluff_Colour, (tARGB*)cSnowfallToggles_m_SnowFluffColour),
      TestAdditiveItem(11, &cSnowfallToggles_m_TestAdditive, 0, 1, str_Test_Additive_Snowfall)
{
    addItem(&TitleItem, -1);
    addItem(&SpaceItem, -1);
    addItem(&EnableTestItem, -1);
    addItem(&TestSnowIntensityItem, -1);
    addItem(&TestWindIntensityItem, -1);
    addItem(&TestFlakeSizeItem, -1);
    addItem(&TestWindRotationItem, -1);
    addItem(&TestSnowFlurriesItem, -1);
    addItem(&SnowGravityMultiplierItem, -1);
    addItem(&SnowFluffItensityItem, -1);
    addItem(&SnowFluffWindIntensityItem, -1);
    addItem(&SnowFlakeColourItem, -1);
    addItem(&SnowFluffColourItem, -1);
    addItem(&TestAdditiveItem, -1);
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cSplashTogglesMenu_cSplashTogglesMenu);
#ifdef SKIP_ASM
extern char str_Camera_Splash_Menu[];
extern char str_Max_Drops[];
extern char str_Max_Crystals[];
extern char str_Percentage_Ice_Crystals[];
extern char str_Percentage_Ice_Crystal_Spawn[];
extern char str_Ice_Crystal_Minimum_in_Group[];
extern char str_Ice_Crystal_Maximum_in_Group[];
extern char str_Max_Spawn_Per_Crystal[];
extern char str_Farthest_Impact_Distance[];
extern char str_Lowest_Impact_Intensity[];
extern char str_Lowest_Snowfall_For_Impacts[];
extern char str_Impact_Multiplier[];
extern char str_Lowest_Snowfall_Amount[];
extern char str_Snowfall_Multiplier[];
extern char str_Min_Velocity_For_Pushoff[];
extern char str_Drop_Min_Life_Span[];
extern char str_Drop_Max_Life_Span[];
extern char str_Drop_Min_Size[];
extern char str_Drop_Max_Size[];
extern char str_Drop_Max_Width_Height_Difference[];
extern char str_Drop_Min_Velocity_Jiggle_X[];
extern char str_Drop_Max_Velocity_Jiggle_X[];
extern char str_Drop_Min_Velocity_Jiggle_Y[];
extern char str_Drop_Max_Velocity_Jiggle_Y[];
extern char str_Drop_Min_Size_Growth[];
extern char str_Drop_Max_Size_Growth[];
extern char str_Drop_Min_Push_Off_Speed[];
extern char str_Drop_Max_Push_Off_Speed[];
extern char str_Drop_Maximum_Velocity[];
extern char str_Drop_Min_Velocity_Usage[];
extern char str_Drop_Max_Velocity_Usage[];
extern char str_Crystal_Max_Rotation_Overall_Change[];
extern char str_Drop_Tint_Min[];
extern char str_Drop_Tint_Max[];
extern char str_Crystal_Group_Spacing_X[];
extern char str_Crystal_Group_Spacing_Y[];
extern char str_Crystal_Min_Life_Span[];
extern char str_Crystal_Max_Life_Span[];
extern char str_Crystal_Min_Size[];
extern char str_Crystal_Max_Size[];
extern char str_Crystal_Max_Width_Height_Difference[];
extern char str_Crystal_Min_Velocity_Jiggle_X[];
extern char str_Crystal_Max_Velocity_Jiggle_X[];
extern char str_Crystal_Min_Velocity_Jiggle_Y[];
extern char str_Crystal_Max_Velocity_Jiggle_Y[];
extern char str_Crsytal_Min_Time_In_One_Jiggle_Direction[];
extern char str_Crsytal_Max_Time_In_One_Jiggle_Direction[];
extern char str_Crystal_Min_Size_Growth[];
extern char str_Crystal_Max_Size_Growth[];
extern char str_Crystal_Min_Push_Off_Speed[];
extern char str_Crystal_Max_Push_Off_Speed[];
extern char str_Crystal_Maximum_Velocity[];
extern char str_Crystal_Tint_Min[];
extern char str_Crystal_Tint_Max[];
extern char str_Render[];

/**
 * Builds the "Camera Splash Menu" debug menu: a title, a spacer and 52 items for snow drops and ice crystals
 * hitting the camera: counts, spawn chances, impact limits, life spans, sizes, jiggle, push-off and velocity
 * ranges.
 */
cSplashTogglesMenu::cSplashTogglesMenu()
    : TitleItem(str_Camera_Splash_Menu), SpaceItem(40), EnableItem(0, &cSplashToggles::m_Enable, 0, 1, str_Enable),
      RenderItem(1, &cSplashToggles::m_Render, 0, 1, str_Render),
      NumDropsItem(2, &cSplashToggles::m_NumDrops, 1, 0x1e, str_Max_Drops),
      NumIceCrystalsItem(3, &cSplashToggles::m_NumIceCrystals, 1, 0x1e, str_Max_Crystals),
      PercentageIceCrystalItem(4, &cSplashToggles::m_PercentageIceCrystal, 0.0f, 1.0f, str_Percentage_Ice_Crystals),
      PercentageIceCrystalSpawnChanceItem(5, &cSplashToggles::m_PercentageIceCrystalSpawnChance, 0.0f, 1.0f,
          str_Percentage_Ice_Crystal_Spawn),
      IceCrystalMinGroupingItem(6, &cSplashToggles::m_IceCrystalMinGrouping, 1, 10, str_Ice_Crystal_Minimum_in_Group),
      IceCrystalMaxGroupingItem(7, &cSplashToggles::m_IceCrystalMaxGrouping, 1, 10, str_Ice_Crystal_Maximum_in_Group),
      MaxSpawnPerCrystalItem(8, &cSplashToggles::m_MaxSpawnPerCrystal, 1, 10, str_Max_Spawn_Per_Crystal),
      FarthestImpactDistanceItem(9, &cSplashToggles::m_FarthestImpactDistance, 0.0f, 2000.0f,
          str_Farthest_Impact_Distance),
      LowestImpactItensityItem(10, &cSplashToggles::m_LowestImpactItensity, 0.0f, 120.0f, str_Lowest_Impact_Intensity),
      MinimumSnowfallForImpactsItem(11, &cSplashToggles::m_MinimumSnowfallForImpacts, 0.0f, 10.0f,
          str_Lowest_Snowfall_For_Impacts),
      ImpactMultiplierItem(0xc, &cSplashToggles::m_ImpactMultiplier, 0.0f, 10.0f, str_Impact_Multiplier),
      LowestSnowfallAmountItem(13, &cSplashToggles::m_LowestSnowfallAmount, 0.0f, 10.0f, str_Lowest_Snowfall_Amount),
      SnowfallMultiplierItem(0xe, &cSplashToggles::m_SnowfallMultiplier, 0.0f, 10.0f, str_Snowfall_Multiplier),
      MinVelocityForPushoffItem(0xf, &cSplashToggles::m_MinVelocityForPushoff, 0.0f, 10.0f,
          str_Min_Velocity_For_Pushoff),
      DropMinLifeSpanItem(0x10, &cSplashToggles::m_DropMinLifeSpan, 0.0f, 100.0f, str_Drop_Min_Life_Span),
      DropMaxLifeSpanItem(17, &cSplashToggles::m_DropMaxLifeSpan, 0.0f, 100.0f, str_Drop_Max_Life_Span),
      DropMinSizeItem(18, &cSplashToggles::m_DropMinSize, 0.0f, 40.0f, str_Drop_Min_Size),
      DropMaxSizeItem(19, &cSplashToggles::m_DropMaxSize, 0.0f, 40.0f, str_Drop_Max_Size),
      DropMaxWidthHeightDifferenceItem(20, &cSplashToggles::m_DropMaxWidthHeightDifference, 0.0f, 10.0f,
          str_Drop_Max_Width_Height_Difference),
      DropMinVelocityJiggleXItem(21, &cSplashToggles::m_DropMinVelocityJiggleX, -10.0f, 10.0f,
          str_Drop_Min_Velocity_Jiggle_X),
      DropMaxVelocityJiggleXItem(22, &cSplashToggles::m_DropMaxVelocityJiggleX, -10.0f, 10.0f,
          str_Drop_Max_Velocity_Jiggle_X),
      DropMinVelocityJiggleYItem(23, &cSplashToggles::m_DropMinVelocityJiggleY, -10.0f, 10.0f,
          str_Drop_Min_Velocity_Jiggle_Y),
      DropMaxVelocityJiggleYItem(0x18, &cSplashToggles::m_DropMaxVelocityJiggleY, -10.0f, 10.0f,
          str_Drop_Max_Velocity_Jiggle_Y),
      DropMinSizeGrowthItem(25, &cSplashToggles::m_DropMinSizeGrowth, -10.0f, 10.0f, str_Drop_Min_Size_Growth),
      DropMaxSizeGrowthItem(26, &cSplashToggles::m_DropMaxSizeGrowth, -10.0f, 10.0f, str_Drop_Max_Size_Growth),
      DropMinPushOffSpeedItem(27, &cSplashToggles::m_DropMinPushOffSpeed, 0.0f, 10.0f, str_Drop_Min_Push_Off_Speed),
      DropMaxPushOffSpeedItem(0x1c, &cSplashToggles::m_DropMaxPushOffSpeed, 0.0f, 10.0f, str_Drop_Max_Push_Off_Speed),
      DropMaxVelocityItem(29, &cSplashToggles::m_DropMaxVelocity, 0.0f, 100.0f, str_Drop_Maximum_Velocity),
      DropMinVelocityUsageItem(0x1e, &cSplashToggles::m_DropMinVelocityUsage, 0.0f, 10.0f, str_Drop_Min_Velocity_Usage),
      DropMaxVelocityUsageItem(0x1f, &cSplashToggles::m_DropMaxVelocityUsage, 0.0f, 10.0f, str_Drop_Max_Velocity_Usage),
      DropMaxRotationChangeItem(0x20, &cSplashToggles::m_DropMaxRotationChange, 0.0f, 720.0f,
          str_Crystal_Max_Rotation_Overall_Change),
      DropTintMinItem(
              33, str_Drop_Tint_Min, (tARGB*)cSplashToggles::m_DropTintMin), DropTintMaxItem(34, str_Drop_Tint_Max,
          (tARGB*)cSplashToggles::m_DropTintMax),
      CrystalGroupSpacingXItem(35, &cSplashToggles::m_CrystalGroupSpacingX, 0.0f, 100.0f, str_Crystal_Group_Spacing_X),
      CrystalGroupSpacingYItem(36, &cSplashToggles::m_CrystalGroupSpacingY, 0.0f, 100.0f, str_Crystal_Group_Spacing_Y),
      CrystalMinLifeSpanItem(37, &cSplashToggles::m_CrystalMinLifeSpan, 0.0f, 100.0f, str_Crystal_Min_Life_Span),
      CrystalMaxLifeSpanItem(38, &cSplashToggles::m_CrystalMaxLifeSpan, 0.0f, 100.0f, str_Crystal_Max_Life_Span),
      CrystalMinSizeItem(39, &cSplashToggles::m_CrystalMinSize, 0.0f, 40.0f, str_Crystal_Min_Size),
      CrystalMaxSizeItem(40, &cSplashToggles::m_CrystalMaxSize, 0.0f, 40.0f, str_Crystal_Max_Size),
      CrystalMaxWidthHeightDifferenceItem(41, &cSplashToggles::m_CrystalMaxWidthHeightDifference, 0.0f, 10.0f,
          str_Crystal_Max_Width_Height_Difference),
      CrystalMinVelocityJiggleXItem(42, &cSplashToggles::m_CrystalMinVelocityJiggleX, -10.0f, 10.0f,
          str_Crystal_Min_Velocity_Jiggle_X),
      CrystalMaxVelocityJiggleXItem(43, &cSplashToggles::m_CrystalMaxVelocityJiggleX, -10.0f, 10.0f,
          str_Crystal_Max_Velocity_Jiggle_X),
      CrystalMinVelocityJiggleYItem(44, &cSplashToggles::m_CrystalMinVelocityJiggleY, -10.0f, 10.0f,
          str_Crystal_Min_Velocity_Jiggle_Y),
      CrystalMaxVelocityJiggleYItem(45, &cSplashToggles::m_CrystalMaxVelocityJiggleY, -10.0f, 10.0f,
          str_Crystal_Max_Velocity_Jiggle_Y),
      CrystalMinJiggleTimeItem(46, &cSplashToggles::m_CrystalMinJiggleTime, 0.0f, 10.0f,
          str_Crsytal_Min_Time_In_One_Jiggle_Direction),
      CrystalMaxJiggleTimeItem(47, &cSplashToggles::m_CrystalMaxJiggleTime, 0.0f, 10.0f,
          str_Crsytal_Max_Time_In_One_Jiggle_Direction),
      CrystalMinSizeGrowthItem(0x30, &cSplashToggles::m_CrystalMinSizeGrowth, -10.0f, 10.0f,
          str_Crystal_Min_Size_Growth),
      CrystalMaxSizeGrowthItem(49, &cSplashToggles::m_CrystalMaxSizeGrowth, -10.0f, 10.0f, str_Crystal_Max_Size_Growth),
      CrystalMinPushOffSpeedItem(50, &cSplashToggles::m_CrystalMinPushOffSpeed, 0.0f, 10.0f,
          str_Crystal_Min_Push_Off_Speed),
      CrystalMaxPushOffSpeedItem(51, &cSplashToggles::m_CrystalMaxPushOffSpeed, 0.0f, 10.0f,
          str_Crystal_Max_Push_Off_Speed),
      CrystalMaxVelocityItem(52, &cSplashToggles::m_CrystalMaxVelocity, 0.0f, 100.0f, str_Crystal_Maximum_Velocity),
      CrystalMaxRotationChangeItem(53, &cSplashToggles::m_CrystalMaxRotationChange, 0.0f, 720.0f,
          str_Crystal_Max_Rotation_Overall_Change),
      CrystalTintMinItem(54, str_Crystal_Tint_Min, (tARGB*)cSplashToggles::m_CrystalTintMin),
      CrystalTintMaxItem(55, str_Crystal_Tint_Max, (tARGB*)cSplashToggles::m_CrystalTintMax)
{
    addItem(&TitleItem, -1);
    addItem(&SpaceItem, -1);
    addItem(&EnableItem, -1);
    addItem(&RenderItem, -1);
    addItem(&NumDropsItem, -1);
    addItem(&NumIceCrystalsItem, -1);
    addItem(&PercentageIceCrystalItem, -1);
    addItem(&PercentageIceCrystalSpawnChanceItem, -1);
    addItem(&IceCrystalMinGroupingItem, -1);
    addItem(&IceCrystalMaxGroupingItem, -1);
    addItem(&MaxSpawnPerCrystalItem, -1);
    addItem(&FarthestImpactDistanceItem, -1);
    addItem(&LowestImpactItensityItem, -1);
    addItem(&MinimumSnowfallForImpactsItem, -1);
    addItem(&ImpactMultiplierItem, -1);
    addItem(&LowestSnowfallAmountItem, -1);
    addItem(&SnowfallMultiplierItem, -1);
    addItem(&MinVelocityForPushoffItem, -1);
    addItem(&DropMinLifeSpanItem, -1);
    addItem(&DropMaxLifeSpanItem, -1);
    addItem(&DropMinSizeItem, -1);
    addItem(&DropMaxSizeItem, -1);
    addItem(&DropMaxWidthHeightDifferenceItem, -1);
    addItem(&DropMinVelocityJiggleXItem, -1);
    addItem(&DropMaxVelocityJiggleXItem, -1);
    addItem(&DropMinVelocityJiggleYItem, -1);
    addItem(&DropMaxVelocityJiggleYItem, -1);
    addItem(&DropMinSizeGrowthItem, -1);
    addItem(&DropMaxSizeGrowthItem, -1);
    addItem(&DropMinPushOffSpeedItem, -1);
    addItem(&DropMaxPushOffSpeedItem, -1);
    addItem(&DropMaxVelocityItem, -1);
    addItem(&DropMinVelocityUsageItem, -1);
    addItem(&DropMaxVelocityUsageItem, -1);
    addItem(&DropMaxRotationChangeItem, -1);
    addItem(&DropTintMinItem, -1);
    addItem(&DropTintMaxItem, -1);
    addItem(&CrystalGroupSpacingXItem, -1);
    addItem(&CrystalGroupSpacingYItem, -1);
    addItem(&CrystalMinLifeSpanItem, -1);
    addItem(&CrystalMaxLifeSpanItem, -1);
    addItem(&CrystalMinSizeItem, -1);
    addItem(&CrystalMaxSizeItem, -1);
    addItem(&CrystalMaxWidthHeightDifferenceItem, -1);
    addItem(&CrystalMinVelocityJiggleXItem, -1);
    addItem(&CrystalMaxVelocityJiggleXItem, -1);
    addItem(&CrystalMinVelocityJiggleYItem, -1);
    addItem(&CrystalMaxVelocityJiggleYItem, -1);
    addItem(&CrystalMinJiggleTimeItem, -1);
    addItem(&CrystalMaxJiggleTimeItem, -1);
    addItem(&CrystalMinSizeGrowthItem, -1);
    addItem(&CrystalMaxSizeGrowthItem, -1);
    addItem(&CrystalMinPushOffSpeedItem, -1);
    addItem(&CrystalMaxPushOffSpeedItem, -1);
    addItem(&CrystalMaxVelocityItem, -1);
    addItem(&CrystalMaxRotationChangeItem, -1);
    addItem(&CrystalTintMinItem, -1);
    addItem(&CrystalTintMaxItem, -1);
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cTubeMenu_cTubeMenu);
#ifdef SKIP_ASM
extern char str_Tube_Menu[];
extern char str_Scale_Width[];
extern char str_Scale_Height[];
extern char str_R_b[];
extern char str_G[];
extern char str_B_b[];

/**
 * Builds the "Tube Menu" debug menu: a title, a spacer and 6 items: enable, width and height scales and the
 * R, G and B colour.
 */
cTubeMenu::cTubeMenu()
    : TitleItem(str_Tube_Menu), SpaceItem(40), EnableItem(0, &cTube::m_Enable, 0, 1, str_Enable),
      ScaleWidthItem(1, &cTube::m_ScaleWidth, 0.0f, 1000.0f, str_Scale_Width),
      ScaleHeightItem(2, &cTube::m_ScaleHeight, 0.0f, 1000.0f, str_Scale_Height),
      RItem(3, &cTube::m_R, 0, 0xFF, str_R_b), GItem(4, &cTube::m_G, 0, 0xFF, str_G),
      BItem(5, &cTube::m_B, 0, 0xFF, str_B_b)
{
    addItem(&TitleItem, -1);
    addItem(&SpaceItem, -1);
    addItem(&EnableItem, -1);
    addItem(&ScaleWidthItem, -1);
    addItem(&ScaleHeightItem, -1);
    addItem(&RItem, -1);
    addItem(&GItem, -1);
    addItem(&BItem, -1);
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cPathArrowMenu_cPathArrowMenu);
#ifdef SKIP_ASM
extern char str_PathArrow_Menu[];
extern char str_Forward_Width[];
extern char str_Middle_Width[];
extern char str_Rear_Width[];
extern char str_Forward_Length[];
extern char str_Rear_Length[];
extern char str_Move_Speed[];
extern char str_Draw_Speed[];
extern char str_Distance[];
extern char str_Max_Tick[];
extern char str_Height[];
extern char str_A[];
extern char str_Path_Id[];

/**
 * Builds the "PathArrow Menu" debug menu: a title, a spacer and 16 items for the path arrow: enable, widths,
 * lengths, height, RGBA colour, speeds, distance, path ID and maximum tick.
 */
cPathArrowMenu::cPathArrowMenu()
    : TitleItem(str_PathArrow_Menu), SpaceItem(40), EnableItem(0, &cPathArrow::m_Enable, 0, 1, str_Enable),
      ScaleForwardWidthItem(1, &cPathArrow::m_ScaleForwardWidth, 0.0f, 1000.0f, str_Forward_Width),
      ScaleMiddleWidthItem(2, &cPathArrow::m_ScaleMiddleWidth, 0.0f, 1000.0f, str_Middle_Width),
      ScaleRearWidthItem(3, &cPathArrow::m_ScaleRearWidth, 0.0f, 1000.0f, str_Rear_Width),
      ScaleFowardLengthItem(4, &cPathArrow::m_ScaleFowardLength, 0.0f, 1000.0f, str_Forward_Length),
      ScaleRearLengthItem(5, &cPathArrow::m_ScaleRearLength, 0.0f, 1000.0f, str_Rear_Length),
      ScaleHeightItem(6, &cPathArrow::m_ScaleHeight, 0.0f, 1000.0f, str_Height),
      RItem(7, &cPathArrow::m_R, 0, 0xff, str_R_b), GItem(8, &cPathArrow::m_G, 0, 0xff, str_G),
      BItem(9, &cPathArrow::m_B, 0, 0xff, str_B_b), AItem(10, &cPathArrow::m_A, 0, 0xff, str_A),
      MoveSpeedItem(11, &cPathArrow::m_MoveSpeed, 0.0f, 1000.0f, str_Move_Speed),
      DrawSpeedItem(0xc, &cPathArrow::m_DrawSpeed, 0.0f, 1000.0f, str_Draw_Speed),
      DistanceItem(13, &cPathArrow::m_Distance, 50.0f, 1000.0f, str_Distance),
      PathIdItem(0xe, &cPathArrow::m_PathId, 0, 1000, str_Path_Id),
      MaxTickItem(0xf, &cPathArrow::m_MaxTick, 1, 18000, str_Max_Tick)
{
    addItem(&TitleItem, -1);
    addItem(&SpaceItem, -1);
    addItem(&EnableItem, -1);
    addItem(&ScaleForwardWidthItem, -1);
    addItem(&ScaleMiddleWidthItem, -1);
    addItem(&ScaleRearWidthItem, -1);
    addItem(&ScaleFowardLengthItem, -1);
    addItem(&ScaleRearLengthItem, -1);
    addItem(&ScaleHeightItem, -1);
    addItem(&RItem, -1);
    addItem(&GItem, -1);
    addItem(&BItem, -1);
    addItem(&AItem, -1);
    addItem(&MoveSpeedItem, -1);
    addItem(&DrawSpeedItem, -1);
    addItem(&DistanceItem, -1);
    addItem(&PathIdItem, -1);
    addItem(&MaxTickItem, -1);
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cVisualEffectsMainMenu_cVisualEffectsMainMenu);
#ifdef SKIP_ASM
extern char str_Visual_Effects_Main_Menu[];
extern char str_Render_Toggles[];
extern char str_Visual_Effects_Test[];
extern char str_Light_Glow[];
extern char str_Depth_Fog[];
extern char str_Height_Fog[];
extern char str_Detail_System[];
extern char str_Screen_Tint[];
extern char str_Snow_Surface[];
extern char str_Board_Trail[];
extern char str_Power_Up_Effects_Toggles[];
extern char str_Snowfall_Test_Effects[];
extern char str_Camera_Snow_Splash_Effects[];
extern char str_Tube_Effects[];
extern char str_Path_Arrow_Effects[];
extern char str_Plants[];
extern char str_Shadow_b[];
extern char str_Flags[];

/**
 * Builds the "Visual Effects Main Menu" debug menu: one submenu entry for each of the 17 visual effects
 * menus.
 */
cVisualEffectsMainMenu::cVisualEffectsMainMenu()
    : TitleItem(str_Visual_Effects_Main_Menu), SpaceItem(40),
      RenderTogglesItem((cMenu*)__RenderTogglesMenu, str_Render_Toggles),
      VisualEffectsTestItem((cMenu*)__VisualEffectsTestMenu, str_Visual_Effects_Test),
      LightGlowItem((cMenu*)__LightGlowMenu, str_Light_Glow), PlantsItem((cMenu*)__PlantsMenu, str_Plants),
      DepthFogItem((cMenu*)__DepthFogMenu, str_Depth_Fog), HeightFogItem((cMenu*)__HeightFogMenu, str_Height_Fog),
      DetailSystemItem((cMenu*)__DetailSystemMenu, str_Detail_System),
      ScreenTintItem((cMenu*)__ScreenTintMenu, str_Screen_Tint), ShadowItem((cMenu*)__ShadowMenu, str_Shadow_b),
      SnowSurfaceItem((cMenu*)__SnowSurfaceMenu, str_Snow_Surface),
      BoardTrailItem((cMenu*)__BoardTrailMenu, str_Board_Trail), FlagsItem((cMenu*)__FlagsMenu, str_Flags),
      PowerUpFXTogglesItem((cMenu*)__PowerUpFXTogglesMenu, str_Power_Up_Effects_Toggles),
      SnowfallTogglesItem((cMenu*)__SnowfallTogglesMenu, str_Snowfall_Test_Effects),
      SplashTogglesItem((cMenu*)__SplashTogglesMenu, str_Camera_Snow_Splash_Effects),
      TubeItem((cMenu*)__TubeMenu, str_Tube_Effects), PathArrowItem((cMenu*)__PathArrowMenu, str_Path_Arrow_Effects)
{
    addItem(&RenderTogglesItem, -1);
    addItem(&VisualEffectsTestItem, -1);
    addItem(&LightGlowItem, -1);
    addItem(&PlantsItem, -1);
    addItem(&DepthFogItem, -1);
    addItem(&HeightFogItem, -1);
    addItem(&DetailSystemItem, -1);
    addItem(&ScreenTintItem, -1);
    addItem(&ShadowItem, -1);
    addItem(&SnowSurfaceItem, -1);
    addItem(&BoardTrailItem, -1);
    addItem(&FlagsItem, -1);
    addItem(&PowerUpFXTogglesItem, -1);
    addItem(&SnowfallTogglesItem, -1);
    addItem(&SplashTogglesItem, -1);
    addItem(&TubeItem, -1);
    addItem(&PathArrowItem, -1);
}
#endif


//100%
INCLUDE_ASM("main/debugmenu", cVisualEffectsMainMenu_onGainFocus__FPv);
#ifdef SKIP_ASM
/**
 * Gives the "Visual Effects Main Menu" debug menu focus: the base cMenu::onGainFocus with @p menuSys.
 *
 * @param menuSys  the menu system taking this menu
 */
void cVisualEffectsMainMenu::onGainFocus(cMenuSys* menuSys)
{
    cMenu::onGainFocus(menuSys);
}
#endif


//100%
INCLUDE_ASM("main/debugmenu", cVisualEffectsMainMenu_onLoseFocus__FPv);
#ifdef SKIP_ASM
/**
 * Takes focus away from the "Visual Effects Main Menu" debug menu: the base cMenu::onLoseFocus.
 */
void cVisualEffectsMainMenu::onLoseFocus()
{
    cMenu::onLoseFocus();
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", func_0024D6D0);
#ifdef SKIP_ASM
/**
 * Does nothing and returns its first argument: an empty variadic function.
 *
 * It only spills the remaining integer argument registers and the float argument registers to its frame (the variadic
 * prologue) before returning.
 *
 * @return @p self
 */
extern "C" void* func_0024D6D0(void* self, ...)
{
    return self;
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cRenderTogglesMenu__cRenderTogglesMenu);
#ifdef SKIP_ASM
extern "C" void cMenuItem__cMenuItem(void* p, int flags) __asm__("_$_9cMenuItem");
extern "C" void cMenu__cMenu(void* self, int flags) __asm__("_$_5cMenu");

/**
 * Destroys the "Render Toggles Menu" debug menu: its 49 embedded menu items in reverse order, then the cMenu
 * base.
 *
 * Each item goes through the base cMenuItem destructor with flags 2, which only resets the item's vtable;
 * cMenu__cMenu() then frees the object when bit 0 of @p flags is set.
 *
 * The "Visual Effects Main Menu" lists it as "Render Toggles". __sti__visualeffectsmenu_cpp calls it with flags
 * 2 to destroy the static instance at exit.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cRenderTogglesMenu__cRenderTogglesMenu(cRenderTogglesMenu* self, int flags)
{
    cMenuItem__cMenuItem(&self->ShowSurfaceTypesItem, 2);
    cMenuItem__cMenuItem(&self->ProfileIndividualFXItem, 2);
    cMenuItem__cMenuItem(&self->DebugGameModeInfoItem, 2);
    cMenuItem__cMenuItem(&self->DebugNISMemInfoItem, 2);
    cMenuItem__cMenuItem(&self->DebugInfoItem, 2);
    cMenuItem__cMenuItem(&self->Prog2wItem, 2);
    cMenuItem__cMenuItem(&self->Prog2zItem, 2);
    cMenuItem__cMenuItem(&self->Prog2yItem, 2);
    cMenuItem__cMenuItem(&self->Prog2xItem, 2);
    cMenuItem__cMenuItem(&self->TempIntItem, 2);
    cMenuItem__cMenuItem(&self->SoftwareDynamicParticleSystemsItem, 2);
    cMenuItem__cMenuItem(&self->TestSurfaceTypesItem, 2);
    cMenuItem__cMenuItem(&self->ParticleSizeScaleItem, 2);
    cMenuItem__cMenuItem(&self->TestTunnelItem, 2);
    cMenuItem__cMenuItem(&self->DisableHUDItem, 2);
    cMenuItem__cMenuItem(&self->UseReflectionVectorItem, 2);
    cMenuItem__cMenuItem(&self->DisableBoundingBoxesItem, 2);
    cMenuItem__cMenuItem(&self->DisableAIVisualFXItem, 2);
    cMenuItem__cMenuItem(&self->DisableCharacterSpecularItem, 2);
    cMenuItem__cMenuItem(&self->DisableSkyBoxItem, 2);
    cMenuItem__cMenuItem(&self->DisableBoardWakeItem, 2);
    cMenuItem__cMenuItem(&self->DisableSnowFallItem, 2);
    cMenuItem__cMenuItem(&self->DisableVisibilityRectsItem, 2);
    cMenuItem__cMenuItem(&self->DisableAIBoardTrailItem, 2);
    cMenuItem__cMenuItem(&self->DisableBoardTrailItem, 2);
    cMenuItem__cMenuItem(&self->DisableShadowsItem, 2);
    cMenuItem__cMenuItem(&self->DisablePlayerStripsItem, 2);
    cMenuItem__cMenuItem(&self->DisableTextureRectsItem, 2);
    cMenuItem__cMenuItem(&self->Disable3DSpritesItem, 2);
    cMenuItem__cMenuItem(&self->DisableSpritesItem, 2);
    cMenuItem__cMenuItem(&self->DisableDynamicColourEmittersItem, 2);
    cMenuItem__cMenuItem(&self->DisableDynamicEmittersItem, 2);
    cMenuItem__cMenuItem(&self->DisableStaticEmittersItem, 2);
    cMenuItem__cMenuItem(&self->DisableMeshReflectionItem, 2);
    cMenuItem__cMenuItem(&self->DisableMeshesItem, 2);
    cMenuItem__cMenuItem(&self->DisableTransformStripsItem, 2);
    cMenuItem__cMenuItem(&self->DisableTriStripsItem, 2);
    cMenuItem__cMenuItem(&self->DisableLineStripsItem, 2);
    cMenuItem__cMenuItem(&self->DisableSparklesItem, 2);
    cMenuItem__cMenuItem(&self->DisablePatchShadowItem, 2);
    cMenuItem__cMenuItem(&self->DisablePatchReflectionItem, 2);
    cMenuItem__cMenuItem(&self->DisablePatchesItem, 2);
    cMenuItem__cMenuItem(&self->UseSmallTexture1Item, 2);
    cMenuItem__cMenuItem(&self->UseSmallTexture0Item, 2);
    cMenuItem__cMenuItem(&self->ResetStatsItem, 2);
    cMenuItem__cMenuItem(&self->DisplayRenderStatsItem, 2);
    cMenuItem__cMenuItem(&self->AIUpdatesPerRenderItem, 2);
    cMenuItem__cMenuItem(&self->SpaceItem, 2);
    cMenuItem__cMenuItem(&self->TitleItem, 2);
    cMenu__cMenu(self, flags);
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cVisualEffectsTestMenu__cVisualEffectsTestMenu);
#ifdef SKIP_ASM
/**
 * Destroys the "Visual Effects Test Menu" debug menu: its 19 embedded menu items in reverse order, then the
 * cMenu base.
 *
 * Each item goes through the base cMenuItem destructor with flags 2, which only resets the item's vtable;
 * cMenu__cMenu() then frees the object when bit 0 of @p flags is set.
 *
 * The "Visual Effects Main Menu" lists it as "Visual Effects Test". __sti__visualeffectsmenu_cpp calls it with
 * flags 2 to destroy the static instance at exit.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cVisualEffectsTestMenu__cVisualEffectsTestMenu(cVisualEffectsTestMenu* self, int flags)
{
    cMenuItem__cMenuItem(&self->LayerIdItem, 2);
    cMenuItem__cMenuItem(&self->EnableItem, 2);
    cMenuItem__cMenuItem(&self->LayerOffsetItem, 2);
    cMenuItem__cMenuItem(&self->BlueItem, 2);
    cMenuItem__cMenuItem(&self->GreenItem, 2);
    cMenuItem__cMenuItem(&self->RedItem, 2);
    cMenuItem__cMenuItem(&self->AlphaItem, 2);
    cMenuItem__cMenuItem(&self->ScaleYItem, 2);
    cMenuItem__cMenuItem(&self->ScaleXItem, 2);
    cMenuItem__cMenuItem(&self->SizeYItem, 2);
    cMenuItem__cMenuItem(&self->SizeXItem, 2);
    cMenuItem__cMenuItem(&self->PositionYItem, 2);
    cMenuItem__cMenuItem(&self->PositionXItem, 2);
    cMenuItem__cMenuItem(&self->CurrElementItem, 2);
    cMenuItem__cMenuItem(&self->HUDPrintItem, 2);
    cMenuItem__cMenuItem(&self->ShowCurrentElementItem, 2);
    cMenuItem__cMenuItem(&self->HUDEnableItem, 2);
    cMenuItem__cMenuItem(&self->SpaceItem, 2);
    cMenuItem__cMenuItem(&self->TitleItem, 2);
    cMenu__cMenu(self, flags);
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cLightGlowMenu__cLightGlowMenu);
#ifdef SKIP_ASM
/**
 * Destroys the "Light Glow Menu" debug menu: its 31 embedded menu items in reverse order, then the cMenu base.
 *
 * Each item goes through the base cMenuItem destructor with flags 2, which only resets the item's vtable;
 * cMenu__cMenu() then frees the object when bit 0 of @p flags is set.
 *
 * The "Visual Effects Main Menu" lists it as "Light Glow". __sti__visualeffectsmenu_cpp calls it with flags 2 to
 * destroy the static instance at exit.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cLightGlowMenu__cLightGlowMenu(cLightGlowMenu* self, int flags)
{
    cMenuItem__cMenuItem(&self->IntensityScaleItem, 2);
    cMenuItem__cMenuItem(&self->IntensityAItem, 2);
    cMenuItem__cMenuItem(&self->IntensityBItem, 2);
    cMenuItem__cMenuItem(&self->IntensityGItem, 2);
    cMenuItem__cMenuItem(&self->IntensityRItem, 2);
    cMenuItem__cMenuItem(&self->ClearAlphaItem, 2);
    cMenuItem__cMenuItem(&self->FadeRateItem, 2);
    cMenuItem__cMenuItem(&self->SizeAmbientItem, 2);
    cMenuItem__cMenuItem(&self->SizeScaleItem, 2);
    cMenuItem__cMenuItem(&self->SizePowerItem, 2);
    cMenuItem__cMenuItem(&self->ColourAmbientItem, 2);
    cMenuItem__cMenuItem(&self->ColourScaleItem, 2);
    cMenuItem__cMenuItem(&self->ColourPowerItem, 2);
    cMenuItem__cMenuItem(&self->CutoffItem, 2);
    cMenuItem__cMenuItem(&self->SizeItem, 2);
    cMenuItem__cMenuItem(&self->PS2ShowTexturesItem, 2);
    cMenuItem__cMenuItem(&self->PS2JitterTexItem, 2);
    cMenuItem__cMenuItem(&self->PS2IntensityTex3Item, 2);
    cMenuItem__cMenuItem(&self->PS2IntensityTex2Item, 2);
    cMenuItem__cMenuItem(&self->PS2IntensityTex1Item, 2);
    cMenuItem__cMenuItem(&self->PS2IntensityTex0Item, 2);
    cMenuItem__cMenuItem(&self->PS2FrameDstScaleItem, 2);
    cMenuItem__cMenuItem(&self->PS2FrameSrcScaleItem, 2);
    cMenuItem__cMenuItem(&self->PS2CopyIntensityItem, 2);
    cMenuItem__cMenuItem(&self->PS2ModIntensityItem, 2);
    cMenuItem__cMenuItem(&self->PS2MinIntensityItem, 2);
    cMenuItem__cMenuItem(&self->PS2CaptureSizeItem, 2);
    cMenuItem__cMenuItem(&self->OverrideWPItem, 2);
    cMenuItem__cMenuItem(&self->EnableItem, 2);
    cMenuItem__cMenuItem(&self->SpaceItem, 2);
    cMenuItem__cMenuItem(&self->TitleItem, 2);
    cMenu__cMenu(self, flags);
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cDepthFogMenu__cDepthFogMenu);
#ifdef SKIP_ASM
// Tears down an embedded cExpandMenuItem (an ARGB colour row) as its inline destructor does: its expand sub-menu,
// then the row itself (flags 2 each: nothing is freed).
static inline void destroyExpandItem(cExpandMenuItem* item)
{
    cMenu__cMenu(&item->ExpandMenu, 2);
    cMenuItem__cMenuItem(item, 2);
}

/**
 * Destroys the "Depth Fog Menu" debug menu: its 10 embedded menu items in reverse order, then the cMenu base.
 *
 * Each item goes through the base cMenuItem destructor with flags 2, which only resets the item's vtable;
 * cMenu__cMenu() then frees the object when bit 0 of @p flags is set. The ARGB colour item is torn down inline:
 * its four channel items and RGB title item, its expand sub-menu (cMenu__cMenu() with flags 2), then the item
 * itself.
 *
 * The "Visual Effects Main Menu" lists it as "Depth Fog". __sti__visualeffectsmenu_cpp calls it with flags 2 to
 * destroy the static instance at exit.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cDepthFogMenu__cDepthFogMenu(cDepthFogMenu* self, int flags)
{
    cMenuItem__cMenuItem(&self->ColourItem.TitleItem, 2);
    cMenuItem__cMenuItem(&self->ColourItem.Blue, 2);
    cMenuItem__cMenuItem(&self->ColourItem.Green, 2);
    cMenuItem__cMenuItem(&self->ColourItem.Red, 2);
    cMenuItem__cMenuItem(&self->ColourItem.Alpha, 2);
    destroyExpandItem(&self->ColourItem);
    cMenuItem__cMenuItem(&self->XBoxDensityScaleItem, 2);
    cMenuItem__cMenuItem(&self->DensityItem, 2);
    cMenuItem__cMenuItem(&self->ExponentItem, 2);
    cMenuItem__cMenuItem(&self->FarPlaneItem, 2);
    cMenuItem__cMenuItem(&self->NearPlaneItem, 2);
    cMenuItem__cMenuItem(&self->OverrideWPItem, 2);
    cMenuItem__cMenuItem(&self->EnableItem, 2);
    cMenuItem__cMenuItem(&self->SpaceItem, 2);
    cMenuItem__cMenuItem(&self->TitleItem, 2);
    cMenu__cMenu(self, flags);
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cScreenTintMenu__cScreenTintMenu);
#ifdef SKIP_ASM
/**
 * Destroys the "Screen Tint Menu" debug menu: its 42 embedded menu items in reverse order, then the cMenu base.
 *
 * Each item goes through the base cMenuItem destructor with flags 2, which only resets the item's vtable;
 * cMenu__cMenu() then frees the object when bit 0 of @p flags is set.
 *
 * The "Visual Effects Main Menu" lists it as "Screen Tint". __sti__visualeffectsmenu_cpp calls it with flags 2
 * to destroy the static instance at exit.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cScreenTintMenu__cScreenTintMenu(cScreenTintMenu* self, int flags)
{
    cMenuItem__cMenuItem(&self->GammaFillBItem, 2);
    cMenuItem__cMenuItem(&self->GammaFillGItem, 2);
    cMenuItem__cMenuItem(&self->GammaFillRItem, 2);
    cMenuItem__cMenuItem(&self->GammaColourBItem, 2);
    cMenuItem__cMenuItem(&self->GammaColourGItem, 2);
    cMenuItem__cMenuItem(&self->GammaColourRItem, 2);
    cMenuItem__cMenuItem(&self->GammaPowerItem, 2);
    cMenuItem__cMenuItem(&self->GammaEnableItem, 2);
    cMenuItem__cMenuItem(&self->LightningColour3BItem, 2);
    cMenuItem__cMenuItem(&self->LightningColour3GItem, 2);
    cMenuItem__cMenuItem(&self->LightningColour3RItem, 2);
    cMenuItem__cMenuItem(&self->LightningColour2BItem, 2);
    cMenuItem__cMenuItem(&self->LightningColour2GItem, 2);
    cMenuItem__cMenuItem(&self->LightningColour2RItem, 2);
    cMenuItem__cMenuItem(&self->LightningColourBItem, 2);
    cMenuItem__cMenuItem(&self->LightningColourGItem, 2);
    cMenuItem__cMenuItem(&self->LightningColourRItem, 2);
    cMenuItem__cMenuItem(&self->LightningScale3Item, 2);
    cMenuItem__cMenuItem(&self->LightningScale2Item, 2);
    cMenuItem__cMenuItem(&self->LightningScaleItem, 2);
    cMenuItem__cMenuItem(&self->LightningFadeIn3Item, 2);
    cMenuItem__cMenuItem(&self->LightningFadeIn2Item, 2);
    cMenuItem__cMenuItem(&self->LightningFadeOutItem, 2);
    cMenuItem__cMenuItem(&self->LightningFadeInItem, 2);
    cMenuItem__cMenuItem(&self->LightningChanceItem, 2);
    cMenuItem__cMenuItem(&self->FrameIdItem, 2);
    cMenuItem__cMenuItem(&self->LightningEnableItem, 2);
    cMenuItem__cMenuItem(&self->XNLerpItem, 2);
    cMenuItem__cMenuItem(&self->XNColourBItem, 2);
    cMenuItem__cMenuItem(&self->XNColourGItem, 2);
    cMenuItem__cMenuItem(&self->XNColourRItem, 2);
    cMenuItem__cMenuItem(&self->FillBItem, 2);
    cMenuItem__cMenuItem(&self->FillGItem, 2);
    cMenuItem__cMenuItem(&self->FillRItem, 2);
    cMenuItem__cMenuItem(&self->ColourBItem, 2);
    cMenuItem__cMenuItem(&self->ColourGItem, 2);
    cMenuItem__cMenuItem(&self->ColourRItem, 2);
    cMenuItem__cMenuItem(&self->DisplayValuesItem, 2);
    cMenuItem__cMenuItem(&self->OverrideWPItem, 2);
    cMenuItem__cMenuItem(&self->EnableItem, 2);
    cMenuItem__cMenuItem(&self->SpaceItem, 2);
    cMenuItem__cMenuItem(&self->TitleItem, 2);
    cMenu__cMenu(self, flags);
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cBoardTrailMenu__cBoardTrailMenu);
#ifdef SKIP_ASM
/**
 * Destroys the "Board Trail Menu" debug menu: its 24 embedded menu items in reverse order, then the cMenu base.
 *
 * Each item goes through the base cMenuItem destructor with flags 2, which only resets the item's vtable;
 * cMenu__cMenu() then frees the object when bit 0 of @p flags is set.
 *
 * The "Visual Effects Main Menu" lists it as "Board Trail". __sti__visualeffectsmenu_cpp calls it with flags 2
 * to destroy the static instance at exit.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cBoardTrailMenu__cBoardTrailMenu(cBoardTrailMenu* self, int flags)
{
    cMenuItem__cMenuItem(&self->UseSliceCapsItem, 2);
    cMenuItem__cMenuItem(&self->DrawFixupLayerItem, 2);
    cMenuItem__cMenuItem(&self->NumFadeSegmentsItem, 2);
    cMenuItem__cMenuItem(&self->BaseNormalOffsetItem, 2);
    cMenuItem__cMenuItem(&self->InnerNormalOffsetItem, 2);
    cMenuItem__cMenuItem(&self->OuterNormalOffsetItem, 2);
    cMenuItem__cMenuItem(&self->OuterUItem, 2);
    cMenuItem__cMenuItem(&self->InnerUItem, 2);
    cMenuItem__cMenuItem(&self->BaseUItem, 2);
    cMenuItem__cMenuItem(&self->InnerPositionJitterItem, 2);
    cMenuItem__cMenuItem(&self->TopBiasClearItem, 2);
    cMenuItem__cMenuItem(&self->TopBiasBehindItem, 2);
    cMenuItem__cMenuItem(&self->TopBiasFrontItem, 2);
    cMenuItem__cMenuItem(&self->DeepPowderDepthScaleItem, 2);
    cMenuItem__cMenuItem(&self->PowderDepthScaleItem, 2);
    cMenuItem__cMenuItem(&self->LooseDepthScaleItem, 2);
    cMenuItem__cMenuItem(&self->PackedDepthScaleItem, 2);
    cMenuItem__cMenuItem(&self->Depth2HeightScaleItem, 2);
    cMenuItem__cMenuItem(&self->HeightScaleItem, 2);
    cMenuItem__cMenuItem(&self->OuterWidthScaleItem, 2);
    cMenuItem__cMenuItem(&self->InnerWidthScaleItem, 2);
    cMenuItem__cMenuItem(&self->EnableItem, 2);
    cMenuItem__cMenuItem(&self->SpaceItem, 2);
    cMenuItem__cMenuItem(&self->TitleItem, 2);
    cMenu__cMenu(self, flags);
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cPowerUpFXTogglesMenu__cPowerUpFXTogglesMenu);
#ifdef SKIP_ASM
/**
 * Destroys the "PowerUpFXToggles Menu" debug menu: its 17 embedded menu items in reverse order, then the cMenu
 * base.
 *
 * Each item goes through the base cMenuItem destructor with flags 2, which only resets the item's vtable;
 * cMenu__cMenu() then frees the object when bit 0 of @p flags is set.
 *
 * The "Visual Effects Main Menu" lists it as "Power Up Effects Toggles". __sti__visualeffectsmenu_cpp calls it
 * with flags 2 to destroy the static instance at exit.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cPowerUpFXTogglesMenu__cPowerUpFXTogglesMenu(cPowerUpFXTogglesMenu* self, int flags)
{
    cMenuItem__cMenuItem(&self->TestOrangeRibbonItem, 2);
    cMenuItem__cMenuItem(&self->TestRedRibbonItem, 2);
    cMenuItem__cMenuItem(&self->TestSpeedBoostRibbonItem, 2);
    cMenuItem__cMenuItem(&self->SuperUberStateTestItem, 2);
    cMenuItem__cMenuItem(&self->UberStateTestItem, 2);
    cMenuItem__cMenuItem(&self->EnableSpeedBoostFXItem, 2);
    cMenuItem__cMenuItem(&self->TestTrickBoostItem, 2);
    cMenuItem__cMenuItem(&self->MinSpeedBoostTimeBeforeBlurItem, 2);
    cMenuItem__cMenuItem(&self->SpeedBoostMaxSpeedItem, 2);
    cMenuItem__cMenuItem(&self->SpeedBoostMinSpeedItem, 2);
    cMenuItem__cMenuItem(&self->SpeedBoostScreenBlurDecreaseRateItem, 2);
    cMenuItem__cMenuItem(&self->SpeedBoostScreenBlurIncreaseRateItem, 2);
    cMenuItem__cMenuItem(&self->SpeedBoostScreenBlurMaxPercentItem, 2);
    cMenuItem__cMenuItem(&self->EnableSpeedBoostScreenBlurItem, 2);
    cMenuItem__cMenuItem(&self->EnableSpeedBoostStreamersItem, 2);
    cMenuItem__cMenuItem(&self->SpaceItem, 2);
    cMenuItem__cMenuItem(&self->TitleItem, 2);
    cMenu__cMenu(self, flags);
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cSnowfallTogglesMenu__cSnowfallTogglesMenu);
#ifdef SKIP_ASM
/**
 * Destroys the "Snowfall Toggles" debug menu: its 14 embedded menu items in reverse order, then the cMenu base.
 *
 * Each item goes through the base cMenuItem destructor with flags 2, which only resets the item's vtable;
 * cMenu__cMenu() then frees the object when bit 0 of @p flags is set. The ARGB colour items are torn down
 * inline: each one's four channel items and RGB title item, its expand sub-menu (cMenu__cMenu() with flags 2),
 * then the item itself.
 *
 * The "Visual Effects Main Menu" lists it as "Snowfall Test Effects". __sti__visualeffectsmenu_cpp calls it with
 * flags 2 to destroy the static instance at exit.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cSnowfallTogglesMenu__cSnowfallTogglesMenu(cSnowfallTogglesMenu* self, int flags)
{
    cMenuItem__cMenuItem(&self->TestAdditiveItem, 2);
    cMenuItem__cMenuItem(&self->SnowFluffColourItem.TitleItem, 2);
    cMenuItem__cMenuItem(&self->SnowFluffColourItem.Blue, 2);
    cMenuItem__cMenuItem(&self->SnowFluffColourItem.Green, 2);
    cMenuItem__cMenuItem(&self->SnowFluffColourItem.Red, 2);
    cMenuItem__cMenuItem(&self->SnowFluffColourItem.Alpha, 2);
    destroyExpandItem(&self->SnowFluffColourItem);
    cMenuItem__cMenuItem(&self->SnowFlakeColourItem.TitleItem, 2);
    cMenuItem__cMenuItem(&self->SnowFlakeColourItem.Blue, 2);
    cMenuItem__cMenuItem(&self->SnowFlakeColourItem.Green, 2);
    cMenuItem__cMenuItem(&self->SnowFlakeColourItem.Red, 2);
    cMenuItem__cMenuItem(&self->SnowFlakeColourItem.Alpha, 2);
    destroyExpandItem(&self->SnowFlakeColourItem);
    cMenuItem__cMenuItem(&self->SnowFluffWindIntensityItem, 2);
    cMenuItem__cMenuItem(&self->SnowFluffItensityItem, 2);
    cMenuItem__cMenuItem(&self->SnowGravityMultiplierItem, 2);
    cMenuItem__cMenuItem(&self->TestSnowFlurriesItem, 2);
    cMenuItem__cMenuItem(&self->TestWindRotationItem, 2);
    cMenuItem__cMenuItem(&self->TestFlakeSizeItem, 2);
    cMenuItem__cMenuItem(&self->TestWindIntensityItem, 2);
    cMenuItem__cMenuItem(&self->TestSnowIntensityItem, 2);
    cMenuItem__cMenuItem(&self->EnableTestItem, 2);
    cMenuItem__cMenuItem(&self->SpaceItem, 2);
    cMenuItem__cMenuItem(&self->TitleItem, 2);
    cMenu__cMenu(self, flags);
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cSplashTogglesMenu__cSplashTogglesMenu);
#ifdef SKIP_ASM
/**
 * Destroys the "Camera Splash Menu" debug menu: its 58 embedded menu items in reverse order, then the cMenu
 * base.
 *
 * Each item goes through the base cMenuItem destructor with flags 2, which only resets the item's vtable;
 * cMenu__cMenu() then frees the object when bit 0 of @p flags is set. The ARGB colour items are torn down
 * inline: each one's four channel items and RGB title item, its expand sub-menu (cMenu__cMenu() with flags 2),
 * then the item itself.
 *
 * The "Visual Effects Main Menu" lists it as "Camera Snow Splash Effects". __sti__visualeffectsmenu_cpp calls it
 * with flags 2 to destroy the static instance at exit.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cSplashTogglesMenu__cSplashTogglesMenu(cSplashTogglesMenu* self, int flags)
{
    cMenuItem__cMenuItem(&self->CrystalTintMaxItem.TitleItem, 2);
    cMenuItem__cMenuItem(&self->CrystalTintMaxItem.Blue, 2);
    cMenuItem__cMenuItem(&self->CrystalTintMaxItem.Green, 2);
    cMenuItem__cMenuItem(&self->CrystalTintMaxItem.Red, 2);
    cMenuItem__cMenuItem(&self->CrystalTintMaxItem.Alpha, 2);
    destroyExpandItem(&self->CrystalTintMaxItem);
    cMenuItem__cMenuItem(&self->CrystalTintMinItem.TitleItem, 2);
    cMenuItem__cMenuItem(&self->CrystalTintMinItem.Blue, 2);
    cMenuItem__cMenuItem(&self->CrystalTintMinItem.Green, 2);
    cMenuItem__cMenuItem(&self->CrystalTintMinItem.Red, 2);
    cMenuItem__cMenuItem(&self->CrystalTintMinItem.Alpha, 2);
    destroyExpandItem(&self->CrystalTintMinItem);
    cMenuItem__cMenuItem(&self->CrystalMaxRotationChangeItem, 2);
    cMenuItem__cMenuItem(&self->CrystalMaxVelocityItem, 2);
    cMenuItem__cMenuItem(&self->CrystalMaxPushOffSpeedItem, 2);
    cMenuItem__cMenuItem(&self->CrystalMinPushOffSpeedItem, 2);
    cMenuItem__cMenuItem(&self->CrystalMaxSizeGrowthItem, 2);
    cMenuItem__cMenuItem(&self->CrystalMinSizeGrowthItem, 2);
    cMenuItem__cMenuItem(&self->CrystalMaxJiggleTimeItem, 2);
    cMenuItem__cMenuItem(&self->CrystalMinJiggleTimeItem, 2);
    cMenuItem__cMenuItem(&self->CrystalMaxVelocityJiggleYItem, 2);
    cMenuItem__cMenuItem(&self->CrystalMinVelocityJiggleYItem, 2);
    cMenuItem__cMenuItem(&self->CrystalMaxVelocityJiggleXItem, 2);
    cMenuItem__cMenuItem(&self->CrystalMinVelocityJiggleXItem, 2);
    cMenuItem__cMenuItem(&self->CrystalMaxWidthHeightDifferenceItem, 2);
    cMenuItem__cMenuItem(&self->CrystalMaxSizeItem, 2);
    cMenuItem__cMenuItem(&self->CrystalMinSizeItem, 2);
    cMenuItem__cMenuItem(&self->CrystalMaxLifeSpanItem, 2);
    cMenuItem__cMenuItem(&self->CrystalMinLifeSpanItem, 2);
    cMenuItem__cMenuItem(&self->CrystalGroupSpacingYItem, 2);
    cMenuItem__cMenuItem(&self->CrystalGroupSpacingXItem, 2);
    cMenuItem__cMenuItem(&self->DropTintMaxItem.TitleItem, 2);
    cMenuItem__cMenuItem(&self->DropTintMaxItem.Blue, 2);
    cMenuItem__cMenuItem(&self->DropTintMaxItem.Green, 2);
    cMenuItem__cMenuItem(&self->DropTintMaxItem.Red, 2);
    cMenuItem__cMenuItem(&self->DropTintMaxItem.Alpha, 2);
    destroyExpandItem(&self->DropTintMaxItem);
    cMenuItem__cMenuItem(&self->DropTintMinItem.TitleItem, 2);
    cMenuItem__cMenuItem(&self->DropTintMinItem.Blue, 2);
    cMenuItem__cMenuItem(&self->DropTintMinItem.Green, 2);
    cMenuItem__cMenuItem(&self->DropTintMinItem.Red, 2);
    cMenuItem__cMenuItem(&self->DropTintMinItem.Alpha, 2);
    destroyExpandItem(&self->DropTintMinItem);
    cMenuItem__cMenuItem(&self->DropMaxRotationChangeItem, 2);
    cMenuItem__cMenuItem(&self->DropMaxVelocityUsageItem, 2);
    cMenuItem__cMenuItem(&self->DropMinVelocityUsageItem, 2);
    cMenuItem__cMenuItem(&self->DropMaxVelocityItem, 2);
    cMenuItem__cMenuItem(&self->DropMaxPushOffSpeedItem, 2);
    cMenuItem__cMenuItem(&self->DropMinPushOffSpeedItem, 2);
    cMenuItem__cMenuItem(&self->DropMaxSizeGrowthItem, 2);
    cMenuItem__cMenuItem(&self->DropMinSizeGrowthItem, 2);
    cMenuItem__cMenuItem(&self->DropMaxVelocityJiggleYItem, 2);
    cMenuItem__cMenuItem(&self->DropMinVelocityJiggleYItem, 2);
    cMenuItem__cMenuItem(&self->DropMaxVelocityJiggleXItem, 2);
    cMenuItem__cMenuItem(&self->DropMinVelocityJiggleXItem, 2);
    cMenuItem__cMenuItem(&self->DropMaxWidthHeightDifferenceItem, 2);
    cMenuItem__cMenuItem(&self->DropMaxSizeItem, 2);
    cMenuItem__cMenuItem(&self->DropMinSizeItem, 2);
    cMenuItem__cMenuItem(&self->DropMaxLifeSpanItem, 2);
    cMenuItem__cMenuItem(&self->DropMinLifeSpanItem, 2);
    cMenuItem__cMenuItem(&self->MinVelocityForPushoffItem, 2);
    cMenuItem__cMenuItem(&self->SnowfallMultiplierItem, 2);
    cMenuItem__cMenuItem(&self->LowestSnowfallAmountItem, 2);
    cMenuItem__cMenuItem(&self->ImpactMultiplierItem, 2);
    cMenuItem__cMenuItem(&self->MinimumSnowfallForImpactsItem, 2);
    cMenuItem__cMenuItem(&self->LowestImpactItensityItem, 2);
    cMenuItem__cMenuItem(&self->FarthestImpactDistanceItem, 2);
    cMenuItem__cMenuItem(&self->MaxSpawnPerCrystalItem, 2);
    cMenuItem__cMenuItem(&self->IceCrystalMaxGroupingItem, 2);
    cMenuItem__cMenuItem(&self->IceCrystalMinGroupingItem, 2);
    cMenuItem__cMenuItem(&self->PercentageIceCrystalSpawnChanceItem, 2);
    cMenuItem__cMenuItem(&self->PercentageIceCrystalItem, 2);
    cMenuItem__cMenuItem(&self->NumIceCrystalsItem, 2);
    cMenuItem__cMenuItem(&self->NumDropsItem, 2);
    cMenuItem__cMenuItem(&self->RenderItem, 2);
    cMenuItem__cMenuItem(&self->EnableItem, 2);
    cMenuItem__cMenuItem(&self->SpaceItem, 2);
    cMenuItem__cMenuItem(&self->TitleItem, 2);
    cMenu__cMenu(self, flags);
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cPathArrowMenu__cPathArrowMenu);
#ifdef SKIP_ASM
/**
 * Destroys the "PathArrow Menu" debug menu: its 18 embedded menu items in reverse order, then the cMenu base.
 *
 * Each item goes through the base cMenuItem destructor with flags 2, which only resets the item's vtable;
 * cMenu__cMenu() then frees the object when bit 0 of @p flags is set.
 *
 * The "Visual Effects Main Menu" lists it as "Path Arrow Effects". __sti__visualeffectsmenu_cpp calls it with
 * flags 2 to destroy the static instance at exit.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cPathArrowMenu__cPathArrowMenu(cPathArrowMenu* self, int flags)
{
    cMenuItem__cMenuItem(&self->MaxTickItem, 2);
    cMenuItem__cMenuItem(&self->PathIdItem, 2);
    cMenuItem__cMenuItem(&self->DistanceItem, 2);
    cMenuItem__cMenuItem(&self->DrawSpeedItem, 2);
    cMenuItem__cMenuItem(&self->MoveSpeedItem, 2);
    cMenuItem__cMenuItem(&self->AItem, 2);
    cMenuItem__cMenuItem(&self->BItem, 2);
    cMenuItem__cMenuItem(&self->GItem, 2);
    cMenuItem__cMenuItem(&self->RItem, 2);
    cMenuItem__cMenuItem(&self->ScaleHeightItem, 2);
    cMenuItem__cMenuItem(&self->ScaleRearLengthItem, 2);
    cMenuItem__cMenuItem(&self->ScaleFowardLengthItem, 2);
    cMenuItem__cMenuItem(&self->ScaleRearWidthItem, 2);
    cMenuItem__cMenuItem(&self->ScaleMiddleWidthItem, 2);
    cMenuItem__cMenuItem(&self->ScaleForwardWidthItem, 2);
    cMenuItem__cMenuItem(&self->EnableItem, 2);
    cMenuItem__cMenuItem(&self->SpaceItem, 2);
    cMenuItem__cMenuItem(&self->TitleItem, 2);
    cMenu__cMenu(self, flags);
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", __sti__visualeffectsmenu_cpp);
#ifdef SKIP_ASM
extern "C" void* cRenderTogglesMenu_cRenderTogglesMenu(cRenderTogglesMenu* self);
extern "C" void* cVisualEffectsTestMenu_cVisualEffectsTestMenu(cVisualEffectsTestMenu* self);
extern "C" void* cLightGlowMenu_cLightGlowMenu(cLightGlowMenu* self);
extern "C" void* cPlantsMenu_cPlantsMenu(cPlantsMenu* self);
extern "C" void* cDepthFogMenu_cDepthFogMenu(cDepthFogMenu* self);
extern "C" void* cHeightFogMenu_cHeightFogMenu(cHeightFogMenu* self);
extern "C" void* cDetailSystemMenu_cDetailSystemMenu(cDetailSystemMenu* self);
extern "C" void* cScreenTintMenu_cScreenTintMenu(cScreenTintMenu* self);
extern "C" void* cShadowMenu_cShadowMenu(cShadowMenu* self);
extern "C" void* cSnowSurfaceMenu_cSnowSurfaceMenu(cSnowSurfaceMenu* self);
extern "C" void* cBoardTrailMenu_cBoardTrailMenu(cBoardTrailMenu* self);
extern "C" void* cFlagsMenu_cFlagsMenu(cFlagsMenu* self);
extern "C" void* cPowerUpFXTogglesMenu_cPowerUpFXTogglesMenu(cPowerUpFXTogglesMenu* self);
extern "C" void* cSnowfallTogglesMenu_cSnowfallTogglesMenu(cSnowfallTogglesMenu* self);
extern "C" void* cSplashTogglesMenu_cSplashTogglesMenu(cSplashTogglesMenu* self);
extern "C" void* cTubeMenu_cTubeMenu(cTubeMenu* self);
extern "C" void* cPathArrowMenu_cPathArrowMenu(cPathArrowMenu* self);

// cPlantsMenu's destructor, inlined here (no out-of-line copy is called).
static inline void cPlantsMenu_dtor(void* vself)
{
    cPlantsMenu* self = (cPlantsMenu*)vself;
    cMenuItem__cMenuItem(&self->BranchDirectionItem, 2);
    cMenuItem__cMenuItem(&self->SwayDirectionItem, 2);
    cMenuItem__cMenuItem(&self->BranchFrequency2Item, 2);
    cMenuItem__cMenuItem(&self->BranchFrequencyItem, 2);
    cMenuItem__cMenuItem(&self->RotationFrequencyItem, 2);
    cMenuItem__cMenuItem(&self->SwayFrequencyItem, 2);
    cMenuItem__cMenuItem(&self->PositionScaleItem, 2);
    cMenuItem__cMenuItem(&self->RotationAmplitudeItem, 2);
    cMenuItem__cMenuItem(&self->BranchAmplitudeItem, 2);
    cMenuItem__cMenuItem(&self->SwayOffsetItem, 2);
    cMenuItem__cMenuItem(&self->SwayAmplitudeItem, 2);
    cMenuItem__cMenuItem(&self->EnableItem, 2);
    cMenuItem__cMenuItem(&self->SpaceItem, 2);
    cMenuItem__cMenuItem(&self->TitleItem, 2);
    cMenu__cMenu(self, 2);
}

// cHeightFogMenu's destructor, inlined here (no out-of-line copy is called).
static inline void cHeightFogMenu_dtor(void* vself)
{
    cHeightFogMenu* self = (cHeightFogMenu*)vself;
    cMenuItem__cMenuItem(&self->ThicknessItem, 2);
    cMenuItem__cMenuItem(&self->StartHeightItem, 2);
    cMenuItem__cMenuItem(&self->EnableItem, 2);
    cMenuItem__cMenuItem(&self->SpaceItem, 2);
    cMenuItem__cMenuItem(&self->TitleItem, 2);
    cMenu__cMenu(self, 2);
}

// cDetailSystemMenu's destructor, inlined here (no out-of-line copy is called).
static inline void cDetailSystemMenu_dtor(void* vself)
{
    cDetailSystemMenu* self = (cDetailSystemMenu*)vself;
    cMenuItem__cMenuItem(&self->XBoxMaxSizeItem, 2);
    cMenuItem__cMenuItem(&self->XBoxMinSizeItem, 2);
    cMenuItem__cMenuItem(&self->XBoxSizeItem, 2);
    cMenuItem__cMenuItem(&self->XBoxNumSparklesItem, 2);
    cMenuItem__cMenuItem(&self->PS2MaxSparkleSizeItem, 2);
    cMenuItem__cMenuItem(&self->PS2MinSparkleSizeItem, 2);
    cMenuItem__cMenuItem(&self->PS2SparkleSizeItem, 2);
    cMenuItem__cMenuItem(&self->PS2SparkleCountItem, 2);
    cMenuItem__cMenuItem(&self->SpinScaleItem, 2);
    cMenuItem__cMenuItem(&self->EnableItem, 2);
    cMenuItem__cMenuItem(&self->SpaceItem, 2);
    cMenuItem__cMenuItem(&self->TitleItem, 2);
    cMenu__cMenu(self, 2);
}

// cShadowMenu's destructor, inlined here (no out-of-line copy is called).
static inline void cShadowMenu_dtor(void* vself)
{
    cShadowMenu* self = (cShadowMenu*)vself;
    cMenuItem__cMenuItem(&self->EndUVItem, 2);
    cMenuItem__cMenuItem(&self->StartUVItem, 2);
    cMenuItem__cMenuItem(&self->IntensityItem, 2);
    cMenuItem__cMenuItem(&self->LengthItem, 2);
    cMenuItem__cMenuItem(&self->ShadowDirZItem, 2);
    cMenuItem__cMenuItem(&self->ShadowDirYItem, 2);
    cMenuItem__cMenuItem(&self->ShadowDirXItem, 2);
    cMenuItem__cMenuItem(&self->ShowShadowPolysItem, 2);
    cMenuItem__cMenuItem(&self->EnableItem, 2);
    cMenuItem__cMenuItem(&self->SpaceItem, 2);
    cMenuItem__cMenuItem(&self->TitleItem, 2);
    cMenu__cMenu(self, 2);
}

// cSnowSurfaceMenu's destructor, inlined here (no out-of-line copy is called).
static inline void cSnowSurfaceMenu_dtor(void* vself)
{
    cSnowSurfaceMenu* self = (cSnowSurfaceMenu*)vself;
    cMenuItem__cMenuItem(&self->MaxColourScaleItem, 2);
    cMenuItem__cMenuItem(&self->MinColourScaleItem, 2);
    cMenuItem__cMenuItem(&self->NoiseItem, 2);
    cMenuItem__cMenuItem(&self->BumpItem, 2);
    cMenuItem__cMenuItem(&self->BaseItem, 2);
    cMenuItem__cMenuItem(&self->EnablePatchReflectItem, 2);
    cMenuItem__cMenuItem(&self->EnableItem, 2);
    cMenuItem__cMenuItem(&self->SpaceItem, 2);
    cMenuItem__cMenuItem(&self->TitleItem, 2);
    cMenu__cMenu(self, 2);
}

// cFlagsMenu's destructor, inlined here (no out-of-line copy is called).
static inline void cFlagsMenu_dtor(void* vself)
{
    cFlagsMenu* self = (cFlagsMenu*)vself;
    cMenuItem__cMenuItem(&self->EnableRenderItem, 2);
    cMenuItem__cMenuItem(&self->EnableUpdateItem, 2);
    cMenuItem__cMenuItem(&self->SpaceItem, 2);
    cMenuItem__cMenuItem(&self->TitleItem, 2);
    cMenu__cMenu(self, 2);
}

// cTubeMenu's destructor, inlined here (no out-of-line copy is called).
static inline void cTubeMenu_dtor(void* vself)
{
    cTubeMenu* self = (cTubeMenu*)vself;
    cMenuItem__cMenuItem(&self->BItem, 2);
    cMenuItem__cMenuItem(&self->GItem, 2);
    cMenuItem__cMenuItem(&self->RItem, 2);
    cMenuItem__cMenuItem(&self->ScaleHeightItem, 2);
    cMenuItem__cMenuItem(&self->ScaleWidthItem, 2);
    cMenuItem__cMenuItem(&self->EnableItem, 2);
    cMenuItem__cMenuItem(&self->SpaceItem, 2);
    cMenuItem__cMenuItem(&self->TitleItem, 2);
    cMenu__cMenu(self, 2);
}

CFM_SAV_DECLARE(visualeffectsmenu)
WPR_DECLARE(visualeffectsmenu)

/**
 * Constructs or destroys the visual-effects debug menus' static objects (the g++ static initialisation and
 * destruction routine of visualeffectsmenu.cpp).
 *
 * Acts only for the default priority. With @p init set it builds the 56 four-float constants (the same table
 * that opens the static initialisers of path/pathsys and object/railmodifier, probably colours), zeroes
 * kNullNameField_visualeffectsmenu and kNullNameField_visualeffectsmenu_word1, numbers the 14 key objects kWPR_* from 0
 * to 13, then constructs the 17 static sub-menus that the "Visual Effects Main Menu" links to. With @p init clear it
 * destroys those 17 menus in reverse order with flags 2 (no free), inlining the destructors of seven of them.
 *
 * @param init  nonzero to construct the static objects, 0 to destroy them
 * @param prio  initialisation priority; nothing happens unless it is DEFAULT_INIT_PRIORITY
 */
extern "C" void __sti__visualeffectsmenu_cpp(int init, int prio)
{
    if (prio == DEFAULT_INIT_PRIORITY) {
        if (init != 0) {
            CFM_SAV_CONSTRUCT(visualeffectsmenu);
            kNullNameField_visualeffectsmenu_word1 = 0;
            kNullNameField_visualeffectsmenu = 0;
            WPR_CONSTRUCT(visualeffectsmenu);
            cRenderTogglesMenu_cRenderTogglesMenu((cRenderTogglesMenu*)__RenderTogglesMenu);
            cVisualEffectsTestMenu_cVisualEffectsTestMenu((cVisualEffectsTestMenu*)__VisualEffectsTestMenu);
            cLightGlowMenu_cLightGlowMenu((cLightGlowMenu*)__LightGlowMenu);
            cPlantsMenu_cPlantsMenu((cPlantsMenu*)__PlantsMenu);
            cDepthFogMenu_cDepthFogMenu((cDepthFogMenu*)__DepthFogMenu);
            cHeightFogMenu_cHeightFogMenu((cHeightFogMenu*)__HeightFogMenu);
            cDetailSystemMenu_cDetailSystemMenu((cDetailSystemMenu*)__DetailSystemMenu);
            cScreenTintMenu_cScreenTintMenu((cScreenTintMenu*)__ScreenTintMenu);
            cShadowMenu_cShadowMenu((cShadowMenu*)__ShadowMenu);
            cSnowSurfaceMenu_cSnowSurfaceMenu((cSnowSurfaceMenu*)__SnowSurfaceMenu);
            cBoardTrailMenu_cBoardTrailMenu((cBoardTrailMenu*)__BoardTrailMenu);
            cFlagsMenu_cFlagsMenu((cFlagsMenu*)__FlagsMenu);
            cPowerUpFXTogglesMenu_cPowerUpFXTogglesMenu((cPowerUpFXTogglesMenu*)__PowerUpFXTogglesMenu);
            cSnowfallTogglesMenu_cSnowfallTogglesMenu((cSnowfallTogglesMenu*)__SnowfallTogglesMenu);
            cSplashTogglesMenu_cSplashTogglesMenu((cSplashTogglesMenu*)__SplashTogglesMenu);
            cTubeMenu_cTubeMenu((cTubeMenu*)__TubeMenu);
            cPathArrowMenu_cPathArrowMenu((cPathArrowMenu*)__PathArrowMenu);
        } else {
            cPathArrowMenu__cPathArrowMenu((cPathArrowMenu*)__PathArrowMenu, 2);
            cTubeMenu_dtor(__TubeMenu);
            cSplashTogglesMenu__cSplashTogglesMenu((cSplashTogglesMenu*)__SplashTogglesMenu, 2);
            cSnowfallTogglesMenu__cSnowfallTogglesMenu((cSnowfallTogglesMenu*)__SnowfallTogglesMenu, 2);
            cPowerUpFXTogglesMenu__cPowerUpFXTogglesMenu((cPowerUpFXTogglesMenu*)__PowerUpFXTogglesMenu, 2);
            cFlagsMenu_dtor(__FlagsMenu);
            cBoardTrailMenu__cBoardTrailMenu((cBoardTrailMenu*)__BoardTrailMenu, 2);
            cSnowSurfaceMenu_dtor(__SnowSurfaceMenu);
            cShadowMenu_dtor(__ShadowMenu);
            cScreenTintMenu__cScreenTintMenu((cScreenTintMenu*)__ScreenTintMenu, 2);
            cDetailSystemMenu_dtor(__DetailSystemMenu);
            cHeightFogMenu_dtor(__HeightFogMenu);
            cDepthFogMenu__cDepthFogMenu((cDepthFogMenu*)__DepthFogMenu, 2);
            cPlantsMenu_dtor(__PlantsMenu);
            cLightGlowMenu__cLightGlowMenu((cLightGlowMenu*)__LightGlowMenu, 2);
            cVisualEffectsTestMenu__cVisualEffectsTestMenu((cVisualEffectsTestMenu*)__VisualEffectsTestMenu, 2);
            cRenderTogglesMenu__cRenderTogglesMenu((cRenderTogglesMenu*)__RenderTogglesMenu, 2);
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cVisualEffectsMainMenu__cVisualEffectsMainMenu);
#ifdef SKIP_ASM
/**
 * Destroys the "Visual Effects Main Menu" debug menu: its 19 embedded menu items in reverse order, then the
 * cMenu base.
 *
 * The items are the title, the spacer and the 17 sub-menu links to the static effect menus. Each item goes
 * through the base cMenuItem destructor with flags 2, which only resets the item's vtable; cMenu__cMenu() then
 * frees the object when bit 0 of @p flags is set.
 *
 * No direct call is known: it is reached through the destructor slot of the menu's vtable.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cVisualEffectsMainMenu__cVisualEffectsMainMenu(cVisualEffectsMainMenu* self, int flags)
{
    cMenuItem__cMenuItem(&self->PathArrowItem, 2);
    cMenuItem__cMenuItem(&self->TubeItem, 2);
    cMenuItem__cMenuItem(&self->SplashTogglesItem, 2);
    cMenuItem__cMenuItem(&self->SnowfallTogglesItem, 2);
    cMenuItem__cMenuItem(&self->PowerUpFXTogglesItem, 2);
    cMenuItem__cMenuItem(&self->FlagsItem, 2);
    cMenuItem__cMenuItem(&self->BoardTrailItem, 2);
    cMenuItem__cMenuItem(&self->SnowSurfaceItem, 2);
    cMenuItem__cMenuItem(&self->ShadowItem, 2);
    cMenuItem__cMenuItem(&self->ScreenTintItem, 2);
    cMenuItem__cMenuItem(&self->DetailSystemItem, 2);
    cMenuItem__cMenuItem(&self->HeightFogItem, 2);
    cMenuItem__cMenuItem(&self->DepthFogItem, 2);
    cMenuItem__cMenuItem(&self->PlantsItem, 2);
    cMenuItem__cMenuItem(&self->LightGlowItem, 2);
    cMenuItem__cMenuItem(&self->VisualEffectsTestItem, 2);
    cMenuItem__cMenuItem(&self->RenderTogglesItem, 2);
    cMenuItem__cMenuItem(&self->SpaceItem, 2);
    cMenuItem__cMenuItem(&self->TitleItem, 2);
    cMenu__cMenu(self, flags);
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cRenderTogglesMenu_onGainFocus__FPv);
#ifdef SKIP_ASM
/**
 * Gives the "Render Toggles Menu" debug menu focus: the base cMenu::onGainFocus with @p menuSys.
 *
 * The "Visual Effects Main Menu" debug menu lists it as "Render Toggles".
 *
 * @param menuSys  the menu system taking this menu
 */
void cRenderTogglesMenu::onGainFocus(cMenuSys* menuSys)
{
    cMenu::onGainFocus(menuSys);
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cRenderTogglesMenu_onLoseFocus__FPv);
#ifdef SKIP_ASM
/**
 * Takes focus away from the "Render Toggles Menu" debug menu: the base cMenu::onLoseFocus.
 */
void cRenderTogglesMenu::onLoseFocus()
{
    cMenu::onLoseFocus();
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cVisualEffectsTestMenu_onGainFocus__FPv);
#ifdef SKIP_ASM
/**
 * Gives the "Visual Effects Test Menu" debug menu focus: the base cMenu::onGainFocus with @p menuSys.
 *
 * The "Visual Effects Main Menu" debug menu lists it as "Visual Effects Test".
 *
 * @param menuSys  the menu system taking this menu
 */
void cVisualEffectsTestMenu::onGainFocus(cMenuSys* menuSys)
{
    cMenu::onGainFocus(menuSys);
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cVisualEffectsTestMenu_onLoseFocus__FPv);
#ifdef SKIP_ASM
/**
 * Takes focus away from the "Visual Effects Test Menu" debug menu: the base cMenu::onLoseFocus.
 */
void cVisualEffectsTestMenu::onLoseFocus()
{
    cMenu::onLoseFocus();
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cPlantsMenu__cPlantsMenu);
#ifdef SKIP_ASM
/**
 * Destroys the "Plants Menu" debug menu: its 14 embedded menu items in reverse order, then the cMenu base.
 *
 * Each item goes through the base cMenuItem destructor with flags 2, which only resets the item's vtable;
 * cMenu__cMenu() then frees the object when bit 0 of @p flags is set.
 *
 * The "Visual Effects Main Menu" lists it as "Plants". __sti__visualeffectsmenu_cpp destroys the static instance
 * with an inlined copy of this body, so this out-of-line copy is reached through the menu's vtable.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cPlantsMenu__cPlantsMenu(cPlantsMenu* self, int flags)
{
    cMenuItem__cMenuItem(&self->BranchDirectionItem, 2);
    cMenuItem__cMenuItem(&self->SwayDirectionItem, 2);
    cMenuItem__cMenuItem(&self->BranchFrequency2Item, 2);
    cMenuItem__cMenuItem(&self->BranchFrequencyItem, 2);
    cMenuItem__cMenuItem(&self->RotationFrequencyItem, 2);
    cMenuItem__cMenuItem(&self->SwayFrequencyItem, 2);
    cMenuItem__cMenuItem(&self->PositionScaleItem, 2);
    cMenuItem__cMenuItem(&self->RotationAmplitudeItem, 2);
    cMenuItem__cMenuItem(&self->BranchAmplitudeItem, 2);
    cMenuItem__cMenuItem(&self->SwayOffsetItem, 2);
    cMenuItem__cMenuItem(&self->SwayAmplitudeItem, 2);
    cMenuItem__cMenuItem(&self->EnableItem, 2);
    cMenuItem__cMenuItem(&self->SpaceItem, 2);
    cMenuItem__cMenuItem(&self->TitleItem, 2);
    cMenu__cMenu(self, flags);
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cPlantsMenu_onGainFocus__FPv);
#ifdef SKIP_ASM
/**
 * Gives the "Plants Menu" debug menu focus: the base cMenu::onGainFocus with @p menuSys.
 *
 * The "Visual Effects Main Menu" debug menu lists it as "Plants".
 *
 * @param menuSys  the menu system taking this menu
 */
void cPlantsMenu::onGainFocus(cMenuSys* menuSys)
{
    cMenu::onGainFocus(menuSys);
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cPlantsMenu_onLoseFocus__FPv);
#ifdef SKIP_ASM
/**
 * Takes focus away from the "Plants Menu" debug menu: the base cMenu::onLoseFocus.
 */
void cPlantsMenu::onLoseFocus()
{
    cMenu::onLoseFocus();
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cLightGlowMenu_onGainFocus__FPv);
#ifdef SKIP_ASM
/**
 * Gives the "Light Glow Menu" debug menu focus: the base cMenu::onGainFocus with @p menuSys.
 *
 * The "Visual Effects Main Menu" debug menu lists it as "Light Glow".
 *
 * @param menuSys  the menu system taking this menu
 */
void cLightGlowMenu::onGainFocus(cMenuSys* menuSys)
{
    cMenu::onGainFocus(menuSys);
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cLightGlowMenu_onLoseFocus__FPv);
#ifdef SKIP_ASM
/**
 * Takes focus away from the "Light Glow Menu" debug menu: the base cMenu::onLoseFocus.
 */
void cLightGlowMenu::onLoseFocus()
{
    cMenu::onLoseFocus();
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cDepthFogMenu_onGainFocus__FPv);
#ifdef SKIP_ASM
/**
 * Gives the "Depth Fog Menu" debug menu focus: the base cMenu::onGainFocus with @p menuSys.
 *
 * The "Visual Effects Main Menu" debug menu lists it as "Depth Fog".
 *
 * @param menuSys  the menu system taking this menu
 */
void cDepthFogMenu::onGainFocus(cMenuSys* menuSys)
{
    cMenu::onGainFocus(menuSys);
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cDepthFogMenu_onLoseFocus__FPv);
#ifdef SKIP_ASM
/**
 * Takes focus away from the "Depth Fog Menu" debug menu: the base cMenu::onLoseFocus.
 */
void cDepthFogMenu::onLoseFocus()
{
    cMenu::onLoseFocus();
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cHeightFogMenu__cHeightFogMenu);
#ifdef SKIP_ASM
/**
 * Destroys the "Height Fog Menu" debug menu: its 5 embedded menu items in reverse order, then the cMenu base.
 *
 * Each item goes through the base cMenuItem destructor with flags 2, which only resets the item's vtable;
 * cMenu__cMenu() then frees the object when bit 0 of @p flags is set.
 *
 * The "Visual Effects Main Menu" lists it as "Height Fog". __sti__visualeffectsmenu_cpp destroys the static
 * instance with an inlined copy of this body, so this out-of-line copy is reached through the menu's vtable.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cHeightFogMenu__cHeightFogMenu(cHeightFogMenu* self, int flags)
{
    cMenuItem__cMenuItem(&self->ThicknessItem, 2);
    cMenuItem__cMenuItem(&self->StartHeightItem, 2);
    cMenuItem__cMenuItem(&self->EnableItem, 2);
    cMenuItem__cMenuItem(&self->SpaceItem, 2);
    cMenuItem__cMenuItem(&self->TitleItem, 2);
    cMenu__cMenu(self, flags);
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cHeightFogMenu_onGainFocus__FPv);
#ifdef SKIP_ASM
/**
 * Gives the "Height Fog Menu" debug menu focus: the base cMenu::onGainFocus with @p menuSys.
 *
 * The "Visual Effects Main Menu" debug menu lists it as "Height Fog".
 *
 * @param menuSys  the menu system taking this menu
 */
void cHeightFogMenu::onGainFocus(cMenuSys* menuSys)
{
    cMenu::onGainFocus(menuSys);
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cHeightFogMenu_onLoseFocus__FPv);
#ifdef SKIP_ASM
/**
 * Takes focus away from the "Height Fog Menu" debug menu: the base cMenu::onLoseFocus.
 */
void cHeightFogMenu::onLoseFocus()
{
    cMenu::onLoseFocus();
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cDetailSystemMenu__cDetailSystemMenu);
#ifdef SKIP_ASM
/**
 * Destroys the "Detail System Menu" debug menu: its 12 embedded menu items in reverse order, then the cMenu
 * base.
 *
 * Each item goes through the base cMenuItem destructor with flags 2, which only resets the item's vtable;
 * cMenu__cMenu() then frees the object when bit 0 of @p flags is set.
 *
 * The "Visual Effects Main Menu" lists it as "Detail System". __sti__visualeffectsmenu_cpp destroys the static
 * instance with an inlined copy of this body, so this out-of-line copy is reached through the menu's vtable.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cDetailSystemMenu__cDetailSystemMenu(cDetailSystemMenu* self, int flags)
{
    cMenuItem__cMenuItem(&self->XBoxMaxSizeItem, 2);
    cMenuItem__cMenuItem(&self->XBoxMinSizeItem, 2);
    cMenuItem__cMenuItem(&self->XBoxSizeItem, 2);
    cMenuItem__cMenuItem(&self->XBoxNumSparklesItem, 2);
    cMenuItem__cMenuItem(&self->PS2MaxSparkleSizeItem, 2);
    cMenuItem__cMenuItem(&self->PS2MinSparkleSizeItem, 2);
    cMenuItem__cMenuItem(&self->PS2SparkleSizeItem, 2);
    cMenuItem__cMenuItem(&self->PS2SparkleCountItem, 2);
    cMenuItem__cMenuItem(&self->SpinScaleItem, 2);
    cMenuItem__cMenuItem(&self->EnableItem, 2);
    cMenuItem__cMenuItem(&self->SpaceItem, 2);
    cMenuItem__cMenuItem(&self->TitleItem, 2);
    cMenu__cMenu(self, flags);
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cDetailSystemMenu_onGainFocus__FPv);
#ifdef SKIP_ASM
/**
 * Gives the "Detail System Menu" debug menu focus: the base cMenu::onGainFocus with @p menuSys.
 *
 * The "Visual Effects Main Menu" debug menu lists it as "Detail System".
 *
 * @param menuSys  the menu system taking this menu
 */
void cDetailSystemMenu::onGainFocus(cMenuSys* menuSys)
{
    cMenu::onGainFocus(menuSys);
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cDetailSystemMenu_onLoseFocus__FPv);
#ifdef SKIP_ASM
/**
 * Takes focus away from the "Detail System Menu" debug menu: the base cMenu::onLoseFocus.
 */
void cDetailSystemMenu::onLoseFocus()
{
    cMenu::onLoseFocus();
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cShellRendererMenu__cShellRendererMenu);
#ifdef SKIP_ASM
/**
 * Destroys the "Shell Renderer Menu" debug menu: its 11 embedded menu items in reverse order, then the cMenu
 * base.
 *
 * Each item goes through the base cMenuItem destructor with flags 2, which only resets the item's vtable;
 * cMenu__cMenu() then frees the object when bit 0 of @p flags is set.
 *
 * No direct call is known: it is reached through the destructor slot of the menu's vtable.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cShellRendererMenu__cShellRendererMenu(cShellRendererMenu* self, int flags)
{
    cMenuItem__cMenuItem(&self->MaxShellsItem, 2);
    cMenuItem__cMenuItem(&self->DepthBrightnessItem, 2);
    cMenuItem__cMenuItem(&self->DepthScaleItem, 2);
    cMenuItem__cMenuItem(&self->DistScaleItem, 2);
    cMenuItem__cMenuItem(&self->FarPlaneItem, 2);
    cMenuItem__cMenuItem(&self->NearPlaneItem, 2);
    cMenuItem__cMenuItem(&self->ShellTextureIdItem, 2);
    cMenuItem__cMenuItem(&self->ModelTextureIdItem, 2);
    cMenuItem__cMenuItem(&self->EnableItem, 2);
    cMenuItem__cMenuItem(&self->SpaceItem, 2);
    cMenuItem__cMenuItem(&self->TitleItem, 2);
    cMenu__cMenu(self, flags);
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cShellRendererMenu_onGainFocus__FPv);
#ifdef SKIP_ASM
/**
 * Gives the "Shell Renderer Menu" debug menu focus: the base cMenu::onGainFocus with @p menuSys.
 *
 * @param menuSys  the menu system taking this menu
 */
void cShellRendererMenu::onGainFocus(cMenuSys* menuSys)
{
    cMenu::onGainFocus(menuSys);
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cShellRendererMenu_onLoseFocus__FPv);
#ifdef SKIP_ASM
/**
 * Takes focus away from the "Shell Renderer Menu" debug menu: the base cMenu::onLoseFocus.
 */
void cShellRendererMenu::onLoseFocus()
{
    cMenu::onLoseFocus();
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cScreenTintMenu_onGainFocus__FPv);
#ifdef SKIP_ASM
/**
 * Gives the "Screen Tint Menu" debug menu focus: the base cMenu::onGainFocus with @p menuSys.
 *
 * The "Visual Effects Main Menu" debug menu lists it as "Screen Tint".
 *
 * @param menuSys  the menu system taking this menu
 */
void cScreenTintMenu::onGainFocus(cMenuSys* menuSys)
{
    cMenu::onGainFocus(menuSys);
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cScreenTintMenu_onLoseFocus__FPv);
#ifdef SKIP_ASM
/**
 * Takes focus away from the "Screen Tint Menu" debug menu: the base cMenu::onLoseFocus.
 */
void cScreenTintMenu::onLoseFocus()
{
    cMenu::onLoseFocus();
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cShadowMenu__cShadowMenu);
#ifdef SKIP_ASM
/**
 * Destroys the "Shadow Menu" debug menu: its 11 embedded menu items in reverse order, then the cMenu base.
 *
 * Each item goes through the base cMenuItem destructor with flags 2, which only resets the item's vtable;
 * cMenu__cMenu() then frees the object when bit 0 of @p flags is set.
 *
 * The "Visual Effects Main Menu" lists it as "Shadow". __sti__visualeffectsmenu_cpp destroys the static instance
 * with an inlined copy of this body, so this out-of-line copy is reached through the menu's vtable.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cShadowMenu__cShadowMenu(cShadowMenu* self, int flags)
{
    cMenuItem__cMenuItem(&self->EndUVItem, 2);
    cMenuItem__cMenuItem(&self->StartUVItem, 2);
    cMenuItem__cMenuItem(&self->IntensityItem, 2);
    cMenuItem__cMenuItem(&self->LengthItem, 2);
    cMenuItem__cMenuItem(&self->ShadowDirZItem, 2);
    cMenuItem__cMenuItem(&self->ShadowDirYItem, 2);
    cMenuItem__cMenuItem(&self->ShadowDirXItem, 2);
    cMenuItem__cMenuItem(&self->ShowShadowPolysItem, 2);
    cMenuItem__cMenuItem(&self->EnableItem, 2);
    cMenuItem__cMenuItem(&self->SpaceItem, 2);
    cMenuItem__cMenuItem(&self->TitleItem, 2);
    cMenu__cMenu(self, flags);
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cShadowMenu_onGainFocus__FPv);
#ifdef SKIP_ASM
/**
 * Gives the "Shadow Menu" debug menu focus: the base cMenu::onGainFocus with @p menuSys.
 *
 * The "Visual Effects Main Menu" debug menu lists it as "Shadow".
 *
 * @param menuSys  the menu system taking this menu
 */
void cShadowMenu::onGainFocus(cMenuSys* menuSys)
{
    cMenu::onGainFocus(menuSys);
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cShadowMenu_onLoseFocus__FPv);
#ifdef SKIP_ASM
/**
 * Takes focus away from the "Shadow Menu" debug menu: the base cMenu::onLoseFocus.
 */
void cShadowMenu::onLoseFocus()
{
    cMenu::onLoseFocus();
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cSnowSurfaceMenu__cSnowSurfaceMenu);
#ifdef SKIP_ASM
/**
 * Destroys the "Snow Surface Menu" debug menu: its 9 embedded menu items in reverse order, then the cMenu base.
 *
 * Each item goes through the base cMenuItem destructor with flags 2, which only resets the item's vtable;
 * cMenu__cMenu() then frees the object when bit 0 of @p flags is set.
 *
 * The "Visual Effects Main Menu" lists it as "Snow Surface". __sti__visualeffectsmenu_cpp destroys the static
 * instance with an inlined copy of this body, so this out-of-line copy is reached through the menu's vtable.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cSnowSurfaceMenu__cSnowSurfaceMenu(cSnowSurfaceMenu* self, int flags)
{
    cMenuItem__cMenuItem(&self->MaxColourScaleItem, 2);
    cMenuItem__cMenuItem(&self->MinColourScaleItem, 2);
    cMenuItem__cMenuItem(&self->NoiseItem, 2);
    cMenuItem__cMenuItem(&self->BumpItem, 2);
    cMenuItem__cMenuItem(&self->BaseItem, 2);
    cMenuItem__cMenuItem(&self->EnablePatchReflectItem, 2);
    cMenuItem__cMenuItem(&self->EnableItem, 2);
    cMenuItem__cMenuItem(&self->SpaceItem, 2);
    cMenuItem__cMenuItem(&self->TitleItem, 2);
    cMenu__cMenu(self, flags);
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cSnowSurfaceMenu_onGainFocus__FPv);
#ifdef SKIP_ASM
/**
 * Gives the "Snow Surface Menu" debug menu focus: the base cMenu::onGainFocus with @p menuSys.
 *
 * The "Visual Effects Main Menu" debug menu lists it as "Snow Surface".
 *
 * @param menuSys  the menu system taking this menu
 */
void cSnowSurfaceMenu::onGainFocus(cMenuSys* menuSys)
{
    cMenu::onGainFocus(menuSys);
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cSnowSurfaceMenu_onLoseFocus__FPv);
#ifdef SKIP_ASM
/**
 * Takes focus away from the "Snow Surface Menu" debug menu: the base cMenu::onLoseFocus.
 */
void cSnowSurfaceMenu::onLoseFocus()
{
    cMenu::onLoseFocus();
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cBoardTrailMenu_onGainFocus__FPv);
#ifdef SKIP_ASM
/**
 * Gives the "Board Trail Menu" debug menu focus: the base cMenu::onGainFocus with @p menuSys.
 *
 * The "Visual Effects Main Menu" debug menu lists it as "Board Trail".
 *
 * @param menuSys  the menu system taking this menu
 */
void cBoardTrailMenu::onGainFocus(cMenuSys* menuSys)
{
    cMenu::onGainFocus(menuSys);
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cBoardTrailMenu_onLoseFocus__FPv);
#ifdef SKIP_ASM
/**
 * Takes focus away from the "Board Trail Menu" debug menu: the base cMenu::onLoseFocus.
 */
void cBoardTrailMenu::onLoseFocus()
{
    cMenu::onLoseFocus();
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cFlagsMenu__cFlagsMenu);
#ifdef SKIP_ASM
/**
 * Destroys the "Flags Menu" debug menu: its 4 embedded menu items in reverse order, then the cMenu base.
 *
 * Each item goes through the base cMenuItem destructor with flags 2, which only resets the item's vtable;
 * cMenu__cMenu() then frees the object when bit 0 of @p flags is set.
 *
 * The "Visual Effects Main Menu" lists it as "Flags". __sti__visualeffectsmenu_cpp destroys the static instance
 * with an inlined copy of this body, so this out-of-line copy is reached through the menu's vtable.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cFlagsMenu__cFlagsMenu(cFlagsMenu* self, int flags)
{
    cMenuItem__cMenuItem(&self->EnableRenderItem, 2);
    cMenuItem__cMenuItem(&self->EnableUpdateItem, 2);
    cMenuItem__cMenuItem(&self->SpaceItem, 2);
    cMenuItem__cMenuItem(&self->TitleItem, 2);
    cMenu__cMenu(self, flags);
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cFlagsMenu_onGainFocus__FPv);
#ifdef SKIP_ASM
/**
 * Gives the "Flags Menu" debug menu focus: the base cMenu::onGainFocus with @p menuSys.
 *
 * The "Visual Effects Main Menu" debug menu lists it as "Flags".
 *
 * @param menuSys  the menu system taking this menu
 */
void cFlagsMenu::onGainFocus(cMenuSys* menuSys)
{
    cMenu::onGainFocus(menuSys);
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cFlagsMenu_onLoseFocus__FPv);
#ifdef SKIP_ASM
/**
 * Takes focus away from the "Flags Menu" debug menu: the base cMenu::onLoseFocus.
 */
void cFlagsMenu::onLoseFocus()
{
    cMenu::onLoseFocus();
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cPowerUpFXTogglesMenu_onGainFocus__FPv);
#ifdef SKIP_ASM
/**
 * Gives the "PowerUpFXToggles Menu" debug menu focus: the base cMenu::onGainFocus with @p menuSys.
 *
 * The "Visual Effects Main Menu" debug menu lists it as "Power Up Effects Toggles".
 *
 * @param menuSys  the menu system taking this menu
 */
void cPowerUpFXTogglesMenu::onGainFocus(cMenuSys* menuSys)
{
    cMenu::onGainFocus(menuSys);
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cPowerUpFXTogglesMenu_onLoseFocus__FPv);
#ifdef SKIP_ASM
/**
 * Takes focus away from the "PowerUpFXToggles Menu" debug menu: the base cMenu::onLoseFocus.
 */
void cPowerUpFXTogglesMenu::onLoseFocus()
{
    cMenu::onLoseFocus();
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cSnowfallTogglesMenu_onGainFocus__FPv);
#ifdef SKIP_ASM
/**
 * Gives the "Snowfall Toggles" debug menu focus: the base cMenu::onGainFocus with @p menuSys.
 *
 * The "Visual Effects Main Menu" debug menu lists it as "Snowfall Test Effects".
 *
 * @param menuSys  the menu system taking this menu
 */
void cSnowfallTogglesMenu::onGainFocus(cMenuSys* menuSys)
{
    cMenu::onGainFocus(menuSys);
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cSnowfallTogglesMenu_onLoseFocus__FPv);
#ifdef SKIP_ASM
/**
 * Takes focus away from the "Snowfall Toggles" debug menu: the base cMenu::onLoseFocus.
 */
void cSnowfallTogglesMenu::onLoseFocus()
{
    cMenu::onLoseFocus();
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cSplashTogglesMenu_onGainFocus__FPv);
#ifdef SKIP_ASM
/**
 * Gives the splash toggles menu focus: the base cMenu::onGainFocus with @p menuSys.
 *
 * @param menuSys  the menu system taking this menu
 */
void cSplashTogglesMenu::onGainFocus(cMenuSys* menuSys)
{
    cMenu::onGainFocus(menuSys);
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cSplashTogglesMenu_onLoseFocus__FPv);
#ifdef SKIP_ASM
/**
 * Takes focus away from the splash toggles menu: the base cMenu::onLoseFocus.
 */
void cSplashTogglesMenu::onLoseFocus()
{
    cMenu::onLoseFocus();
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cTubeMenu__cTubeMenu);
#ifdef SKIP_ASM
/**
 * Destroys the "Tube Menu" debug menu: its 8 embedded menu items in reverse order, then the cMenu base.
 *
 * Each item goes through the base cMenuItem destructor with flags 2, which only resets the item's vtable;
 * cMenu__cMenu() then frees the object when bit 0 of @p flags is set.
 *
 * The "Visual Effects Main Menu" lists it as "Tube Effects". __sti__visualeffectsmenu_cpp destroys the static
 * instance with an inlined copy of this body, so this out-of-line copy is reached through the menu's vtable.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cTubeMenu__cTubeMenu(cTubeMenu* self, int flags)
{
    cMenuItem__cMenuItem(&self->BItem, 2);
    cMenuItem__cMenuItem(&self->GItem, 2);
    cMenuItem__cMenuItem(&self->RItem, 2);
    cMenuItem__cMenuItem(&self->ScaleHeightItem, 2);
    cMenuItem__cMenuItem(&self->ScaleWidthItem, 2);
    cMenuItem__cMenuItem(&self->EnableItem, 2);
    cMenuItem__cMenuItem(&self->SpaceItem, 2);
    cMenuItem__cMenuItem(&self->TitleItem, 2);
    cMenu__cMenu(self, flags);
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cTubeMenu_onGainFocus__FPv);
#ifdef SKIP_ASM
/**
 * Gives the "Tube Menu" debug menu focus: the base cMenu::onGainFocus with @p menuSys.
 *
 * The "Visual Effects Main Menu" debug menu lists it as "Tube Effects".
 *
 * @param menuSys  the menu system taking this menu
 */
void cTubeMenu::onGainFocus(cMenuSys* menuSys)
{
    cMenu::onGainFocus(menuSys);
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cTubeMenu_onLoseFocus__FPv);
#ifdef SKIP_ASM
/**
 * Takes focus away from the "Tube Menu" debug menu: the base cMenu::onLoseFocus.
 */
void cTubeMenu::onLoseFocus()
{
    cMenu::onLoseFocus();
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cPathArrowMenu_onGainFocus__FPv);
#ifdef SKIP_ASM
/**
 * Gives the "PathArrow Menu" debug menu focus: the base cMenu::onGainFocus with @p menuSys.
 *
 * The "Visual Effects Main Menu" debug menu lists it as "Path Arrow Effects".
 *
 * @param menuSys  the menu system taking this menu
 */
void cPathArrowMenu::onGainFocus(cMenuSys* menuSys)
{
    cMenu::onGainFocus(menuSys);
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cPathArrowMenu_onLoseFocus__FPv);
#ifdef SKIP_ASM
/**
 * Takes focus away from the "PathArrow Menu" debug menu: the base cMenu::onLoseFocus.
 */
void cPathArrowMenu::onLoseFocus()
{
    cMenu::onLoseFocus();
}
#endif

extern "C" void __sti__visualeffectsmenu_cpp(int, int);

//99.38%
INCLUDE_ASM("main/debugmenu", func_002501A8__FPv);
#ifdef SKIP_ASM
/**
 * Runs the visual effects menu unit's static constructors: calls __sti__visualeffectsmenu_cpp(1, 0xFFFF).
 *
 * It is entry +0x30 of the global constructor table __CTOR_LIST__ that __do_global_ctors (libgcc's __do_global_ctors) walks;
 * func_002501C8 is its destructor twin. The declared parameter is not used.
 */
void func_002501A8(void* self)
{
    __sti__visualeffectsmenu_cpp(1, 0xffff);
}
#endif

//99.38%
INCLUDE_ASM("main/debugmenu", func_002501C8__FPv);
#ifdef SKIP_ASM
/**
 * Runs the visual effects menu unit's static destructors: calls __sti__visualeffectsmenu_cpp(0, 0xFFFF).
 *
 * It is entry +0x14 of the global destructor table D_0043CEE4; func_002501A8 is its constructor twin. The declared
 * parameter is not used.
 */
void func_002501C8(void* self)
{
    __sti__visualeffectsmenu_cpp(0, 0xffff);
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cAvalancheMenu_cAvalancheMenu);
#ifdef SKIP_ASM
extern char str_Avalanche_Menu[];
extern char str_Brightness[];
extern char str_Use_Light_Map_Colour[];
extern char str_Use_End_Colour[];
extern char str_Square_Lerp_Value[];
extern char str_Min_Impact_Velocity[];
extern char str_Render_Emitters[];
extern char str_Render_N_Lines[];
extern char str_Trigger_Avalanche[];
extern char str_Update_Time_Step[];
extern char str_Rotational_Velocity_Scale[];
extern char str_Random_Bounce_Chance[];
extern char str_Random_Bounce_Velocity_Scale_XY[];
extern char str_Random_Bounce_Velocity_Scale_Z[];
extern char str_Random_Bounce_Velocity_Scale[];
extern char str_Avalanche_Id[];
extern char str_Velocity_Damping[];
extern char str_Normal_Velocity_Scale[];
extern char str_Forward_Velocity_Scale[];
extern char str_Normal_To_Forward_Scale[];
extern char str_Max_Velocity[];
extern char str_Num_Particles[];
extern char str_Default_Size[];
extern char str_Patch_Colour_Scale[];
extern char str_Patch_Colour_Scale_2[];
extern char str_Enable_b[];
extern char str_Recalc[];
extern char str_Save[];
extern char str_Load[];
extern char str_Update[];
extern char str_Gravity[];
extern char str_Damping[];
extern char str_Seed_b[];

/**
 * Builds the "Avalanche Menu" debug menu: a title, a spacer and 32 items for the avalanche effect: enable,
 * recalc, save and load, trigger, update step, bounce and velocity scales, particle count, size, colour
 * scales and seed.
 */
cAvalancheMenu::cAvalancheMenu()
    : TitleItem(str_Avalanche_Menu), SpaceItem(40), EnableItem(0, &cAvalanche::m_Enable, 0, 1, str_Enable_b),
      RecalcItem(1, &cAvalanche::m_Recalc, -1, 1, str_Recalc),
      BrightnessItem(2, &cAvalanche::m_Brightness, 0.0f, 4.0f, str_Brightness),
      UseLightMapColourItem(3, &cAvalanche::m_UseLightMapColour, 0, 1, str_Use_Light_Map_Colour),
      UseEndColourItem(4, &cAvalanche::m_UseEndColour, 0, 1, str_Use_End_Colour),
      SquareLerpItem(5, &cAvalanche::m_SquareLerp, 0, 1, str_Square_Lerp_Value),
      SaveItem(6, &cAvalanche::m_Save, 0, 1, str_Save), LoadItem(7, &cAvalanche::m_Load, 0, 1, str_Load),
      MinImpactVelocityItem(8, &cAvalanche::m_MinImpactVelocity, 0.0f, 120.0f, str_Min_Impact_Velocity),
      RenderEmittersItem(9, &cAvalanche::m_RenderEmitters, 0, 1, str_Render_Emitters),
      RenderLinesItem(10, &cAvalanche::m_RenderLines, 0, 0x3F, str_Render_N_Lines),
      TriggerItem(11, &cAvalanche::m_Trigger, -1, 1, str_Trigger_Avalanche),
      UpdateItem(0xC, &cAvalanche::m_Update, -1, 1, str_Update),
      UpdateTimeStepItem(13, &cAvalanche::m_UpdateTimeStep, 0.0f, 1.0f, str_Update_Time_Step),
      RotationalVelocityScaleItem(0xE, &cAvalanche::m_RotationalVelocityScale, 0.0f, 1000.0f,
          str_Rotational_Velocity_Scale),
      RandomBounceChanceItem(0xF, &cAvalanche::m_RandomBounceChance, 0.0f, 1.0f, str_Random_Bounce_Chance),
      RandomBounceVelocityScaleXYItem(0x10, &cAvalanche::m_RandomBounceVelocityScaleXY, 0.0f, 1000.0f,
          str_Random_Bounce_Velocity_Scale_XY),
      RandomBounceVelocityScaleZItem(17, &cAvalanche::m_RandomBounceVelocityScaleZ, 0.0f, 1000.0f,
          str_Random_Bounce_Velocity_Scale_Z),
      RandomBounceVelocityScaleItem(18, &cAvalanche::m_RandomBounceVelocityScale, 1.0f, 1000.0f,
          str_Random_Bounce_Velocity_Scale),
      AvalancheIdItem(19, &cAvalanche::m_AvalancheId, 0, 1000, str_Avalanche_Id),
      GravityItem(20, &cAvalanche::m_Gravity, 0.0f, 127.0f, str_Gravity),
      VelocityDampingItem(21, &cAvalanche::m_VelocityDamping, 0.0f, 1.0f, str_Velocity_Damping),
      NormalVelocityScaleItem(22, &cAvalanche::m_NormalVelocityScale, 0.0f, 1.0f, str_Normal_Velocity_Scale),
      ForwardVelocityScaleItem(23, &cAvalanche::m_ForwardVelocityScale, 0.0f, 1.0f, str_Forward_Velocity_Scale),
      NormalToForwardScaleItem(0x18, &cAvalanche::m_NormalToForwardScale, 0.0f, 1.0f, str_Normal_To_Forward_Scale),
      MaxVelocityItem(25, &cAvalanche::m_MaxVelocity, 1.0f, 119.0f, str_Max_Velocity),
      DampingItem(26, &cAvalanche::m_Damping, 0.0f, 1.0f, str_Damping),
      NumParticlesItem(27, &cAvalanche::m_NumParticles, 1, 0x400, str_Num_Particles),
      DefaultSizeItem(0x1C, &cAvalanche::m_DefaultSize, 1.0f, 1000.0f, str_Default_Size),
      PatchColourScaleItem(29, &cAvalanche::m_PatchColourScale, 0.0f, 10.0f, str_Patch_Colour_Scale),
      PatchColourScale2Item(0x1E, &cAvalanche::m_PatchColourScale2, 0.0f, 10.0f, str_Patch_Colour_Scale_2),
      SeedItem(0x1F, &cAvalanche::m_Seed, -1.0f, 1000.0f, str_Seed_b)
{
    addItem(&TitleItem, -1);
    addItem(&SpaceItem, -1);
    addItem(&EnableItem, -1);
    addItem(&RecalcItem, -1);
    addItem(&BrightnessItem, -1);
    addItem(&UseLightMapColourItem, -1);
    addItem(&UseEndColourItem, -1);
    addItem(&SquareLerpItem, -1);
    addItem(&SaveItem, -1);
    addItem(&LoadItem, -1);
    addItem(&MinImpactVelocityItem, -1);
    addItem(&RenderEmittersItem, -1);
    addItem(&RenderLinesItem, -1);
    addItem(&TriggerItem, -1);
    addItem(&UpdateItem, -1);
    addItem(&UpdateTimeStepItem, -1);
    addItem(&RotationalVelocityScaleItem, -1);
    addItem(&RandomBounceChanceItem, -1);
    addItem(&RandomBounceVelocityScaleXYItem, -1);
    addItem(&RandomBounceVelocityScaleZItem, -1);
    addItem(&RandomBounceVelocityScaleItem, -1);
    addItem(&AvalancheIdItem, -1);
    addItem(&GravityItem, -1);
    addItem(&VelocityDampingItem, -1);
    addItem(&NormalVelocityScaleItem, -1);
    addItem(&ForwardVelocityScaleItem, -1);
    addItem(&NormalToForwardScaleItem, -1);
    addItem(&MaxVelocityItem, -1);
    addItem(&DampingItem, -1);
    addItem(&NumParticlesItem, -1);
    addItem(&DefaultSizeItem, -1);
    addItem(&PatchColourScaleItem, -1);
    addItem(&PatchColourScale2Item, -1);
    addItem(&SeedItem, -1);
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cAIVisualEffectsMainMenu_cAIVisualEffectsMainMenu);
#ifdef SKIP_ASM
extern char str_AIVisual_Effects_Main_Menu[];
extern char str_Avalanche_Effects[];

/**
 * Builds the "AIVisual Effects Main Menu" debug menu, whose only entry opens the avalanche effects menu.
 */
cAIVisualEffectsMainMenu::cAIVisualEffectsMainMenu()
    : TitleItem(str_AIVisual_Effects_Main_Menu), SpaceItem(40),
      AvalancheItem((cMenu*)__AvalancheMenu, str_Avalanche_Effects)
{
    addItem(&AvalancheItem, -1);
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cAIVisualEffectsMainMenu_onGainFocus__FPv);
#ifdef SKIP_ASM
/**
 * Gives the "AIVisual Effects Main Menu" debug menu focus: the base cMenu::onGainFocus with @p menuSys.
 *
 * @param menuSys  the menu system taking this menu
 */
void cAIVisualEffectsMainMenu::onGainFocus(cMenuSys* menuSys)
{
    cMenu::onGainFocus(menuSys);
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cAIVisualEffectsMainMenu_onLoseFocus__FPv);
#ifdef SKIP_ASM
/**
 * Takes focus away from the "AIVisual Effects Main Menu" debug menu: the base cMenu::onLoseFocus.
 */
void cAIVisualEffectsMainMenu::onLoseFocus()
{
    cMenu::onLoseFocus();
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", func_00250AA0);
#ifdef SKIP_ASM
/**
 * Does nothing and returns its first argument: an empty variadic function, the same body as func_0024D6D0.
 *
 * It only spills the remaining integer argument registers and the float argument registers to its frame before
 * returning.
 *
 * @return @p self
 */
extern "C" void* func_00250AA0(void* self, ...)
{
    return self;
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cAvalancheMenu__cAvalancheMenu);
#ifdef SKIP_ASM
/**
 * Destroys the "Avalanche Menu" debug menu: its 34 embedded menu items in reverse order, then the cMenu base.
 *
 * Each item goes through the base cMenuItem destructor with flags 2, which only resets the item's vtable;
 * cMenu__cMenu() then frees the object when bit 0 of @p flags is set.
 *
 * The "AIVisual Effects Main Menu" lists it as "Avalanche Effects". __sti__aivisualeffectsmenu_cpp calls it with
 * flags 2 to destroy the static instance at exit.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cAvalancheMenu__cAvalancheMenu(cAvalancheMenu* self, int flags)
{
    cMenuItem__cMenuItem(&self->SeedItem, 2);
    cMenuItem__cMenuItem(&self->PatchColourScale2Item, 2);
    cMenuItem__cMenuItem(&self->PatchColourScaleItem, 2);
    cMenuItem__cMenuItem(&self->DefaultSizeItem, 2);
    cMenuItem__cMenuItem(&self->NumParticlesItem, 2);
    cMenuItem__cMenuItem(&self->DampingItem, 2);
    cMenuItem__cMenuItem(&self->MaxVelocityItem, 2);
    cMenuItem__cMenuItem(&self->NormalToForwardScaleItem, 2);
    cMenuItem__cMenuItem(&self->ForwardVelocityScaleItem, 2);
    cMenuItem__cMenuItem(&self->NormalVelocityScaleItem, 2);
    cMenuItem__cMenuItem(&self->VelocityDampingItem, 2);
    cMenuItem__cMenuItem(&self->GravityItem, 2);
    cMenuItem__cMenuItem(&self->AvalancheIdItem, 2);
    cMenuItem__cMenuItem(&self->RandomBounceVelocityScaleItem, 2);
    cMenuItem__cMenuItem(&self->RandomBounceVelocityScaleZItem, 2);
    cMenuItem__cMenuItem(&self->RandomBounceVelocityScaleXYItem, 2);
    cMenuItem__cMenuItem(&self->RandomBounceChanceItem, 2);
    cMenuItem__cMenuItem(&self->RotationalVelocityScaleItem, 2);
    cMenuItem__cMenuItem(&self->UpdateTimeStepItem, 2);
    cMenuItem__cMenuItem(&self->UpdateItem, 2);
    cMenuItem__cMenuItem(&self->TriggerItem, 2);
    cMenuItem__cMenuItem(&self->RenderLinesItem, 2);
    cMenuItem__cMenuItem(&self->RenderEmittersItem, 2);
    cMenuItem__cMenuItem(&self->MinImpactVelocityItem, 2);
    cMenuItem__cMenuItem(&self->LoadItem, 2);
    cMenuItem__cMenuItem(&self->SaveItem, 2);
    cMenuItem__cMenuItem(&self->SquareLerpItem, 2);
    cMenuItem__cMenuItem(&self->UseEndColourItem, 2);
    cMenuItem__cMenuItem(&self->UseLightMapColourItem, 2);
    cMenuItem__cMenuItem(&self->BrightnessItem, 2);
    cMenuItem__cMenuItem(&self->RecalcItem, 2);
    cMenuItem__cMenuItem(&self->EnableItem, 2);
    cMenuItem__cMenuItem(&self->SpaceItem, 2);
    cMenuItem__cMenuItem(&self->TitleItem, 2);
    cMenu__cMenu(self, flags);
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", __sti__aivisualeffectsmenu_cpp);
#ifdef SKIP_ASM
extern "C" void* cAvalancheMenu_cAvalancheMenu(cAvalancheMenu* self);

CFM_SAV_DECLARE(aivisualeffectsmenu)
WPR_DECLARE(aivisualeffectsmenu)

/**
 * Constructs or destroys the AI visual-effects debug menu's static objects (the g++ static initialisation and
 * destruction routine of aivisualeffectsmenu.cpp).
 *
 * Acts only for the default priority. With @p init set it builds the same 56 four-float constants as
 * __sti__visualeffectsmenu_cpp (its own copies at cfm_sav_*), zeroes kNullNameField_aivisualeffectsmenu and
 * kNullNameField_aivisualeffectsmenu_word1, numbers the 14 key objects kWPR_* from 0 to 13 and constructs the static
 * "Avalanche Menu" at __AvalancheMenu. With @p init clear it destroys that menu with flags 2 (no free).
 *
 * @param init  nonzero to construct the static objects, 0 to destroy them
 * @param prio  initialisation priority; nothing happens unless it is DEFAULT_INIT_PRIORITY
 */
extern "C" void __sti__aivisualeffectsmenu_cpp(int init, int prio)
{
    if (prio == DEFAULT_INIT_PRIORITY) {
        if (init != 0) {
            CFM_SAV_CONSTRUCT(aivisualeffectsmenu);
            kNullNameField_aivisualeffectsmenu_word1 = 0;
            kNullNameField_aivisualeffectsmenu = 0;
            WPR_CONSTRUCT(aivisualeffectsmenu);
            cAvalancheMenu_cAvalancheMenu((cAvalancheMenu*)__AvalancheMenu);
        } else {
            cAvalancheMenu__cAvalancheMenu((cAvalancheMenu*)__AvalancheMenu, 2);
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cAvalancheMenu_onGainFocus__FPv);
#ifdef SKIP_ASM
/**
 * Gives the "Avalanche Menu" debug menu focus: the base cMenu::onGainFocus with @p menuSys.
 *
 * The "AIVisual Effects Main Menu" debug menu lists it as "Avalanche Effects".
 *
 * @param menuSys  the menu system taking this menu
 */
void cAvalancheMenu::onGainFocus(cMenuSys* menuSys)
{
    cMenu::onGainFocus(menuSys);
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cAvalancheMenu_onLoseFocus__FPv);
#ifdef SKIP_ASM
/**
 * Takes focus away from the "Avalanche Menu" debug menu: the base cMenu::onLoseFocus.
 */
void cAvalancheMenu::onLoseFocus()
{
    cMenu::onLoseFocus();
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", cAIVisualEffectsMainMenu__cAIVisualEffectsMainMenu);
#ifdef SKIP_ASM
/**
 * Destroys the "AIVisual Effects Main Menu" debug menu: its 3 embedded menu items in reverse order, then the
 * cMenu base.
 *
 * The items are the title, the spacer and the sub-menu link to the "Avalanche Menu". Each item goes through the
 * base cMenuItem destructor with flags 2, which only resets the item's vtable; cMenu__cMenu() then frees the
 * object when bit 0 of @p flags is set.
 *
 * No direct call is known: it is reached through the destructor slot of the menu's vtable.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cAIVisualEffectsMainMenu__cAIVisualEffectsMainMenu(cAIVisualEffectsMainMenu* self, int flags)
{
    cMenuItem__cMenuItem(&self->AvalancheItem, 2);
    cMenuItem__cMenuItem(&self->SpaceItem, 2);
    cMenuItem__cMenuItem(&self->TitleItem, 2);
    cMenu__cMenu(self, flags);
}
#endif

extern "C" void __sti__aivisualeffectsmenu_cpp(int, int);

//99.38%
INCLUDE_ASM("main/debugmenu", func_00251690__FPv);
#ifdef SKIP_ASM
/**
 * Runs the AI visual effects menu unit's static constructors: calls __sti__aivisualeffectsmenu_cpp(1, 0xFFFF).
 *
 * It is entry +0x34 of the global constructor table __CTOR_LIST__; func_002516B0 is its destructor twin. The declared
 * parameter is not used.
 */
void func_00251690(void* self)
{
    __sti__aivisualeffectsmenu_cpp(1, 0xffff);
}
#endif

//99.38%
INCLUDE_ASM("main/debugmenu", func_002516B0__FPv);
#ifdef SKIP_ASM
/**
 * Runs the AI visual effects menu unit's static destructors: calls __sti__aivisualeffectsmenu_cpp(0, 0xFFFF).
 *
 * It is entry +0x18 of the global destructor table D_0043CEE4; func_00251690 is its constructor twin. The declared
 * parameter is not used.
 */
void func_002516B0(void* self)
{
    __sti__aivisualeffectsmenu_cpp(0, 0xffff);
}
#endif

//100%
INCLUDE_ASM("main/debugmenu", MEM_initblock);
#ifdef SKIP_ASM
/**
 * Writes a memory-manager block header: the "MB" magic (0x424D), flags, size and the next and previous
 * blocks.
 *
 * Belongs to the memory manager (its only callers are in mem/memstd); the name and header-size arguments are
 * not
 * stored.
 *
 * @param name  the heap name (unused)
 * @param size  block size in bytes, excluding the 16-byte header
 * @param infoSize  the heap's extra header size (unused)
 * @param flags  block flags
 * @param prev  the previous block
 * @param next  the next block
 * @return @p size + 16, the block's size with its header (declared as a pointer)
 */
extern "C" void* MEM_initblock(void* self, int name, void* size, int infoSize, short flags, int prev, int next)
{
    *(short*)self = 16973;
    *(short*)((char*)self + 0x2) = flags;
    *(int*)((char*)self + 0x4) = (int)size;
    *(int*)((char*)self + 0x8) = next;
    *(int*)((char*)self + 0xc) = prev;
    return (char*)size + 0x10;
}
#endif


//100%
INCLUDE_ASM("main/debugmenu", clearMemClassBuffer);
#ifdef SKIP_ASM
extern "C" void MEM_fill(void* dst, int val, int n);
extern char memclass[];

/**
 * Clears the 256-byte buffer memclass with MEM_fill.
 */
extern "C" void clearMemClassBuffer(void)
{
    MEM_fill(memclass, 0, 0x100);
}
#endif
