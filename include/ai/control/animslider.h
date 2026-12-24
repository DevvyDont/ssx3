#ifndef AI_CONTROL_ANIMSLIDER_H
#define AI_CONTROL_ANIMSLIDER_H

#include "main/updaterate.h"

// How fast the controls' animation sliders follow the rider, a frame.
const float kAnimSliderFollowRate = 2.0f * kUpdateTime;

// How long an animation takes to blend out, in seconds: the arms after a punch, and whatever the arms do when the whole
// body starts something else.
const float kBlendFast = 0.1f;
const float kBlendOutGraft = 0.33f;

#endif // AI_CONTROL_ANIMSLIDER_H
