#ifndef VISUALFX_RENDERSTATEMAN_H
#define VISUALFX_RENDERSTATEMAN_H

// cRenderStateMan: how the place where each rider and each camera is looks: what the world painter says there (fog,
// light, weather ...), and the ground's colour. docs/classes/renderstateman.md says where the names and offsets come
// from.

#include "layout.h"
#include "render/irradiance.h"
#include "worldpainter/worldpainterquery.h"
#include "ui/uithing.h"

struct tWorldPainterQuery;   // worldpainter/worldpainterquery.h (cWorldPainterQuery, 0x18; m_data at 0x0)

struct tARGB;

struct tRenderState {
    // What the queries ask for (names ours, after the regions': worldpainter/regiontypes.h).
    enum eQuery {
        kQuery_Camera = 0, kQuery_Fog = 1, kQuery_LightGlow = 2, kQuery_ScreenTint = 3, kQuery_SkyBox = 4,
        kQuery_Sun = 5, kQuery_Surface = 6, kQuery_Lighting = 7, kQuery_Weather = 8, kNumQueries = 9
    };
    tWorldPainterQuery* m_query[kNumQueries]; // 0x000 by eQuery
    float m_inTunnel;               // 0x024 0 to 1
    tARGB m_colour;                 // 0x028 the ground's
    tARGB m_lightMapColour;         // 0x038 the same without the texture
    char unk_048[0x8];              // 0x048 alignment gap: m_irradiance is 16-byte aligned (lq/sq)
    cIrradiance m_irradiance;       // 0x050

    // Moves both colours towards new ones: by nine tenths a frame, at once, or by a weight.
    void blendToColour(const tARGB& colour, const tARGB& lightMapColour, bool full);
    void blendToColour(const tARGB& colour, const tARGB& lightMapColour, float weight);
};

CHECK_OFFSET(tRenderState, m_query, 0x000);
CHECK_OFFSET(tRenderState, m_inTunnel, 0x024);
CHECK_OFFSET(tRenderState, m_colour, 0x028);
CHECK_OFFSET(tRenderState, m_lightMapColour, 0x038);
CHECK_OFFSET(tRenderState, unk_048, 0x048);
CHECK_OFFSET(tRenderState, m_irradiance, 0x050);
CHECK_SIZE(tRenderState, 0x0F0);

struct tPatchRecord;

struct cReplayFramePtr;
enum eRenderStateQueryId {
    eRSPlayer0 = 0, eRSPlayer1 = 1, eRSPlayer2 = 2, eRSPlayer3 = 3, eRSPlayer4 = 4, eRSPlayer5 = 5, eRSCamera0 = 6,
    eRSCamera1 = 7, kNumRenderStateQueryIds = 8
};

