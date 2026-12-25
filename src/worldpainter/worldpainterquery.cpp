#include "common.h"
#include "world/world.h"
#include "ai/rider.h"
#include "sound/bankmanager.h"
#include "replay/frameptr.h"
#include "sound/ssxaudio.h"
#include "worldpainter/worldpainterquery.h"
#include "worldpainter/worldpainterman.h"
#include "worldpainter/worldpainterlayer.h"
#include "sound/songinstance.h"    // cMusicSys::MUSIC_SetDelay calls cSongInstance::ApplyDelay
#include "main/game.h"
#include "main/ssxapp.h"
#include "ai/ai.h"
#include "ai/player.h"
#include "placementnew.h"
#include "util/cfm_sav.h"
#include "worldpainter/regiontypes.h"
#include "bx/memory.h"
#include "eefpu.h"
#include "bx/memnew.h"
#include "worldpainter/worldpaintermanquery.h"

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", Type__C13tWPInGameData);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default Type, vtable slot 1 (tWPInGameData_MusicTrigger overrides it with tWPInGameData_MusicTrigger::Type).
 *
 * @return a reference to address 0: the base holds no settings
 */
const int& tWPInGameData::Type() const
{
    return tWPNoSetting<int>();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", Value__C13tWPInGameData);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default Value, vtable slot 2 (tWPInGameData_MusicTrigger overrides it with tWPInGameData_MusicTrigger::Value).
 *
 * @return a reference to address 0: the base holds no settings
 */
const int& tWPInGameData::Value() const
{
    return tWPNoSetting<int>();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", MixPreset__C13tWPInGameData);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default MixPreset, vtable slot 3 (tWPInGameData_Mix overrides it with tWPInGameData_Mix::MixPreset).
 *
 * @return a reference to address 0: the base holds no settings
 */
const int& tWPInGameData::MixPreset() const
{
    return tWPNoSetting<int>();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", BankID__C13tWPInGameData);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default BankID, vtable slot 4 (tWPInGameData_Ambience overrides it with tWPInGameData_Ambience::BankID).
 *
 * @return a reference to address 0: the base holds no settings
 */
const int& tWPInGameData::BankID() const
{
    return tWPNoSetting<int>();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", SpeechID__C13tWPInGameData);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default SpeechID, vtable slot 5 (tWPInGameData_Speech overrides it with tWPInGameData_Speech::SpeechID).
 *
 * @return a reference to address 0: the base holds no settings
 */
const int& tWPInGameData::SpeechID() const
{
    return tWPNoSetting<int>();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", DrawDistance__C13tWPInGameData);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default DrawDistance, vtable slot 6 (tWPInGameData_Camera overrides it with
 * tWPInGameData_Camera::DrawDistance).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::DrawDistance() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", FogDensity__C13tWPInGameData);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default FogDensity, vtable slot 7 (tWPInGameData_Fog overrides it with tWPInGameData_Fog::FogDensity).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::FogDensity() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", FogNear__C13tWPInGameData);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default FogNear, vtable slot 8 (tWPInGameData_Fog overrides it with tWPInGameData_Fog::FogNear).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::FogNear() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", FogFar__C13tWPInGameData);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default FogFar, vtable slot 9 (tWPInGameData_Fog overrides it with tWPInGameData_Fog::FogFar).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::FogFar() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", FogColourR__C13tWPInGameData);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default FogColourR, vtable slot 10 (tWPInGameData_Fog overrides it with tWPInGameData_Fog::FogColourR).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::FogColourR() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", FogColourG__C13tWPInGameData);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default FogColourG, vtable slot 11 (tWPInGameData_Fog overrides it with tWPInGameData_Fog::FogColourG).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::FogColourG() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", FogColourB__C13tWPInGameData);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default FogColourB, vtable slot 12 (tWPInGameData_Fog overrides it with tWPInGameData_Fog::FogColourB).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::FogColourB() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", LightGlowCutoff__C13tWPInGameData);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default LightGlowCutoff, vtable slot 13 (tWPInGameData_LightGlow overrides it with
 * tWPInGameData_LightGlow::LightGlowCutoff).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::LightGlowCutoff() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", LightGlowCutoffScale__C13tWPInGameData);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default LightGlowCutoffScale, vtable slot 14 (tWPInGameData_LightGlow overrides it with
 * tWPInGameData_LightGlow::LightGlowCutoffScale).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::LightGlowCutoffScale() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", LightGlowCopyIntensity__C13tWPInGameData);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default LightGlowCopyIntensity, vtable slot 15 (tWPInGameData_LightGlow overrides it with
 * tWPInGameData_LightGlow::LightGlowCopyIntensity).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::LightGlowCopyIntensity() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", LightGlowSourceIntensity__C13tWPInGameData);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default LightGlowSourceIntensity, vtable slot 16 (tWPInGameData_LightGlow overrides it
 * with tWPInGameData_LightGlow::LightGlowSourceIntensity).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::LightGlowSourceIntensity() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", LightGlowFrameIntensity__C13tWPInGameData);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default LightGlowFrameIntensity, vtable slot 17 (tWPInGameData_LightGlow overrides it with
 * tWPInGameData_LightGlow::LightGlowFrameIntensity).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::LightGlowFrameIntensity() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", LightGlowBlend2__C13tWPInGameData);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default LightGlowBlend2, vtable slot 18 (tWPInGameData_LightGlow overrides it with
 * tWPInGameData_LightGlow::LightGlowBlend2).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::LightGlowBlend2() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", LightGlowBlend3__C13tWPInGameData);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default LightGlowBlend3, vtable slot 19 (tWPInGameData_LightGlow overrides it with
 * tWPInGameData_LightGlow::LightGlowBlend3).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::LightGlowBlend3() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", ScreenTintScaleR__C13tWPInGameData);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default ScreenTintScaleR, vtable slot 20 (tWPInGameData_ScreenTint overrides it with
 * tWPInGameData_ScreenTint::ScreenTintScaleR).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::ScreenTintScaleR() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", ScreenTintScaleG__C13tWPInGameData);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default ScreenTintScaleG, vtable slot 21 (tWPInGameData_ScreenTint overrides it with
 * tWPInGameData_ScreenTint::ScreenTintScaleG).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::ScreenTintScaleG() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", ScreenTintScaleB__C13tWPInGameData);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default ScreenTintScaleB, vtable slot 22 (tWPInGameData_ScreenTint overrides it with
 * tWPInGameData_ScreenTint::ScreenTintScaleB).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::ScreenTintScaleB() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", ScreenTintOffsetR__C13tWPInGameData);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default ScreenTintOffsetR, vtable slot 23 (tWPInGameData_ScreenTint overrides it with
 * tWPInGameData_ScreenTint::ScreenTintOffsetR).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::ScreenTintOffsetR() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", ScreenTintOffsetG__C13tWPInGameData);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default ScreenTintOffsetG, vtable slot 24 (tWPInGameData_ScreenTint overrides it with
 * tWPInGameData_ScreenTint::ScreenTintOffsetG).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::ScreenTintOffsetG() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", ScreenTintOffsetB__C13tWPInGameData);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default ScreenTintOffsetB, vtable slot 25 (tWPInGameData_ScreenTint overrides it with
 * tWPInGameData_ScreenTint::ScreenTintOffsetB).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::ScreenTintOffsetB() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", SkyBoxRotation__C13tWPInGameData);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default SkyBoxRotation, vtable slot 26 (tWPInGameData_SkyBox overrides it with
 * tWPInGameData_SkyBox::SkyBoxRotation).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::SkyBoxRotation() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", SunPitchOffset__C13tWPInGameData);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default SunPitchOffset, vtable slot 27 (tWPInGameData_Sun overrides it with
 * tWPInGameData_Sun::SunPitchOffset).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::SunPitchOffset() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", SunYawOffset__C13tWPInGameData);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default SunYawOffset, vtable slot 28 (tWPInGameData_Sun overrides it with tWPInGameData_Sun::SunYawOffset).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::SunYawOffset() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", SunColorR__C13tWPInGameData);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default SunColorR, vtable slot 29 (tWPInGameData_Sun overrides it with tWPInGameData_Sun::SunColorR).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::SunColorR() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", SunColorG__C13tWPInGameData);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default SunColorG, vtable slot 30 (tWPInGameData_Sun overrides it with tWPInGameData_Sun::SunColorG).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::SunColorG() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", SunColorB__C13tWPInGameData);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default SunColorB, vtable slot 31 (tWPInGameData_Sun overrides it with tWPInGameData_Sun::SunColorB).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::SunColorB() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", SunIntensity__C13tWPInGameData);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default SunIntensity, vtable slot 32 (tWPInGameData_Sun overrides it with tWPInGameData_Sun::SunIntensity).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::SunIntensity() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", SunType__C13tWPInGameData);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default SunType, vtable slot 33 (tWPInGameData_Sun overrides it with tWPInGameData_Sun::SunType).
 *
 * @return a reference to address 0: the base holds no settings
 */
const int& tWPInGameData::SunType() const
{
    return tWPNoSetting<int>();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", LensIntensity__C13tWPInGameData);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default LensIntensity, vtable slot 34 (tWPInGameData_Sun overrides it with tWPInGameData_Sun::LensIntensity).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::LensIntensity() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", SunRadius__C13tWPInGameData);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default SunRadius, vtable slot 35 (tWPInGameData_Sun overrides it with tWPInGameData_Sun::SunRadius).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::SunRadius() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", SnowSparkleDensity__C13tWPInGameData);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default SnowSparkleDensity, vtable slot 36 (tWPInGameData_Surface overrides it with
 * tWPInGameData_Surface::SnowSparkleDensity).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::SnowSparkleDensity() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", LightIrradianceName__C13tWPInGameData);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default LightIrradianceName, vtable slot 37 (tWPInGameData_Lighting overrides it with
 * tWPInGameData_Lighting::LightIrradianceName).
 *
 * @return a reference to address 0: the base holds no settings
 */
const tWPNameField& tWPInGameData::LightIrradianceName() const
{
    return tWPNoSetting<tWPNameField>();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", ShadowIrradianceName__C13tWPInGameData);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default ShadowIrradianceName, vtable slot 38 (tWPInGameData_Lighting overrides it with
 * tWPInGameData_Lighting::ShadowIrradianceName).
 *
 * @return a reference to address 0: the base holds no settings
 */
const tWPNameField& tWPInGameData::ShadowIrradianceName() const
{
    return tWPNoSetting<tWPNameField>();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", TunnelIrradianceName__C13tWPInGameData);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default TunnelIrradianceName, vtable slot 39 (tWPInGameData_Lighting overrides it with
 * tWPInGameData_Lighting::TunnelIrradianceName).
 *
 * @return a reference to address 0: the base holds no settings
 */
const tWPNameField& tWPInGameData::TunnelIrradianceName() const
{
    return tWPNoSetting<tWPNameField>();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", ObjectIrradianceName__C13tWPInGameData);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default ObjectIrradianceName, vtable slot 40 (tWPInGameData_Lighting overrides it with
 * tWPInGameData_Lighting::ObjectIrradianceName).
 *
 * @return a reference to address 0: the base holds no settings
 */
const tWPNameField& tWPInGameData::ObjectIrradianceName() const
{
    return tWPNoSetting<tWPNameField>();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", AmbientLightIntensityOffset__C13tWPInGameData);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default AmbientLightIntensityOffset, vtable slot 41 (tWPInGameData_Lighting overrides it
 * with tWPInGameData_Lighting::AmbientLightIntensityOffset).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::AmbientLightIntensityOffset() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", RimLightIntensityOffset__C13tWPInGameData);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default RimLightIntensityOffset, vtable slot 42 (tWPInGameData_Lighting overrides it with
 * tWPInGameData_Lighting::RimLightIntensityOffset).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::RimLightIntensityOffset() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", SnowIntensity__C13tWPInGameData);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default SnowIntensity, vtable slot 43 (tWPInGameData_Weather overrides it with
 * tWPInGameData_Weather::SnowIntensity).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::SnowIntensity() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", FlakeSize__C13tWPInGameData);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default FlakeSize, vtable slot 44 (tWPInGameData_Weather overrides it with tWPInGameData_Weather::FlakeSize).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::FlakeSize() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", WindIntensity__C13tWPInGameData);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default WindIntensity, vtable slot 45 (tWPInGameData_Weather overrides it with
 * tWPInGameData_Weather::WindIntensity).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::WindIntensity() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", WindRotation__C13tWPInGameData);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default WindRotation, vtable slot 46 (tWPInGameData_Weather overrides it with
 * tWPInGameData_Weather::WindRotation).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::WindRotation() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", PlayerWindIntensity__C13tWPInGameData);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default PlayerWindIntensity, vtable slot 47 (tWPInGameData_Weather overrides it with
 * tWPInGameData_Weather::PlayerWindIntensity).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::PlayerWindIntensity() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", Temperature__C13tWPInGameData);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default Temperature, vtable slot 48 (tWPInGameData_Weather overrides it with
 * tWPInGameData_Weather::Temperature).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::Temperature() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", SnowFlurries__C13tWPInGameData);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default SnowFlurries, vtable slot 49 (tWPInGameData_Weather overrides it with
 * tWPInGameData_Weather::SnowFlurries).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::SnowFlurries() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", SnowGravityMultiplier__C13tWPInGameData);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default SnowGravityMultiplier, vtable slot 50 (tWPInGameData_Weather overrides it with
 * tWPInGameData_Weather::SnowGravityMultiplier).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::SnowGravityMultiplier() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", SnowFluffItensity__C13tWPInGameData);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default SnowFluffItensity, vtable slot 51 (tWPInGameData_Weather overrides it with
 * tWPInGameData_Weather::SnowFluffItensity).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::SnowFluffItensity() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", SnowFluffWindIntensity__C13tWPInGameData);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default SnowFluffWindIntensity, vtable slot 52 (tWPInGameData_Weather overrides it with
 * tWPInGameData_Weather::SnowFluffWindIntensity).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::SnowFluffWindIntensity() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", LightningChance__C13tWPInGameData);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default LightningChance, vtable slot 53 (tWPInGameData_Weather overrides it with
 * tWPInGameData_Weather::LightningChance).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::LightningChance() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", SnowFlakeColourA__C13tWPInGameData);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default SnowFlakeColourA, vtable slot 54 (tWPInGameData_Weather overrides it with
 * tWPInGameData_Weather::SnowFlakeColourA).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::SnowFlakeColourA() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", SnowFlakeColourR__C13tWPInGameData);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default SnowFlakeColourR, vtable slot 55 (tWPInGameData_Weather overrides it with
 * tWPInGameData_Weather::SnowFlakeColourR).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::SnowFlakeColourR() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", SnowFlakeColourG__C13tWPInGameData);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default SnowFlakeColourG, vtable slot 56 (tWPInGameData_Weather overrides it with
 * tWPInGameData_Weather::SnowFlakeColourG).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::SnowFlakeColourG() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", SnowFlakeColourB__C13tWPInGameData);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default SnowFlakeColourB, vtable slot 57 (tWPInGameData_Weather overrides it with
 * tWPInGameData_Weather::SnowFlakeColourB).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::SnowFlakeColourB() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", SnowFluffColourA__C13tWPInGameData);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default SnowFluffColourA, vtable slot 58 (tWPInGameData_Weather overrides it with
 * tWPInGameData_Weather::SnowFluffColourA).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::SnowFluffColourA() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", SnowFluffColourR__C13tWPInGameData);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default SnowFluffColourR, vtable slot 59 (tWPInGameData_Weather overrides it with
 * tWPInGameData_Weather::SnowFluffColourR).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::SnowFluffColourR() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", SnowFluffColourG__C13tWPInGameData);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default SnowFluffColourG, vtable slot 60 (tWPInGameData_Weather overrides it with
 * tWPInGameData_Weather::SnowFluffColourG).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::SnowFluffColourG() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", SnowFluffColourB__C13tWPInGameData);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default SnowFluffColourB, vtable slot 61 (tWPInGameData_Weather overrides it with
 * tWPInGameData_Weather::SnowFluffColourB).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::SnowFluffColourB() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", Level__C13tWPInGameData);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default Level, vtable slot 62 (tWPInGameData_Danger overrides it with tWPInGameData_Danger::Level).
 *
 * @return a reference to address 0: the base holds no settings
 */
