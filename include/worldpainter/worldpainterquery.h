#ifndef WORLDPAINTER_WORLDPAINTERQUERY_H
#define WORLDPAINTER_WORLDPAINTERQUERY_H
#pragma interface

// What the courses are painted with, for the one who asks: a tWorldPainterQuery for a kind of setting (fog, light,
// music ...), whose tWPInGameData_... holds the settings at the last place asked about. From one region to the next
// they blend. The names are EA's (docs/classes/worldpainterquery.md).

#include "layout.h"
#include "vtable.h"
#include "worldpainter/regiontypes.h"

struct cWorldPainterLayer;
struct cReplayFramePtr;
struct tWPRegion;

// A painted name (irradiance map names of tWPInGameData_Lighting). On Tour: one member m_nameId of an 8-byte union type
// (DWARF name lost); retail copies it with 8-byte moves and compares it as two words (tWPNameField::operatorNotEqual).
struct tWPNameField;

struct tWPNameField {
    // m_nameId[1] of a resolved field (name ours).
    enum { kResolved = 0x123400 };
    union {
        int m_nameId[2];            // 0x0
        char m_name[8];             // 0x0 the name before it is resolved:
    };

    tWPNameField() { m_nameId[0] = m_nameId[1] = 0; }
    int operator!=(const tWPNameField& rhs) const;
};

CHECK_OFFSET(tWPNameField, m_nameId, 0x0);
CHECK_SIZE(tWPNameField, 0x8);

// The file side's base.
struct tWPData {
    float m_blendData;              // 0x0 how far the way from one region to the next is; negative: a part each time
};

CHECK_OFFSET(tWPData, m_blendData, 0x0);
CHECK_SIZE(tWPData, 0x4);

// What tWPInGameData's own getters return: the base holds no settings, so retail returns a reference to address 0
// (move $2,$0), and each subclass overrides the getters of the settings it holds. The host returns a zeroed value.
template <class T> inline const T& tWPNoSetting()
{
#ifdef HOST
    static const T none = T();
    return none;
#else
    return *(const T*)0;
#endif
}

// The in-game side's base.
struct tWPInGameData {
    // m_wpTravelDistance of one that has not been anywhere, and queryPosition's blend for as the region says (the name
    // ours).
#define kUnpainted -99999.0f
    float m_wpTravelDistance;       // 0x0 how far the one who asks has moved in the region
    // 0x4: the vptr (after the one data member, as g++ 2.95 places it).
    virtual const int& Type() const { return tWPNoSetting<int>(); }   // 1
    virtual const int& Value() const { return tWPNoSetting<int>(); }   // 2
    virtual const int& MixPreset() const { return tWPNoSetting<int>(); }   // 3
    virtual const int& BankID() const { return tWPNoSetting<int>(); }   // 4
    virtual const int& SpeechID() const { return tWPNoSetting<int>(); }   // 5
    virtual const float& DrawDistance() const { return tWPNoSetting<float>(); }   // 6
    virtual const float& FogDensity() const { return tWPNoSetting<float>(); }   // 7
    virtual const float& FogNear() const { return tWPNoSetting<float>(); }   // 8
    virtual const float& FogFar() const { return tWPNoSetting<float>(); }   // 9
    virtual const float& FogColourR() const { return tWPNoSetting<float>(); }   // 10
    virtual const float& FogColourG() const { return tWPNoSetting<float>(); }   // 11
    virtual const float& FogColourB() const { return tWPNoSetting<float>(); }   // 12
    virtual const float& LightGlowCutoff() const { return tWPNoSetting<float>(); }   // 13
    virtual const float& LightGlowCutoffScale() const { return tWPNoSetting<float>(); }   // 14
    virtual const float& LightGlowCopyIntensity() const { return tWPNoSetting<float>(); }   // 15
    virtual const float& LightGlowSourceIntensity() const { return tWPNoSetting<float>(); }   // 16
    virtual const float& LightGlowFrameIntensity() const { return tWPNoSetting<float>(); }   // 17
    virtual const float& LightGlowBlend2() const { return tWPNoSetting<float>(); }   // 18
    virtual const float& LightGlowBlend3() const { return tWPNoSetting<float>(); }   // 19
    virtual const float& ScreenTintScaleR() const { return tWPNoSetting<float>(); }   // 20
    virtual const float& ScreenTintScaleG() const { return tWPNoSetting<float>(); }   // 21
    virtual const float& ScreenTintScaleB() const { return tWPNoSetting<float>(); }   // 22
    virtual const float& ScreenTintOffsetR() const { return tWPNoSetting<float>(); }   // 23
    virtual const float& ScreenTintOffsetG() const { return tWPNoSetting<float>(); }   // 24
    virtual const float& ScreenTintOffsetB() const { return tWPNoSetting<float>(); }   // 25
    virtual const float& SkyBoxRotation() const { return tWPNoSetting<float>(); }   // 26
    virtual const float& SunPitchOffset() const { return tWPNoSetting<float>(); }   // 27
    virtual const float& SunYawOffset() const { return tWPNoSetting<float>(); }   // 28
    virtual const float& SunColorR() const { return tWPNoSetting<float>(); }   // 29
    virtual const float& SunColorG() const { return tWPNoSetting<float>(); }   // 30
    virtual const float& SunColorB() const { return tWPNoSetting<float>(); }   // 31
    virtual const float& SunIntensity() const { return tWPNoSetting<float>(); }   // 32
    virtual const int& SunType() const { return tWPNoSetting<int>(); }   // 33
    virtual const float& LensIntensity() const { return tWPNoSetting<float>(); }   // 34
    virtual const float& SunRadius() const { return tWPNoSetting<float>(); }   // 35
    virtual const float& SnowSparkleDensity() const { return tWPNoSetting<float>(); }   // 36
    virtual const tWPNameField & LightIrradianceName() const { return tWPNoSetting<tWPNameField>(); }   // 37
    virtual const tWPNameField & ShadowIrradianceName() const { return tWPNoSetting<tWPNameField>(); }   // 38
    virtual const tWPNameField & TunnelIrradianceName() const { return tWPNoSetting<tWPNameField>(); }   // 39
    virtual const tWPNameField & ObjectIrradianceName() const { return tWPNoSetting<tWPNameField>(); }   // 40
    virtual const float& AmbientLightIntensityOffset() const { return tWPNoSetting<float>(); }   // 41
    virtual const float& RimLightIntensityOffset() const { return tWPNoSetting<float>(); }   // 42
    virtual const float& SnowIntensity() const { return tWPNoSetting<float>(); }   // 43
    virtual const float& FlakeSize() const { return tWPNoSetting<float>(); }   // 44
    virtual const float& WindIntensity() const { return tWPNoSetting<float>(); }   // 45
    virtual const float& WindRotation() const { return tWPNoSetting<float>(); }   // 46
    virtual const float& PlayerWindIntensity() const { return tWPNoSetting<float>(); }   // 47
    virtual const float& Temperature() const { return tWPNoSetting<float>(); }   // 48
    virtual const float& SnowFlurries() const { return tWPNoSetting<float>(); }   // 49
    virtual const float& SnowGravityMultiplier() const { return tWPNoSetting<float>(); }   // 50
    virtual const float& SnowFluffItensity() const { return tWPNoSetting<float>(); }   // 51
    virtual const float& SnowFluffWindIntensity() const { return tWPNoSetting<float>(); }   // 52
    virtual const float& LightningChance() const { return tWPNoSetting<float>(); }   // 53
    virtual const float& SnowFlakeColourA() const { return tWPNoSetting<float>(); }   // 54
    virtual const float& SnowFlakeColourR() const { return tWPNoSetting<float>(); }   // 55
    virtual const float& SnowFlakeColourG() const { return tWPNoSetting<float>(); }   // 56
    virtual const float& SnowFlakeColourB() const { return tWPNoSetting<float>(); }   // 57
    virtual const float& SnowFluffColourA() const { return tWPNoSetting<float>(); }   // 58
    virtual const float& SnowFluffColourR() const { return tWPNoSetting<float>(); }   // 59
    virtual const float& SnowFluffColourG() const { return tWPNoSetting<float>(); }   // 60
    virtual const float& SnowFluffColourB() const { return tWPNoSetting<float>(); }   // 61
    virtual const int& Level() const { return tWPNoSetting<int>(); }   // 62
    virtual const float& PointRate() const { return tWPNoSetting<float>(); }   // 63
    virtual void writeToReplayFrame(cReplayFramePtr* frame) const = 0; // 64
    virtual void readFromReplayFrame(cReplayFramePtr* frame) = 0;   // 65
    virtual void blend(const tWPData* data, float blend) = 0;       // 66
    virtual void debugBlend() {}                                      // 67
    virtual bool isEqual(const tWPData* data) = 0;                  // 68
    virtual void setDefaults() = 0;                                 // 69

