#include "common.h"
#include "minmax.h"
#include "eefpu.h"
#include "ui/uiengine.h"
#include "world/worldcache.h"
#include "world/patchrecord.h"
#include "ai/rider.h"
#include "worldpainter/worldpainterman.h"
#include "worldpainter/worldpainterquery.h"
#include "vtable.h"
#include "fe/fereal.h"
#include "visualfx/boltonfx.h"
#include "visualfx/ps2lensfx.h"
#include "visualfx/renderstateman.h"
#include "render/irradiance.h"
#include "render/ps2graphicsman.h"
#include "world/world.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "worldpainter/regiontypes.h"
#include "visualfx/attachedemitterfx.h"
#include "libc.h"
#include "bx/math3d.h"
#include "visualfx/visualeffectsman.h"
#include "visualfx/aivisualeffectsman.h"
#include "visualfx/avalanche.h"
#include "ai/riderhandler.h"
#include "replay/replay.h"
#include "ai/ai.h"
#include "bx/memory.h"
#include "fe/ovstate.h"

//100%
INCLUDE_ASM("visualfx/renderstateman", purge__15cRenderStateMan);
#ifdef SKIP_ASM
/**
 * Releases the render-state manager's world-painter queries.
 *
 * When cRenderStateMan::m_initialized is set, every non-null query object in the 9 slots of each of the 8 rows of
 * cRenderStateMan::m_state is destroyed through its virtual slot 1 (deleting destructor, flag 3). The flag is then
 * cleared.
 */
