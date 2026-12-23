#ifndef WORLDPAINTER_REGIONTYPES_H
#define WORLDPAINTER_REGIONTYPES_H

#include "layout.h"
#include "placementnew.h"

// Which painted resource a query reads: m_layer picks the section's layer slot, m_id must equal the region's
// m_iRegionType and picks the tWPInGameData_<X> (0 MusicTrigger, 1 Mix, 2 Ambience, 3 Speech, 4 Camera, 5 Fog,
// 6 LightGlow, 7 ScreenTint, 8 SkyBox, 9 Sun, 10 Surface, 11 Lighting, 12 Weather, 13 Danger). Bit fields: no
// CHECK_OFFSET; the word is at offset 0.
// The region type ids (tWorldPainterRegionType::m_id; names ours, after On Tour's constants kWPR_<X>). [O] On Tour's
// kWPR_MusicTrigger .. kWPR_Danger are tWorldPainterRegionType(n, n), n = 0..13 in this order; [U] the
// cWorldPainterQuery ctor creates the tWPInGameData_<X> of the same name for each id.
enum eWPRegionId {
    kWPRID_MusicTrigger = 0, kWPRID_Mix = 1, kWPRID_Ambience = 2, kWPRID_Speech = 3, kWPRID_Camera = 4,
    kWPRID_Fog = 5, kWPRID_LightGlow = 6, kWPRID_ScreenTint = 7, kWPRID_SkyBox = 8, kWPRID_Sun = 9,
    kWPRID_Surface = 10, kWPRID_Lighting = 11, kWPRID_Weather = 12, kWPRID_Danger = 13
};

struct tWorldPainterRegionType {
    unsigned int m_layer : 8;       // bits 0-7 [O]; [R] the ctor stores the low byte (sb); [U] queryPosition indexes
                                    //       the header's layer slots with it (lbu)
    unsigned int m_id : 24;         // bits 8-31 [O]; [R] the ctor switches on it; [U] compared with m_iRegionType
#ifdef __cplusplus
    // [O] tWorldPainterRegionType(unsigned int layer, unsigned int id); [R] every unit's static init builds the 14
    // constants kWPR_MusicTrigger .. kWPR_Danger as (n, n), n = 0..13 (views sFlags_2C0B70, sSlot_18E8, sSlot_3E60).
    tWorldPainterRegionType(unsigned int layer, unsigned int id) { m_layer = layer; m_id = id; }
#endif
};

CHECK_SIZE(tWorldPainterRegionType, 0x4);

// EA's constants kWPR_MusicTrigger .. kWPR_Danger, what cWorldPainterMan::getQuery takes. They are defined in a header,
// so every unit that includes it has its own 14 and fills them in its static initializer. Here a unit names its copy:
// WPR_DECLARE(sound) declares kWPR_<name>_sound, WPR_CONSTRUCT(sound) fills it.
#define WPR_REGIONS(REGION, unit) \
    REGION(unit, MusicTrigger) \
    REGION(unit, Mix) \
    REGION(unit, Ambience) \
    REGION(unit, Speech) \
    REGION(unit, Camera) \
    REGION(unit, Fog) \
    REGION(unit, LightGlow) \
    REGION(unit, ScreenTint) \
    REGION(unit, SkyBox) \
    REGION(unit, Sun) \
    REGION(unit, Surface) \
    REGION(unit, Lighting) \
    REGION(unit, Weather) \
    REGION(unit, Danger)

#define WPR_DECLARE_REGION(unit, name) extern tWorldPainterRegionType kWPR_##name##_##unit;
#define WPR_CONSTRUCT_REGION(unit, name) \
    new (&kWPR_##name##_##unit) tWorldPainterRegionType(kWPRID_##name, kWPRID_##name);

#define WPR_DECLARE(unit) WPR_REGIONS(WPR_DECLARE_REGION, unit)
#define WPR_CONSTRUCT(unit) WPR_REGIONS(WPR_CONSTRUCT_REGION, unit)

#endif