    void blend(int* dst, int* src, float blend);
    void blend1(float* dst, float* src, float blend);
};

CHECK_OFFSET(tWPInGameData, m_wpTravelDistance, 0x0);
CHECK_SIZE(tWPInGameData, 0x8);

// ---- The painted data of one region (the file side; tWPRegion::m_pData points at one).
struct tWPData_MusicTrigger {
    float m_blendData;               // 0x00 how far the way from one region to the next is; negative: a part each time
    int m_Type;                      // 0x04
    int m_Value;                     // 0x08
};

CHECK_OFFSET(tWPData_MusicTrigger, m_blendData, 0x00);
CHECK_OFFSET(tWPData_MusicTrigger, m_Type, 0x04);
CHECK_OFFSET(tWPData_MusicTrigger, m_Value, 0x08);
CHECK_SIZE(tWPData_MusicTrigger, 0x0C);

struct tWPData_Mix {
    float m_blendData;               // 0x00 how far the way from one region to the next is; negative: a part each time
    int m_MixPreset;                 // 0x04
};

CHECK_OFFSET(tWPData_Mix, m_blendData, 0x00);
CHECK_OFFSET(tWPData_Mix, m_MixPreset, 0x04);
CHECK_SIZE(tWPData_Mix, 0x08);

struct tWPData_Ambience {
    float m_blendData;               // 0x00 how far the way from one region to the next is; negative: a part each time
    int m_BankID;                    // 0x04
};

CHECK_OFFSET(tWPData_Ambience, m_blendData, 0x00);
CHECK_OFFSET(tWPData_Ambience, m_BankID, 0x04);
CHECK_SIZE(tWPData_Ambience, 0x08);

struct tWPData_Speech {
    float m_blendData;               // 0x00 how far the way from one region to the next is; negative: a part each time
    int m_SpeechID;                  // 0x04
};

CHECK_OFFSET(tWPData_Speech, m_blendData, 0x00);
CHECK_OFFSET(tWPData_Speech, m_SpeechID, 0x04);
CHECK_SIZE(tWPData_Speech, 0x08);

struct tWPData_Camera {
    float m_blendData;               // 0x00 how far the way from one region to the next is; negative: a part each time
    float m_DrawDistance;            // 0x04
};

CHECK_OFFSET(tWPData_Camera, m_blendData, 0x00);
CHECK_OFFSET(tWPData_Camera, m_DrawDistance, 0x04);
CHECK_SIZE(tWPData_Camera, 0x08);

struct tWPData_Fog {
    float m_blendData;               // 0x00 how far the way from one region to the next is; negative: a part each time
    float m_FogDensity;              // 0x04
    float m_FogNear;                 // 0x08
    float m_FogFar;                  // 0x0C
    float m_FogColourR;              // 0x10
    float m_FogColourG;              // 0x14
    float m_FogColourB;              // 0x18
};

CHECK_OFFSET(tWPData_Fog, m_blendData, 0x00);
CHECK_OFFSET(tWPData_Fog, m_FogDensity, 0x04);
CHECK_OFFSET(tWPData_Fog, m_FogNear, 0x08);
CHECK_OFFSET(tWPData_Fog, m_FogFar, 0x0C);
CHECK_OFFSET(tWPData_Fog, m_FogColourR, 0x10);
CHECK_OFFSET(tWPData_Fog, m_FogColourG, 0x14);
CHECK_OFFSET(tWPData_Fog, m_FogColourB, 0x18);
CHECK_SIZE(tWPData_Fog, 0x1C);

struct tWPData_LightGlow {
    float m_blendData;               // 0x00 how far the way from one region to the next is; negative: a part each time
    float m_LightGlowCutoff;         // 0x04
    float m_LightGlowCutoffScale;    // 0x08
    float m_LightGlowCopyIntensity;  // 0x0C
    float m_LightGlowSourceIntensity; // 0x10
    float m_LightGlowFrameIntensity; // 0x14
    float m_LightGlowBlend2;         // 0x18
    float m_LightGlowBlend3;         // 0x1C
};

CHECK_OFFSET(tWPData_LightGlow, m_blendData, 0x00);
CHECK_OFFSET(tWPData_LightGlow, m_LightGlowCutoff, 0x04);
CHECK_OFFSET(tWPData_LightGlow, m_LightGlowCutoffScale, 0x08);
CHECK_OFFSET(tWPData_LightGlow, m_LightGlowCopyIntensity, 0x0C);
CHECK_OFFSET(tWPData_LightGlow, m_LightGlowSourceIntensity, 0x10);
CHECK_OFFSET(tWPData_LightGlow, m_LightGlowFrameIntensity, 0x14);
CHECK_OFFSET(tWPData_LightGlow, m_LightGlowBlend2, 0x18);
CHECK_OFFSET(tWPData_LightGlow, m_LightGlowBlend3, 0x1C);
CHECK_SIZE(tWPData_LightGlow, 0x20);

struct tWPData_ScreenTint {
    float m_blendData;               // 0x00 how far the way from one region to the next is; negative: a part each time
    float m_ScreenTintScaleR;        // 0x04
    float m_ScreenTintScaleG;        // 0x08
    float m_ScreenTintScaleB;        // 0x0C
    float m_ScreenTintOffsetR;       // 0x10
    float m_ScreenTintOffsetG;       // 0x14
    float m_ScreenTintOffsetB;       // 0x18
};

CHECK_OFFSET(tWPData_ScreenTint, m_blendData, 0x00);
CHECK_OFFSET(tWPData_ScreenTint, m_ScreenTintScaleR, 0x04);
CHECK_OFFSET(tWPData_ScreenTint, m_ScreenTintScaleG, 0x08);
CHECK_OFFSET(tWPData_ScreenTint, m_ScreenTintScaleB, 0x0C);
CHECK_OFFSET(tWPData_ScreenTint, m_ScreenTintOffsetR, 0x10);
CHECK_OFFSET(tWPData_ScreenTint, m_ScreenTintOffsetG, 0x14);
CHECK_OFFSET(tWPData_ScreenTint, m_ScreenTintOffsetB, 0x18);
CHECK_SIZE(tWPData_ScreenTint, 0x1C);

