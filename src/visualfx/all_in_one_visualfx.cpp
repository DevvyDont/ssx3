#include "common.h"
#include "render/particle.h"
#include "visualfx/attachedemitterfx.h"
#include "worldpainter/worldpainterquery.h"
#include "vtable.h"
#include "visualfx/worldlightman.h"
#include "bx/appman.h"
#include "visualfx/snowfall.h"
#include "visualfx/visualeffectsman.h"
#include "visualfx/transitionobj.h"
#include "visualfx/aivisualeffectsman.h"
#include "visualfx/lensfx.h"
#include "visualfx/avalanche.h"
#include "placementnew.h"
#include "visualfx/cutscenetransitionman.h"
#include "replay/replay.h"
#include "visualfx/transitionman.h"
#include "visualfx/fog.h"
#include "ai/riderhandler.h"
#include "replay/bxreplayframe.h"
#include "be/beintnetwork.h"
#include "main/ssxapp.h"
#include "units.h"
#include "util/cfm_sav.h"
#include "worldpainter/regiontypes.h"
#include "bx/mathconst.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "visualfx/splashfx.h"

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", func_002F6B88);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
CFM_SAV_DECLARE(visualfx)
extern float D_004FAAF0[4];
extern float D_004FAB10[4];
extern float D_004FAB30[4];
extern float D_004FAB50[4];
extern float D_004FAB70[4];
extern float D_004FAB90[4];
extern float D_004FABB0[4];
extern float D_004FABD0[4];
extern float D_004FABF0[4];
extern float D_004FAC10[4];
extern float D_004FAC30[4];
extern float D_004FAC50[4];
extern float D_004FAC70[4];
WPR_DECLARE(visualfx)
extern int cRenderStateMan_m_customIrradiance;
extern int D_004A55B4;
struct sWlV3 {
    float x, y, z;
    sWlV3() {}
    sWlV3(float x_, float y_, float z_) : x(x_), y(y_), z(z_) {}
};
static inline void setCol(float* c, float a, const sWlV3& v)
{
    c[0] = a;
    c[1] = v.x;
    c[2] = v.y;
    c[3] = v.z;
}
struct sWlAvElem {
    char pad[0x30];
    sWlAvElem() {}
};
extern "C" void* __21cDynamicColourEmitter(void* self);
extern "C" void _$_20tActiveAvalancheNode(void* self, int flags);
struct sWlFx {
    char pad[0xD0];
    char emitter[0x2F0 - 0xD0];
    sWlFx() { __21cDynamicColourEmitter(emitter); }
};
struct sWlRsm {
    char pad[0xF0];
    sWlRsm() {}
};
inline void* operator new[](unsigned int, void* p) { return p; }
extern sWlAvElem vertlist[];
extern sWlAvElem collisionvertlist[];
extern sWlFx cAvalanche_m_activeNodes_view[] __asm__("cAvalanche_m_activeNodes");
#if !RETAIL_VTABLES
// The host's nodes: tActiveAvalancheNode is 0x300 bytes there (sWlFx's 0x2F0 is retail's), in avalanche.cpp's host
// storage of the label.
#endif /* !RETAIL_VTABLES */
// one past the end of cAvalanche_m_activeNodes[64] (the linker names that address cRenderStateMan_m_state)
extern sWlFx cRenderStateMan_m_state_end[] __asm__("cRenderStateMan_m_state");
extern sWlRsm cRenderStateMan_m_state[];
// Static constructors/destructors of this lump: the colour table, the avalanche particle
// arrays and fx objects (vertlist, collisionvertlist, cAvalanche_m_activeNodes), the render-state
// entries (cRenderStateMan_m_state) and the light colour presets.
/**
 * Runs the static constructors (@p init nonzero) or destructors (@p init 0) of this visual-effects unit's globals.
 *
 * Acts only for @p prio DEFAULT_INIT_PRIORITY (0xFFFF). Construction fills the colour preset table
 * cfm_sav_*..cAngerFX::aggressionLowColour (a, r, g, b), sets the region type constants kWPR_MusicTrigger..kWPR_Danger
 * to 0..13, constructs vertlist (2048), collisionvertlist (64) and cAvalanche_m_activeNodes (64, each with a
 * cDynamicColourEmitter at +0xD0), sets kBeamPulseRate to 2 pi, constructs the 8 cRenderStateMan_m_state rows, clears
 * the custom irradiance name cRenderStateMan_m_customIrradiance, copies presets into the colours
 * D_004FAAF0..kLens8Colour and sets kSplashScreenCenter to (320, 240). Destruction runs
 * tActiveAvalancheNode::~tActiveAvalancheNode on the 64 active avalanche nodes, last first. func_002F8370 and
 * func_002F8390 call it.
 *
 * @param init  nonzero to construct, 0 to destroy
 * @param prio  the init priority; only DEFAULT_INIT_PRIORITY does anything
 */
