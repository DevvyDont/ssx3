#ifdef SKIP_ASM
// The inline functions whose copies the HEADER_INCLUDE_ASM lines ask for: the menus' destructors and focus functions.
#pragma implementation "debugmenu.h"
#endif
#include "common.h"
#include "main/debugmenu.h"
#include "main/visualeffectsmenutext.h"
#include "placementnew.h"
#include "util/cfm_sav.h"
#include "worldpainter/regiontypes.h"
#include "visualfx/avalanche.h"
#include "visualfx/visualeffectsman.h"

//100%
INCLUDE_ASM("main/visualeffectsmenu", __18cRenderTogglesMenu);
#ifdef SKIP_ASM
// What the renderer draws, part by part, and which statistics it shows.
cRenderTogglesMenu::cRenderTogglesMenu()
    : TitleItem(str_Render_Toggles_Menu), SpaceItem(40),
      AIUpdatesPerRenderItem(0, &cRenderToggles::m_AIUpdatesPerRender, 0, 60, str_AI_Frames_per_Render_Frame),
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
      DisableMeshesItem(12, &cRenderToggles::m_DisableMeshes, 0, 1, str_Disable_Meshes),
      DisableMeshReflectionItem(13, &cRenderToggles::m_DisableMeshReflection, 0, 1, str_Disable_Mesh_Reflection),
      DisableStaticEmittersItem(14, &cRenderToggles::m_DisableStaticEmitters, 0, 1, str_Disable_Static_Emitters),
      DisableDynamicEmittersItem(15, &cRenderToggles::m_DisableDynamicEmitters, 0, 1, str_Disable_Dynamic_Emitters),
      DisableDynamicColourEmittersItem(16, &cRenderToggles::m_DisableDynamicColourEmitters, 0, 1,
          str_Disable_Dynamic_Colour_Emitters),
      DisableSpritesItem(17, &cRenderToggles::m_DisableSprites, 0, 1, str_Disable_Sprites),
      Disable3DSpritesItem(18, &cRenderToggles::m_Disable3DSprites, 0, 1, str_Disable_3D_Sprites),
      DisableTextureRectsItem(19, &cRenderToggles::m_DisableTextureRects, 0, 1, str_Disable_Texture_Rects),
      DisablePlayerStripsItem(20, &cRenderToggles::m_DisablePlayerStrips, 0, 1, str_Disable_Player_Strips),
      DisableShadowsItem(21, &cRenderToggles::m_DisableShadows, 0, 1, str_Disable_Shadows),
      DisableBoardTrailItem(22, &cRenderToggles::m_DisableBoardTrail, 0, 1, str_Disable_Board_Trail),
      DisableAIBoardTrailItem(23, &cRenderToggles::m_DisableAIBoardTrail, 0, 1, str_Disable_AI_Board_Trail),
      DisableVisibilityRectsItem(24, &cRenderToggles::m_DisableVisibilityRects, 0, 1, str_Disable_Visibility_Rects),
      DisableSnowFallItem(25, &cRenderToggles::m_DisableSnowFall, 0, 1, str_Disable_Snowfall),
      DisableBoardWakeItem(26, &cRenderToggles::m_DisableBoardWake, 0, 1, str_Disable_Board_Wake),
      DisableSkyBoxItem(27, &cRenderToggles::m_DisableSkyBox, 0, 1, str_Disable_Sky_Box),
      DisableCharacterSpecularItem(28, &cRenderToggles::m_DisableCharacterSpecular, 0, 1,
          str_Disable_Character_Specular),
      DisableAIVisualFXItem(29, &cRenderToggles::m_DisableAIVisualFX, 0, 1, str_Disable_AI_Visual_FX),
      DisableBoundingBoxesItem(30, &cRenderToggles::m_DisableBoundingBoxes, 0, 1, str_Disable_Bounding_Boxes),
      UseReflectionVectorItem(31, &cRenderToggles::m_UseReflectionVector, 0, 1,
          str_Use_Reflection_Vector_for_Sphere_Map),
      DisableHUDItem(32, &cRenderToggles::m_DisableHUD, 0, 1, str_Disable_HUD_elements),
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
    addItem(&TitleItem);
    addItem(&SpaceItem);
    addItem(&AIUpdatesPerRenderItem);
    addItem(&DisplayRenderStatsItem);
    addItem(&ResetStatsItem);
    addItem(&UseSmallTexture0Item);
    addItem(&UseSmallTexture1Item);
    addItem(&DisablePatchesItem);
    addItem(&DisablePatchReflectionItem);
    addItem(&DisablePatchShadowItem);
    addItem(&DisableSparklesItem);
    addItem(&DisableLineStripsItem);
    addItem(&DisableTriStripsItem);
    addItem(&DisableTransformStripsItem);
    addItem(&DisableMeshesItem);
    addItem(&DisableMeshReflectionItem);
    addItem(&DisableStaticEmittersItem);
    addItem(&DisableDynamicEmittersItem);
    addItem(&DisableDynamicColourEmittersItem);
    addItem(&DisableSpritesItem);
    addItem(&Disable3DSpritesItem);
    addItem(&DisableTextureRectsItem);
    addItem(&DisablePlayerStripsItem);
    addItem(&DisableShadowsItem);
    addItem(&DisableBoardTrailItem);
    addItem(&DisableAIBoardTrailItem);
    addItem(&DisableVisibilityRectsItem);
    addItem(&DisableSnowFallItem);
    addItem(&DisableBoardWakeItem);
    addItem(&DisableSkyBoxItem);
    addItem(&DisableCharacterSpecularItem);
    addItem(&DisableAIVisualFXItem);
    addItem(&DisableBoundingBoxesItem);
    addItem(&UseReflectionVectorItem);
    addItem(&DisableHUDItem);
    addItem(&TestTunnelItem);
    addItem(&ParticleSizeScaleItem);
    addItem(&TestSurfaceTypesItem);
    addItem(&SoftwareDynamicParticleSystemsItem);
    addItem(&TempIntItem);
    addItem(&Prog2xItem);
    addItem(&Prog2yItem);
    addItem(&Prog2zItem);
    addItem(&Prog2wItem);
    addItem(&DebugInfoItem);
    addItem(&DebugNISMemInfoItem);
    addItem(&DebugGameModeInfoItem);
    addItem(&ProfileIndividualFXItem);
    addItem(&ShowSurfaceTypesItem);
}
#endif