struct tWPData_SkyBox {
    float m_blendData;               // 0x00 how far the way from one region to the next is; negative: a part each time
    float m_SkyBoxRotation;          // 0x04
};

CHECK_OFFSET(tWPData_SkyBox, m_blendData, 0x00);
CHECK_OFFSET(tWPData_SkyBox, m_SkyBoxRotation, 0x04);
CHECK_SIZE(tWPData_SkyBox, 0x08);

struct tWPData_Sun {
    float m_blendData;               // 0x00 how far the way from one region to the next is; negative: a part each time
    float m_SunPitchOffset;          // 0x04
    float m_SunYawOffset;            // 0x08
    float m_SunColorR;               // 0x0C
    float m_SunColorG;               // 0x10
    float m_SunColorB;               // 0x14
    float m_SunIntensity;            // 0x18
    int m_SunType;                   // 0x1C
    float m_LensIntensity;           // 0x20
    float m_SunRadius;               // 0x24
};

CHECK_OFFSET(tWPData_Sun, m_blendData, 0x00);
CHECK_OFFSET(tWPData_Sun, m_SunPitchOffset, 0x04);
CHECK_OFFSET(tWPData_Sun, m_SunYawOffset, 0x08);
CHECK_OFFSET(tWPData_Sun, m_SunColorR, 0x0C);
CHECK_OFFSET(tWPData_Sun, m_SunColorG, 0x10);
CHECK_OFFSET(tWPData_Sun, m_SunColorB, 0x14);
CHECK_OFFSET(tWPData_Sun, m_SunIntensity, 0x18);
CHECK_OFFSET(tWPData_Sun, m_SunType, 0x1C);
CHECK_OFFSET(tWPData_Sun, m_LensIntensity, 0x20);
CHECK_OFFSET(tWPData_Sun, m_SunRadius, 0x24);
CHECK_SIZE(tWPData_Sun, 0x28);

struct tWPData_Surface {
    float m_blendData;               // 0x00 how far the way from one region to the next is; negative: a part each time
    float m_SnowSparkleDensity;      // 0x04
};

CHECK_OFFSET(tWPData_Surface, m_blendData, 0x00);
CHECK_OFFSET(tWPData_Surface, m_SnowSparkleDensity, 0x04);
CHECK_SIZE(tWPData_Surface, 0x08);

struct tWPData_Lighting {
    float m_blendData;               // 0x00 how far the way from one region to the next is; negative: a part each time
    tWPNameField m_LightIrradianceName; // 0x04
    tWPNameField m_ShadowIrradianceName; // 0x0C
    tWPNameField m_TunnelIrradianceName; // 0x14
    tWPNameField m_ObjectIrradianceName; // 0x1C
    float m_AmbientLightIntensityOffset; // 0x24
    float m_RimLightIntensityOffset; // 0x28
};

CHECK_OFFSET(tWPData_Lighting, m_blendData, 0x00);
CHECK_OFFSET(tWPData_Lighting, m_LightIrradianceName, 0x04);
CHECK_OFFSET(tWPData_Lighting, m_ShadowIrradianceName, 0x0C);
CHECK_OFFSET(tWPData_Lighting, m_TunnelIrradianceName, 0x14);
CHECK_OFFSET(tWPData_Lighting, m_ObjectIrradianceName, 0x1C);
CHECK_OFFSET(tWPData_Lighting, m_AmbientLightIntensityOffset, 0x24);
CHECK_OFFSET(tWPData_Lighting, m_RimLightIntensityOffset, 0x28);
CHECK_SIZE(tWPData_Lighting, 0x2C);

struct tWPData_Weather {
    float m_blendData;               // 0x00 how far the way from one region to the next is; negative: a part each time
    float m_SnowIntensity;           // 0x04
    float m_FlakeSize;               // 0x08
    float m_WindIntensity;           // 0x0C
    float m_WindRotation;            // 0x10
    float m_PlayerWindIntensity;     // 0x14
    float m_Temperature;             // 0x18
    float m_SnowFlurries;            // 0x1C
    float m_SnowGravityMultiplier;   // 0x20
    float m_SnowFluffItensity;       // 0x24
    float m_SnowFluffWindIntensity;  // 0x28
    float m_LightningChance;         // 0x2C
    float m_SnowFlakeColourA;        // 0x30
    float m_SnowFlakeColourR;        // 0x34
    float m_SnowFlakeColourG;        // 0x38
    float m_SnowFlakeColourB;        // 0x3C
    float m_SnowFluffColourA;        // 0x40
    float m_SnowFluffColourR;        // 0x44
    float m_SnowFluffColourG;        // 0x48
    float m_SnowFluffColourB;        // 0x4C
};

CHECK_OFFSET(tWPData_Weather, m_blendData, 0x00);
CHECK_OFFSET(tWPData_Weather, m_SnowIntensity, 0x04);
CHECK_OFFSET(tWPData_Weather, m_FlakeSize, 0x08);
CHECK_OFFSET(tWPData_Weather, m_WindIntensity, 0x0C);
CHECK_OFFSET(tWPData_Weather, m_WindRotation, 0x10);
CHECK_OFFSET(tWPData_Weather, m_PlayerWindIntensity, 0x14);
CHECK_OFFSET(tWPData_Weather, m_Temperature, 0x18);
CHECK_OFFSET(tWPData_Weather, m_SnowFlurries, 0x1C);
CHECK_OFFSET(tWPData_Weather, m_SnowGravityMultiplier, 0x20);
CHECK_OFFSET(tWPData_Weather, m_SnowFluffItensity, 0x24);
CHECK_OFFSET(tWPData_Weather, m_SnowFluffWindIntensity, 0x28);
CHECK_OFFSET(tWPData_Weather, m_LightningChance, 0x2C);
CHECK_OFFSET(tWPData_Weather, m_SnowFlakeColourA, 0x30);
CHECK_OFFSET(tWPData_Weather, m_SnowFlakeColourR, 0x34);
CHECK_OFFSET(tWPData_Weather, m_SnowFlakeColourG, 0x38);
CHECK_OFFSET(tWPData_Weather, m_SnowFlakeColourB, 0x3C);
CHECK_OFFSET(tWPData_Weather, m_SnowFluffColourA, 0x40);
CHECK_OFFSET(tWPData_Weather, m_SnowFluffColourR, 0x44);
CHECK_OFFSET(tWPData_Weather, m_SnowFluffColourG, 0x48);
CHECK_OFFSET(tWPData_Weather, m_SnowFluffColourB, 0x4C);
CHECK_SIZE(tWPData_Weather, 0x50);

struct tWPData_Danger {
    float m_blendData;               // 0x00 how far the way from one region to the next is; negative: a part each time
    int m_Level;                     // 0x04
    float m_PointRate;               // 0x08
};

CHECK_OFFSET(tWPData_Danger, m_blendData, 0x00);
CHECK_OFFSET(tWPData_Danger, m_Level, 0x04);
CHECK_OFFSET(tWPData_Danger, m_PointRate, 0x08);
CHECK_SIZE(tWPData_Danger, 0x0C);

