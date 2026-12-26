#include "common.h"
#ifdef SKIP_ASM
// The copies the HEADER_INCLUDE_ASM lines ask for.
#pragma implementation "avalanche.h"
#pragma implementation "transitionobj.h"
#pragma implementation "aivisualeffectsman.h"
#pragma implementation "boltonfx.h"
#pragma implementation "cutscenetransitionman.h"
#pragma implementation "fog.h"
#pragma implementation "visualeffectsman.h"
#endif
#include "ai/riderhandler.h"
#include "bx/appman.h"
#include "bx/bxutil.h"
#include "bx/mathconst.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "main/ssxapp.h"
#include "placementnew.h"
#include "render/2drender.h"
#include "render/particle.h"
#include "render/playerlights.h"
#include "replay/bxreplayframe.h"
#include "replay/replay.h"
#include "units.h"
#include "util/cfm_sav.h"
#include "visualfx/aivisualeffectsman.h"
#include "visualfx/attachedemitterfx.h"
#include "visualfx/avalanche.h"
#include "visualfx/boltonfx.h"
#include "visualfx/cutscenetransitionman.h"
#include "visualfx/fog.h"
#include "visualfx/lensfx.h"
#include "visualfx/renderstateman.h"
#include "visualfx/snowfall.h"
#include "visualfx/splashfx.h"
#include "visualfx/transitionman.h"
#include "visualfx/transitionobj.h"
#include "visualfx/visualeffectsman.h"
#include "visualfx/worldlightman.h"
#include "worldpainter/regiontypes.h"
#include "worldpainter/worldpainterquery.h"

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", __sti__all_in_one_visualfx_cpp);
#ifdef SKIP_ASM
CFM_SAV_DECLARE(visualfx)
WPR_DECLARE(visualfx)

// What each of these colours was before it was tuned; the saved one (cfm_sav_*) is what counts.
extern tARGB cfm_def_Render_VisualFX_RenderState_ColourScale;
extern tARGB cfm_def_Render_VisualFX_RenderState_kDefaultGroundColour;
extern tARGB cfm_def_Render_VisualFX_RenderState_kDefaultLightMapColour;
extern tARGB cfm_def_Render_Halo_SUN_kSunColour;
extern tARGB cfm_def_Render_Halo_SUN_LENS0_kLens0Colour;
extern tARGB cfm_def_Render_Halo_SUN_LENS1_kLens1Colour;
extern tARGB cfm_def_Render_Halo_SUN_LENS2_kLens2Colour;
extern tARGB cfm_def_Render_Halo_SUN_LENS3_kLens3Colour;
extern tARGB cfm_def_Render_Halo_SUN_LENS4_kLens4Colour;
extern tARGB cfm_def_Render_Halo_SUN_LENS5_kLens5Colour;
extern tARGB cfm_def_Render_Halo_SUN_LENS6_kLens6Colour;
extern tARGB cfm_def_Render_Halo_SUN_LENS7_kLens7Colour;
extern tARGB cfm_def_Render_Halo_SUN_LENS8_kLens8Colour;

extern int cRenderStateMan_m_customIrradiance_word1;     // its second half
extern tActiveAvalancheNode cAvalanche_m_activeNodes_end[] __asm__("cRenderStateMan_m_state");  // what comes next
extern "C" void _$_20tActiveAvalancheNode(tActiveAvalancheNode* self, int flags);

extern tBxVertex vertlist[2048];
extern tBxVertex collisionvertlist[64];

inline void* operator new[](__SIZE_TYPE__, void* p) { return p; }

