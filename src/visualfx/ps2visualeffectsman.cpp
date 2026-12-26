#include "common.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "main/game.h"
#include "main/gameviewman.h"
#include "main/ssxapp.h"
#include "render/ps2graphicsman.h"
#include "visualfx/aivisualeffectsman.h"
#include "visualfx/avalanche.h"
#include "visualfx/renderstateman.h"
#include "visualfx/visualeffectsman.h"

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("visualfx/ps2visualeffectsman", __22cPS2AIVisualEffectsMan);
#ifdef SKIP_ASM
cPS2AIVisualEffectsMan::cPS2AIVisualEffectsMan()
{
    m_Avalanche = new ("Avalanche", 0, 0) cAvalanche;
}
#endif

//100%
INCLUDE_ASM("visualfx/ps2visualeffectsman", _$_22cPS2AIVisualEffectsMan);
#ifdef SKIP_ASM
cPS2AIVisualEffectsMan::~cPS2AIVisualEffectsMan()
{
    delete m_Avalanche;
}
#endif

//100%
INCLUDE_ASM("visualfx/ps2visualeffectsman", update__22cPS2AIVisualEffectsMan);
#ifdef SKIP_ASM
void cPS2AIVisualEffectsMan::update()
{
    m_Avalanche->update();
}
#endif

//100%
INCLUDE_ASM("visualfx/ps2visualeffectsman", render__22cPS2AIVisualEffectsMan);
#ifdef SKIP_ASM
void cPS2AIVisualEffectsMan::render()
{
    m_Avalanche->render();
}
#endif

//100%
INCLUDE_ASM("visualfx/ps2visualeffectsman", cVisualEffectsMan_construct);
#ifdef SKIP_ASM
extern "C" cVisualEffectsMan* cVisualEffectsMan_construct()
{
    return new ("PS2VisualEffectsMan", 0, 0) cPS2VisualEffectsMan;
}
#endif

//100%
INCLUDE_ASM("visualfx/ps2visualeffectsman", __20cPS2VisualEffectsMan);
#ifdef SKIP_ASM
cPS2VisualEffectsMan::cPS2VisualEffectsMan()
{
    m_RenderToggles = new ("RenderToggles", 0, 0) cRenderToggles;
    m_VisualEffectsTest = new ("VisualEffectsTest", 0, 0) cVisualEffectsTest;
    m_LightGlow = new ("LightGlow", 0, 0) cLightGlow;
    m_Plants = new ("Plants", 0, 0) cPlants;
    m_DepthFog = new ("DepthFog", 0, 0) cDepthFog;
    m_HeightFog = new ("HeightFog", 0, 0) cHeightFog;
    m_DetailSystem = new ("DetailSystem", 0, 0) cDetailSystem;
    m_ScreenTint = new ("ScreenTint", 0, 0) cScreenTint;
    m_Shadow = new ("Shadow", 0, 0) cShadow;
    m_SnowSurface = new ("SnowSurface", 0, 0) cSnowSurface;
    m_BoardTrail = new ("BoardTrail", 0, 0) cBoardTrail;
    m_Flags = new ("Flags", 0, 0) cFlags;
    m_PowerUpFXToggles = new ("PowerUpFXToggles", 0, 0) cPowerUpFXToggles;
    m_SnowfallToggles = new ("SnowfallToggles", 0, 0) cSnowfallToggles;
    m_SplashToggles = new ("SplashToggles", 0, 0) cSplashToggles;
    m_Tube = new ("Tube", 0, 0) cTube;
    m_PathArrow = new ("PathArrow", 0, 0) cPathArrow;
}
#endif

//100%
INCLUDE_ASM("visualfx/ps2visualeffectsman", _$_20cPS2VisualEffectsMan);
#ifdef SKIP_ASM
cPS2VisualEffectsMan::~cPS2VisualEffectsMan()
{
    delete m_RenderToggles;
    delete m_VisualEffectsTest;
    delete m_LightGlow;
    delete m_Plants;
    delete m_DepthFog;
    delete m_HeightFog;
    delete m_DetailSystem;
    delete m_ScreenTint;
    delete m_Shadow;
    delete m_SnowSurface;
    delete m_BoardTrail;
    delete m_Flags;
    delete m_PowerUpFXToggles;
    delete m_SnowfallToggles;
    delete m_SplashToggles;
    delete m_Tube;
    delete m_PathArrow;
}
#endif

//100%
INCLUDE_ASM("visualfx/ps2visualeffectsman", update__20cPS2VisualEffectsMan);
#ifdef SKIP_ASM
void cPS2VisualEffectsMan::update()
{
    m_RenderToggles->update();
    m_VisualEffectsTest->update();
    m_LightGlow->update();
    m_Plants->update();
    m_DepthFog->update();
    m_HeightFog->update();
    m_DetailSystem->update();
    m_ScreenTint->update();
    m_Shadow->update();
    m_SnowSurface->update();
    m_BoardTrail->update();
    m_Flags->update();
    m_PowerUpFXToggles->update();
    m_SnowfallToggles->update();
    m_SplashToggles->update();
    m_Tube->update();
    m_PathArrow->update();
    for (int i = 0; i < (int)SSXApp->Game->ViewMan->m_uiNumView; i++) {
        commonUpdate(viewQueryIds[i]);
        GrMan->UpdateFullScreenEffects(i);
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/ps2visualeffectsman", render__20cPS2VisualEffectsMan);
#ifdef SKIP_ASM
void cPS2VisualEffectsMan::render()
{
    m_RenderToggles->render();
    m_VisualEffectsTest->render();
    m_LightGlow->render();
    m_Plants->render();
    m_DepthFog->render();
    m_HeightFog->render();
    m_DetailSystem->render();
    m_ScreenTint->render();
    m_Shadow->render();
    m_SnowSurface->render();
    m_BoardTrail->render();
    m_Flags->render();
    m_PowerUpFXToggles->render();
    m_SnowfallToggles->render();
    m_SplashToggles->render();
    m_Tube->render();
    m_PathArrow->render();
}
#endif