// ---- The blended in-game values, one subclass per region type (tWorldPainterQuery::m_data points at one). Each value
// has a pair: m_<X> (the blended value the getter returns) and m_last<X> (the last target blended towards; blend stores
// the rhs value there).
struct tWPInGameData_MusicTrigger : public tWPInGameData {
    int m_Type;                      // 0x08
    int m_lastType;                  // 0x0C
    int m_Value;                     // 0x10
    int m_lastValue;                 // 0x14

    tWPInGameData_MusicTrigger();
    virtual void setDefaults();
    virtual void readFromReplayFrame(cReplayFramePtr* frame);
    virtual void writeToReplayFrame(cReplayFramePtr* frame) const;
    virtual void blend(const tWPData* data, float blendFactor);
    virtual bool isEqual(const tWPData* data);
    // Overrides of tWPInGameData's getters: each returns its own member.
    virtual const int& Type() const { return m_Type; }
    virtual const int& Value() const { return m_Value; }
    virtual void debugBlend();
};

CHECK_OFFSET(tWPInGameData_MusicTrigger, m_Type, 0x08);
CHECK_OFFSET(tWPInGameData_MusicTrigger, m_lastType, 0x0C);
CHECK_OFFSET(tWPInGameData_MusicTrigger, m_Value, 0x10);
CHECK_OFFSET(tWPInGameData_MusicTrigger, m_lastValue, 0x14);
CHECK_SIZE(tWPInGameData_MusicTrigger, 0x18);
RETAIL_VTABLE_ALIAS("_vt$26tWPInGameData_MusicTrigger", "tWPInGameData_MusicTrigger_vtbl")

struct tWPInGameData_Mix : public tWPInGameData {
    int m_MixPreset;                 // 0x08
    int m_lastMixPreset;             // 0x0C

    tWPInGameData_Mix();
    virtual void setDefaults();
    virtual void readFromReplayFrame(cReplayFramePtr* frame);
    virtual void writeToReplayFrame(cReplayFramePtr* frame) const;
    virtual void blend(const tWPData* data, float blendFactor);
    virtual bool isEqual(const tWPData* data);
    // Overrides of tWPInGameData's getters: each returns its own member.
    virtual const int& MixPreset() const { return m_MixPreset; }
    virtual void debugBlend();
};

CHECK_OFFSET(tWPInGameData_Mix, m_MixPreset, 0x08);
CHECK_OFFSET(tWPInGameData_Mix, m_lastMixPreset, 0x0C);
CHECK_SIZE(tWPInGameData_Mix, 0x10);
RETAIL_VTABLE_ALIAS("_vt$17tWPInGameData_Mix", "tWPInGameData_Mix_vtbl")

struct tWPInGameData_Ambience : public tWPInGameData {
    int m_BankID;                    // 0x08
    int m_lastBankID;                // 0x0C

    tWPInGameData_Ambience();
    virtual void setDefaults();
    virtual void readFromReplayFrame(cReplayFramePtr* frame);
    virtual void writeToReplayFrame(cReplayFramePtr* frame) const;
    virtual void blend(const tWPData* data, float blendFactor);
    virtual bool isEqual(const tWPData* data);
    // Overrides of tWPInGameData's getters: each returns its own member.
    virtual const int& BankID() const { return m_BankID; }
    virtual void debugBlend();
};

CHECK_OFFSET(tWPInGameData_Ambience, m_BankID, 0x08);
CHECK_OFFSET(tWPInGameData_Ambience, m_lastBankID, 0x0C);
CHECK_SIZE(tWPInGameData_Ambience, 0x10);
RETAIL_VTABLE_ALIAS("_vt$22tWPInGameData_Ambience", "tWPInGameData_Ambience_vtbl")

struct tWPInGameData_Speech : public tWPInGameData {
    int m_SpeechID;                  // 0x08
    int m_lastSpeechID;              // 0x0C

    tWPInGameData_Speech();
    virtual void setDefaults();
    virtual void readFromReplayFrame(cReplayFramePtr* frame);
    virtual void writeToReplayFrame(cReplayFramePtr* frame) const;
    virtual void blend(const tWPData* data, float blendFactor);
    virtual bool isEqual(const tWPData* data);
    // Overrides of tWPInGameData's getters: each returns its own member.
    virtual const int& SpeechID() const { return m_SpeechID; }
    virtual void debugBlend();
};

CHECK_OFFSET(tWPInGameData_Speech, m_SpeechID, 0x08);
CHECK_OFFSET(tWPInGameData_Speech, m_lastSpeechID, 0x0C);
CHECK_SIZE(tWPInGameData_Speech, 0x10);
RETAIL_VTABLE_ALIAS("_vt$20tWPInGameData_Speech", "tWPInGameData_Speech_vtbl")

struct tWPInGameData_Camera : public tWPInGameData {
    float m_DrawDistance;            // 0x08
    float m_lastDrawDistance;        // 0x0C

    tWPInGameData_Camera();
    virtual void setDefaults();
    virtual void readFromReplayFrame(cReplayFramePtr* frame);
    virtual void writeToReplayFrame(cReplayFramePtr* frame) const;
    virtual void blend(const tWPData* data, float blendFactor);
    virtual bool isEqual(const tWPData* data);
    // Overrides of tWPInGameData's getters: each returns its own member.
    virtual const float& DrawDistance() const { return m_DrawDistance; }
    virtual void debugBlend();
};

CHECK_OFFSET(tWPInGameData_Camera, m_DrawDistance, 0x08);
CHECK_OFFSET(tWPInGameData_Camera, m_lastDrawDistance, 0x0C);
CHECK_SIZE(tWPInGameData_Camera, 0x10);
RETAIL_VTABLE_ALIAS("_vt$20tWPInGameData_Camera", "tWPInGameData_Camera_vtbl")

struct tWPInGameData_Fog : public tWPInGameData {
    float m_FogDensity;              // 0x08
    float m_lastFogDensity;          // 0x0C
    float m_FogNear;                 // 0x10
    float m_lastFogNear;             // 0x14
    float m_FogFar;                  // 0x18
    float m_lastFogFar;              // 0x1C
    float m_FogColourR;              // 0x20
    float m_lastFogColourR;          // 0x24
    float m_FogColourG;              // 0x28
    float m_lastFogColourG;          // 0x2C
    float m_FogColourB;              // 0x30
    float m_lastFogColourB;          // 0x34

    tWPInGameData_Fog();
    virtual void setDefaults();
    virtual void readFromReplayFrame(cReplayFramePtr* frame);
    virtual void blend(const tWPData* data, float blendFactor);
    virtual bool isEqual(const tWPData* data);
    virtual void writeToReplayFrame(cReplayFramePtr* frame) const;
    // Overrides of tWPInGameData's getters: each returns its own member.
    virtual const float& FogDensity() const { return m_FogDensity; }
    virtual const float& FogNear() const { return m_FogNear; }
    virtual const float& FogFar() const { return m_FogFar; }
    virtual const float& FogColourR() const { return m_FogColourR; }
    virtual const float& FogColourG() const { return m_FogColourG; }
    virtual const float& FogColourB() const { return m_FogColourB; }
    virtual void debugBlend();
};