//100%
INCLUDE_ASM("main/visualeffectsmenu", __22cVisualEffectsTestMenu);
#ifdef SKIP_ASM
// Moves, scales and tints one HUD element or world painter layer, to try values by eye.
cVisualEffectsTestMenu::cVisualEffectsTestMenu()
    : TitleItem(str_Visual_Effects_Test_Menu), SpaceItem(40),
      HUDEnableItem(0, &cVisualEffectsTest::m_HUDEnable, 0, 1, str_Show_All_HUD_Graphics),
      ShowCurrentElementItem(1, &cVisualEffectsTest::m_ShowCurrentElement, 0, 1, str_Show_Current_Element),
      HUDPrintItem(2, &cVisualEffectsTest::m_HUDPrint, 0, 1, str_Output_HUD_Data),
      CurrElementItem(3, &cVisualEffectsTest::m_CurrElement, 0, 1000, str_Current_Element_Id),
      PositionXItem(4, &cVisualEffectsTest::m_PositionX, -640, 640, str_Position_X),
      PositionYItem(5, &cVisualEffectsTest::m_PositionY, -480, 480, str_Position_Y),
      SizeXItem(6, &cVisualEffectsTest::m_SizeX, -640, 640, str_Size_X),
      SizeYItem(7, &cVisualEffectsTest::m_SizeY, -640, 640, str_Size_Y),
      ScaleXItem(8, &cVisualEffectsTest::m_ScaleX, -1, 1000, str_Scale_X),
      ScaleYItem(9, &cVisualEffectsTest::m_ScaleY, -1, 1000, str_Scale_Y),
      AlphaItem(10, &cVisualEffectsTest::m_Alpha, -255, 255, str_Alpha),
      RedItem(11, &cVisualEffectsTest::m_Red, -255, 255, str_Red),
      GreenItem(12, &cVisualEffectsTest::m_Green, -255, 255, str_Green),
      BlueItem(13, &cVisualEffectsTest::m_Blue, -255, 255, str_Blue),
      LayerOffsetItem(14, &cVisualEffectsTest::m_LayerOffset, -16, 16, str_Layer_Offset),
      EnableItem(15, &cVisualEffectsTest::m_Enable, 0, 1, str_World_Painter_Display_Enable),
      LayerIdItem(16, &cVisualEffectsTest::m_LayerId, 0, 100, str_World_Painter_LayerId)
{
    addItem(&TitleItem);
    addItem(&SpaceItem);
    addItem(&HUDEnableItem);
    addItem(&ShowCurrentElementItem);
    addItem(&HUDPrintItem);
    addItem(&CurrElementItem);
    addItem(&PositionXItem);
    addItem(&PositionYItem);
    addItem(&SizeXItem);
    addItem(&SizeYItem);
    addItem(&ScaleXItem);
    addItem(&ScaleYItem);
    addItem(&AlphaItem);
    addItem(&RedItem);
    addItem(&GreenItem);
    addItem(&BlueItem);
    addItem(&LayerOffsetItem);
    addItem(&EnableItem);
    addItem(&LayerIdItem);
}
#endif

//100%
INCLUDE_ASM("main/visualeffectsmenu", __11cPlantsMenu);
#ifdef SKIP_ASM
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
    addItem(&TitleItem);
    addItem(&SpaceItem);
    addItem(&EnableItem);
    addItem(&SwayAmplitudeItem);
    addItem(&SwayOffsetItem);
    addItem(&BranchAmplitudeItem);
    addItem(&RotationAmplitudeItem);
    addItem(&PositionScaleItem);
    addItem(&SwayFrequencyItem);
    addItem(&RotationFrequencyItem);
    addItem(&BranchFrequencyItem);
    addItem(&BranchFrequency2Item);
    addItem(&SwayDirectionItem);
    addItem(&BranchDirectionItem);
}
#endif

//100%
INCLUDE_ASM("main/visualeffectsmenu", __14cLightGlowMenu);
#ifdef SKIP_ASM
// The glow around bright parts of the picture.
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
    addItem(&TitleItem);
    addItem(&SpaceItem);
    addItem(&EnableItem);
    addItem(&OverrideWPItem);
    addItem(&PS2CaptureSizeItem);
    addItem(&PS2MinIntensityItem);
    addItem(&PS2ModIntensityItem);
    addItem(&PS2CopyIntensityItem);
    addItem(&PS2FrameSrcScaleItem);
    addItem(&PS2FrameDstScaleItem);
    addItem(&PS2IntensityTex0Item);
    addItem(&PS2IntensityTex1Item);
    addItem(&PS2IntensityTex2Item);
    addItem(&PS2IntensityTex3Item);
    addItem(&PS2JitterTexItem);
    addItem(&PS2ShowTexturesItem);
    addItem(&SizeItem);
    addItem(&CutoffItem);
    addItem(&ColourPowerItem);
    addItem(&ColourScaleItem);
    addItem(&ColourAmbientItem);
    addItem(&SizePowerItem);
    addItem(&SizeScaleItem);
    addItem(&SizeAmbientItem);
    addItem(&FadeRateItem);
    addItem(&ClearAlphaItem);
    addItem(&IntensityRItem);
    addItem(&IntensityGItem);
    addItem(&IntensityBItem);
    addItem(&IntensityAItem);
    addItem(&IntensityScaleItem);
}
#endif

//100%
INCLUDE_ASM("main/visualeffectsmenu", __13cDepthFogMenu);
#ifdef SKIP_ASM
// Fog by distance.
cDepthFogMenu::cDepthFogMenu()
    : TitleItem(str_Depth_Fog_Menu), SpaceItem(40), EnableItem(0, &cDepthFog::m_Enable, 0, 1, str_Enable),
      OverrideWPItem(1, &cDepthFog::m_OverrideWP, 0, 1, str_Override_World_Painter),
      NearPlaneItem(2, &cDepthFog::m_NearPlane, 1.0f, 100000.0f, str_Near_Plane),
      FarPlaneItem(3, &cDepthFog::m_FarPlane, 1.0f, 100000.0f, str_Far_Plane),
      ExponentItem(4, &cDepthFog::m_Exponent, 0, 2, str_Exponent),
      DensityItem(5, &cDepthFog::m_Density, 0.0f, 100.0f, str_Density),
      XBoxDensityScaleItem(6, &cDepthFog::m_XBoxDensityScale, 0.0f, 1.0f, str_XBox_Skybox_Density_Scale),
      ColourItem(7, str_Colour, &cDepthFog::m_Colour)
{
    addItem(&TitleItem);
    addItem(&SpaceItem);
    addItem(&EnableItem);
    addItem(&OverrideWPItem);
    addItem(&NearPlaneItem);
    addItem(&FarPlaneItem);
    addItem(&ExponentItem);
    addItem(&DensityItem);
    addItem(&XBoxDensityScaleItem);
    addItem(&ColourItem);
}
#endif

//100%
INCLUDE_ASM("main/visualeffectsmenu", __14cHeightFogMenu);
#ifdef SKIP_ASM
// Fog by height.
cHeightFogMenu::cHeightFogMenu()
    : TitleItem(str_Height_Fog_Menu), SpaceItem(40), EnableItem(0, &cHeightFog::m_Enable, 0, 1, str_Enable),
      StartHeightItem(1, &cHeightFog::m_StartHeight, -100000.0f, 100000.0f, str_Start_Height),
      ThicknessItem(2, &cHeightFog::m_Thickness, 0.0001f, 10000.0f, str_Thickness)
{
    addItem(&TitleItem);
    addItem(&SpaceItem);
    addItem(&EnableItem);
    addItem(&StartHeightItem);
    addItem(&ThicknessItem);
}
#endif

