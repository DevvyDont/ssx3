#include "common.h"
#ifdef SKIP_ASM
#pragma implementation "worldpainterquery.h"      // the copies the HEADER_INCLUDE_ASM lines ask for
#endif
#include "bx/memnew.h"
#include "bx/memory.h"
#include "eefpu.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "placementnew.h"
#include "replay/replay.h"
#include "util/cfm_sav.h"
#include "world/world.h"
#include "worldpainter/regiontypes.h"
#include "worldpainter/worldpainterlayer.h"
#include "worldpainter/worldpainterman.h"
#include "worldpainter/worldpaintermanquery.h"
#include "worldpainter/worldpainterquery.h"

// What the courses are painted with: for each kind of setting (tWPInGameData_...) the value at a place, blended as the
// one who asks moves from one region to the next.

// Every setting is there twice in a kind's class: as it is now, and as it last was painted (m_last...). These do the
// same for each of them.
#define DEFAULT_SETTING(name, value) m_##name = m_last##name = value
#define BLEND_SETTING(name)                                                                     \
    m_##name = blendFactor * rhs->m_##name + (1.0f - blendFactor) * m_##name;                   \
    m_last##name = rhs->m_##name
#define BLEND_INT_SETTING(name)                                                                 \
    m_##name = (int)(blendFactor * (float)rhs->m_##name + (1.0f - blendFactor) * (float)m_##name); \
    m_last##name = rhs->m_##name