CHECK_OFFSET(tWPInGameData_Fog, m_FogDensity, 0x08);
CHECK_OFFSET(tWPInGameData_Fog, m_lastFogDensity, 0x0C);
CHECK_OFFSET(tWPInGameData_Fog, m_FogNear, 0x10);
CHECK_OFFSET(tWPInGameData_Fog, m_lastFogNear, 0x14);
CHECK_OFFSET(tWPInGameData_Fog, m_FogFar, 0x18);
CHECK_OFFSET(tWPInGameData_Fog, m_lastFogFar, 0x1C);
CHECK_OFFSET(tWPInGameData_Fog, m_FogColourR, 0x20);
CHECK_OFFSET(tWPInGameData_Fog, m_lastFogColourR, 0x24);
CHECK_OFFSET(tWPInGameData_Fog, m_FogColourG, 0x28);
CHECK_OFFSET(tWPInGameData_Fog, m_lastFogColourG, 0x2C);
CHECK_OFFSET(tWPInGameData_Fog, m_FogColourB, 0x30);
CHECK_OFFSET(tWPInGameData_Fog, m_lastFogColourB, 0x34);
CHECK_SIZE(tWPInGameData_Fog, 0x38);
RETAIL_VTABLE_ALIAS("_vt$17tWPInGameData_Fog", "tWPInGameData_Fog_vtbl")

struct tWPInGameData_LightGlow : public tWPInGameData {
    float m_LightGlowCutoff;         // 0x08
    float m_lastLightGlowCutoff;     // 0x0C
    float m_LightGlowCutoffScale;    // 0x10
    float m_lastLightGlowCutoffScale; // 0x14
    float m_LightGlowCopyIntensity;  // 0x18
    float m_lastLightGlowCopyIntensity; // 0x1C
    float m_LightGlowSourceIntensity; // 0x20
    float m_lastLightGlowSourceIntensity; // 0x24
    float m_LightGlowFrameIntensity; // 0x28
    float m_lastLightGlowFrameIntensity; // 0x2C
    float m_LightGlowBlend2;         // 0x30
    float m_lastLightGlowBlend2;     // 0x34
    float m_LightGlowBlend3;         // 0x38
    float m_lastLightGlowBlend3;     // 0x3C

    tWPInGameData_LightGlow();
    virtual void setDefaults();
    virtual void readFromReplayFrame(cReplayFramePtr* frame);
    virtual void blend(const tWPData* data, float blendFactor);
    virtual bool isEqual(const tWPData* data);
    virtual void writeToReplayFrame(cReplayFramePtr* frame) const;
    // Overrides of tWPInGameData's getters: each returns its own member.
    virtual const float& LightGlowCutoff() const { return m_LightGlowCutoff; }
    virtual const float& LightGlowCutoffScale() const { return m_LightGlowCutoffScale; }
    virtual const float& LightGlowCopyIntensity() const { return m_LightGlowCopyIntensity; }
    virtual const float& LightGlowSourceIntensity() const { return m_LightGlowSourceIntensity; }
    virtual const float& LightGlowFrameIntensity() const { return m_LightGlowFrameIntensity; }
    virtual const float& LightGlowBlend2() const { return m_LightGlowBlend2; }
    virtual const float& LightGlowBlend3() const { return m_LightGlowBlend3; }
    virtual void debugBlend();
};

CHECK_OFFSET(tWPInGameData_LightGlow, m_LightGlowCutoff, 0x08);
CHECK_OFFSET(tWPInGameData_LightGlow, m_lastLightGlowCutoff, 0x0C);
CHECK_OFFSET(tWPInGameData_LightGlow, m_LightGlowCutoffScale, 0x10);
CHECK_OFFSET(tWPInGameData_LightGlow, m_lastLightGlowCutoffScale, 0x14);
CHECK_OFFSET(tWPInGameData_LightGlow, m_LightGlowCopyIntensity, 0x18);
CHECK_OFFSET(tWPInGameData_LightGlow, m_lastLightGlowCopyIntensity, 0x1C);
CHECK_OFFSET(tWPInGameData_LightGlow, m_LightGlowSourceIntensity, 0x20);
CHECK_OFFSET(tWPInGameData_LightGlow, m_lastLightGlowSourceIntensity, 0x24);
CHECK_OFFSET(tWPInGameData_LightGlow, m_LightGlowFrameIntensity, 0x28);
CHECK_OFFSET(tWPInGameData_LightGlow, m_lastLightGlowFrameIntensity, 0x2C);
CHECK_OFFSET(tWPInGameData_LightGlow, m_LightGlowBlend2, 0x30);
CHECK_OFFSET(tWPInGameData_LightGlow, m_lastLightGlowBlend2, 0x34);
CHECK_OFFSET(tWPInGameData_LightGlow, m_LightGlowBlend3, 0x38);
CHECK_OFFSET(tWPInGameData_LightGlow, m_lastLightGlowBlend3, 0x3C);
CHECK_SIZE(tWPInGameData_LightGlow, 0x40);
RETAIL_VTABLE_ALIAS("_vt$23tWPInGameData_LightGlow", "tWPInGameData_LightGlow_vtbl")

struct tWPInGameData_ScreenTint : public tWPInGameData {
    float m_ScreenTintScaleR;        // 0x08
    float m_lastScreenTintScaleR;    // 0x0C
    float m_ScreenTintScaleG;        // 0x10
    float m_lastScreenTintScaleG;    // 0x14
    float m_ScreenTintScaleB;        // 0x18
    float m_lastScreenTintScaleB;    // 0x1C
    float m_ScreenTintOffsetR;       // 0x20
    float m_lastScreenTintOffsetR;   // 0x24
    float m_ScreenTintOffsetG;       // 0x28
    float m_lastScreenTintOffsetG;   // 0x2C
    float m_ScreenTintOffsetB;       // 0x30
    float m_lastScreenTintOffsetB;   // 0x34

    tWPInGameData_ScreenTint();
    virtual void setDefaults();
    virtual void readFromReplayFrame(cReplayFramePtr* frame);
    virtual void blend(const tWPData* data, float blendFactor);
    virtual bool isEqual(const tWPData* data);
    virtual void writeToReplayFrame(cReplayFramePtr* baseFrame) const;
    // Overrides of tWPInGameData's getters: each returns its own member.
    virtual const float& ScreenTintScaleR() const { return m_ScreenTintScaleR; }
    virtual const float& ScreenTintScaleG() const { return m_ScreenTintScaleG; }
    virtual const float& ScreenTintScaleB() const { return m_ScreenTintScaleB; }
    virtual const float& ScreenTintOffsetR() const { return m_ScreenTintOffsetR; }
    virtual const float& ScreenTintOffsetG() const { return m_ScreenTintOffsetG; }
    virtual const float& ScreenTintOffsetB() const { return m_ScreenTintOffsetB; }
    virtual void debugBlend();
};