//100%
INCLUDE_ASM("main/visualeffectsmenu", __17cDetailSystemMenu);
#ifdef SKIP_ASM
// The sparkles: how many, how large, how fast they spin. (Nothing here reads the XBox rows.)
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
    addItem(&TitleItem);
    addItem(&SpaceItem);
    addItem(&EnableItem);
    addItem(&SpinScaleItem);
    addItem(&PS2SparkleCountItem);
    addItem(&PS2SparkleSizeItem);
    addItem(&PS2MinSparkleSizeItem);
    addItem(&PS2MaxSparkleSizeItem);
    addItem(&XBoxNumSparklesItem);
    addItem(&XBoxSizeItem);
    addItem(&XBoxMinSizeItem);
    addItem(&XBoxMaxSizeItem);
}
#endif

//100%
INCLUDE_ASM("main/visualeffectsmenu", __18cShellRendererMenu);
#ifdef SKIP_ASM
// The shell renderer: how many shells, how far away, with which textures.
cShellRendererMenu::cShellRendererMenu()
    : TitleItem(str_Shell_Renderer_Menu), SpaceItem(40), EnableItem(0, &shellRenderer_enableFlag, 0, 1, str_Enable),
      ModelTextureIdItem(1, &shellRenderer_modelTextureId, 0, 200, str_Model_Texture_Id),
      ShellTextureIdItem(2, &shellRenderer_shellTextureId, 0, 200, str_Shell_Texture_Id),
      NearPlaneItem(3, &shellRenderer_nearPlane, 1, 10000, str_Near_Plane),
      FarPlaneItem(4, &shellRenderer_farPlane, 1, 10000, str_Far_Plane),
      DistScaleItem(5, &shellRenderer_distScale, 1, 100000, str_DistScale),
      DepthScaleItem(6, &shellRenderer_depthScale, 1e-05f, 2.0f, str_Depth_Scale),
      DepthBrightnessItem(7, &shellRenderer_depthBrightness, 0.0f, 1.0f, str_Depth_Brightness),
      MaxShellsItem(8, &shellRenderer_maxShells, 1, 64, str_Max_Shells)
{
    addItem(&TitleItem);
    addItem(&SpaceItem);
    addItem(&EnableItem);
    addItem(&ModelTextureIdItem);
    addItem(&ShellTextureIdItem);
    addItem(&NearPlaneItem);
    addItem(&FarPlaneItem);
    addItem(&DistScaleItem);
    addItem(&DepthScaleItem);
    addItem(&DepthBrightnessItem);
    addItem(&MaxShellsItem);
}
#endif

//100%
INCLUDE_ASM("main/visualeffectsmenu", __15cScreenTintMenu);
#ifdef SKIP_ASM
// The whole picture's tint.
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
      XNLerpItem(12, &cScreenTint::m_XNLerp, 0.0f, 2.0f, str_XN_Lerp),
      LightningEnableItem(13, &cScreenTint::m_LightningEnable, 0, 1, str_Enable_Lightning),
      FrameIdItem(14, &cScreenTint::m_FrameId, -1, 1000, str_Frame_Id),
      LightningChanceItem(15, &cScreenTint::m_LightningChance, 0.0f, 1.0f, str_Lightning_Chance),
      LightningFadeInItem(16, &cScreenTint::m_LightningFadeIn, 0, 600, str_Flash_Fade_In),
      LightningFadeOutItem(17, &cScreenTint::m_LightningFadeOut, 0, 600, str_Flash_Sustain),
      LightningFadeIn2Item(18, &cScreenTint::m_LightningFadeIn2, 0, 600, str_Inverse_Duration),
      LightningFadeIn3Item(19, &cScreenTint::m_LightningFadeIn3, 0, 600, str_Recover_Fade_In),
      LightningScaleItem(20, &cScreenTint::m_LightningScale, 0.0f, 2.0f, str_Flash_Scale),
      LightningScale2Item(21, &cScreenTint::m_LightningScale2, 0.0f, 2.0f, str_Inverse_Scale),
      LightningScale3Item(22, &cScreenTint::m_LightningScale3, 0.0f, 2.0f, str_Recover_Scale),
      LightningColourRItem(23, &cScreenTint::m_LightningColourR, 0.0f, 2.0f, str_Flash_Tint_Red),
      LightningColourGItem(24, &cScreenTint::m_LightningColourG, 0.0f, 2.0f, str_Flash_Tint_Green),
      LightningColourBItem(25, &cScreenTint::m_LightningColourB, 0.0f, 2.0f, str_Flash_Tint_Blue),
      LightningColour2RItem(26, &cScreenTint::m_LightningColour2R, 0.0f, 2.0f, str_Inverse_Tint_Red),
      LightningColour2GItem(27, &cScreenTint::m_LightningColour2G, 0.0f, 2.0f, str_Inverse_Tint_Green),
      LightningColour2BItem(28, &cScreenTint::m_LightningColour2B, 0.0f, 2.0f, str_Inverse_Tint_Blue),
      LightningColour3RItem(29, &cScreenTint::m_LightningColour3R, 0.0f, 2.0f, str_Recover_Tint_Red),
      LightningColour3GItem(30, &cScreenTint::m_LightningColour3G, 0.0f, 2.0f, str_Recover_Tint_Green),
      LightningColour3BItem(31, &cScreenTint::m_LightningColour3B, 0.0f, 2.0f, str_Recover_Tint_Blue),
      GammaEnableItem(32, &cScreenTint::m_GammaEnable, 0, 1, str_Gamma_Enable),
      GammaPowerItem(33, &cScreenTint::m_GammaPower, 0.0f, 2.0f, str_Gamma_Power),
      GammaColourRItem(34, &cScreenTint::m_GammaColourR, 0.0f, 2.0f, str_Gamma_Tint_Red),
      GammaColourGItem(35, &cScreenTint::m_GammaColourG, 0.0f, 2.0f, str_Gamma_Tint_Green),
      GammaColourBItem(36, &cScreenTint::m_GammaColourB, 0.0f, 2.0f, str_Gamma_Tint_Blue),
      GammaFillRItem(37, &cScreenTint::m_GammaFillR, 0.0f, 1.0f, str_Gamma_Fill_Red),
      GammaFillGItem(38, &cScreenTint::m_GammaFillG, 0.0f, 1.0f, str_Gamma_Fill_Green),
      GammaFillBItem(39, &cScreenTint::m_GammaFillB, 0.0f, 1.0f, str_Gamma_Fill_Blue)
{
    addItem(&TitleItem);
    addItem(&SpaceItem);
    addItem(&EnableItem);
    addItem(&OverrideWPItem);
    addItem(&DisplayValuesItem);
    addItem(&ColourRItem);
    addItem(&ColourGItem);
    addItem(&ColourBItem);
    addItem(&FillRItem);
    addItem(&FillGItem);
    addItem(&FillBItem);
    addItem(&XNColourRItem);
    addItem(&XNColourGItem);
    addItem(&XNColourBItem);
    addItem(&XNLerpItem);
    addItem(&LightningEnableItem);
    addItem(&FrameIdItem);
    addItem(&LightningChanceItem);
    addItem(&LightningFadeInItem);
    addItem(&LightningFadeOutItem);
    addItem(&LightningFadeIn2Item);
    addItem(&LightningFadeIn3Item);
    addItem(&LightningScaleItem);
    addItem(&LightningScale2Item);
    addItem(&LightningScale3Item);
    addItem(&LightningColourRItem);
    addItem(&LightningColourGItem);
    addItem(&LightningColourBItem);
    addItem(&LightningColour2RItem);
    addItem(&LightningColour2GItem);
    addItem(&LightningColour2BItem);
    addItem(&LightningColour3RItem);
    addItem(&LightningColour3GItem);
    addItem(&LightningColour3BItem);
    addItem(&GammaEnableItem);
    addItem(&GammaPowerItem);
    addItem(&GammaColourRItem);
    addItem(&GammaColourGItem);
    addItem(&GammaColourBItem);
    addItem(&GammaFillRItem);
    addItem(&GammaFillGItem);
    addItem(&GammaFillBItem);
}
#endif