// From peak3project's fork (github.com/peak3project/ssx3).
// What g++ makes of the folder's static objects, and of the tables every unit has (util/cfm_sav.h).
extern "C" void __sti__all_in_one_visualfx_cpp(int init, int prio)
{
    if (prio == DEFAULT_INIT_PRIORITY) {
        if (init) {
            CFM_SAV_CONSTRUCT(visualfx);
            new (&kAnimIDInvalid_visualfx) tAnimID(-1, -1);
            float zero = cfm_sav_Render_Halo_SUN_LENS0_kLens0Colour_visualfx.B;     // retail has it from there
            new (&cAngerFX::aggression4Colour) tARGB(1.0f, 1.0f, zero, zero);
            new (&cAngerFX::aggression3Colour) tARGB(1.0f, 1.0f, 0.5f, zero);
            new (&cAngerFX::aggression2Colour) tARGB(1.0f, 1.0f, 1.0f, zero);
            new (&cAngerFX::aggressionLowColour) tARGB(1.0f, 1.0f, 1.0f, 1.0f);
            kNullNameField_visualfx_word1 = 0;
            kNullNameField_visualfx = 0;
            WPR_CONSTRUCT(visualfx);
            new (vertlist) tBxVertex[2048];
            new (collisionvertlist) tBxVertex[64];
            tActiveAvalancheNode* node = cAvalanche::m_activeNodes;
            for (int i = cAvalanche::kMaxActiveNodes - 1; i != -1; i--) {
                new (node) tActiveAvalancheNode;
                node++;
            }
            kBeamPulseRate = deg2rad(360.0f);
            new (cRenderStateMan::m_state) tRenderState[8];
            cRenderStateMan_m_customIrradiance_word1 = 0;
            cRenderStateMan::m_customIrradiance.m_nameId[0] = 0;
            new (&cfm_def_Render_VisualFX_RenderState_ColourScale) tARGB(1.0f, 0.55f, 0.535f, 0.55f);
            new (&ColourScale) tARGB(cfm_sav_Render_VisualFX_RenderState_ColourScale_visualfx);
            new (&cfm_def_Render_VisualFX_RenderState_kDefaultGroundColour) tARGB(1.0f, 1.0f, 1.0f, 1.0f);
            new (&kDefaultGroundColour) tARGB(cfm_sav_Render_VisualFX_RenderState_kDefaultGroundColour_visualfx);
            new (&cfm_def_Render_VisualFX_RenderState_kDefaultLightMapColour) tARGB(1.0f, 1.0f, 1.0f, 1.0f);
            new (&kDefaultLightMapColour) tARGB(cfm_sav_Render_VisualFX_RenderState_kDefaultLightMapColour_visualfx);
            new (&kSplashScreenCenter) t2Vector(320.0f, 240.0f);
            new (&cfm_def_Render_Halo_SUN_kSunColour) tARGB(tRGB(1.0f, 1.0f, 0.5f));
            new (&kSunColour) tARGB(cfm_sav_Render_Halo_SUN_kSunColour_visualfx);
            new (&cfm_def_Render_Halo_SUN_LENS0_kLens0Colour) tARGB(1.0f, 1.0f, 1.0f, 0.0f);
            new (&kLens0Colour) tARGB(cfm_sav_Render_Halo_SUN_LENS0_kLens0Colour_visualfx);
            new (&cfm_def_Render_Halo_SUN_LENS1_kLens1Colour) tARGB(1.0f, 1.0f, 1.0f, 0.0f);
            new (&kLens1Colour) tARGB(cfm_sav_Render_Halo_SUN_LENS1_kLens1Colour_visualfx);
            new (&cfm_def_Render_Halo_SUN_LENS2_kLens2Colour) tARGB(1.0f, 1.0f, 1.0f, 0.0f);
            new (&kLens2Colour) tARGB(cfm_sav_Render_Halo_SUN_LENS2_kLens2Colour_visualfx);
            new (&cfm_def_Render_Halo_SUN_LENS3_kLens3Colour) tARGB(1.0f, 1.0f, 1.0f, 0.0f);
            new (&kLens3Colour) tARGB(cfm_sav_Render_Halo_SUN_LENS3_kLens3Colour_visualfx);
            new (&cfm_def_Render_Halo_SUN_LENS4_kLens4Colour) tARGB(1.0f, 1.0f, 1.0f, 0.0f);
            new (&kLens4Colour) tARGB(cfm_sav_Render_Halo_SUN_LENS4_kLens4Colour_visualfx);
            new (&cfm_def_Render_Halo_SUN_LENS5_kLens5Colour) tARGB(1.0f, 1.0f, 1.0f, 0.0f);
            new (&kLens5Colour) tARGB(cfm_sav_Render_Halo_SUN_LENS5_kLens5Colour_visualfx);
            new (&cfm_def_Render_Halo_SUN_LENS6_kLens6Colour) tARGB(1.0f, 1.0f, 1.0f, 0.0f);
            new (&kLens6Colour) tARGB(cfm_sav_Render_Halo_SUN_LENS6_kLens6Colour_visualfx);
            new (&cfm_def_Render_Halo_SUN_LENS7_kLens7Colour) tARGB(1.0f, 1.0f, 1.0f, 0.0f);
            new (&kLens7Colour) tARGB(cfm_sav_Render_Halo_SUN_LENS7_kLens7Colour_visualfx);
            new (&cfm_def_Render_Halo_SUN_LENS8_kLens8Colour) tARGB(1.0f, 1.0f, 1.0f, 0.0f);
            new (&kLens8Colour) tARGB(cfm_sav_Render_Halo_SUN_LENS8_kLens8Colour_visualfx);
        } else {
#if RETAIL_VTABLES
            // As g++ writes it for a static array: it looks whether there is one, and passes the destructor no flags.
            if (cAvalanche::m_activeNodes != 0) {
                tActiveAvalancheNode* node = cAvalanche_m_activeNodes_end;
                if (cAvalanche::m_activeNodes != node) {
                    do {
                        node--;
                        _$_20tActiveAvalancheNode(node, 0);
                    } while (node != cAvalanche::m_activeNodes);
                }
            }
#else
            tActiveAvalancheNode* node = cAvalanche::m_activeNodes + cAvalanche::kMaxActiveNodes;
            while (node != cAvalanche::m_activeNodes) {
                node--;
                node->~tActiveAvalancheNode();
            }
#endif /* RETAIL_VTABLES */
        }
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", getIdentityMatrixPtr);
#ifdef SKIP_ASM
extern "C" void* getIdentityMatrixPtr()
{
    return &t4mat_Identity;
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", func_002F7A60);
#ifdef SKIP_ASM
extern "C" void func_002F7A60(void)
{
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", __16tParticleEmitter);
#ifdef SKIP_ASM
tParticleEmitter::tParticleEmitter()
{
#ifdef HOST
    SeedX0 = -1.0f;     // retail leaves it as the heap had it
#endif /* HOST */
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", IsWakeActive__12cBoardWakeFX);
#ifdef SKIP_ASM
bool cBoardWakeFX::IsWakeActive()
{
    return mNumWakeLines > 0;
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", GetChunkySprayVelocity__12cBoardWakeFX);
#ifdef SKIP_ASM
// Of the newest slice.
t4Vector cBoardWakeFX::GetChunkySprayVelocity()
{
    return mWakeLines[mCurrentWakeLine].mVel[mWakeLineSegs - 1];
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", writeToReplayFrame__12cBoardWakeFX);
#ifdef SKIP_ASM
void cBoardWakeFX::writeToReplayFrame()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", readFromReplayFrame__12cBoardWakeFX);
#ifdef SKIP_ASM
void cBoardWakeFX::readFromReplayFrame()
{
    reset();
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", writeToReplayFrame__13cBoardSparkFX);
#ifdef SKIP_ASM
void cBoardSparkFX::writeToReplayFrame()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", readFromReplayFrame__13cBoardSparkFX);
#ifdef SKIP_ASM
void cBoardSparkFX::readFromReplayFrame()
{
    reset();
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", writeToReplayFrame__13cBoardTrailFX);
#ifdef SKIP_ASM
void cBoardTrailFX::writeToReplayFrame()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", readFromReplayFrame__13cBoardTrailFX);
#ifdef SKIP_ASM
void cBoardTrailFX::readFromReplayFrame()
{
    reset();
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", writeToReplayFrame__8cAngerFX);
#ifdef SKIP_ASM
void cAngerFX::writeToReplayFrame()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", readFromReplayFrame__8cAngerFX);
#ifdef SKIP_ASM
void cAngerFX::readFromReplayFrame()
{
    clearViewState();
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", writeToReplayFrame__18cPlayerIndicatorFX);
#ifdef SKIP_ASM
void cPlayerIndicatorFX::writeToReplayFrame()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", readFromReplayFrame__18cPlayerIndicatorFX);
#ifdef SKIP_ASM
void cPlayerIndicatorFX::readFromReplayFrame()
{
    reset();
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", writeToReplayFrame__14cAirStreamerFX);
#ifdef SKIP_ASM
void cAirStreamerFX::writeToReplayFrame()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", readFromReplayFrame__14cAirStreamerFX);
#ifdef SKIP_ASM
void cAirStreamerFX::readFromReplayFrame()
{
    reset();
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", writeToReplayFrame__8cPunchFX);
#ifdef SKIP_ASM
void cPunchFX::writeToReplayFrame()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", readFromReplayFrame__8cPunchFX);
#ifdef SKIP_ASM
void cPunchFX::readFromReplayFrame()
{
    reset();
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", func_002F7BC8);
#ifdef SKIP_ASM
extern "C" int func_002F7BC8(int arg0) {
    return arg0 + 4;
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", SetNumViews__10cLensFxMani);
#ifdef SKIP_ASM
void cLensFxMan::SetNumViews(int numViews)
{
    mNumViews = numViews;
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", Lock__10cLensFxManb);
#ifdef SKIP_ASM
void cLensFxMan::Lock(bool locked)
{
    mbLocked = locked;
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", isRecording__C7cReplay);
#ifdef SKIP_ASM
bool cReplay::isRecording() const
{
    return State == kGameRecording;
}
#endif

HEADER_INCLUDE_ASM("visualfx/all_in_one_visualfx", _$_13cVisualEffect);

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", update__13cVisualEffect);
#ifdef SKIP_ASM
void cVisualEffect::update()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", render__13cVisualEffect);
#ifdef SKIP_ASM
void cVisualEffect::render()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", deferredRender__13cVisualEffect);
#ifdef SKIP_ASM
void cVisualEffect::deferredRender()
{
}
#endif

HEADER_INCLUDE_ASM("visualfx/all_in_one_visualfx", __10cAvalanche);
HEADER_INCLUDE_ASM("visualfx/all_in_one_visualfx", Enable__10cAvalanche);
HEADER_INCLUDE_ASM("visualfx/all_in_one_visualfx", Recalc__10cAvalanche);
HEADER_INCLUDE_ASM("visualfx/all_in_one_visualfx", Brightness__10cAvalanche);
HEADER_INCLUDE_ASM("visualfx/all_in_one_visualfx", UseLightMapColour__10cAvalanche);
HEADER_INCLUDE_ASM("visualfx/all_in_one_visualfx", UseEndColour__10cAvalanche);
HEADER_INCLUDE_ASM("visualfx/all_in_one_visualfx", SquareLerp__10cAvalanche);
HEADER_INCLUDE_ASM("visualfx/all_in_one_visualfx", Save__10cAvalanche);
HEADER_INCLUDE_ASM("visualfx/all_in_one_visualfx", Load__10cAvalanche);
HEADER_INCLUDE_ASM("visualfx/all_in_one_visualfx", MinImpactVelocity__10cAvalanche);
HEADER_INCLUDE_ASM("visualfx/all_in_one_visualfx", RenderEmitters__10cAvalanche);
HEADER_INCLUDE_ASM("visualfx/all_in_one_visualfx", RenderLines__10cAvalanche);
HEADER_INCLUDE_ASM("visualfx/all_in_one_visualfx", Trigger__10cAvalanche);
HEADER_INCLUDE_ASM("visualfx/all_in_one_visualfx", Update__10cAvalanche);
HEADER_INCLUDE_ASM("visualfx/all_in_one_visualfx", UpdateTimeStep__10cAvalanche);
HEADER_INCLUDE_ASM("visualfx/all_in_one_visualfx", RotationalVelocityScale__10cAvalanche);
HEADER_INCLUDE_ASM("visualfx/all_in_one_visualfx", RandomBounceChance__10cAvalanche);
HEADER_INCLUDE_ASM("visualfx/all_in_one_visualfx", RandomBounceVelocityScaleXY__10cAvalanche);
HEADER_INCLUDE_ASM("visualfx/all_in_one_visualfx", RandomBounceVelocityScaleZ__10cAvalanche);
HEADER_INCLUDE_ASM("visualfx/all_in_one_visualfx", RandomBounceVelocityScale__10cAvalanche);
HEADER_INCLUDE_ASM("visualfx/all_in_one_visualfx", AvalancheId__10cAvalanche);
HEADER_INCLUDE_ASM("visualfx/all_in_one_visualfx", Gravity__10cAvalanche);
HEADER_INCLUDE_ASM("visualfx/all_in_one_visualfx", VelocityDamping__10cAvalanche);
HEADER_INCLUDE_ASM("visualfx/all_in_one_visualfx", NormalVelocityScale__10cAvalanche);
HEADER_INCLUDE_ASM("visualfx/all_in_one_visualfx", ForwardVelocityScale__10cAvalanche);
HEADER_INCLUDE_ASM("visualfx/all_in_one_visualfx", NormalToForwardScale__10cAvalanche);
HEADER_INCLUDE_ASM("visualfx/all_in_one_visualfx", MaxVelocity__10cAvalanche);
HEADER_INCLUDE_ASM("visualfx/all_in_one_visualfx", Damping__10cAvalanche);
HEADER_INCLUDE_ASM("visualfx/all_in_one_visualfx", NumParticles__10cAvalanche);
HEADER_INCLUDE_ASM("visualfx/all_in_one_visualfx", DefaultSize__10cAvalanche);
HEADER_INCLUDE_ASM("visualfx/all_in_one_visualfx", PatchColourScale__10cAvalanche);
HEADER_INCLUDE_ASM("visualfx/all_in_one_visualfx", PatchColourScale2__10cAvalanche);
HEADER_INCLUDE_ASM("visualfx/all_in_one_visualfx", Seed__10cAvalanche);
HEADER_INCLUDE_ASM("visualfx/all_in_one_visualfx", unresolve__10cAvalanche);
HEADER_INCLUDE_ASM("visualfx/all_in_one_visualfx", fileDataDeleteable__10cAvalanche);
HEADER_INCLUDE_ASM("visualfx/all_in_one_visualfx", isBadCookie__10cAvalanche);

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", writeToReplayFrame__13cSpeedBoostFX);
#ifdef SKIP_ASM
void cSpeedBoostFX::writeToReplayFrame()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", readFromReplayFrame__13cSpeedBoostFX);
#ifdef SKIP_ASM
void cSpeedBoostFX::readFromReplayFrame()
{
    reset();
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", writeToReplayFrame__13cTrickBoostFX);
#ifdef SKIP_ASM
void cTrickBoostFX::writeToReplayFrame()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", readFromReplayFrame__13cTrickBoostFX);
#ifdef SKIP_ASM
void cTrickBoostFX::readFromReplayFrame()
{
    reset();
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", writeToReplayFrame__15cDynamicSprayFX);
#ifdef SKIP_ASM
void cDynamicSprayFX::writeToReplayFrame()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", readFromReplayFrame__15cDynamicSprayFX);
#ifdef SKIP_ASM
void cDynamicSprayFX::readFromReplayFrame()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", _$_17cPowerUpFXToggles);
#ifdef SKIP_ASM
cPowerUpFXToggles::~cPowerUpFXToggles()
{
}
#endif

HEADER_INCLUDE_ASM("visualfx/all_in_one_visualfx", _$_15cFogParticleMan);

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", _$_18cPS2FogParticleMan);
#ifdef SKIP_ASM
cPS2FogParticleMan::~cPS2FogParticleMan()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", _$_14cSplashToggles);
#ifdef SKIP_ASM
cSplashToggles::~cSplashToggles()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", ShouldDisableSnowTrailSpray__18cAttachedEmitterFX);
#ifdef SKIP_ASM
int cAttachedEmitterFX::ShouldDisableSnowTrailSpray()
{
    return mDisableSnowTrailSpray;
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", writeToReplayFrame__18cAttachedEmitterFX);
#ifdef SKIP_ASM
void cAttachedEmitterFX::writeToReplayFrame()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", readFromReplayFrame__18cAttachedEmitterFX);
#ifdef SKIP_ASM
void cAttachedEmitterFX::readFromReplayFrame()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", IsTransitionActive__14cTransitionMan);
#ifdef SKIP_ASM
int cTransitionMan::IsTransitionActive()
{
    return mbPlayingTransition;
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", IsWaitingForScreenGrab__14cTransitionMan);
#ifdef SKIP_ASM
int cTransitionMan::IsWaitingForScreenGrab()
{
    return mRequestingScreenGrab;
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", GetTransitionInitiator__14cTransitionMan);
#ifdef SKIP_ASM
int cTransitionMan::GetTransitionInitiator()
{
    return mCurrentInitiator;
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", GetViewIndex__14cTransitionMan);
#ifdef SKIP_ASM
int cTransitionMan::GetViewIndex()
{
    return mViewIndex;
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", IsUsingTexture__14cTransitionMan);
#ifdef SKIP_ASM
int cTransitionMan::IsUsingTexture()
{
    return mUsingScreenGrab;
}
#endif

HEADER_INCLUDE_ASM("visualfx/all_in_one_visualfx", _$_14cTransitionObj);

HEADER_INCLUDE_ASM("visualfx/all_in_one_visualfx", _$_10cFade_TObj);

HEADER_INCLUDE_ASM("visualfx/all_in_one_visualfx", __10cFade_TObjG5tARGB);

HEADER_INCLUDE_ASM("visualfx/all_in_one_visualfx", _$_10cWipe_TObj);

HEADER_INCLUDE_ASM("visualfx/all_in_one_visualfx", _$_12cCircle_TObj);

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", _$_16cSnowfallToggles);
#ifdef SKIP_ASM
cSnowfallToggles::~cSnowfallToggles()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", writeToReplayFrame__9cSnowFallP14cBxReplayFrame);
#ifdef SKIP_ASM
void cSnowFall::writeToReplayFrame(cBxReplayFrame*)
{
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", testBit64);
#ifdef SKIP_ASM
extern "C" bool testBit64(ulong* bits, int n)
{
    ulong mask = (ulong)1 << n;
    return (*bits & mask) != 0;
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", _$_11cBoardTrail);
#ifdef SKIP_ASM
cBoardTrail::~cBoardTrail()
{
}
#endif

HEADER_INCLUDE_ASM("visualfx/all_in_one_visualfx", _$_22cCutSceneTransitionMan);

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", GetCurrentState__22cCutSceneTransitionMan);
#ifdef SKIP_ASM
int cCutSceneTransitionMan::GetCurrentState()
{
    return mCurrentState;
}
#endif
HEADER_INCLUDE_ASM("visualfx/all_in_one_visualfx", BoltOnsHaveBeenUpdated__18cBoltOnFXInterface);

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", _$_10cLightGlow);
#ifdef SKIP_ASM
cLightGlow::~cLightGlow()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", _$_9cDepthFog);
#ifdef SKIP_ASM
cDepthFog::~cDepthFog()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", _$_10cHeightFog);
#ifdef SKIP_ASM
cHeightFog::~cHeightFog()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", _$_7cShadow);
#ifdef SKIP_ASM
cShadow::~cShadow()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", _$_12cSnowSurface);
#ifdef SKIP_ASM
cSnowSurface::~cSnowSurface()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", _$_6cFlags);
#ifdef SKIP_ASM
cFlags::~cFlags()
{
}
#endif

HEADER_INCLUDE_ASM("visualfx/all_in_one_visualfx", _$_17cVisualEffectsMan);

HEADER_INCLUDE_ASM("visualfx/all_in_one_visualfx", _$_19cAIVisualEffectsMan);

//99.38%
INCLUDE_ASM("visualfx/all_in_one_visualfx", func_002F8370__FPv);
#ifdef SKIP_ASM
void func_002F8370(void* self)
{
    __sti__all_in_one_visualfx_cpp(1, 0xffff);
}
#endif

//99.38%
INCLUDE_ASM("visualfx/all_in_one_visualfx", func_002F8390__FPv);
#ifdef SKIP_ASM
void func_002F8390(void* self)
{
    __sti__all_in_one_visualfx_cpp(0, 0xffff);
}
#endif