CHECK_OFFSET(tWPInGameData_ScreenTint, m_ScreenTintScaleR, 0x08);
CHECK_OFFSET(tWPInGameData_ScreenTint, m_lastScreenTintScaleR, 0x0C);
CHECK_OFFSET(tWPInGameData_ScreenTint, m_ScreenTintScaleG, 0x10);
CHECK_OFFSET(tWPInGameData_ScreenTint, m_lastScreenTintScaleG, 0x14);
CHECK_OFFSET(tWPInGameData_ScreenTint, m_ScreenTintScaleB, 0x18);
CHECK_OFFSET(tWPInGameData_ScreenTint, m_lastScreenTintScaleB, 0x1C);
CHECK_OFFSET(tWPInGameData_ScreenTint, m_ScreenTintOffsetR, 0x20);
CHECK_OFFSET(tWPInGameData_ScreenTint, m_lastScreenTintOffsetR, 0x24);
CHECK_OFFSET(tWPInGameData_ScreenTint, m_ScreenTintOffsetG, 0x28);
CHECK_OFFSET(tWPInGameData_ScreenTint, m_lastScreenTintOffsetG, 0x2C);
CHECK_OFFSET(tWPInGameData_ScreenTint, m_ScreenTintOffsetB, 0x30);
CHECK_OFFSET(tWPInGameData_ScreenTint, m_lastScreenTintOffsetB, 0x34);
CHECK_SIZE(tWPInGameData_ScreenTint, 0x38);
RETAIL_VTABLE_ALIAS("_vt$24tWPInGameData_ScreenTint", "tWPInGameData_ScreenTint_vtbl")

struct tWPInGameData_SkyBox : public tWPInGameData {
    float m_SkyBoxRotation;          // 0x08
    float m_lastSkyBoxRotation;      // 0x0C

    tWPInGameData_SkyBox();
    virtual void setDefaults();
    virtual void readFromReplayFrame(cReplayFramePtr* frame);
    virtual void writeToReplayFrame(cReplayFramePtr* frame) const;
    virtual void blend(const tWPData* data, float blendFactor);
    virtual bool isEqual(const tWPData* data);
    // Overrides of tWPInGameData's getters: each returns its own member.
    virtual const float& SkyBoxRotation() const { return m_SkyBoxRotation; }
    virtual void debugBlend();
};

CHECK_OFFSET(tWPInGameData_SkyBox, m_SkyBoxRotation, 0x08);
CHECK_OFFSET(tWPInGameData_SkyBox, m_lastSkyBoxRotation, 0x0C);
CHECK_SIZE(tWPInGameData_SkyBox, 0x10);
RETAIL_VTABLE_ALIAS("_vt$20tWPInGameData_SkyBox", "tWPInGameData_SkyBox_vtbl")

struct tWPInGameData_Sun : public tWPInGameData {
    float m_SunPitchOffset;          // 0x08
    float m_lastSunPitchOffset;      // 0x0C
    float m_SunYawOffset;            // 0x10
    float m_lastSunYawOffset;        // 0x14
    float m_SunColorR;               // 0x18
    float m_lastSunColorR;           // 0x1C
    float m_SunColorG;               // 0x20
    float m_lastSunColorG;           // 0x24
    float m_SunColorB;               // 0x28
    float m_lastSunColorB;           // 0x2C
    float m_SunIntensity;            // 0x30
    float m_lastSunIntensity;        // 0x34
    int m_SunType;                   // 0x38
    int m_lastSunType;               // 0x3C
    float m_LensIntensity;           // 0x40
    float m_lastLensIntensity;       // 0x44
    float m_SunRadius;               // 0x48
    float m_lastSunRadius;           // 0x4C

    tWPInGameData_Sun();
    virtual void setDefaults();
    virtual void blend(const tWPData* data, float blendFactor);
    virtual bool isEqual(const tWPData* data);
    virtual void readFromReplayFrame(cReplayFramePtr* baseFrame);
    virtual void writeToReplayFrame(cReplayFramePtr* baseFrame) const;
    // Overrides of tWPInGameData's getters: each returns its own member.
    virtual const float& SunPitchOffset() const { return m_SunPitchOffset; }
    virtual const float& SunYawOffset() const { return m_SunYawOffset; }
    virtual const float& SunColorR() const { return m_SunColorR; }
    virtual const float& SunColorG() const { return m_SunColorG; }
    virtual const float& SunColorB() const { return m_SunColorB; }
    virtual const float& SunIntensity() const { return m_SunIntensity; }
    virtual const int& SunType() const { return m_SunType; }
    virtual const float& LensIntensity() const { return m_LensIntensity; }
    virtual const float& SunRadius() const { return m_SunRadius; }
    virtual void debugBlend();
};

CHECK_OFFSET(tWPInGameData_Sun, m_SunPitchOffset, 0x08);
CHECK_OFFSET(tWPInGameData_Sun, m_lastSunPitchOffset, 0x0C);
CHECK_OFFSET(tWPInGameData_Sun, m_SunYawOffset, 0x10);
CHECK_OFFSET(tWPInGameData_Sun, m_lastSunYawOffset, 0x14);
CHECK_OFFSET(tWPInGameData_Sun, m_SunColorR, 0x18);
CHECK_OFFSET(tWPInGameData_Sun, m_lastSunColorR, 0x1C);
CHECK_OFFSET(tWPInGameData_Sun, m_SunColorG, 0x20);
CHECK_OFFSET(tWPInGameData_Sun, m_lastSunColorG, 0x24);
CHECK_OFFSET(tWPInGameData_Sun, m_SunColorB, 0x28);
CHECK_OFFSET(tWPInGameData_Sun, m_lastSunColorB, 0x2C);
CHECK_OFFSET(tWPInGameData_Sun, m_SunIntensity, 0x30);
CHECK_OFFSET(tWPInGameData_Sun, m_lastSunIntensity, 0x34);
CHECK_OFFSET(tWPInGameData_Sun, m_SunType, 0x38);
CHECK_OFFSET(tWPInGameData_Sun, m_lastSunType, 0x3C);
CHECK_OFFSET(tWPInGameData_Sun, m_LensIntensity, 0x40);
CHECK_OFFSET(tWPInGameData_Sun, m_lastLensIntensity, 0x44);
CHECK_OFFSET(tWPInGameData_Sun, m_SunRadius, 0x48);
CHECK_OFFSET(tWPInGameData_Sun, m_lastSunRadius, 0x4C);
CHECK_SIZE(tWPInGameData_Sun, 0x50);
RETAIL_VTABLE_ALIAS("_vt$17tWPInGameData_Sun", "tWPInGameData_Sun_vtbl")

struct tWPInGameData_Surface : public tWPInGameData {
    float m_SnowSparkleDensity;      // 0x08
    float m_lastSnowSparkleDensity;  // 0x0C

    tWPInGameData_Surface();
    virtual void setDefaults();
    virtual void readFromReplayFrame(cReplayFramePtr* frame);
    virtual void writeToReplayFrame(cReplayFramePtr* frame) const;
    virtual void blend(const tWPData* data, float blendFactor);
    virtual bool isEqual(const tWPData* data);
    // Overrides of tWPInGameData's getters: each returns its own member.
    virtual const float& SnowSparkleDensity() const { return m_SnowSparkleDensity; }
    virtual void debugBlend();
};

CHECK_OFFSET(tWPInGameData_Surface, m_SnowSparkleDensity, 0x08);
CHECK_OFFSET(tWPInGameData_Surface, m_lastSnowSparkleDensity, 0x0C);
CHECK_SIZE(tWPInGameData_Surface, 0x10);
RETAIL_VTABLE_ALIAS("_vt$21tWPInGameData_Surface", "tWPInGameData_Surface_vtbl")