//100%
INCLUDE_ASM("main/visualeffectsmenu", __11cShadowMenu);
#ifdef SKIP_ASM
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
    addItem(&TitleItem);
    addItem(&SpaceItem);
    addItem(&EnableItem);
    addItem(&ShowShadowPolysItem);
    addItem(&ShadowDirXItem);
    addItem(&ShadowDirYItem);
    addItem(&ShadowDirZItem);
    addItem(&LengthItem);
    addItem(&IntensityItem);
    addItem(&StartUVItem);
    addItem(&EndUVItem);
}
#endif

//100%
INCLUDE_ASM("main/visualeffectsmenu", __16cSnowSurfaceMenu);
#ifdef SKIP_ASM
cSnowSurfaceMenu::cSnowSurfaceMenu()
    : TitleItem(str_Snow_Surface_Menu), SpaceItem(40), EnableItem(0, &cSnowSurface::m_Enable, 0, 1, str_Enable),
      EnablePatchReflectItem(1, &cSnowSurface::m_EnablePatchReflect, 0, 1, str_Enable_Patch_Reflect),
      BaseItem(2, &cSnowSurface::m_Base, 0.0f, 32.0f, str_Base),
      BumpItem(3, &cSnowSurface::m_Bump, 0.0f, 32.0f, str_Bump),
      NoiseItem(4, &cSnowSurface::m_Noise, 0.0f, 32.0f, str_Noise),
      MinColourScaleItem(5, &cSnowSurface::m_MinColourScale, 0.0f, 3.0f, str_Min_Colour_Add),
      MaxColourScaleItem(6, &cSnowSurface::m_MaxColourScale, 0.0f, 3.0f, str_Max_Colour_Scale)
{
    addItem(&TitleItem);
    addItem(&SpaceItem);
    addItem(&EnableItem);
    addItem(&EnablePatchReflectItem);
    addItem(&BaseItem);
    addItem(&BumpItem);
    addItem(&NoiseItem);
    addItem(&MinColourScaleItem);
    addItem(&MaxColourScaleItem);
}
#endif

//100%
INCLUDE_ASM("main/visualeffectsmenu", __15cBoardTrailMenu);
#ifdef SKIP_ASM

// The track a board leaves in the snow.
cBoardTrailMenu::cBoardTrailMenu()
    : TitleItem(str_Board_Trail_Menu), SpaceItem(40), EnableItem(0, &cBoardTrail::m_Enable, 0, 1, str_Enable),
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
      NumFadeSegmentsItem(19, &cBoardTrail::m_NumFadeSegments, 0, 64, str_Num_Fade_Segments),
      DrawFixupLayerItem(20, &cBoardTrail::m_DrawFixupLayer, 0, 1, str_Draw_Fixup_Layer),
      UseSliceCapsItem(21, &cBoardTrail::m_UseSliceCaps, 0, 1, str_Use_Slice_Caps)
{
    addItem(&TitleItem);
    addItem(&SpaceItem);
    addItem(&EnableItem);
    addItem(&InnerWidthScaleItem);
    addItem(&OuterWidthScaleItem);
    addItem(&HeightScaleItem);
    addItem(&Depth2HeightScaleItem);
    addItem(&PackedDepthScaleItem);
    addItem(&LooseDepthScaleItem);
    addItem(&PowderDepthScaleItem);
    addItem(&DeepPowderDepthScaleItem);
    addItem(&TopBiasFrontItem);
    addItem(&TopBiasBehindItem);
    addItem(&TopBiasClearItem);
    addItem(&InnerPositionJitterItem);
    addItem(&BaseUItem);
    addItem(&InnerUItem);
    addItem(&OuterUItem);
    addItem(&OuterNormalOffsetItem);
    addItem(&InnerNormalOffsetItem);
    addItem(&BaseNormalOffsetItem);
    addItem(&NumFadeSegmentsItem);
    addItem(&DrawFixupLayerItem);
    addItem(&UseSliceCapsItem);
}
#endif

//100%
INCLUDE_ASM("main/visualeffectsmenu", __10cFlagsMenu);
#ifdef SKIP_ASM
cFlagsMenu::cFlagsMenu()
    : TitleItem(str_Flags_Menu), SpaceItem(40), EnableUpdateItem(0, &cFlags::m_EnableUpdate, 0, 1, str_EnableUpdate),
      EnableRenderItem(1, &cFlags::m_EnableRender, 0, 1, str_EnableRender)
{
    addItem(&TitleItem);
    addItem(&SpaceItem);
    addItem(&EnableUpdateItem);
    addItem(&EnableRenderItem);
}
#endif

//100%
INCLUDE_ASM("main/visualeffectsmenu", __21cPowerUpFXTogglesMenu);
#ifdef SKIP_ASM
// What a speed boost looks like: streamers and the blur.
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
      TestSpeedBoostRibbonItem(12, &cPowerUpFXToggles::m_TestSpeedBoostRibbon, 0, 1, str_Test_Speed_Boost_Ribbon),
      TestRedRibbonItem(13, &cPowerUpFXToggles::m_TestRedRibbon, 0, 1, str_Test_Red_Ribbon),
      TestOrangeRibbonItem(14, &cPowerUpFXToggles::m_TestOrangeRibbon, 0, 1, str_Test_Orange_Ribbon)
{
    addItem(&TitleItem);
    addItem(&SpaceItem);
    addItem(&EnableSpeedBoostStreamersItem);
    addItem(&EnableSpeedBoostScreenBlurItem);
    addItem(&SpeedBoostScreenBlurMaxPercentItem);
    addItem(&SpeedBoostScreenBlurIncreaseRateItem);
    addItem(&SpeedBoostScreenBlurDecreaseRateItem);
    addItem(&SpeedBoostMinSpeedItem);
    addItem(&SpeedBoostMaxSpeedItem);
    addItem(&MinSpeedBoostTimeBeforeBlurItem);
    addItem(&TestTrickBoostItem);
    addItem(&EnableSpeedBoostFXItem);
    addItem(&UberStateTestItem);
    addItem(&SuperUberStateTestItem);
    addItem(&TestSpeedBoostRibbonItem);
    addItem(&TestRedRibbonItem);
    addItem(&TestOrangeRibbonItem);
}
#endif

