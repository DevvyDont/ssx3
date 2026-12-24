#include "common.h"
#include "worldpainter/worldpainterquery.h"
#include "visualfx/renderstateman.h"
#include "main/game.h"
#include "ai/rider.h"
#include "visualfx/visualeffectsman.h"
#include "visualfx/aivisualeffectsman.h"
#include "visualfx/avalanche.h"
#include "ai/riderhandler.h"
#include "render/ps2graphicsman.h"
#include "main/ssxapp.h"
#include "replay/replay.h"
#include "ai/ai.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "fe/ovstate.h"
#include "animation/rideranimbase.h"
#include "main/gameviewman.h"
#include "visualfx/lensfx.h"
#include "visualfx/splashfx.h"
#include "visualfx/attachedemitterfx.h"
#include "camera/camera.h"
#include "ai/rideranim.h"

#ifdef SKIP_ASM
void* operator new[](unsigned int size, const char* tag, unsigned int flags, int d) __asm__("operator_new__FUi");
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("visualfx/ps2visualeffectsman", cPS2AIVisualEffectsMan_cPS2AIVisualEffectsMan);
#ifdef SKIP_ASM
/**
 * Constructs the PS2 AI visual effects manager with its avalanche effect.
 *
 * Runs cAIVisualEffectsMan_cAIVisualEffectsMan (g++ then sets cPS2AIVisualEffectsMan_vtbl at +0x4) and keeps a new
 * cAvalanche ("Avalanche", 4 bytes; its inline constructor runs init) in m_Avalanche.
 */
cPS2AIVisualEffectsMan::cPS2AIVisualEffectsMan()
{
    m_Avalanche = new ("Avalanche", 0, 0) cAvalanche;
}
#endif

//100%
INCLUDE_ASM("visualfx/ps2visualeffectsman", _$_22cPS2AIVisualEffectsMan);
#ifdef SKIP_ASM
/**
 * Destroys the PS2 AI visual effects manager and its avalanche effect.
 *
 * g++ restores cPS2AIVisualEffectsMan_vtbl, the avalanche (if any) is deleted through its virtual destructor, then the
 * inline base destructor switches to cAIVisualEffectsMan_vtbl and calls operator delete when asked.
 */
cPS2AIVisualEffectsMan::~cPS2AIVisualEffectsMan()
{
    delete m_Avalanche;
}
#endif

//100%
INCLUDE_ASM("visualfx/ps2visualeffectsman", cPS2AIVisualEffectsMan_update);
#ifdef SKIP_ASM
/**
 * Updates the AI-driven visual effects (the avalanche) for this frame: the avalanche's update (virtual slot 2).
 */
void cPS2AIVisualEffectsMan::update()
{
    m_Avalanche->update();
}
#endif

//100%
INCLUDE_ASM("visualfx/ps2visualeffectsman", cPS2AIVisualEffectsMan_render);
#ifdef SKIP_ASM
/**
 * Draws the AI-driven visual effects: the avalanche's render (virtual slot 3).
 */
void cPS2AIVisualEffectsMan::render()
{
    m_Avalanche->render();
}
#endif

//100%
INCLUDE_ASM("visualfx/ps2visualeffectsman", cVisualEffectsMan_construct);
#ifdef SKIP_ASM
/**
 * Creates the visual-effects manager: a cPS2VisualEffectsMan (0x48 bytes) tagged "PS2VisualEffectsMan".
 *
 * The base constructor records it in gVisualEffectsMan; this function stores it nowhere itself.
 *
 * @return the new manager
 */
extern "C" cVisualEffectsMan* cVisualEffectsMan_construct()
{
    return new ("PS2VisualEffectsMan", 0, 0) cPS2VisualEffectsMan;
}
#endif

//100%
INCLUDE_ASM("visualfx/ps2visualeffectsman", cPS2VisualEffectsMan_cPS2VisualEffectsMan);
#ifdef SKIP_ASM
// EA's placement form of operator new (bx/bxnew: the tagged cMemMan allocation).

/**
 * Constructs the platform visual-effects manager: the base manager plus its 17 effect-control objects.
 *
 * After the cVisualEffectsMan constructor (g++ then installs cPS2VisualEffectsMan_vtbl) it allocates the 17 effects,
 * 4-byte objects holding only their vtable, tagged with their member names (RenderToggles .. PathArrow).
 * cDetailSystem and cPathArrow run their own constructors; the others (cTube included) are inline. The name is On
 * Tour's (PSP); retail tags the allocation "PS2VisualEffectsMan".
 */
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
/**
 * Destroys the visual effects manager: deletes its 17 effect components, then the base part.
 *
 * Deletes each of the 17 component pointers (m_RenderToggles .. m_PathArrow) through their virtual destructors (null
 * ones skipped); the inline cVisualEffectsMan destructor then stores cVisualEffectsMan_vtbl and frees the object when
 * asked.
 */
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
INCLUDE_ASM("visualfx/ps2visualeffectsman", cPS2VisualEffectsMan_update);
#ifdef SKIP_ASM
/**
 * Updates the visual effects: each effect component, then the per-view common update.
 *
 * Calls each of the 17 components' update (cVisualEffect slot 2). Then, for each view (SSXApp->Game->ViewMan
 * +0x10), runs commonUpdate with that view's render-state query ID from cPS2VisualEffectsMan::viewQueryIds and the
 * graphics manager's UpdateFullScreenEffects with the view index. On Tour passes the query ID as view + 6.
 */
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
        // PORT: cPS2VisualEffectsMan::viewQueryIds is an int array ($gp-addressed)
        commonUpdate((&cPS2VisualEffectsMan::viewQueryIds)[i]);
        GrMan->UpdateFullScreenEffects(i);
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/ps2visualeffectsman", cPS2VisualEffectsMan_render);
#ifdef SKIP_ASM
/**
 * Renders the visual effects: calls each effect component's render (cVisualEffect slot 3) in member order.
 */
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