void func_002F6B88(int init, int prio)
{
    if (prio == DEFAULT_INIT_PRIORITY) {
        if (init) {
            CFM_SAV_CONSTRUCT(visualfx);
            *(char*)&kAnimIDInvalid_visualfx = -1;
            kAnimIDInvalid_visualfx = (kAnimIDInvalid_visualfx & 0xFF) | 0xFFFFFF00u;
            cAngerFX::aggression4Colour[0] = 1.0f;
            cAngerFX::aggression4Colour[1] = 1.0f;
            // LENS0's .B is 0.0f; a plain 0.0f here compiles differently
            cAngerFX::aggression4Colour[2] = cfm_sav_Render_Halo_SUN_LENS0_kLens0Colour_visualfx.B;
            cAngerFX::aggression4Colour[3] = cfm_sav_Render_Halo_SUN_LENS0_kLens0Colour_visualfx.B;
            cAngerFX::aggression3Colour[0] = 1.0f;
            cAngerFX::aggression3Colour[1] = 1.0f;
            cAngerFX::aggression3Colour[2] = 0.5f;
            cAngerFX::aggression3Colour[3] = cfm_sav_Render_Halo_SUN_LENS0_kLens0Colour_visualfx.B;
            cAngerFX::aggression2Colour[0] = 1.0f;
            cAngerFX::aggression2Colour[1] = 1.0f;
            cAngerFX::aggression2Colour[2] = 1.0f;
            cAngerFX::aggression2Colour[3] = cfm_sav_Render_Halo_SUN_LENS0_kLens0Colour_visualfx.B;
            cAngerFX::aggressionLowColour[0] = 1.0f;
            cAngerFX::aggressionLowColour[1] = 1.0f;
            cAngerFX::aggressionLowColour[2] = 1.0f;
            cAngerFX::aggressionLowColour[3] = 1.0f;
            kNullNameField_visualfx_word1 = 0;
            kNullNameField_visualfx = 0;
            WPR_CONSTRUCT(visualfx);
            new (vertlist) sWlAvElem[2048];
            new (collisionvertlist) sWlAvElem[64];
#if RETAIL_VTABLES
            new (cAvalanche_m_activeNodes_view) sWlFx[64];
#else
            for (int node = 0; node < 64; node++) {
                new (&cAvalanche_m_activeNodes[node]) tActiveAvalancheNode;
            }
#endif /* RETAIL_VTABLES */
            kBeamPulseRate = deg2rad(360.0f);
            new (cRenderStateMan_m_state) sWlRsm[8];
            D_004A55B4 = 0;
            cRenderStateMan_m_customIrradiance = 0;
            D_004FAAF0[0] = 1.0f;
            D_004FAAF0[1] = 0.55f;
            D_004FAAF0[2] = 0.535f;
            D_004FAAF0[3] = 0.55f;
            new (&ColourScale) tARGB(cfm_sav_Render_VisualFX_RenderState_ColourScale_visualfx);
            D_004FAB10[0] = 1.0f;
            D_004FAB10[1] = 1.0f;
            D_004FAB10[2] = 1.0f;
            D_004FAB10[3] = 1.0f;
            new (&kDefaultGroundColour) tARGB(cfm_sav_Render_VisualFX_RenderState_kDefaultGroundColour_visualfx);
            D_004FAB30[0] = 1.0f;
            D_004FAB30[1] = 1.0f;
            D_004FAB30[2] = 1.0f;
            D_004FAB30[3] = 1.0f;
            new (&kDefaultLightMapColour) tARGB(cfm_sav_Render_VisualFX_RenderState_kDefaultLightMapColour_visualfx);
            kSplashScreenCenter.x = 320.0f;
            kSplashScreenCenter.y = 240.0f;
            setCol(D_004FAB50, 1.0f, sWlV3(1.0f, 1.0f, 0.5f));
            new (&kSunColour) tARGB(cfm_sav_Render_Halo_SUN_kSunColour_visualfx);
            D_004FAB70[0] = 1.0f;
            D_004FAB70[1] = 1.0f;
            D_004FAB70[2] = 1.0f;
            D_004FAB70[3] = 0.0f;
            new (&kLens0Colour) tARGB(cfm_sav_Render_Halo_SUN_LENS0_kLens0Colour_visualfx);
            D_004FAB90[0] = 1.0f;
            D_004FAB90[1] = 1.0f;
            D_004FAB90[2] = 1.0f;
            D_004FAB90[3] = 0.0f;
            new (&kLens1Colour) tARGB(cfm_sav_Render_Halo_SUN_LENS1_kLens1Colour_visualfx);
            D_004FABB0[0] = 1.0f;
            D_004FABB0[1] = 1.0f;
            D_004FABB0[2] = 1.0f;
            D_004FABB0[3] = 0.0f;
            new (&kLens2Colour) tARGB(cfm_sav_Render_Halo_SUN_LENS2_kLens2Colour_visualfx);
            D_004FABD0[0] = 1.0f;
            D_004FABD0[1] = 1.0f;
            D_004FABD0[2] = 1.0f;
            D_004FABD0[3] = 0.0f;
            new (&kLens3Colour) tARGB(cfm_sav_Render_Halo_SUN_LENS3_kLens3Colour_visualfx);
            D_004FABF0[0] = 1.0f;
            D_004FABF0[1] = 1.0f;
            D_004FABF0[2] = 1.0f;
            D_004FABF0[3] = 0.0f;
            new (&kLens4Colour) tARGB(cfm_sav_Render_Halo_SUN_LENS4_kLens4Colour_visualfx);
            D_004FAC10[0] = 1.0f;
            D_004FAC10[1] = 1.0f;
            D_004FAC10[2] = 1.0f;
            D_004FAC10[3] = 0.0f;
            new (&kLens5Colour) tARGB(cfm_sav_Render_Halo_SUN_LENS5_kLens5Colour_visualfx);
            D_004FAC30[0] = 1.0f;
            D_004FAC30[1] = 1.0f;
            D_004FAC30[2] = 1.0f;
            D_004FAC30[3] = 0.0f;
            new (&kLens6Colour) tARGB(cfm_sav_Render_Halo_SUN_LENS6_kLens6Colour_visualfx);
            D_004FAC50[0] = 1.0f;
            D_004FAC50[1] = 1.0f;
            D_004FAC50[2] = 1.0f;
            D_004FAC50[3] = 0.0f;
            new (&kLens7Colour) tARGB(cfm_sav_Render_Halo_SUN_LENS7_kLens7Colour_visualfx);
            D_004FAC70[0] = 1.0f;
            D_004FAC70[1] = 1.0f;
            D_004FAC70[2] = 1.0f;
            D_004FAC70[3] = 0.0f;
            new (&kLens8Colour) tARGB(cfm_sav_Render_Halo_SUN_LENS8_kLens8Colour_visualfx);
        } else {
#if RETAIL_VTABLES
            if (cAvalanche_m_activeNodes_view != 0) {
                sWlFx* avalancheNode = cRenderStateMan_m_state_end;
                if (cAvalanche_m_activeNodes_view != cRenderStateMan_m_state_end) {
                    do {
                        avalancheNode--;
                        _$_20tActiveAvalancheNode(avalancheNode, 0);
                    } while (avalancheNode != cAvalanche_m_activeNodes_view);
                }
            }
#else
            for (int node = 64; node-- > 0;) {
                cAvalanche_m_activeNodes[node].~tActiveAvalancheNode();
            }
#endif /* RETAIL_VTABLES */
        }
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", getIdentityMatrixPtr);
#ifdef SKIP_ASM
/**
 * Returns the identity matrix t4mat_Identity.
 *
 * Nothing in the retail code references it.
 *
 * @return pointer to t4mat_Identity
 */
extern "C" void* getIdentityMatrixPtr()
{
    return &t4mat_Identity;
}
#endif
//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", func_002F7A60);
#ifdef SKIP_ASM
/**
 * Does nothing.
 *
 * Nothing in the retail code references it.
 */
extern "C" void func_002F7A60(void) {

}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", __16tParticleEmitter);
#ifdef SKIP_ASM
/**
 * Constructs a particle emitter; retail initialises nothing.
 *
 * The cStaticEmitter and cDynamicEmitter constructors build their embedded emitter (+0x10, +0x20) with it, and
 * cBoardSparkFX's a new 336-byte "Board_Spark_Emitter" before tParticleEmitter::randomize.
 *
 * Host: SeedX0 starts at -1 (no seed yet). Three first setups pass the new emitter's own SeedX0 as the seed:
 * cDynamicSprayFX::reinitEmitters from its constructor, cBoardSparkFX's constructor and
 * cAttachedEmitterFX::createEmitter. setupEmitter randomises a negative seed (nine BXrand draws) and otherwise keeps
 * it with the other eight seeds unset, so on the PS2 the heap's leftovers decide per emitter. The draws consumed then
 * move every later BXrand pick: the race's intro NIS (GetScriptFromCategory), on which the race's start depends, and
 * the song (round N0E2: moving objects out of the heap changed the song that way). -1 is the seed every other fresh
 * emitter gets (the effect modifiers' setupEmitter(-1), cBoardSparkFX's own randomize).
 */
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
/**
 * Returns whether the wake has any lines (mNumWakeLines, +0x4, greater than 0).
 *
 * Nothing in the retail code references it.
 *
 * @return true when mNumWakeLines (+0x4) > 0, else false
 */
bool cBoardWakeFX::IsWakeActive()
{
    return (mNumWakeLines) > 0;
}
#endif
//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", cBoardWakeFX_GetChunkySprayVelocity);
#ifdef SKIP_ASM
/**
 * Returns the wake's chunky-spray velocity: the 16-byte vector (lq/sq) mWakeLines[mCurrentWakeLine].mVel[mWakeLineSegs - 1],
 * i.e. the newest segment's velocity row of the current wake line (0x70-byte lines from mWakeLines).
 *
 * The preview's GetChunkySprayVelocity__12cBoardWakeFX has the same body. Nothing in the retail code references this copy.
 *
 * @param out  receives the velocity (the hidden t4Vector result)
 * @param arg1  the board wake effect
 * @return @p out
 */
// PORT: 64-bit `long` (8 bytes on EE, 4 on Windows); use int64_t/uint64_t off-PS2.
extern "C" long long *cBoardWakeFX_GetChunkySprayVelocity(long long *out, cBoardWakeFX* arg1) {
    *out = *(long long*)&arg1->mWakeLines[arg1->mCurrentWakeLine].mVel[arg1->mWakeLineSegs - 1];
    return out;
}
#endif
//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", writeToReplayFrame__12cBoardWakeFX);
#ifdef SKIP_ASM
/**
 * Does nothing.
 *
 * It is paired with cBoardWakeFX::readFromReplayFrame, which forwards to the cBoardWakeFX function cBoardWakeFX::reset.
 * Nothing in the retail code references it.
 */
void cBoardWakeFX::writeToReplayFrame() {

}
#endif
//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", readFromReplayFrame__12cBoardWakeFX);
#ifdef SKIP_ASM
/**
 * Calls reset (cBoardWakeFX::reset).
 *
 * cBoardWakeFX::reset sits between the cBoardWakeFX destructor and update, where On Tour
 * declares reset. Nothing in the retail code references it.
 */
void cBoardWakeFX::readFromReplayFrame()
{
    reset();
}
#endif
//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", writeToReplayFrame__13cBoardSparkFX);
#ifdef SKIP_ASM
/**
 * Does nothing.
 *
 * It is paired with cBoardSparkFX::readFromReplayFrame, which forwards to the cBoardSparkFX function cBoardSparkFX::reset.
 * Nothing in the retail code references it.
 */
void cBoardSparkFX::writeToReplayFrame() {

}
#endif
//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", readFromReplayFrame__13cBoardSparkFX);
#ifdef SKIP_ASM
/**
 * Calls reset (cBoardSparkFX::reset).
 *
 * cBoardSparkFX::reset sits between the cBoardSparkFX destructor and update, where On
 * Tour declares reset. Nothing in the retail code references it.
 */
void cBoardSparkFX::readFromReplayFrame()
{
    reset();
}
#endif
//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", writeToReplayFrame__13cBoardTrailFX);
#ifdef SKIP_ASM
/**
 * Does nothing.
 *
 * It is paired with cBoardTrailFX::readFromReplayFrame, which forwards to the cBoardTrailFX function cBoardTrailFX::reset. Nothing in the
 * retail code references it.
 */
void cBoardTrailFX::writeToReplayFrame() {

}
#endif
//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", readFromReplayFrame__13cBoardTrailFX);
#ifdef SKIP_ASM
/**
 * Calls reset (cBoardTrailFX::reset).
 *
 * Nothing in the retail code references it.
 */
void cBoardTrailFX::readFromReplayFrame()
{
    reset();
}
#endif
//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", writeToReplayFrame__8cAngerFX);
#ifdef SKIP_ASM
/**
 * Does nothing.
 *
 * It is paired with cAngerFX::readFromReplayFrame, which forwards to the cAngerFX function cAngerFX::clearViewState. Nothing in the retail code
 * references it.
 */
void cAngerFX::writeToReplayFrame() {

}
#endif
//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", readFromReplayFrame__8cAngerFX);
#ifdef SKIP_ASM
/**
 * Calls clearViewState (cAngerFX::clearViewState).
 *
 * cAngerFX::clearViewState is the cAngerFX function after its constructor and destructor. Nothing in the retail code references
 * it.
 */
void cAngerFX::readFromReplayFrame()
{
    clearViewState();
}
#endif
//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", writeToReplayFrame__18cPlayerIndicatorFX);
#ifdef SKIP_ASM
/**
 * Does nothing.
 *
 * It is paired with cPlayerIndicatorFX::readFromReplayFrame, which forwards to the cPlayerIndicatorFX function
 * cPlayerIndicatorFX::reset. Nothing in the retail code references it.
 */
void cPlayerIndicatorFX::writeToReplayFrame() {

}
#endif
//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", readFromReplayFrame__18cPlayerIndicatorFX);
#ifdef SKIP_ASM
/**
 * Calls reset (cPlayerIndicatorFX::reset).
 *
 * cPlayerIndicatorFX::reset sits between the cPlayerIndicatorFX destructor and update,
 * where On Tour declares reset. Nothing in the retail code references it.
 */
void cPlayerIndicatorFX::readFromReplayFrame()
{
    reset();
}
#endif
//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", writeToReplayFrame__14cAirStreamerFX);
#ifdef SKIP_ASM
/**
 * Does nothing.
 *
 * It is paired with cAirStreamerFX::readFromReplayFrame, which forwards to the cAirStreamerFX function cAirStreamerFX::reset.
 * Nothing in the retail code references it.
 */
void cAirStreamerFX::writeToReplayFrame() {

}
#endif
//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", readFromReplayFrame__14cAirStreamerFX);
#ifdef SKIP_ASM
/**
 * Calls reset (cAirStreamerFX::reset).
 *
 * cAirStreamerFX::reset sits between the cAirStreamerFX destructor and update, where On
 * Tour declares reset. Nothing in the retail code references it.
 */
void cAirStreamerFX::readFromReplayFrame()
{
    reset();
}
#endif
//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", writeToReplayFrame__8cPunchFX);
#ifdef SKIP_ASM
/**
 * Does nothing.
 *
 * It is paired with cPunchFX::readFromReplayFrame, which forwards to the cPunchFX function cPunchFX::reset. Nothing in the
 * retail code references it.
 */
void cPunchFX::writeToReplayFrame() {

}
#endif
//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", readFromReplayFrame__8cPunchFX);
#ifdef SKIP_ASM
/**
 * Calls reset (cPunchFX::reset).
 *
 * cPunchFX::reset sits between the cPunchFX destructor and update, where On Tour
 * declares reset. Nothing in the retail code references it.
 */
void cPunchFX::readFromReplayFrame()
{
    reset();
}
#endif
//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", func_002F7BC8);
#ifdef SKIP_ASM
/**
 * Returns @p arg0 + 4.
 *
 * Nothing in the retail code references it.
 *
 * @param arg0  the base address
 * @return @p arg0 + 4
 */
extern "C" int func_002F7BC8(int arg0) {
    return arg0 + 4;
}
#endif
//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", SetNumViews__10cLensFxMani);
#ifdef SKIP_ASM
/**
 * Sets the lens effect manager's view count (+0x6490).
 *
 * The lens code reads it as the number of views to process. Nothing in the retail code references it.
 *
 * @param numViews  the number of views
 */
void cLensFxMan::SetNumViews(int numViews)
{
    mNumViews = numViews;
}
#endif
//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", Lock__10cLensFxManb);
#ifdef SKIP_ASM
/**
 * Sets the lens effect manager's lock flag (+0x6494).
 *
 * cGame::renderLightHalos sets the same flag to 1 while it adds and renders halos and back to 0 after. Nothing in the
 * retail code references it.
 *
 * @param locked  the flag
 */
void cLensFxMan::Lock(bool locked)
{
    mbLocked = locked;
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", isRecording__C7cReplay);
#ifdef SKIP_ASM
/**
 * Returns whether the replay is recording (State is kGameRecording).
 *
 * cVisualEffectsMan_commonUpdate calls it on the game's Replay: lightning is enabled when the state is 1 or this
 * returns true.
 *
 * @return true when the state is 0 (kGameRecording), else false
 */
bool cReplay::isRecording() const
{
    return State == kGameRecording;
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", cVisualEffect__cVisualEffect);
#ifdef SKIP_ASM
/**
 * Destroys a visual effect: re-installs the base vtable cVisualEffect_vtbl and frees the object when bit 0 of @p flags is set.
 *
 * It is the destructor slot of cVisualEffect_vtbl, whose next slots are cVisualEffect::update, cVisualEffect::render and
 * cVisualEffect::deferredRender.
 *
 * @param flags  g++ destructor flags; bit 0 frees the object
 */
extern "C" void cVisualEffect__cVisualEffect(cVisualEffect* self, int flags)
{
    self->cVisualEffect::~cVisualEffect();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", update__13cVisualEffect);
#ifdef SKIP_ASM
/**
 * Does nothing: the base visual effect's per-frame update.
 *
 * It is the slot after the destructor in cVisualEffect_vtbl and in the effect vtables built on it (cLightGlow_vtbl and others).
 */
void cVisualEffect::update()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", render__13cVisualEffect);
#ifdef SKIP_ASM
/**
 * Does nothing: the base visual effect's render.
 *
 * It is the slot after cVisualEffect::update in cVisualEffect_vtbl and in the effect vtables built on it.
 */
void cVisualEffect::render()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", deferredRender__13cVisualEffect);
#ifdef SKIP_ASM
/**
 * Draws nothing: cVisualEffect's deferredRender has an empty body.
 */
void cVisualEffect::deferredRender()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", cAvalanche_cAvalanche);
#ifdef SKIP_ASM
/**
 * Constructs an avalanche manager: installs cAvalanche_vtbl and runs init; the out-of-line copy of the inline
 * cAvalanche constructor.
 *
 * Nothing in the retail code references it.
 *
 * @return @p self
 */
extern "C" void* cAvalanche_cAvalanche(cAvalanche* self)
{
    return new (self) cAvalanche;
}
#endif
//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", Enable__10cAvalanche);
#ifdef SKIP_ASM
/**
 * Returns the address of the avalanche setting cAvalanche::m_Enable.
 *
 * The C definition takes no arguments; the accessor's this register is ignored. Nothing in the retail code references
 * it.
 *
 * @return pointer to cAvalanche::m_Enable
 */
int* cAvalanche::Enable() {
    return &cAvalanche::m_Enable;
}
#endif
//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", Recalc__10cAvalanche);
#ifdef SKIP_ASM
/**
 * Returns the address of the avalanche setting cAvalanche::m_Recalc.
 *
 * The C definition takes no arguments; the accessor's this register is ignored. Nothing in the retail code references
 * it.
 *
 * @return pointer to cAvalanche::m_Recalc
 */
int* cAvalanche::Recalc() {
    return &cAvalanche::m_Recalc;
}
#endif
//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", Brightness__10cAvalanche);
#ifdef SKIP_ASM
extern int cAvalanche_m_Brightness;

/**
 * Returns the address of the avalanche setting cAvalanche_m_Brightness (the word after cAvalanche::m_Recalc).
 *
 * The C definition takes no arguments; the accessor's this register is ignored. Nothing in the retail code references
 * it.
 *
 * @return pointer to cAvalanche_m_Brightness
 */
int* cAvalanche::Brightness() {
    return &cAvalanche_m_Brightness;
}
#endif
//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", UseLightMapColour__10cAvalanche);
#ifdef SKIP_ASM
/**
 * Returns the address of the avalanche setting cAvalanche::m_UseLightMapColour.
 *
 * The C definition takes no arguments; the accessor's this register is ignored. Nothing in the retail code references
 * it.
 *
 * @return pointer to cAvalanche::m_UseLightMapColour
 */
int* cAvalanche::UseLightMapColour() {
    return &cAvalanche::m_UseLightMapColour;
}
#endif
//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", UseEndColour__10cAvalanche);
#ifdef SKIP_ASM
/**
 * Returns the address of the avalanche setting cAvalanche::m_UseEndColour.
 *
 * The C definition takes no arguments; the accessor's this register is ignored. Nothing in the retail code references
 * it.
 *
 * @return pointer to cAvalanche::m_UseEndColour
 */
int* cAvalanche::UseEndColour() {
    return &cAvalanche::m_UseEndColour;
}
#endif
//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", SquareLerp__10cAvalanche);
#ifdef SKIP_ASM
/**
 * Returns the address of the avalanche setting cAvalanche::m_SquareLerp.
 *
 * The C definition takes no arguments; the accessor's this register is ignored. Nothing in the retail code references
 * it.
 *
 * @return pointer to cAvalanche::m_SquareLerp
 */
int* cAvalanche::SquareLerp() {
    return &cAvalanche::m_SquareLerp;
}
#endif
//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", Save__10cAvalanche);
#ifdef SKIP_ASM
/**
 * Returns the address of the avalanche setting cAvalanche::m_Save.
 *
 * The C definition takes no arguments; the accessor's this register is ignored. Nothing in the retail code references
 * it.
 *
 * @return pointer to cAvalanche::m_Save
 */
int* cAvalanche::Save() {
    return &cAvalanche::m_Save;
}
#endif
//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", Load__10cAvalanche);
#ifdef SKIP_ASM
/**
 * Returns the address of the avalanche setting cAvalanche::m_Load.
 *
 * The C definition takes no arguments; the accessor's this register is ignored. Nothing in the retail code references
 * it.
 *
 * @return pointer to cAvalanche::m_Load
 */
int* cAvalanche::Load() {
    return &cAvalanche::m_Load;
}
#endif
//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", MinImpactVelocity__10cAvalanche);
#ifdef SKIP_ASM
extern int cAvalanche_m_MinImpactVelocity;

/**
 * Returns the address of the avalanche setting cAvalanche_m_MinImpactVelocity.
 *
 * The C definition takes no arguments; the accessor's this register is ignored. Nothing in the retail code references
 * it.
 *
 * @return pointer to cAvalanche_m_MinImpactVelocity
 */
int* cAvalanche::MinImpactVelocity() {
    return &cAvalanche_m_MinImpactVelocity;
}
#endif
//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", RenderEmitters__10cAvalanche);
#ifdef SKIP_ASM
/**
 * Returns the address of the avalanche setting cAvalanche::m_RenderEmitters.
 *
 * The C definition takes no arguments; the accessor's this register is ignored. Nothing in the retail code references
 * it.
 *
 * @return pointer to cAvalanche::m_RenderEmitters
 */
int* cAvalanche::RenderEmitters() {
    return &cAvalanche::m_RenderEmitters;
}
#endif
//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", RenderLines__10cAvalanche);
#ifdef SKIP_ASM
/**
 * Returns the address of the avalanche setting cAvalanche::m_RenderLines (the word before cAvalanche::m_Trigger).
 *
 * The C definition takes no arguments; the accessor's this register is ignored. Nothing in the retail code references
 * it.
 *
 * @return pointer to cAvalanche::m_RenderLines
 */
int* cAvalanche::RenderLines() {
    return &cAvalanche::m_RenderLines;
}
#endif
//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", Trigger__10cAvalanche);
#ifdef SKIP_ASM
/**
 * Returns the address of the avalanche setting cAvalanche::m_Trigger.
 *
 * The C definition takes no arguments; the accessor's this register is ignored. Nothing in the retail code references
 * it.
 *
 * @return pointer to cAvalanche::m_Trigger
 */
int* cAvalanche::Trigger() {
    return &cAvalanche::m_Trigger;
}
#endif
//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", Update__10cAvalanche);
#ifdef SKIP_ASM
/**
 * Returns the address of the avalanche setting cAvalanche::m_Update.
 *
 * The C definition takes no arguments; the accessor's this register is ignored. Nothing in the retail code references
 * it.
 *
 * @return pointer to cAvalanche::m_Update
 */
int* cAvalanche::Update() {
    return &cAvalanche::m_Update;
}
#endif
//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", UpdateTimeStep__10cAvalanche);
#ifdef SKIP_ASM
extern int cAvalanche_m_UpdateTimeStep;

/**
 * Returns the address of the avalanche setting cAvalanche_m_UpdateTimeStep.
 *
 * The C definition takes no arguments; the accessor's this register is ignored. Nothing in the retail code references
 * it.
 *
 * @return pointer to cAvalanche_m_UpdateTimeStep
 */
int* cAvalanche::UpdateTimeStep() {
    return &cAvalanche_m_UpdateTimeStep;
}
#endif
//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", RotationalVelocityScale__10cAvalanche);
#ifdef SKIP_ASM
extern int cAvalanche_m_RotationalVelocityScale;

/**
 * Returns the address of the avalanche setting cAvalanche_m_RotationalVelocityScale.
 *
 * The C definition takes no arguments; the accessor's this register is ignored. Nothing in the retail code references
 * it.
 *
 * @return pointer to cAvalanche_m_RotationalVelocityScale
 */
int* cAvalanche::RotationalVelocityScale() {
    return &cAvalanche_m_RotationalVelocityScale;
}
#endif
//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", RandomBounceChance__10cAvalanche);
#ifdef SKIP_ASM
extern int cAvalanche_m_RandomBounceChance;

/**
 * Returns the address of the avalanche setting cAvalanche_m_RandomBounceChance.
 *
 * The C definition takes no arguments; the accessor's this register is ignored. Nothing in the retail code references
 * it.
 *
 * @return pointer to cAvalanche_m_RandomBounceChance
 */
int* cAvalanche::RandomBounceChance() {
    return &cAvalanche_m_RandomBounceChance;
}
#endif
//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", RandomBounceVelocityScaleXY__10cAvalanche);
#ifdef SKIP_ASM
extern int cAvalanche_m_RandomBounceVelocityScaleXY;

/**
 * Returns the address of the avalanche setting cAvalanche_m_RandomBounceVelocityScaleXY.
 *
 * The C definition takes no arguments; the accessor's this register is ignored. Nothing in the retail code references
 * it.
 *
 * @return pointer to cAvalanche_m_RandomBounceVelocityScaleXY
 */
int* cAvalanche::RandomBounceVelocityScaleXY() {
    return &cAvalanche_m_RandomBounceVelocityScaleXY;
}
#endif
//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", RandomBounceVelocityScaleZ__10cAvalanche);
#ifdef SKIP_ASM
extern int cAvalanche_m_RandomBounceVelocityScaleZ;

/**
 * Returns the address of the avalanche setting cAvalanche_m_RandomBounceVelocityScaleZ.
 *
 * The C definition takes no arguments; the accessor's this register is ignored. Nothing in the retail code references
 * it.
 *
 * @return pointer to cAvalanche_m_RandomBounceVelocityScaleZ
 */
int* cAvalanche::RandomBounceVelocityScaleZ() {
    return &cAvalanche_m_RandomBounceVelocityScaleZ;
}
#endif
//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", RandomBounceVelocityScale__10cAvalanche);
#ifdef SKIP_ASM
extern int cAvalanche_m_RandomBounceVelocityScale;

/**
 * Returns the address of the avalanche setting cAvalanche_m_RandomBounceVelocityScale.
 *
 * The C definition takes no arguments; the accessor's this register is ignored. Nothing in the retail code references
 * it.
 *
 * @return pointer to cAvalanche_m_RandomBounceVelocityScale
 */
int* cAvalanche::RandomBounceVelocityScale() {
    return &cAvalanche_m_RandomBounceVelocityScale;
}
#endif
//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", AvalancheId__10cAvalanche);
#ifdef SKIP_ASM
/**
 * Returns the address of the avalanche setting cAvalanche::m_AvalancheId.
 *
 * The C definition takes no arguments; the accessor's this register is ignored. Nothing in the retail code references
 * it.
 *
 * @return pointer to cAvalanche::m_AvalancheId
 */
int* cAvalanche::AvalancheId() {
    return &cAvalanche::m_AvalancheId;
}
#endif
//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", Gravity__10cAvalanche);
#ifdef SKIP_ASM
extern int cAvalanche_m_Gravity;

/**
 * Returns the address of the avalanche setting cAvalanche_m_Gravity.
 *
 * The C definition takes no arguments; the accessor's this register is ignored. Nothing in the retail code references
 * it.
 *
 * @return pointer to cAvalanche_m_Gravity
 */
int* cAvalanche::Gravity() {
    return &cAvalanche_m_Gravity;
}
#endif
//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", VelocityDamping__10cAvalanche);
#ifdef SKIP_ASM
extern int cAvalanche_m_VelocityDamping;

/**
 * Returns the address of the avalanche setting cAvalanche_m_VelocityDamping (the word between cAvalanche_m_Gravity and
 * cAvalanche_m_NormalVelocityScale).
 *
 * The C definition takes no arguments; the accessor's this register is ignored. Nothing in the retail code references
 * it.
 *
 * @return pointer to cAvalanche_m_VelocityDamping
 */
int* cAvalanche::VelocityDamping() {
    return &cAvalanche_m_VelocityDamping;
}
#endif
//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", NormalVelocityScale__10cAvalanche);
#ifdef SKIP_ASM
extern int cAvalanche_m_NormalVelocityScale;

/**
 * Returns the address of the avalanche setting cAvalanche_m_NormalVelocityScale.
 *
 * The C definition takes no arguments; the accessor's this register is ignored. Nothing in the retail code references
 * it.
 *
 * @return pointer to cAvalanche_m_NormalVelocityScale
 */
int* cAvalanche::NormalVelocityScale() {
    return &cAvalanche_m_NormalVelocityScale;
}
#endif
//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", ForwardVelocityScale__10cAvalanche);
#ifdef SKIP_ASM
extern int cAvalanche_m_ForwardVelocityScale;

/**
 * Returns the address of the avalanche setting cAvalanche_m_ForwardVelocityScale (the word after cAvalanche_m_NormalVelocityScale).
 *
 * The C definition takes no arguments; the accessor's this register is ignored. Nothing in the retail code references
 * it.
 *
 * @return pointer to cAvalanche_m_ForwardVelocityScale
 */
int* cAvalanche::ForwardVelocityScale() {
    return &cAvalanche_m_ForwardVelocityScale;
}
#endif
//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", NormalToForwardScale__10cAvalanche);
#ifdef SKIP_ASM
extern int cAvalanche_m_NormalToForwardScale;

/**
 * Returns the address of the avalanche setting cAvalanche_m_NormalToForwardScale.
 *
 * The C definition takes no arguments; the accessor's this register is ignored. Nothing in the retail code references
 * it.
 *
 * @return pointer to cAvalanche_m_NormalToForwardScale
 */
int* cAvalanche::NormalToForwardScale() {
    return &cAvalanche_m_NormalToForwardScale;
}
#endif
//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", MaxVelocity__10cAvalanche);
#ifdef SKIP_ASM
extern int cAvalanche_m_MaxVelocity;

/**
 * Returns the address of the avalanche setting cAvalanche_m_MaxVelocity.
 *
 * The C definition takes no arguments; the accessor's this register is ignored. Nothing in the retail code references
 * it.
 *
 * @return pointer to cAvalanche_m_MaxVelocity
 */
int* cAvalanche::MaxVelocity() {
    return &cAvalanche_m_MaxVelocity;
}
#endif
//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", Damping__10cAvalanche);
#ifdef SKIP_ASM
extern int cAvalanche_m_Damping;

/**
 * Returns the address of the avalanche setting cAvalanche_m_Damping.
 *
 * The C definition takes no arguments; the accessor's this register is ignored. Nothing in the retail code references
 * it.
 *
 * @return pointer to cAvalanche_m_Damping
 */
int* cAvalanche::Damping() {
    return &cAvalanche_m_Damping;
}
#endif
//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", NumParticles__10cAvalanche);
#ifdef SKIP_ASM
/**
 * Returns the address of the avalanche setting cAvalanche::m_NumParticles.
 *
 * The C definition takes no arguments; the accessor's this register is ignored. Nothing in the retail code references
 * it.
 *
 * @return pointer to cAvalanche::m_NumParticles
 */
int* cAvalanche::NumParticles() {
    return &cAvalanche::m_NumParticles;
}
#endif
//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", DefaultSize__10cAvalanche);
#ifdef SKIP_ASM
extern int cAvalanche_m_DefaultSize;

/**
 * Returns the address of the avalanche setting cAvalanche_m_DefaultSize.
 *
 * The C definition takes no arguments; the accessor's this register is ignored. Nothing in the retail code references
 * it.
 *
 * @return pointer to cAvalanche_m_DefaultSize
 */
int* cAvalanche::DefaultSize() {
    return &cAvalanche_m_DefaultSize;
}
#endif
//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", PatchColourScale__10cAvalanche);
#ifdef SKIP_ASM
extern int cAvalanche_m_PatchColourScale;

/**
 * Returns the address of the avalanche setting cAvalanche_m_PatchColourScale.
 *
 * The C definition takes no arguments; the accessor's this register is ignored. Nothing in the retail code references
 * it.
 *
 * @return pointer to cAvalanche_m_PatchColourScale
 */
int* cAvalanche::PatchColourScale() {
    return &cAvalanche_m_PatchColourScale;
}
#endif
//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", cAvalanche_PatchColourScale2);
#ifdef SKIP_ASM
extern int cAvalanche_m_PatchColourScale2;

/**
 * Returns the address of the avalanche setting cAvalanche_m_PatchColourScale2.
 *
 * The C definition takes no arguments; the accessor's this register is ignored. Nothing in the retail code references
 * it.
 *
 * @return pointer to cAvalanche_m_PatchColourScale2
 */
extern "C" int *cAvalanche_PatchColourScale2(void) {
    return &cAvalanche_m_PatchColourScale2;
}
#endif
//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", Seed__10cAvalanche);
#ifdef SKIP_ASM
extern int cAvalanche_m_Seed;

/**
 * Returns the address of the avalanche setting cAvalanche_m_Seed (the word before cAvalanche_m_avalancheList).
 *
 * The C definition takes no arguments; the accessor's this register is ignored. Nothing in the retail code references
 * it.
 *
 * @return pointer to cAvalanche_m_Seed
 */
int* cAvalanche::Seed() {
    return &cAvalanche_m_Seed;
}
#endif
//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", unresolve__10cAvalanche);
#ifdef SKIP_ASM
/**
 * Calls cAvalanche::reset, passing its argument registers through untouched.
 *
 * Nothing in the retail code references it.
 */
void cAvalanche::unresolve() {
    cAvalanche::reset();
}
#endif
//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", fileDataDeleteable__10cAvalanche);
#ifdef SKIP_ASM
/**
 * Returns cAvalanche::m_fileDataDeleteable.
 *
 * Nothing in the retail code references it.
 *
 * @return the flag
 */
int cAvalanche::fileDataDeleteable() {
    return cAvalanche::m_fileDataDeleteable;
}
#endif
//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", isBadCookie__10cAvalanche);
#ifdef SKIP_ASM
/**
 * Returns cAvalanche::m_badCookie.
 *
 * Nothing in the retail code references it.
 *
 * @return the flag
 */
int cAvalanche::isBadCookie() {
    return cAvalanche::m_badCookie;
}
#endif
//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", writeToReplayFrame__13cSpeedBoostFX);
#ifdef SKIP_ASM
/**
 * Does nothing.
 *
 * It is paired with cSpeedBoostFX::readFromReplayFrame, which forwards to the cSpeedBoostFX function cSpeedBoostFX::reset.
 * Nothing in the retail code references it.
 */
void cSpeedBoostFX::writeToReplayFrame() {

}
#endif
//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", readFromReplayFrame__13cSpeedBoostFX);
#ifdef SKIP_ASM
/**
 * Calls reset (cSpeedBoostFX::reset).
 *
 * cSpeedBoostFX::reset sits between the cSpeedBoostFX destructor and update, where On
 * Tour declares reset. Nothing in the retail code references it.
 */
void cSpeedBoostFX::readFromReplayFrame()
{
    reset();
}
#endif
//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", writeToReplayFrame__13cTrickBoostFX);
#ifdef SKIP_ASM
/**
 * Does nothing.
 *
 * It is paired with cTrickBoostFX::readFromReplayFrame, which forwards to the cTrickBoostFX function cTrickBoostFX::reset.
 * Nothing in the retail code references it.
 */
void cTrickBoostFX::writeToReplayFrame() {

}
#endif
//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", readFromReplayFrame__13cTrickBoostFX);
#ifdef SKIP_ASM
/**
 * Calls reset (cTrickBoostFX::reset).
 *
 * cTrickBoostFX::reset sits between the cTrickBoostFX destructor and update, where
 * On Tour declares reset. Nothing in the retail code references it.
 */
void cTrickBoostFX::readFromReplayFrame()
{
    reset();
}
#endif
//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", writeToReplayFrame__15cDynamicSprayFX);
#ifdef SKIP_ASM
/**
 * Does nothing.
 *
 * Nothing in the retail code references it.
 */
void cDynamicSprayFX::writeToReplayFrame() {

}
#endif
//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", readFromReplayFrame__15cDynamicSprayFX);
#ifdef SKIP_ASM
/**
 * Does nothing.
 *
 * Nothing in the retail code references it.
 */
void cDynamicSprayFX::readFromReplayFrame() {

}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", _$_17cPowerUpFXToggles);
#ifdef SKIP_ASM
/**
 * Destroys the "PowerUpFXToggles" visual effect (slot 1 of cPowerUpFXToggles_vtbl); it owns nothing (its tweak values
 * are statics), so this only frees the object when asked.
 */
cPowerUpFXToggles::~cPowerUpFXToggles()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", cFogParticleMan__cFogParticleMan);
#ifdef SKIP_ASM
/**
 * Destroys the fog particle manager.
 *
 * Stores its vtable cFogParticleMan_vtbl and frees the object when bit 0 of @p flags is set; there is nothing else to release.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cFogParticleMan__cFogParticleMan(cFogParticleMan* self, int flags)
{
    self->cFogParticleMan::~cFogParticleMan();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", _$_18cPS2FogParticleMan);
#ifdef SKIP_ASM
/**
 * Destroys the PS2 fog particle manager: the 256 sprites need no cleanup, so only the base destructor runs.
 */
cPS2FogParticleMan::~cPS2FogParticleMan()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", _$_14cSplashToggles);
#ifdef SKIP_ASM
/**
 * Destroys the "SplashToggles" visual effect (slot 1 of cSplashToggles_vtbl); it owns nothing (its tweak values are
 * statics), so this only frees the object when asked.
 */
cSplashToggles::~cSplashToggles()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", ShouldDisableSnowTrailSpray__18cAttachedEmitterFX);
#ifdef SKIP_ASM
/**
 * Returns @p arg0's mDisableSnowTrailSpray (set while an emitter sits on attach point 25).
 *
 * Nothing in the retail code references it.
 *
 * @return the value
 */
int cAttachedEmitterFX::ShouldDisableSnowTrailSpray()
{
    return (mDisableSnowTrailSpray);
}
#endif
//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", writeToReplayFrame__18cAttachedEmitterFX);
#ifdef SKIP_ASM
/**
 * Does nothing.
 *
 * Nothing in the retail code references it.
 */
void cAttachedEmitterFX::writeToReplayFrame() {

}
#endif
//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", readFromReplayFrame__18cAttachedEmitterFX);
#ifdef SKIP_ASM
/**
 * Does nothing.
 *
 * Nothing in the retail code references it.
 */
void cAttachedEmitterFX::readFromReplayFrame() {

}
#endif
//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", IsTransitionActive__14cTransitionMan);
#ifdef SKIP_ASM
/**
 * Returns whether a transition is playing (+0x44) of a screen transition manager.
 *
 * It reads the flag cTransitionMan_StartTransition sets to 1 when it starts and checks to end a running one. Nothing in
 * the retail code references it.
 *
 * @return the playing flag
 */
int cTransitionMan::IsTransitionActive()
{
    return (mbPlayingTransition);
}
#endif
//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", IsWaitingForScreenGrab__14cTransitionMan);
#ifdef SKIP_ASM
/**
 * Returns whether the manager is still requesting its screen grab (+0x64) of a screen transition manager.
 *
 * It reads the flag cTransitionMan_StartTransition sets with a screen grab, right after the using-screen-grab flag
 * (+0x60). Nothing in the retail code references it.
 *
 * @return the requesting flag
 */
int cTransitionMan::IsWaitingForScreenGrab()
{
    return (mRequestingScreenGrab);
}
#endif
//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", GetTransitionInitiator__14cTransitionMan);
#ifdef SKIP_ASM
/**
 * Returns the initiator of the current transition (+0x78) of a screen transition manager.
 *
 * It reads the initiator cTransitionMan_StartTransition stores. Nothing in the retail code references it.
 *
 * @return the initiator
 */
int cTransitionMan::GetTransitionInitiator()
{
    return (mCurrentInitiator);
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", GetViewIndex__14cTransitionMan);
#ifdef SKIP_ASM
/**
 * Returns the view index the manager serves (+0x74) of a screen transition manager.
 *
 * It reads the view index cTransitionMan::cTransitionMan stores. It is the slot after cTransitionMan::IsTransitionPending in the
 * cTransitionMan script-object vtable cTransitionMan_cScriptObjTransition_vtbl.
 *
 * @return the view index
 */
int cTransitionMan::GetViewIndex()
{
    return mViewIndex;
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", IsUsingTexture__14cTransitionMan);
#ifdef SKIP_ASM
/**
 * Returns whether the transition uses the screen grab texture (+0x60) of a screen transition manager.
 *
 * It reads the useScreenGrab flag cTransitionMan_StartTransition stores. Nothing in the retail code references it.
 *
 * @return the flag
 */
int cTransitionMan::IsUsingTexture()
{
    return (mUsingScreenGrab);
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", cTransitionObj__cTransitionObj);
#ifdef SKIP_ASM
/**
 * Destroys a screen transition object and returns its buffer to the pool.
 *
 * Sets the vtable at +0x0 to cTransitionObj_vtbl and, when bit 0 of @p flags is set, gives the memory back with cTransitionObj_operator_delete
 * instead of the global operator delete.
 *
 * @param flags  g++ in-charge flags; bit 0 frees the object
 */
extern "C" void cTransitionObj__cTransitionObj(void* self, int flags)
{
    ((cTransitionObj*)self)->cTransitionObj::~cTransitionObj();
    if (flags & 1) {
        cTransitionObj_operator_delete(self);
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", cFade_TObj__cFade_TObj);
#ifdef SKIP_ASM
/**
 * Destroys a fade transition object: stores the base vtable (cTransitionObj_vtbl), then releases its slot when asked to.
 *
 * Release goes through cTransitionObj_operator_delete(), which clears the in-use flag of the matching slot in a 4-entry static
 * pool (cTransitionObj_mBuffer) instead of freeing heap memory.
 *
 * @param flags  g++ destructor flags; bit 0 set releases the object
 */
extern "C" void cFade_TObj__cFade_TObj(cFade_TObj* self, int flags)
{
    self->cFade_TObj::~cFade_TObj();
    if (flags & 1) {
        cTransitionObj_operator_delete(self);
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", cFade_TObj_cFade_TObj);
#ifdef SKIP_ASM
void cTransitionObj_cTransitionObj(void* self) __asm__("__14cTransitionObj");

/**
 * Constructs a fade transition object of a colour.
 *
 * Runs the transition object constructor cTransitionObj::cTransitionObj, installs cFade_TObj_vtbl and stores @p colour (a, r, g, b) at +0x4.
 * Nothing in the retail code references it.
 *
 * @param colour  the fade colour
 * @return @p self
 */
extern "C" void* cFade_TObj_cFade_TObj(cFade_TObj* self, tARGB colour)
{
#if RETAIL_VTABLES
    cTransitionObj_cTransitionObj(self);
    *(void***)self = cFade_TObj_vtbl;
    *(&self->mColour) = colour;
    return ((void*)self);
#else
    return ::new (self) cFade_TObj(colour);
#endif /* RETAIL_VTABLES */
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", cWipe_TObj__cWipe_TObj);
#ifdef SKIP_ASM
/**
 * Destroys a wipe transition object: stores the base vtable (cTransitionObj_vtbl), then releases its slot when asked to.
 *
 * Release goes through cTransitionObj_operator_delete(), which clears the in-use flag of the matching slot in a 4-entry static
 * pool (cTransitionObj_mBuffer) instead of freeing heap memory.
 *
 * @param flags  g++ destructor flags; bit 0 set releases the object
 */
extern "C" void cWipe_TObj__cWipe_TObj(cWipe_TObj* self, int flags)
{
    self->cWipe_TObj::~cWipe_TObj();
    if (flags & 1) {
        cTransitionObj_operator_delete(self);
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", cCircle_TObj__cCircle_TObj);
#ifdef SKIP_ASM
/**
 * Destroys a circle transition object: stores the base vtable (cTransitionObj_vtbl), then releases its slot when asked
 * to.
 *
 * Release goes through cTransitionObj_operator_delete(), which clears the in-use flag of the matching slot in a 4-entry static
 * pool (cTransitionObj_mBuffer) instead of freeing heap memory.
 *
 * @param flags  g++ destructor flags; bit 0 set releases the object
 */
extern "C" void cCircle_TObj__cCircle_TObj(cCircle_TObj* self, int flags)
{
    self->cCircle_TObj::~cCircle_TObj();
    if (flags & 1) {
        cTransitionObj_operator_delete(self);
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", _$_16cSnowfallToggles);
#ifdef SKIP_ASM
/**
 * Destroys the "SnowfallToggles" visual effect (slot 1 of cSnowfallToggles_vtbl); it owns nothing (its tweak values
 * are statics), so this only frees the object when asked.
 */
cSnowfallToggles::~cSnowfallToggles()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", writeToReplayFrame__9cSnowFallP14cBxReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes nothing to the replay frame: cSnowFall's writeToReplayFrame has an empty body.
 */
void cSnowFall::writeToReplayFrame(cBxReplayFrame*)
{
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", testBit64);
#ifdef SKIP_ASM
/**
 * Returns whether bit @p n of the 64-bit word at @p bits is set.
 *
 * Nothing in the retail code references it.
 *
 * @param bits  the 64-bit flag word
 * @param n  the bit number, 0..63
 * @return true when the bit is set, else false
 */
extern "C" bool testBit64(ulong* bits, int n)
{
    ulong mask = (ulong)1 << n;
    return (*bits & mask) != 0;
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", _$_11cBoardTrail);
#ifdef SKIP_ASM
/**
 * Destroys the "BoardTrail" visual effect (slot 1 of cBoardTrail_vtbl); it owns nothing (its tweak values are
 * statics), so this only frees the object when asked.
 */
cBoardTrail::~cBoardTrail()
{
}
#endif

extern "C" void cObjNode__cObjNode(cObjNode* self, int flags) __asm__("_$_8cObjNode");

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", cCutSceneTransitionMan__cCutSceneTransitionMan__FPv);
#ifdef SKIP_ASM
/**
 * Destroys the cut-scene transition manager through the cObjNode destructor (_$_8cObjNode).
 *
 * @param flags  g++ destructor flags, passed on (bit 0 frees the object)
 */
void cCutSceneTransitionMan__cCutSceneTransitionMan(void* vself, int flags)
{
    cCutSceneTransitionMan* self = (cCutSceneTransitionMan*)vself;
    cObjNode__cObjNode(self, flags);
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", GetCurrentState__22cCutSceneTransitionMan);
#ifdef SKIP_ASM
/**
 * Returns the state (+0x10) of a cut-scene transition manager.
 *
 * The state is the one cCutSceneTransitionMan::StartCutScene switches on (0 regular, 1 cut scene, 2 going out, 3 going
 * in). Nothing in the retail code references it.
 *
 * @return the state
 */
int cCutSceneTransitionMan::GetCurrentState()
{
    return (mCurrentState);
}
#endif
//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", cBoltOnFXInterface_BoltOnsHaveBeenUpdated);
#ifdef SKIP_ASM
/**
 * Stores 1 in the int at @p arg0: the out-of-line copy of the inline cBoltOnFXInterface::BoltOnsHaveBeenUpdated
 * (the int is the set's mDirty).
 *
 * Nothing in the retail code references it.
 *
 * @param arg0  the int to set
 */
extern "C" void cBoltOnFXInterface_BoltOnsHaveBeenUpdated(int *arg0) {
    *arg0 = 1;
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", _$_10cLightGlow);
#ifdef SKIP_ASM
/**
 * Destroys the "LightGlow" visual effect (slot 1 of cLightGlow_vtbl); it owns nothing (its tweak values are statics),
 * so this only frees the object when asked.
 */
cLightGlow::~cLightGlow()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", _$_9cDepthFog);
#ifdef SKIP_ASM
/**
 * Destroys the "DepthFog" visual effect (slot 1 of cDepthFog_vtbl); it owns nothing (its tweak values are statics),
 * so this only frees the object when asked.
 */
cDepthFog::~cDepthFog()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", _$_10cHeightFog);
#ifdef SKIP_ASM
/**
 * Destroys the "HeightFog" visual effect (slot 1 of cHeightFog_vtbl); it owns nothing (its tweak values are statics),
 * so this only frees the object when asked.
 */
cHeightFog::~cHeightFog()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", _$_7cShadow);
#ifdef SKIP_ASM
/**
 * Destroys the "Shadow" visual effect (slot 1 of cShadow_vtbl); it owns nothing (its tweak values are statics), so
 * this only frees the object when asked.
 */
cShadow::~cShadow()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", _$_12cSnowSurface);
#ifdef SKIP_ASM
/**
 * Destroys the "SnowSurface" visual effect (slot 1 of cSnowSurface_vtbl); it owns nothing (its tweak values are
 * statics), so this only frees the object when asked.
 */
cSnowSurface::~cSnowSurface()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", _$_6cFlags);
#ifdef SKIP_ASM
/**
 * Destroys the "Flags" visual effect (slot 1 of cFlags_vtbl); it owns nothing (its tweak values are statics), so this
 * only frees the object when asked.
 */
cFlags::~cFlags()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", cVisualEffectsMan__cVisualEffectsMan);
#ifdef SKIP_ASM
/**
 * Destroys the visual effects manager base: the out-of-line copy of the inline ~cVisualEffectsMan.
 *
 * Stores cVisualEffectsMan_vtbl back at +0x44 (the vptr) and frees the object when bit 0 of @p flags is set.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cVisualEffectsMan__cVisualEffectsMan(cVisualEffectsMan* self, int flags)
{
    self->cVisualEffectsMan::~cVisualEffectsMan();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/all_in_one_visualfx", cAIVisualEffectsMan__cAIVisualEffectsMan);
#ifdef SKIP_ASM
/**
 * Destroys the AI-rider visual effects manager base.
 *
 * Stores cAIVisualEffectsMan_vtbl back at +0x4 (the vptr) and frees the object when bit 0 of @p flags is set.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cAIVisualEffectsMan__cAIVisualEffectsMan(cAIVisualEffectsMan* self, int flags)
{
    self->cAIVisualEffectsMan::~cAIVisualEffectsMan();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif


//99.38%
INCLUDE_ASM("visualfx/all_in_one_visualfx", func_002F8370__FPv);
#ifdef SKIP_ASM
/**
 * Runs this unit's static constructors: func_002F6B88(1, 0xFFFF).
 *
 * It is listed in the global constructor table (with func_002F9818__FPv and func_002FAE18__FPv).
 */
void func_002F8370(void* self)
{
    func_002F6B88(1, 0xffff);
}
#endif

//99.38%
INCLUDE_ASM("visualfx/all_in_one_visualfx", func_002F8390__FPv);
#ifdef SKIP_ASM
/**
 * Runs this unit's static destructors: func_002F6B88(0, 0xFFFF).
 *
 * It is listed in the global destructor table.
 */
void func_002F8390(void* self)
{
    func_002F6B88(0, 0xffff);
}
#endif
