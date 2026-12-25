#ifndef UTIL_CFM_SAV_H
#define UTIL_CFM_SAV_H

#include "placementnew.h"
#include "render/argb.h"

// The colours that EA's tuning tool saved as code (cfm_sav is On Tour's namespace for them). They are constants defined
// in a header, so every unit that includes it has its own 56 and fills them in its static initializer. Few copies are
// read: the front end takes the HUD's colours from its own, the effects the lens flare's.
//
// A unit names its copy: CFM_SAV_DECLARE(camera) declares cfm_sav_<name>_camera, CFM_SAV_CONSTRUCT(camera) fills it.
// The names are On Tour's. It has no row for the three `unknown` ones.

// COLOUR(unit, name, a, r, g, b)
#define CFM_SAV_RENDER_COLOURS(COLOUR, unit) \
    COLOUR(unit, Render_Halo_SUN_kSunColour, 1.0f, 1.0f, 1.0f, 0.5f) \
    COLOUR(unit, Render_Halo_SUN_LENS0_kLens0Colour, 0.499868f, 1.0f, 1.0f, 0.0f) \
    COLOUR(unit, Render_Halo_SUN_LENS1_kLens1Colour, 0.129517f, 1.0f, 1.0f, 0.0f) \
    COLOUR(unit, Render_Halo_SUN_LENS2_kLens2Colour, 0.224269f, 0.940231f, 0.542506f, 0.000403f) \
    COLOUR(unit, Render_Halo_SUN_LENS3_kLens3Colour, 0.465208f, 0.321705f, 0.994344f, 0.0f) \
    COLOUR(unit, Render_Halo_SUN_LENS4_kLens4Colour, 0.177926f, 1.0f, 1.0f, 0.0f) \
    COLOUR(unit, Render_Halo_SUN_LENS5_kLens5Colour, 0.441174f, 0.413886f, 0.321126f, 0.439824f) \
    COLOUR(unit, Render_Halo_SUN_LENS6_kLens6Colour, 0.500997f, 0.248496f, 1.0f, 1.0f) \
    COLOUR(unit, Render_Halo_SUN_LENS7_kLens7Colour, 0.276873f, 0.639562f, 0.134239f, 0.0f) \
    COLOUR(unit, Render_Halo_SUN_LENS8_kLens8Colour, 0.893644f, 0.526347f, 0.505145f, 0.86873f) \
    COLOUR(unit, Render_Irradiance_kAmbientModulate, 1.0f, 1.0f, 1.0f, 1.0f) \
    COLOUR(unit, Render_Sky_kSkyColor, 1.0f, 0.0f, 0.0f, 0.0f) \
    COLOUR(unit, Render_VisualFX_RenderState_ColourScale, 1.0f, 0.55f, 0.535f, 0.55f) \
    COLOUR(unit, Render_VisualFX_RenderState_kDefaultGroundColour, 1.0f, 1.0f, 1.0f, 1.0f) \
    COLOUR(unit, Render_VisualFX_RenderState_kDefaultLightMapColour, 1.0f, 1.0f, 1.0f, 1.0f)

