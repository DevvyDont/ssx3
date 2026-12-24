#include "common.h"
#include "main/debugmenu.h"
#include "placementnew.h"
#include "util/cfm_sav.h"
#include "worldpainter/regiontypes.h"
#include "visualfx/avalanche.h"

#ifdef SKIP_ASM
extern "C" void cMenuItem__cMenuItem(void* p, int flags) __asm__("_$_9cMenuItem");
extern "C" void cMenu__cMenu(void* self, int flags) __asm__("_$_5cMenu");
#endif

//100%
INCLUDE_ASM("main/aivisualeffectsmenu", cAvalancheMenu_cAvalancheMenu);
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
INCLUDE_ASM("main/aivisualeffectsmenu", cAIVisualEffectsMainMenu_cAIVisualEffectsMainMenu);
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
INCLUDE_ASM("main/aivisualeffectsmenu", cAIVisualEffectsMainMenu_onGainFocus__FPv);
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
INCLUDE_ASM("main/aivisualeffectsmenu", cAIVisualEffectsMainMenu_onLoseFocus__FPv);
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
INCLUDE_ASM("main/aivisualeffectsmenu", func_00250AA0);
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
INCLUDE_ASM("main/aivisualeffectsmenu", cAvalancheMenu__cAvalancheMenu);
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
INCLUDE_ASM("main/aivisualeffectsmenu", __sti__aivisualeffectsmenu_cpp);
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
INCLUDE_ASM("main/aivisualeffectsmenu", cAvalancheMenu_onGainFocus__FPv);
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
INCLUDE_ASM("main/aivisualeffectsmenu", cAvalancheMenu_onLoseFocus__FPv);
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
INCLUDE_ASM("main/aivisualeffectsmenu", cAIVisualEffectsMainMenu__cAIVisualEffectsMainMenu);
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
INCLUDE_ASM("main/aivisualeffectsmenu", func_00251690__FPv);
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
INCLUDE_ASM("main/aivisualeffectsmenu", func_002516B0__FPv);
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