struct tWPInGameData_Lighting : public tWPInGameData {
    tWPNameField m_LightIrradianceName; // 0x08
    tWPNameField m_lastLightIrradianceName; // 0x10
    tWPNameField m_ShadowIrradianceName; // 0x18
    tWPNameField m_lastShadowIrradianceName; // 0x20
    tWPNameField m_TunnelIrradianceName; // 0x28
    tWPNameField m_lastTunnelIrradianceName; // 0x30
    tWPNameField m_ObjectIrradianceName; // 0x38
    tWPNameField m_lastObjectIrradianceName; // 0x40
    float m_AmbientLightIntensityOffset; // 0x48
    float m_lastAmbientLightIntensityOffset; // 0x4C
    float m_RimLightIntensityOffset; // 0x50
    float m_lastRimLightIntensityOffset; // 0x54

    tWPInGameData_Lighting();
    virtual void setDefaults();
    virtual void blend(const tWPData* data, float blendFactor);
    virtual bool isEqual(const tWPData* data);
    virtual void readFromReplayFrame(cReplayFramePtr* baseFrame);
    virtual void writeToReplayFrame(cReplayFramePtr* baseFrame) const;
    // Overrides of tWPInGameData's getters: each returns its own member.
    virtual const tWPNameField& LightIrradianceName() const { return m_LightIrradianceName; }
    virtual const tWPNameField& ShadowIrradianceName() const { return m_ShadowIrradianceName; }
    virtual const tWPNameField& TunnelIrradianceName() const { return m_TunnelIrradianceName; }
    virtual const tWPNameField& ObjectIrradianceName() const { return m_ObjectIrradianceName; }
    virtual const float& AmbientLightIntensityOffset() const { return m_AmbientLightIntensityOffset; }
    virtual const float& RimLightIntensityOffset() const { return m_RimLightIntensityOffset; }
    virtual void debugBlend();
};

CHECK_OFFSET(tWPInGameData_Lighting, m_LightIrradianceName, 0x08);
CHECK_OFFSET(tWPInGameData_Lighting, m_lastLightIrradianceName, 0x10);
CHECK_OFFSET(tWPInGameData_Lighting, m_ShadowIrradianceName, 0x18);
CHECK_OFFSET(tWPInGameData_Lighting, m_lastShadowIrradianceName, 0x20);
CHECK_OFFSET(tWPInGameData_Lighting, m_TunnelIrradianceName, 0x28);
CHECK_OFFSET(tWPInGameData_Lighting, m_lastTunnelIrradianceName, 0x30);
CHECK_OFFSET(tWPInGameData_Lighting, m_ObjectIrradianceName, 0x38);
CHECK_OFFSET(tWPInGameData_Lighting, m_lastObjectIrradianceName, 0x40);
CHECK_OFFSET(tWPInGameData_Lighting, m_AmbientLightIntensityOffset, 0x48);
CHECK_OFFSET(tWPInGameData_Lighting, m_lastAmbientLightIntensityOffset, 0x4C);
CHECK_OFFSET(tWPInGameData_Lighting, m_RimLightIntensityOffset, 0x50);
CHECK_OFFSET(tWPInGameData_Lighting, m_lastRimLightIntensityOffset, 0x54);
CHECK_SIZE(tWPInGameData_Lighting, 0x58);
RETAIL_VTABLE_ALIAS("_vt$22tWPInGameData_Lighting", "tWPInGameData_Lighting_vtbl")

struct tWPInGameData_Weather : public tWPInGameData {
    float m_SnowIntensity;           // 0x08
    float m_lastSnowIntensity;       // 0x0C
    float m_FlakeSize;               // 0x10
    float m_lastFlakeSize;           // 0x14
    float m_WindIntensity;           // 0x18
    float m_lastWindIntensity;       // 0x1C
    float m_WindRotation;            // 0x20
    float m_lastWindRotation;        // 0x24
    float m_PlayerWindIntensity;     // 0x28
    float m_lastPlayerWindIntensity; // 0x2C
    float m_Temperature;             // 0x30
    float m_lastTemperature;         // 0x34
    float m_SnowFlurries;            // 0x38
    float m_lastSnowFlurries;        // 0x3C
    float m_SnowGravityMultiplier;   // 0x40
    float m_lastSnowGravityMultiplier; // 0x44
    float m_SnowFluffItensity;       // 0x48
    float m_lastSnowFluffItensity;   // 0x4C
    float m_SnowFluffWindIntensity;  // 0x50
    float m_lastSnowFluffWindIntensity; // 0x54
    float m_LightningChance;         // 0x58
    float m_lastLightningChance;     // 0x5C
    float m_SnowFlakeColourA;        // 0x60
    float m_lastSnowFlakeColourA;    // 0x64
    float m_SnowFlakeColourR;        // 0x68
    float m_lastSnowFlakeColourR;    // 0x6C
    float m_SnowFlakeColourG;        // 0x70
    float m_lastSnowFlakeColourG;    // 0x74
    float m_SnowFlakeColourB;        // 0x78
    float m_lastSnowFlakeColourB;    // 0x7C
    float m_SnowFluffColourA;        // 0x80
    float m_lastSnowFluffColourA;    // 0x84
    float m_SnowFluffColourR;        // 0x88
    float m_lastSnowFluffColourR;    // 0x8C
    float m_SnowFluffColourG;        // 0x90
    float m_lastSnowFluffColourG;    // 0x94
    float m_SnowFluffColourB;        // 0x98
    float m_lastSnowFluffColourB;    // 0x9C

    tWPInGameData_Weather();
    virtual void setDefaults();
    virtual void blend(const tWPData* data, float blendFactor);
    virtual bool isEqual(const tWPData* data);
    virtual void readFromReplayFrame(cReplayFramePtr* baseFrame);
    virtual void writeToReplayFrame(cReplayFramePtr* baseFrame) const;
    // Overrides of tWPInGameData's getters: each returns its own member.
    virtual const float& SnowIntensity() const { return m_SnowIntensity; }
    virtual const float& FlakeSize() const { return m_FlakeSize; }
    virtual const float& WindIntensity() const { return m_WindIntensity; }
    virtual const float& WindRotation() const { return m_WindRotation; }
    virtual const float& PlayerWindIntensity() const { return m_PlayerWindIntensity; }
    virtual const float& Temperature() const { return m_Temperature; }
    virtual const float& SnowFlurries() const { return m_SnowFlurries; }
    virtual const float& SnowGravityMultiplier() const { return m_SnowGravityMultiplier; }
    virtual const float& SnowFluffItensity() const { return m_SnowFluffItensity; }
    virtual const float& SnowFluffWindIntensity() const { return m_SnowFluffWindIntensity; }
    virtual const float& LightningChance() const { return m_LightningChance; }
    virtual const float& SnowFlakeColourA() const { return m_SnowFlakeColourA; }
    virtual const float& SnowFlakeColourR() const { return m_SnowFlakeColourR; }
    virtual const float& SnowFlakeColourG() const { return m_SnowFlakeColourG; }
    virtual const float& SnowFlakeColourB() const { return m_SnowFlakeColourB; }
    virtual const float& SnowFluffColourA() const { return m_SnowFluffColourA; }
    virtual const float& SnowFluffColourR() const { return m_SnowFluffColourR; }
    virtual const float& SnowFluffColourG() const { return m_SnowFluffColourG; }
    virtual const float& SnowFluffColourB() const { return m_SnowFluffColourB; }
    virtual void debugBlend();
};