//100%
INCLUDE_ASM("main/visualeffectsmenu", __20cSnowfallTogglesMenu);
#ifdef SKIP_ASM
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
      SnowFlakeColourItem(9, str_Snow_Flake_Colour, &cSnowfallToggles::m_SnowFlakeColour),
      SnowFluffColourItem(10, str_Snow_Fluff_Colour, &cSnowfallToggles::m_SnowFluffColour),
      TestAdditiveItem(11, cSnowfallToggles::m_TestAdditive, 0, 1, str_Test_Additive_Snowfall)
{
    addItem(&TitleItem);
    addItem(&SpaceItem);
    addItem(&EnableTestItem);
    addItem(&TestSnowIntensityItem);
    addItem(&TestWindIntensityItem);
    addItem(&TestFlakeSizeItem);
    addItem(&TestWindRotationItem);
    addItem(&TestSnowFlurriesItem);
    addItem(&SnowGravityMultiplierItem);
    addItem(&SnowFluffItensityItem);
    addItem(&SnowFluffWindIntensityItem);
    addItem(&SnowFlakeColourItem);
    addItem(&SnowFluffColourItem);
    addItem(&TestAdditiveItem);
}
#endif

//100%
INCLUDE_ASM("main/visualeffectsmenu", __18cSplashTogglesMenu);
#ifdef SKIP_ASM
// Drops and ice crystals on the camera.
cSplashTogglesMenu::cSplashTogglesMenu()
    : TitleItem(str_Camera_Splash_Menu), SpaceItem(40), EnableItem(0, &cSplashToggles::m_Enable, 0, 1, str_Enable),
      RenderItem(1, &cSplashToggles::m_Render, 0, 1, str_Render),
      NumDropsItem(2, &cSplashToggles::m_NumDrops, 1, 30, str_Max_Drops),
      NumIceCrystalsItem(3, &cSplashToggles::m_NumIceCrystals, 1, 30, str_Max_Crystals),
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
      ImpactMultiplierItem(12, &cSplashToggles::m_ImpactMultiplier, 0.0f, 10.0f, str_Impact_Multiplier),
      LowestSnowfallAmountItem(13, &cSplashToggles::m_LowestSnowfallAmount, 0.0f, 10.0f, str_Lowest_Snowfall_Amount),
      SnowfallMultiplierItem(14, &cSplashToggles::m_SnowfallMultiplier, 0.0f, 10.0f, str_Snowfall_Multiplier),
      MinVelocityForPushoffItem(15, &cSplashToggles::m_MinVelocityForPushoff, 0.0f, 10.0f,
          str_Min_Velocity_For_Pushoff),
      DropMinLifeSpanItem(16, &cSplashToggles::m_DropMinLifeSpan, 0.0f, 100.0f, str_Drop_Min_Life_Span),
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
      DropMaxVelocityJiggleYItem(24, &cSplashToggles::m_DropMaxVelocityJiggleY, -10.0f, 10.0f,
          str_Drop_Max_Velocity_Jiggle_Y),
      DropMinSizeGrowthItem(25, &cSplashToggles::m_DropMinSizeGrowth, -10.0f, 10.0f, str_Drop_Min_Size_Growth),
      DropMaxSizeGrowthItem(26, &cSplashToggles::m_DropMaxSizeGrowth, -10.0f, 10.0f, str_Drop_Max_Size_Growth),
      DropMinPushOffSpeedItem(27, &cSplashToggles::m_DropMinPushOffSpeed, 0.0f, 10.0f, str_Drop_Min_Push_Off_Speed),
      DropMaxPushOffSpeedItem(28, &cSplashToggles::m_DropMaxPushOffSpeed, 0.0f, 10.0f, str_Drop_Max_Push_Off_Speed),
      DropMaxVelocityItem(29, &cSplashToggles::m_DropMaxVelocity, 0.0f, 100.0f, str_Drop_Maximum_Velocity),
      DropMinVelocityUsageItem(30, &cSplashToggles::m_DropMinVelocityUsage, 0.0f, 10.0f, str_Drop_Min_Velocity_Usage),
      DropMaxVelocityUsageItem(31, &cSplashToggles::m_DropMaxVelocityUsage, 0.0f, 10.0f, str_Drop_Max_Velocity_Usage),
      DropMaxRotationChangeItem(32, &cSplashToggles::m_DropMaxRotationChange, 0.0f, 720.0f,
          str_Crystal_Max_Rotation_Overall_Change),
      DropTintMinItem(33, str_Drop_Tint_Min, &cSplashToggles::m_DropTintMin),
      DropTintMaxItem(34, str_Drop_Tint_Max, &cSplashToggles::m_DropTintMax),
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
      CrystalMinSizeGrowthItem(48, &cSplashToggles::m_CrystalMinSizeGrowth, -10.0f, 10.0f,
          str_Crystal_Min_Size_Growth),
      CrystalMaxSizeGrowthItem(49, &cSplashToggles::m_CrystalMaxSizeGrowth, -10.0f, 10.0f, str_Crystal_Max_Size_Growth),
      CrystalMinPushOffSpeedItem(50, &cSplashToggles::m_CrystalMinPushOffSpeed, 0.0f, 10.0f,
          str_Crystal_Min_Push_Off_Speed),
      CrystalMaxPushOffSpeedItem(51, &cSplashToggles::m_CrystalMaxPushOffSpeed, 0.0f, 10.0f,
          str_Crystal_Max_Push_Off_Speed),
      CrystalMaxVelocityItem(52, &cSplashToggles::m_CrystalMaxVelocity, 0.0f, 100.0f, str_Crystal_Maximum_Velocity),
      CrystalMaxRotationChangeItem(53, &cSplashToggles::m_CrystalMaxRotationChange, 0.0f, 720.0f,
          str_Crystal_Max_Rotation_Overall_Change),
      CrystalTintMinItem(54, str_Crystal_Tint_Min, &cSplashToggles::m_CrystalTintMin),
      CrystalTintMaxItem(55, str_Crystal_Tint_Max, &cSplashToggles::m_CrystalTintMax)
{
    addItem(&TitleItem);
    addItem(&SpaceItem);
    addItem(&EnableItem);
    addItem(&RenderItem);
    addItem(&NumDropsItem);
    addItem(&NumIceCrystalsItem);
    addItem(&PercentageIceCrystalItem);
    addItem(&PercentageIceCrystalSpawnChanceItem);
    addItem(&IceCrystalMinGroupingItem);
    addItem(&IceCrystalMaxGroupingItem);
    addItem(&MaxSpawnPerCrystalItem);
    addItem(&FarthestImpactDistanceItem);
    addItem(&LowestImpactItensityItem);
    addItem(&MinimumSnowfallForImpactsItem);
    addItem(&ImpactMultiplierItem);
    addItem(&LowestSnowfallAmountItem);
    addItem(&SnowfallMultiplierItem);
    addItem(&MinVelocityForPushoffItem);
    addItem(&DropMinLifeSpanItem);
    addItem(&DropMaxLifeSpanItem);
    addItem(&DropMinSizeItem);
    addItem(&DropMaxSizeItem);
    addItem(&DropMaxWidthHeightDifferenceItem);
    addItem(&DropMinVelocityJiggleXItem);
    addItem(&DropMaxVelocityJiggleXItem);
    addItem(&DropMinVelocityJiggleYItem);
    addItem(&DropMaxVelocityJiggleYItem);
    addItem(&DropMinSizeGrowthItem);
    addItem(&DropMaxSizeGrowthItem);
    addItem(&DropMinPushOffSpeedItem);
    addItem(&DropMaxPushOffSpeedItem);
    addItem(&DropMaxVelocityItem);
    addItem(&DropMinVelocityUsageItem);
    addItem(&DropMaxVelocityUsageItem);
    addItem(&DropMaxRotationChangeItem);
    addItem(&DropTintMinItem);
    addItem(&DropTintMaxItem);
    addItem(&CrystalGroupSpacingXItem);
    addItem(&CrystalGroupSpacingYItem);
    addItem(&CrystalMinLifeSpanItem);
    addItem(&CrystalMaxLifeSpanItem);
    addItem(&CrystalMinSizeItem);
    addItem(&CrystalMaxSizeItem);
    addItem(&CrystalMaxWidthHeightDifferenceItem);
    addItem(&CrystalMinVelocityJiggleXItem);
    addItem(&CrystalMaxVelocityJiggleXItem);
    addItem(&CrystalMinVelocityJiggleYItem);
    addItem(&CrystalMaxVelocityJiggleYItem);
    addItem(&CrystalMinJiggleTimeItem);
    addItem(&CrystalMaxJiggleTimeItem);
    addItem(&CrystalMinSizeGrowthItem);
    addItem(&CrystalMaxSizeGrowthItem);
    addItem(&CrystalMinPushOffSpeedItem);
    addItem(&CrystalMaxPushOffSpeedItem);
    addItem(&CrystalMaxVelocityItem);
    addItem(&CrystalMaxRotationChangeItem);
    addItem(&CrystalTintMinItem);
    addItem(&CrystalTintMaxItem);
}
#endif

