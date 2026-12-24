#include "minmax.h"   /* host: MinOf / MaxOf for g++'s <? / >? */
#include "ai/ai.h"
#include "ai/airpredictor.h"
#include "ai/riderhandler.h"
#include "main/sectionman.h"

// NOTE: render/irradiance.h declares none of cIrradiance's operators, and visualfx/renderstateman.h types
// tRenderState::m_irradiance as char[0xA0] ([O] cIrradiance). This subclass binds the operators to their retail symbols.
struct cIrradianceOps_D490 : public cIrradiance {
    // Scales this irradiance in place and returns it.
    cIrradianceOps_D490& operator*(float scale) __asm__("cIrradiance_operatorMul");
    cIrradianceOps_D490 operator*(float scale) const __asm__("cIrradiance_operatorMul1");
    cIrradianceOps_D490 operator+(const cIrradianceOps_D490& other) const __asm__("cIrradiance_operatorPlus");
};

// The unit defines these three later with a void(void) C signature; these bindings give their real interface.
extern "C" const cIrradianceOps_D490& LightIrradiance_D490(int i) __asm__("cRenderStateMan_LightIrradiance");
extern "C" const cIrradianceOps_D490& ShadowIrradiance_D490(int i) __asm__("cRenderStateMan_ShadowIrradiance");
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

// The patch record behind a streamed patch resource id: the section's cache table (low byte), then the patch entry's
// memory location (the upper 24 bits), or 0 when either is missing.
static inline tPatchRecord* refToPtr_D490(unsigned int memLoc)
{
    return (tPatchRecord*)(memLoc << 2);
}

static inline tPatchRecord* conv_D490(unsigned int memLoc)
{
    if (memLoc == 0)
        return 0;
    return refToPtr_D490(memLoc);
}

static inline tPatchRecord* patchOf_D490(unsigned int id)
{
    cWorldCacheTable* section = cWorld_m_pTheWorld->m_pWorldCache->m_pSectionCacheTable[id & 0xFF];
    tPatchRecord* patch;
    if (!section)
        patch = 0;
    else {
        unsigned int memLoc = section->m_pCacheTable[kBxStreamData_Patch].m_pDataTag[id >> 8].m_bfuiMemLoc;
        tPatchRecord* converted = conv_D490(memLoc);
        patch = converted;
    }
    return patch;
}

// Whether a streamed resource id names a resource (not -1).
static inline int isValidId_D490(int id)
{
    return id != -1;
}

// Whether the world cache's section is active.
static inline int isSectionActive_D490(cWorldCache* wc, unsigned int section)
{
    return wc->m_WorldView.mp_SectionState[section].state == kSection_Active;
}

// PORT: g++ `<?` (min) operator, removed in GCC 4.3.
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
    int ok = wc->m_WorldView.mp_SectionState[patch->m_SMap.m_uiSectionID].state == kSection_Active;
    return ok ? wc->m_HullPages[patch->m_SMap.m_iHullID].m_State == kHullPage_Active : 0;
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
        if (isSectionActive_D490(SSXApp->Game->World->m_pWorldCache, section) && section != cRenderStateMan_m_sectionId) {
            cRenderStateMan_m_sectionId = section;
            cWorldPainterMan_m_iCurrSection = section;
        }
    }
    rider = SSXApp->Game->AI->Riders[i];
    tRenderState& row = cRenderStateMan::m_state[i];
    float decayed = row.m_inTunnel * 0.9f;
    row.m_inTunnel = inTunnel_D490(rider) ? decayed + 0.1f : decayed;

    unsigned int groundId = rider->mGroundPolyId.m_uiRID;
    if (isValidId_D490(groundId)) {
        patch = patchOf_D490(groundId);
        if (i == 0) {
            // The id's low byte is its section.
            cRenderStateMan_m_sectionId = (unsigned char)groundId;
            cWorldPainterMan_m_iCurrSection = (unsigned char)groundId;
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
            cAirPredictor* predictor = airPredictor_D490(rider);
            unsigned int landId = predictor->GuessLandPatchRID;
            float totalTime = predictor->TotalAirTime;
            float timeLeft = totalTime - predictor->CurAirTime;
            if (isValidId_D490(landId)) {
                // PORT: g++'s >? / <? (max.s / min.s).
                float blendTime = MinOf(MaxOf(totalTime * 0.5f, 2.0f), totalTime);
                if (blendTime < timeLeft) {
                    float f = ((totalTime - blendTime) - (timeLeft - blendTime)) / (totalTime - blendTime);
                    weight = clamp_D490(f, 0.0f, 0.1f);
                } else {
                    cAirPredictor* landing = airPredictor_D490(rider);
                    cRenderStateMan::calculatePatchColour(patchOf_D490(landing->GuessLandPatchRID),
                                                          landing->GuessLandPatchUV[0], landing->GuessLandPatchUV[1],
                                                          colour, lightMapColour);
                    if (blendTime > 0.0f) {
                        float f = (blendTime - timeLeft) / blendTime;
                        weight = clamp_D490(f, 0.0f, 0.1f);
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

    int inTunnel = cRenderStateMan::m_state[i].m_inTunnel > 0.1f;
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
