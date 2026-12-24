#ifndef CAMERA_RACE_CHASETUNING_H
#define CAMERA_RACE_CHASETUNING_H

// The numbers all the chase cameras share (EA's names); each camera's own stand in front of it, with the same names and
// its suffix. Distances in cm, speeds in cm/s, times in seconds, angles in degrees; a smoothness is the share of last
// tick's value that stays.

// setupChaseData: how the rider's velocity is smoothed, between two slopes, on snow and in powder.
const float knormalVelMinSmoothness_COMMON = 0.27136135f;
const float knormalVelMaxSmoothness_COMMON = 0.9f;
const float knormalVelStartSlope_COMMON = 0.29420722f;
const float knormalVelEndSlope_COMMON = 0.851393f;
const float kpowderVelMinSmoothness_COMMON = 0.85f;
const float kpowderVelMaxSmoothness_COMMON = 0.97f;
const float kpowderVelStartSlope_COMMON = 0.1f;
const float kpowderVelEndSlope_COMMON = 0.6f;

// updateHandplant
const float kSplineTangent_COMMON = 348.6411f;
const float kSplineOffset_COMMON = 66.33822f;
const float kSpeedToSpline_COMMON = 162.29973f;
const float kExitHandplantDelay_COMMON = 2.0036807f;
const float kHPRiseEnterSmoothness_COMMON = 0.98f;
const float kHPRiseExitSmoothness_COMMON = 0.96f;
const float kHandplantZScale_COMMON = 0.45526078f;

const float kDropHistory_COMMON = 0.97839177f;              // updateDropWithSpeed
const float kMaxPitchBlendAngleUp_COMMON = 16.140757f;  // updatePitchBlending
const float kMaxPitchBlendAngleDown_COMMON = 6.6548877f;
const float kRailSmoothness_COMMON = 0.9706982f;        // updateRailCam
const float kViewCamSmoothness_COMMON = 0.98f;          // updateViewCam
const float kBlendTime_COMMON = 2.494721f;              // updateAirCam
const float kSlowCamSlowSpeed_COMMON = 15.0f;           // updateSlowSpeedCam, km/h
const float kSlowCamBlendInTime_COMMON = 1.5f;
const float kSlowCamBlendOutTime_COMMON = 1.5f;

#endif /* CAMERA_RACE_CHASETUNING_H */