//100%
INCLUDE_ASM("main/visualeffectsmenu", __9cTubeMenu);
#ifdef SKIP_ASM
cTubeMenu::cTubeMenu()
    : TitleItem(str_Tube_Menu), SpaceItem(40), EnableItem(0, &cTube::m_Enable, 0, 1, str_Enable),
      ScaleWidthItem(1, &cTube::m_ScaleWidth, 0.0f, 1000.0f, str_Scale_Width),
      ScaleHeightItem(2, &cTube::m_ScaleHeight, 0.0f, 1000.0f, str_Scale_Height),
      RItem(3, &cTube::m_R, 0, 255, str_R_b), GItem(4, &cTube::m_G, 0, 255, str_G),
      BItem(5, &cTube::m_B, 0, 255, str_B_b)
{
    addItem(&TitleItem);
    addItem(&SpaceItem);
    addItem(&EnableItem);
    addItem(&ScaleWidthItem);
    addItem(&ScaleHeightItem);
    addItem(&RItem);
    addItem(&GItem);
    addItem(&BItem);
}
#endif

//100%
INCLUDE_ASM("main/visualeffectsmenu", __14cPathArrowMenu);
#ifdef SKIP_ASM
cPathArrowMenu::cPathArrowMenu()
    : TitleItem(str_PathArrow_Menu), SpaceItem(40), EnableItem(0, &cPathArrow::m_Enable, 0, 1, str_Enable),
      ScaleForwardWidthItem(1, &cPathArrow::m_ScaleForwardWidth, 0.0f, 1000.0f, str_Forward_Width),
      ScaleMiddleWidthItem(2, &cPathArrow::m_ScaleMiddleWidth, 0.0f, 1000.0f, str_Middle_Width),
      ScaleRearWidthItem(3, &cPathArrow::m_ScaleRearWidth, 0.0f, 1000.0f, str_Rear_Width),
      ScaleFowardLengthItem(4, &cPathArrow::m_ScaleFowardLength, 0.0f, 1000.0f, str_Forward_Length),
      ScaleRearLengthItem(5, &cPathArrow::m_ScaleRearLength, 0.0f, 1000.0f, str_Rear_Length),
      ScaleHeightItem(6, &cPathArrow::m_ScaleHeight, 0.0f, 1000.0f, str_Height),
      RItem(7, &cPathArrow::m_R, 0, 255, str_R_b), GItem(8, &cPathArrow::m_G, 0, 255, str_G),
      BItem(9, &cPathArrow::m_B, 0, 255, str_B_b), AItem(10, &cPathArrow::m_A, 0, 255, str_A),
      MoveSpeedItem(11, &cPathArrow::m_MoveSpeed, 0.0f, 1000.0f, str_Move_Speed),
      DrawSpeedItem(12, &cPathArrow::m_DrawSpeed, 0.0f, 1000.0f, str_Draw_Speed),
      DistanceItem(13, &cPathArrow::m_Distance, 50.0f, 1000.0f, str_Distance),
      PathIdItem(14, &cPathArrow::m_PathId, 0, 1000, str_Path_Id),
      MaxTickItem(15, &cPathArrow::m_MaxTick, 1, 18000, str_Max_Tick)
{
    addItem(&TitleItem);
    addItem(&SpaceItem);
    addItem(&EnableItem);
    addItem(&ScaleForwardWidthItem);
    addItem(&ScaleMiddleWidthItem);
    addItem(&ScaleRearWidthItem);
    addItem(&ScaleFowardLengthItem);
    addItem(&ScaleRearLengthItem);
    addItem(&ScaleHeightItem);
    addItem(&RItem);
    addItem(&GItem);
    addItem(&BItem);
    addItem(&AItem);
    addItem(&MoveSpeedItem);
    addItem(&DrawSpeedItem);
    addItem(&DistanceItem);
    addItem(&PathIdItem);
    addItem(&MaxTickItem);
}
#endif

