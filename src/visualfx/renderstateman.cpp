#include "common.h"
#include "ai/ai.h"
#include "ai/airpredictor.h"
#include "ai/rider.h"
#include "bx/bxutil.h"
#include "eefpu.h"
#include "libc.h"
#include "main/game.h"
#include "main/sectionman.h"
#include "main/ssxapp.h"
#include "render/irradiance.h"
#include "render/ps2graphicsman.h"
#include "visualfx/renderstateman.h"
#include "visualfx/visualeffectsman.h"
#include "visualfx/worldlightman.h"
#include "world/world.h"
#include "world/worldcache.h"
#include "worldpainter/regiontypes.h"
#include "worldpainter/worldpainterman.h"
#include "worldpainter/worldpainterquery.h"

#ifdef SKIP_ASM
static const float ColourFadeRate = 0.9f;               // a frame
static const float TunnelFadeRate = 0.1f;
static const float kMinBlendToGroundAirTime = 2.0f;     // seconds
WPR_DECLARE(visualfx)
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", purge__15cRenderStateMan);
#ifdef SKIP_ASM
void cRenderStateMan::purge()
{
    if (m_initialized != 0) {
        for (int i = 0; i < kNumRenderStateQueryIds; i++) {
            for (int j = 0; j < tRenderState::kNumQueries; j++) {
                delete m_state[i].m_query[j];
            }
        }
    }
    m_initialized = 0;
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", init__15cRenderStateMan);
#ifdef SKIP_ASM
void cRenderStateMan::init()
{
    cWorldPainterMan* painter = SSXApp->Game->World->m_pWorldPainterMan;
    for (int i = 0; i < kNumRenderStateQueryIds; i++) {
        m_state[i].m_query[tRenderState::kQuery_Camera] = painter->getQuery(kWPR_Camera_visualfx);
        m_state[i].m_query[tRenderState::kQuery_Fog] = painter->getQuery(kWPR_Fog_visualfx);
        m_state[i].m_query[tRenderState::kQuery_LightGlow] = painter->getQuery(kWPR_LightGlow_visualfx);
        m_state[i].m_query[tRenderState::kQuery_ScreenTint] = painter->getQuery(kWPR_ScreenTint_visualfx);
        m_state[i].m_query[tRenderState::kQuery_SkyBox] = painter->getQuery(kWPR_SkyBox_visualfx);
        m_state[i].m_query[tRenderState::kQuery_Sun] = painter->getQuery(kWPR_Sun_visualfx);
        m_state[i].m_query[tRenderState::kQuery_Surface] = painter->getQuery(kWPR_Surface_visualfx);
        m_state[i].m_query[tRenderState::kQuery_Lighting] = painter->getQuery(kWPR_Lighting_visualfx);
        m_state[i].m_query[tRenderState::kQuery_Weather] = painter->getQuery(kWPR_Weather_visualfx);
        m_state[i].m_inTunnel = 0.0f;
        m_state[i].m_colour.set(1.0f, 1.0f, 1.0f, 1.0f);
        m_state[i].m_lightMapColour.set(1.0f, 1.0f, 1.0f, 1.0f);
    }
    m_initialized = 1;
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", blendToColour__12tRenderStateRC5tARGBT1b);
#ifdef SKIP_ASM
void tRenderState::blendToColour(const tARGB& colour, const tARGB& lightMapColour, bool full)
{
    float weight = ColourFadeRate;
    if (full) weight = 1.0f;
    m_colour = m_colour * (1.0f - weight) + colour * weight;
    m_lightMapColour = m_lightMapColour * (1.0f - weight) + lightMapColour * weight;
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", blendToColour__12tRenderStateRC5tARGBT1f);
#ifdef SKIP_ASM
void tRenderState::blendToColour(const tARGB& colour, const tARGB& lightMapColour, float weight)
{
    m_colour = m_colour * (1.0f - weight) + colour * weight;
    m_lightMapColour = m_lightMapColour * (1.0f - weight) + lightMapColour * weight;
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", update__15cRenderStateMan19eRenderStateQueryIdfff);
#ifdef SKIP_ASM
static inline int isSectionActive(const cWorldCache* cache, unsigned int section)
{
    return cache->m_WorldView.mp_SectionState[section].state == kSection_Active;
}

// Whether the patch's section is active and its hull page is in memory.
static inline int isLoaded(const tPatchRecord* patch)
{
    cWorldCache* cache = cWorld_m_pTheWorld->m_pWorldCache;
    if (patch->m_SMap.m_iHullID < 0) return 0;
    if (isSectionActive(cache, patch->m_SMap.m_uiSectionID)) {
        return cache->m_HullPages[patch->m_SMap.m_iHullID].m_State == kHullPage_Active;
    }
    return 0;
}

// The first rider's section is also the one that the world painter reads.
static inline void setSection(unsigned int section)
{
    cRenderStateMan::m_sectionId = section;
    cWorldPainterMan::m_iCurrSection = section;
}

void cRenderStateMan::update(eRenderStateQueryId i, float x, float y, float z)
{
    for (int j = 0; j < tRenderState::kNumQueries; j++) {
        m_state[i].m_query[j]->queryPosition(x, y, z);
    }
    if (i < eRSPlayer0 || i >= eRSCamera0) {
        return;
    }
    if (m_inNIS && i == eRSPlayer0) {
        cSectionMan* sectionMan = SSXApp->Game->SectionMan;
        unsigned int section = sectionMan->getWorldSectionIDFromBELocationID(sectionMan->mBELocationID);
        if (isSectionActive(SSXApp->Game->World->m_pWorldCache, section) && section != m_sectionId) {
            setSection(section);
        }
    }
    cRider* rider = SSXApp->Game->AI->Riders[i];
    float inTunnel = m_state[i].m_inTunnel * (1.0f - TunnelFadeRate);
    m_state[i].m_inTunnel = rider->InTunnel ? inTunnel + TunnelFadeRate : inTunnel;

    tPatchRecord* patch;
    tResourceID ground = rider->mGroundPolyId;
    if (ground != tResourceID::Invalid()) {
        patch = cWorld::getTheWorld()->getPatchResource(ground);
        if (i == eRSPlayer0) {
            setSection(ground.m_bfRID.m_uiSectionID);
        }
    } else {
        patch = 0;
    }

    t2Vector* patchUV = &rider->PatchUV;
    if (rider->getMotionState() == MS_Air) {
        // Fades to the default colours, and on the way down to those of the snow the rider will land on.
        tARGB colour = kDefaultGroundColour;
        tARGB lightMapColour = kDefaultLightMapColour;
        float weight = 0.02f;
        if (rider->mAirPredictor->isSimDone()) {
            tResourceID landing = rider->mAirPredictor->GuessLandPatchRID;
            float airTime = rider->mAirPredictor->TotalAirTime;
            float timeLeft = airTime - rider->mAirPredictor->CurAirTime;
            if (landing != tResourceID::Invalid()) {
                float blendTime = MinOf(MaxOf(airTime * 0.5f, kMinBlendToGroundAirTime), airTime);
                airTime -= blendTime;
                if (blendTime < timeLeft) {
                    weight = bracket(0.0f, (airTime - (timeLeft - blendTime)) / airTime, 0.1f);
                } else {
                    calculatePatchColour(cWorld::getTheWorld()->getPatchResource(landing),
                                         rider->mAirPredictor->GuessLandPatchUV.x,
                                         rider->mAirPredictor->GuessLandPatchUV.y, colour, lightMapColour);
                    if (blendTime > 0.0f) {
                        weight = bracket(0.0f, (blendTime - timeLeft) / blendTime, 0.1f);
                    } else {
                        weight = 1.0f;
                    }
                }
            }
        }
        m_state[i].blendToColour(colour, lightMapColour, weight);
        m_doColourReset = true;
    } else if (patch == 0 || !isLoaded(patch)) {
        m_doColourReset = true;
        m_state[i].blendToColour(tARGB(0.0f, 1.0f, 1.0f, 1.0f), kDefaultLightMapColour, false);
    } else if (rider->getMotionState() == MS_Railslide) {
        m_doColourReset = true;
    } else {
        tARGB colour;
        tARGB lightMapColour;
        calculatePatchColour(patch, patchUV->x, patchUV->y, colour, lightMapColour);
        m_state[i].blendToColour(colour, lightMapColour, m_doColourReset);
        m_doColourReset = false;
    }

    if (isInTunnel(i)) {
        m_state[i].m_irradiance = TunnelIrradiance(i) * sIrradianceFadeRate
                                  + m_state[i].m_irradiance * (1.0f - sIrradianceFadeRate);
    } else {
        cIrradiance light = LightIrradiance(i);
        cIrradiance shadow = ShadowIrradiance(i);
        float inLight = calculateIrradianceBlend(m_state[i].m_lightMapColour) * AmbientLightIntensityOffset(i);
        m_state[i].m_irradiance = (light * inLight + shadow * (1.0f - inLight)) * sIrradianceFadeRate
                                  + m_state[i].m_irradiance * (1.0f - sIrradianceFadeRate);
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", calculatePatchColour__15cRenderStateManP12tPatchRecordffR5tARGBT4);
#ifdef SKIP_ASM
static inline tARGB operator*(const tARGB& a, const tARGB& b)
{
    return tARGB(a.A * b.A, a.R * b.R, a.G * b.G, a.B * b.B);
}

static inline tARGB operator/(const tARGB& a, const tARGB& b)
{
    return tARGB(a.A / b.A, a.R / b.R, a.G / b.G, a.B / b.B);
}


// From peak3project's fork (github.com/peak3project/ssx3).
// Works out the snow's colour at a point of a patch from its textures: the base's less the light map's, as strong as
// the light map says. @p lightmapfinalcolour: the same without the base's colour.
void cRenderStateMan::calculatePatchColour(tPatchRecord* patch, float pu, float pv, tARGB& basefinalcolour,
                                           tARGB& lightmapfinalcolour)
{
    tARGB light(0.0f, 0.0f, 0.0f, 0.0f);
    tARGB base(0.0f, 0.0f, 0.0f, 0.0f);
    if (patch && isLoaded(patch)) {
        for (int i = 0; i < 3; i++) {
            if (((patch->m_iFlags >> (i * 3)) & 7) == tPatchRecord::kPatchLayer_Lightmap) {
                float u = patch->m_fMapScale[0] + patch->m_fMapScale[2] * bracket(0.0f, pu, 1.0f);
                float v = patch->m_fMapScale[1] + patch->m_fMapScale[3] * bracket(0.0f, pv, 1.0f);
                light = GrMan->GetTexel(patch->m_sTextures[i], u, v, 1);
            }
            if (((patch->m_iFlags >> (i * 3)) & 7) == tPatchRecord::kPatchLayer_Base) {
                float u0 = interpolate(patch->m_fUV0[0][0], patch->m_fUV0[1][0], pu);
                float u1 = interpolate(patch->m_fUV0[0][2], patch->m_fUV0[1][2], pu);
                float v0 = interpolate(patch->m_fUV0[0][1], patch->m_fUV0[0][3], pv);
                float v1 = interpolate(patch->m_fUV0[1][1], patch->m_fUV0[1][3], pv);
                float u = interpolate(u0, u1, pv) + 1000.0f;       // positive, for the whole repeats to go
                float v = interpolate(v0, v1, pu) + 1000.0f;
                base = GrMan->GetTexel(patch->m_sTextures[i], u - (float)(int)u, v - (float)(int)v, 1);
            }
        }
        float scale = light.A * 2.0f;
        basefinalcolour = (base - light) * ColourScale * scale;
        lightmapfinalcolour = basefinalcolour / base;
        basefinalcolour.A = 0.5f;
        lightmapfinalcolour.A = 0.5f;
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", calculateIrradianceBlend__15cRenderStateManRC5tARGB);
#ifdef SKIP_ASM
// EA's names: how bright the ground must be for the irradiance to be all that of the shade, and all that of the light.
static const float IrradianceMinIntensity = 0.1f;
static const float IrradianceMaxIntensity = 0.45f;
static const float IrradianceIntensityPower = 0.60011756f;

float cRenderStateMan::calculateIrradianceBlend(const tARGB& colour)
{
    float intensity = colour.R * 0.299f + colour.G * 0.587f + colour.B * 0.114f;
    if (intensity <= IrradianceMinIntensity) {
        return 0.0f;
    }
    if (intensity >= IrradianceMaxIntensity) {
        return 1.0f;
    }
    float power = IrradianceIntensityPower;
    float t = (intensity - IrradianceMinIntensity) / AbsF(IrradianceMaxIntensity - IrradianceMinIntensity);
    return bracket(0.0f, expf(logf(t) * power), 1.0f);
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_getIrradiance);
#ifdef SKIP_ASM
const cIrradiance* cRenderStateMan::getIrradiance(int index)
{
    return &m_state[index].m_irradiance;
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", resolveIrradianceName__15cRenderStateManR12tWPNameField);
#ifdef SKIP_ASM
void cRenderStateMan::resolveIrradianceName(tWPNameField& namefield)
{
    namefield.m_nameId[0] = cIrradianceDataBase::TheDataBase.GetIDByName(namefield.m_name);
    namefield.m_nameId[1] = tWPNameField::kResolved;
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_Irradiance);
#ifdef SKIP_ASM
const cIrradiance& cRenderStateMan::Irradiance(const tWPNameField& namefield)
{
    if (namefield.m_nameId[1] != tWPNameField::kResolved) {
        if (namefield.m_name[0] == 0) {
            return *cIrradianceDataBase::TheDataBase.Get(cIrradianceDataBase::mDefaultId);
        }
        resolveIrradianceName(const_cast<tWPNameField&>(namefield));
        return *cIrradianceDataBase::TheDataBase.Get(namefield.m_nameId[0]);
    }
    return *cIrradianceDataBase::TheDataBase.Get(namefield.m_nameId[0]);
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_SunPitchOffset);
#ifdef SKIP_ASM
float cRenderStateMan::SunPitchOffset(int i)
{
    return m_state[i].m_query[tRenderState::kQuery_Sun]->m_data->SunPitchOffset();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_SunYawOffset);
#ifdef SKIP_ASM
float cRenderStateMan::SunYawOffset(int i)
{
    return m_state[i].m_query[tRenderState::kQuery_Sun]->m_data->SunYawOffset();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_SunColorR);
#ifdef SKIP_ASM
float cRenderStateMan::SunColorR(int i)
{
    return m_state[i].m_query[tRenderState::kQuery_Sun]->m_data->SunColorR();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_SunColorG);
#ifdef SKIP_ASM
float cRenderStateMan::SunColorG(int i)
{
    return m_state[i].m_query[tRenderState::kQuery_Sun]->m_data->SunColorG();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_SunColorB);
#ifdef SKIP_ASM
float cRenderStateMan::SunColorB(int i)
{
    return m_state[i].m_query[tRenderState::kQuery_Sun]->m_data->SunColorB();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_SunIntensity);
#ifdef SKIP_ASM
float cRenderStateMan::SunIntensity(int i)
{
    return m_state[i].m_query[tRenderState::kQuery_Sun]->m_data->SunIntensity();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_SunType);
#ifdef SKIP_ASM
int cRenderStateMan::SunType(int i)
{
    return m_state[i].m_query[tRenderState::kQuery_Sun]->m_data->SunType();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_LensIntensity);
#ifdef SKIP_ASM
float cRenderStateMan::LensIntensity(int i)
{
    return m_state[i].m_query[tRenderState::kQuery_Sun]->m_data->LensIntensity();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_SunRadius);
#ifdef SKIP_ASM
float cRenderStateMan::SunRadius(int i)
{
    return m_state[i].m_query[tRenderState::kQuery_Sun]->m_data->SunRadius();
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("visualfx/renderstateman", getCustomIrradiance__15cRenderStateMan);
#ifdef SKIP_ASM

const cIrradiance& cRenderStateMan::getCustomIrradiance()
{
    return Irradiance(m_customIrradiance);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_LightIrradiance);
#ifdef SKIP_ASM
const cIrradiance& cRenderStateMan::LightIrradiance(int i)
{
    return Irradiance(LightIrradianceName(i));
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("visualfx/renderstateman", ShadowIrradiance__15cRenderStateMani);
#ifdef SKIP_ASM
const cIrradiance& cRenderStateMan::ShadowIrradiance(int i)
{
    return Irradiance(ShadowIrradianceName(i));
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_TunnelIrradiance);
#ifdef SKIP_ASM
const cIrradiance& cRenderStateMan::TunnelIrradiance(int i)
{
    return Irradiance(TunnelIrradianceName(i));
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", ObjectIrradiance__15cRenderStateMani);
#ifdef SKIP_ASM
const cIrradiance& cRenderStateMan::ObjectIrradiance(int i)
{
    return Irradiance(ObjectIrradianceName(i));
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_DrawDistance);
#ifdef SKIP_ASM
float cRenderStateMan::DrawDistance(int i)
{
    return m_state[i].m_query[tRenderState::kQuery_Camera]->m_data->DrawDistance();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_SkyBoxRotation);
#ifdef SKIP_ASM
float cRenderStateMan::SkyBoxRotation(int i)
{
    return m_state[i].m_query[tRenderState::kQuery_SkyBox]->m_data->SkyBoxRotation();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_SnowIntensity);
#ifdef SKIP_ASM
float cRenderStateMan::SnowIntensity(int i)
{
    if (m_indoor == 0) {
        return m_state[i].m_query[tRenderState::kQuery_Weather]->m_data->SnowIntensity() *
               (1.0f - m_state[i].m_inTunnel);
    }
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_FlakeSize);
#ifdef SKIP_ASM
float cRenderStateMan::FlakeSize(int i)
{
    return m_state[i].m_query[tRenderState::kQuery_Weather]->m_data->FlakeSize();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_WindIntensity);
#ifdef SKIP_ASM
float cRenderStateMan::WindIntensity(int i)
{
    return m_state[i].m_query[tRenderState::kQuery_Weather]->m_data->WindIntensity() * (1.0f - m_state[i].m_inTunnel);
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_WindRotation);
#ifdef SKIP_ASM
float cRenderStateMan::WindRotation(int i)
{
    return m_state[i].m_query[tRenderState::kQuery_Weather]->m_data->WindRotation();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_SnowFlurries);
#ifdef SKIP_ASM
float cRenderStateMan::SnowFlurries(int i)
{
    return m_state[i].m_query[tRenderState::kQuery_Weather]->m_data->SnowFlurries();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_SnowFluffItensity);
#ifdef SKIP_ASM
float cRenderStateMan::SnowFluffItensity(int i)
{
    if (m_indoor == 0) {
        return m_state[i].m_query[tRenderState::kQuery_Weather]->m_data->SnowFluffItensity();
    }
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_SnowFluffWindIntensity);
#ifdef SKIP_ASM
float cRenderStateMan::SnowFluffWindIntensity(int i)
{
    return m_state[i].m_query[tRenderState::kQuery_Weather]->m_data->SnowFluffWindIntensity();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_SnowGravityMultiplier);
#ifdef SKIP_ASM
float cRenderStateMan::SnowGravityMultiplier(int i)
{
    return m_state[i].m_query[tRenderState::kQuery_Weather]->m_data->SnowGravityMultiplier();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", Temperature__15cRenderStateMani);
#ifdef SKIP_ASM
float cRenderStateMan::Temperature(int i)
{
    return m_state[i].m_query[tRenderState::kQuery_Weather]->m_data->Temperature();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_LightningChance);
#ifdef SKIP_ASM
float cRenderStateMan::LightningChance(int i)
{
    return m_state[i].m_query[tRenderState::kQuery_Weather]->m_data->LightningChance();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_SnowFlakeColourA);
#ifdef SKIP_ASM
float cRenderStateMan::SnowFlakeColourA(int i)
{
    return m_state[i].m_query[tRenderState::kQuery_Weather]->m_data->SnowFlakeColourA();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_SnowFlakeColourR);
#ifdef SKIP_ASM
float cRenderStateMan::SnowFlakeColourR(int i)
{
    return m_state[i].m_query[tRenderState::kQuery_Weather]->m_data->SnowFlakeColourR();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_SnowFlakeColourG);
#ifdef SKIP_ASM
float cRenderStateMan::SnowFlakeColourG(int i)
{
    return m_state[i].m_query[tRenderState::kQuery_Weather]->m_data->SnowFlakeColourG();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_SnowFlakeColourB);
#ifdef SKIP_ASM
float cRenderStateMan::SnowFlakeColourB(int i)
{
    return m_state[i].m_query[tRenderState::kQuery_Weather]->m_data->SnowFlakeColourB();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_SnowFluffColourA);
#ifdef SKIP_ASM
float cRenderStateMan::SnowFluffColourA(int i)
{
    return m_state[i].m_query[tRenderState::kQuery_Weather]->m_data->SnowFluffColourA();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_SnowFluffColourR);
#ifdef SKIP_ASM
float cRenderStateMan::SnowFluffColourR(int i)
{
    return m_state[i].m_query[tRenderState::kQuery_Weather]->m_data->SnowFluffColourR();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_SnowFluffColourG);
#ifdef SKIP_ASM
float cRenderStateMan::SnowFluffColourG(int i)
{
    return m_state[i].m_query[tRenderState::kQuery_Weather]->m_data->SnowFluffColourG();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_SnowFluffColourB);
#ifdef SKIP_ASM
float cRenderStateMan::SnowFluffColourB(int i)
{
    return m_state[i].m_query[tRenderState::kQuery_Weather]->m_data->SnowFluffColourB();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_FogDensity);
#ifdef SKIP_ASM
float cRenderStateMan::FogDensity(int i)
{
    return m_state[i].m_query[tRenderState::kQuery_Fog]->m_data->FogDensity();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_FogNear);
#ifdef SKIP_ASM
float cRenderStateMan::FogNear(int i)
{
    return m_state[i].m_query[tRenderState::kQuery_Fog]->m_data->FogNear();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_FogFar);
#ifdef SKIP_ASM
float cRenderStateMan::FogFar(int i)
{
    return m_state[i].m_query[tRenderState::kQuery_Fog]->m_data->FogFar();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_FogColourR);
#ifdef SKIP_ASM
float cRenderStateMan::FogColourR(int i)
{
    return m_state[i].m_query[tRenderState::kQuery_Fog]->m_data->FogColourR();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_FogColourG);
#ifdef SKIP_ASM
float cRenderStateMan::FogColourG(int i)
{
    return m_state[i].m_query[tRenderState::kQuery_Fog]->m_data->FogColourG();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_FogColourB);
#ifdef SKIP_ASM
float cRenderStateMan::FogColourB(int i)
{
    return m_state[i].m_query[tRenderState::kQuery_Fog]->m_data->FogColourB();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_ScreenTintScaleR);
#ifdef SKIP_ASM
float cRenderStateMan::ScreenTintScaleR(int i)
{
    if (m_indoor == 0) {
        tRenderState* renderState = &m_state[i];
        tWPInGameData* stateQuery = renderState->m_query[3]->m_data;
        return stateQuery->ScreenTintScaleR();
    }
    return 1.0f;
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_ScreenTintScaleG);
#ifdef SKIP_ASM
float cRenderStateMan::ScreenTintScaleG(int i)
{
    if (m_indoor == 0) {
        tRenderState* renderState = &m_state[i];
        tWPInGameData* stateQuery = renderState->m_query[3]->m_data;
        return stateQuery->ScreenTintScaleG();
    }
    return 1.0f;
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_ScreenTintScaleB);
#ifdef SKIP_ASM
float cRenderStateMan::ScreenTintScaleB(int i)
{
    if (m_indoor == 0) {
        tRenderState* renderState = &m_state[i];
        tWPInGameData* stateQuery = renderState->m_query[3]->m_data;
        return stateQuery->ScreenTintScaleB();
    }
    return 1.0f;
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_ScreenTintOffsetR);
#ifdef SKIP_ASM
float cRenderStateMan::ScreenTintOffsetR(int i)
{
    if (m_indoor == 0) {
        tRenderState* renderState = &m_state[i];
        tWPInGameData* stateQuery = renderState->m_query[3]->m_data;
        return stateQuery->ScreenTintOffsetR();
    }
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_ScreenTintOffsetG);
#ifdef SKIP_ASM
float cRenderStateMan::ScreenTintOffsetG(int i)
{
    if (m_indoor == 0) {
        tRenderState* renderState = &m_state[i];
        tWPInGameData* stateQuery = renderState->m_query[3]->m_data;
        return stateQuery->ScreenTintOffsetG();
    }
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_ScreenTintOffsetB);
#ifdef SKIP_ASM
float cRenderStateMan::ScreenTintOffsetB(int i)
{
    if (m_indoor == 0) {
        tRenderState* renderState = &m_state[i];
        tWPInGameData* stateQuery = renderState->m_query[3]->m_data;
        return stateQuery->ScreenTintOffsetB();
    }
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_LightGlowCutoff);
#ifdef SKIP_ASM
float cRenderStateMan::LightGlowCutoff(int i)
{
    return m_state[i].m_query[tRenderState::kQuery_LightGlow]->m_data->LightGlowCutoff();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_LightGlowCutoffScale);
#ifdef SKIP_ASM
float cRenderStateMan::LightGlowCutoffScale(int i)
{
    return m_state[i].m_query[tRenderState::kQuery_LightGlow]->m_data->LightGlowCutoffScale();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_LightGlowCopyIntensity);
#ifdef SKIP_ASM
float cRenderStateMan::LightGlowCopyIntensity(int i)
{
    return m_state[i].m_query[tRenderState::kQuery_LightGlow]->m_data->LightGlowCopyIntensity();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_LightGlowSourceIntensity);
#ifdef SKIP_ASM
float cRenderStateMan::LightGlowSourceIntensity(int i)
{
    return m_state[i].m_query[tRenderState::kQuery_LightGlow]->m_data->LightGlowSourceIntensity();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_LightGlowFrameIntensity);
#ifdef SKIP_ASM
float cRenderStateMan::LightGlowFrameIntensity(int i)
{
    return m_state[i].m_query[tRenderState::kQuery_LightGlow]->m_data->LightGlowFrameIntensity();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_LightGlowBlend2);
#ifdef SKIP_ASM
float cRenderStateMan::LightGlowBlend2(int i)
{
    return m_state[i].m_query[tRenderState::kQuery_LightGlow]->m_data->LightGlowBlend2();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_LightGlowBlend3);
#ifdef SKIP_ASM
float cRenderStateMan::LightGlowBlend3(int i)
{
    return m_state[i].m_query[tRenderState::kQuery_LightGlow]->m_data->LightGlowBlend3();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", RimLightIntensityOffset__15cRenderStateMani);
#ifdef SKIP_ASM
float cRenderStateMan::RimLightIntensityOffset(int i)
{
    return m_state[i].m_query[tRenderState::kQuery_Lighting]->m_data->RimLightIntensityOffset();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_AmbientLightIntensityOffset);
#ifdef SKIP_ASM
float cRenderStateMan::AmbientLightIntensityOffset(int i)
{
    return m_state[i].m_query[tRenderState::kQuery_Lighting]->m_data->AmbientLightIntensityOffset();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_SnowSparkleDensity);
#ifdef SKIP_ASM
float cRenderStateMan::SnowSparkleDensity(int i)
{
    return m_state[i].m_query[tRenderState::kQuery_Surface]->m_data->SnowSparkleDensity() *
           (1.0f - m_state[i].m_inTunnel);
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_PlayerWindIntensity);
#ifdef SKIP_ASM
float cRenderStateMan::PlayerWindIntensity(int i)
{
    return m_state[i].m_query[tRenderState::kQuery_Weather]->m_data->PlayerWindIntensity();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_LightIrradianceName);
#ifdef SKIP_ASM
extern int cRenderStateMan_m_customIrradiance;

const tWPNameField& cRenderStateMan::LightIrradianceName(int i)
{
    if (m_hasCustomIrradiance != 0) {
        return m_customIrradiance;
    }
    return m_state[i].m_query[tRenderState::kQuery_Lighting]->m_data->LightIrradianceName();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", ShadowIrradianceName__15cRenderStateMani);
#ifdef SKIP_ASM
const tWPNameField& cRenderStateMan::ShadowIrradianceName(int i)
{
    if (m_hasCustomIrradiance != 0) {
        return m_customIrradiance;
    }
    return m_state[i].m_query[tRenderState::kQuery_Lighting]->m_data->ShadowIrradianceName();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", cRenderStateMan_TunnelIrradianceName);
#ifdef SKIP_ASM
const tWPNameField& cRenderStateMan::TunnelIrradianceName(int i)
{
    if (m_hasCustomIrradiance != 0) {
        return m_customIrradiance;
    }
    return m_state[i].m_query[tRenderState::kQuery_Lighting]->m_data->TunnelIrradianceName();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", ObjectIrradianceName__15cRenderStateMani);
#ifdef SKIP_ASM
const tWPNameField& cRenderStateMan::ObjectIrradianceName(int i)
{
    if (m_hasCustomIrradiance != 0) {
        return m_customIrradiance;
    }
    return m_state[i].m_query[tRenderState::kQuery_Lighting]->m_data->ObjectIrradianceName();
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", writeToReplayFrame__15cRenderStateManP15cReplayFramePtr);
#ifdef SKIP_ASM
void cRenderStateMan::writeToReplayFrame(cReplayFramePtr* frame)
{
    for (int i = 0; i < eRSCamera0; i++) {
        m_state[i].m_query[tRenderState::kQuery_Weather]->m_data->writeToReplayFrame(frame);
        m_state[i].m_query[tRenderState::kQuery_Weather]->m_data->writeToReplayFrame(frame);
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", readFromReplayFrame__15cRenderStateManP15cReplayFramePtr);
#ifdef SKIP_ASM
void cRenderStateMan::readFromReplayFrame(cReplayFramePtr* frame)
{
    for (int i = 0; i < eRSCamera0; i++) {
        m_state[i].m_query[tRenderState::kQuery_Weather]->m_data->readFromReplayFrame(frame);
        m_state[i].m_query[tRenderState::kQuery_Weather]->m_data->readFromReplayFrame(frame);
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", setInNIS__15cRenderStateManb);
#ifdef SKIP_ASM
void cRenderStateMan::setInNIS(bool innis)
{
    m_inNIS = innis;
    cPlants::m_Enable = innis != 0;
}
#endif

//100%
INCLUDE_ASM("visualfx/renderstateman", setCustomIrradiance__15cRenderStateManPCc);
#ifdef SKIP_ASM
// Lights the riders with one set wherever they are, for a scene; 0 ends that.
void cRenderStateMan::setCustomIrradiance(const char* name)
{
    if (name == 0) {
        m_hasCustomIrradiance = 0;
    } else {
        strcpy(m_customIrradiance.m_name, name);
        m_hasCustomIrradiance = 1;
    }
}
#endif