#define CFM_SAV_HUD_COLOURS(COLOUR, unit) \
    COLOUR(unit, FE_HUD_BigRadio_kBigRadioTextGeneralColour, 1.0f, 0.0f, 0.0f, 0.0f) \
    COLOUR(unit, FE_HUD_BigRadio_kBigRadioTextHeaderColour, 1.0f, 0.0f, 0.0f, 0.0f) \
    COLOUR(unit, FE_HUD_BigRadio_kBigRadioTextSongColour, 1.0f, 1.0f, 1.0f, 1.0f) \
    COLOUR(unit, FE_HUD_Bonus_kBonusIncreaseAnimColour, 1.0f, 0.5f, 1.0f, 0.5f) \
    COLOUR(unit, FE_HUD_Bonus_kComboIncreaseAnimColour, 1.0f, 0.5f, 1.0f, 0.5f) \
    COLOUR(unit, FE_HUD_Bonus_kEarnBonusConfirmAnimColour, 1.0f, 0.5f, 1.0f, 0.5f) \
    COLOUR(unit, FE_HUD_Boost_kBoostBarHighColour, 1.0f, 0.782812f, 0.061719f, 0.039844f) \
    COLOUR(unit, FE_HUD_Boost_kBoostBarLowColour, 1.0f, 1.0f, 0.798826f, 0.0f) \
    COLOUR(unit, FE_HUD_Boost_kBoostBarMidColour, 0.988671f, 0.92305f, 0.343117f, 0.0f) \
    COLOUR(unit, FE_HUD_Boost_kUberPowerGlowColour, 1.0f, 1.0f, 1.0f, 1.0f) \
    COLOUR(unit, FE_HUD_Boost_kUberGlowColourLevel1, 1.0f, 1.0f, 0.797643f, 0.0f) \
    COLOUR(unit, FE_HUD_Boost_kUberGlowColourLevel2, 1.0f, 0.922267f, 0.341797f, 0.0f) \
    COLOUR(unit, FE_HUD_Boost_kUberGlowColourLevel3, 1.0f, 0.784764f, 0.060547f, 0.040625f) \
    COLOUR(unit, FE_HUD_Boost_kUberGlowColourLevel4, 1.0f, 0.8f, 0.45f, 1.0f) \
    COLOUR(unit, FE_HUD_Collectibles_kGetCollectibleCountChangeColour, 1.0f, 0.328126f, 1.0f, 0.353906f) \
    COLOUR(unit, FE_HUD_Finish_kFinishResultsMsgColour, 1.0f, 1.0f, 1.0f, 1.0f) \
    COLOUR(unit, FE_HUD_GeneralStatus_kRiderStatusValueMsgColour, 1.0f, 1.0f, 1.0f, 1.0f) \
    COLOUR(unit, FE_HUD_Mail_kMailColourHilite, 1.0f, 0.861329f, 0.381248f, 0.0f) \
    COLOUR(unit, FE_HUD_Mail_kMailColourNormal, 1.0f, 1.0f, 1.0f, 1.0f) \
    COLOUR(unit, FE_HUD_Mission_kMissionStatusCompleteColour, 1.0f, 0.324438f, 1.0f, 0.0f) \
    COLOUR(unit, FE_HUD_Mission_kMissionIDColour, 1.0f, 1.0f, 1.0f, 1.0f) \
    COLOUR(unit, FE_HUD_Mission_kMissionStatusIncompleteColour, 1.0f, 1.0f, 0.0f, 0.0f) \
    COLOUR(unit, FE_HUD_Net_kMessageBkgdColour, 0.700706f, 0.0f, 0.0f, 0.0f) \
    COLOUR(unit, FE_HUD_OppPointDiff_kOppPointDiffAheadColour, 1.0f, 0.782853f, 0.061406f, 0.041463f) \
    COLOUR(unit, FE_HUD_OppPointDiff_kOppPointDiffBehindColour, 1.0f, 0.324876f, 1.0f, 0.352801f) \
    COLOUR(unit, FE_HUD_OppPointDiff_kOppPointDiffJustBehindColour, 1.0f, 1.0f, 0.797736f, 0.0f) \
    COLOUR(unit, FE_HUD_PtChallenge_kPtChallengeSuccessColour, 1.0f, 0.493749f, 1.0f, 0.491797f) \
    COLOUR(unit, FE_HUD_unknown1, 1.0f, 1.0f, 1.0f, 1.0f) \
    COLOUR(unit, FE_HUD_unknown2, 1.0f, 0.8f, 1.0f, 0.8f) \
    COLOUR(unit, FE_HUD_unknown3, 1.0f, 1.0f, 0.0f, 0.0f) \
    COLOUR(unit, FE_HUD_SlopeStyle_kSSPlayerRankBoxColour, 1.0f, 1.0f, 0.0f, 0.0f) \
    COLOUR(unit, FE_HUD_Time_kTimeExpiryWarningColour, 1.0f, 1.0f, 0.0f, 0.0f) \
    COLOUR(unit, FE_HUD_Trick_kLandTrickPointColourPeak, 1.0f, 0.327342f, 1.0f, 0.353905f) \
    COLOUR(unit, FE_HUD_Trick_kLandRepeatTrickPointColourPeak, 1.0f, 1.0f, 0.061f, 0.039f) \
    COLOUR(unit, FE_HUD_Trick_kTrickColourLevel1, 1.0f, 1.0f, 0.799998f, 0.0f) \
    COLOUR(unit, FE_HUD_Trick_kTrickColourLevel2, 1.0f, 0.958984f, 0.614379f, 0.0f) \
    COLOUR(unit, FE_HUD_Trick_kTrickColourLevel3, 1.0f, 0.928515f, 0.339984f, 0.0f) \
    COLOUR(unit, FE_HUD_Trick_kTrickColourLevel4, 1.0f, 0.873825f, 0.249317f, 0.017578f) \
    COLOUR(unit, FE_HUD_Trick_kTrickColourLevel5, 1.0f, 0.784374f, 0.061328f, 0.039453f) \
    COLOUR(unit, FE_HUD_Trick_kTrickMultAnimColour, 1.0f, 0.0f, 1.0f, 0.0f) \
    COLOUR(unit, FE_HUD_WipeoutMeter_kWipeoutRecoverFillColour, 1.0f, 1.0f, 0.0f, 0.0f)