#define COMPARE_SETTING(name) \
    if (m_##name != rhs->m_##name) return false
#define READ_SETTING(name)                                                                      \
    frame->read((char*)&m_##name, sizeof(m_##name));                                            \
    frame->read((char*)&m_wpTravelDistance, sizeof(m_wpTravelDistance))
#define WRITE_SETTING(name)                                                                     \
    frame->write((const char*)&m_##name, sizeof(m_##name));                                     \
    frame->write((const char*)&m_wpTravelDistance, sizeof(m_wpTravelDistance))

HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", Type__C13tWPInGameData);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", Value__C13tWPInGameData);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", MixPreset__C13tWPInGameData);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", BankID__C13tWPInGameData);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", SpeechID__C13tWPInGameData);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", DrawDistance__C13tWPInGameData);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", FogDensity__C13tWPInGameData);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", FogNear__C13tWPInGameData);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", FogFar__C13tWPInGameData);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", FogColourR__C13tWPInGameData);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", FogColourG__C13tWPInGameData);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", FogColourB__C13tWPInGameData);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", LightGlowCutoff__C13tWPInGameData);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", LightGlowCutoffScale__C13tWPInGameData);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", LightGlowCopyIntensity__C13tWPInGameData);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", LightGlowSourceIntensity__C13tWPInGameData);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", LightGlowFrameIntensity__C13tWPInGameData);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", LightGlowBlend2__C13tWPInGameData);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", LightGlowBlend3__C13tWPInGameData);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", ScreenTintScaleR__C13tWPInGameData);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", ScreenTintScaleG__C13tWPInGameData);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", ScreenTintScaleB__C13tWPInGameData);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", ScreenTintOffsetR__C13tWPInGameData);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", ScreenTintOffsetG__C13tWPInGameData);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", ScreenTintOffsetB__C13tWPInGameData);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", SkyBoxRotation__C13tWPInGameData);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", SunPitchOffset__C13tWPInGameData);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", SunYawOffset__C13tWPInGameData);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", SunColorR__C13tWPInGameData);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", SunColorG__C13tWPInGameData);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", SunColorB__C13tWPInGameData);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", SunIntensity__C13tWPInGameData);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", SunType__C13tWPInGameData);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", LensIntensity__C13tWPInGameData);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", SunRadius__C13tWPInGameData);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", SnowSparkleDensity__C13tWPInGameData);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", LightIrradianceName__C13tWPInGameData);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", ShadowIrradianceName__C13tWPInGameData);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", TunnelIrradianceName__C13tWPInGameData);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", ObjectIrradianceName__C13tWPInGameData);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", AmbientLightIntensityOffset__C13tWPInGameData);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", RimLightIntensityOffset__C13tWPInGameData);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", SnowIntensity__C13tWPInGameData);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", FlakeSize__C13tWPInGameData);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", WindIntensity__C13tWPInGameData);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", WindRotation__C13tWPInGameData);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", PlayerWindIntensity__C13tWPInGameData);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", Temperature__C13tWPInGameData);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", SnowFlurries__C13tWPInGameData);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", SnowGravityMultiplier__C13tWPInGameData);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", SnowFluffItensity__C13tWPInGameData);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", SnowFluffWindIntensity__C13tWPInGameData);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", LightningChance__C13tWPInGameData);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", SnowFlakeColourA__C13tWPInGameData);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", SnowFlakeColourR__C13tWPInGameData);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", SnowFlakeColourG__C13tWPInGameData);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", SnowFlakeColourB__C13tWPInGameData);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", SnowFluffColourA__C13tWPInGameData);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", SnowFluffColourR__C13tWPInGameData);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", SnowFluffColourG__C13tWPInGameData);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", SnowFluffColourB__C13tWPInGameData);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", Level__C13tWPInGameData);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", PointRate__C13tWPInGameData);

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", __26tWPInGameData_MusicTrigger);
#ifdef SKIP_ASM
tWPInGameData_MusicTrigger::tWPInGameData_MusicTrigger()
{
    m_wpTravelDistance = kUnpainted;
    DEFAULT_SETTING(Type, -1);
    DEFAULT_SETTING(Value, -1);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", __17tWPInGameData_Mix);
#ifdef SKIP_ASM
tWPInGameData_Mix::tWPInGameData_Mix()
{
    m_wpTravelDistance = kUnpainted;
    DEFAULT_SETTING(MixPreset, -1);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", __22tWPInGameData_Ambience);
#ifdef SKIP_ASM
tWPInGameData_Ambience::tWPInGameData_Ambience()
{
    m_wpTravelDistance = kUnpainted;
    DEFAULT_SETTING(BankID, -1);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", __20tWPInGameData_Speech);
#ifdef SKIP_ASM
tWPInGameData_Speech::tWPInGameData_Speech()
{
    m_wpTravelDistance = kUnpainted;
    DEFAULT_SETTING(SpeechID, -1);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", __20tWPInGameData_Camera);
#ifdef SKIP_ASM
tWPInGameData_Camera::tWPInGameData_Camera()
{
    m_wpTravelDistance = kUnpainted;
    DEFAULT_SETTING(DrawDistance, 30000.0f);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", __17tWPInGameData_Fog);
#ifdef SKIP_ASM
tWPInGameData_Fog::tWPInGameData_Fog()
{
    m_wpTravelDistance = kUnpainted;
    DEFAULT_SETTING(FogDensity, 0.0f);
    DEFAULT_SETTING(FogNear, 3000.0f);
    DEFAULT_SETTING(FogFar, 30000.0f);
    DEFAULT_SETTING(FogColourR, 0.43f);
    DEFAULT_SETTING(FogColourG, 0.55f);
    DEFAULT_SETTING(FogColourB, 0.71f);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", __23tWPInGameData_LightGlow);
#ifdef SKIP_ASM
tWPInGameData_LightGlow::tWPInGameData_LightGlow()
{
    m_wpTravelDistance = kUnpainted;
    DEFAULT_SETTING(LightGlowCutoff, 1.0f);
    DEFAULT_SETTING(LightGlowCutoffScale, 1.0f);
    DEFAULT_SETTING(LightGlowCopyIntensity, 1.0f);
    DEFAULT_SETTING(LightGlowSourceIntensity, 1.0f);
    DEFAULT_SETTING(LightGlowFrameIntensity, 1.0f);
    DEFAULT_SETTING(LightGlowBlend2, 0.0f);
    DEFAULT_SETTING(LightGlowBlend3, 0.0f);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", __24tWPInGameData_ScreenTint);
#ifdef SKIP_ASM
tWPInGameData_ScreenTint::tWPInGameData_ScreenTint()
{
    m_wpTravelDistance = kUnpainted;
    DEFAULT_SETTING(ScreenTintScaleR, 1.0f);
    DEFAULT_SETTING(ScreenTintScaleG, 1.0f);
    DEFAULT_SETTING(ScreenTintScaleB, 1.0f);
    DEFAULT_SETTING(ScreenTintOffsetR, 0.0f);
    DEFAULT_SETTING(ScreenTintOffsetG, 0.0f);
    DEFAULT_SETTING(ScreenTintOffsetB, 0.0f);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", __20tWPInGameData_SkyBox);
#ifdef SKIP_ASM
tWPInGameData_SkyBox::tWPInGameData_SkyBox()
{
    m_wpTravelDistance = kUnpainted;
    DEFAULT_SETTING(SkyBoxRotation, 0.0f);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", __17tWPInGameData_Sun);
#ifdef SKIP_ASM
tWPInGameData_Sun::tWPInGameData_Sun()
{
    m_wpTravelDistance = kUnpainted;
    DEFAULT_SETTING(SunPitchOffset, 0.0f);
    DEFAULT_SETTING(SunYawOffset, 0.0f);
    DEFAULT_SETTING(SunColorR, 1.0f);
    DEFAULT_SETTING(SunColorG, 1.0f);
    DEFAULT_SETTING(SunColorB, 1.0f);
    DEFAULT_SETTING(SunIntensity, 1.0f);
    DEFAULT_SETTING(SunType, 0);
    DEFAULT_SETTING(LensIntensity, 1.0f);
    DEFAULT_SETTING(SunRadius, 1.0f);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", __21tWPInGameData_Surface);
#ifdef SKIP_ASM
tWPInGameData_Surface::tWPInGameData_Surface()
{
    m_wpTravelDistance = kUnpainted;
    DEFAULT_SETTING(SnowSparkleDensity, 1.0f);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", __22tWPInGameData_Lighting);
#ifdef SKIP_ASM
tWPInGameData_Lighting::tWPInGameData_Lighting()
{
    m_wpTravelDistance = kUnpainted;
    DEFAULT_SETTING(LightIrradianceName, tWPNameField(kNullNameField_worldpainterquery));
    DEFAULT_SETTING(ShadowIrradianceName, tWPNameField(kNullNameField_worldpainterquery));
    DEFAULT_SETTING(TunnelIrradianceName, tWPNameField(kNullNameField_worldpainterquery));
    DEFAULT_SETTING(ObjectIrradianceName, tWPNameField(kNullNameField_worldpainterquery));
    DEFAULT_SETTING(AmbientLightIntensityOffset, 1.0f);
    DEFAULT_SETTING(RimLightIntensityOffset, 0.75f);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", __21tWPInGameData_Weather);
#ifdef SKIP_ASM
tWPInGameData_Weather::tWPInGameData_Weather()
{
    m_wpTravelDistance = kUnpainted;
    DEFAULT_SETTING(SnowIntensity, 0.0f);
    DEFAULT_SETTING(FlakeSize, 6.0f);
    DEFAULT_SETTING(WindIntensity, 0.0f);
    DEFAULT_SETTING(WindRotation, 0.0f);
    DEFAULT_SETTING(PlayerWindIntensity, 0.0f);
    DEFAULT_SETTING(Temperature, 10.0f);
    DEFAULT_SETTING(SnowFlurries, 1.0f);
    DEFAULT_SETTING(SnowGravityMultiplier, 1.0f);
    DEFAULT_SETTING(SnowFluffItensity, 0.0f);
    DEFAULT_SETTING(SnowFluffWindIntensity, 0.0f);
    DEFAULT_SETTING(LightningChance, 0.0f);
    DEFAULT_SETTING(SnowFlakeColourA, 1.0f);
    DEFAULT_SETTING(SnowFlakeColourR, 1.0f);
    DEFAULT_SETTING(SnowFlakeColourG, 1.0f);
    DEFAULT_SETTING(SnowFlakeColourB, 1.0f);
    DEFAULT_SETTING(SnowFluffColourA, 0.06f);
    DEFAULT_SETTING(SnowFluffColourR, 1.0f);
    DEFAULT_SETTING(SnowFluffColourG, 1.0f);
    DEFAULT_SETTING(SnowFluffColourB, 1.0f);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", __20tWPInGameData_Danger);
#ifdef SKIP_ASM
tWPInGameData_Danger::tWPInGameData_Danger()
{
    m_wpTravelDistance = kUnpainted;
    DEFAULT_SETTING(Level, 0);
    DEFAULT_SETTING(PointRate, 0.0f);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", blend__26tWPInGameData_MusicTriggerPC7tWPDataf);
#ifdef SKIP_ASM
void tWPInGameData_MusicTrigger::blend(const tWPData* data, float blendFactor)
{
    const tWPData_MusicTrigger* rhs = (const tWPData_MusicTrigger*)data;
    debugBlend();
    blendFactor = blendFactor * blendFactor;
    BLEND_INT_SETTING(Type);
    BLEND_INT_SETTING(Value);
    debugBlend();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", blend__17tWPInGameData_MixPC7tWPDataf);
#ifdef SKIP_ASM
void tWPInGameData_Mix::blend(const tWPData* data, float blendFactor)
{
    const tWPData_Mix* rhs = (const tWPData_Mix*)data;
    debugBlend();
    blendFactor = blendFactor * blendFactor;
    BLEND_INT_SETTING(MixPreset);
    debugBlend();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", blend__22tWPInGameData_AmbiencePC7tWPDataf);
#ifdef SKIP_ASM
void tWPInGameData_Ambience::blend(const tWPData* data, float blendFactor)
{
    const tWPData_Ambience* rhs = (const tWPData_Ambience*)data;
    debugBlend();
    blendFactor = blendFactor * blendFactor;
    BLEND_INT_SETTING(BankID);
    debugBlend();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", blend__20tWPInGameData_SpeechPC7tWPDataf);
#ifdef SKIP_ASM
void tWPInGameData_Speech::blend(const tWPData* data, float blendFactor)
{
    const tWPData_Speech* rhs = (const tWPData_Speech*)data;
    debugBlend();
    blendFactor = blendFactor * blendFactor;
    BLEND_INT_SETTING(SpeechID);
    debugBlend();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", blend__20tWPInGameData_CameraPC7tWPDataf);
#ifdef SKIP_ASM
void tWPInGameData_Camera::blend(const tWPData* data, float blendFactor)
{
    const tWPData_Camera* rhs = (const tWPData_Camera*)data;
    debugBlend();
    blendFactor = blendFactor * blendFactor;
    BLEND_SETTING(DrawDistance);
    debugBlend();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", blend__17tWPInGameData_FogPC7tWPDataf);
#ifdef SKIP_ASM
void tWPInGameData_Fog::blend(const tWPData* data, float blendFactor)
{
    const tWPData_Fog* rhs = (const tWPData_Fog*)data;
    debugBlend();
    blendFactor = blendFactor * blendFactor;
    BLEND_SETTING(FogDensity);
    BLEND_SETTING(FogNear);
    BLEND_SETTING(FogFar);
    BLEND_SETTING(FogColourR);
    BLEND_SETTING(FogColourG);
    BLEND_SETTING(FogColourB);
    debugBlend();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", blend__23tWPInGameData_LightGlowPC7tWPDataf);
#ifdef SKIP_ASM
void tWPInGameData_LightGlow::blend(const tWPData* data, float blendFactor)
{
    const tWPData_LightGlow* rhs = (const tWPData_LightGlow*)data;
    debugBlend();
    blendFactor = blendFactor * blendFactor;
    BLEND_SETTING(LightGlowCutoff);
    BLEND_SETTING(LightGlowCutoffScale);
    BLEND_SETTING(LightGlowCopyIntensity);
    BLEND_SETTING(LightGlowSourceIntensity);
    BLEND_SETTING(LightGlowFrameIntensity);
    BLEND_SETTING(LightGlowBlend2);
    BLEND_SETTING(LightGlowBlend3);
    debugBlend();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", blend__24tWPInGameData_ScreenTintPC7tWPDataf);
#ifdef SKIP_ASM
void tWPInGameData_ScreenTint::blend(const tWPData* data, float blendFactor)
{
    const tWPData_ScreenTint* rhs = (const tWPData_ScreenTint*)data;
    debugBlend();
    blendFactor = blendFactor * blendFactor;
    BLEND_SETTING(ScreenTintScaleR);
    BLEND_SETTING(ScreenTintScaleG);
    BLEND_SETTING(ScreenTintScaleB);
    BLEND_SETTING(ScreenTintOffsetR);
    BLEND_SETTING(ScreenTintOffsetG);
    BLEND_SETTING(ScreenTintOffsetB);
    debugBlend();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", blend__20tWPInGameData_SkyBoxPC7tWPDataf);
#ifdef SKIP_ASM
void tWPInGameData_SkyBox::blend(const tWPData* data, float blendFactor)
{
    const tWPData_SkyBox* rhs = (const tWPData_SkyBox*)data;
    debugBlend();
    blendFactor = blendFactor * blendFactor;
    BLEND_SETTING(SkyBoxRotation);
    debugBlend();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", blend__17tWPInGameData_SunPC7tWPDataf);
#ifdef SKIP_ASM
void tWPInGameData_Sun::blend(const tWPData* data, float blendFactor)
{
    const tWPData_Sun* rhs = (const tWPData_Sun*)data;
    debugBlend();
    blendFactor = blendFactor * blendFactor;
    BLEND_SETTING(SunPitchOffset);
    BLEND_SETTING(SunYawOffset);
    BLEND_SETTING(SunColorR);
    BLEND_SETTING(SunColorG);
    BLEND_SETTING(SunColorB);
    BLEND_SETTING(SunIntensity);
    BLEND_INT_SETTING(SunType);
    BLEND_SETTING(LensIntensity);
    BLEND_SETTING(SunRadius);
    debugBlend();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", blend__21tWPInGameData_SurfacePC7tWPDataf);
#ifdef SKIP_ASM
void tWPInGameData_Surface::blend(const tWPData* data, float blendFactor)
{
    const tWPData_Surface* rhs = (const tWPData_Surface*)data;
    debugBlend();
    blendFactor = blendFactor * blendFactor;
    BLEND_SETTING(SnowSparkleDensity);
    debugBlend();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", blend__22tWPInGameData_LightingPC7tWPDataf);
#ifdef SKIP_ASM
void tWPInGameData_Lighting::blend(const tWPData* data, float blendFactor)
{
    const tWPData_Lighting* rhs = (const tWPData_Lighting*)data;
    debugBlend();
    blendFactor = blendFactor * blendFactor;
    m_LightIrradianceName = rhs->m_LightIrradianceName;
    m_ShadowIrradianceName = rhs->m_ShadowIrradianceName;
    m_TunnelIrradianceName = rhs->m_TunnelIrradianceName;
    m_ObjectIrradianceName = rhs->m_ObjectIrradianceName;
    BLEND_SETTING(AmbientLightIntensityOffset);
    BLEND_SETTING(RimLightIntensityOffset);
    debugBlend();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", blend__21tWPInGameData_WeatherPC7tWPDataf);
#ifdef SKIP_ASM
// Environment property blend: w^2 blend of all 19 current values toward the
// incoming set, which is then stored as the target.
void tWPInGameData_Weather::blend(const tWPData* data, float blendFactor)
{
    tWPData_Weather* rhs = (tWPData_Weather*)data;
    debugBlend();
    blendFactor = blendFactor * blendFactor;
    m_SnowIntensity = blendFactor * rhs->m_SnowIntensity + (1.0f - blendFactor) * m_SnowIntensity;
    m_lastSnowIntensity = rhs->m_SnowIntensity;
    m_FlakeSize = blendFactor * rhs->m_FlakeSize + (1.0f - blendFactor) * m_FlakeSize;
    m_lastFlakeSize = rhs->m_FlakeSize;
    m_WindIntensity = blendFactor * rhs->m_WindIntensity + (1.0f - blendFactor) * m_WindIntensity;
    m_lastWindIntensity = rhs->m_WindIntensity;
    m_WindRotation = blendFactor * rhs->m_WindRotation + (1.0f - blendFactor) * m_WindRotation;
    m_lastWindRotation = rhs->m_WindRotation;
    m_PlayerWindIntensity = blendFactor * rhs->m_PlayerWindIntensity + (1.0f - blendFactor) * m_PlayerWindIntensity;
    m_lastPlayerWindIntensity = rhs->m_PlayerWindIntensity;
    m_Temperature = blendFactor * rhs->m_Temperature + (1.0f - blendFactor) * m_Temperature;
    m_lastTemperature = rhs->m_Temperature;
    m_SnowFlurries = blendFactor * rhs->m_SnowFlurries + (1.0f - blendFactor) * m_SnowFlurries;
    m_lastSnowFlurries = rhs->m_SnowFlurries;
    m_SnowGravityMultiplier = blendFactor * rhs->m_SnowGravityMultiplier +
            (1.0f - blendFactor) * m_SnowGravityMultiplier;
    m_lastSnowGravityMultiplier = rhs->m_SnowGravityMultiplier;
    m_SnowFluffItensity = blendFactor * rhs->m_SnowFluffItensity + (1.0f - blendFactor) * m_SnowFluffItensity;
    m_lastSnowFluffItensity = rhs->m_SnowFluffItensity;
    m_SnowFluffWindIntensity = blendFactor * rhs->m_SnowFluffWindIntensity +
            (1.0f - blendFactor) * m_SnowFluffWindIntensity;
    m_lastSnowFluffWindIntensity = rhs->m_SnowFluffWindIntensity;
    m_LightningChance = blendFactor * rhs->m_LightningChance + (1.0f - blendFactor) * m_LightningChance;
    m_lastLightningChance = rhs->m_LightningChance;
    m_SnowFlakeColourA = blendFactor * rhs->m_SnowFlakeColourA + (1.0f - blendFactor) * m_SnowFlakeColourA;
    m_lastSnowFlakeColourA = rhs->m_SnowFlakeColourA;
    m_SnowFlakeColourR = blendFactor * rhs->m_SnowFlakeColourR + (1.0f - blendFactor) * m_SnowFlakeColourR;
    m_lastSnowFlakeColourR = rhs->m_SnowFlakeColourR;
    m_SnowFlakeColourG = blendFactor * rhs->m_SnowFlakeColourG + (1.0f - blendFactor) * m_SnowFlakeColourG;
    m_lastSnowFlakeColourG = rhs->m_SnowFlakeColourG;
    m_SnowFlakeColourB = blendFactor * rhs->m_SnowFlakeColourB + (1.0f - blendFactor) * m_SnowFlakeColourB;
    m_lastSnowFlakeColourB = rhs->m_SnowFlakeColourB;
    m_SnowFluffColourA = blendFactor * rhs->m_SnowFluffColourA + (1.0f - blendFactor) * m_SnowFluffColourA;
    m_lastSnowFluffColourA = rhs->m_SnowFluffColourA;
    m_SnowFluffColourR = blendFactor * rhs->m_SnowFluffColourR + (1.0f - blendFactor) * m_SnowFluffColourR;
    m_lastSnowFluffColourR = rhs->m_SnowFluffColourR;
    m_SnowFluffColourG = blendFactor * rhs->m_SnowFluffColourG + (1.0f - blendFactor) * m_SnowFluffColourG;
    m_lastSnowFluffColourG = rhs->m_SnowFluffColourG;
    m_SnowFluffColourB = blendFactor * rhs->m_SnowFluffColourB + (1.0f - blendFactor) * m_SnowFluffColourB;
    m_lastSnowFluffColourB = rhs->m_SnowFluffColourB;
    debugBlend();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", blend__20tWPInGameData_DangerPC7tWPDataf);
#ifdef SKIP_ASM
void tWPInGameData_Danger::blend(const tWPData* data, float blendFactor)
{
    const tWPData_Danger* rhs = (const tWPData_Danger*)data;
    debugBlend();
    blendFactor = blendFactor * blendFactor;
    BLEND_INT_SETTING(Level);
    BLEND_SETTING(PointRate);
    debugBlend();
}
#endif

// For debugging the blending: empty in the released game.
void tWPInGameData_MusicTrigger::debugBlend() {}
void tWPInGameData_Ambience::debugBlend() {}
void tWPInGameData_Camera::debugBlend() {}
void tWPInGameData_Danger::debugBlend() {}
void tWPInGameData_Fog::debugBlend() {}
void tWPInGameData_LightGlow::debugBlend() {}
void tWPInGameData_Lighting::debugBlend() {}
void tWPInGameData_Mix::debugBlend() {}
void tWPInGameData_ScreenTint::debugBlend() {}
void tWPInGameData_SkyBox::debugBlend() {}
void tWPInGameData_Speech::debugBlend() {}
void tWPInGameData_Sun::debugBlend() {}
void tWPInGameData_Surface::debugBlend() {}
void tWPInGameData_Weather::debugBlend() {}

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", isEqual__26tWPInGameData_MusicTriggerPC7tWPData);
#ifdef SKIP_ASM
bool tWPInGameData_MusicTrigger::isEqual(const tWPData* data)
{
    const tWPData_MusicTrigger* rhs = (const tWPData_MusicTrigger*)data;
    COMPARE_SETTING(Type);
    return m_Value == rhs->m_Value;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", isEqual__17tWPInGameData_MixPC7tWPData);
#ifdef SKIP_ASM
bool tWPInGameData_Mix::isEqual(const tWPData* data)
{
    const tWPData_Mix* rhs = (const tWPData_Mix*)data;
    return m_MixPreset == rhs->m_MixPreset;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", isEqual__22tWPInGameData_AmbiencePC7tWPData);
#ifdef SKIP_ASM
bool tWPInGameData_Ambience::isEqual(const tWPData* data)
{
    const tWPData_Ambience* rhs = (const tWPData_Ambience*)data;
    return m_BankID == rhs->m_BankID;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", isEqual__20tWPInGameData_SpeechPC7tWPData);
#ifdef SKIP_ASM
bool tWPInGameData_Speech::isEqual(const tWPData* data)
{
    const tWPData_Speech* rhs = (const tWPData_Speech*)data;
    return m_SpeechID == rhs->m_SpeechID;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", isEqual__20tWPInGameData_CameraPC7tWPData);
#ifdef SKIP_ASM
bool tWPInGameData_Camera::isEqual(const tWPData* data)
{
    const tWPData_Camera* rhs = (const tWPData_Camera*)data;
    COMPARE_SETTING(DrawDistance);
    return true;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", isEqual__17tWPInGameData_FogPC7tWPData);
#ifdef SKIP_ASM
bool tWPInGameData_Fog::isEqual(const tWPData* data)
{
    const tWPData_Fog* rhs = (const tWPData_Fog*)data;
    COMPARE_SETTING(FogDensity);
    COMPARE_SETTING(FogNear);
    COMPARE_SETTING(FogFar);
    COMPARE_SETTING(FogColourR);
    COMPARE_SETTING(FogColourG);
    COMPARE_SETTING(FogColourB);
    return true;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", isEqual__23tWPInGameData_LightGlowPC7tWPData);
#ifdef SKIP_ASM
bool tWPInGameData_LightGlow::isEqual(const tWPData* data)
{
    const tWPData_LightGlow* rhs = (const tWPData_LightGlow*)data;
    COMPARE_SETTING(LightGlowCutoff);
    COMPARE_SETTING(LightGlowCutoffScale);
    COMPARE_SETTING(LightGlowCopyIntensity);
    COMPARE_SETTING(LightGlowSourceIntensity);
    COMPARE_SETTING(LightGlowFrameIntensity);
    COMPARE_SETTING(LightGlowBlend2);
    COMPARE_SETTING(LightGlowBlend3);
    return true;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", isEqual__24tWPInGameData_ScreenTintPC7tWPData);
#ifdef SKIP_ASM
bool tWPInGameData_ScreenTint::isEqual(const tWPData* data)
{
    const tWPData_ScreenTint* rhs = (const tWPData_ScreenTint*)data;
    COMPARE_SETTING(ScreenTintScaleR);
    COMPARE_SETTING(ScreenTintScaleG);
    COMPARE_SETTING(ScreenTintScaleB);
    COMPARE_SETTING(ScreenTintOffsetR);
    COMPARE_SETTING(ScreenTintOffsetG);
    COMPARE_SETTING(ScreenTintOffsetB);
    return true;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", isEqual__20tWPInGameData_SkyBoxPC7tWPData);
#ifdef SKIP_ASM
bool tWPInGameData_SkyBox::isEqual(const tWPData* data)
{
    const tWPData_SkyBox* rhs = (const tWPData_SkyBox*)data;
    COMPARE_SETTING(SkyBoxRotation);
    return true;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", isEqual__17tWPInGameData_SunPC7tWPData);
#ifdef SKIP_ASM
bool tWPInGameData_Sun::isEqual(const tWPData* data)
{
    const tWPData_Sun* rhs = (const tWPData_Sun*)data;
    COMPARE_SETTING(SunPitchOffset);
    COMPARE_SETTING(SunYawOffset);
    COMPARE_SETTING(SunColorR);
    COMPARE_SETTING(SunColorG);
    COMPARE_SETTING(SunColorB);
    COMPARE_SETTING(SunIntensity);
    COMPARE_SETTING(SunType);
    COMPARE_SETTING(LensIntensity);
    COMPARE_SETTING(SunRadius);
    return true;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", isEqual__21tWPInGameData_SurfacePC7tWPData);
#ifdef SKIP_ASM
bool tWPInGameData_Surface::isEqual(const tWPData* data)
{
    const tWPData_Surface* rhs = (const tWPData_Surface*)data;
    COMPARE_SETTING(SnowSparkleDensity);
    return true;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", isEqual__22tWPInGameData_LightingPC7tWPData);
#ifdef SKIP_ASM
bool tWPInGameData_Lighting::isEqual(const tWPData* data)
{
    const tWPData_Lighting* rhs = (const tWPData_Lighting*)data;
    if (m_LightIrradianceName != rhs->m_LightIrradianceName) return false;
    if (m_ShadowIrradianceName != rhs->m_ShadowIrradianceName) return false;
    if (m_TunnelIrradianceName != rhs->m_TunnelIrradianceName) return false;
    if (m_ObjectIrradianceName != rhs->m_ObjectIrradianceName) return false;
    if (m_AmbientLightIntensityOffset != rhs->m_AmbientLightIntensityOffset) return false;
    if (m_RimLightIntensityOffset != rhs->m_RimLightIntensityOffset) return false;
    return true;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", isEqual__21tWPInGameData_WeatherPC7tWPData);
#ifdef SKIP_ASM
// Environment property compare: all 19 current values against the incoming set.
bool tWPInGameData_Weather::isEqual(const tWPData* data)
{
    tWPData_Weather* rhs = (tWPData_Weather*)data;
    if ((m_SnowIntensity) != (rhs->m_SnowIntensity)) {
        return false;
    }
    if ((m_FlakeSize) != (rhs->m_FlakeSize)) {
        return false;
    }
    if ((m_WindIntensity) != (rhs->m_WindIntensity)) {
        return false;
    }
    if ((m_WindRotation) != (rhs->m_WindRotation)) {
        return false;
    }
    if ((m_PlayerWindIntensity) != (rhs->m_PlayerWindIntensity)) {
        return false;
    }
    if ((m_Temperature) != (rhs->m_Temperature)) {
        return false;
    }
    if ((m_SnowFlurries) != (rhs->m_SnowFlurries)) {
        return false;
    }
    if ((m_SnowGravityMultiplier) != (rhs->m_SnowGravityMultiplier)) {
        return false;
    }
    if ((m_SnowFluffItensity) != (rhs->m_SnowFluffItensity)) {
        return false;
    }
    if ((m_SnowFluffWindIntensity) != (rhs->m_SnowFluffWindIntensity)) {
        return false;
    }
    if ((m_LightningChance) != (rhs->m_LightningChance)) {
        return false;
    }
    if ((m_SnowFlakeColourA) != (rhs->m_SnowFlakeColourA)) {
        return false;
    }
    if ((m_SnowFlakeColourR) != (rhs->m_SnowFlakeColourR)) {
        return false;
    }
    if ((m_SnowFlakeColourG) != (rhs->m_SnowFlakeColourG)) {
        return false;
    }
    if ((m_SnowFlakeColourB) != (rhs->m_SnowFlakeColourB)) {
        return false;
    }
    if ((m_SnowFluffColourA) != (rhs->m_SnowFluffColourA)) {
        return false;
    }
    if ((m_SnowFluffColourR) != (rhs->m_SnowFluffColourR)) {
        return false;
    }
    if ((m_SnowFluffColourG) != (rhs->m_SnowFluffColourG)) {
        return false;
    }
    if ((m_SnowFluffColourB) != (rhs->m_SnowFluffColourB)) {
        return false;
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", isEqual__20tWPInGameData_DangerPC7tWPData);
#ifdef SKIP_ASM
bool tWPInGameData_Danger::isEqual(const tWPData* data)
{
    const tWPData_Danger* rhs = (const tWPData_Danger*)data;
    COMPARE_SETTING(Level);
    COMPARE_SETTING(PointRate);
    return true;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", setDefaults__26tWPInGameData_MusicTrigger);
#ifdef SKIP_ASM
void tWPInGameData_MusicTrigger::setDefaults()
{
    m_wpTravelDistance = 0.0f;
    m_Type = -1;
    m_Value = -1;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", setDefaults__17tWPInGameData_Mix);
#ifdef SKIP_ASM
void tWPInGameData_Mix::setDefaults()
{
    m_wpTravelDistance = 0.0f;
    m_MixPreset = -1;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", setDefaults__22tWPInGameData_Ambience);
#ifdef SKIP_ASM
void tWPInGameData_Ambience::setDefaults()
{
    m_wpTravelDistance = 0.0f;
    m_BankID = -1;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", setDefaults__20tWPInGameData_Speech);
#ifdef SKIP_ASM
void tWPInGameData_Speech::setDefaults()
{
    m_wpTravelDistance = 0.0f;
    m_SpeechID = -1;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", setDefaults__20tWPInGameData_Camera);
#ifdef SKIP_ASM
void tWPInGameData_Camera::setDefaults()
{
    m_wpTravelDistance = 0.0f;
    m_DrawDistance = 30000.0f;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", setDefaults__17tWPInGameData_Fog);
#ifdef SKIP_ASM
void tWPInGameData_Fog::setDefaults()
{
    m_FogNear = 3000.0f;
    m_FogFar = 30000.0f;
    m_FogColourR = 0.43f;
    m_FogColourG = 0.55f;
    m_FogColourB = 0.71f;
    m_FogDensity = 0.0f;
    m_wpTravelDistance = 0.0f;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", setDefaults__23tWPInGameData_LightGlow);
#ifdef SKIP_ASM
void tWPInGameData_LightGlow::setDefaults()
{
    m_LightGlowCutoff = 1.0f;
    m_LightGlowCutoffScale = 1.0f;
    m_LightGlowCopyIntensity = 1.0f;
    m_LightGlowSourceIntensity = 1.0f;
    m_LightGlowFrameIntensity = 1.0f;
    m_LightGlowBlend2 = 0.0f;
    m_LightGlowBlend3 = 0.0f;
    m_wpTravelDistance = 0.0f;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", setDefaults__24tWPInGameData_ScreenTint);
#ifdef SKIP_ASM
void tWPInGameData_ScreenTint::setDefaults()
{
    m_ScreenTintScaleR = 1.0f;
    m_ScreenTintScaleG = 1.0f;
    m_ScreenTintScaleB = 1.0f;
    m_ScreenTintOffsetR = 0.0f;
    m_ScreenTintOffsetG = 0.0f;
    m_ScreenTintOffsetB = 0.0f;
    m_wpTravelDistance = 0.0f;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", setDefaults__20tWPInGameData_SkyBox);
#ifdef SKIP_ASM
void tWPInGameData_SkyBox::setDefaults()
{
    m_SkyBoxRotation = 0.0f;
    m_wpTravelDistance = 0.0f;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", setDefaults__17tWPInGameData_Sun);
#ifdef SKIP_ASM
void tWPInGameData_Sun::setDefaults()
{
    m_SunPitchOffset = 0.0f;
    m_SunYawOffset = 0.0f;
    m_SunColorR = 1.0f;
    m_SunColorG = 1.0f;
    m_SunColorB = 1.0f;
    m_SunIntensity = 1.0f;
    m_SunType = 0;
    m_LensIntensity = 1.0f;
    m_SunRadius = 1.0f;
    m_wpTravelDistance = 0.0f;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", setDefaults__21tWPInGameData_Surface);
#ifdef SKIP_ASM
void tWPInGameData_Surface::setDefaults()
{
    m_wpTravelDistance = 0.0f;
    m_SnowSparkleDensity = 1.0f;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", setDefaults__22tWPInGameData_Lighting);
#ifdef SKIP_ASM
void tWPInGameData_Lighting::setDefaults()
{
    m_LightIrradianceName = kNullNameField_worldpainterquery;
    m_ShadowIrradianceName = kNullNameField_worldpainterquery;
    m_TunnelIrradianceName = kNullNameField_worldpainterquery;
    m_ObjectIrradianceName = kNullNameField_worldpainterquery;
    m_AmbientLightIntensityOffset = 1.0f;
    m_RimLightIntensityOffset = 0.75f;
    m_wpTravelDistance = 0.0f;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", setDefaults__21tWPInGameData_Weather);
#ifdef SKIP_ASM
void tWPInGameData_Weather::setDefaults()
{
    m_SnowIntensity = 0.0f;
    m_FlakeSize = 6.0f;
    m_WindIntensity = 0.0f;
    m_WindRotation = 0.0f;
    m_PlayerWindIntensity = 0.0f;
    m_Temperature = 10.0f;
    m_SnowFlurries = 1.0f;
    m_SnowGravityMultiplier = 1.0f;
    m_SnowFluffItensity = 0.0f;
    m_SnowFluffWindIntensity = 0.0f;
    m_LightningChance = 0.0f;
    m_SnowFlakeColourA = 1.0f;
    m_SnowFlakeColourR = 1.0f;
    m_SnowFlakeColourG = 1.0f;
    m_SnowFlakeColourB = 1.0f;
    m_SnowFluffColourA = 0.06f;
    m_SnowFluffColourR = 1.0f;
    m_SnowFluffColourG = 1.0f;
    m_SnowFluffColourB = 1.0f;
    m_wpTravelDistance = 0.0f;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", setDefaults__20tWPInGameData_Danger);
#ifdef SKIP_ASM
void tWPInGameData_Danger::setDefaults()
{
    m_Level = 0;
    m_PointRate = 0.0f;
    m_wpTravelDistance = 0.0f;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", readFromReplayFrame__26tWPInGameData_MusicTriggerP15cReplayFramePtr);
#ifdef SKIP_ASM
void tWPInGameData_MusicTrigger::readFromReplayFrame(cReplayFramePtr* frame)
{
    READ_SETTING(Type);
    READ_SETTING(Value);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", readFromReplayFrame__17tWPInGameData_MixP15cReplayFramePtr);
#ifdef SKIP_ASM
void tWPInGameData_Mix::readFromReplayFrame(cReplayFramePtr* frame)
{
    READ_SETTING(MixPreset);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", readFromReplayFrame__22tWPInGameData_AmbienceP15cReplayFramePtr);
#ifdef SKIP_ASM
void tWPInGameData_Ambience::readFromReplayFrame(cReplayFramePtr* frame)
{
    READ_SETTING(BankID);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", readFromReplayFrame__20tWPInGameData_SpeechP15cReplayFramePtr);
#ifdef SKIP_ASM
void tWPInGameData_Speech::readFromReplayFrame(cReplayFramePtr* frame)
{
    READ_SETTING(SpeechID);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", readFromReplayFrame__20tWPInGameData_CameraP15cReplayFramePtr);
#ifdef SKIP_ASM
void tWPInGameData_Camera::readFromReplayFrame(cReplayFramePtr* frame)
{
    READ_SETTING(DrawDistance);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", readFromReplayFrame__17tWPInGameData_FogP15cReplayFramePtr);
#ifdef SKIP_ASM
void tWPInGameData_Fog::readFromReplayFrame(cReplayFramePtr* frame)
{
    READ_SETTING(FogDensity);
    READ_SETTING(FogNear);
    READ_SETTING(FogFar);
    READ_SETTING(FogColourR);
    READ_SETTING(FogColourG);
    READ_SETTING(FogColourB);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", readFromReplayFrame__23tWPInGameData_LightGlowP15cReplayFramePtr);
#ifdef SKIP_ASM
void tWPInGameData_LightGlow::readFromReplayFrame(cReplayFramePtr* frame)
{
    READ_SETTING(LightGlowCutoff);
    READ_SETTING(LightGlowCutoffScale);
    READ_SETTING(LightGlowCopyIntensity);
    READ_SETTING(LightGlowSourceIntensity);
    READ_SETTING(LightGlowFrameIntensity);
    READ_SETTING(LightGlowBlend2);
    READ_SETTING(LightGlowBlend3);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", readFromReplayFrame__24tWPInGameData_ScreenTintP15cReplayFramePtr);
#ifdef SKIP_ASM
void tWPInGameData_ScreenTint::readFromReplayFrame(cReplayFramePtr* frame)
{
    READ_SETTING(ScreenTintScaleR);
    READ_SETTING(ScreenTintScaleG);
    READ_SETTING(ScreenTintScaleB);
    READ_SETTING(ScreenTintOffsetR);
    READ_SETTING(ScreenTintOffsetG);
    READ_SETTING(ScreenTintOffsetB);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", readFromReplayFrame__20tWPInGameData_SkyBoxP15cReplayFramePtr);
#ifdef SKIP_ASM
void tWPInGameData_SkyBox::readFromReplayFrame(cReplayFramePtr* frame)
{
    READ_SETTING(SkyBoxRotation);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", readFromReplayFrame__17tWPInGameData_SunP15cReplayFramePtr);
#ifdef SKIP_ASM
void tWPInGameData_Sun::readFromReplayFrame(cReplayFramePtr* frame)
{
    READ_SETTING(SunPitchOffset);
    READ_SETTING(SunYawOffset);
    READ_SETTING(SunColorR);
    READ_SETTING(SunColorG);
    READ_SETTING(SunColorB);
    READ_SETTING(SunIntensity);
    READ_SETTING(SunType);
    READ_SETTING(LensIntensity);
    READ_SETTING(SunRadius);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", readFromReplayFrame__21tWPInGameData_SurfaceP15cReplayFramePtr);
#ifdef SKIP_ASM
void tWPInGameData_Surface::readFromReplayFrame(cReplayFramePtr* frame)
{
    READ_SETTING(SnowSparkleDensity);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", readFromReplayFrame__22tWPInGameData_LightingP15cReplayFramePtr);
#ifdef SKIP_ASM
void tWPInGameData_Lighting::readFromReplayFrame(cReplayFramePtr* frame)
{
    READ_SETTING(LightIrradianceName);
    READ_SETTING(ShadowIrradianceName);
    READ_SETTING(TunnelIrradianceName);
    READ_SETTING(ObjectIrradianceName);
    READ_SETTING(AmbientLightIntensityOffset);
    READ_SETTING(RimLightIntensityOffset);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", readFromReplayFrame__21tWPInGameData_WeatherP15cReplayFramePtr);
#ifdef SKIP_ASM
void tWPInGameData_Weather::readFromReplayFrame(cReplayFramePtr* frame)
{
    READ_SETTING(SnowIntensity);
    READ_SETTING(FlakeSize);
    READ_SETTING(WindIntensity);
    READ_SETTING(WindRotation);
    READ_SETTING(PlayerWindIntensity);
    READ_SETTING(Temperature);
    READ_SETTING(SnowFlurries);
    READ_SETTING(SnowGravityMultiplier);
    READ_SETTING(SnowFluffItensity);
    READ_SETTING(SnowFluffWindIntensity);
    READ_SETTING(LightningChance);
    READ_SETTING(SnowFlakeColourA);
    READ_SETTING(SnowFlakeColourR);
    READ_SETTING(SnowFlakeColourG);
    READ_SETTING(SnowFlakeColourB);
    READ_SETTING(SnowFluffColourA);
    READ_SETTING(SnowFluffColourR);
    READ_SETTING(SnowFluffColourG);
    READ_SETTING(SnowFluffColourB);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", readFromReplayFrame__20tWPInGameData_DangerP15cReplayFramePtr);
#ifdef SKIP_ASM
void tWPInGameData_Danger::readFromReplayFrame(cReplayFramePtr* frame)
{
    READ_SETTING(Level);
    READ_SETTING(PointRate);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", writeToReplayFrame__C26tWPInGameData_MusicTriggerP15cReplayFramePtr);
#ifdef SKIP_ASM
void tWPInGameData_MusicTrigger::writeToReplayFrame(cReplayFramePtr* frame) const
{
    WRITE_SETTING(Type);
    WRITE_SETTING(Value);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", writeToReplayFrame__C17tWPInGameData_MixP15cReplayFramePtr);
#ifdef SKIP_ASM
void tWPInGameData_Mix::writeToReplayFrame(cReplayFramePtr* frame) const
{
    WRITE_SETTING(MixPreset);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", writeToReplayFrame__C22tWPInGameData_AmbienceP15cReplayFramePtr);
#ifdef SKIP_ASM
void tWPInGameData_Ambience::writeToReplayFrame(cReplayFramePtr* frame) const
{
    WRITE_SETTING(BankID);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", writeToReplayFrame__C20tWPInGameData_SpeechP15cReplayFramePtr);
#ifdef SKIP_ASM
void tWPInGameData_Speech::writeToReplayFrame(cReplayFramePtr* frame) const
{
    WRITE_SETTING(SpeechID);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", writeToReplayFrame__C20tWPInGameData_CameraP15cReplayFramePtr);
#ifdef SKIP_ASM
void tWPInGameData_Camera::writeToReplayFrame(cReplayFramePtr* frame) const
{
    WRITE_SETTING(DrawDistance);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", writeToReplayFrame__C17tWPInGameData_FogP15cReplayFramePtr);
#ifdef SKIP_ASM
void tWPInGameData_Fog::writeToReplayFrame(cReplayFramePtr* frame) const
{
    WRITE_SETTING(FogDensity);
    WRITE_SETTING(FogNear);
    WRITE_SETTING(FogFar);
    WRITE_SETTING(FogColourR);
    WRITE_SETTING(FogColourG);
    WRITE_SETTING(FogColourB);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", writeToReplayFrame__C23tWPInGameData_LightGlowP15cReplayFramePtr);
#ifdef SKIP_ASM
void tWPInGameData_LightGlow::writeToReplayFrame(cReplayFramePtr* frame) const
{
    WRITE_SETTING(LightGlowCutoff);
    WRITE_SETTING(LightGlowCutoffScale);
    WRITE_SETTING(LightGlowCopyIntensity);
    WRITE_SETTING(LightGlowSourceIntensity);
    WRITE_SETTING(LightGlowFrameIntensity);
    WRITE_SETTING(LightGlowBlend2);
    WRITE_SETTING(LightGlowBlend3);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", writeToReplayFrame__C24tWPInGameData_ScreenTintP15cReplayFramePtr);
#ifdef SKIP_ASM
void tWPInGameData_ScreenTint::writeToReplayFrame(cReplayFramePtr* frame) const
{
    WRITE_SETTING(ScreenTintScaleR);
    WRITE_SETTING(ScreenTintScaleG);
    WRITE_SETTING(ScreenTintScaleB);
    WRITE_SETTING(ScreenTintOffsetR);
    WRITE_SETTING(ScreenTintOffsetG);
    WRITE_SETTING(ScreenTintOffsetB);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", writeToReplayFrame__C20tWPInGameData_SkyBoxP15cReplayFramePtr);
#ifdef SKIP_ASM
void tWPInGameData_SkyBox::writeToReplayFrame(cReplayFramePtr* frame) const
{
    WRITE_SETTING(SkyBoxRotation);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", writeToReplayFrame__C17tWPInGameData_SunP15cReplayFramePtr);
#ifdef SKIP_ASM
void tWPInGameData_Sun::writeToReplayFrame(cReplayFramePtr* frame) const
{
    WRITE_SETTING(SunPitchOffset);
    WRITE_SETTING(SunYawOffset);
    WRITE_SETTING(SunColorR);
    WRITE_SETTING(SunColorG);
    WRITE_SETTING(SunColorB);
    WRITE_SETTING(SunIntensity);
    WRITE_SETTING(SunType);
    WRITE_SETTING(LensIntensity);
    WRITE_SETTING(SunRadius);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", writeToReplayFrame__C21tWPInGameData_SurfaceP15cReplayFramePtr);
#ifdef SKIP_ASM
void tWPInGameData_Surface::writeToReplayFrame(cReplayFramePtr* frame) const
{
    WRITE_SETTING(SnowSparkleDensity);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", writeToReplayFrame__C22tWPInGameData_LightingP15cReplayFramePtr);
#ifdef SKIP_ASM
void tWPInGameData_Lighting::writeToReplayFrame(cReplayFramePtr* frame) const
{
    WRITE_SETTING(LightIrradianceName);
    WRITE_SETTING(ShadowIrradianceName);
    WRITE_SETTING(TunnelIrradianceName);
    WRITE_SETTING(ObjectIrradianceName);
    WRITE_SETTING(AmbientLightIntensityOffset);
    WRITE_SETTING(RimLightIntensityOffset);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", writeToReplayFrame__C21tWPInGameData_WeatherP15cReplayFramePtr);
#ifdef SKIP_ASM
void tWPInGameData_Weather::writeToReplayFrame(cReplayFramePtr* frame) const
{
    WRITE_SETTING(SnowIntensity);
    WRITE_SETTING(FlakeSize);
    WRITE_SETTING(WindIntensity);
    WRITE_SETTING(WindRotation);
    WRITE_SETTING(PlayerWindIntensity);
    WRITE_SETTING(Temperature);
    WRITE_SETTING(SnowFlurries);
    WRITE_SETTING(SnowGravityMultiplier);
    WRITE_SETTING(SnowFluffItensity);
    WRITE_SETTING(SnowFluffWindIntensity);
    WRITE_SETTING(LightningChance);
    WRITE_SETTING(SnowFlakeColourA);
    WRITE_SETTING(SnowFlakeColourR);
    WRITE_SETTING(SnowFlakeColourG);
    WRITE_SETTING(SnowFlakeColourB);
    WRITE_SETTING(SnowFluffColourA);
    WRITE_SETTING(SnowFluffColourR);
    WRITE_SETTING(SnowFluffColourG);
    WRITE_SETTING(SnowFluffColourB);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", writeToReplayFrame__C20tWPInGameData_DangerP15cReplayFramePtr);
#ifdef SKIP_ASM
void tWPInGameData_Danger::writeToReplayFrame(cReplayFramePtr* frame) const
{
    WRITE_SETTING(Level);
    WRITE_SETTING(PointRate);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", reset__18cWorldPainterQuery);
#ifdef SKIP_ASM
void cWorldPainterQuery::reset()
{
    for (cWorldPainterQuery* query = cWorldPainterQuery::m_queryListStart; query != 0; query = query->m_next) {
        query->m_data->m_wpTravelDistance = kUnpainted;
    }
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", reset__16cWorldPainterMan);
#ifdef SKIP_ASM
void cWorldPainterMan::reset()
{
    cWorldPainterQuery::reset();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", __18cWorldPainterQueryG23tWorldPainterRegionType);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// PORT: cMemMan_alloc is the game's tagged operator new(size, tag, flags, d); bound by asm label.

cWorldPainterQuery::cWorldPainterQuery(tWorldPainterRegionType type) : m_regionType(type.m_layer, type.m_id)
{
    m_x = 4286578688.0f;
    m_y = 4286578688.0f;
    switch (m_regionType.m_id) {
    case kWPRID_MusicTrigger:
        m_data = new ("tWPIGD_MusicTrigger", 0, 0) tWPInGameData_MusicTrigger;
        break;
    case kWPRID_Mix:
        m_data = new ("tWPIGD_Mix", 0, 0) tWPInGameData_Mix;
        break;
    case kWPRID_Ambience:
        m_data = new ("tWPIGD_Ambience", 0, 0) tWPInGameData_Ambience;
        break;
    case kWPRID_Speech:
        m_data = new ("tWPIGD_Speech", 0, 0) tWPInGameData_Speech;
        break;
    case kWPRID_Camera:
        m_data = new ("tWPIGD_Camera", 0, 0) tWPInGameData_Camera;
        break;
    case kWPRID_Fog:
        m_data = new ("tWPIGD_Fog", 0, 0) tWPInGameData_Fog;
        break;
    case kWPRID_LightGlow:
        m_data = new ("tWPIGD_LightGlow", 0, 0) tWPInGameData_LightGlow;
        break;
    case kWPRID_ScreenTint:
        m_data = new ("tWPIGD_ScreenTint", 0, 0) tWPInGameData_ScreenTint;
        break;
    case kWPRID_SkyBox:
        m_data = new ("tWPIGD_SkyBox", 0, 0) tWPInGameData_SkyBox;
        break;
    case kWPRID_Sun:
        m_data = new ("tWPIGD_Sun", 0, 0) tWPInGameData_Sun;
        break;
    case kWPRID_Surface:
        m_data = new ("tWPIGD_Surface", 0, 0) tWPInGameData_Surface;
        break;
    case kWPRID_Lighting:
        m_data = new ("tWPIGD_Lighting", 0, 0) tWPInGameData_Lighting;
        break;
    case kWPRID_Weather:
        m_data = new ("tWPIGD_Weather", 0, 0) tWPInGameData_Weather;
        break;
    case kWPRID_Danger:
        m_data = new ("tWPIGD_Danger", 0, 0) tWPInGameData_Danger;
        break;
    }
    m_next = (cWorldPainterQuery*)cWorldPainterQuery::m_queryListStart;
    cWorldPainterQuery::m_queryListStart = this;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", _$_18cWorldPainterQuery);
#ifdef SKIP_ASM
cWorldPainterQuery::~cWorldPainterQuery()
{
    operator_delete((int*)m_data);
    cWorldPainterQuery* query = cWorldPainterQuery::m_queryListStart;
    if (query == this) {
        cWorldPainterQuery::m_queryListStart = m_next;
    } else {
        while (query->m_next != this) {
            query = query->m_next;
        }
        if (query != 0) {
            query->m_next = m_next;
        }
    }
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", queryPosition__18cWorldPainterQueryfff);
#ifdef SKIP_ASM
// The settings at a place. @p blend: how much of them to take over, -1 for all, or kUnpainted: as much as the region
// says, or all of them once the one who asks has moved that far in it.
const tWPInGameData* cWorldPainterQuery::queryPosition(float x, float y, float blend)
{
    int first = 1;
    cWorldPainterMan* painterMan = SSXApp->Game->World->m_pWorldPainterMan;
    if (m_data->m_wpTravelDistance != kUnpainted) {
        first = 0;
    }
    if (!first) {
        float dx = m_x - x;
        float dy = m_y - y;
        m_data->m_wpTravelDistance += SqrtF(dx * dx + dy * dy);
    }
    int section = cWorldPainterMan::m_iCurrSection;
    m_x = x;
    m_y = y;
    while ((&painterMan->m_pCache[section])->hasLayerData()) {
        cWorldPainterSection* current = &painterMan->m_pCache[section];
        cWorldPainterLayer* layer = current->m_pWPHeader->getWPLayers()[m_regionType.m_layer].m_pLayer;
        if (layer == 0) {
            if (first) {
                m_data->setDefaults();
            }
            break;
        }
        const tWPRegion* region = lookupRegion(layer, m_x, m_y);
        if (region == 0) {
            break;
        }
        if (region->m_iRegionType != m_regionType.m_id) {
            return m_data;
        }
        if (m_data->isEqual(region->m_pData)) {
            m_data->m_wpTravelDistance = 0.0f;
        }
        if (first) {
            m_data->blend(region->m_pData, -1.0f);
            m_data->m_wpTravelDistance = 0.0f;
            return m_data;
        }
        if (blend == kUnpainted) {
            blend = 0.0f;
            float blendDistance = region->m_pData->m_blendData;
            if (blend <= blendDistance && blendDistance <= m_data->m_wpTravelDistance) {
                m_data->blend(region->m_pData, 1.0f);
                m_data->m_wpTravelDistance = blend;
            } else {
                m_data->blend(region->m_pData, -region->m_pData->m_blendData);
            }
        } else {
            m_data->blend(region->m_pData, blend);
        }
        return m_data;
    }
    m_data->setDefaults();
    return m_data;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", lookupRegion__18cWorldPainterQueryP18cWorldPainterLayerff);
#ifdef SKIP_ASM
const tWPRegion* cWorldPainterQuery::lookupRegion(cWorldPainterLayer* pWPLayer, float fx, float fy)
{
    int i = pWPLayer->getQuadTreeContents(fx, fy);
    return (i != cWorldPainterLayer::kNoRegion) ? &pWPLayer->m_pRegions[i] : 0;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", getQuery__16cWorldPainterManRC23tWorldPainterRegionType);
#ifdef SKIP_ASM
tWorldPainterQuery* cWorldPainterMan::getQuery(const tWorldPainterRegionType& type)
{
    return new ("WorldPainterQuery", 0, 0) cWorldPainterQuery(type);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", blend__13tWPInGameDataPiT1f);
#ifdef SKIP_ASM
void tWPInGameData::blend(int* dst, int* src, float blend)
{
    if (blend == 1.0f) {
        *dst = *src;
    } else {
        *dst = (int)((float)*dst * (1.0f - blend) + (float)*src * blend);
    }
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", blend1__13tWPInGameDataPfT1f);
#ifdef SKIP_ASM
void tWPInGameData::blend1(float* dst, float* src, float blend)
{
    if (blend == 1.0f) {
        *dst = *src;
    } else {
        *dst = *dst * (1.0f - blend) + *src * blend;
    }
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", func_002C0B30);
#ifdef SKIP_ASM
extern "C" void* func_002C0B30(void* self, ...)
{
    return self;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", __sti__worldpainterquery_cpp);
#ifdef SKIP_ASM
extern int kNullNameField_worldpainterquery_words[2] __asm__("kNullNameField_worldpainterquery");
WPR_DECLARE(worldpainterquery)
CFM_SAV_DECLARE(worldpainterquery)

// What g++ makes of the unit's static objects: the tables every unit has (util/cfm_sav.h).
extern "C" void __sti__worldpainterquery_cpp(int initialize, int priority)
{
    if (priority == DEFAULT_INIT_PRIORITY && initialize != 0) {
        CFM_SAV_CONSTRUCT(worldpainterquery);
        kNullNameField_worldpainterquery_words[1] = 0;
        kNullNameField_worldpainterquery_words[0] = 0;
        WPR_CONSTRUCT(worldpainterquery);
    }
}
#endif

HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", debugBlend__13tWPInGameData);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", _$_18tWorldPainterQuery);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", Type__C26tWPInGameData_MusicTrigger);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", Value__C26tWPInGameData_MusicTrigger);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", MixPreset__C17tWPInGameData_Mix);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", BankID__C22tWPInGameData_Ambience);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", SpeechID__C20tWPInGameData_Speech);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", DrawDistance__C20tWPInGameData_Camera);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", FogDensity__C17tWPInGameData_Fog);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", FogNear__C17tWPInGameData_Fog);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", FogFar__C17tWPInGameData_Fog);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", FogColourR__C17tWPInGameData_Fog);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", FogColourG__C17tWPInGameData_Fog);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", FogColourB__C17tWPInGameData_Fog);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", LightGlowCutoff__C23tWPInGameData_LightGlow);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", LightGlowCutoffScale__C23tWPInGameData_LightGlow);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", LightGlowCopyIntensity__C23tWPInGameData_LightGlow);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", LightGlowSourceIntensity__C23tWPInGameData_LightGlow);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", LightGlowFrameIntensity__C23tWPInGameData_LightGlow);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", LightGlowBlend2__C23tWPInGameData_LightGlow);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", LightGlowBlend3__C23tWPInGameData_LightGlow);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", ScreenTintScaleR__C24tWPInGameData_ScreenTint);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", ScreenTintScaleG__C24tWPInGameData_ScreenTint);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", ScreenTintScaleB__C24tWPInGameData_ScreenTint);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", ScreenTintOffsetR__C24tWPInGameData_ScreenTint);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", ScreenTintOffsetG__C24tWPInGameData_ScreenTint);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", ScreenTintOffsetB__C24tWPInGameData_ScreenTint);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", SkyBoxRotation__C20tWPInGameData_SkyBox);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", SunPitchOffset__C17tWPInGameData_Sun);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", SunYawOffset__C17tWPInGameData_Sun);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", SunColorR__C17tWPInGameData_Sun);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", SunColorG__C17tWPInGameData_Sun);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", SunColorB__C17tWPInGameData_Sun);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", SunIntensity__C17tWPInGameData_Sun);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", SunType__C17tWPInGameData_Sun);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", LensIntensity__C17tWPInGameData_Sun);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", SunRadius__C17tWPInGameData_Sun);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", SnowSparkleDensity__C21tWPInGameData_Surface);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", LightIrradianceName__C22tWPInGameData_Lighting);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", ShadowIrradianceName__C22tWPInGameData_Lighting);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", TunnelIrradianceName__C22tWPInGameData_Lighting);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", ObjectIrradianceName__C22tWPInGameData_Lighting);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", AmbientLightIntensityOffset__C22tWPInGameData_Lighting);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", RimLightIntensityOffset__C22tWPInGameData_Lighting);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", SnowIntensity__C21tWPInGameData_Weather);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", FlakeSize__C21tWPInGameData_Weather);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", WindIntensity__C21tWPInGameData_Weather);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", WindRotation__C21tWPInGameData_Weather);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", PlayerWindIntensity__C21tWPInGameData_Weather);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", Temperature__C21tWPInGameData_Weather);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", SnowFlurries__C21tWPInGameData_Weather);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", SnowGravityMultiplier__C21tWPInGameData_Weather);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", SnowFluffItensity__C21tWPInGameData_Weather);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", SnowFluffWindIntensity__C21tWPInGameData_Weather);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", LightningChance__C21tWPInGameData_Weather);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", SnowFlakeColourA__C21tWPInGameData_Weather);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", SnowFlakeColourR__C21tWPInGameData_Weather);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", SnowFlakeColourG__C21tWPInGameData_Weather);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", SnowFlakeColourB__C21tWPInGameData_Weather);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", SnowFluffColourA__C21tWPInGameData_Weather);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", SnowFluffColourR__C21tWPInGameData_Weather);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", SnowFluffColourG__C21tWPInGameData_Weather);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", SnowFluffColourB__C21tWPInGameData_Weather);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", Level__C20tWPInGameData_Danger);
HEADER_INCLUDE_ASM("worldpainter/worldpainterquery", PointRate__C20tWPInGameData_Danger);

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", func_002C1688__FPv);
#ifdef SKIP_ASM
void func_002C1688(void* self)
{
    __sti__worldpainterquery_cpp(1, 0xffff);
}
#endif