CHECK_OFFSET(tWPInGameData_Weather, m_SnowIntensity, 0x08);
CHECK_OFFSET(tWPInGameData_Weather, m_lastSnowIntensity, 0x0C);
CHECK_OFFSET(tWPInGameData_Weather, m_FlakeSize, 0x10);
CHECK_OFFSET(tWPInGameData_Weather, m_lastFlakeSize, 0x14);
CHECK_OFFSET(tWPInGameData_Weather, m_WindIntensity, 0x18);
CHECK_OFFSET(tWPInGameData_Weather, m_lastWindIntensity, 0x1C);
CHECK_OFFSET(tWPInGameData_Weather, m_WindRotation, 0x20);
CHECK_OFFSET(tWPInGameData_Weather, m_lastWindRotation, 0x24);
CHECK_OFFSET(tWPInGameData_Weather, m_PlayerWindIntensity, 0x28);
CHECK_OFFSET(tWPInGameData_Weather, m_lastPlayerWindIntensity, 0x2C);
CHECK_OFFSET(tWPInGameData_Weather, m_Temperature, 0x30);
CHECK_OFFSET(tWPInGameData_Weather, m_lastTemperature, 0x34);
CHECK_OFFSET(tWPInGameData_Weather, m_SnowFlurries, 0x38);
CHECK_OFFSET(tWPInGameData_Weather, m_lastSnowFlurries, 0x3C);
CHECK_OFFSET(tWPInGameData_Weather, m_SnowGravityMultiplier, 0x40);
CHECK_OFFSET(tWPInGameData_Weather, m_lastSnowGravityMultiplier, 0x44);
CHECK_OFFSET(tWPInGameData_Weather, m_SnowFluffItensity, 0x48);
CHECK_OFFSET(tWPInGameData_Weather, m_lastSnowFluffItensity, 0x4C);
CHECK_OFFSET(tWPInGameData_Weather, m_SnowFluffWindIntensity, 0x50);
CHECK_OFFSET(tWPInGameData_Weather, m_lastSnowFluffWindIntensity, 0x54);
CHECK_OFFSET(tWPInGameData_Weather, m_LightningChance, 0x58);
CHECK_OFFSET(tWPInGameData_Weather, m_lastLightningChance, 0x5C);
CHECK_OFFSET(tWPInGameData_Weather, m_SnowFlakeColourA, 0x60);
CHECK_OFFSET(tWPInGameData_Weather, m_lastSnowFlakeColourA, 0x64);
CHECK_OFFSET(tWPInGameData_Weather, m_SnowFlakeColourR, 0x68);
CHECK_OFFSET(tWPInGameData_Weather, m_lastSnowFlakeColourR, 0x6C);
CHECK_OFFSET(tWPInGameData_Weather, m_SnowFlakeColourG, 0x70);
CHECK_OFFSET(tWPInGameData_Weather, m_lastSnowFlakeColourG, 0x74);
CHECK_OFFSET(tWPInGameData_Weather, m_SnowFlakeColourB, 0x78);
CHECK_OFFSET(tWPInGameData_Weather, m_lastSnowFlakeColourB, 0x7C);
CHECK_OFFSET(tWPInGameData_Weather, m_SnowFluffColourA, 0x80);
CHECK_OFFSET(tWPInGameData_Weather, m_lastSnowFluffColourA, 0x84);
CHECK_OFFSET(tWPInGameData_Weather, m_SnowFluffColourR, 0x88);
CHECK_OFFSET(tWPInGameData_Weather, m_lastSnowFluffColourR, 0x8C);
CHECK_OFFSET(tWPInGameData_Weather, m_SnowFluffColourG, 0x90);
CHECK_OFFSET(tWPInGameData_Weather, m_lastSnowFluffColourG, 0x94);
CHECK_OFFSET(tWPInGameData_Weather, m_SnowFluffColourB, 0x98);
CHECK_OFFSET(tWPInGameData_Weather, m_lastSnowFluffColourB, 0x9C);
CHECK_SIZE(tWPInGameData_Weather, 0xA0);
RETAIL_VTABLE_ALIAS("_vt$21tWPInGameData_Weather", "tWPInGameData_Weather_vtbl")

struct tWPInGameData_Danger : public tWPInGameData {
    int m_Level;                     // 0x08
    int m_lastLevel;                 // 0x0C
    float m_PointRate;               // 0x10
    float m_lastPointRate;           // 0x14

    tWPInGameData_Danger();
    virtual void setDefaults();
    virtual void readFromReplayFrame(cReplayFramePtr* frame);
    virtual void writeToReplayFrame(cReplayFramePtr* frame) const;
    virtual void blend(const tWPData* data, float blendFactor);
    virtual bool isEqual(const tWPData* data);
    // Overrides of tWPInGameData's getters: each returns its own member.
    virtual const int& Level() const { return m_Level; }
    virtual const float& PointRate() const { return m_PointRate; }
    virtual void debugBlend();
};

CHECK_OFFSET(tWPInGameData_Danger, m_Level, 0x08);
CHECK_OFFSET(tWPInGameData_Danger, m_lastLevel, 0x0C);
CHECK_OFFSET(tWPInGameData_Danger, m_PointRate, 0x10);
CHECK_OFFSET(tWPInGameData_Danger, m_lastPointRate, 0x14);
CHECK_SIZE(tWPInGameData_Danger, 0x18);
RETAIL_VTABLE_ALIAS("_vt$20tWPInGameData_Danger", "tWPInGameData_Danger_vtbl")

// ---- The queries.
// On Tour: tWorldPainterQuery, 8 bytes (m_data, then the vptr of its virtual dtor / queryPosition).
struct tWorldPainterQuery {
    tWPInGameData* m_data;          // 0x0
    // 0x4: the vptr.
    virtual ~tWorldPainterQuery() {}
    virtual const tWPInGameData* queryPosition(float fx, float fy, float blend) = 0; // 2
};

CHECK_OFFSET(tWorldPainterQuery, m_data, 0x0);
CHECK_SIZE(tWorldPainterQuery, 0x8);
RETAIL_VTABLE_ALIAS("_vt$18tWorldPainterQuery", "tWorldPainterQuery_vtbl")

struct cWorldPainterQuery : public tWorldPainterQuery {
    float m_x;                      // 0x08 the last place asked about
    float m_y;                      // 0x0C
    tWorldPainterRegionType m_regionType; // 0x10
    cWorldPainterQuery* m_next;     // 0x14 all of them are in a list

    // type: the region type by value: one word, the layer in the low byte, the id above it
    cWorldPainterQuery(tWorldPainterRegionType type);
    virtual ~cWorldPainterQuery();
    virtual const tWPInGameData* queryPosition(float x, float z, float blend);
    const tWPRegion* lookupRegion(cWorldPainterLayer* pWPLayer, float fx, float fy);
    static void reset();

    static cWorldPainterQuery* m_queryListStart __asm__("cWorldPainterQuery_m_queryListStart");
};

CHECK_OFFSET(cWorldPainterQuery, m_x, 0x08);
CHECK_OFFSET(cWorldPainterQuery, m_y, 0x0C);
CHECK_OFFSET(cWorldPainterQuery, m_regionType, 0x10);
CHECK_OFFSET(cWorldPainterQuery, m_next, 0x14);
CHECK_SIZE(cWorldPainterQuery, 0x18);
RETAIL_VTABLE_ALIAS("_vt$18cWorldPainterQuery", "cWorldPainterQuery_vtbl")

extern tWPNameField kNullNameField_worldpainterquery;
extern void* tWorldPainterQuery_vtbl[];

#endif /* WORLDPAINTER_WORLDPAINTERQUERY_H */