void cRenderStateMan::purge()
{
    if (cRenderStateMan::m_initialized != 0) {
        int i;
        for (i = 0; i < 8; i++) {
            int j;
            for (j = 0; j < 9; j++) {
                tWorldPainterQuery* queryObj = cRenderStateMan::m_state[i].m_query[j];
                if (queryObj != 0) {
                    delete queryObj;
                }
            }
        }
    }
    cRenderStateMan::m_initialized = 0;
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", init__15cRenderStateMan);
#ifdef SKIP_ASM
struct sLensVec_ED048 {
    float x, y, z, w;
};

// A row of cRenderStateMan::m_state (tRenderState, visualfx/renderstateman.h) under its [O] member names.
struct sLensRow_ED048 {
    void* m_query[9];               // 0x00
    int m_inTunnel;                 // 0x24
    sLensVec_ED048 m_colour;        // 0x28
    sLensVec_ED048 m_lightMapColour; // 0x38
    char pad48[0xF0 - 0x48];
};

// The unit declares cRenderStateMan::m_state later as tRenderState[]; bind views to the labels.
extern sLensRow_ED048 D_lensRows_ED048[] __asm__("cRenderStateMan_m_state");
WPR_DECLARE(visualfx)

static inline void lensVecOneED048(sLensVec_ED048* v)
{
    v->x = 1.0f;
    v->y = 1.0f;
    v->z = 1.0f;
    v->w = 1.0f;
}

/**
 * Sets up the render-state manager's world-painter queries for a newly loaded track.
 *
 * Takes the world painter manager from the game's world (+0x8) and, for each of the 8 rows of cRenderStateMan::m_state,
 * stores cWorldPainterMan::getQuery's result for the nine region types kWPR_Camera, kWPR_Fog, kWPR_LightGlow,
 * kWPR_ScreenTint, kWPR_SkyBox, kWPR_Sun, kWPR_Surface, kWPR_Lighting and kWPR_Weather (m_query[0..8]), clears
 * m_inTunnel and sets m_colour and m_lightMapColour to one. Then sets cRenderStateMan::m_initialized.
 */
void cRenderStateMan::init()
{
    cWorldPainterMan* pm = SSXApp->Game->World->m_pWorldPainterMan;
    int i;
    const tWorldPainterRegionType* cameraRegion = &kWPR_Camera_visualfx;
    const tWorldPainterRegionType* fogRegion = &kWPR_Fog_visualfx;
    const tWorldPainterRegionType* lightGlowRegion = &kWPR_LightGlow_visualfx;
    const tWorldPainterRegionType* screenTintRegion = &kWPR_ScreenTint_visualfx;
    const tWorldPainterRegionType* skyBoxRegion = &kWPR_SkyBox_visualfx;
    const tWorldPainterRegionType* sunRegion = &kWPR_Sun_visualfx;
    const tWorldPainterRegionType* surfaceRegion = &kWPR_Surface_visualfx;
    const tWorldPainterRegionType* lightingRegion = &kWPR_Lighting_visualfx;
    const tWorldPainterRegionType* weatherRegion = &kWPR_Weather_visualfx;
    for (i = 0; i < 8; i++) {
        ((sLensRow_ED048*)&D_lensRows_ED048)[i].m_query[0] = pm->getQuery(*cameraRegion);
        ((sLensRow_ED048*)&D_lensRows_ED048)[i].m_query[1] = pm->getQuery(*fogRegion);
        ((sLensRow_ED048*)&D_lensRows_ED048)[i].m_query[2] = pm->getQuery(*lightGlowRegion);
        ((sLensRow_ED048*)&D_lensRows_ED048)[i].m_query[3] = pm->getQuery(*screenTintRegion);
        ((sLensRow_ED048*)&D_lensRows_ED048)[i].m_query[4] = pm->getQuery(*skyBoxRegion);
        ((sLensRow_ED048*)&D_lensRows_ED048)[i].m_query[5] = pm->getQuery(*sunRegion);
        ((sLensRow_ED048*)&D_lensRows_ED048)[i].m_query[6] = pm->getQuery(*surfaceRegion);
        ((sLensRow_ED048*)&D_lensRows_ED048)[i].m_query[7] = pm->getQuery(*lightingRegion);
        ((sLensRow_ED048*)&D_lensRows_ED048)[i].m_query[8] = pm->getQuery(*weatherRegion);
        ((sLensRow_ED048*)&D_lensRows_ED048)[i].m_inTunnel = 0;
        lensVecOneED048(&D_lensRows_ED048[i].m_colour);
        lensVecOneED048(&D_lensRows_ED048[i].m_lightMapColour);
    }
    cRenderStateMan::m_initialized = 1;
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", tRenderState_blendToColour);
#ifdef SKIP_ASM
// tARGB built from its four components, and the colour arithmetic tRenderState_blendToColour / _blendToColour1 use.
struct sLerpARGB : tARGB {
    sLerpARGB() {}
    sLerpARGB(float a, float r, float g, float b) { A = a; R = r; G = g; B = b; }
};

static inline sLerpARGB operator*(const tARGB& a, float s)
{
    return sLerpARGB(a.A * s, a.R * s, a.G * s, a.B * s);
}

static inline sLerpARGB operator+(const tARGB& a, const tARGB& b)
{
    return sLerpARGB(a.A + b.A, a.R + b.R, a.G + b.G, a.B + b.B);
}

/**
 * Blends a render state's two colours toward new targets: 90% of the way, or all the way when @p full is set.
 *
 * The colours are at +0x28 and +0x38 of the 0xF0-byte cRenderStateMan::m_state row. cRenderStateMan_update calls it.
 *
 * @param targetA  the target for the colour at +0x28
 * @param targetB  the target for the colour at +0x38
 * @param full  nonzero to jump straight to the targets
 */
void tRenderState::blendToColour(const tARGB* targetA, const tARGB* targetB, int full)
{
    float weight = 0.9f;
    float keep;
    if (full) {
        weight = 1.0f;
    }
    keep = 1.0f - weight;
    m_colour = sLerpARGB(m_colour.A * keep, m_colour.R * keep, m_colour.G * keep,
                       m_colour.B * keep) + *targetA * weight;
    m_lightMapColour = sLerpARGB(m_lightMapColour.A * keep, m_lightMapColour.R * keep,
                               m_lightMapColour.G * keep, m_lightMapColour.B * keep) + *targetB * weight;
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", tRenderState_blendToColour1);
#ifdef SKIP_ASM
/**
 * Blends a render state's two colours toward new targets by @p weight.
 *
 * The colours at +0x28 and +0x38 become colour * (1 - @p weight) + target * @p weight. cRenderStateMan_update calls it.
 *
 * @param targetA  the target for the colour at +0x28
 * @param targetB  the target for the colour at +0x38
 * @param weight  the blend weight, 0..1
 */
void tRenderState::blendToColour1(const tARGB* targetA, const tARGB* targetB, float weight)
{
    float keep = 1.0f - weight;
    m_colour = sLerpARGB(m_colour.A * keep, m_colour.R * keep, m_colour.G * keep,
                       m_colour.B * keep) + *targetA * weight;
    m_lightMapColour = sLerpARGB(m_lightMapColour.A * keep, m_lightMapColour.R * keep,
                               m_lightMapColour.G * keep, m_lightMapColour.B * keep) + *targetB * weight;
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_update);
#ifdef SKIP_ASM
#include "ai/ai.h"
#include "ai/airpredictor.h"
#include "ai/riderhandler.h"
#include "main/sectionman.h"

// NOTE: render/irradiance.h declares none of cIrradiance's operators, and visualfx/renderstateman.h types
// tRenderState::m_irradiance as char[0xA0] ([O] cIrradiance). This subclass binds the operators to their retail
// symbols.
struct cIrradianceOps_D490 : public cIrradiance {
    // Scales this irradiance in place and returns it.
    cIrradianceOps_D490& operator*(float scale) __asm__("cIrradiance_operatorMul");
    cIrradianceOps_D490 operator*(float scale) const __asm__("cIrradiance_operatorMul1");
    cIrradianceOps_D490 operator+(const cIrradianceOps_D490& other) const __asm__("cIrradiance_operatorPlus");
};

// The unit defines these three later with a void(void) C signature; these bindings give their real interface.
extern "C" const cIrradianceOps_D490& LightIrradiance_D490(int i) __asm__("cRenderStateMan_LightIrradiance");
extern "C" const cIrradianceOps_D490& ShadowIrradiance_D490(int i) __asm__("ShadowIrradiance__15cRenderStateMani");
extern "C" const cIrradianceOps_D490& TunnelIrradiance_D490(int i) __asm__("cRenderStateMan_TunnelIrradiance");
extern "C" float cRenderStateMan_AmbientLightIntensityOffset(int i);

extern int cRenderStateMan_m_inNIS;
extern int cRenderStateMan_m_doColourReset;
extern unsigned int cRenderStateMan_m_sectionId;
extern unsigned int cWorldPainterMan_m_iCurrSection;
// NOTE: cRenderStateMan::m_farPlane (camera.cpp's cRenderStateMan_m_farPlane) under the label this unit's asm uses.
extern float cRenderStateMan_m_farPlane_D490 __asm__("D_004A3B70");
// NOTE: two render-state colours set up by the static initializer (worldlightman.cpp's kDefaultGroundColour /
// kDefaultLightMapColour); names ours: the in-air colour pair and the default light-map colour.
extern tARGB sInAirColour_D490 __asm__("kDefaultGroundColour");
extern tARGB sDefaultLightMapColour_D490 __asm__("kDefaultLightMapColour");

// Whether the world cache's section is active.
static inline int isSectionActive_D490(cWorldCache* wc, unsigned int section)
{
    return wc->m_WorldView.mp_SectionState[section].state == kSection_Active;
}

static inline float clamp_D490(float f, float lo, float hi)
{
    return f >= lo ? MinOf(f, hi) : lo;
}

// The render state's irradiance.
static inline cIrradianceOps_D490& irradianceOf_D490(int i)
{
    return *(cIrradianceOps_D490*)cRenderStateMan::m_state[i].m_irradiance;
}

// The rider's in-tunnel flag and air predictor (cRider::isInTunnel / getAirPredictor, out of line in ai/rider.h).
static inline int inTunnel_D490(cRider* rider)
{
    return rider->InTunnel;
}

static inline cAirPredictor* airPredictor_D490(cRider* rider)
{
    return rider->mAirPredictor;
}

// Whether the patch's section is active and its hull page is in memory.
static inline int isPatchLoaded_D490(tPatchRecord* patch)
{
    cWorldCache* wc = cWorld_m_pTheWorld->m_pWorldCache;
    if (patch->m_SMap.m_iHullID < 0)
        return 0;
    if (isSectionActive_D490(wc, patch->m_SMap.m_uiSectionID))
        return wc->m_HullPages[patch->m_SMap.m_iHullID].m_State == kHullPage_Active;
    return 0;
}

/**
 * Re-queries render state @p i at a position and blends its colours, tunnel factor and irradiance toward it.
 *
 * Every world-painter query of the row is moved to the position. Rows 6 and 7 stop there. During an NIS, view 0 takes
 * the section of the section manager's location when that section is active. The row's m_inTunnel decays by 0.9 and
 * gains 0.1 while the view's rider is in a tunnel. The rider's ground patch (mGroundPolyId) gives the section for
 * view 0. In the air the colours blend at a 0.02 rate toward the in-air colours, or, once the air predictor has a
 * landing patch, toward that patch's colours near the landing; on a loaded ground patch they blend to the patch's
 * colours (not while rail-sliding); off any loaded patch they reset. Last the irradiance blends toward the tunnel
 * irradiance in a tunnel, or else toward the light / shadow mix by the light-map colour, by m_farPlane.
 *
 * @param i  the view (rider AI index)
 * @param x  the position's x
 * @param y  the position's y
 * @param blend  the query blend
 */
extern "C" void cRenderStateMan_update(int i, float x, float y, float blend)
{
    cRider* rider;
    tPatchRecord* patch;
    for (int j = 0; j < 9; j++) {
        cRenderStateMan::m_state[i].m_query[j]->queryPosition(x, y, blend);
    }
    if (i < 0 || i >= 6) {
        return;
    }
    if (cRenderStateMan_m_inNIS && i == 0) {
        cSectionMan* sectionMan = SSXApp->Game->SectionMan;
        unsigned int section = sectionMan->getWorldSectionIDFromBELocationID(sectionMan->mBELocationID);
        if (isSectionActive_D490(SSXApp->Game->World->m_pWorldCache, section) &&
            section != cRenderStateMan_m_sectionId) {
            cRenderStateMan_m_sectionId = section;
            cWorldPainterMan_m_iCurrSection = section;
        }
    }
    rider = SSXApp->Game->AI->Riders[i];
    tRenderState& row = cRenderStateMan::m_state[i];
    float decayed = row.m_inTunnel * 0.9f;
    row.m_inTunnel = inTunnel_D490(rider) ? decayed + 0.1f : decayed;

    tResourceID ground = rider->mGroundPolyId;
    if (ground != tResourceID::Invalid()) {
        patch = cWorld::getTheWorld()->getPatchResource(ground);
        if (i == 0) {
            // The id's low byte is its section.
            cRenderStateMan_m_sectionId = ground.m_bfRID.m_uiSectionID;
            cWorldPainterMan_m_iCurrSection = ground.m_bfRID.m_uiSectionID;
        }
    } else {
        patch = 0;
    }

    t2Vector* patchUV = &rider->PatchUV;
    if (rider->getMotionState() == MS_Air) {
        tARGB colour = sInAirColour_D490;
        tARGB lightMapColour = sDefaultLightMapColour_D490;
        float weight = 0.02f;
        int simDone = airPredictor_D490(rider)->SimState == cAirPredictor::kSS_SimDone
                      || airPredictor_D490(rider)->SimState == cAirPredictor::kSS_SimCheckObjectsDone;
        if (simDone) {
            tResourceID landId = rider->mAirPredictor->GuessLandPatchRID;
            // The whole flight and what is left of it, in seconds.
            float totalTime = rider->mAirPredictor->TotalAirTime;
            float timeLeft = totalTime - rider->mAirPredictor->CurAirTime;
            if (landId != tResourceID::Invalid()) {
                float blendTime = MinOf(MaxOf(totalTime * 0.5f, 2.0f), totalTime);
                totalTime -= blendTime;
                if (blendTime < timeLeft) {
                    float f = (totalTime - (timeLeft - blendTime)) / totalTime;
                    weight = clamp_D490(f, 0.0f, 0.1f);
                } else {
                    cRenderStateMan::calculatePatchColour(cWorld::getTheWorld()->getPatchResource(landId),
                                                          rider->mAirPredictor->GuessLandPatchUV[0],
                                                          rider->mAirPredictor->GuessLandPatchUV[1],
                                                          colour, lightMapColour);
                    if (blendTime > 0.0f) {
                        weight = clamp_D490((blendTime - timeLeft) / blendTime, 0.0f, 0.1f);
                    } else {
                        weight = 1.0f;
                    }
                }
            }
        }
        cRenderStateMan::m_state[i].blendToColour1(&colour, &lightMapColour, weight);
        cRenderStateMan_m_doColourReset = 1;
    } else if (patch == 0 || !isPatchLoaded_D490(patch)) {
        cRenderStateMan_m_doColourReset = 1;
        tARGB white(0.0f, 1.0f, 1.0f, 1.0f);
        cRenderStateMan::m_state[i].blendToColour(&white, &sDefaultLightMapColour_D490, 0);
    } else if (rider->getMotionState() == MS_Railslide) {
        cRenderStateMan_m_doColourReset = 1;
    } else {
        tARGB colour;
        tARGB lightMapColour;
        cRenderStateMan::calculatePatchColour(patch, patchUV->x, patchUV->y, colour, lightMapColour);
        cRenderStateMan::m_state[i].blendToColour(&colour, &lightMapColour, cRenderStateMan_m_doColourReset);
        cRenderStateMan_m_doColourReset = 0;
    }

    const tRenderState* states = cRenderStateMan::m_state;
    int inTunnel = states[i].m_inTunnel > 0.1f;
    if (inTunnel) {
        irradianceOf_D490(i) = TunnelIrradiance_D490(i) * cRenderStateMan_m_farPlane_D490
                     + irradianceOf_D490(i) * (1.0f - cRenderStateMan_m_farPlane_D490);
    } else {
        cIrradianceOps_D490 light = LightIrradiance_D490(i);
        cIrradianceOps_D490 shadow = ShadowIrradiance_D490(i);
        float mix = cRenderStateMan::calculateIrradianceBlend(cRenderStateMan::m_state[i].m_lightMapColour)
                    * cRenderStateMan_AmbientLightIntensityOffset(i);
        irradianceOf_D490(i) = (light * mix + shadow * (1.0f - mix)) * cRenderStateMan_m_farPlane_D490
                     + irradianceOf_D490(i) * (1.0f - cRenderStateMan_m_farPlane_D490);
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", calculatePatchColour__15cRenderStateManP12tPatchRecordffR5tARGBT4);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// A tARGB with a by-value channel constructor (stores A, R, G, B directly, unlike tARGB's own through operator[]).
struct sV4_DB20 : public tARGB {
    sV4_DB20() {}
    sV4_DB20(float a, float r, float g, float b) { A = a; R = r; G = g; B = b; }
    sV4_DB20(const tARGB& c) : tARGB(c) {}
};

static inline sV4_DB20 operator-(const sV4_DB20& a, const sV4_DB20& b)
{
    return sV4_DB20(a.A - b.A, a.R - b.R, a.G - b.G, a.B - b.B);
}

static inline sV4_DB20 operator*(const sV4_DB20& a, const sV4_DB20& b)
{
    return sV4_DB20(a.A * b.A, a.R * b.R, a.G * b.G, a.B * b.B);
}

static inline sV4_DB20 operator*(const sV4_DB20& a, float s)
{
    return sV4_DB20(a.A * s, a.R * s, a.G * s, a.B * s);
}

static inline sV4_DB20 operator/(const tARGB& a, const tARGB& b)
{
    return sV4_DB20(a.A / b.A, a.R / b.R, a.G / b.G, a.B / b.B);
}

struct sVE57_DB20 {
    short delta;
    short index;
    sV4_DB20 (*fn)(void*, float, float, short, int);
};

extern sV4_DB20 ColourScale;

static inline int IsLoaded_DB20(tPatchRecord* patch)
{
    cWorldCache* wc = cWorld_m_pTheWorld->m_pWorldCache;
    if (patch->m_SMap.m_iHullID < 0)
        return 0;
    int ok = wc->m_WorldView.mp_SectionState[patch->m_SMap.m_uiSectionID].state == 6;
    return ok ? wc->m_HullPages[patch->m_SMap.m_iHullID].m_State == 3 : 0;
}

static inline float Clamp_DB20(float f, float lo, float hi)
{
    return f >= lo ? MinOf(f, hi) : lo;
}

static inline float Lerp_DB20(float a, float b, float t)
{
    return a + (b - a) * t;
}

static inline sV4_DB20 Sample_DB20(float u, float v, short tex)
{
#if RETAIL_VTABLES
    sVE57_DB20* vt = (sVE57_DB20*)VPTR_OF(cGraphicsMan, GrMan);
    return vt[58].fn(vthis(GrMan, vt[58]), u, v, tex, 1);
#else
    return GrMan->GetTexel(tex, u, v, 1);
#endif /* RETAIL_VTABLES */
}

/**
 * Samples a world patch's textures at a point and derives the two colours for the render state from them.
 *
 * Does nothing for a null patch or one whose texture page is not loaded (world cache checks). Of the patch's three
 * layers (3 type bits each in m_iFlags), a kPatchLayer_Lightmap (5) layer is sampled at the m_fMapScale rectangle
 * point given by @p pu, @p pv clamped to 0..1, and a kPatchLayer_Base (1) layer at the UV interpolated from the corner
 * values (m_fUV0), wrapped to 0..1; samples come from GrMan virtual slot 58 with the layer texture (m_sTextures). Then
 * @p basefinalcolour = (type-1 sample - type-5 sample) * ColourScale * (2 * type-5 sample.A) and @p lightmapfinalcolour
 * = basefinalcolour / type-1 sample, with both alphas set to 0.5. cRenderStateMan_update and tAvalancheNode::calculate
 * call it.
 *
 * @param patch  the patch under the point (On Tour patch)
 * @param pu  u position on the patch, 0..1 (On Tour pu)
 * @param pv  v position on the patch, 0..1 (On Tour pv)
 * @param basefinalcolour  receives the base colour (On Tour basefinalcolour)
 * @param lightmapfinalcolour  receives the lightmap colour (On Tour lightmapfinalcolour)
 */
void cRenderStateMan::calculatePatchColour(tPatchRecord* patch, float pu, float pv, tARGB& basefinalcolour,
                                           tARGB& lightmapfinalcolour)
{
    sV4_DB20 type5Sample(0.0f, 0.0f, 0.0f, 0.0f);
    sV4_DB20 type1Sample(0.0f, 0.0f, 0.0f, 0.0f);
    if (patch && IsLoaded_DB20(patch)) {
        for (int i = 0; i < 3; i++) {
            if (((patch->m_iFlags >> (i * 3)) & 7) == tPatchRecord::kPatchLayer_Lightmap) {
                type5Sample = Sample_DB20(patch->m_fMapScale[0] + patch->m_fMapScale[2] * Clamp_DB20(pu, 0.0f, 1.0f),
                                          patch->m_fMapScale[1] + patch->m_fMapScale[3] * Clamp_DB20(pv, 0.0f, 1.0f),
                                          patch->m_sTextures[i]);
            }
            if (((patch->m_iFlags >> (i * 3)) & 7) == tPatchRecord::kPatchLayer_Base) {
                float top = Lerp_DB20(patch->m_fUV0[0][0], patch->m_fUV0[1][0], pu);
                float bot = Lerp_DB20(patch->m_fUV0[0][2], patch->m_fUV0[1][2], pu);
                float lft = Lerp_DB20(patch->m_fUV0[0][1], patch->m_fUV0[0][3], pv);
                float rgt = Lerp_DB20(patch->m_fUV0[1][1], patch->m_fUV0[1][3], pv);
                float texU = Lerp_DB20(top, bot, pv) + 1000.0f;
                float texV = Lerp_DB20(lft, rgt, pu) + 1000.0f;
                type1Sample = Sample_DB20(texU - (float)(int)texU, texV - (float)(int)texV, patch->m_sTextures[i]);
            }
        }
        float scale = type5Sample.A * 2.0f;
        basefinalcolour = (type1Sample - type5Sample) * ColourScale * scale;
        lightmapfinalcolour = basefinalcolour / type1Sample;
        basefinalcolour.A = 0.5f;
        lightmapfinalcolour.A = 0.5f;
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", calculateIrradianceBlend__15cRenderStateManRC5tARGB);
#ifdef SKIP_ASM
static inline float clamp_DF00(float f, float lo, float hi)
{
    if (f >= lo) {
        return MinOf(f, hi);
    }
    return lo;
}

/**
 * Maps a colour's luminance to a 0..1 factor: 0 at or below 0.1, 1 at or above 0.45, ((lum - 0.1) / 0.35)^0.6 between.
 *
 * The luminance is 0.299 R + 0.587 G + 0.114 B of the colour; the power uses expf of logf times 0.6.
 * cRenderStateMan_update calls it.
 *
 * @param colour  the colour (On Tour colour)
 * @return the factor, 0..1
 */
float cRenderStateMan::calculateIrradianceBlend(const tARGB& colour)
{
    float lum = colour.R * 0.299f
              + colour.G * 0.587f
              + colour.B * 0.114f;
    if (lum <= 0.1f) {
        return 0.0f;
    }
    if (lum >= 0.45f) {
        return 1.0f;
    }
    float k = 0.60011756f;
    float norm = (lum - 0.1f) / AbsF(0.35f);
    return clamp_DF00(expf(logf(norm) * k), 0.0f, 1.0f);
}
#endif


//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_getIrradiance);
#ifdef SKIP_ASM
/**
 * Returns the irradiance of render state @p index: the address of its row's +0x50 in cRenderStateMan::m_state.
 *
 * cRider::SetRiderLights copies it for the rider's kRiderVt_getAIIndex.
 *
 * @param index  the render state (view) index
 * @return pointer to the row's irradiance block
 */
const cIrradiance* cRenderStateMan::getIrradiance(int index)
{
    return (const cIrradiance*)cRenderStateMan::m_state[index].m_irradiance;
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", resolveIrradianceName__15cRenderStateManR12tWPNameField);
#ifdef SKIP_ASM
/**
 * Resolves an irradiance name field in place: replaces its first word with the name's id and sets +0x4 to
 * tWPNameField::kResolved (0x123400) to mark it resolved.
 *
 * Looks the name up with cIrradianceDataBase::GetIDByName in the irradiance database cIrradianceDataBase::TheDataBase.
 * Irradiance calls it on first use.
 *
 * @param namefield  the name field (On Tour namefield)
 */
void cRenderStateMan::resolveIrradianceName(tWPNameField& namefield)
{
    namefield.m_nameId[0] = cIrradianceDataBase::TheDataBase.GetIDByName(namefield.m_name);
    namefield.m_nameId[1] = tWPNameField::kResolved;
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_Irradiance);
#ifdef SKIP_ASM
/**
 * Returns the irradiance record for an irradiance name field, resolving the name on first use.
 *
 * A field not yet tagged tWPNameField::kResolved (m_nameId[1]) is resolved with resolveIrradianceName, or,
 * when its name is empty, gives the default id cIrradianceDataBase::mDefaultId. The record comes from
 * cIrradianceDataBase::Get on the irradiance database cIrradianceDataBase::TheDataBase.
 * cRenderStateMan::getCustomIrradiance, cRenderStateMan_LightIrradiance, cRenderStateMan::ShadowIrradiance,
 * cRenderStateMan_TunnelIrradiance and cRenderStateMan::ObjectIrradiance call it.
 *
 * @param namefield  the irradiance name field (On Tour namefield)
 * @return the irradiance record
 */
const cIrradiance& cRenderStateMan::Irradiance(tWPNameField& namefield)
{
    if (namefield.m_nameId[1] != tWPNameField::kResolved) {
        if (namefield.m_name[0] == 0) {
            return *cIrradianceDataBase::TheDataBase.Get(cIrradianceDataBase::mDefaultId);
        }
        resolveIrradianceName(namefield);
        return *cIrradianceDataBase::TheDataBase.Get(namefield.m_nameId[0]);
    }
    return *cIrradianceDataBase::TheDataBase.Get(namefield.m_nameId[0]);
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_SunPitchOffset);
#ifdef SKIP_ASM
/**
 * Returns the sun's pitch offset for render state @p i.
 *
 * Calls virtual slot 27 of the state's world-painter query object m_query[5] (+0x14) (cRenderStateMan::m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. The sun processing cSunHalo_Process uses it.
 *
 * @param i  the render state (view) index
 * @return the value
 */
float cRenderStateMan::SunPitchOffset(int i)
{
    tRenderState* renderState = &cRenderStateMan::m_state[i];
    tWPInGameData* obj = renderState->m_query[5]->m_data;
    return obj->SunPitchOffset();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_SunYawOffset);
#ifdef SKIP_ASM
/**
 * Returns the sun's yaw offset for render state @p i.
 *
 * Calls virtual slot 28 of the state's world-painter query object m_query[5] (+0x14) (cRenderStateMan::m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. The sun processing cSunHalo_Process uses it.
 *
 * @param i  the render state (view) index
 * @return the value
 */
float cRenderStateMan::SunYawOffset(int i)
{
    tRenderState* renderState = &cRenderStateMan::m_state[i];
    tWPInGameData* obj = renderState->m_query[5]->m_data;
    return obj->SunYawOffset();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_SunColorR);
#ifdef SKIP_ASM
/**
 * Returns the sun colour's red for render state @p i.
 *
 * Calls virtual slot 29 of the state's world-painter query object m_query[5] (+0x14) (cRenderStateMan::m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. The sun draw cSunHalo_Render uses it.
 *
 * @param i  the render state (view) index
 * @return the value
 */
float cRenderStateMan::SunColorR(int i)
{
    tRenderState* renderState = &cRenderStateMan::m_state[i];
    tWPInGameData* obj = renderState->m_query[5]->m_data;
    return obj->SunColorR();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_SunColorG);
#ifdef SKIP_ASM
/**
 * Returns the sun colour's green for render state @p i.
 *
 * Calls virtual slot 30 of the state's world-painter query object m_query[5] (+0x14) (cRenderStateMan::m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. The sun draw cSunHalo_Render uses it.
 *
 * @param i  the render state (view) index
 * @return the value
 */
float cRenderStateMan::SunColorG(int i)
{
    tRenderState* renderState = &cRenderStateMan::m_state[i];
    tWPInGameData* obj = renderState->m_query[5]->m_data;
    return obj->SunColorG();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_SunColorB);
#ifdef SKIP_ASM
/**
 * Returns the sun colour's blue for render state @p i.
 *
 * Calls virtual slot 31 of the state's world-painter query object m_query[5] (+0x14) (cRenderStateMan::m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. The sun draw cSunHalo_Render uses it.
 *
 * @param i  the render state (view) index
 * @return the value
 */
float cRenderStateMan::SunColorB(int i)
{
    tRenderState* renderState = &cRenderStateMan::m_state[i];
    tWPInGameData* obj = renderState->m_query[5]->m_data;
    return obj->SunColorB();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_SunIntensity);
#ifdef SKIP_ASM
/**
 * Returns the sun's intensity for render state @p i.
 *
 * Calls virtual slot 32 of the state's world-painter query object m_query[5] (+0x14) (cRenderStateMan::m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. The sun draw cSunHalo_Render uses it.
 *
 * @param i  the render state (view) index
 * @return the value
 */
float cRenderStateMan::SunIntensity(int i)
{
    tRenderState* renderState = &cRenderStateMan::m_state[i];
    tWPInGameData* obj = renderState->m_query[5]->m_data;
    return obj->SunIntensity();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_SunType);
#ifdef SKIP_ASM
/**
 * Returns the sun type for render state @p i (an integer; -1 for no sun).
 *
 * Calls virtual slot 33 of the state's world-painter query object m_query[5] (+0x14) (cRenderStateMan::m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. The sun draw cSunHalo_Render uses it as a texture choice; the sun
 * processing cSunHalo_Process treats -1 for state 6 as no sun.
 *
 * @param i  the render state (view) index
 * @return the sun type
 */
int cRenderStateMan::SunType(int i)
{
    tRenderState* renderState = &cRenderStateMan::m_state[i];
    tWPInGameData* obj = renderState->m_query[5]->m_data;
    return obj->SunType();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_LensIntensity);
#ifdef SKIP_ASM
/**
 * Returns the lens-flare intensity for render state @p i.
 *
 * Calls virtual slot 34 of the state's world-painter query object m_query[5] (+0x14) (cRenderStateMan::m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. cSunHalo::RenderLens uses it.
 *
 * @param i  the render state (view) index
 * @return the value
 */
float cRenderStateMan::LensIntensity(int i)
{
    tRenderState* renderState = &cRenderStateMan::m_state[i];
    tWPInGameData* obj = renderState->m_query[5]->m_data;
    return obj->LensIntensity();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_SunRadius);
#ifdef SKIP_ASM
/**
 * Returns the sun's radius for render state @p i.
 *
 * Calls virtual slot 35 of the state's world-painter query object m_query[5] (+0x14) (cRenderStateMan::m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. The sun draw cSunHalo_Render uses it as the sprite size.
 *
 * @param i  the render state (view) index
 * @return the value
 */
float cRenderStateMan::SunRadius(int i)
{
    tRenderState* renderState = &cRenderStateMan::m_state[i];
    tWPInGameData* obj = renderState->m_query[5]->m_data;
    return obj->SunRadius();
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("visualfx/renderstateman", getCustomIrradiance__15cRenderStateMan);
#ifdef SKIP_ASM
// $gp-relative object at gp+0x24C0 (no symbol in the target)

/**
 * Returns the irradiance record for the custom irradiance name (the name field cRenderStateMan::m_customIrradiance),
 * through cRenderStateMan_Irradiance.
 *
 * The name is the one cRenderStateMan_setCustomIrradiance sets. The world light code (cWorldLightMan::getRealTimeLights) uses the result as
 * a light target.
 *
 * @return the irradiance record
 */
const cIrradiance& cRenderStateMan::getCustomIrradiance()
{
    return Irradiance(cRenderStateMan::m_customIrradiance);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_LightIrradiance);
#ifdef SKIP_ASM
/**
 * Returns the light irradiance record for a render state: the record for the name field cRenderStateMan_LightIrradianceName returns, through
 * cRenderStateMan_Irradiance.
 *
 * cRenderStateMan_LightIrradianceName reads query accessor slot 37 (the light irradiance name in On Tour's accessor order), or gives the
 * custom name cRenderStateMan::m_customIrradiance while cRenderStateMan_m_hasCustomIrradiance is set.
 * cRenderStateMan_update calls it.
 *
 * @param i  the render state (view) index
 * @return the irradiance record
 */
const cIrradiance& cRenderStateMan::LightIrradiance(int i)
{
    return Irradiance(*(tWPNameField*)cRenderStateMan::LightIrradianceName(i));
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("visualfx/renderstateman", ShadowIrradiance__15cRenderStateMani);
#ifdef SKIP_ASM
/**
 * Returns the shadow irradiance record for a render state: the record for the name field cRenderStateMan::ShadowIrradianceName returns, through
 * cRenderStateMan_Irradiance.
 *
 * cRenderStateMan::ShadowIrradianceName reads query accessor slot 38 (the shadow irradiance name in On Tour's accessor order), or gives the
 * custom name cRenderStateMan::m_customIrradiance while cRenderStateMan_m_hasCustomIrradiance is set.
 * cRenderStateMan_update calls it.
 *
 * @param i  the render state (view) index
 * @return the irradiance record
 */
const cIrradiance& cRenderStateMan::ShadowIrradiance(int i)
{
    return Irradiance(*(tWPNameField*)cRenderStateMan::ShadowIrradianceName(i));
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_TunnelIrradiance);
#ifdef SKIP_ASM
/**
 * Returns the tunnel irradiance record for a render state: the record for the name field cRenderStateMan_TunnelIrradianceName returns, through
 * cRenderStateMan_Irradiance.
 *
 * cRenderStateMan_TunnelIrradianceName reads query accessor slot 39 (the tunnel irradiance name in On Tour's accessor order), or gives the
 * custom name cRenderStateMan::m_customIrradiance while cRenderStateMan_m_hasCustomIrradiance is set.
 * cRenderStateMan_update calls it.
 *
 * @param i  the render state (view) index
 * @return the irradiance record
 */
const cIrradiance& cRenderStateMan::TunnelIrradiance(int i)
{
    return Irradiance(*(tWPNameField*)cRenderStateMan::TunnelIrradianceName(i));
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", ObjectIrradiance__15cRenderStateMani);
#ifdef SKIP_ASM
/**
 * Returns the object irradiance record for a render state: the record for the name field cRenderStateMan::ObjectIrradianceName returns, through
 * cRenderStateMan_Irradiance.
 *
 * cRenderStateMan::ObjectIrradianceName reads query accessor slot 40 (the object irradiance name in On Tour's accessor order), or gives the
 * custom name cRenderStateMan::m_customIrradiance while cRenderStateMan_m_hasCustomIrradiance is set.
 * Nothing in the retail code
 * references it.
 *
 * @param i  the render state (view) index
 * @return the irradiance record
 */
const cIrradiance& cRenderStateMan::ObjectIrradiance(int i)
{
    return Irradiance(*(tWPNameField*)cRenderStateMan::ObjectIrradianceName(i));
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_DrawDistance);
#ifdef SKIP_ASM
/**
 * Returns the draw distance for render state @p i.
 *
 * Calls virtual slot 6 of the state's world-painter query object m_query[0] (+0x0) (cRenderStateMan::m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. cCamera::updateCamMat clamps the far plane to it and
 * cVisualEffectsMan_commonUpdate stores it.
 *
 * @param i  the render state (view) index
 * @return the value
 */
float cRenderStateMan::DrawDistance(int i)
{
    tRenderState* renderState = &cRenderStateMan::m_state[i];
    tWPInGameData* obj = renderState->m_query[0]->m_data;
    return obj->DrawDistance();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_SkyBoxRotation);
#ifdef SKIP_ASM
/**
 * Returns the sky box rotation for render state @p i.
 *
 * Calls virtual slot 26 of the state's world-painter query object m_query[4] (+0x10) (cRenderStateMan::m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. cGame::update sets cAppMan_TheAppMan +0x34 when it is above 0.9
 * for state 6.
 *
 * @param i  the render state (view) index
 * @return the value
 */
float cRenderStateMan::SkyBoxRotation(int i)
{
    tRenderState* renderState = &cRenderStateMan::m_state[i];
    tWPInGameData* obj = renderState->m_query[4]->m_data;
    return obj->SkyBoxRotation();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_SnowIntensity);
#ifdef SKIP_ASM
/**
 * Returns the snow intensity for render state @p i, reduced inside tunnels.
 *
 * Calls virtual slot 43 of the state's world-painter query object m_query[8] (+0x20) (cRenderStateMan::m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. The value is scaled by (1 - the row's +0x24, On Tour m_inTunnel),
 * and is 0 while cRenderStateMan::m_indoor is set. cSnowFall::update uses it as snow parameter 0.
 *
 * @param i  the render state (view) index
 * @return the value
 */
float cRenderStateMan::SnowIntensity(int i)
{
    if (cRenderStateMan::m_indoor == 0) {
        tRenderState* renderState = &cRenderStateMan::m_state[i];
        tWPInGameData* obj = renderState->m_query[8]->m_data;
        return obj->SnowIntensity() * (1.0f - renderState->m_inTunnel);
    }
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_FlakeSize);
#ifdef SKIP_ASM
/**
 * Returns the snow flake size for render state @p i.
 *
 * Calls virtual slot 44 of the state's world-painter query object m_query[8] (+0x20) (cRenderStateMan::m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. cSnowFall::update uses it as snow parameter 4.
 *
 * @param i  the render state (view) index
 * @return the value
 */
float cRenderStateMan::FlakeSize(int i)
{
    tRenderState* renderState = &cRenderStateMan::m_state[i];
    tWPInGameData* obj = renderState->m_query[8]->m_data;
    return obj->FlakeSize();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_WindIntensity);
#ifdef SKIP_ASM
/**
 * Returns the wind intensity for render state @p i, reduced inside tunnels.
 *
 * Calls virtual slot 45 of the state's world-painter query object m_query[8] (+0x20) (cRenderStateMan::m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. The value is scaled by (1 - the row's +0x24). cSnowFall::update
 * uses it as snow parameter 1 (wind strength).
 *
 * @param i  the render state (view) index
 * @return the value
 */
float cRenderStateMan::WindIntensity(int i)
{
    tRenderState* renderState = &cRenderStateMan::m_state[i];
    tWPInGameData* obj = renderState->m_query[8]->m_data;
    return obj->WindIntensity() * (1.0f - renderState->m_inTunnel);
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_WindRotation);
#ifdef SKIP_ASM
/**
 * Returns the wind direction angle for render state @p i, in degrees.
 *
 * Calls virtual slot 46 of the state's world-painter query object m_query[8] (+0x20) (cRenderStateMan::m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. cSnowFall::update uses it as snow parameter 5 (the wind angle)
 * and cRider::updateWind reads it too.
 *
 * @param i  the render state (view) index
 * @return the value
 */
float cRenderStateMan::WindRotation(int i)
{
    tRenderState* renderState = &cRenderStateMan::m_state[i];
    tWPInGameData* obj = renderState->m_query[8]->m_data;
    return obj->WindRotation();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_SnowFlurries);
#ifdef SKIP_ASM
/**
 * Returns the snow flurry amount for render state @p i.
 *
 * Calls virtual slot 49 of the state's world-painter query object m_query[8] (+0x20) (cRenderStateMan::m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. cSnowFall::update uses it as snow parameter 6, the mix of random
 * flurries into the wind.
 *
 * @param i  the render state (view) index
 * @return the value
 */
float cRenderStateMan::SnowFlurries(int i)
{
    tRenderState* renderState = &cRenderStateMan::m_state[i];
    tWPInGameData* obj = renderState->m_query[8]->m_data;
    return obj->SnowFlurries();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_SnowFluffItensity);
#ifdef SKIP_ASM
/**
 * Returns the snow fluff intensity for render state @p i.
 *
 * Calls virtual slot 51 of the state's world-painter query object m_query[8] (+0x20) (cRenderStateMan::m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. It is 0 while cRenderStateMan::m_indoor is set. cSnowFall::update
 * uses it as snow parameter 2, the flake count of mode-1 (fluff) boxes.
 *
 * @param i  the render state (view) index
 * @return the value
 */
float cRenderStateMan::SnowFluffItensity(int i)
{
    if (cRenderStateMan::m_indoor == 0) {
        tRenderState* renderState = &cRenderStateMan::m_state[i];
        tWPInGameData* obj = renderState->m_query[8]->m_data;
        return obj->SnowFluffItensity();
    }
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_SnowFluffWindIntensity);
#ifdef SKIP_ASM
/**
 * Returns the snow fluff wind intensity for render state @p i.
 *
 * Calls virtual slot 52 of the state's world-painter query object m_query[8] (+0x20) (cRenderStateMan::m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. cSnowFall::update uses it as snow parameter 3, the wind strength
 * of mode-1 (fluff) boxes.
 *
 * @param i  the render state (view) index
 * @return the value
 */
float cRenderStateMan::SnowFluffWindIntensity(int i)
{
    tRenderState* renderState = &cRenderStateMan::m_state[i];
    tWPInGameData* obj = renderState->m_query[8]->m_data;
    return obj->SnowFluffWindIntensity();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_SnowGravityMultiplier);
#ifdef SKIP_ASM
/**
 * Returns the snow gravity multiplier for render state @p i.
 *
 * Calls virtual slot 50 of the state's world-painter query object m_query[8] (+0x20) (cRenderStateMan::m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. cSnowFall::update uses it as snow parameter 7, the fall-speed
 * factor.
 *
 * @param i  the render state (view) index
 * @return the value
 */
float cRenderStateMan::SnowGravityMultiplier(int i)
{
    tRenderState* renderState = &cRenderStateMan::m_state[i];
    tWPInGameData* obj = renderState->m_query[8]->m_data;
    return obj->SnowGravityMultiplier();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", Temperature__15cRenderStateMani);
#ifdef SKIP_ASM
/**
 * Returns the temperature for render state @p i (accessor slot 48).
 *
 * Calls virtual slot 48 of the state's world-painter query object m_query[8] (+0x20) (cRenderStateMan::m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. cDynamicSprayFX::updateHeadPuff fades the rider's head puffs out as it rises from
 * -5 to 20.
 *
 * @param i  the render state (view) index
 * @return the value
 */
float cRenderStateMan::Temperature(int i)
{
    tRenderState* renderState = &cRenderStateMan::m_state[i];
    tWPInGameData* obj = renderState->m_query[8]->m_data;
    return obj->Temperature();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_LightningChance);
#ifdef SKIP_ASM
/**
 * Returns the lightning chance for render state @p i.
 *
 * Calls virtual slot 53 of the state's world-painter query object m_query[8] (+0x20) (cRenderStateMan::m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. cVisualEffectsMan_commonUpdate stores it in
 * cScreenTint_m_LightningChance.
 *
 * @param i  the render state (view) index
 * @return the value
 */
float cRenderStateMan::LightningChance(int i)
{
    tRenderState* renderState = &cRenderStateMan::m_state[i];
    tWPInGameData* obj = renderState->m_query[8]->m_data;
    return obj->LightningChance();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_SnowFlakeColourA);
#ifdef SKIP_ASM
/**
 * Returns the snow flake colour's alpha for render state @p i.
 *
 * Calls virtual slot 54 of the state's world-painter query object m_query[8] (+0x20) (cRenderStateMan::m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. cSnowFall::update uses it as the first value of the first snow
 * colour set.
 *
 * @param i  the render state (view) index
 * @return the value
 */
float cRenderStateMan::SnowFlakeColourA(int i)
{
    tRenderState* renderState = &cRenderStateMan::m_state[i];
    tWPInGameData* obj = renderState->m_query[8]->m_data;
    return obj->SnowFlakeColourA();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_SnowFlakeColourR);
#ifdef SKIP_ASM
/**
 * Returns the red component of the snowflake colour for one row of the render-state table.
 *
 * Row @p i of cRenderStateMan::m_state (0xF0 bytes per row) holds at +0x20 a pointer to an object whose virtual slot 55
 * returns a pointer to the value.
 *
 * @param i  row of cRenderStateMan::m_state (the avalanche effect passes 0)
 * @return the red component
 */
float cRenderStateMan::SnowFlakeColourR(int i)
{
    tRenderState* entry = &cRenderStateMan::m_state[i];
    tWPInGameData* stateObj = entry->m_query[8]->m_data;
    return stateObj->SnowFlakeColourR();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_SnowFlakeColourG);
#ifdef SKIP_ASM
/**
 * Returns the green component of the snowflake colour for one row of the render-state table.
 *
 * Row @p i of cRenderStateMan::m_state (0xF0 bytes per row) holds at +0x20 a pointer to an object whose virtual slot 56
 * returns a pointer to the value.
 *
 * @param i  row of cRenderStateMan::m_state (the avalanche effect passes 0)
 * @return the green component
 */
float cRenderStateMan::SnowFlakeColourG(int i)
{
    tRenderState* entry = &cRenderStateMan::m_state[i];
    tWPInGameData* stateObj = entry->m_query[8]->m_data;
    return stateObj->SnowFlakeColourG();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_SnowFlakeColourB);
#ifdef SKIP_ASM
/**
 * Returns the blue component of the snowflake colour for one row of the render-state table.
 *
 * Row @p i of cRenderStateMan::m_state (0xF0 bytes per row) holds at +0x20 a pointer to an object whose virtual slot 57
 * returns a pointer to the value.
 *
 * @param i  row of cRenderStateMan::m_state (the avalanche effect passes 0)
 * @return the blue component
 */
float cRenderStateMan::SnowFlakeColourB(int i)
{
    tRenderState* entry = &cRenderStateMan::m_state[i];
    tWPInGameData* stateObj = entry->m_query[8]->m_data;
    return stateObj->SnowFlakeColourB();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_SnowFluffColourA);
#ifdef SKIP_ASM
/**
 * Returns the snow fluff colour's alpha for render state @p i.
 *
 * Calls virtual slot 58 of the state's world-painter query object m_query[8] (+0x20) (cRenderStateMan::m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. cSnowFall::update uses it as .x of the second snow colour set.
 *
 * @param i  the render state (view) index
 * @return the value
 */
float cRenderStateMan::SnowFluffColourA(int i)
{
    tRenderState* renderState = &cRenderStateMan::m_state[i];
    tWPInGameData* stateQuery = renderState->m_query[8]->m_data;
    return stateQuery->SnowFluffColourA();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_SnowFluffColourR);
#ifdef SKIP_ASM
/**
 * Returns the snow fluff colour's red for render state @p i.
 *
 * Calls virtual slot 59 of the state's world-painter query object m_query[8] (+0x20) (cRenderStateMan::m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. cSnowFall::update uses it as .y of the second snow colour set.
 *
 * @param i  the render state (view) index
 * @return the value
 */
float cRenderStateMan::SnowFluffColourR(int i)
{
    tRenderState* renderState = &cRenderStateMan::m_state[i];
    tWPInGameData* stateQuery = renderState->m_query[8]->m_data;
    return stateQuery->SnowFluffColourR();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_SnowFluffColourG);
#ifdef SKIP_ASM
/**
 * Returns the snow fluff colour's green for render state @p i.
 *
 * Calls virtual slot 60 of the state's world-painter query object m_query[8] (+0x20) (cRenderStateMan::m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. cSnowFall::update uses it as .z of the second snow colour set.
 *
 * @param i  the render state (view) index
 * @return the value
 */
float cRenderStateMan::SnowFluffColourG(int i)
{
    tRenderState* renderState = &cRenderStateMan::m_state[i];
    tWPInGameData* stateQuery = renderState->m_query[8]->m_data;
    return stateQuery->SnowFluffColourG();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_SnowFluffColourB);
#ifdef SKIP_ASM
/**
 * Returns the snow fluff colour's blue for render state @p i.
 *
 * Calls virtual slot 61 of the state's world-painter query object m_query[8] (+0x20) (cRenderStateMan::m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. cSnowFall::update uses it as .w of the second snow colour set.
 *
 * @param i  the render state (view) index
 * @return the value
 */
float cRenderStateMan::SnowFluffColourB(int i)
{
    tRenderState* renderState = &cRenderStateMan::m_state[i];
    tWPInGameData* stateQuery = renderState->m_query[8]->m_data;
    return stateQuery->SnowFluffColourB();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_FogDensity);
#ifdef SKIP_ASM
/**
 * Returns the fog density for render state @p i.
 *
 * Calls virtual slot 7 of the state's world-painter query object m_query[1] (+0x4) (cRenderStateMan::m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. cVisualEffectsMan_commonUpdate stores it in cDepthFog::m_Density
 * (for the camera's state) and in its per-state table.
 *
 * @param i  the render state (view) index
 * @return the value
 */
float cRenderStateMan::FogDensity(int i)
{
    tRenderState* renderState = &cRenderStateMan::m_state[i];
    tWPInGameData* stateQuery = renderState->m_query[1]->m_data;
    return stateQuery->FogDensity();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_FogNear);
#ifdef SKIP_ASM
/**
 * Returns the fog near distance for render state @p i.
 *
 * Calls virtual slot 8 of the state's world-painter query object m_query[1] (+0x4) (cRenderStateMan::m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. cVisualEffectsMan_commonUpdate stores it in
 * cDepthFog::m_NearPlane (for the camera's state) and in its per-state table.
 *
 * @param i  the render state (view) index
 * @return the value
 */
float cRenderStateMan::FogNear(int i)
{
    tRenderState* renderState = &cRenderStateMan::m_state[i];
    tWPInGameData* stateQuery = renderState->m_query[1]->m_data;
    return stateQuery->FogNear();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_FogFar);
#ifdef SKIP_ASM
/**
 * Returns the fog far distance for render state @p i.
 *
 * Calls virtual slot 9 of the state's world-painter query object m_query[1] (+0x4) (cRenderStateMan::m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. cVisualEffectsMan_commonUpdate stores it in cDepthFog::m_FarPlane
 * (for the camera's state) and in its per-state table.
 *
 * @param i  the render state (view) index
 * @return the value
 */
float cRenderStateMan::FogFar(int i)
{
    tRenderState* renderState = &cRenderStateMan::m_state[i];
    tWPInGameData* stateQuery = renderState->m_query[1]->m_data;
    return stateQuery->FogFar();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_FogColourR);
#ifdef SKIP_ASM
/**
 * Returns the fog colour's red for render state @p i.
 *
 * Calls virtual slot 10 of the state's world-painter query object m_query[1] (+0x4) (cRenderStateMan::m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. cVisualEffectsMan_commonUpdate stores it in the fog colour (for
 * the camera's state) and in its per-state table.
 *
 * @param i  the render state (view) index
 * @return the value
 */
float cRenderStateMan::FogColourR(int i)
{
    tRenderState* renderState = &cRenderStateMan::m_state[i];
    tWPInGameData* stateQuery = renderState->m_query[1]->m_data;
    return stateQuery->FogColourR();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_FogColourG);
#ifdef SKIP_ASM
/**
 * Returns the fog colour's green for render state @p i.
 *
 * Calls virtual slot 11 of the state's world-painter query object m_query[1] (+0x4) (cRenderStateMan::m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. cVisualEffectsMan_commonUpdate stores it in the fog colour (for
 * the camera's state) and in its per-state table.
 *
 * @param i  the render state (view) index
 * @return the value
 */
float cRenderStateMan::FogColourG(int i)
{
    tRenderState* renderState = &cRenderStateMan::m_state[i];
    tWPInGameData* stateQuery = renderState->m_query[1]->m_data;
    return stateQuery->FogColourG();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_FogColourB);
#ifdef SKIP_ASM
/**
 * Returns the fog colour's blue for render state @p i.
 *
 * Calls virtual slot 12 of the state's world-painter query object m_query[1] (+0x4) (cRenderStateMan::m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. cVisualEffectsMan_commonUpdate stores it in the fog colour (for
 * the camera's state) and in its per-state table.
 *
 * @param i  the render state (view) index
 * @return the value
 */
float cRenderStateMan::FogColourB(int i)
{
    tRenderState* renderState = &cRenderStateMan::m_state[i];
    tWPInGameData* stateQuery = renderState->m_query[1]->m_data;
    return stateQuery->FogColourB();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_ScreenTintScaleR);
#ifdef SKIP_ASM
/**
 * Returns the screen tint scale's red for render state @p i (1 while cRenderStateMan::m_indoor is set).
 *
 * Calls virtual slot 20 of the state's world-painter query object m_query[3] (+0xC) (cRenderStateMan::m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. It returns 1 instead while the flag cRenderStateMan::m_indoor is
 * set (world-script events set it with bit 4 and clear it with bit 8). cVisualEffectsMan_commonUpdate stores it in
 * cScreenTint::m_ColourR and in its per-state table.
 *
 * @param i  the render state (view) index
 * @return the value
 */
float cRenderStateMan::ScreenTintScaleR(int i)
{
    if (cRenderStateMan::m_indoor == 0) {
        tRenderState* renderState = &cRenderStateMan::m_state[i];
        tWPInGameData* stateQuery = renderState->m_query[3]->m_data;
        return stateQuery->ScreenTintScaleR();
    }
    return 1.0f;
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_ScreenTintScaleG);
#ifdef SKIP_ASM
/**
 * Returns the screen tint scale's green for render state @p i (1 while cRenderStateMan::m_indoor is set).
 *
 * Calls virtual slot 21 of the state's world-painter query object m_query[3] (+0xC) (cRenderStateMan::m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. It returns 1 instead while the flag cRenderStateMan::m_indoor is
 * set (world-script events set it with bit 4 and clear it with bit 8). cVisualEffectsMan_commonUpdate stores it in
 * cScreenTint::m_ColourG and in its per-state table.
 *
 * @param i  the render state (view) index
 * @return the value
 */
float cRenderStateMan::ScreenTintScaleG(int i)
{
    if (cRenderStateMan::m_indoor == 0) {
        tRenderState* renderState = &cRenderStateMan::m_state[i];
        tWPInGameData* stateQuery = renderState->m_query[3]->m_data;
        return stateQuery->ScreenTintScaleG();
    }
    return 1.0f;
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_ScreenTintScaleB);
#ifdef SKIP_ASM
/**
 * Returns the screen tint scale's blue for render state @p i (1 while cRenderStateMan::m_indoor is set).
 *
 * Calls virtual slot 22 of the state's world-painter query object m_query[3] (+0xC) (cRenderStateMan::m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. It returns 1 instead while the flag cRenderStateMan::m_indoor is
 * set (world-script events set it with bit 4 and clear it with bit 8). cVisualEffectsMan_commonUpdate stores it in
 * cScreenTint::m_ColourB and in its per-state table.
 *
 * @param i  the render state (view) index
 * @return the value
 */
float cRenderStateMan::ScreenTintScaleB(int i)
{
    if (cRenderStateMan::m_indoor == 0) {
        tRenderState* renderState = &cRenderStateMan::m_state[i];
        tWPInGameData* stateQuery = renderState->m_query[3]->m_data;
        return stateQuery->ScreenTintScaleB();
    }
    return 1.0f;
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_ScreenTintOffsetR);
#ifdef SKIP_ASM
/**
 * Returns the screen tint offset's red for render state @p i (0 while cRenderStateMan::m_indoor is set).
 *
 * Calls virtual slot 23 of the state's world-painter query object m_query[3] (+0xC) (cRenderStateMan::m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. It returns 0 instead while the flag cRenderStateMan::m_indoor is
 * set (world-script events set it with bit 4 and clear it with bit 8). cVisualEffectsMan_commonUpdate stores it in
 * cScreenTint::m_FillR and in its per-state table.
 *
 * @param i  the render state (view) index
 * @return the value
 */
float cRenderStateMan::ScreenTintOffsetR(int i)
{
    if (cRenderStateMan::m_indoor == 0) {
        tRenderState* renderState = &cRenderStateMan::m_state[i];
        tWPInGameData* stateQuery = renderState->m_query[3]->m_data;
        return stateQuery->ScreenTintOffsetR();
    }
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_ScreenTintOffsetG);
#ifdef SKIP_ASM
/**
 * Returns the screen tint offset's green for render state @p i (0 while cRenderStateMan::m_indoor is set).
 *
 * Calls virtual slot 24 of the state's world-painter query object m_query[3] (+0xC) (cRenderStateMan::m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. It returns 0 instead while the flag cRenderStateMan::m_indoor is
 * set (world-script events set it with bit 4 and clear it with bit 8). cVisualEffectsMan_commonUpdate stores it in
 * cScreenTint::m_FillG and in its per-state table.
 *
 * @param i  the render state (view) index
 * @return the value
 */
float cRenderStateMan::ScreenTintOffsetG(int i)
{
    if (cRenderStateMan::m_indoor == 0) {
        tRenderState* renderState = &cRenderStateMan::m_state[i];
        tWPInGameData* stateQuery = renderState->m_query[3]->m_data;
        return stateQuery->ScreenTintOffsetG();
    }
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_ScreenTintOffsetB);
#ifdef SKIP_ASM
/**
 * Returns the screen tint offset's blue for render state @p i (0 while cRenderStateMan::m_indoor is set).
 *
 * Calls virtual slot 25 of the state's world-painter query object m_query[3] (+0xC) (cRenderStateMan::m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. It returns 0 instead while the flag cRenderStateMan::m_indoor is
 * set (world-script events set it with bit 4 and clear it with bit 8). cVisualEffectsMan_commonUpdate stores it in
 * cScreenTint::m_FillB and in its per-state table.
 *
 * @param i  the render state (view) index
 * @return the value
 */
float cRenderStateMan::ScreenTintOffsetB(int i)
{
    if (cRenderStateMan::m_indoor == 0) {
        tRenderState* renderState = &cRenderStateMan::m_state[i];
        tWPInGameData* stateQuery = renderState->m_query[3]->m_data;
        return stateQuery->ScreenTintOffsetB();
    }
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_LightGlowCutoff);
#ifdef SKIP_ASM
/**
 * Returns the light glow cutoff for render state @p i.
 *
 * Calls virtual slot 13 of the state's world-painter query object m_query[2] (+0x8) (cRenderStateMan::m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. cVisualEffectsMan_commonUpdate stores it in
 * cLightGlow::m_PS2MinIntensity.
 *
 * @param i  the render state (view) index
 * @return the value
 */
float cRenderStateMan::LightGlowCutoff(int i)
{
    tRenderState* renderState = &cRenderStateMan::m_state[i];
    tWPInGameData* stateQuery = renderState->m_query[2]->m_data;
    return stateQuery->LightGlowCutoff();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_LightGlowCutoffScale);
#ifdef SKIP_ASM
/**
 * Returns the light glow cutoff scale for render state @p i.
 *
 * Calls virtual slot 14 of the state's world-painter query object m_query[2] (+0x8) (cRenderStateMan::m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. cVisualEffectsMan_commonUpdate stores it in
 * cLightGlow::m_PS2ModIntensity.
 *
 * @param i  the render state (view) index
 * @return the value
 */
float cRenderStateMan::LightGlowCutoffScale(int i)
{
    tRenderState* renderState = &cRenderStateMan::m_state[i];
    tWPInGameData* stateQuery = renderState->m_query[2]->m_data;
    return stateQuery->LightGlowCutoffScale();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_LightGlowCopyIntensity);
#ifdef SKIP_ASM
/**
 * Returns the light glow copy intensity for render state @p i.
 *
 * Calls virtual slot 15 of the state's world-painter query object m_query[2] (+0x8) (cRenderStateMan::m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. cVisualEffectsMan_commonUpdate stores it in
 * cLightGlow::m_PS2CopyIntensity.
 *
 * @param i  the render state (view) index
 * @return the value
 */
float cRenderStateMan::LightGlowCopyIntensity(int i)
{
    tRenderState* renderState = &cRenderStateMan::m_state[i];
    tWPInGameData* stateQuery = renderState->m_query[2]->m_data;
    return stateQuery->LightGlowCopyIntensity();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_LightGlowSourceIntensity);
#ifdef SKIP_ASM
/**
 * Returns the light glow source intensity for render state @p i.
 *
 * Calls virtual slot 16 of the state's world-painter query object m_query[2] (+0x8) (cRenderStateMan::m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. cVisualEffectsMan_commonUpdate stores it in
 * cLightGlow::m_PS2FrameSrcScale.
 *
 * @param i  the render state (view) index
 * @return the value
 */
float cRenderStateMan::LightGlowSourceIntensity(int i)
{
    tRenderState* renderState = &cRenderStateMan::m_state[i];
    tWPInGameData* stateQuery = renderState->m_query[2]->m_data;
    return stateQuery->LightGlowSourceIntensity();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_LightGlowFrameIntensity);
#ifdef SKIP_ASM
/**
 * Returns the light glow frame intensity for render state @p i.
 *
 * Calls virtual slot 17 of the state's world-painter query object m_query[2] (+0x8) (cRenderStateMan::m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. cVisualEffectsMan_commonUpdate stores it in
 * cLightGlow::m_PS2FrameDstScale.
 *
 * @param i  the render state (view) index
 * @return the value
 */
float cRenderStateMan::LightGlowFrameIntensity(int i)
{
    tRenderState* renderState = &cRenderStateMan::m_state[i];
    tWPInGameData* stateQuery = renderState->m_query[2]->m_data;
    return stateQuery->LightGlowFrameIntensity();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_LightGlowBlend2);
#ifdef SKIP_ASM
/**
 * Returns the light glow's second blend intensity for render state @p i.
 *
 * Calls virtual slot 18 of the state's world-painter query object m_query[2] (+0x8) (cRenderStateMan::m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. cVisualEffectsMan_commonUpdate stores it in
 * cLightGlow::m_PS2IntensityTex2.
 *
 * @param i  the render state (view) index
 * @return the value
 */
float cRenderStateMan::LightGlowBlend2(int i)
{
    tRenderState* renderState = &cRenderStateMan::m_state[i];
    tWPInGameData* stateQuery = renderState->m_query[2]->m_data;
    return stateQuery->LightGlowBlend2();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_LightGlowBlend3);
#ifdef SKIP_ASM
/**
 * Returns the light glow's third blend intensity for render state @p i.
 *
 * Calls virtual slot 19 of the state's world-painter query object m_query[2] (+0x8) (cRenderStateMan::m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. cVisualEffectsMan_commonUpdate stores it in
 * cLightGlow::m_PS2IntensityTex3.
 *
 * @param i  the render state (view) index
 * @return the value
 */
float cRenderStateMan::LightGlowBlend3(int i)
{
    tRenderState* renderState = &cRenderStateMan::m_state[i];
    tWPInGameData* stateQuery = renderState->m_query[2]->m_data;
    return stateQuery->LightGlowBlend3();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", RimLightIntensityOffset__15cRenderStateMani);
#ifdef SKIP_ASM
/**
 * Returns the rim light intensity offset for render state @p i (accessor slot 42).
 *
 * Calls virtual slot 42 of the state's world-painter query object m_query[7] (+0x1C) (cRenderStateMan::m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. cRider::SetRiderLights passes it with the rider's
 * kRiderVt_getAIIndex to cIrradiance::addSunTerm.
 *
 * @param i  the render state (view) index
 * @return the value
 */
float cRenderStateMan::RimLightIntensityOffset(int i)
{
    tRenderState* renderState = &cRenderStateMan::m_state[i];
    tWPInGameData* stateQuery = renderState->m_query[7]->m_data;
    return stateQuery->RimLightIntensityOffset();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_AmbientLightIntensityOffset);
#ifdef SKIP_ASM
/**
 * Returns the ambient light intensity offset for render state @p i.
 *
 * Calls virtual slot 41 of the state's world-painter query object m_query[7] (+0x1C) (cRenderStateMan::m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. cRenderStateMan_update uses it.
 *
 * @param i  the render state (view) index
 * @return the value
 */
float cRenderStateMan::AmbientLightIntensityOffset(int i)
{
    tRenderState* renderState = &cRenderStateMan::m_state[i];
    tWPInGameData* stateQuery = renderState->m_query[7]->m_data;
    return stateQuery->AmbientLightIntensityOffset();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_SnowSparkleDensity);
#ifdef SKIP_ASM
/**
 * Returns the snow sparkle density for render state @p i, reduced inside tunnels.
 *
 * Calls virtual slot 36 of the state's world-painter query object m_query[6] (+0x18) of cRenderStateMan::m_state[@p i]
 * (0xF0-byte rows) and scales the value it points to by (1 - the row's +0x24, On Tour m_inTunnel).
 * cVisualEffectsMan_commonUpdate stores it in its per-state table.
 *
 * @param i  the render state (view) index
 * @return the value
 */
float cRenderStateMan::SnowSparkleDensity(int i)
{
    tRenderState* entry = &cRenderStateMan::m_state[i];
    tWPInGameData* object = entry->m_query[6]->m_data;
    return object->SnowSparkleDensity() * (1.0f - entry->m_inTunnel);
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_PlayerWindIntensity);
#ifdef SKIP_ASM
/**
 * Returns the wind intensity felt by players for render state @p i.
 *
 * Calls virtual slot 47 of the state's world-painter query object m_query[8] (+0x20) (cRenderStateMan::m_state[@p i],
 * 0xF0-byte rows) and returns the value it points to. cRider::updateWind uses it.
 *
 * @param i  the render state (view) index
 * @return the value
 */
float cRenderStateMan::PlayerWindIntensity(int i)
{
    tRenderState* renderState = &cRenderStateMan::m_state[i];
    tWPInGameData* stateQuery = renderState->m_query[8]->m_data;
    return stateQuery->PlayerWindIntensity();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_LightIrradianceName);
#ifdef SKIP_ASM
extern int cRenderStateMan_m_customIrradiance;

/**
 * Returns the light irradiance name field for render state @p i, or the custom one while a custom irradiance is set.
 *
 * While cRenderStateMan::m_hasCustomIrradiance is set (cRenderStateMan_setCustomIrradiance) it returns the custom name
 * field cRenderStateMan_m_customIrradiance; otherwise it calls the virtual LightIrradianceName of the state's
 * world-painter query object m_query[7] of cRenderStateMan::m_state[@p i] and returns the pointer it gives.
 * cRenderStateMan_LightIrradiance calls it.
 *
 * @param i  the render state (view) index
 * @return the name field
 */
void* cRenderStateMan::LightIrradianceName(int i)
{
    if (cRenderStateMan::m_hasCustomIrradiance != 0) {
        return &cRenderStateMan_m_customIrradiance;
    }
    {
        tRenderState* renderState = &cRenderStateMan::m_state[i];
        tWPInGameData* stateQuery = renderState->m_query[7]->m_data;
        return (void*)&stateQuery->LightIrradianceName();
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", ShadowIrradianceName__15cRenderStateMani);
#ifdef SKIP_ASM
/**
 * Returns the shadow irradiance name field for render state @p i, or the custom one while a custom irradiance is set.
 *
 * While cRenderStateMan::m_hasCustomIrradiance is set (cRenderStateMan_setCustomIrradiance) it returns the custom name
 * field cRenderStateMan_m_customIrradiance; otherwise it calls the virtual ShadowIrradianceName of the state's
 * world-painter query object m_query[7] of cRenderStateMan::m_state[@p i] and returns the pointer it gives.
 * cRenderStateMan::ShadowIrradiance calls it.
 *
 * @param i  the render state (view) index
 * @return the name field
 */
void* cRenderStateMan::ShadowIrradianceName(int i)
{
    if (cRenderStateMan::m_hasCustomIrradiance != 0) {
        return &cRenderStateMan_m_customIrradiance;
    }
    {
        tRenderState* renderState = &cRenderStateMan::m_state[i];
        tWPInGameData* stateQuery = renderState->m_query[7]->m_data;
        return (void*)&stateQuery->ShadowIrradianceName();
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_TunnelIrradianceName);
#ifdef SKIP_ASM
/**
 * Returns the tunnel irradiance name field for render state @p i, or the custom one while a custom irradiance is set.
 *
 * While cRenderStateMan::m_hasCustomIrradiance is set (cRenderStateMan_setCustomIrradiance) it returns the custom name
 * field cRenderStateMan_m_customIrradiance; otherwise it calls the virtual TunnelIrradianceName of the state's
 * world-painter query object m_query[7] of cRenderStateMan::m_state[@p i] and returns the pointer it gives.
 * cRenderStateMan_TunnelIrradiance calls it.
 *
 * @param i  the render state (view) index
 * @return the name field
 */
void* cRenderStateMan::TunnelIrradianceName(int i)
{
    if (cRenderStateMan::m_hasCustomIrradiance != 0) {
        return &cRenderStateMan_m_customIrradiance;
    }
    {
        tRenderState* renderState = &cRenderStateMan::m_state[i];
        tWPInGameData* stateQuery = renderState->m_query[7]->m_data;
        return (void*)&stateQuery->TunnelIrradianceName();
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", ObjectIrradianceName__15cRenderStateMani);
#ifdef SKIP_ASM
/**
 * Returns the object irradiance name field for render state @p i, or the custom one while a custom irradiance is set.
 *
 * While cRenderStateMan::m_hasCustomIrradiance is set (cRenderStateMan_setCustomIrradiance) it returns the custom name
 * field cRenderStateMan_m_customIrradiance; otherwise it calls the virtual ObjectIrradianceName of the state's
 * world-painter query object m_query[7] of cRenderStateMan::m_state[@p i] and returns the pointer it gives.
 * cRenderStateMan::ObjectIrradiance calls it.
 *
 * @param i  the render state (view) index
 * @return the name field
 */
void* cRenderStateMan::ObjectIrradianceName(int i)
{
    if (cRenderStateMan::m_hasCustomIrradiance != 0) {
        return &cRenderStateMan_m_customIrradiance;
    }
    {
        tRenderState* renderState = &cRenderStateMan::m_state[i];
        tWPInGameData* stateQuery = renderState->m_query[7]->m_data;
        return (void*)&stateQuery->ObjectIrradianceName();
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", writeToReplayFrame__15cRenderStateManP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Records the render-state manager's per-viewer state into a replay frame.
 *
 * For rows 0 to 5 of cRenderStateMan::m_state it calls writeToReplayFrame (slot 64) of the row's query data (+0x20)
 * with
 * @p frame, twice for the same object (On Tour does the same).
 *
 * @param frame  the replay frame being written (On Tour data)
 */
void cRenderStateMan::writeToReplayFrame(cReplayFramePtr* frame)
{
    int i;
    for (i = 0; i < 6; i++) {
        tRenderState* stateEntry = &cRenderStateMan::m_state[i];
        stateEntry->m_query[8]->m_data->writeToReplayFrame(frame);
        stateEntry->m_query[8]->m_data->writeToReplayFrame(frame);
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", readFromReplayFrame__15cRenderStateManP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Restores the render states from a replay frame.
 *
 * For each of the 6 render state entries (cRenderStateMan::m_state, 0xF0 bytes each), calls readFromReplayFrame
 * (slot 65) of the row's query data (+0x20) twice with the frame.
 *
 * @param frame  the replay frame stream to read from
 */
void cRenderStateMan::readFromReplayFrame(cReplayFramePtr* frame)
{
    int i;
    for (i = 0; i < 6; i++) {
        tRenderState* entry = &cRenderStateMan::m_state[i];
        entry->m_query[8]->m_data->readFromReplayFrame(frame);
        entry->m_query[8]->m_data->readFromReplayFrame(frame);
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", setInNIS__15cRenderStateManb);
#ifdef SKIP_ASM
/**
 * Tells the render-state manager whether an in-game cut scene (NIS) is playing.
 *
 * Stores @p innis in cRenderStateMan::m_inNIS and sets cPlants::m_Enable when it is non-zero.
 *
 * @param innis  nonzero while a cut scene plays (On Tour innis)
 */
void cRenderStateMan::setInNIS(bool innis)
{
    cRenderStateMan::m_inNIS = innis;
    cPlants::m_Enable = innis != 0;
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_setCustomIrradiance);
#ifdef SKIP_ASM
/**
 * Selects a named custom irradiance for cut scenes, or turns it off.
 *
 * A null @p name clears the flag cRenderStateMan::m_hasCustomIrradiance; otherwise the name is copied to
 * cRenderStateMan_m_customIrradiance and the flag is set.
 *
 * @param name  irradiance name (under 8 characters), or 0 for none (On Tour pName)
 */
extern "C" void cRenderStateMan_setCustomIrradiance(const char* name)
{
    if (name == 0) {
        cRenderStateMan::m_hasCustomIrradiance = 0;
    } else {
        strcpy((char*)&cRenderStateMan_m_customIrradiance, name);
        cRenderStateMan::m_hasCustomIrradiance = 1;
    }
}
#endif