const int& tWPInGameData::Level() const
{
    return tWPNoSetting<int>();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", PointRate__C13tWPInGameData);
#ifdef SKIP_ASM
/**
 * Returns 0: tWPInGameData's default PointRate, vtable slot 63 (tWPInGameData_Danger overrides it with tWPInGameData_Danger::PointRate).
 *
 * @return a reference to address 0: the base holds no settings
 */
const float& tWPInGameData::PointRate() const
{
    return tWPNoSetting<float>();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", __26tWPInGameData_MusicTrigger);
#ifdef SKIP_ASM
/**
 * Constructs a tWPInGameData_MusicTrigger: m_wpTravelDistance -99999.0f (no position yet), and m_Type, m_lastType,
 * m_Value and m_lastValue -1. Size 0x18 bytes; cWorldPainterQuery::cWorldPainterQuery allocates it with tag
 * "tWPIGD_MusicTrigger".
 */
tWPInGameData_MusicTrigger::tWPInGameData_MusicTrigger()
{
    m_wpTravelDistance = -99999.0f;
    m_lastType = -1;
    m_Type = -1;
    m_lastValue = -1;
    m_Value = -1;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", __17tWPInGameData_Mix);
#ifdef SKIP_ASM
/**
 * Constructs a tWPInGameData_Mix: m_wpTravelDistance -99999.0f (no position yet), and m_MixPreset and m_lastMixPreset
 * -1. Size 0x10 bytes; cWorldPainterQuery::cWorldPainterQuery allocates it with tag "tWPIGD_Mix".
 */
tWPInGameData_Mix::tWPInGameData_Mix()
{
    m_wpTravelDistance = -99999.0f;
    m_lastMixPreset = -1;
    m_MixPreset = -1;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", __22tWPInGameData_Ambience);
#ifdef SKIP_ASM
/**
 * Constructs a tWPInGameData_Ambience: m_wpTravelDistance -99999.0f (no position yet), and m_BankID and m_lastBankID
 * -1. Size 0x10 bytes; cWorldPainterQuery::cWorldPainterQuery allocates it with tag "tWPIGD_Ambience".
 */
tWPInGameData_Ambience::tWPInGameData_Ambience()
{
    m_wpTravelDistance = -99999.0f;
    m_lastBankID = -1;
    m_BankID = -1;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", __20tWPInGameData_Speech);
#ifdef SKIP_ASM
/**
 * Constructs a tWPInGameData_Speech: m_wpTravelDistance -99999.0f (no position yet), and m_SpeechID and m_lastSpeechID
 * -1. Size 0x10 bytes; cWorldPainterQuery::cWorldPainterQuery allocates it with tag "tWPIGD_Speech".
 */
tWPInGameData_Speech::tWPInGameData_Speech()
{
    m_wpTravelDistance = -99999.0f;
    m_lastSpeechID = -1;
    m_SpeechID = -1;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", __20tWPInGameData_Camera);
#ifdef SKIP_ASM
/**
 * Constructs a tWPInGameData_Camera: m_wpTravelDistance -99999.0f (no position yet), and m_DrawDistance and
 * m_lastDrawDistance 30000.0f. Size 0x10 bytes; cWorldPainterQuery::cWorldPainterQuery allocates it with tag
 * "tWPIGD_Camera".
 */
tWPInGameData_Camera::tWPInGameData_Camera()
{
    m_lastDrawDistance = 30000.0f;
    m_wpTravelDistance = -99999.0f;
    m_DrawDistance = 30000.0f;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", __17tWPInGameData_Fog);
#ifdef SKIP_ASM
/**
 * Constructs a tWPInGameData_Fog: m_wpTravelDistance -99999.0f (no position yet), and both the current and the last
 * values of m_FogDensity (0), m_FogNear (3000), m_FogFar (30000) and the fog colour (0.43, 0.55, 0.71). Size 0x38
 * bytes; cWorldPainterQuery::cWorldPainterQuery allocates it with tag "tWPIGD_Fog".
 */
tWPInGameData_Fog::tWPInGameData_Fog()
{
    float zero = 0.0f;
    float fogNear = 3000.0f, fogFar = 30000.0f, fogRed = 0.43f, fogGreen = 0.55f, fogBlue = 0.71f;
    m_wpTravelDistance = -99999.0f;
    m_lastFogDensity = zero;
    m_lastFogNear = fogNear;
    m_lastFogFar = fogFar;
    m_lastFogColourR = fogRed;
    m_lastFogColourG = fogGreen;
    m_lastFogColourB = fogBlue;
    m_FogDensity = zero;
    m_FogNear = fogNear;
    m_FogFar = fogFar;
    m_FogColourR = fogRed;
    m_FogColourG = fogGreen;
    m_FogColourB = fogBlue;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", __23tWPInGameData_LightGlow);
#ifdef SKIP_ASM
/**
 * Constructs the blended light-glow values with their defaults.
 *
 * Stores -99999 in m_wpTravelDistance; sets the cutoff, cutoff scale, copy, source and frame intensities (and their
 * m_last copies) to 1, and m_LightGlowBlend2 / m_LightGlowBlend3 (and lasts) to 0.
 */
tWPInGameData_LightGlow::tWPInGameData_LightGlow()
{
    float one = 1.0f, zeroF = 0.0f;
    m_wpTravelDistance = -99999.0f;
    m_lastLightGlowCutoff = one;
    m_LightGlowCutoff = one;
    m_lastLightGlowCutoffScale = one;
    m_LightGlowCutoffScale = one;
    m_lastLightGlowCopyIntensity = one;
    m_LightGlowCopyIntensity = one;
    m_lastLightGlowSourceIntensity = one;
    m_LightGlowSourceIntensity = one;
    m_lastLightGlowFrameIntensity = one;
    m_LightGlowFrameIntensity = one;
    m_lastLightGlowBlend2 = zeroF;
    m_LightGlowBlend2 = zeroF;
    m_lastLightGlowBlend3 = zeroF;
    m_LightGlowBlend3 = zeroF;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", __24tWPInGameData_ScreenTint);
#ifdef SKIP_ASM
/**
 * Constructs the blended screen-tint values with their defaults: scale RGB 1, offset RGB 0.
 *
 * Stores -99999 in m_wpTravelDistance; each m_last copy gets the same default.
 */
tWPInGameData_ScreenTint::tWPInGameData_ScreenTint()
{
    float one = 1.0f, zeroF = 0.0f;
    m_wpTravelDistance = -99999.0f;
    m_lastScreenTintScaleR = one;
    m_ScreenTintScaleR = one;
    m_lastScreenTintScaleG = one;
    m_ScreenTintScaleG = one;
    m_lastScreenTintScaleB = one;
    m_ScreenTintScaleB = one;
    m_lastScreenTintOffsetR = zeroF;
    m_ScreenTintOffsetR = zeroF;
    m_lastScreenTintOffsetG = zeroF;
    m_ScreenTintOffsetG = zeroF;
    m_lastScreenTintOffsetB = zeroF;
    m_ScreenTintOffsetB = zeroF;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", __20tWPInGameData_SkyBox);
#ifdef SKIP_ASM
/**
 * Constructs a tWPInGameData_SkyBox: m_wpTravelDistance -99999.0f (no position yet), and m_SkyBoxRotation and
 * m_lastSkyBoxRotation 0. Size 0x10 bytes; cWorldPainterQuery::cWorldPainterQuery allocates it with tag
 * "tWPIGD_SkyBox".
 */
tWPInGameData_SkyBox::tWPInGameData_SkyBox()
{
    float zero = 0.0f;
    m_lastSkyBoxRotation = zero;
    m_wpTravelDistance = -99999.0f;
    m_SkyBoxRotation = zero;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", __17tWPInGameData_Sun);
#ifdef SKIP_ASM
/**
 * Constructs the blended sun values with their defaults.
 *
 * Stores -99999 in m_wpTravelDistance; pitch and yaw offsets 0, colour RGB and intensity 1, m_SunType 0, lens intensity
 * and radius 1, each m_last copy the same.
 */
tWPInGameData_Sun::tWPInGameData_Sun()
{
    float one = 1.0f, zeroF = 0.0f;
    m_wpTravelDistance = -99999.0f;
    m_lastSunPitchOffset = zeroF;
    m_SunPitchOffset = zeroF;
    m_lastSunYawOffset = zeroF;
    m_SunYawOffset = zeroF;
    m_lastSunColorR = one;
    m_SunColorR = one;
    m_lastSunColorG = one;
    m_SunColorG = one;
    m_lastSunColorB = one;
    m_SunColorB = one;
    m_lastSunIntensity = one;
    m_SunIntensity = one;
    m_lastSunType = 0;
    m_SunType = 0;
    m_lastLensIntensity = one;
    m_LensIntensity = one;
    m_lastSunRadius = one;
    m_SunRadius = one;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", __21tWPInGameData_Surface);
#ifdef SKIP_ASM
/**
 * Constructs a tWPInGameData_Surface: m_wpTravelDistance -99999.0f (no position yet), and m_SnowSparkleDensity and
 * m_lastSnowSparkleDensity 1.0f. Size 0x10 bytes; cWorldPainterQuery::cWorldPainterQuery allocates it with tag
 * "tWPIGD_Surface".
 */
tWPInGameData_Surface::tWPInGameData_Surface()
{
    float one = 1.0f;
    m_lastSnowSparkleDensity = one;
    m_wpTravelDistance = -99999.0f;
    m_SnowSparkleDensity = one;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", __22tWPInGameData_Lighting);
#ifdef SKIP_ASM
/**
 * Constructs a tWPInGameData_Lighting: m_wpTravelDistance -99999.0f (no position yet), the four irradiance names and
 * their m_last copies (eight tWPNameFields from m_LightIrradianceName on) zeroed word by word and then set to the null
 * name kNullNameField (which the worldpainterquery static initializer func_002C0B70 zeroes), and
 * m_AmbientLightIntensityOffset 1.0f and m_RimLightIntensityOffset 0.75f (current and last). Size 0x58 bytes;
 * cWorldPainterQuery::cWorldPainterQuery allocates it with tag "tWPIGD_Lighting".
 */
tWPInGameData_Lighting::tWPInGameData_Lighting()
{
    m_wpTravelDistance = -99999.0f;
    (&m_LightIrradianceName)[0].m_nameId[0] = (&m_LightIrradianceName)[0].m_nameId[1] = 0;
    (&m_LightIrradianceName)[1].m_nameId[0] = (&m_LightIrradianceName)[1].m_nameId[1] = 0;
    (&m_LightIrradianceName)[2].m_nameId[0] = (&m_LightIrradianceName)[2].m_nameId[1] = 0;
    (&m_LightIrradianceName)[3].m_nameId[0] = (&m_LightIrradianceName)[3].m_nameId[1] = 0;
    (&m_LightIrradianceName)[4].m_nameId[0] = (&m_LightIrradianceName)[4].m_nameId[1] = 0;
    (&m_LightIrradianceName)[5].m_nameId[0] = (&m_LightIrradianceName)[5].m_nameId[1] = 0;
    (&m_LightIrradianceName)[6].m_nameId[0] = (&m_LightIrradianceName)[6].m_nameId[1] = 0;
    (&m_LightIrradianceName)[7].m_nameId[0] = (&m_LightIrradianceName)[7].m_nameId[1] = 0;
    { tWPNameField nullName = kNullNameField_worldpainterquery;
      (&m_LightIrradianceName)[0] = (&m_LightIrradianceName)[1] = nullName; }
    { tWPNameField nullName = kNullNameField_worldpainterquery;
      (&m_LightIrradianceName)[2] = (&m_LightIrradianceName)[3] = nullName; }
    { tWPNameField nullName = kNullNameField_worldpainterquery;
      (&m_LightIrradianceName)[4] = (&m_LightIrradianceName)[5] = nullName; }
    { tWPNameField nullName = kNullNameField_worldpainterquery;
      (&m_LightIrradianceName)[6] = (&m_LightIrradianceName)[7] = nullName; }
    m_lastAmbientLightIntensityOffset = 1.0f;
    m_lastRimLightIntensityOffset = 0.75f;
    m_AmbientLightIntensityOffset = 1.0f;
    m_RimLightIntensityOffset = 0.75f;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", __21tWPInGameData_Weather);
#ifdef SKIP_ASM
/**
 * Constructs a tWPInGameData_Weather: m_wpTravelDistance -99999.0f (no position yet), and both the current and the last
 * value of each weather field: m_SnowIntensity 0, m_FlakeSize 6, m_WindIntensity, m_WindRotation and
 * m_PlayerWindIntensity 0, m_Temperature 10, m_SnowFlurries and m_SnowGravityMultiplier 1, m_SnowFluffItensity,
 * m_SnowFluffWindIntensity and m_LightningChance 0, the snow-flake colour (A, R, G, B) all 1, and the snow-fluff colour
 * A 0.06 with R, G, B 1. Size 0xA0 bytes; cWorldPainterQuery::cWorldPainterQuery allocates it with tag
 * "tWPIGD_Weather".
 */
tWPInGameData_Weather::tWPInGameData_Weather()
{
    m_wpTravelDistance = -99999.0f;
    m_SnowIntensity = m_lastSnowIntensity = 0.0f;
    m_FlakeSize = m_lastFlakeSize = 6.0f;
    m_WindIntensity = m_lastWindIntensity = 0.0f;
    m_WindRotation = m_lastWindRotation = 0.0f;
    m_PlayerWindIntensity = m_lastPlayerWindIntensity = 0.0f;
    m_Temperature = m_lastTemperature = 10.0f;
    m_SnowFlurries = m_lastSnowFlurries = 1.0f;
    m_SnowGravityMultiplier = m_lastSnowGravityMultiplier = 1.0f;
    m_SnowFluffItensity = m_lastSnowFluffItensity = 0.0f;
    m_SnowFluffWindIntensity = m_lastSnowFluffWindIntensity = 0.0f;
    m_LightningChance = m_lastLightningChance = 0.0f;
    m_SnowFlakeColourA = m_lastSnowFlakeColourA = 1.0f;
    m_SnowFlakeColourR = m_lastSnowFlakeColourR = 1.0f;
    m_SnowFlakeColourG = m_lastSnowFlakeColourG = 1.0f;
    m_SnowFlakeColourB = m_lastSnowFlakeColourB = 1.0f;
    m_SnowFluffColourA = m_lastSnowFluffColourA = 0.06f;
    m_SnowFluffColourR = m_lastSnowFluffColourR = 1.0f;
    m_SnowFluffColourG = m_lastSnowFluffColourG = 1.0f;
    m_SnowFluffColourB = m_lastSnowFluffColourB = 1.0f;
}
#undef F_CAF8
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", __20tWPInGameData_Danger);
#ifdef SKIP_ASM
/**
 * Constructs a tWPInGameData_Danger: m_wpTravelDistance -99999.0f (no position yet), and m_Level, m_lastLevel,
 * m_PointRate and m_lastPointRate 0. Size 0x18 bytes; cWorldPainterQuery::cWorldPainterQuery allocates it with tag
 * "tWPIGD_Danger".
 */
tWPInGameData_Danger::tWPInGameData_Danger()
{
    float zero = 0.0f;
    m_lastLevel = 0;
    m_Level = 0;
    m_wpTravelDistance = -99999.0f;
    m_lastPointRate = zero;
    m_PointRate = zero;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", blend__26tWPInGameData_MusicTriggerPC7tWPDataf);
#ifdef SKIP_ASM
/**
 * Blends the music-trigger values towards a region's data.
 *
 * Squares the blend factor b, then m_Type = b * rhs.m_Type + (1 - b) * m_Type, likewise m_Value (both ints, computed
 * in float and truncated), and stores the targets in m_lastType / m_lastValue. Calls the empty virtual at vtable
 * +0x218 before and after.
 *
 * @param data  the region's tWPData_MusicTrigger (On Tour const tWPData* rhs)
 * @param blendFactor  the blend factor, squared before use (On Tour blend)
 */
void tWPInGameData_MusicTrigger::blend(const tWPData* data, float blendFactor)
{
    tWPData_MusicTrigger* rhs = (tWPData_MusicTrigger*)data;
    debugBlend();
    blendFactor = blendFactor * blendFactor;
    m_Type = (int)(blendFactor * (float)rhs->m_Type + (1.0f - blendFactor) * (float)m_Type);
    m_lastType = rhs->m_Type;
    m_Value = (int)(blendFactor * (float)rhs->m_Value + (1.0f - blendFactor) * (float)m_Value);
    m_lastValue = rhs->m_Value;
    debugBlend();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", blend__17tWPInGameData_MixPC7tWPDataf);
#ifdef SKIP_ASM
/**
 * Blends the mix preset towards a region's data: with b = factor squared, m_MixPreset = b * target + (1 - b) *
 * current.
 *
 * The int is computed in float and truncated; the target is stored in m_lastMixPreset. Calls the empty virtual at
 * vtable +0x218 before and after.
 *
 * @param data  the region's tWPData_Mix (On Tour const tWPData* rhs)
 * @param blendFactor  the blend factor, squared before use (On Tour blend)
 */
void tWPInGameData_Mix::blend(const tWPData* data, float blendFactor)
{
    tWPData_Mix* rhs = (tWPData_Mix*)data;
    debugBlend();
    blendFactor = blendFactor * blendFactor;
    m_MixPreset = (int)(blendFactor * (float)rhs->m_MixPreset + (1.0f - blendFactor) * (float)m_MixPreset);
    m_lastMixPreset = rhs->m_MixPreset;
    debugBlend();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", blend__22tWPInGameData_AmbiencePC7tWPDataf);
#ifdef SKIP_ASM
/**
 * Blends the ambience bank id towards a region's data: with b = factor squared, m_BankID = b * target + (1 - b) * it.
 *
 * The int is computed in float and truncated, so a bank id is interpolated like a number; the target is stored in
 * m_lastBankID. Calls the empty virtual at vtable +0x218 before and after.
 *
 * @param data  the region's tWPData_Ambience (On Tour const tWPData* rhs)
 * @param blendFactor  the blend factor, squared before use (On Tour blend)
 */
void tWPInGameData_Ambience::blend(const tWPData* data, float blendFactor)
{
    tWPData_Ambience* rhs = (tWPData_Ambience*)data;
    debugBlend();
    blendFactor = blendFactor * blendFactor;
    m_BankID = (int)(blendFactor * (float)rhs->m_BankID + (1.0f - blendFactor) * (float)m_BankID);
    m_lastBankID = rhs->m_BankID;
    debugBlend();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", blend__20tWPInGameData_SpeechPC7tWPDataf);
#ifdef SKIP_ASM
/**
 * Blends the speech id towards a region's data: with b = factor squared, m_SpeechID = b * target + (1 - b) * it.
 *
 * The int is computed in float and truncated; the target is stored in m_lastSpeechID. Calls the empty virtual at
 * vtable +0x218 before and after.
 *
 * @param data  the region's tWPData_Speech (On Tour const tWPData* rhs)
 * @param blendFactor  the blend factor, squared before use (On Tour blend)
 */
void tWPInGameData_Speech::blend(const tWPData* data, float blendFactor)
{
    tWPData_Speech* rhs = (tWPData_Speech*)data;
    debugBlend();
    blendFactor = blendFactor * blendFactor;
    m_SpeechID = (int)(blendFactor * (float)rhs->m_SpeechID + (1.0f - blendFactor) * (float)m_SpeechID);
    m_lastSpeechID = rhs->m_SpeechID;
    debugBlend();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", blend__20tWPInGameData_CameraPC7tWPDataf);
#ifdef SKIP_ASM
/**
 * Blends the camera draw distance towards a region's data: with b = factor squared, b * target + (1 - b) * current.
 *
 * The target is stored in m_lastDrawDistance. Calls the empty virtual at vtable +0x218 before and after.
 *
 * @param data  the region's tWPData_Camera (On Tour const tWPData* rhs)
 * @param blendFactor  the blend factor, squared before use (On Tour blend)
 */
void tWPInGameData_Camera::blend(const tWPData* data, float blendFactor)
{
    tWPData_Camera* rhs = (tWPData_Camera*)data;
    debugBlend();
    blendFactor = blendFactor * blendFactor;
    m_DrawDistance = blendFactor * rhs->m_DrawDistance + (1.0f - blendFactor) * m_DrawDistance;
    m_lastDrawDistance = rhs->m_DrawDistance;
    debugBlend();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", blend__17tWPInGameData_FogPC7tWPDataf);
#ifdef SKIP_ASM
/**
 * Blends the six fog values towards a region's data.
 *
 * With b = @p blendFactor squared, each of density, near, far and colour R/G/B becomes b * target + (1 - b) * current and its
 * m_last copy takes the target. Calls the empty virtual at vtable +0x218 before and after.
 *
 * @param data  the region's tWPData_Fog values (On Tour const tWPData* rhs)
 * @param blendFactor  the blend factor, squared before use (On Tour blend)
 */
void tWPInGameData_Fog::blend(const tWPData* data, float blendFactor)
{
    tWPData_Fog* src = (tWPData_Fog*)data;
    float inv;
    debugBlend();
    blendFactor = blendFactor * blendFactor;
    inv = 1.0f - blendFactor;
    m_FogDensity = blendFactor * src->m_FogDensity + inv * m_FogDensity;
    m_lastFogDensity = src->m_FogDensity;
    m_FogNear = blendFactor * src->m_FogNear + inv * m_FogNear;
    m_lastFogNear = src->m_FogNear;
    m_FogFar = blendFactor * src->m_FogFar + inv * m_FogFar;
    m_lastFogFar = src->m_FogFar;
    m_FogColourR = blendFactor * src->m_FogColourR + inv * m_FogColourR;
    m_lastFogColourR = src->m_FogColourR;
    m_FogColourG = blendFactor * src->m_FogColourG + inv * m_FogColourG;
    m_lastFogColourG = src->m_FogColourG;
    m_FogColourB = blendFactor * src->m_FogColourB + inv * m_FogColourB;
    m_lastFogColourB = src->m_FogColourB;
    debugBlend();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", blend__23tWPInGameData_LightGlowPC7tWPDataf);
#ifdef SKIP_ASM
/**
 * Blends the seven light-glow values towards a region's data.
 *
 * With b = @p blendFactor squared, cutoff, cutoff scale, copy, source and frame intensity, m_LightGlowBlend2 and
 * m_LightGlowBlend3 each become b * target + (1 - b) * current, and each m_last copy takes the target. Calls the
 * empty virtual at vtable +0x218 before and after.
 *
 * @param data  the region's light-glow values (On Tour const tWPData* rhs)
 * @param blendFactor  the blend factor, squared before use (On Tour blend)
 */
void tWPInGameData_LightGlow::blend(const tWPData* data, float blendFactor)
{
    tWPData_LightGlow* src = (tWPData_LightGlow*)data;
    float inv;
    debugBlend();
    blendFactor = blendFactor * blendFactor;
    inv = 1.0f - blendFactor;
    m_LightGlowCutoff = blendFactor * src->m_LightGlowCutoff + inv * m_LightGlowCutoff;
    m_lastLightGlowCutoff = src->m_LightGlowCutoff;
    m_LightGlowCutoffScale = blendFactor * src->m_LightGlowCutoffScale + inv * m_LightGlowCutoffScale;
    m_lastLightGlowCutoffScale = src->m_LightGlowCutoffScale;
    m_LightGlowCopyIntensity = blendFactor * src->m_LightGlowCopyIntensity + inv * m_LightGlowCopyIntensity;
    m_lastLightGlowCopyIntensity = src->m_LightGlowCopyIntensity;
    m_LightGlowSourceIntensity =
        blendFactor * src->m_LightGlowSourceIntensity + inv * m_LightGlowSourceIntensity;
    m_lastLightGlowSourceIntensity = src->m_LightGlowSourceIntensity;
    m_LightGlowFrameIntensity =
        blendFactor * src->m_LightGlowFrameIntensity + inv * m_LightGlowFrameIntensity;
    m_lastLightGlowFrameIntensity = src->m_LightGlowFrameIntensity;
    m_LightGlowBlend2 = blendFactor * src->m_LightGlowBlend2 + inv * m_LightGlowBlend2;
    m_lastLightGlowBlend2 = src->m_LightGlowBlend2;
    m_LightGlowBlend3 = blendFactor * src->m_LightGlowBlend3 + inv * m_LightGlowBlend3;
    m_lastLightGlowBlend3 = src->m_LightGlowBlend3;
    {
        debugBlend();
    }
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", blend__24tWPInGameData_ScreenTintPC7tWPDataf);
#ifdef SKIP_ASM
/**
 * Blends the six screen-tint values (scale RGB, offset RGB) towards a region's data.
 *
 * With b = @p blendFactor squared, each becomes b * target + (1 - b) * current and its m_last copy takes the target. Calls the
 * empty virtual at vtable +0x218 before and after.
 *
 * @param data  the region's tWPData_ScreenTint values (On Tour const tWPData* rhs)
 * @param blendFactor  the blend factor, squared before use (On Tour blend)
 */
void tWPInGameData_ScreenTint::blend(const tWPData* data, float blendFactor)
{
    tWPData_ScreenTint* src = (tWPData_ScreenTint*)data;
    float inv;
    debugBlend();
    blendFactor = blendFactor * blendFactor;
    inv = 1.0f - blendFactor;
    m_ScreenTintScaleR = blendFactor * src->m_ScreenTintScaleR + inv * m_ScreenTintScaleR;
    m_lastScreenTintScaleR = src->m_ScreenTintScaleR;
    m_ScreenTintScaleG = blendFactor * src->m_ScreenTintScaleG + inv * m_ScreenTintScaleG;
    m_lastScreenTintScaleG = src->m_ScreenTintScaleG;
    m_ScreenTintScaleB = blendFactor * src->m_ScreenTintScaleB + inv * m_ScreenTintScaleB;
    m_lastScreenTintScaleB = src->m_ScreenTintScaleB;
    m_ScreenTintOffsetR = blendFactor * src->m_ScreenTintOffsetR + inv * m_ScreenTintOffsetR;
    m_lastScreenTintOffsetR = src->m_ScreenTintOffsetR;
    m_ScreenTintOffsetG = blendFactor * src->m_ScreenTintOffsetG + inv * m_ScreenTintOffsetG;
    m_lastScreenTintOffsetG = src->m_ScreenTintOffsetG;
    m_ScreenTintOffsetB = blendFactor * src->m_ScreenTintOffsetB + inv * m_ScreenTintOffsetB;
    m_lastScreenTintOffsetB = src->m_ScreenTintOffsetB;
    debugBlend();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", blend__20tWPInGameData_SkyBoxPC7tWPDataf);
#ifdef SKIP_ASM
/**
 * Blends the sky-box rotation towards a region's data: with b = factor squared, b * target + (1 - b) * current.
 *
 * The target is stored in m_lastSkyBoxRotation. Calls the empty virtual at vtable +0x218 before and after.
 *
 * @param data  the region's tWPData_SkyBox (On Tour const tWPData* rhs)
 * @param blendFactor  the blend factor, squared before use (On Tour blend)
 */
void tWPInGameData_SkyBox::blend(const tWPData* data, float blendFactor)
{
    tWPData_SkyBox* rhs = (tWPData_SkyBox*)data;
    debugBlend();
    blendFactor = blendFactor * blendFactor;
    m_SkyBoxRotation = blendFactor * rhs->m_SkyBoxRotation + (1.0f - blendFactor) * m_SkyBoxRotation;
    m_lastSkyBoxRotation = rhs->m_SkyBoxRotation;
    debugBlend();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", blend__17tWPInGameData_SunPC7tWPDataf);
#ifdef SKIP_ASM
/**
 * Blends the sun values towards a region's data.
 *
 * With b = @p blendFactor squared, pitch and yaw offsets, colour R/G/B, intensity, m_SunType (an int, computed in float and
 * truncated), lens intensity and radius each become b * target + (1 - b) * current, and each m_last copy takes the
 * target. Calls the empty virtual at vtable +0x218 before and after.
 *
 * @param data  the region's tWPData_Sun values (On Tour const tWPData* rhs)
 * @param blendFactor  the blend factor, squared before use (On Tour blend)
 */
void tWPInGameData_Sun::blend(const tWPData* data, float blendFactor)
{
    tWPData_Sun* src = (tWPData_Sun*)data;
    float inv;
    debugBlend();
    blendFactor = blendFactor * blendFactor;
    inv = 1.0f - blendFactor;
    m_SunPitchOffset = blendFactor * src->m_SunPitchOffset + inv * m_SunPitchOffset;
    m_lastSunPitchOffset = src->m_SunPitchOffset;
    m_SunYawOffset = blendFactor * src->m_SunYawOffset + inv * m_SunYawOffset;
    m_lastSunYawOffset = src->m_SunYawOffset;
    m_SunColorR = blendFactor * src->m_SunColorR + inv * m_SunColorR;
    m_lastSunColorR = src->m_SunColorR;
    m_SunColorG = blendFactor * src->m_SunColorG + inv * m_SunColorG;
    m_lastSunColorG = src->m_SunColorG;
    m_SunColorB = blendFactor * src->m_SunColorB + inv * m_SunColorB;
    m_lastSunColorB = src->m_SunColorB;
    m_SunIntensity = blendFactor * src->m_SunIntensity + inv * m_SunIntensity;
    m_lastSunIntensity = src->m_SunIntensity;
    m_SunType = (int)(blendFactor * src->m_SunType + inv * m_SunType);
    m_lastSunType = src->m_SunType;
    m_LensIntensity = blendFactor * src->m_LensIntensity + inv * m_LensIntensity;
    m_lastLensIntensity = src->m_LensIntensity;
    m_SunRadius = blendFactor * src->m_SunRadius + inv * m_SunRadius;
    m_lastSunRadius = src->m_SunRadius;
    debugBlend();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", blend__21tWPInGameData_SurfacePC7tWPDataf);
#ifdef SKIP_ASM
/**
 * Blends the snow sparkle density towards a region's data: with b = factor squared, b * target + (1 - b) * current.
 *
 * The target is stored in m_lastSnowSparkleDensity. Calls the empty virtual at vtable +0x218 before and after.
 *
 * @param data  the region's tWPData_Surface (On Tour const tWPData* rhs)
 * @param blendFactor  the blend factor, squared before use (On Tour blend)
 */
void tWPInGameData_Surface::blend(const tWPData* data, float blendFactor)
{
    tWPData_Surface* rhs = (tWPData_Surface*)data;
    debugBlend();
    blendFactor = blendFactor * blendFactor;
    m_SnowSparkleDensity = blendFactor * rhs->m_SnowSparkleDensity + (1.0f - blendFactor) * m_SnowSparkleDensity;
    m_lastSnowSparkleDensity = rhs->m_SnowSparkleDensity;
    debugBlend();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", blend__22tWPInGameData_LightingPC7tWPDataf);
#ifdef SKIP_ASM
/**
 * Blends the lighting values towards a region's data.
 *
 * The four irradiance names (light, shadow, tunnel, object) are copied from the region as they are, not blended, and
 * their m_last copies are left alone. With b = factor squared, the ambient and rim light intensity offsets become b *
 * target + (1 - b) * current and their m_last copies take the targets. Calls the empty virtual at vtable +0x218
 * before and after.
 *
 * @param data  the region's tWPData_Lighting (On Tour const tWPData* rhs)
 * @param blendFactor  the blend factor, squared before use (On Tour blend)
 */
void tWPInGameData_Lighting::blend(const tWPData* data, float blendFactor)
{
    tWPData_Lighting* rhs = (tWPData_Lighting*)data;
    debugBlend();
    blendFactor = blendFactor * blendFactor;
    m_LightIrradianceName = rhs->m_LightIrradianceName;
    m_ShadowIrradianceName = rhs->m_ShadowIrradianceName;
    m_TunnelIrradianceName = rhs->m_TunnelIrradianceName;
    m_ObjectIrradianceName = rhs->m_ObjectIrradianceName;
    m_AmbientLightIntensityOffset = blendFactor * rhs->m_AmbientLightIntensityOffset +
            (1.0f - blendFactor) * m_AmbientLightIntensityOffset;
    m_lastAmbientLightIntensityOffset = rhs->m_AmbientLightIntensityOffset;
    m_RimLightIntensityOffset = blendFactor * rhs->m_RimLightIntensityOffset +
            (1.0f - blendFactor) * m_RimLightIntensityOffset;
    m_lastRimLightIntensityOffset = rhs->m_RimLightIntensityOffset;
    debugBlend();
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", blend__21tWPInGameData_WeatherPC7tWPDataf);
#ifdef SKIP_ASM
// Environment property blend: w^2 blend of all 19 current values toward the
// incoming set, which is then stored as the target.
/**
 * Blends the 19 weather values towards a region's data.
 *
 * With b = factor squared, snow intensity, flake size, wind intensity and rotation, player wind, temperature,
 * flurries, snow gravity, fluff intensity and fluff wind, lightning chance and the snow-flake and fluff ARGB colours
 * each become b * target + (1 - b) * current, and each m_last copy takes the target. Calls the empty virtual at
 * vtable +0x218 before and after.
 *
 * @param data  the region's tWPData_Weather (On Tour const tWPData* rhs)
 * @param blendFactor  the blend factor, squared before use (On Tour blend)
 */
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
/**
 * Blends the danger values towards a region's data.
 *
 * With b = factor squared, m_Level (an int, computed in float and truncated) and m_PointRate become b * target + (1 -
 * b) * current, and m_lastLevel / m_lastPointRate take the targets. Calls the empty virtual at vtable +0x218 before
 * and after.
 *
 * @param data  the region's tWPData_Danger (On Tour const tWPData* rhs)
 * @param blendFactor  the blend factor, squared before use (On Tour blend)
 */
void tWPInGameData_Danger::blend(const tWPData* data, float blendFactor)
{
    tWPData_Danger* rhs = (tWPData_Danger*)data;
    debugBlend();
    blendFactor = blendFactor * blendFactor;
    m_Level = (int)(blendFactor * (float)rhs->m_Level + (1.0f - blendFactor) * (float)m_Level);
    m_lastLevel = rhs->m_Level;
    m_PointRate = blendFactor * rhs->m_PointRate + (1.0f - blendFactor) * m_PointRate;
    m_lastPointRate = rhs->m_PointRate;
    debugBlend();
}
#endif

/**
 * Does nothing: slot 67 of tWPInGameData_MusicTrigger's vtable tWPInGameData_MusicTrigger_vtbl, the slot the class's blend
 * (tWPInGameData_MusicTrigger::blend) calls before and after blending.
 */
void tWPInGameData_MusicTrigger::debugBlend() {
}

/**
 * Does nothing: slot 67 of tWPInGameData_Ambience's vtable tWPInGameData_Ambience_vtbl, the slot the class's blend
 * (tWPInGameData_Ambience::blend) calls before and after blending.
 */
void tWPInGameData_Ambience::debugBlend() {
}

/**
 * Does nothing: slot 67 of tWPInGameData_Camera's vtable tWPInGameData_Camera_vtbl, the slot the class's blend
 * (tWPInGameData_Camera::blend) calls before and after blending.
 */
void tWPInGameData_Camera::debugBlend() {
}

/**
 * Does nothing: slot 67 of tWPInGameData_Danger's vtable tWPInGameData_Danger_vtbl, the slot the class's blend
 * (tWPInGameData_Danger::blend) calls before and after blending.
 */
void tWPInGameData_Danger::debugBlend() {
}

/**
 * Does nothing: slot 67 of tWPInGameData_Fog's vtable tWPInGameData_Fog_vtbl, the slot the class's blend (tWPInGameData_Fog::blend)
 * calls before and after blending.
 */
void tWPInGameData_Fog::debugBlend() {
}

/**
 * Does nothing: slot 67 of tWPInGameData_LightGlow's vtable tWPInGameData_LightGlow_vtbl, the slot the class's blend
 * (tWPInGameData_LightGlow::blend) calls before and after blending.
 */
void tWPInGameData_LightGlow::debugBlend() {
}

/**
 * Does nothing: slot 67 of tWPInGameData_Lighting's vtable tWPInGameData_Lighting_vtbl, the slot the class's blend
 * (tWPInGameData_Lighting::blend) calls before and after blending.
 */
void tWPInGameData_Lighting::debugBlend() {
}

/**
 * Does nothing: slot 67 of tWPInGameData_Mix's vtable tWPInGameData_Mix_vtbl, the slot the class's blend (tWPInGameData_Mix::blend)
 * calls before and after blending.
 */
void tWPInGameData_Mix::debugBlend() {
}

/**
 * Does nothing: slot 67 of tWPInGameData_ScreenTint's vtable tWPInGameData_ScreenTint_vtbl, the slot the class's blend
 * (tWPInGameData_ScreenTint::blend) calls before and after blending.
 */
void tWPInGameData_ScreenTint::debugBlend() {
}

/**
 * Does nothing: slot 67 of tWPInGameData_SkyBox's vtable tWPInGameData_SkyBox_vtbl, the slot the class's blend
 * (tWPInGameData_SkyBox::blend) calls before and after blending.
 */
void tWPInGameData_SkyBox::debugBlend() {
}

/**
 * Does nothing: slot 67 of tWPInGameData_Speech's vtable tWPInGameData_Speech_vtbl, the slot the class's blend
 * (tWPInGameData_Speech::blend) calls before and after blending.
 */
void tWPInGameData_Speech::debugBlend() {
}

/**
 * Does nothing: slot 67 of tWPInGameData_Sun's vtable tWPInGameData_Sun_vtbl, the slot the class's blend (tWPInGameData_Sun::blend)
 * calls before and after blending.
 */
void tWPInGameData_Sun::debugBlend() {
}

/**
 * Does nothing: slot 67 of tWPInGameData_Surface's vtable tWPInGameData_Surface_vtbl, the slot the class's blend
 * (tWPInGameData_Surface::blend) calls before and after blending.
 */
void tWPInGameData_Surface::debugBlend() {
}

/**
 * Does nothing: slot 67 of tWPInGameData_Weather's vtable tWPInGameData_Weather_vtbl, the slot the class's blend
 * (tWPInGameData_Weather::blend) calls before and after blending.
 */
void tWPInGameData_Weather::debugBlend() {
}

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", isEqual__26tWPInGameData_MusicTriggerPC7tWPData);
#ifdef SKIP_ASM
/**
 * Returns whether m_Type and m_Value (ints) equal the region data's two values (at +4 and +8); the m_last copies are
 * not compared.
 *
 * Slot 68 of tWPInGameData_MusicTrigger's vtable tWPInGameData_MusicTrigger_vtbl; the world-painter query calls it with the region's data.
 *
 * @param data  the region's tWPData_MusicTrigger (its values start at +4, after tWPData's own word)
 * @return true if every value matches
 */
bool tWPInGameData_MusicTrigger::isEqual(const tWPData* data)
{
    tWPData_MusicTrigger* rhs = (tWPData_MusicTrigger*)data;
    if ((m_Type) != (rhs->m_Type)) {
        return false;
    }
    return (m_Value) == (rhs->m_Value);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", isEqual__17tWPInGameData_MixPC7tWPData);
#ifdef SKIP_ASM
/**
 * Returns whether m_MixPreset equals the region data's preset (at +4); the m_last copies are not compared.
 *
 * Slot 68 of tWPInGameData_Mix's vtable tWPInGameData_Mix_vtbl; the world-painter query calls it with the region's data.
 *
 * @param data  the region's tWPData_Mix (its values start at +4, after tWPData's own word)
 * @return true if every value matches
 */
bool tWPInGameData_Mix::isEqual(const tWPData* data)
{
    tWPData_Mix* rhs = (tWPData_Mix*)data;
    return (m_MixPreset) == (rhs->m_MixPreset);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", isEqual__22tWPInGameData_AmbiencePC7tWPData);
#ifdef SKIP_ASM
/**
 * Returns whether m_BankID equals the region data's bank id (at +4); the m_last copies are not compared.
 *
 * Slot 68 of tWPInGameData_Ambience's vtable tWPInGameData_Ambience_vtbl; the world-painter query calls it with the region's data.
 *
 * @param data  the region's tWPData_Ambience (its values start at +4, after tWPData's own word)
 * @return true if every value matches
 */
bool tWPInGameData_Ambience::isEqual(const tWPData* data)
{
    tWPData_Ambience* rhs = (tWPData_Ambience*)data;
    return (m_BankID) == (rhs->m_BankID);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", isEqual__20tWPInGameData_SpeechPC7tWPData);
#ifdef SKIP_ASM
/**
 * Returns whether m_SpeechID equals the region data's speech id (at +4); the m_last copies are not compared.
 *
 * Slot 68 of tWPInGameData_Speech's vtable tWPInGameData_Speech_vtbl; the world-painter query calls it with the region's data.
 *
 * @param data  the region's tWPData_Speech (its values start at +4, after tWPData's own word)
 * @return true if every value matches
 */
bool tWPInGameData_Speech::isEqual(const tWPData* data)
{
    tWPData_Speech* rhs = (tWPData_Speech*)data;
    return (m_SpeechID) == (rhs->m_SpeechID);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", isEqual__20tWPInGameData_CameraPC7tWPData);
#ifdef SKIP_ASM
/**
 * Returns whether m_DrawDistance equals the region data's draw distance (at +4); the m_last copies are not compared.
 *
 * Slot 68 of tWPInGameData_Camera's vtable tWPInGameData_Camera_vtbl; the world-painter query calls it with the region's data.
 *
 * @param data  the region's tWPData_Camera (its values start at +4, after tWPData's own word)
 * @return 1 if every value matches, else 0
 */
bool tWPInGameData_Camera::isEqual(const tWPData* data)
{
    tWPData_Camera* rhs = (tWPData_Camera*)data;
    int var_2;

    var_2 = 0;
    if ((m_DrawDistance) == (rhs->m_DrawDistance)) {
        var_2 = 1;
    }
    return var_2;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", isEqual__17tWPInGameData_FogPC7tWPData);
#ifdef SKIP_ASM
/**
 * Returns whether m_FogDensity, m_FogNear, m_FogFar and m_FogColourR/G/B all equal the region data's six floats (from
 * +4); the m_last copies are not compared.
 *
 * Slot 68 of tWPInGameData_Fog's vtable tWPInGameData_Fog_vtbl; the world-painter query calls it with the region's data.
 *
 * @param data  the region's tWPData_Fog (its values start at +4, after tWPData's own word)
 * @return true if every value matches
 */
bool tWPInGameData_Fog::isEqual(const tWPData* data)
{
    tWPData_Fog* rhs = (tWPData_Fog*)data;
    if (m_FogDensity != rhs->m_FogDensity) return false;
    if (m_FogNear != rhs->m_FogNear) return false;
    if (m_FogFar != rhs->m_FogFar) return false;
    if (m_FogColourR != rhs->m_FogColourR) return false;
    if (m_FogColourG != rhs->m_FogColourG) return false;
    if (m_FogColourB != rhs->m_FogColourB) return false;
    return true;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", isEqual__23tWPInGameData_LightGlowPC7tWPData);
#ifdef SKIP_ASM
/**
 * Returns whether the seven current light-glow values (m_LightGlowCutoff .. m_LightGlowBlend3) all equal the region
 * data's (from +4); the m_last copies are not compared.
 *
 * Slot 68 of tWPInGameData_LightGlow's vtable tWPInGameData_LightGlow_vtbl; the world-painter query calls it with the region's data.
 *
 * @param data  the region's tWPData_LightGlow (its values start at +4, after tWPData's own word)
 * @return true if every value matches
 */
bool tWPInGameData_LightGlow::isEqual(const tWPData* data)
{
    tWPData_LightGlow* rhs = (tWPData_LightGlow*)data;
    if (m_LightGlowCutoff != rhs->m_LightGlowCutoff) return false;
    if (m_LightGlowCutoffScale != rhs->m_LightGlowCutoffScale) return false;
    if (m_LightGlowCopyIntensity != rhs->m_LightGlowCopyIntensity) return false;
    if (m_LightGlowSourceIntensity != rhs->m_LightGlowSourceIntensity) return false;
    if (m_LightGlowFrameIntensity != rhs->m_LightGlowFrameIntensity) return false;
    if (m_LightGlowBlend2 != rhs->m_LightGlowBlend2) return false;
    if (m_LightGlowBlend3 != rhs->m_LightGlowBlend3) return false;
    return true;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", isEqual__24tWPInGameData_ScreenTintPC7tWPData);
#ifdef SKIP_ASM
/**
 * Returns whether m_ScreenTintScaleR/G/B and m_ScreenTintOffsetR/G/B all equal the region data's six floats (from +4);
 * the m_last copies are not compared.
 *
 * Slot 68 of tWPInGameData_ScreenTint's vtable tWPInGameData_ScreenTint_vtbl; the world-painter query calls it with the region's data.
 *
 * @param data  the region's tWPData_ScreenTint (its values start at +4, after tWPData's own word)
 * @return true if every value matches
 */
bool tWPInGameData_ScreenTint::isEqual(const tWPData* data)
{
    tWPData_ScreenTint* rhs = (tWPData_ScreenTint*)data;
    if (m_ScreenTintScaleR != rhs->m_ScreenTintScaleR) return false;
    if (m_ScreenTintScaleG != rhs->m_ScreenTintScaleG) return false;
    if (m_ScreenTintScaleB != rhs->m_ScreenTintScaleB) return false;
    if (m_ScreenTintOffsetR != rhs->m_ScreenTintOffsetR) return false;
    if (m_ScreenTintOffsetG != rhs->m_ScreenTintOffsetG) return false;
    if (m_ScreenTintOffsetB != rhs->m_ScreenTintOffsetB) return false;
    return true;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", isEqual__20tWPInGameData_SkyBoxPC7tWPData);
#ifdef SKIP_ASM
/**
 * Returns whether m_SkyBoxRotation equals the region data's rotation (at +4); the m_last copies are not compared.
 *
 * Slot 68 of tWPInGameData_SkyBox's vtable tWPInGameData_SkyBox_vtbl; the world-painter query calls it with the region's data.
 *
 * @param data  the region's tWPData_SkyBox (its values start at +4, after tWPData's own word)
 * @return 1 if every value matches, else 0
 */
bool tWPInGameData_SkyBox::isEqual(const tWPData* data)
{
    tWPData_SkyBox* rhs = (tWPData_SkyBox*)data;
    int var_2;

    var_2 = 0;
    if ((m_SkyBoxRotation) == (rhs->m_SkyBoxRotation)) {
        var_2 = 1;
    }
    return var_2;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", isEqual__17tWPInGameData_SunPC7tWPData);
#ifdef SKIP_ASM
/**
 * Returns whether the nine current sun values (m_SunPitchOffset .. m_SunRadius; m_SunType compared as an int) all equal
 * the region data's (from +4); the m_last copies are not compared.
 *
 * Slot 68 of tWPInGameData_Sun's vtable tWPInGameData_Sun_vtbl; the world-painter query calls it with the region's data.
 *
 * @param data  the region's tWPData_Sun (its values start at +4, after tWPData's own word)
 * @return true if every value matches
 */
bool tWPInGameData_Sun::isEqual(const tWPData* data)
{
    tWPData_Sun* rhs = (tWPData_Sun*)data;
    if (m_SunPitchOffset != rhs->m_SunPitchOffset) return false;
    if (m_SunYawOffset != rhs->m_SunYawOffset) return false;
    if (m_SunColorR != rhs->m_SunColorR) return false;
    if (m_SunColorG != rhs->m_SunColorG) return false;
    if (m_SunColorB != rhs->m_SunColorB) return false;
    if (m_SunIntensity != rhs->m_SunIntensity) return false;
    if (m_SunType != rhs->m_SunType) return false;
    if (m_LensIntensity != rhs->m_LensIntensity) return false;
    if (m_SunRadius != rhs->m_SunRadius) return false;
    return true;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", isEqual__21tWPInGameData_SurfacePC7tWPData);
#ifdef SKIP_ASM
/**
 * Returns whether m_SnowSparkleDensity equals the region data's sparkle density (at +4); the m_last copies are not
 * compared.
 *
 * Slot 68 of tWPInGameData_Surface's vtable tWPInGameData_Surface_vtbl; the world-painter query calls it with the region's data.
 *
 * @param data  the region's tWPData_Surface (its values start at +4, after tWPData's own word)
 * @return 1 if every value matches, else 0
 */
bool tWPInGameData_Surface::isEqual(const tWPData* data)
{
    tWPData_Surface* rhs = (tWPData_Surface*)data;
    int var_2;

    var_2 = 0;
    if ((m_SnowSparkleDensity) == (rhs->m_SnowSparkleDensity)) {
        var_2 = 1;
    }
    return var_2;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", isEqual__22tWPInGameData_LightingPC7tWPData);
#ifdef SKIP_ASM
extern "C" int tWPNameField_operatorNotEqual_DE30(char *, char *) __asm__("operatorNotEqual__12tWPNameFieldP12tWPNameField");
/**
 * Returns whether the four current irradiance names (compared with tWPNameField::operatorNotEqual, the tWPNameField inequality test,
 * against the region data's names at +4, +0xC, +0x14 and +0x1C) and m_AmbientLightIntensityOffset and
 * m_RimLightIntensityOffset (against +0x24 and +0x28) all match; the m_last copies are not compared.
 *
 * Slot 68 of tWPInGameData_Lighting's vtable tWPInGameData_Lighting_vtbl; the world-painter query calls it with the region's data.
 *
 * @param data  the region's tWPData_Lighting (its values start at +4, after tWPData's own word)
 * @return true if every value matches
 */
bool tWPInGameData_Lighting::isEqual(const tWPData* data)
{
    tWPData_Lighting* rhs = (tWPData_Lighting*)data;
    if (tWPNameField_operatorNotEqual_DE30((char*)&m_LightIrradianceName, (char*)&rhs->m_LightIrradianceName)) return false;
    if (tWPNameField_operatorNotEqual_DE30((char*)&m_ShadowIrradianceName, (char*)&rhs->m_ShadowIrradianceName)) return false;
    if (tWPNameField_operatorNotEqual_DE30((char*)&m_TunnelIrradianceName, (char*)&rhs->m_TunnelIrradianceName)) return false;
    if (tWPNameField_operatorNotEqual_DE30((char*)&m_ObjectIrradianceName, (char*)&rhs->m_ObjectIrradianceName)) return false;
    if (m_AmbientLightIntensityOffset != rhs->m_AmbientLightIntensityOffset) return false;
    if (m_RimLightIntensityOffset != rhs->m_RimLightIntensityOffset) return false;
    return true;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", isEqual__21tWPInGameData_WeatherPC7tWPData);
#ifdef SKIP_ASM
/**
 * Returns whether all nineteen current weather values (m_SnowIntensity .. m_SnowFluffColourB) equal the region data's
 * (from +4); the m_last copies are not compared.
 *
 * Slot 68 of tWPInGameData_Weather's vtable tWPInGameData_Weather_vtbl; the world-painter query calls it with the region's data.
 *
 * @param data  the region's tWPData_Weather, viewed as rhs (its values start at +4, after tWPData's own word)
 * @return true if every value matches
 */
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
/**
 * Returns whether m_Level (an int) and m_PointRate equal the region data's (at +4 and +8); the m_last copies are not
 * compared.
 *
 * Slot 68 of tWPInGameData_Danger's vtable tWPInGameData_Danger_vtbl; the world-painter query calls it with the region's data.
 *
 * @param data  the region's tWPData_Danger (its values start at +4, after tWPData's own word)
 * @return true if every value matches
 */
bool tWPInGameData_Danger::isEqual(const tWPData* data)
{
    tWPData_Danger* rhs = (tWPData_Danger*)data;
    if ((m_Level) != (rhs->m_Level)) {
        return false;
    }
    if ((m_PointRate) != (rhs->m_PointRate)) {
        return false;
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", setDefaults__26tWPInGameData_MusicTrigger);
#ifdef SKIP_ASM
/**
 * Resets the current values to the constructor's defaults: m_Type and m_Value to -1; the m_last copies are left alone.
 *
 * Also sets m_wpTravelDistance to 0 (the constructor and cWorldPainterQuery::reset use -99999.0f). Slot 69 of
 * tWPInGameData_MusicTrigger's vtable tWPInGameData_MusicTrigger_vtbl.
 */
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
/**
 * Resets the current values to the constructor's defaults: m_MixPreset to -1; the m_last copies are left alone.
 *
 * Also sets m_wpTravelDistance to 0 (the constructor and cWorldPainterQuery::reset use -99999.0f). Slot 69 of
 * tWPInGameData_Mix's vtable tWPInGameData_Mix_vtbl.
 */
void tWPInGameData_Mix::setDefaults()
{
    m_wpTravelDistance = 0.0f;
    m_MixPreset = -1;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", setDefaults__22tWPInGameData_Ambience);
#ifdef SKIP_ASM
/**
 * Resets the current values to the constructor's defaults: m_BankID to -1; the m_last copies are left alone.
 *
 * Also sets m_wpTravelDistance to 0 (the constructor and cWorldPainterQuery::reset use -99999.0f). Slot 69 of
 * tWPInGameData_Ambience's vtable tWPInGameData_Ambience_vtbl.
 */
void tWPInGameData_Ambience::setDefaults()
{
    m_wpTravelDistance = 0.0f;
    m_BankID = -1;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", setDefaults__20tWPInGameData_Speech);
#ifdef SKIP_ASM
/**
 * Resets the current values to the constructor's defaults: m_SpeechID to -1; the m_last copies are left alone.
 *
 * Also sets m_wpTravelDistance to 0 (the constructor and cWorldPainterQuery::reset use -99999.0f). Slot 69 of
 * tWPInGameData_Speech's vtable tWPInGameData_Speech_vtbl.
 */
void tWPInGameData_Speech::setDefaults()
{
    m_wpTravelDistance = 0.0f;
    m_SpeechID = -1;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", setDefaults__20tWPInGameData_Camera);
#ifdef SKIP_ASM
/**
 * Resets the current values to the constructor's defaults: m_DrawDistance to 30000.0f; the m_last copies are left
 * alone.
 *
 * Also sets m_wpTravelDistance to 0 (the constructor and cWorldPainterQuery::reset use -99999.0f). Slot 69 of
 * tWPInGameData_Camera's vtable tWPInGameData_Camera_vtbl.
 */
void tWPInGameData_Camera::setDefaults()
{
    m_wpTravelDistance = 0.0f;
    m_DrawDistance = 30000.0f;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", setDefaults__17tWPInGameData_Fog);
#ifdef SKIP_ASM
/**
 * Resets the current values to the constructor's defaults: m_FogDensity to 0, m_FogNear to 3000, m_FogFar to 30000 and
 * the fog colour to (0.43, 0.55, 0.71); the m_last copies are left alone.
 *
 * Also sets m_wpTravelDistance to 0 (the constructor and cWorldPainterQuery::reset use -99999.0f). Slot 69 of
 * tWPInGameData_Fog's vtable tWPInGameData_Fog_vtbl.
 */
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
/**
 * Resets the current values to the constructor's defaults: m_LightGlowCutoff, m_LightGlowCutoffScale,
 * m_LightGlowCopyIntensity, m_LightGlowSourceIntensity and m_LightGlowFrameIntensity to 1.0f and m_LightGlowBlend2 and
 * m_LightGlowBlend3 to 0; the m_last copies are left alone.
 *
 * Also sets m_wpTravelDistance to 0 (the constructor and cWorldPainterQuery::reset use -99999.0f). Slot 69 of
 * tWPInGameData_LightGlow's vtable tWPInGameData_LightGlow_vtbl.
 */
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
/**
 * Resets the current values to the constructor's defaults: the tint scale (R, G, B) to 1.0f and the tint offset (R, G,
 * B) to 0; the m_last copies are left alone.
 *
 * Also sets m_wpTravelDistance to 0 (the constructor and cWorldPainterQuery::reset use -99999.0f). Slot 69 of
 * tWPInGameData_ScreenTint's vtable tWPInGameData_ScreenTint_vtbl.
 */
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
/**
 * Resets the current values to the constructor's defaults: m_SkyBoxRotation to 0; the m_last copies are left alone.
 *
 * Also sets m_wpTravelDistance to 0 (the constructor and cWorldPainterQuery::reset use -99999.0f). Slot 69 of
 * tWPInGameData_SkyBox's vtable tWPInGameData_SkyBox_vtbl.
 */
void tWPInGameData_SkyBox::setDefaults()
{
    m_SkyBoxRotation = 0.0f;
    m_wpTravelDistance = 0.0f;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", setDefaults__17tWPInGameData_Sun);
#ifdef SKIP_ASM
/**
 * Resets the current values to the constructor's defaults: m_SunPitchOffset and m_SunYawOffset to 0, the sun colour (R,
 * G, B), m_SunIntensity, m_LensIntensity and m_SunRadius to 1.0f, and m_SunType to 0; the m_last copies are left alone.
 *
 * Also sets m_wpTravelDistance to 0 (the constructor and cWorldPainterQuery::reset use -99999.0f). Slot 69 of
 * tWPInGameData_Sun's vtable tWPInGameData_Sun_vtbl.
 */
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
/**
 * Resets the current values to the constructor's defaults: m_SnowSparkleDensity to 1.0f; the m_last copies are left
 * alone.
 *
 * Also sets m_wpTravelDistance to 0 (the constructor and cWorldPainterQuery::reset use -99999.0f). Slot 69 of
 * tWPInGameData_Surface's vtable tWPInGameData_Surface_vtbl.
 */
void tWPInGameData_Surface::setDefaults()
{
    m_wpTravelDistance = 0.0f;
    m_SnowSparkleDensity = 1.0f;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", setDefaults__22tWPInGameData_Lighting);
#ifdef SKIP_ASM
/**
 * Resets the current values to the constructor's defaults: the four irradiance names to the null name kNullNameField,
 * m_AmbientLightIntensityOffset to 1.0f and m_RimLightIntensityOffset to 0.75f; the m_last copies are left alone.
 *
 * Also sets m_wpTravelDistance to 0 (the constructor and cWorldPainterQuery::reset use -99999.0f). Slot 69 of
 * tWPInGameData_Lighting's vtable tWPInGameData_Lighting_vtbl.
 */
void tWPInGameData_Lighting::setDefaults()
{
    (*(&m_LightIrradianceName)) = kNullNameField_worldpainterquery;
    (*(&m_ShadowIrradianceName)) = kNullNameField_worldpainterquery;
    (*(&m_TunnelIrradianceName)) = kNullNameField_worldpainterquery;
    (*(&m_ObjectIrradianceName)) = kNullNameField_worldpainterquery;
    m_AmbientLightIntensityOffset = 1.0f;
    m_RimLightIntensityOffset = 0.75f;
    m_wpTravelDistance = 0.0f;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", setDefaults__21tWPInGameData_Weather);
#ifdef SKIP_ASM
/**
 * Resets the current values to the constructor's defaults: m_FlakeSize 6, m_Temperature 10, m_SnowFlurries,
 * m_SnowGravityMultiplier and the snow-flake and snow-fluff colours 1 except m_SnowFluffColourA 0.06, and the other
 * weather values 0; the m_last copies are left alone.
 *
 * Also sets m_wpTravelDistance to 0 (the constructor and cWorldPainterQuery::reset use -99999.0f). Slot 69 of
 * tWPInGameData_Weather's vtable tWPInGameData_Weather_vtbl.
 */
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
/**
 * Resets the current values to the constructor's defaults: m_Level and m_PointRate to 0; the m_last copies are left
 * alone.
 *
 * Also sets m_wpTravelDistance to 0 (the constructor and cWorldPainterQuery::reset use -99999.0f). Slot 69 of
 * tWPInGameData_Danger's vtable tWPInGameData_Danger_vtbl.
 */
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
/**
 * Restores the music-trigger values from a replay frame.
 *
 * Reads 4 bytes into m_Type, then 4 into m_wpTravelDistance (+0x0), then m_Value and m_wpTravelDistance again,
 * through the frame's slot 2 (read). The m_last targets are not restored; the writer stores the travel distance in
 * their place.
 *
 * @param frame  the replay frame to read from (On Tour cReplayFramePtr* data)
 */
void tWPInGameData_MusicTrigger::readFromReplayFrame(cReplayFramePtr* frame)
{
    frame->read((char*)&m_Type, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_Value, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", readFromReplayFrame__17tWPInGameData_MixP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Reads m_MixPreset and then m_wpTravelDistance (4 bytes each) back from a replay frame through the frame's virtual
 * read (slot 2 of its vtable, cReplayFramePtr::read for a cReplayFramePtr).
 *
 * Slot 65 of tWPInGameData_Mix's vtable tWPInGameData_Mix_vtbl; the order matches the class's writeToReplayFrame (tWPInGameData_Mix::writeToReplayFrame).
 *
 * @param frame  the replay frame (a cReplayFramePtr)
 */
void tWPInGameData_Mix::readFromReplayFrame(cReplayFramePtr* frame)
{
    frame->read((char*)&m_MixPreset, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", readFromReplayFrame__22tWPInGameData_AmbienceP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Reads m_BankID and then m_wpTravelDistance (4 bytes each) back from a replay frame through the frame's virtual read
 * (slot 2 of its vtable, cReplayFramePtr::read for a cReplayFramePtr).
 *
 * Slot 65 of tWPInGameData_Ambience's vtable tWPInGameData_Ambience_vtbl; the order matches the class's writeToReplayFrame
 * (tWPInGameData_Ambience::writeToReplayFrame).
 *
 * @param frame  the replay frame (a cReplayFramePtr)
 */
void tWPInGameData_Ambience::readFromReplayFrame(cReplayFramePtr* frame)
{
    frame->read((char*)&m_BankID, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", readFromReplayFrame__20tWPInGameData_SpeechP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Reads m_SpeechID and then m_wpTravelDistance (4 bytes each) back from a replay frame through the frame's virtual read
 * (slot 2 of its vtable, cReplayFramePtr::read for a cReplayFramePtr).
 *
 * Slot 65 of tWPInGameData_Speech's vtable tWPInGameData_Speech_vtbl; the order matches the class's writeToReplayFrame
 * (tWPInGameData_Speech::writeToReplayFrame).
 *
 * @param frame  the replay frame (a cReplayFramePtr)
 */
void tWPInGameData_Speech::readFromReplayFrame(cReplayFramePtr* frame)
{
    frame->read((char*)&m_SpeechID, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", readFromReplayFrame__20tWPInGameData_CameraP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Reads m_DrawDistance and then m_wpTravelDistance (4 bytes each) back from a replay frame through the frame's virtual
 * read (slot 2 of its vtable, cReplayFramePtr::read for a cReplayFramePtr).
 *
 * Slot 65 of tWPInGameData_Camera's vtable tWPInGameData_Camera_vtbl; the order matches the class's writeToReplayFrame
 * (tWPInGameData_Camera::writeToReplayFrame).
 *
 * @param frame  the replay frame (a cReplayFramePtr)
 */
void tWPInGameData_Camera::readFromReplayFrame(cReplayFramePtr* frame)
{
    frame->read((char*)&m_DrawDistance, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", readFromReplayFrame__17tWPInGameData_FogP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Restores the six fog values from a replay frame.
 *
 * For density, near, far and colour R/G/B in turn, reads 4 bytes into the value and 4 into m_wpTravelDistance (+0x0),
 * through the frame's slot 2 (read); the m_last targets are not restored.
 *
 * @param frame  the replay frame to read from (On Tour cReplayFramePtr* data)
 */
void tWPInGameData_Fog::readFromReplayFrame(cReplayFramePtr* frame)
{
    frame->read((char*)&m_FogDensity, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_FogNear, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_FogFar, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_FogColourR, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_FogColourG, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_FogColourB, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", readFromReplayFrame__23tWPInGameData_LightGlowP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Restores the seven light-glow values from a replay frame.
 *
 * For each value (+0x8 to +0x38 in steps of 8) reads 4 bytes into it and 4 into m_wpTravelDistance (+0x0), through
 * the frame's slot 2 (read); the m_last targets are not restored.
 *
 * @param frame  the replay frame to read from (On Tour cReplayFramePtr* data)
 */
void tWPInGameData_LightGlow::readFromReplayFrame(cReplayFramePtr* frame)
{
    frame->read((char*)&m_LightGlowCutoff, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_LightGlowCutoffScale, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_LightGlowCopyIntensity, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_LightGlowSourceIntensity, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_LightGlowFrameIntensity, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_LightGlowBlend2, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_LightGlowBlend3, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", readFromReplayFrame__24tWPInGameData_ScreenTintP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Restores the six screen-tint values from a replay frame.
 *
 * For scale R/G/B and offset R/G/B in turn, reads 4 bytes into the value and 4 into m_wpTravelDistance (+0x0),
 * through the frame's slot 2 (read); the m_last targets are not restored.
 *
 * @param frame  the replay frame to read from (On Tour cReplayFramePtr* data)
 */
void tWPInGameData_ScreenTint::readFromReplayFrame(cReplayFramePtr* frame)
{
    frame->read((char*)&m_ScreenTintScaleR, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_ScreenTintScaleG, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_ScreenTintScaleB, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_ScreenTintOffsetR, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_ScreenTintOffsetG, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_ScreenTintOffsetB, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", readFromReplayFrame__20tWPInGameData_SkyBoxP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Reads m_SkyBoxRotation and then m_wpTravelDistance (4 bytes each) back from a replay frame through the frame's
 * virtual read (slot 2 of its vtable, cReplayFramePtr::read for a cReplayFramePtr).
 *
 * Slot 65 of tWPInGameData_SkyBox's vtable tWPInGameData_SkyBox_vtbl; the order matches the class's writeToReplayFrame
 * (tWPInGameData_SkyBox::writeToReplayFrame).
 *
 * @param frame  the replay frame (a cReplayFramePtr)
 */
void tWPInGameData_SkyBox::readFromReplayFrame(cReplayFramePtr* frame)
{
    frame->read((char*)&m_SkyBoxRotation, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", readFromReplayFrame__17tWPInGameData_SunP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Restores the nine sun values from a replay frame.
 *
 * For pitch, yaw, colour R/G/B, intensity, type, lens intensity and radius in turn, reads 4 bytes into the value and
 * 4 into m_wpTravelDistance (+0x0), through the frame's slot 2 (read); the m_last targets are not restored.
 *
 * @param frame  the replay frame to read from (On Tour cReplayFramePtr* data)
 */
void tWPInGameData_Sun::readFromReplayFrame(cReplayFramePtr* frame)
{
    frame->read((char*)&m_SunPitchOffset, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_SunYawOffset, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_SunColorR, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_SunColorG, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_SunColorB, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_SunIntensity, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_SunType, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_LensIntensity, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_SunRadius, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", readFromReplayFrame__21tWPInGameData_SurfaceP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Reads m_SnowSparkleDensity and then m_wpTravelDistance (4 bytes each) back from a replay frame through the frame's
 * virtual read (slot 2 of its vtable, cReplayFramePtr::read for a cReplayFramePtr).
 *
 * Slot 65 of tWPInGameData_Surface's vtable tWPInGameData_Surface_vtbl; the order matches the class's writeToReplayFrame
 * (tWPInGameData_Surface::writeToReplayFrame).
 *
 * @param frame  the replay frame (a cReplayFramePtr)
 */
void tWPInGameData_Surface::readFromReplayFrame(cReplayFramePtr* frame)
{
    frame->read((char*)&m_SnowSparkleDensity, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", readFromReplayFrame__22tWPInGameData_LightingP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Restores the lighting values from a replay frame.
 *
 * Reads the four 8-byte irradiance names (+0x8, +0x18, +0x28, +0x38) and the ambient and rim intensity offsets
 * (+0x48, +0x50), each followed by 4 bytes into m_wpTravelDistance (+0x0), through the frame's slot 2 (read); the
 * m_last targets are not restored.
 *
 * @param frame  the replay frame to read from (On Tour cReplayFramePtr* data)
 */
void tWPInGameData_Lighting::readFromReplayFrame(cReplayFramePtr* frame)
{
    frame->read((char*)&m_LightIrradianceName, 8);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_ShadowIrradianceName, 8);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_TunnelIrradianceName, 8);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_ObjectIrradianceName, 8);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_AmbientLightIntensityOffset, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_RimLightIntensityOffset, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", readFromReplayFrame__21tWPInGameData_WeatherP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Restores the 19 weather values from a replay frame.
 *
 * For each value (+0x8 to +0x98 in steps of 8) reads 4 bytes into it and 4 into m_wpTravelDistance (+0x0), through
 * the frame's slot 2 (read); the m_last targets are not restored.
 *
 * @param frame  the replay frame to read from (On Tour cReplayFramePtr* data)
 */
void tWPInGameData_Weather::readFromReplayFrame(cReplayFramePtr* frame)
{
    frame->read((char*)&m_SnowIntensity, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_FlakeSize, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_WindIntensity, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_WindRotation, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_PlayerWindIntensity, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_Temperature, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_SnowFlurries, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_SnowGravityMultiplier, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_SnowFluffItensity, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_SnowFluffWindIntensity, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_LightningChance, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_SnowFlakeColourA, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_SnowFlakeColourR, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_SnowFlakeColourG, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_SnowFlakeColourB, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_SnowFluffColourA, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_SnowFluffColourR, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_SnowFluffColourG, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_SnowFluffColourB, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", readFromReplayFrame__20tWPInGameData_DangerP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Restores the danger values from a replay frame.
 *
 * Reads 4 bytes into m_Level, 4 into m_wpTravelDistance (+0x0), then m_PointRate and m_wpTravelDistance again,
 * through the frame's slot 2 (read); the m_last targets are not restored.
 *
 * @param frame  the replay frame to read from (On Tour cReplayFramePtr* data)
 */
void tWPInGameData_Danger::readFromReplayFrame(cReplayFramePtr* frame)
{
    frame->read((char*)&m_Level, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
    frame->read((char*)&m_PointRate, 4);
    frame->read((char*)&m_wpTravelDistance, 4);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", writeToReplayFrame__C26tWPInGameData_MusicTriggerP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Saves the music-trigger values to a replay frame.
 *
 * Writes m_Type, m_wpTravelDistance (+0x0), m_Value and m_wpTravelDistance again, 4 bytes each, through the frame's
 * slot 1 (write). The m_last targets are not saved: the second word of each pair is always the travel distance.
 *
 * @param frame  the replay frame to write to (On Tour cReplayFramePtr* data)
 */
void tWPInGameData_MusicTrigger::writeToReplayFrame(cReplayFramePtr* frame) const
{
    frame->write((const char*)&m_Type, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_Value, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", writeToReplayFrame__C17tWPInGameData_MixP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Writes m_MixPreset and then m_wpTravelDistance (4 bytes each) to a replay frame through the frame's virtual write
 * (slot 1 of its vtable, cReplayFramePtr::write for a cReplayFramePtr).
 *
 * Slot 64 of tWPInGameData_Mix's vtable tWPInGameData_Mix_vtbl; tWPInGameData_Mix::readFromReplayFrame reads them back in the same order.
 *
 * @param frame  the replay frame (a cReplayFramePtr)
 */
void tWPInGameData_Mix::writeToReplayFrame(cReplayFramePtr* frame) const
{
    frame->write((const char*)&m_MixPreset, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", writeToReplayFrame__C22tWPInGameData_AmbienceP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Writes m_BankID and then m_wpTravelDistance (4 bytes each) to a replay frame through the frame's virtual write (slot
 * 1 of its vtable, cReplayFramePtr::write for a cReplayFramePtr).
 *
 * Slot 64 of tWPInGameData_Ambience's vtable tWPInGameData_Ambience_vtbl; tWPInGameData_Ambience::readFromReplayFrame reads them back in the same order.
 *
 * @param frame  the replay frame (a cReplayFramePtr)
 */
void tWPInGameData_Ambience::writeToReplayFrame(cReplayFramePtr* frame) const
{
    frame->write((const char*)&m_BankID, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", writeToReplayFrame__C20tWPInGameData_SpeechP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Writes m_SpeechID and then m_wpTravelDistance (4 bytes each) to a replay frame through the frame's virtual write
 * (slot 1 of its vtable, cReplayFramePtr::write for a cReplayFramePtr).
 *
 * Slot 64 of tWPInGameData_Speech's vtable tWPInGameData_Speech_vtbl; tWPInGameData_Speech::readFromReplayFrame reads them back in the same order.
 *
 * @param frame  the replay frame (a cReplayFramePtr)
 */
void tWPInGameData_Speech::writeToReplayFrame(cReplayFramePtr* frame) const
{
    frame->write((const char*)&m_SpeechID, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", writeToReplayFrame__C20tWPInGameData_CameraP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Writes m_DrawDistance and then m_wpTravelDistance (4 bytes each) to a replay frame through the frame's virtual write
 * (slot 1 of its vtable, cReplayFramePtr::write for a cReplayFramePtr).
 *
 * Slot 64 of tWPInGameData_Camera's vtable tWPInGameData_Camera_vtbl; tWPInGameData_Camera::readFromReplayFrame reads them back in the same order.
 *
 * @param frame  the replay frame (a cReplayFramePtr)
 */
void tWPInGameData_Camera::writeToReplayFrame(cReplayFramePtr* frame) const
{
    frame->write((const char*)&m_DrawDistance, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", writeToReplayFrame__C17tWPInGameData_FogP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Saves the six fog values to a replay frame.
 *
 * For density, near, far and colour R/G/B in turn, writes the value and then m_wpTravelDistance (+0x0), 4 bytes each,
 * through the frame's slot 1 (write); the m_last targets are not saved.
 *
 * @param frame  the replay frame to write to (On Tour cReplayFramePtr* data)
 */
void tWPInGameData_Fog::writeToReplayFrame(cReplayFramePtr* frame) const
{
    frame->write((const char*)&m_FogDensity, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_FogNear, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_FogFar, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_FogColourR, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_FogColourG, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_FogColourB, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", writeToReplayFrame__C23tWPInGameData_LightGlowP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Saves the seven light-glow values to a replay frame.
 *
 * For each value (+0x8 to +0x38 in steps of 8) writes it and then m_wpTravelDistance (+0x0), 4 bytes each, through
 * the frame's slot 1 (write); the m_last targets are not saved.
 *
 * @param frame  the replay frame to write to (On Tour cReplayFramePtr* data)
 */
void tWPInGameData_LightGlow::writeToReplayFrame(cReplayFramePtr* frame) const
{
    frame->write((const char*)&m_LightGlowCutoff, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_LightGlowCutoffScale, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_LightGlowCopyIntensity, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_LightGlowSourceIntensity, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_LightGlowFrameIntensity, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_LightGlowBlend2, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_LightGlowBlend3, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", writeToReplayFrame__C24tWPInGameData_ScreenTintP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Saves the six screen-tint values to a replay frame.
 *
 * For scale R/G/B and offset R/G/B in turn, writes the value and then m_wpTravelDistance (+0x0), 4 bytes each,
 * through the frame's slot 1 (write); the m_last targets are not saved.
 *
 * @param frame  the replay frame to write to (On Tour cReplayFramePtr* data)
 */
void tWPInGameData_ScreenTint::writeToReplayFrame(cReplayFramePtr* frame) const
{
    frame->write((const char*)&m_ScreenTintScaleR, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_ScreenTintScaleG, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_ScreenTintScaleB, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_ScreenTintOffsetR, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_ScreenTintOffsetG, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_ScreenTintOffsetB, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", writeToReplayFrame__C20tWPInGameData_SkyBoxP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Writes m_SkyBoxRotation and then m_wpTravelDistance (4 bytes each) to a replay frame through the frame's virtual
 * write (slot 1 of its vtable, cReplayFramePtr::write for a cReplayFramePtr).
 *
 * Slot 64 of tWPInGameData_SkyBox's vtable tWPInGameData_SkyBox_vtbl; tWPInGameData_SkyBox::readFromReplayFrame reads them back in the same order.
 *
 * @param frame  the replay frame (a cReplayFramePtr)
 */
void tWPInGameData_SkyBox::writeToReplayFrame(cReplayFramePtr* frame) const
{
    frame->write((const char*)&m_SkyBoxRotation, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", writeToReplayFrame__C17tWPInGameData_SunP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Saves the nine sun values to a replay frame.
 *
 * For pitch, yaw, colour R/G/B, intensity, type, lens intensity and radius in turn, writes the value and then
 * m_wpTravelDistance (+0x0), 4 bytes each, through the frame's slot 1 (write); the m_last targets are not saved.
 *
 * @param frame  the replay frame to write to (On Tour cReplayFramePtr* data)
 */
void tWPInGameData_Sun::writeToReplayFrame(cReplayFramePtr* frame) const
{
    frame->write((const char*)&m_SunPitchOffset, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_SunYawOffset, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_SunColorR, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_SunColorG, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_SunColorB, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_SunIntensity, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_SunType, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_LensIntensity, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_SunRadius, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", writeToReplayFrame__C21tWPInGameData_SurfaceP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Writes m_SnowSparkleDensity and then m_wpTravelDistance (4 bytes each) to a replay frame through the frame's virtual
 * write (slot 1 of its vtable, cReplayFramePtr::write for a cReplayFramePtr).
 *
 * Slot 64 of tWPInGameData_Surface's vtable tWPInGameData_Surface_vtbl; tWPInGameData_Surface::readFromReplayFrame reads them back in the same order.
 *
 * @param frame  the replay frame (a cReplayFramePtr)
 */
void tWPInGameData_Surface::writeToReplayFrame(cReplayFramePtr* frame) const
{
    frame->write((const char*)&m_SnowSparkleDensity, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", writeToReplayFrame__C22tWPInGameData_LightingP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Saves the lighting values to a replay frame.
 *
 * Writes the four 8-byte irradiance names (+0x8, +0x18, +0x28, +0x38) and the ambient and rim intensity offsets
 * (+0x48, +0x50), each followed by the 4-byte m_wpTravelDistance (+0x0), through the frame's slot 1 (write); the
 * m_last targets are not saved.
 *
 * @param frame  the replay frame to write to (On Tour cReplayFramePtr* data)
 */
void tWPInGameData_Lighting::writeToReplayFrame(cReplayFramePtr* frame) const
{
    frame->write((const char*)&m_LightIrradianceName, 8);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_ShadowIrradianceName, 8);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_TunnelIrradianceName, 8);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_ObjectIrradianceName, 8);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_AmbientLightIntensityOffset, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_RimLightIntensityOffset, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", writeToReplayFrame__C21tWPInGameData_WeatherP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Saves the 19 weather values to a replay frame.
 *
 * For each value (+0x8 to +0x98 in steps of 8) writes it and then m_wpTravelDistance (+0x0), 4 bytes each, through
 * the frame's slot 1 (write). The m_last targets are not saved.
 *
 * @param frame  the replay frame to write to (On Tour cReplayFramePtr* data)
 */
void tWPInGameData_Weather::writeToReplayFrame(cReplayFramePtr* frame) const
{
    frame->write((const char*)&m_SnowIntensity, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_FlakeSize, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_WindIntensity, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_WindRotation, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_PlayerWindIntensity, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_Temperature, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_SnowFlurries, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_SnowGravityMultiplier, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_SnowFluffItensity, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_SnowFluffWindIntensity, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_LightningChance, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_SnowFlakeColourA, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_SnowFlakeColourR, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_SnowFlakeColourG, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_SnowFlakeColourB, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_SnowFluffColourA, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_SnowFluffColourR, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_SnowFluffColourG, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_SnowFluffColourB, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", writeToReplayFrame__C20tWPInGameData_DangerP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Saves the danger values to a replay frame.
 *
 * Writes m_Level, m_wpTravelDistance (+0x0), m_PointRate and m_wpTravelDistance again, 4 bytes each, through the
 * frame's slot 1 (write); the m_last targets are not saved.
 *
 * @param frame  the replay frame to write to (On Tour cReplayFramePtr* data)
 */
void tWPInGameData_Danger::writeToReplayFrame(cReplayFramePtr* frame) const
{
    frame->write((const char*)&m_Level, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
    frame->write((const char*)&m_PointRate, 4);
    frame->write((const char*)&m_wpTravelDistance, 4);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", reset__18cWorldPainterQuery);
#ifdef SKIP_ASM
/**
 * Resets the result of every world-painter query.
 *
 * Walks the global query list (cWorldPainterQuery::m_queryListStart, linked through m_next) and writes -99999.0 into
 * each query's in-game data (m_wpTravelDistance, the value every tWPInGameData constructor starts with), so the next
 * queryPosition starts over.
 */
void cWorldPainterQuery::reset()
{
    for (cWorldPainterQuery* query = cWorldPainterQuery::m_queryListStart; query != 0; query = query->m_next) {
        query->m_data->m_wpTravelDistance = -99999.0f;
    }
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", reset__16cWorldPainterMan);
#ifdef SKIP_ASM
/**
 * Resets the world painter manager by resetting every query's result with cWorldPainterQuery::reset(). A static
 * method: the callers pass no manager.
 */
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


/**
 * Constructs a world painter query for a region type, creates the matching query implementation and links the
 * query into the global query list.
 *
 * Kinds kWPRID_MusicTrigger to kWPRID_Danger (0-13) get a new implementation in m_data: tWPIGD_MusicTrigger, Mix,
 * Ambience, Speech, Camera, Fog, LightGlow, ScreenTint, SkyBox, Sun, Surface, Lighting, Weather, Danger (each
 * allocated with its tag); other kinds leave it unset. Both distances m_x / m_y start at 4286578688.0, the integer
 * 0xFF800000 (the bit pattern of -infinity) converted to float. The query becomes the head of the list at
 * cWorldPainterQuery::m_queryListStart.
 *
 * @param type  the region type (On Tour tWorldPainterRegionType): low byte the layer, the id above it
 */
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
/**
 * Destroys a world painter query: frees its data and unlinks it from the global query list
 * (cWorldPainterQuery::m_queryListStart).
 *
 * When the query is not the list's head the list is walked until the entry before it; the null test after that walk
 * is useless (the walk dereferences each entry first). The inline tWorldPainterQuery destructor then restores the
 * base vtable (tWorldPainterQuery_vtbl), and the object is freed when asked.
 */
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
struct sHit_0778 {
    unsigned int key;
    tWPData* data;
};


struct sLayer_0778 {
    char pad_0x0[0x4];
    int count;              // 0x4
    void* cells[1];         // 0x8
};



static inline int valid_0778(cWorldPainterSection* e)
{
    return e->m_iState == kWPSection_Resolved && ((sLayer_0778*)e->m_pWPHeader) != 0
           && ((sLayer_0778*)e->m_pWPHeader)->count > 0;
}

static inline void end_0778(tWPInGameData* o)
{
    o->setDefaults();
}

static inline void set_0778(tWPInGameData* o, tWPData* d, float v)
{
    o->blend(d, v);
}

/**
 * Looks up the world painter layer value under a position and blends it into the query's result, tracking the
 * distance travelled.
 *
 * The result's value is -99999 before the first query; later queries add the distance from the previous (x, z). The
 * cell of the query's layer (id low byte) in the painter map (World +0x8) at cWorldPainterMan::m_iCurrSection is
 * searched for (x, z) (cWorldPainterQuery::lookupRegion); a hit with another key (id >> 8) returns the result
 * unchanged, a missing cell or hit ends the result (end_0778). The first hit sets the data with weight -1 and the
 * distance 0. Later hits use @p blend as the weight; with @p blend == -99999 the weight is 1 (and the distance resets)
 * when the hit's first value lies between 0 and the distance travelled, else minus that value. The while loop never
 * repeats (cWorldPainterMan::m_iCurrSection is not advanced).
 *
 * @param x  the world x
 * @param z  the world z (On Tour fy)
 * @param blend  the blend weight, or -99999 for the distance rule (On Tour blend)
 * @return the query's result (On Tour const tWPInGameData*)
 */
const tWPInGameData* cWorldPainterQuery::queryPosition(float x, float z, float blend)
{
    int first = 1;
    cWorldPainterMan* map = SSXApp->Game->World->m_pWorldPainterMan;
    if (m_data->m_wpTravelDistance != -99999.0f) {
        first = 0;
    }
    if (!first) {
        float dx = m_x - x;
        float dz = m_y - z;
        m_data->m_wpTravelDistance += SqrtF(dx * dx + dz * dz);
    }
    int idx = cWorldPainterMan::m_iCurrSection;
    m_x = x;
    m_y = z;
    while (valid_0778(&(map->m_pCache)[idx])) {
        cWorldPainterSection* entry = (cWorldPainterSection*)((char*)map->m_pCache + idx * (int)sizeof(cWorldPainterSection));
        void* cell = ((sLayer_0778*)entry->m_pWPHeader)->cells[*(unsigned char*)&(*(unsigned int*)&m_regionType)];
        if (cell == 0) {
            if (first) {
                end_0778((m_data));
            }
            break;
        }
        sHit_0778* hit = (sHit_0778*)lookupRegion((cWorldPainterLayer*)cell, m_x, m_y);
        if (hit == 0) {
            break;
        }
        if (hit->key != ((*(unsigned int*)&m_regionType) >> 8)) {
            return (m_data);
        }
        if (m_data->isEqual(hit->data)) {
            m_data->m_wpTravelDistance = 0.0f;
        }
        if (first) {
            set_0778((m_data), hit->data, -1.0f);
            m_data->m_wpTravelDistance = 0.0f;
            return (m_data);
        }
        if (blend == -99999.0f) {
            blend = 0.0f;
            float layerValue = hit->data->m_blendData;
            if (blend <= layerValue && layerValue <= m_data->m_wpTravelDistance) {
                set_0778((m_data), hit->data, 1.0f);
                m_data->m_wpTravelDistance = blend;
            } else {
                set_0778((m_data), hit->data, -hit->data->m_blendData);
            }
        } else {
            set_0778((m_data), hit->data, blend);
        }
        return (m_data);
    }
    end_0778((m_data));
    return (m_data);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", lookupRegion__18cWorldPainterQueryP18cWorldPainterLayerff);
#ifdef SKIP_ASM
/**
 * Returns the region a layer paints at a position: m_pRegions[i] for the index its quad tree's leaf holds
 * (cWorldPainterLayer::getQuadTreeContents).
 *
 * @param pWPLayer  the world-painter layer
 * @param fx        the position's x
 * @param fy        the position's y (world z)
 * @return the region, or 0 when the index is cWorldPainterLayer::kNoRegion (-1)
 */
const tWPRegion* cWorldPainterQuery::lookupRegion(cWorldPainterLayer* pWPLayer, float fx, float fy)
{
    int i = pWPLayer->getQuadTreeContents(fx, fy);
    return (i != cWorldPainterLayer::kNoRegion) ? &pWPLayer->m_pRegions[i] : 0;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", getQuery__16cWorldPainterManRC23tWorldPainterRegionType);
#ifdef SKIP_ASM
/**
 * Creates a new world painter query for one painted resource.
 *
 * Allocates 0x18 bytes tagged "WorldPainterQuery" and constructs a cWorldPainterQuery for @p type (passed by
 * value: its one word). The manager itself is not used.
 *
 * @param type  the painted region type (such as kWPR_Lighting; the lens effects pass nine of them)
 * @return the new query
 */
tWorldPainterQuery* cWorldPainterMan::getQuery(const tWorldPainterRegionType& type)
{
    return new ("WorldPainterQuery", 0, 0) cWorldPainterQuery(type);
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", blend__13tWPInGameDataPiT1f);
#ifdef SKIP_ASM
/**
 * Blends an int value toward a target: *dst = *src when @p blend is exactly 1.0, otherwise *dst = (int)(*dst * (1 -
 * blend) + *src * blend). Nothing in retail calls it out of line.
 *
 * @param dst  the value to blend (updated in place)
 * @param src  the target value
 * @param blend  the blend factor (0 keeps dst, 1 takes src)
 */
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
/**
 * Blends a float value toward a target: *dst = *src when @p blend is exactly 1.0, otherwise *dst = *dst * (1 - blend) +
 * *src * blend. Nothing in retail calls it out of line.
 *
 * @param dst  the value to blend (updated in place)
 * @param src  the target value
 * @param blend  the blend factor (0 keeps dst, 1 takes src)
 */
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
/**
 * Returns its first argument and ignores the rest: a variadic function whose body only spills the argument registers
 * (a1-a3, t0-t3 and f12-f19) to its stack frame. Nothing in retail references it.
 *
 * @return the first argument
 */
extern "C" void* func_002C0B30(void* self, ...)
{
    return self;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", func_002C0B70);
#ifdef SKIP_ASM
extern int kNullNameField_w[2] __asm__("kNullNameField_worldpainterquery");
WPR_DECLARE(worldpainterquery)

CFM_SAV_DECLARE(worldpainterquery)


/**
 * Runs the static constructors of the world-painter query unit (g++'s static initialisation and destruction function).
 *
 * Only when @p initialize is nonzero and @p priority is DEFAULT_INIT_PRIORITY: constructs the 56 four-float colour
 * constants cfm_sav_*, zeroes this unit's kNullNameField copy (kNullNameField) and builds its 14
 * region-type constants kWPR_MusicTrigger .. kWPR_Danger (kWPR_*, each tWorldPainterRegionType(n, n),
 * n = 0 .. 13). The destruction pass does nothing. func_002C1688__FPv calls it with (1, 0xFFFF).
 *
 * @param initialize  nonzero for the construction pass
 * @param priority  the init priority; only DEFAULT_INIT_PRIORITY does anything
 */
extern "C" void func_002C0B70(int initialize, int priority)
{
    if (priority == DEFAULT_INIT_PRIORITY && initialize != 0) {
        CFM_SAV_CONSTRUCT(worldpainterquery);
        kNullNameField_w[1] = 0;
        kNullNameField_w[0] = 0;
        WPR_CONSTRUCT(worldpainterquery);
    }
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", debugBlend__13tWPInGameData);
#ifdef SKIP_ASM
/**
 * Does nothing: tWPInGameData's own entry in vtable slot 67 (between the pure blend and isEqual slots).
 */
void tWPInGameData::debugBlend()
{
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", tWorldPainterQuery__tWorldPainterQuery);
#ifdef SKIP_ASM
/**
 * Destroys a world painter query: restores its vtable (+0x4), then frees it when asked to.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void tWorldPainterQuery__tWorldPainterQuery(tWorldPainterQuery* self, int flags)
{
    self->tWorldPainterQuery::~tWorldPainterQuery();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", Type__C26tWPInGameData_MusicTrigger);
#ifdef SKIP_ASM
/**
 * Returns m_Type (this + 0x8), overriding tWPInGameData::Type (vtable slot 1).
 *
 * @return m_Type
 */
const int& tWPInGameData_MusicTrigger::Type() const
{
    return m_Type;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", Value__C26tWPInGameData_MusicTrigger);
#ifdef SKIP_ASM
/**
 * Returns m_Value (this + 0x10), overriding tWPInGameData::Value (vtable slot 2).
 *
 * @return m_Value
 */
const int& tWPInGameData_MusicTrigger::Value() const
{
    return m_Value;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", MixPreset__C17tWPInGameData_Mix);
#ifdef SKIP_ASM
/**
 * Returns m_MixPreset (this + 0x8), overriding tWPInGameData::MixPreset (vtable slot 3).
 *
 * @return m_MixPreset
 */
const int& tWPInGameData_Mix::MixPreset() const
{
    return m_MixPreset;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", BankID__C22tWPInGameData_Ambience);
#ifdef SKIP_ASM
/**
 * Returns m_BankID (this + 0x8), overriding tWPInGameData::BankID (vtable slot 4).
 *
 * @return m_BankID
 */
const int& tWPInGameData_Ambience::BankID() const
{
    return m_BankID;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", SpeechID__C20tWPInGameData_Speech);
#ifdef SKIP_ASM
/**
 * Returns m_SpeechID (this + 0x8), overriding tWPInGameData::SpeechID (vtable slot 5).
 *
 * @return m_SpeechID
 */
const int& tWPInGameData_Speech::SpeechID() const
{
    return m_SpeechID;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", DrawDistance__C20tWPInGameData_Camera);
#ifdef SKIP_ASM
/**
 * Returns m_DrawDistance (this + 0x8), overriding tWPInGameData::DrawDistance (vtable slot 6).
 *
 * @return m_DrawDistance
 */
const float& tWPInGameData_Camera::DrawDistance() const
{
    return m_DrawDistance;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", FogDensity__C17tWPInGameData_Fog);
#ifdef SKIP_ASM
/**
 * Returns m_FogDensity (this + 0x8), overriding tWPInGameData::FogDensity (vtable slot 7).
 *
 * @return m_FogDensity
 */
const float& tWPInGameData_Fog::FogDensity() const
{
    return m_FogDensity;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", FogNear__C17tWPInGameData_Fog);
#ifdef SKIP_ASM
/**
 * Returns m_FogNear (this + 0x10), overriding tWPInGameData::FogNear (vtable slot 8).
 *
 * @return m_FogNear
 */
const float& tWPInGameData_Fog::FogNear() const
{
    return m_FogNear;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", FogFar__C17tWPInGameData_Fog);
#ifdef SKIP_ASM
/**
 * Returns m_FogFar (this + 0x18), overriding tWPInGameData::FogFar (vtable slot 9).
 *
 * @return m_FogFar
 */
const float& tWPInGameData_Fog::FogFar() const
{
    return m_FogFar;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", FogColourR__C17tWPInGameData_Fog);
#ifdef SKIP_ASM
/**
 * Returns m_FogColourR (this + 0x20), overriding tWPInGameData::FogColourR (vtable slot 10).
 *
 * @return m_FogColourR
 */
const float& tWPInGameData_Fog::FogColourR() const
{
    return m_FogColourR;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", FogColourG__C17tWPInGameData_Fog);
#ifdef SKIP_ASM
/**
 * Returns m_FogColourG (this + 0x28), overriding tWPInGameData::FogColourG (vtable slot 11).
 *
 * @return m_FogColourG
 */
const float& tWPInGameData_Fog::FogColourG() const
{
    return m_FogColourG;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", FogColourB__C17tWPInGameData_Fog);
#ifdef SKIP_ASM
/**
 * Returns m_FogColourB (this + 0x30), overriding tWPInGameData::FogColourB (vtable slot 12).
 *
 * @return m_FogColourB
 */
const float& tWPInGameData_Fog::FogColourB() const
{
    return m_FogColourB;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", LightGlowCutoff__C23tWPInGameData_LightGlow);
#ifdef SKIP_ASM
/**
 * Returns m_LightGlowCutoff (this + 0x8), overriding tWPInGameData::LightGlowCutoff (vtable slot 13).
 *
 * @return m_LightGlowCutoff
 */
const float& tWPInGameData_LightGlow::LightGlowCutoff() const
{
    return m_LightGlowCutoff;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", LightGlowCutoffScale__C23tWPInGameData_LightGlow);
#ifdef SKIP_ASM
/**
 * Returns m_LightGlowCutoffScale (this + 0x10), overriding tWPInGameData::LightGlowCutoffScale (vtable slot 14).
 *
 * @return m_LightGlowCutoffScale
 */
const float& tWPInGameData_LightGlow::LightGlowCutoffScale() const
{
    return m_LightGlowCutoffScale;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", LightGlowCopyIntensity__C23tWPInGameData_LightGlow);
#ifdef SKIP_ASM
/**
 * Returns m_LightGlowCopyIntensity (this + 0x18), overriding tWPInGameData::LightGlowCopyIntensity (vtable slot 15).
 *
 * @return m_LightGlowCopyIntensity
 */
const float& tWPInGameData_LightGlow::LightGlowCopyIntensity() const
{
    return m_LightGlowCopyIntensity;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", LightGlowSourceIntensity__C23tWPInGameData_LightGlow);
#ifdef SKIP_ASM
/**
 * Returns m_LightGlowSourceIntensity (this + 0x20),
 * overriding tWPInGameData::LightGlowSourceIntensity (vtable slot 16).
 *
 * @return m_LightGlowSourceIntensity
 */
const float& tWPInGameData_LightGlow::LightGlowSourceIntensity() const
{
    return m_LightGlowSourceIntensity;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", LightGlowFrameIntensity__C23tWPInGameData_LightGlow);
#ifdef SKIP_ASM
/**
 * Returns m_LightGlowFrameIntensity (this + 0x28), overriding tWPInGameData::LightGlowFrameIntensity (vtable slot 17).
 *
 * @return m_LightGlowFrameIntensity
 */
const float& tWPInGameData_LightGlow::LightGlowFrameIntensity() const
{
    return m_LightGlowFrameIntensity;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", LightGlowBlend2__C23tWPInGameData_LightGlow);
#ifdef SKIP_ASM
/**
 * Returns m_LightGlowBlend2 (this + 0x30), overriding tWPInGameData::LightGlowBlend2 (vtable slot 18).
 *
 * @return m_LightGlowBlend2
 */
const float& tWPInGameData_LightGlow::LightGlowBlend2() const
{
    return m_LightGlowBlend2;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", LightGlowBlend3__C23tWPInGameData_LightGlow);
#ifdef SKIP_ASM
/**
 * Returns m_LightGlowBlend3 (this + 0x38), overriding tWPInGameData::LightGlowBlend3 (vtable slot 19).
 *
 * @return m_LightGlowBlend3
 */
const float& tWPInGameData_LightGlow::LightGlowBlend3() const
{
    return m_LightGlowBlend3;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", ScreenTintScaleR__C24tWPInGameData_ScreenTint);
#ifdef SKIP_ASM
/**
 * Returns m_ScreenTintScaleR (this + 0x8), overriding tWPInGameData::ScreenTintScaleR (vtable slot 20).
 *
 * @return m_ScreenTintScaleR
 */
const float& tWPInGameData_ScreenTint::ScreenTintScaleR() const
{
    return m_ScreenTintScaleR;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", ScreenTintScaleG__C24tWPInGameData_ScreenTint);
#ifdef SKIP_ASM
/**
 * Returns m_ScreenTintScaleG (this + 0x10), overriding tWPInGameData::ScreenTintScaleG (vtable slot 21).
 *
 * @return m_ScreenTintScaleG
 */
const float& tWPInGameData_ScreenTint::ScreenTintScaleG() const
{
    return m_ScreenTintScaleG;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", ScreenTintScaleB__C24tWPInGameData_ScreenTint);
#ifdef SKIP_ASM
/**
 * Returns m_ScreenTintScaleB (this + 0x18), overriding tWPInGameData::ScreenTintScaleB (vtable slot 22).
 *
 * @return m_ScreenTintScaleB
 */
const float& tWPInGameData_ScreenTint::ScreenTintScaleB() const
{
    return m_ScreenTintScaleB;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", ScreenTintOffsetR__C24tWPInGameData_ScreenTint);
#ifdef SKIP_ASM
/**
 * Returns m_ScreenTintOffsetR (this + 0x20), overriding tWPInGameData::ScreenTintOffsetR (vtable slot 23).
 *
 * @return m_ScreenTintOffsetR
 */
const float& tWPInGameData_ScreenTint::ScreenTintOffsetR() const
{
    return m_ScreenTintOffsetR;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", ScreenTintOffsetG__C24tWPInGameData_ScreenTint);
#ifdef SKIP_ASM
/**
 * Returns m_ScreenTintOffsetG (this + 0x28), overriding tWPInGameData::ScreenTintOffsetG (vtable slot 24).
 *
 * @return m_ScreenTintOffsetG
 */
const float& tWPInGameData_ScreenTint::ScreenTintOffsetG() const
{
    return m_ScreenTintOffsetG;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", ScreenTintOffsetB__C24tWPInGameData_ScreenTint);
#ifdef SKIP_ASM
/**
 * Returns m_ScreenTintOffsetB (this + 0x30), overriding tWPInGameData::ScreenTintOffsetB (vtable slot 25).
 *
 * @return m_ScreenTintOffsetB
 */
const float& tWPInGameData_ScreenTint::ScreenTintOffsetB() const
{
    return m_ScreenTintOffsetB;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", SkyBoxRotation__C20tWPInGameData_SkyBox);
#ifdef SKIP_ASM
/**
 * Returns m_SkyBoxRotation (this + 0x8), overriding tWPInGameData::SkyBoxRotation (vtable slot 26).
 *
 * @return m_SkyBoxRotation
 */
const float& tWPInGameData_SkyBox::SkyBoxRotation() const
{
    return m_SkyBoxRotation;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", SunPitchOffset__C17tWPInGameData_Sun);
#ifdef SKIP_ASM
/**
 * Returns m_SunPitchOffset (this + 0x8), overriding tWPInGameData::SunPitchOffset (vtable slot 27).
 *
 * @return m_SunPitchOffset
 */
const float& tWPInGameData_Sun::SunPitchOffset() const
{
    return m_SunPitchOffset;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", SunYawOffset__C17tWPInGameData_Sun);
#ifdef SKIP_ASM
/**
 * Returns m_SunYawOffset (this + 0x10), overriding tWPInGameData::SunYawOffset (vtable slot 28).
 *
 * @return m_SunYawOffset
 */
const float& tWPInGameData_Sun::SunYawOffset() const
{
    return m_SunYawOffset;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", SunColorR__C17tWPInGameData_Sun);
#ifdef SKIP_ASM
/**
 * Returns m_SunColorR (this + 0x18), overriding tWPInGameData::SunColorR (vtable slot 29).
 *
 * @return m_SunColorR
 */
const float& tWPInGameData_Sun::SunColorR() const
{
    return m_SunColorR;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", SunColorG__C17tWPInGameData_Sun);
#ifdef SKIP_ASM
/**
 * Returns m_SunColorG (this + 0x20), overriding tWPInGameData::SunColorG (vtable slot 30).
 *
 * @return m_SunColorG
 */
const float& tWPInGameData_Sun::SunColorG() const
{
    return m_SunColorG;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", SunColorB__C17tWPInGameData_Sun);
#ifdef SKIP_ASM
/**
 * Returns m_SunColorB (this + 0x28), overriding tWPInGameData::SunColorB (vtable slot 31).
 *
 * @return m_SunColorB
 */
const float& tWPInGameData_Sun::SunColorB() const
{
    return m_SunColorB;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", SunIntensity__C17tWPInGameData_Sun);
#ifdef SKIP_ASM
/**
 * Returns m_SunIntensity (this + 0x30), overriding tWPInGameData::SunIntensity (vtable slot 32).
 *
 * @return m_SunIntensity
 */
const float& tWPInGameData_Sun::SunIntensity() const
{
    return m_SunIntensity;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", SunType__C17tWPInGameData_Sun);
#ifdef SKIP_ASM
/**
 * Returns m_SunType (this + 0x38), overriding tWPInGameData::SunType (vtable slot 33).
 *
 * @return m_SunType
 */
const int& tWPInGameData_Sun::SunType() const
{
    return m_SunType;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", LensIntensity__C17tWPInGameData_Sun);
#ifdef SKIP_ASM
/**
 * Returns m_LensIntensity (this + 0x40), overriding tWPInGameData::LensIntensity (vtable slot 34).
 *
 * @return m_LensIntensity
 */
const float& tWPInGameData_Sun::LensIntensity() const
{
    return m_LensIntensity;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", SunRadius__C17tWPInGameData_Sun);
#ifdef SKIP_ASM
/**
 * Returns m_SunRadius (this + 0x48), overriding tWPInGameData::SunRadius (vtable slot 35).
 *
 * @return m_SunRadius
 */
const float& tWPInGameData_Sun::SunRadius() const
{
    return m_SunRadius;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", SnowSparkleDensity__C21tWPInGameData_Surface);
#ifdef SKIP_ASM
/**
 * Returns m_SnowSparkleDensity (this + 0x8), overriding tWPInGameData::SnowSparkleDensity (vtable slot 36).
 *
 * @return m_SnowSparkleDensity
 */
const float& tWPInGameData_Surface::SnowSparkleDensity() const
{
    return m_SnowSparkleDensity;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", LightIrradianceName__C22tWPInGameData_Lighting);
#ifdef SKIP_ASM
/**
 * Returns m_LightIrradianceName (this + 0x8), overriding tWPInGameData::LightIrradianceName (vtable slot 37).
 *
 * @return m_LightIrradianceName
 */
const tWPNameField& tWPInGameData_Lighting::LightIrradianceName() const
{
    return m_LightIrradianceName;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", ShadowIrradianceName__C22tWPInGameData_Lighting);
#ifdef SKIP_ASM
/**
 * Returns m_ShadowIrradianceName (this + 0x18), overriding tWPInGameData::ShadowIrradianceName (vtable slot 38).
 *
 * @return m_ShadowIrradianceName
 */
const tWPNameField& tWPInGameData_Lighting::ShadowIrradianceName() const
{
    return m_ShadowIrradianceName;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", TunnelIrradianceName__C22tWPInGameData_Lighting);
#ifdef SKIP_ASM
/**
 * Returns m_TunnelIrradianceName (this + 0x28), overriding tWPInGameData::TunnelIrradianceName (vtable slot 39).
 *
 * @return m_TunnelIrradianceName
 */
const tWPNameField& tWPInGameData_Lighting::TunnelIrradianceName() const
{
    return m_TunnelIrradianceName;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", ObjectIrradianceName__C22tWPInGameData_Lighting);
#ifdef SKIP_ASM
/**
 * Returns m_ObjectIrradianceName (this + 0x38), overriding tWPInGameData::ObjectIrradianceName (vtable slot 40).
 *
 * @return m_ObjectIrradianceName
 */
const tWPNameField& tWPInGameData_Lighting::ObjectIrradianceName() const
{
    return m_ObjectIrradianceName;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", AmbientLightIntensityOffset__C22tWPInGameData_Lighting);
#ifdef SKIP_ASM
/**
 * Returns m_AmbientLightIntensityOffset (this + 0x48),
 * overriding tWPInGameData::AmbientLightIntensityOffset (vtable slot 41).
 *
 * @return m_AmbientLightIntensityOffset
 */
const float& tWPInGameData_Lighting::AmbientLightIntensityOffset() const
{
    return m_AmbientLightIntensityOffset;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", RimLightIntensityOffset__C22tWPInGameData_Lighting);
#ifdef SKIP_ASM
/**
 * Returns m_RimLightIntensityOffset (this + 0x50), overriding tWPInGameData::RimLightIntensityOffset (vtable slot 42).
 *
 * @return m_RimLightIntensityOffset
 */
const float& tWPInGameData_Lighting::RimLightIntensityOffset() const
{
    return m_RimLightIntensityOffset;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", SnowIntensity__C21tWPInGameData_Weather);
#ifdef SKIP_ASM
/**
 * Returns m_SnowIntensity (this + 0x8), overriding tWPInGameData::SnowIntensity (vtable slot 43).
 *
 * @return m_SnowIntensity
 */
const float& tWPInGameData_Weather::SnowIntensity() const
{
    return m_SnowIntensity;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", FlakeSize__C21tWPInGameData_Weather);
#ifdef SKIP_ASM
/**
 * Returns m_FlakeSize (this + 0x10), overriding tWPInGameData::FlakeSize (vtable slot 44).
 *
 * @return m_FlakeSize
 */
const float& tWPInGameData_Weather::FlakeSize() const
{
    return m_FlakeSize;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", WindIntensity__C21tWPInGameData_Weather);
#ifdef SKIP_ASM
/**
 * Returns m_WindIntensity (this + 0x18), overriding tWPInGameData::WindIntensity (vtable slot 45).
 *
 * @return m_WindIntensity
 */
const float& tWPInGameData_Weather::WindIntensity() const
{
    return m_WindIntensity;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", WindRotation__C21tWPInGameData_Weather);
#ifdef SKIP_ASM
/**
 * Returns m_WindRotation (this + 0x20), overriding tWPInGameData::WindRotation (vtable slot 46).
 *
 * @return m_WindRotation
 */
const float& tWPInGameData_Weather::WindRotation() const
{
    return m_WindRotation;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", PlayerWindIntensity__C21tWPInGameData_Weather);
#ifdef SKIP_ASM
/**
 * Returns m_PlayerWindIntensity (this + 0x28), overriding tWPInGameData::PlayerWindIntensity (vtable slot 47).
 *
 * @return m_PlayerWindIntensity
 */
const float& tWPInGameData_Weather::PlayerWindIntensity() const
{
    return m_PlayerWindIntensity;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", Temperature__C21tWPInGameData_Weather);
#ifdef SKIP_ASM
/**
 * Returns m_Temperature (this + 0x30), overriding tWPInGameData::Temperature (vtable slot 48).
 *
 * @return m_Temperature
 */
const float& tWPInGameData_Weather::Temperature() const
{
    return m_Temperature;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", SnowFlurries__C21tWPInGameData_Weather);
#ifdef SKIP_ASM
/**
 * Returns m_SnowFlurries (this + 0x38), overriding tWPInGameData::SnowFlurries (vtable slot 49).
 *
 * @return m_SnowFlurries
 */
const float& tWPInGameData_Weather::SnowFlurries() const
{
    return m_SnowFlurries;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", SnowGravityMultiplier__C21tWPInGameData_Weather);
#ifdef SKIP_ASM
/**
 * Returns m_SnowGravityMultiplier (this + 0x40), overriding tWPInGameData::SnowGravityMultiplier (vtable slot 50).
 *
 * @return m_SnowGravityMultiplier
 */
const float& tWPInGameData_Weather::SnowGravityMultiplier() const
{
    return m_SnowGravityMultiplier;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", SnowFluffItensity__C21tWPInGameData_Weather);
#ifdef SKIP_ASM
/**
 * Returns m_SnowFluffItensity (this + 0x48), overriding tWPInGameData::SnowFluffItensity (vtable slot 51).
 *
 * @return m_SnowFluffItensity
 */
const float& tWPInGameData_Weather::SnowFluffItensity() const
{
    return m_SnowFluffItensity;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", SnowFluffWindIntensity__C21tWPInGameData_Weather);
#ifdef SKIP_ASM
/**
 * Returns m_SnowFluffWindIntensity (this + 0x50), overriding tWPInGameData::SnowFluffWindIntensity (vtable slot 52).
 *
 * @return m_SnowFluffWindIntensity
 */
const float& tWPInGameData_Weather::SnowFluffWindIntensity() const
{
    return m_SnowFluffWindIntensity;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", LightningChance__C21tWPInGameData_Weather);
#ifdef SKIP_ASM
/**
 * Returns m_LightningChance (this + 0x58), overriding tWPInGameData::LightningChance (vtable slot 53).
 *
 * @return m_LightningChance
 */
const float& tWPInGameData_Weather::LightningChance() const
{
    return m_LightningChance;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", SnowFlakeColourA__C21tWPInGameData_Weather);
#ifdef SKIP_ASM
/**
 * Returns m_SnowFlakeColourA (this + 0x60), overriding tWPInGameData::SnowFlakeColourA (vtable slot 54).
 *
 * @return m_SnowFlakeColourA
 */
const float& tWPInGameData_Weather::SnowFlakeColourA() const
{
    return m_SnowFlakeColourA;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", SnowFlakeColourR__C21tWPInGameData_Weather);
#ifdef SKIP_ASM
/**
 * Returns m_SnowFlakeColourR (this + 0x68), overriding tWPInGameData::SnowFlakeColourR (vtable slot 55).
 *
 * @return m_SnowFlakeColourR
 */
const float& tWPInGameData_Weather::SnowFlakeColourR() const
{
    return m_SnowFlakeColourR;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", SnowFlakeColourG__C21tWPInGameData_Weather);
#ifdef SKIP_ASM
/**
 * Returns m_SnowFlakeColourG (this + 0x70), overriding tWPInGameData::SnowFlakeColourG (vtable slot 56).
 *
 * @return m_SnowFlakeColourG
 */
const float& tWPInGameData_Weather::SnowFlakeColourG() const
{
    return m_SnowFlakeColourG;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", SnowFlakeColourB__C21tWPInGameData_Weather);
#ifdef SKIP_ASM
/**
 * Returns m_SnowFlakeColourB (this + 0x78), overriding tWPInGameData::SnowFlakeColourB (vtable slot 57).
 *
 * @return m_SnowFlakeColourB
 */
const float& tWPInGameData_Weather::SnowFlakeColourB() const
{
    return m_SnowFlakeColourB;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", SnowFluffColourA__C21tWPInGameData_Weather);
#ifdef SKIP_ASM
/**
 * Returns m_SnowFluffColourA (this + 0x80), overriding tWPInGameData::SnowFluffColourA (vtable slot 58).
 *
 * @return m_SnowFluffColourA
 */
const float& tWPInGameData_Weather::SnowFluffColourA() const
{
    return m_SnowFluffColourA;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", SnowFluffColourR__C21tWPInGameData_Weather);
#ifdef SKIP_ASM
/**
 * Returns m_SnowFluffColourR (this + 0x88), overriding tWPInGameData::SnowFluffColourR (vtable slot 59).
 *
 * @return m_SnowFluffColourR
 */
const float& tWPInGameData_Weather::SnowFluffColourR() const
{
    return m_SnowFluffColourR;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", SnowFluffColourG__C21tWPInGameData_Weather);
#ifdef SKIP_ASM
/**
 * Returns m_SnowFluffColourG (this + 0x90), overriding tWPInGameData::SnowFluffColourG (vtable slot 60).
 *
 * @return m_SnowFluffColourG
 */
const float& tWPInGameData_Weather::SnowFluffColourG() const
{
    return m_SnowFluffColourG;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", SnowFluffColourB__C21tWPInGameData_Weather);
#ifdef SKIP_ASM
/**
 * Returns m_SnowFluffColourB (this + 0x98), overriding tWPInGameData::SnowFluffColourB (vtable slot 61).
 *
 * @return m_SnowFluffColourB
 */
const float& tWPInGameData_Weather::SnowFluffColourB() const
{
    return m_SnowFluffColourB;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", Level__C20tWPInGameData_Danger);
#ifdef SKIP_ASM
/**
 * Returns m_Level (this + 0x8), overriding tWPInGameData::Level (vtable slot 62).
 *
 * @return m_Level
 */
const int& tWPInGameData_Danger::Level() const
{
    return m_Level;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", PointRate__C20tWPInGameData_Danger);
#ifdef SKIP_ASM
/**
 * Returns m_PointRate (this + 0x10), overriding tWPInGameData::PointRate (vtable slot 63).
 *
 * @return m_PointRate
 */
const float& tWPInGameData_Danger::PointRate() const
{
    return m_PointRate;
}
#endif


//99.38%
INCLUDE_ASM("worldpainter/worldpainterquery", func_002C1688__FPv);
#ifdef SKIP_ASM
/**
 * Runs the world-painter query unit's static constructors: func_002C0B70(1, 0xFFFF). It is entry 23 of the static
 * constructor table __CTOR_LIST__.
 */
void func_002C1688(void* self)
{
    func_002C0B70(1, 0xffff);
}
#endif