#define CFM_SAV_DECLARE_COLOUR(unit, name, a, r, g, b) extern tARGB cfm_sav_##name##_##unit;
#define CFM_SAV_CONSTRUCT_COLOUR(unit, name, a, r, g, b) new (&cfm_sav_##name##_##unit) tARGB(a, r, g, b);

#define CFM_SAV_DECLARE(unit) \
    CFM_SAV_RENDER_COLOURS(CFM_SAV_DECLARE_COLOUR, unit) \
    CFM_SAV_HUD_COLOURS(CFM_SAV_DECLARE_COLOUR, unit)

// The two groups on their own: confman builds its curves between them.
#define CFM_SAV_CONSTRUCT_RENDER(unit) CFM_SAV_RENDER_COLOURS(CFM_SAV_CONSTRUCT_COLOUR, unit)
#define CFM_SAV_CONSTRUCT_HUD(unit) CFM_SAV_HUD_COLOURS(CFM_SAV_CONSTRUCT_COLOUR, unit)

#define CFM_SAV_CONSTRUCT(unit) \
    CFM_SAV_CONSTRUCT_RENDER(unit) \
    CFM_SAV_CONSTRUCT_HUD(unit)

// The same without placement new, as g++ constructs a static object: new's two copies of the address cost no code, but
// gcc's hash tables are sized by the number of instructions, and be/all_in_one_be's initializer shows that (one register
// pair). No other unit's tells the two apart.
inline void ConstructColour(tARGB& colour, float a, float r, float g, float b)
{
    colour[0] = a;
    colour[1] = r;
    colour[2] = g;
    colour[3] = b;
}
#define CFM_SAV_CONSTRUCT_STATIC_COLOUR(unit, name, a, r, g, b) ConstructColour(cfm_sav_##name##_##unit, a, r, g, b);
#define CFM_SAV_CONSTRUCT_STATIC(unit) \
    CFM_SAV_RENDER_COLOURS(CFM_SAV_CONSTRUCT_STATIC_COLOUR, unit) \
    CFM_SAV_HUD_COLOURS(CFM_SAV_CONSTRUCT_STATIC_COLOUR, unit)

#endif
