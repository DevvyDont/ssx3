#ifdef SKIP_ASM
// The inline functions whose copies the HEADER_INCLUDE_ASM lines ask for: the menus' destructors and focus functions.
#pragma implementation "debugmenu.h"
#endif
#include "common.h"
#include "main/debugmenu.h"
#include "placementnew.h"
#include "util/cfm_sav.h"
#include "worldpainter/regiontypes.h"
#include "visualfx/avalanche.h"

#ifdef SKIP_ASM
#endif

//100%
INCLUDE_ASM("main/aivisualeffectsmenu", __14cAvalancheMenu);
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
      RenderLinesItem(10, &cAvalanche::m_RenderLines, 0, 63, str_Render_N_Lines),
      TriggerItem(11, &cAvalanche::m_Trigger, -1, 1, str_Trigger_Avalanche),
      UpdateItem(12, &cAvalanche::m_Update, -1, 1, str_Update),
      UpdateTimeStepItem(13, &cAvalanche::m_UpdateTimeStep, 0.0f, 1.0f, str_Update_Time_Step),
      RotationalVelocityScaleItem(14, &cAvalanche::m_RotationalVelocityScale, 0.0f, 1000.0f,
          str_Rotational_Velocity_Scale),
      RandomBounceChanceItem(15, &cAvalanche::m_RandomBounceChance, 0.0f, 1.0f, str_Random_Bounce_Chance),
      RandomBounceVelocityScaleXYItem(16, &cAvalanche::m_RandomBounceVelocityScaleXY, 0.0f, 1000.0f,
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
      NormalToForwardScaleItem(24, &cAvalanche::m_NormalToForwardScale, 0.0f, 1.0f, str_Normal_To_Forward_Scale),
      MaxVelocityItem(25, &cAvalanche::m_MaxVelocity, 1.0f, 119.0f, str_Max_Velocity),
      DampingItem(26, &cAvalanche::m_Damping, 0.0f, 1.0f, str_Damping),
      NumParticlesItem(27, &cAvalanche::m_NumParticles, 1, 1024, str_Num_Particles),
      DefaultSizeItem(28, &cAvalanche::m_DefaultSize, 1.0f, 1000.0f, str_Default_Size),
      PatchColourScaleItem(29, &cAvalanche::m_PatchColourScale, 0.0f, 10.0f, str_Patch_Colour_Scale),
      PatchColourScale2Item(30, &cAvalanche::m_PatchColourScale2, 0.0f, 10.0f, str_Patch_Colour_Scale_2),
      SeedItem(31, &cAvalanche::m_Seed, -1.0f, 1000.0f, str_Seed_b)
{
    addItem(&TitleItem);
    addItem(&SpaceItem);
    addItem(&EnableItem);
    addItem(&RecalcItem);
    addItem(&BrightnessItem);
    addItem(&UseLightMapColourItem);
    addItem(&UseEndColourItem);
    addItem(&SquareLerpItem);
    addItem(&SaveItem);
    addItem(&LoadItem);
    addItem(&MinImpactVelocityItem);
    addItem(&RenderEmittersItem);
    addItem(&RenderLinesItem);
    addItem(&TriggerItem);
    addItem(&UpdateItem);
    addItem(&UpdateTimeStepItem);
    addItem(&RotationalVelocityScaleItem);
    addItem(&RandomBounceChanceItem);
    addItem(&RandomBounceVelocityScaleXYItem);
    addItem(&RandomBounceVelocityScaleZItem);
    addItem(&RandomBounceVelocityScaleItem);
    addItem(&AvalancheIdItem);
    addItem(&GravityItem);
    addItem(&VelocityDampingItem);
    addItem(&NormalVelocityScaleItem);
    addItem(&ForwardVelocityScaleItem);
    addItem(&NormalToForwardScaleItem);
    addItem(&MaxVelocityItem);
    addItem(&DampingItem);
    addItem(&NumParticlesItem);
    addItem(&DefaultSizeItem);
    addItem(&PatchColourScaleItem);
    addItem(&PatchColourScale2Item);
    addItem(&SeedItem);
}
#endif

//100%
INCLUDE_ASM("main/aivisualeffectsmenu", __24cAIVisualEffectsMainMenu);
#ifdef SKIP_ASM
extern char str_AIVisual_Effects_Main_Menu[];
extern char str_Avalanche_Effects[];

cAIVisualEffectsMainMenu::cAIVisualEffectsMainMenu()
    : TitleItem(str_AIVisual_Effects_Main_Menu), SpaceItem(40),
      AvalancheItem(&__AvalancheMenu, str_Avalanche_Effects)
{
    addItem(&AvalancheItem);
}
#endif

//100%
HEADER_INCLUDE_ASM("main/aivisualeffectsmenu", onGainFocus__24cAIVisualEffectsMainMenuP8cMenuSys);

//100%
HEADER_INCLUDE_ASM("main/aivisualeffectsmenu", onLoseFocus__24cAIVisualEffectsMainMenu);

//100%
INCLUDE_ASM("main/aivisualeffectsmenu", func_00250AA0);
#ifdef SKIP_ASM
/** Empty; the arguments are not used. */
extern "C" void* func_00250AA0(void* self, ...)
{
    return self;
}
#endif

//100%
HEADER_INCLUDE_ASM("main/aivisualeffectsmenu", _$_14cAvalancheMenu);

//100%
INCLUDE_ASM("main/aivisualeffectsmenu", __sti__aivisualeffectsmenu_cpp);
#ifdef SKIP_ASM
CFM_SAV_DECLARE(aivisualeffectsmenu)
WPR_DECLARE(aivisualeffectsmenu)

/**
 * What g++ makes of the unit's static objects: the avalanche menu and the tables every unit has (util/cfm_sav.h).
 */
extern "C" void __sti__aivisualeffectsmenu_cpp(int init, int prio)
{
    if (prio == DEFAULT_INIT_PRIORITY) {
        if (init != 0) {
            CFM_SAV_CONSTRUCT(aivisualeffectsmenu);
            kNullNameField_aivisualeffectsmenu_word1 = 0;
            kNullNameField_aivisualeffectsmenu = 0;
            WPR_CONSTRUCT(aivisualeffectsmenu);
            new (&__AvalancheMenu) cAvalancheMenu;
        } else {
            __AvalancheMenu.cAvalancheMenu::~cAvalancheMenu();
        }
    }
}
#endif

//100%
HEADER_INCLUDE_ASM("main/aivisualeffectsmenu", onGainFocus__14cAvalancheMenuP8cMenuSys);

//100%
HEADER_INCLUDE_ASM("main/aivisualeffectsmenu", onLoseFocus__14cAvalancheMenu);

//100%
HEADER_INCLUDE_ASM("main/aivisualeffectsmenu", _$_24cAIVisualEffectsMainMenu);

extern "C" void __sti__aivisualeffectsmenu_cpp(int, int);

//99.38%
INCLUDE_ASM("main/aivisualeffectsmenu", func_00251690__FPv);
#ifdef SKIP_ASM
void func_00251690(void* self)
{
    __sti__aivisualeffectsmenu_cpp(1, 0xffff);
}
#endif

//99.38%
INCLUDE_ASM("main/aivisualeffectsmenu", func_002516B0__FPv);
#ifdef SKIP_ASM
void func_002516B0(void* self)
{
    __sti__aivisualeffectsmenu_cpp(0, 0xffff);
}
#endif