struct cRenderStateMan {
    static void calculatePatchColour(tPatchRecord* patch, float pu, float pv, tARGB& basefinalcolour,
                                     tARGB& lightmapfinalcolour);
    static float calculateIrradianceBlend(const tARGB& colour);
    static void resolveIrradianceName(tWPNameField& namefield);
    // The irradiance set of that name; the name becomes its number the first time.
    static const cIrradiance& Irradiance(const tWPNameField& namefield) __asm__("cRenderStateMan_Irradiance");
    static const cIrradiance& getCustomIrradiance();
    static const cIrradiance& LightIrradiance(int i) __asm__("cRenderStateMan_LightIrradiance");
    static const cIrradiance& ShadowIrradiance(int i);
    static const cIrradiance& TunnelIrradiance(int i) __asm__("cRenderStateMan_TunnelIrradiance");
    static const cIrradiance& ObjectIrradiance(int i);
    static bool isInTunnel(int i) { return m_state[i].m_inTunnel > 0.1f; }
    static void purge();
    static void init();
    static const cIrradiance* getIrradiance(int index) __asm__("cRenderStateMan_getIrradiance");
    static float SunPitchOffset(int i) __asm__("cRenderStateMan_SunPitchOffset");
    static float SunYawOffset(int i) __asm__("cRenderStateMan_SunYawOffset");
    static float SunColorR(int i) __asm__("cRenderStateMan_SunColorR");
    static float SunColorG(int i) __asm__("cRenderStateMan_SunColorG");
    static float SunColorB(int i) __asm__("cRenderStateMan_SunColorB");
    static float SunIntensity(int i) __asm__("cRenderStateMan_SunIntensity");
    static int SunType(int i) __asm__("cRenderStateMan_SunType");
    static float LensIntensity(int i) __asm__("cRenderStateMan_LensIntensity");
    static float SunRadius(int i) __asm__("cRenderStateMan_SunRadius");
    static float DrawDistance(int i) __asm__("cRenderStateMan_DrawDistance");
    static float SkyBoxRotation(int i) __asm__("cRenderStateMan_SkyBoxRotation");
    static float SnowIntensity(int i) __asm__("cRenderStateMan_SnowIntensity");
    static float FlakeSize(int i) __asm__("cRenderStateMan_FlakeSize");
    static float WindIntensity(int i) __asm__("cRenderStateMan_WindIntensity");
    static float WindRotation(int i) __asm__("cRenderStateMan_WindRotation");
    static float SnowFlurries(int i) __asm__("cRenderStateMan_SnowFlurries");
    static float SnowFluffItensity(int i) __asm__("cRenderStateMan_SnowFluffItensity");
    static float SnowFluffWindIntensity(int i) __asm__("cRenderStateMan_SnowFluffWindIntensity");
    static float SnowGravityMultiplier(int i) __asm__("cRenderStateMan_SnowGravityMultiplier");
    static float Temperature(int i);
    static float LightningChance(int i) __asm__("cRenderStateMan_LightningChance");
    static float SnowFlakeColourA(int i) __asm__("cRenderStateMan_SnowFlakeColourA");
    static float SnowFlakeColourR(int i) __asm__("cRenderStateMan_SnowFlakeColourR");
    static float SnowFlakeColourG(int i) __asm__("cRenderStateMan_SnowFlakeColourG");
    static float SnowFlakeColourB(int i) __asm__("cRenderStateMan_SnowFlakeColourB");
    static float SnowFluffColourA(int i) __asm__("cRenderStateMan_SnowFluffColourA");
    static float SnowFluffColourR(int i) __asm__("cRenderStateMan_SnowFluffColourR");
    static float SnowFluffColourG(int i) __asm__("cRenderStateMan_SnowFluffColourG");
    static float SnowFluffColourB(int i) __asm__("cRenderStateMan_SnowFluffColourB");
    static float FogDensity(int i) __asm__("cRenderStateMan_FogDensity");
    static float FogNear(int i) __asm__("cRenderStateMan_FogNear");
    static float FogFar(int i) __asm__("cRenderStateMan_FogFar");
    static float FogColourR(int i) __asm__("cRenderStateMan_FogColourR");
    static float FogColourG(int i) __asm__("cRenderStateMan_FogColourG");
    static float FogColourB(int i) __asm__("cRenderStateMan_FogColourB");
    static float ScreenTintScaleR(int i) __asm__("cRenderStateMan_ScreenTintScaleR");
    static float ScreenTintScaleG(int i) __asm__("cRenderStateMan_ScreenTintScaleG");
    static float ScreenTintScaleB(int i) __asm__("cRenderStateMan_ScreenTintScaleB");
    static float ScreenTintOffsetR(int i) __asm__("cRenderStateMan_ScreenTintOffsetR");
    static float ScreenTintOffsetG(int i) __asm__("cRenderStateMan_ScreenTintOffsetG");
    static float ScreenTintOffsetB(int i) __asm__("cRenderStateMan_ScreenTintOffsetB");
    static float LightGlowCutoff(int i) __asm__("cRenderStateMan_LightGlowCutoff");
    static float LightGlowCutoffScale(int i) __asm__("cRenderStateMan_LightGlowCutoffScale");
    static float LightGlowCopyIntensity(int i) __asm__("cRenderStateMan_LightGlowCopyIntensity");
    static float LightGlowSourceIntensity(int i) __asm__("cRenderStateMan_LightGlowSourceIntensity");
    static float LightGlowFrameIntensity(int i) __asm__("cRenderStateMan_LightGlowFrameIntensity");
    static float LightGlowBlend2(int i) __asm__("cRenderStateMan_LightGlowBlend2");
    static float LightGlowBlend3(int i) __asm__("cRenderStateMan_LightGlowBlend3");
    static float RimLightIntensityOffset(int i);
    static float AmbientLightIntensityOffset(int i) __asm__("cRenderStateMan_AmbientLightIntensityOffset");
    static float SnowSparkleDensity(int i) __asm__("cRenderStateMan_SnowSparkleDensity");
    static float PlayerWindIntensity(int i) __asm__("cRenderStateMan_PlayerWindIntensity");
    static const tWPNameField& LightIrradianceName(int i) __asm__("cRenderStateMan_LightIrradianceName");
    static const tWPNameField& ShadowIrradianceName(int i);
    static const tWPNameField& TunnelIrradianceName(int i) __asm__("cRenderStateMan_TunnelIrradianceName");
    static const tWPNameField& ObjectIrradianceName(int i);
    static void writeToReplayFrame(cReplayFramePtr* frame);
    static void readFromReplayFrame(cReplayFramePtr* frame);
    static void setInNIS(bool innis);
    static void setCustomIrradiance(const char* name);
    // Asks the world for the settings at a place; for a rider also works out the colour of the ground and the light.
    static void update(eRenderStateQueryId i, float x, float y, float z);

    static float m_farPlane __asm__("cRenderStateMan_m_farPlane");
    static bool m_doColourReset __asm__("cRenderStateMan_m_doColourReset");
    static unsigned int m_sectionId __asm__("cRenderStateMan_m_sectionId");
    static float sIrradianceFadeRate __asm__("cRenderStateMan_sIrradianceFadeRate");     // (name ours)
    static int m_hasCustomIrradiance __asm__("cRenderStateMan_m_hasCustomIrradiance");
    static int m_inNIS __asm__("cRenderStateMan_m_inNIS");
    static int m_indoor __asm__("cRenderStateMan_m_indoor");
    static int m_initialized __asm__("cRenderStateMan_m_initialized");
    static tRenderState m_state[kNumRenderStateQueryIds] __asm__("cRenderStateMan_m_state");
    static tWPNameField m_customIrradiance __asm__("cRenderStateMan_m_customIrradiance");
};

#endif /* VISUALFX_RENDERSTATEMAN_H */