//100%
INCLUDE_ASM("main/visualeffectsmenu", __22cVisualEffectsMainMenu);
#ifdef SKIP_ASM
// Links to all of the above.
cVisualEffectsMainMenu::cVisualEffectsMainMenu()
    : TitleItem(str_Visual_Effects_Main_Menu), SpaceItem(40),
      RenderTogglesItem(&__RenderTogglesMenu, str_Render_Toggles),
      VisualEffectsTestItem(&__VisualEffectsTestMenu, str_Visual_Effects_Test),
      LightGlowItem(&__LightGlowMenu, str_Light_Glow), PlantsItem(&__PlantsMenu, str_Plants),
      DepthFogItem(&__DepthFogMenu, str_Depth_Fog), HeightFogItem(&__HeightFogMenu, str_Height_Fog),
      DetailSystemItem(&__DetailSystemMenu, str_Detail_System),
      ScreenTintItem(&__ScreenTintMenu, str_Screen_Tint), ShadowItem(&__ShadowMenu, str_Shadow_b),
      SnowSurfaceItem(&__SnowSurfaceMenu, str_Snow_Surface),
      BoardTrailItem(&__BoardTrailMenu, str_Board_Trail), FlagsItem(&__FlagsMenu, str_Flags),
      PowerUpFXTogglesItem(&__PowerUpFXTogglesMenu, str_Power_Up_Effects_Toggles),
      SnowfallTogglesItem(&__SnowfallTogglesMenu, str_Snowfall_Test_Effects),
      SplashTogglesItem(&__SplashTogglesMenu, str_Camera_Snow_Splash_Effects),
      TubeItem(&__TubeMenu, str_Tube_Effects), PathArrowItem(&__PathArrowMenu, str_Path_Arrow_Effects)
{
    addItem(&RenderTogglesItem);
    addItem(&VisualEffectsTestItem);
    addItem(&LightGlowItem);
    addItem(&PlantsItem);
    addItem(&DepthFogItem);
    addItem(&HeightFogItem);
    addItem(&DetailSystemItem);
    addItem(&ScreenTintItem);
    addItem(&ShadowItem);
    addItem(&SnowSurfaceItem);
    addItem(&BoardTrailItem);
    addItem(&FlagsItem);
    addItem(&PowerUpFXTogglesItem);
    addItem(&SnowfallTogglesItem);
    addItem(&SplashTogglesItem);
    addItem(&TubeItem);
    addItem(&PathArrowItem);
}
#endif

//100%
HEADER_INCLUDE_ASM("main/visualeffectsmenu", onGainFocus__22cVisualEffectsMainMenuP8cMenuSys);

//100%
HEADER_INCLUDE_ASM("main/visualeffectsmenu", onLoseFocus__22cVisualEffectsMainMenu);

//100%
INCLUDE_ASM("main/visualeffectsmenu", func_0024D6D0);
#ifdef SKIP_ASM
/** Empty; the arguments are not used. */
extern "C" void* func_0024D6D0(void* self, ...)
{
    return self;
}
#endif

//100%
HEADER_INCLUDE_ASM("main/visualeffectsmenu", _$_18cRenderTogglesMenu);

//100%
HEADER_INCLUDE_ASM("main/visualeffectsmenu", _$_22cVisualEffectsTestMenu);

//100%
HEADER_INCLUDE_ASM("main/visualeffectsmenu", _$_14cLightGlowMenu);

//100%
HEADER_INCLUDE_ASM("main/visualeffectsmenu", _$_13cDepthFogMenu);

//100%
HEADER_INCLUDE_ASM("main/visualeffectsmenu", _$_15cScreenTintMenu);

//100%
HEADER_INCLUDE_ASM("main/visualeffectsmenu", _$_15cBoardTrailMenu);

//100%
HEADER_INCLUDE_ASM("main/visualeffectsmenu", _$_21cPowerUpFXTogglesMenu);

//100%
HEADER_INCLUDE_ASM("main/visualeffectsmenu", _$_20cSnowfallTogglesMenu);

//100%
HEADER_INCLUDE_ASM("main/visualeffectsmenu", _$_18cSplashTogglesMenu);

//100%
HEADER_INCLUDE_ASM("main/visualeffectsmenu", _$_14cPathArrowMenu);

//100%
INCLUDE_ASM("main/visualeffectsmenu", __sti__visualeffectsmenu_cpp);
#ifdef SKIP_ASM
CFM_SAV_DECLARE(visualeffectsmenu)
WPR_DECLARE(visualeffectsmenu)

/**
 * What g++ makes of the unit's static objects: the menus and the tables every unit has (util/cfm_sav.h). (The menus are
 * plain statics in EA's file; ours are where retail has them, so they are built in place.)
 */
extern "C" void __sti__visualeffectsmenu_cpp(int init, int prio)
{
    if (prio == DEFAULT_INIT_PRIORITY) {
        if (init != 0) {
            CFM_SAV_CONSTRUCT(visualeffectsmenu);
            kNullNameField_visualeffectsmenu_word1 = 0;
            kNullNameField_visualeffectsmenu = 0;
            WPR_CONSTRUCT(visualeffectsmenu);
            new (&__RenderTogglesMenu) cRenderTogglesMenu;
            new (&__VisualEffectsTestMenu) cVisualEffectsTestMenu;
            new (&__LightGlowMenu) cLightGlowMenu;
            new (&__PlantsMenu) cPlantsMenu;
            new (&__DepthFogMenu) cDepthFogMenu;
            new (&__HeightFogMenu) cHeightFogMenu;
            new (&__DetailSystemMenu) cDetailSystemMenu;
            new (&__ScreenTintMenu) cScreenTintMenu;
            new (&__ShadowMenu) cShadowMenu;
            new (&__SnowSurfaceMenu) cSnowSurfaceMenu;
            new (&__BoardTrailMenu) cBoardTrailMenu;
            new (&__FlagsMenu) cFlagsMenu;
            new (&__PowerUpFXTogglesMenu) cPowerUpFXTogglesMenu;
            new (&__SnowfallTogglesMenu) cSnowfallTogglesMenu;
            new (&__SplashTogglesMenu) cSplashTogglesMenu;
            new (&__TubeMenu) cTubeMenu;
            new (&__PathArrowMenu) cPathArrowMenu;
        } else {
            __PathArrowMenu.cPathArrowMenu::~cPathArrowMenu();
            __TubeMenu.cTubeMenu::~cTubeMenu();
            __SplashTogglesMenu.cSplashTogglesMenu::~cSplashTogglesMenu();
            __SnowfallTogglesMenu.cSnowfallTogglesMenu::~cSnowfallTogglesMenu();
            __PowerUpFXTogglesMenu.cPowerUpFXTogglesMenu::~cPowerUpFXTogglesMenu();
            __FlagsMenu.cFlagsMenu::~cFlagsMenu();
            __BoardTrailMenu.cBoardTrailMenu::~cBoardTrailMenu();
            __SnowSurfaceMenu.cSnowSurfaceMenu::~cSnowSurfaceMenu();
            __ShadowMenu.cShadowMenu::~cShadowMenu();
            __ScreenTintMenu.cScreenTintMenu::~cScreenTintMenu();
            __DetailSystemMenu.cDetailSystemMenu::~cDetailSystemMenu();
            __HeightFogMenu.cHeightFogMenu::~cHeightFogMenu();
            __DepthFogMenu.cDepthFogMenu::~cDepthFogMenu();
            __PlantsMenu.cPlantsMenu::~cPlantsMenu();
            __LightGlowMenu.cLightGlowMenu::~cLightGlowMenu();
            __VisualEffectsTestMenu.cVisualEffectsTestMenu::~cVisualEffectsTestMenu();
            __RenderTogglesMenu.cRenderTogglesMenu::~cRenderTogglesMenu();
        }
    }
}
#endif

