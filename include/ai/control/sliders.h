#ifndef AI_CONTROL_SLIDERS_H
#define AI_CONTROL_SLIDERS_H

#include "ai/rider.h"

// cSlider's RateSlide and Set for each of the rider's sliders. The methods themselves put the slider's address in a
// register, which retail doesn't have.
#define RIDER_SLIDER(NAME)                                         \
    static inline void slide##NAME(cRider& r, float v, float rate) \
    {                                                              \
        r.NAME.target = v;                                         \
        r.NAME.rate = rate;                                        \
    }                                                              \
    static inline void set##NAME(cRider& r, float v)               \
    {                                                              \
        r.NAME.target = v;                                         \
        r.NAME.cur = v;                                            \
        r.NAME.rate = 0.0f;                                        \
    }

RIDER_SLIDER(AirAdjRotFB)
RIDER_SLIDER(AirAdjRotLR)
RIDER_SLIDER(AnimLean)
RIDER_SLIDER(AnimRailBalance)
RIDER_SLIDER(BoardPressBal)
RIDER_SLIDER(BoardPressInto)
RIDER_SLIDER(BoardPressPivot)
RIDER_SLIDER(Brake)
RIDER_SLIDER(Crouch)
RIDER_SLIDER(HandplantBalance)
RIDER_SLIDER(HandplantTilt)
RIDER_SLIDER(KneeOffset)
RIDER_SLIDER(Lean)
RIDER_SLIDER(PrewindFlip)
RIDER_SLIDER(PrewindSpin)
RIDER_SLIDER(RailBalance)
RIDER_SLIDER(TiltBwd)

#undef RIDER_SLIDER

#endif // AI_CONTROL_SLIDERS_H