//100%
HEADER_INCLUDE_ASM("main/visualeffectsmenu", _$_22cVisualEffectsMainMenu);

//100%
HEADER_INCLUDE_ASM("main/visualeffectsmenu", onGainFocus__18cRenderTogglesMenuP8cMenuSys);

//100%
HEADER_INCLUDE_ASM("main/visualeffectsmenu", onLoseFocus__18cRenderTogglesMenu);

//100%
HEADER_INCLUDE_ASM("main/visualeffectsmenu", onGainFocus__22cVisualEffectsTestMenuP8cMenuSys);

//100%
HEADER_INCLUDE_ASM("main/visualeffectsmenu", onLoseFocus__22cVisualEffectsTestMenu);

//100%
HEADER_INCLUDE_ASM("main/visualeffectsmenu", _$_11cPlantsMenu);

//100%
HEADER_INCLUDE_ASM("main/visualeffectsmenu", onGainFocus__11cPlantsMenuP8cMenuSys);

//100%
HEADER_INCLUDE_ASM("main/visualeffectsmenu", onLoseFocus__11cPlantsMenu);

//100%
HEADER_INCLUDE_ASM("main/visualeffectsmenu", onGainFocus__14cLightGlowMenuP8cMenuSys);

//100%
HEADER_INCLUDE_ASM("main/visualeffectsmenu", onLoseFocus__14cLightGlowMenu);

//100%
HEADER_INCLUDE_ASM("main/visualeffectsmenu", onGainFocus__13cDepthFogMenuP8cMenuSys);

//100%
HEADER_INCLUDE_ASM("main/visualeffectsmenu", onLoseFocus__13cDepthFogMenu);

//100%
HEADER_INCLUDE_ASM("main/visualeffectsmenu", _$_14cHeightFogMenu);

//100%
HEADER_INCLUDE_ASM("main/visualeffectsmenu", onGainFocus__14cHeightFogMenuP8cMenuSys);

//100%
HEADER_INCLUDE_ASM("main/visualeffectsmenu", onLoseFocus__14cHeightFogMenu);

//100%
HEADER_INCLUDE_ASM("main/visualeffectsmenu", _$_17cDetailSystemMenu);

//100%
HEADER_INCLUDE_ASM("main/visualeffectsmenu", onGainFocus__17cDetailSystemMenuP8cMenuSys);

//100%
HEADER_INCLUDE_ASM("main/visualeffectsmenu", onLoseFocus__17cDetailSystemMenu);

//100%
HEADER_INCLUDE_ASM("main/visualeffectsmenu", _$_18cShellRendererMenu);

//100%
HEADER_INCLUDE_ASM("main/visualeffectsmenu", onGainFocus__18cShellRendererMenuP8cMenuSys);

//100%
HEADER_INCLUDE_ASM("main/visualeffectsmenu", onLoseFocus__18cShellRendererMenu);

//100%
HEADER_INCLUDE_ASM("main/visualeffectsmenu", onGainFocus__15cScreenTintMenuP8cMenuSys);

//100%
HEADER_INCLUDE_ASM("main/visualeffectsmenu", onLoseFocus__15cScreenTintMenu);

//100%
HEADER_INCLUDE_ASM("main/visualeffectsmenu", _$_11cShadowMenu);

//100%
HEADER_INCLUDE_ASM("main/visualeffectsmenu", onGainFocus__11cShadowMenuP8cMenuSys);

//100%
HEADER_INCLUDE_ASM("main/visualeffectsmenu", onLoseFocus__11cShadowMenu);

//100%
HEADER_INCLUDE_ASM("main/visualeffectsmenu", _$_16cSnowSurfaceMenu);

//100%
HEADER_INCLUDE_ASM("main/visualeffectsmenu", onGainFocus__16cSnowSurfaceMenuP8cMenuSys);

//100%
HEADER_INCLUDE_ASM("main/visualeffectsmenu", onLoseFocus__16cSnowSurfaceMenu);

//100%
HEADER_INCLUDE_ASM("main/visualeffectsmenu", onGainFocus__15cBoardTrailMenuP8cMenuSys);

//100%
HEADER_INCLUDE_ASM("main/visualeffectsmenu", onLoseFocus__15cBoardTrailMenu);

//100%
HEADER_INCLUDE_ASM("main/visualeffectsmenu", _$_10cFlagsMenu);

//100%
HEADER_INCLUDE_ASM("main/visualeffectsmenu", onGainFocus__10cFlagsMenuP8cMenuSys);

//100%
HEADER_INCLUDE_ASM("main/visualeffectsmenu", onLoseFocus__10cFlagsMenu);

//100%
HEADER_INCLUDE_ASM("main/visualeffectsmenu", onGainFocus__21cPowerUpFXTogglesMenuP8cMenuSys);

//100%
HEADER_INCLUDE_ASM("main/visualeffectsmenu", onLoseFocus__21cPowerUpFXTogglesMenu);

//100%
HEADER_INCLUDE_ASM("main/visualeffectsmenu", onGainFocus__20cSnowfallTogglesMenuP8cMenuSys);

//100%
HEADER_INCLUDE_ASM("main/visualeffectsmenu", onLoseFocus__20cSnowfallTogglesMenu);

//100%
HEADER_INCLUDE_ASM("main/visualeffectsmenu", onGainFocus__18cSplashTogglesMenuP8cMenuSys);

//100%
HEADER_INCLUDE_ASM("main/visualeffectsmenu", onLoseFocus__18cSplashTogglesMenu);

//100%
HEADER_INCLUDE_ASM("main/visualeffectsmenu", _$_9cTubeMenu);

//100%
HEADER_INCLUDE_ASM("main/visualeffectsmenu", onGainFocus__9cTubeMenuP8cMenuSys);

//100%
HEADER_INCLUDE_ASM("main/visualeffectsmenu", onLoseFocus__9cTubeMenu);

//100%
HEADER_INCLUDE_ASM("main/visualeffectsmenu", onGainFocus__14cPathArrowMenuP8cMenuSys);

//100%
HEADER_INCLUDE_ASM("main/visualeffectsmenu", onLoseFocus__14cPathArrowMenu);

extern "C" void __sti__visualeffectsmenu_cpp(int, int);

//99.38%
INCLUDE_ASM("main/visualeffectsmenu", func_002501A8__FPv);
#ifdef SKIP_ASM
void func_002501A8(void* self)
{
    __sti__visualeffectsmenu_cpp(1, 0xffff);
}
#endif

//99.38%
INCLUDE_ASM("main/visualeffectsmenu", func_002501C8__FPv);
#ifdef SKIP_ASM
void func_002501C8(void* self)
{
    __sti__visualeffectsmenu_cpp(0, 0xffff);
}
#endif
