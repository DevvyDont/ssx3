#include "common.h"
#include "ai/rider.h"
#include "camera/camera.h"
#include "camera/race/chasetuning.h"
#include "camera/race/directionchasealgo.h"
#include "util/cfm_sav.h"

// The near camera.
const float kStoppedDistance_DEFAULT_2 = 222.84578f;        // updateFollowDistance
const float kDistPerSpeed_DEFAULT_2 = 5.916395f;
const float kBackReduceSpeed_DEFAULT_2 = 76.68663f;
const float kBoostDist_DEFAULT_2 = 5.25f;
const float kBoostBleed_DEFAULT_2 = 1.7668397f;
const float kDistHistoryAccel_DEFAULT_2 = 0.92397803f;
const float kDistHistoryDecel_DEFAULT_2 = 0.907415f;
const float kDropPerSpeed_DEFAULT_2 = 5.748742f;            // updateDropWithSpeed
const float kDefaultSpeedDropRise_DEFAULT_2 = 27.034973f;
const float kBoostDrop_DEFAULT_2 = 8.82035f;
const float kCrouchDrop_DEFAULT_2 = 7.998478f;
const float kkSpeedView_DEFAULT_2 = 0.0f;                   // updateFOVWithSpeed
const float kDefaultViewScalar_DEFAULT_2 = 0.9651794f;
const float kFOVBoost_DEFAULT_2 = 1.0f;
const float kSpeedViewSticky_DEFAULT_2 = 0.95f;
const float kHandplantRise_DEFAULT_2 = 0.0f;                // updateHandplant
const float kTargetUpDefault_DEFAULT_2 = 57.041004f;        // updateCamTargetLate
const float kTargetUp_DEFAULT_2 = 1.5521312f;
const float kTargetCrouchCorrection_DEFAULT_2 = 10.378138f;
const float kTargetBoostUp_DEFAULT_2 = 10.066483f;
const float kTargetUpSmoothness_DEFAULT_2 = 0.9241908f;
const float kFullScalar_DEFAULT_2 = 1.840967f;              // updateAirCam
const float kAmplitudeScalar_DEFAULT_2 = 0.09493582f;
const float kAirExitSmoothness_DEFAULT_2 = 0.854659f;
const float kHalfpipeBlendOutTime_DEFAULT_2 = 1.5269116f;   // updateHalfPipeCam
const float kRailRise_DEFAULT_2 = 120.85977f;               // updateRailCam
const float kViewCamSide_DEFAULT_2 = 600.0f;                // updateViewCam
const float kViewCamBack_DEFAULT_2 = 300.0f;
const float kViewCamUp_DEFAULT_2 = 100.0f;
const float kRestDrop_DEFAULT_2 = 61.68796f;                // getRestDrop
const float kPitchHistoryUp_DEFAULT_2 = 0.9264263f;         // getRaceCamFinalPhaseData
const float kPitchHistoryDown_DEFAULT_2 = 0.84256876f;
const float kDefaultBackDist_DEFAULT_2 = 559.744f;          // snap
const float kDefaultHeight_DEFAULT_2 = 300.0f;

//100%
INCLUDE_ASM("camera/race/directionchasealgo", __24cDEFAULT_2ChaseAlgorithm);
#ifdef SKIP_ASM
cDEFAULT_2ChaseAlgorithm::cDEFAULT_2ChaseAlgorithm()
{
    AlgorithmType = CAMERA_ALGORITHM_CHASE_DEFAULT_2;
}
#endif

//100%
INCLUDE_ASM("camera/race/directionchasealgo", _$_24cDEFAULT_2ChaseAlgorithm);
#ifdef SKIP_ASM
cDEFAULT_2ChaseAlgorithm::~cDEFAULT_2ChaseAlgorithm()
{
}
#endif

//100%
INCLUDE_ASM("camera/race/directionchasealgo", getRestDrop__24cDEFAULT_2ChaseAlgorithm);
#ifdef SKIP_ASM
float cDEFAULT_2ChaseAlgorithm::getRestDrop()
{
    return kRestDrop_DEFAULT_2;
}
#endif

//100%
INCLUDE_ASM("camera/race/directionchasealgo", getRaceCamFinalPhaseData__24cDEFAULT_2ChaseAlgorithmP22cRaceCamFinalPhaseData);
#ifdef SKIP_ASM
void cDEFAULT_2ChaseAlgorithm::getRaceCamFinalPhaseData(cRaceCamFinalPhaseData* data_outArg)
{
    data_outArg->PitchBlendingMaxAngleDown = kMaxPitchBlendAngleDown_COMMON;
    data_outArg->PitchBlendingMaxAngleUp = kMaxPitchBlendAngleUp_COMMON;
    data_outArg->PitchBlendingSmoothnessDown = kPitchHistoryDown_DEFAULT_2;
    data_outArg->PitchBlendingSmoothnessUp = kPitchHistoryUp_DEFAULT_2;
    data_outArg->DoPitchBlending = true;
}
#endif

//100%
INCLUDE_ASM("camera/race/directionchasealgo", update__24cDEFAULT_2ChaseAlgorithm);
#ifdef SKIP_ASM
void cDEFAULT_2ChaseAlgorithm::update()
{
    cChaseSetup setup;
    setupChaseData(setup, knormalVelMinSmoothness_COMMON, knormalVelMaxSmoothness_COMMON, knormalVelStartSlope_COMMON,
                   knormalVelEndSlope_COMMON, kpowderVelMinSmoothness_COMMON, kpowderVelMaxSmoothness_COMMON,
                   kpowderVelStartSlope_COMMON, kpowderVelEndSlope_COMMON);
    setupHandplantBlend(setup);
    setupHalfPipeCam(setup);
    updateCamTarget(setup);
    setupCamDirection(setup);
    updateFollowDistance(setup, kStoppedDistance_DEFAULT_2, kDistPerSpeed_DEFAULT_2, kBackReduceSpeed_DEFAULT_2,
                         kBoostDist_DEFAULT_2, kBoostBleed_DEFAULT_2, kDistHistoryAccel_DEFAULT_2,
                         kDistHistoryDecel_DEFAULT_2);
    updateDropWithSpeed(setup, kDropPerSpeed_DEFAULT_2, kDefaultSpeedDropRise_DEFAULT_2, kBoostDrop_DEFAULT_2,
                        kCrouchDrop_DEFAULT_2, kDropHistory_COMMON);
    updateFOVWithSpeed(setup, kkSpeedView_DEFAULT_2, kDefaultViewScalar_DEFAULT_2, kFOVBoost_DEFAULT_2,
                       kSpeedViewSticky_DEFAULT_2);
    updateHandplant(setup, kSplineTangent_COMMON, kSplineOffset_COMMON, kSpeedToSpline_COMMON,
                    kExitHandplantDelay_COMMON, kHandplantRise_DEFAULT_2, kHPRiseEnterSmoothness_COMMON,
                    kHPRiseExitSmoothness_COMMON, kHandplantZScale_COMMON);
    updateCamTargetLate(setup, kTargetUpDefault_DEFAULT_2, kTargetUp_DEFAULT_2, kTargetCrouchCorrection_DEFAULT_2,
                        kTargetBoostUp_DEFAULT_2, kTargetUpSmoothness_DEFAULT_2);
    updateAirCam(setup, kFullScalar_DEFAULT_2, kBlendTime_COMMON, kAmplitudeScalar_DEFAULT_2,
                 kAirExitSmoothness_DEFAULT_2);
    updateHalfPipeCam(setup, kHalfpipeBlendOutTime_DEFAULT_2);
    updateRailCam(setup, kRailRise_DEFAULT_2, kRailSmoothness_COMMON);
    updateViewCam(setup, kViewCamSide_DEFAULT_2, kViewCamBack_DEFAULT_2, kViewCamUp_DEFAULT_2,
                  kViewCamSmoothness_COMMON);
    updateSlowSpeedCam(setup, kSlowCamSlowSpeed_COMMON, kSlowCamBlendInTime_COMMON, kSlowCamBlendOutTime_COMMON);
}
#endif

//100%
INCLUDE_ASM("camera/race/directionchasealgo", snap__24cDEFAULT_2ChaseAlgorithmi);
#ifdef SKIP_ASM
void cDEFAULT_2ChaseAlgorithm::snap(int subjectID)
{
    if (subjectID == Target->Rider->getAIIndex()) {
        cLookAtChaseAlgorithm::snap(subjectID);
        setupInitialCamDir(kDefaultBackDist_DEFAULT_2, kDefaultHeight_DEFAULT_2);
        update();
    }
}
#endif

// The normal camera.
const float kStoppedDistance_DEFAULT_3 = 300.92493f;        // updateFollowDistance
const float kDistPerSpeed_DEFAULT_3 = 11.549837f;
const float kBackReduceSpeed_DEFAULT_3 = 76.68663f;
const float kBoostDist_DEFAULT_3 = 10.755208f;
const float kBoostBleed_DEFAULT_3 = 1.7668397f;
const float kDistHistoryAccel_DEFAULT_3 = 0.92397803f;
const float kDistHistoryDecel_DEFAULT_3 = 0.907415f;
const float kDropPerSpeed_DEFAULT_3 = 11.678784f;           // updateDropWithSpeed
const float kDefaultSpeedDropRise_DEFAULT_3 = 31.225603f;
const float kBoostDrop_DEFAULT_3 = 11.392387f;
const float kCrouchDrop_DEFAULT_3 = 9.33469f;
const float kkSpeedView_DEFAULT_3 = 0.0f;                   // updateFOVWithSpeed
const float kDefaultViewScalar_DEFAULT_3 = 0.9599078f;
const float kFOVBoost_DEFAULT_3 = 1.0f;
const float kSpeedViewSticky_DEFAULT_3 = 0.95f;
const float kHandplantRise_DEFAULT_3 = 0.0f;                // updateHandplant
const float kTargetUpDefault_DEFAULT_3 = 31.102573f;        // updateCamTargetLate
const float kTargetUp_DEFAULT_3 = 0.37469128f;
const float kTargetCrouchCorrection_DEFAULT_3 = 12.332657f;
const float kTargetBoostUp_DEFAULT_3 = 10.589058f;
const float kTargetUpSmoothness_DEFAULT_3 = 0.9241908f;
const float kFullScalar_DEFAULT_3 = 1.8110173f;             // updateAirCam
const float kAmplitudeScalar_DEFAULT_3 = 0.1364145f;
const float kAirExitSmoothness_DEFAULT_3 = 0.8536683f;
const float kHalfpipeBlendOutTime_DEFAULT_3 = 1.5269116f;   // updateHalfPipeCam
const float kRailRise_DEFAULT_3 = 146.389f;                 // updateRailCam
const float kViewCamSide_DEFAULT_3 = 600.0f;                // updateViewCam
const float kViewCamBack_DEFAULT_3 = 300.0f;
const float kViewCamUp_DEFAULT_3 = 100.0f;
const float kRestDrop_DEFAULT_3 = 61.68796f;                // getRestDrop
const float kPitchHistoryUp_DEFAULT_3 = 0.9264263f;         // getRaceCamFinalPhaseData
const float kPitchHistoryDown_DEFAULT_3 = 0.84256876f;
const float kDefaultBackDist_DEFAULT_3 = 559.744f;          // snap
const float kDefaultHeight_DEFAULT_3 = 300.0f;

//100%
INCLUDE_ASM("camera/race/directionchasealgo", __24cDEFAULT_3ChaseAlgorithm);
#ifdef SKIP_ASM
cDEFAULT_3ChaseAlgorithm::cDEFAULT_3ChaseAlgorithm()
{
    AlgorithmType = CAMERA_ALGORITHM_CHASE_DEFAULT_3;
}
#endif

//100%
INCLUDE_ASM("camera/race/directionchasealgo", _$_24cDEFAULT_3ChaseAlgorithm);
#ifdef SKIP_ASM
cDEFAULT_3ChaseAlgorithm::~cDEFAULT_3ChaseAlgorithm()
{
}
#endif

//100%
INCLUDE_ASM("camera/race/directionchasealgo", getRestDrop__24cDEFAULT_3ChaseAlgorithm);
#ifdef SKIP_ASM
float cDEFAULT_3ChaseAlgorithm::getRestDrop()
{
    return kRestDrop_DEFAULT_3;
}
#endif

//100%
INCLUDE_ASM("camera/race/directionchasealgo", getRaceCamFinalPhaseData__24cDEFAULT_3ChaseAlgorithmP22cRaceCamFinalPhaseData);
#ifdef SKIP_ASM
void cDEFAULT_3ChaseAlgorithm::getRaceCamFinalPhaseData(cRaceCamFinalPhaseData* data_outArg)
{
    data_outArg->PitchBlendingMaxAngleDown = kMaxPitchBlendAngleDown_COMMON;
    data_outArg->PitchBlendingMaxAngleUp = kMaxPitchBlendAngleUp_COMMON;
    data_outArg->PitchBlendingSmoothnessDown = kPitchHistoryDown_DEFAULT_3;
    data_outArg->PitchBlendingSmoothnessUp = kPitchHistoryUp_DEFAULT_3;
    data_outArg->DoPitchBlending = true;
}
#endif

//100%
INCLUDE_ASM("camera/race/directionchasealgo", update__24cDEFAULT_3ChaseAlgorithm);
#ifdef SKIP_ASM
void cDEFAULT_3ChaseAlgorithm::update()
{
    cChaseSetup setup;
    setupChaseData(setup, knormalVelMinSmoothness_COMMON, knormalVelMaxSmoothness_COMMON, knormalVelStartSlope_COMMON,
                   knormalVelEndSlope_COMMON, kpowderVelMinSmoothness_COMMON, kpowderVelMaxSmoothness_COMMON,
                   kpowderVelStartSlope_COMMON, kpowderVelEndSlope_COMMON);
    setupHandplantBlend(setup);
    setupHalfPipeCam(setup);
    updateCamTarget(setup);
    setupCamDirection(setup);
    updateFollowDistance(setup, kStoppedDistance_DEFAULT_3, kDistPerSpeed_DEFAULT_3, kBackReduceSpeed_DEFAULT_3,
                         kBoostDist_DEFAULT_3, kBoostBleed_DEFAULT_3, kDistHistoryAccel_DEFAULT_3,
                         kDistHistoryDecel_DEFAULT_3);
    updateDropWithSpeed(setup, kDropPerSpeed_DEFAULT_3, kDefaultSpeedDropRise_DEFAULT_3, kBoostDrop_DEFAULT_3,
                        kCrouchDrop_DEFAULT_3, kDropHistory_COMMON);
    updateFOVWithSpeed(setup, kkSpeedView_DEFAULT_3, kDefaultViewScalar_DEFAULT_3, kFOVBoost_DEFAULT_3,
                       kSpeedViewSticky_DEFAULT_3);
    updateHandplant(setup, kSplineTangent_COMMON, kSplineOffset_COMMON, kSpeedToSpline_COMMON,
                    kExitHandplantDelay_COMMON, kHandplantRise_DEFAULT_3, kHPRiseEnterSmoothness_COMMON,
                    kHPRiseExitSmoothness_COMMON, kHandplantZScale_COMMON);
    updateCamTargetLate(setup, kTargetUpDefault_DEFAULT_3, kTargetUp_DEFAULT_3, kTargetCrouchCorrection_DEFAULT_3,
                        kTargetBoostUp_DEFAULT_3, kTargetUpSmoothness_DEFAULT_3);
    updateAirCam(setup, kFullScalar_DEFAULT_3, kBlendTime_COMMON, kAmplitudeScalar_DEFAULT_3,
                 kAirExitSmoothness_DEFAULT_3);
    updateHalfPipeCam(setup, kHalfpipeBlendOutTime_DEFAULT_3);
    updateRailCam(setup, kRailRise_DEFAULT_3, kRailSmoothness_COMMON);
    updateViewCam(setup, kViewCamSide_DEFAULT_3, kViewCamBack_DEFAULT_3, kViewCamUp_DEFAULT_3,
                  kViewCamSmoothness_COMMON);
    updateSlowSpeedCam(setup, kSlowCamSlowSpeed_COMMON, kSlowCamBlendInTime_COMMON, kSlowCamBlendOutTime_COMMON);
}
#endif

//100%
INCLUDE_ASM("camera/race/directionchasealgo", snap__24cDEFAULT_3ChaseAlgorithmi);
#ifdef SKIP_ASM
void cDEFAULT_3ChaseAlgorithm::snap(int subjectID)
{
    if (subjectID == Target->Rider->getAIIndex()) {
        cLookAtChaseAlgorithm::snap(subjectID);
        setupInitialCamDir(kDefaultBackDist_DEFAULT_3, kDefaultHeight_DEFAULT_3);
        update();
    }
}
#endif

// The far camera.
const float kStoppedDistance_DEFAULT_4 = 505.79816f;        // updateFollowDistance
const float kDistPerSpeed_DEFAULT_4 = 11.549837f;
const float kBackReduceSpeed_DEFAULT_4 = 76.68663f;
const float kBoostDist_DEFAULT_4 = 11.381945f;
const float kBoostBleed_DEFAULT_4 = 1.7668397f;
const float kDistHistoryAccel_DEFAULT_4 = 0.92397803f;
const float kDistHistoryDecel_DEFAULT_4 = 0.907415f;
const float kDropPerSpeed_DEFAULT_4 = 13.021197f;           // updateDropWithSpeed
const float kDefaultSpeedDropRise_DEFAULT_4 = 98.84776f;
const float kBoostDrop_DEFAULT_4 = 12.293619f;
const float kCrouchDrop_DEFAULT_4 = 13.058301f;
const float kkSpeedView_DEFAULT_4 = 0.0f;                   // updateFOVWithSpeed
const float kDefaultViewScalar_DEFAULT_4 = 0.965348f;
const float kFOVBoost_DEFAULT_4 = 1.0f;
const float kSpeedViewSticky_DEFAULT_4 = 0.95f;
const float kHandplantRise_DEFAULT_4 = 0.0f;                // updateHandplant
const float kTargetUpDefault_DEFAULT_4 = 50.02703f;         // updateCamTargetLate
const float kTargetUp_DEFAULT_4 = 2.5781052f;
const float kTargetCrouchCorrection_DEFAULT_4 = 13.977444f;
const float kTargetBoostUp_DEFAULT_4 = 10.748768f;
const float kTargetUpSmoothness_DEFAULT_4 = 0.9241908f;
const float kFullScalar_DEFAULT_4 = 1.8786271f;             // updateAirCam
const float kAmplitudeScalar_DEFAULT_4 = 0.10213389f;
const float kAirExitSmoothness_DEFAULT_4 = 0.85999113f;
const float kHalfpipeBlendOutTime_DEFAULT_4 = 1.5269116f;   // updateHalfPipeCam
const float kRailRise_DEFAULT_4 = 167.94658f;               // updateRailCam
const float kViewCamSide_DEFAULT_4 = 600.0f;                // updateViewCam
const float kViewCamBack_DEFAULT_4 = 300.0f;
const float kViewCamUp_DEFAULT_4 = 100.0f;
const float kRestDrop_DEFAULT_4 = 61.68796f;                // getRestDrop
const float kPitchHistoryUp_DEFAULT_4 = 0.9264263f;         // getRaceCamFinalPhaseData
const float kPitchHistoryDown_DEFAULT_4 = 0.84256876f;
const float kDefaultBackDist_DEFAULT_4 = 559.744f;          // snap
const float kDefaultHeight_DEFAULT_4 = 300.0f;

//100%
INCLUDE_ASM("camera/race/directionchasealgo", __24cDEFAULT_4ChaseAlgorithm);
#ifdef SKIP_ASM
cDEFAULT_4ChaseAlgorithm::cDEFAULT_4ChaseAlgorithm()
{
    AlgorithmType = CAMERA_ALGORITHM_CHASE_DEFAULT_4;
}
#endif

//100%
INCLUDE_ASM("camera/race/directionchasealgo", _$_24cDEFAULT_4ChaseAlgorithm);
#ifdef SKIP_ASM
cDEFAULT_4ChaseAlgorithm::~cDEFAULT_4ChaseAlgorithm()
{
}
#endif

//100%
INCLUDE_ASM("camera/race/directionchasealgo", getRestDrop__24cDEFAULT_4ChaseAlgorithm);
#ifdef SKIP_ASM
float cDEFAULT_4ChaseAlgorithm::getRestDrop()
{
    return kRestDrop_DEFAULT_4;
}
#endif

//100%
INCLUDE_ASM("camera/race/directionchasealgo", getRaceCamFinalPhaseData__24cDEFAULT_4ChaseAlgorithmP22cRaceCamFinalPhaseData);
#ifdef SKIP_ASM
void cDEFAULT_4ChaseAlgorithm::getRaceCamFinalPhaseData(cRaceCamFinalPhaseData* data_outArg)
{
    data_outArg->PitchBlendingMaxAngleDown = kMaxPitchBlendAngleDown_COMMON;
    data_outArg->PitchBlendingMaxAngleUp = kMaxPitchBlendAngleUp_COMMON;
    data_outArg->PitchBlendingSmoothnessDown = kPitchHistoryDown_DEFAULT_4;
    data_outArg->PitchBlendingSmoothnessUp = kPitchHistoryUp_DEFAULT_4;
    data_outArg->DoPitchBlending = true;
}
#endif

//100%
INCLUDE_ASM("camera/race/directionchasealgo", update__24cDEFAULT_4ChaseAlgorithm);
#ifdef SKIP_ASM
void cDEFAULT_4ChaseAlgorithm::update()
{
    cChaseSetup setup;
    setupChaseData(setup, knormalVelMinSmoothness_COMMON, knormalVelMaxSmoothness_COMMON, knormalVelStartSlope_COMMON,
                   knormalVelEndSlope_COMMON, kpowderVelMinSmoothness_COMMON, kpowderVelMaxSmoothness_COMMON,
                   kpowderVelStartSlope_COMMON, kpowderVelEndSlope_COMMON);
    setupHandplantBlend(setup);
    setupHalfPipeCam(setup);
    updateCamTarget(setup);
    setupCamDirection(setup);
    updateFollowDistance(setup, kStoppedDistance_DEFAULT_4, kDistPerSpeed_DEFAULT_4, kBackReduceSpeed_DEFAULT_4,
                         kBoostDist_DEFAULT_4, kBoostBleed_DEFAULT_4, kDistHistoryAccel_DEFAULT_4,
                         kDistHistoryDecel_DEFAULT_4);
    updateDropWithSpeed(setup, kDropPerSpeed_DEFAULT_4, kDefaultSpeedDropRise_DEFAULT_4, kBoostDrop_DEFAULT_4,
                        kCrouchDrop_DEFAULT_4, kDropHistory_COMMON);
    updateFOVWithSpeed(setup, kkSpeedView_DEFAULT_4, kDefaultViewScalar_DEFAULT_4, kFOVBoost_DEFAULT_4,
                       kSpeedViewSticky_DEFAULT_4);
    updateHandplant(setup, kSplineTangent_COMMON, kSplineOffset_COMMON, kSpeedToSpline_COMMON,
                    kExitHandplantDelay_COMMON, kHandplantRise_DEFAULT_4, kHPRiseEnterSmoothness_COMMON,
                    kHPRiseExitSmoothness_COMMON, kHandplantZScale_COMMON);
    updateCamTargetLate(setup, kTargetUpDefault_DEFAULT_4, kTargetUp_DEFAULT_4, kTargetCrouchCorrection_DEFAULT_4,
                        kTargetBoostUp_DEFAULT_4, kTargetUpSmoothness_DEFAULT_4);
    updateAirCam(setup, kFullScalar_DEFAULT_4, kBlendTime_COMMON, kAmplitudeScalar_DEFAULT_4,
                 kAirExitSmoothness_DEFAULT_4);
    updateHalfPipeCam(setup, kHalfpipeBlendOutTime_DEFAULT_4);
    updateRailCam(setup, kRailRise_DEFAULT_4, kRailSmoothness_COMMON);
    updateViewCam(setup, kViewCamSide_DEFAULT_4, kViewCamBack_DEFAULT_4, kViewCamUp_DEFAULT_4,
                  kViewCamSmoothness_COMMON);
    updateSlowSpeedCam(setup, kSlowCamSlowSpeed_COMMON, kSlowCamBlendInTime_COMMON, kSlowCamBlendOutTime_COMMON);
}
#endif

//100%
INCLUDE_ASM("camera/race/directionchasealgo", snap__24cDEFAULT_4ChaseAlgorithmi);
#ifdef SKIP_ASM
void cDEFAULT_4ChaseAlgorithm::snap(int subjectID)
{
    if (subjectID == Target->Rider->getAIIndex()) {
        cLookAtChaseAlgorithm::snap(subjectID);
        setupInitialCamDir(kDefaultBackDist_DEFAULT_4, kDefaultHeight_DEFAULT_4);
        update();
    }
}
#endif

// The camera that looks along a compass direction. It stands at the same distance whatever the speed.
const float kStoppedDistance_DIRECTION = 356.42517f;        // updateFollowDistance
const float kDistPerSpeed_DIRECTION = 0.0f;
const float kBackReduceSpeed_DIRECTION = 76.68663f;
const float kBoostDist_DIRECTION = 0.0f;
const float kBoostBleed_DIRECTION = 1.6834967f;
const float kDistHistoryAccel_DIRECTION = 0.92397803f;
const float kDistHistoryDecel_DIRECTION = 0.907415f;
const float kDropPerSpeed_DIRECTION = 0.0f;                 // updateDropWithSpeed
const float kDefaultSpeedDropRise_DIRECTION = -168.60406f;
const float kBoostDrop_DIRECTION = 0.0f;
const float kCrouchDrop_DIRECTION = 0.0f;
const float kkSpeedView_DIRECTION = 0.0f;                   // updateFOVWithSpeed
const float kDefaultViewScalar_DIRECTION = 0.970975f;
const float kFOVBoost_DIRECTION = 1.0f;
const float kSpeedViewSticky_DIRECTION = 0.95f;
const float kTargetUpDefault_DIRECTION = -0.24752352f;      // updateCamTargetLate
const float kTargetUp_DIRECTION = 0.00860355f;
const float kTargetCrouchCorrection_DIRECTION = 0.12915412f;
const float kTargetBoostUp_DIRECTION = 0.22476253f;
const float kTargetUpSmoothness_DIRECTION = 0.9241908f;
const float kFullScalar_DIRECTION = 1.8786271f;             // updateAirCam
const float kAmplitudeScalar_DIRECTION = 0.19890091f;
const float kAirExitSmoothness_DIRECTION = 0.86729145f;
const float kHalfpipeBlendOutTime_DIRECTION = 1.5269116f;   // updateHalfPipeCam
const float kRailRise_DIRECTION = 0.0f;                     // updateRailCam
const float kRestDrop_DIRECTION = 0.0f;                     // getRestDrop
const float kPitchHistoryUp_DIRECTION = 0.9264263f;         // getRaceCamFinalPhaseData
const float kPitchHistoryDown_DIRECTION = 0.84256876f;
const float kDefaultBackDist_DIRECTION = 559.744f;          // snap
const float kDefaultHeight_DIRECTION = 300.0f;

//100%
INCLUDE_ASM("camera/race/directionchasealgo", update__24cDirectionChaseAlgorithm);
#ifdef SKIP_ASM
void cDirectionChaseAlgorithm::update()
{
    cChaseSetup setup;
    setupChaseData(setup, knormalVelMinSmoothness_COMMON, knormalVelMaxSmoothness_COMMON, knormalVelStartSlope_COMMON,
                   knormalVelEndSlope_COMMON, kpowderVelMinSmoothness_COMMON, kpowderVelMaxSmoothness_COMMON,
                   kpowderVelStartSlope_COMMON, kpowderVelEndSlope_COMMON);
    setupHandplantBlend(setup);
    setupHalfPipeCam(setup);
    updateCamTarget(setup);
    setupCamDirection(setup);
    updateFollowDistance(setup, kStoppedDistance_DIRECTION, kDistPerSpeed_DIRECTION, kBackReduceSpeed_DIRECTION,
                         kBoostDist_DIRECTION, kBoostBleed_DIRECTION, kDistHistoryAccel_DIRECTION,
                         kDistHistoryDecel_DIRECTION);
    updateDropWithSpeed(setup, kDropPerSpeed_DIRECTION, kDefaultSpeedDropRise_DIRECTION, kBoostDrop_DIRECTION,
                        kCrouchDrop_DIRECTION, kDropHistory_COMMON);
    updateFOVWithSpeed(setup, kkSpeedView_DIRECTION, kDefaultViewScalar_DIRECTION, kFOVBoost_DIRECTION,
                       kSpeedViewSticky_DIRECTION);
    updateCamTargetLate(setup, kTargetUpDefault_DIRECTION, kTargetUp_DIRECTION, kTargetCrouchCorrection_DIRECTION,
                        kTargetBoostUp_DIRECTION, kTargetUpSmoothness_DIRECTION);
    updateAirCam(setup, kFullScalar_DIRECTION, kBlendTime_COMMON, kAmplitudeScalar_DIRECTION,
                 kAirExitSmoothness_DIRECTION);
    updateHalfPipeCam(setup, kHalfpipeBlendOutTime_DIRECTION);
    updateRailCam(setup, kRailRise_DIRECTION, kRailSmoothness_COMMON);
    updateRotation(Angle);
}
#endif

//100%
INCLUDE_ASM("camera/race/directionchasealgo", __24cDirectionChaseAlgorithmQ224cDirectionChaseAlgorithm13eCamDirection);
#ifdef SKIP_ASM
cDirectionChaseAlgorithm::cDirectionChaseAlgorithm(eCamDirection dir)
{
    AlgorithmType = (eCamAlgoType)(dir + CAMERA_ALGORITHM_CHASE_DIRECTION_N);
    Angle = (float)(int)dir * 0.7853982f;
}
#endif

//100%
INCLUDE_ASM("camera/race/directionchasealgo", _$_24cDirectionChaseAlgorithm);
#ifdef SKIP_ASM
cDirectionChaseAlgorithm::~cDirectionChaseAlgorithm()
{
}
#endif

//100%
INCLUDE_ASM("camera/race/directionchasealgo", getRestDrop__24cDirectionChaseAlgorithm);
#ifdef SKIP_ASM
float cDirectionChaseAlgorithm::getRestDrop()
{
    return kRestDrop_DIRECTION;
}
#endif

//100%
INCLUDE_ASM("camera/race/directionchasealgo", getRaceCamFinalPhaseData__24cDirectionChaseAlgorithmP22cRaceCamFinalPhaseData);
#ifdef SKIP_ASM
void cDirectionChaseAlgorithm::getRaceCamFinalPhaseData(cRaceCamFinalPhaseData* data_outArg)
{
    data_outArg->PitchBlendingMaxAngleDown = kMaxPitchBlendAngleDown_COMMON;
    data_outArg->PitchBlendingMaxAngleUp = kMaxPitchBlendAngleUp_COMMON;
    data_outArg->PitchBlendingSmoothnessDown = kPitchHistoryDown_DIRECTION;
    data_outArg->PitchBlendingSmoothnessUp = kPitchHistoryUp_DIRECTION;
    data_outArg->DoPitchBlending = true;
}
#endif

//100%
INCLUDE_ASM("camera/race/directionchasealgo", snap__24cDirectionChaseAlgorithmi);
#ifdef SKIP_ASM
void cDirectionChaseAlgorithm::snap(int subjectID)
{
    if (subjectID == Target->Rider->getAIIndex()) {
        cLookAtChaseAlgorithm::snap(subjectID);
        setupInitialCamDir(kDefaultBackDist_DIRECTION, kDefaultHeight_DIRECTION);
        update();
    }
}
#endif

//100%
INCLUDE_ASM("camera/race/directionchasealgo", func_00177610);
#ifdef SKIP_ASM
/** Returns its first argument; nothing calls it (a debug print that is gone). */
extern "C" void* func_00177610(void* self, ...)
{
    return self;
}
#endif

//100%
INCLUDE_ASM("camera/race/directionchasealgo", func_00177650);
#ifdef SKIP_ASM
CFM_SAV_DECLARE(chasecameras)

/** The file's static constructors: EA's colour table, which nothing here reads. */
extern "C" void func_00177650(int initialize, int priority)
{
    if (priority == DEFAULT_INIT_PRIORITY && initialize != 0) {
        CFM_SAV_CONSTRUCT(chasecameras);
    }
}
#endif

//100%
INCLUDE_ASM("camera/race/directionchasealgo", func_00177E28);
#ifdef SKIP_ASM
/** Empty; nothing calls it. */
extern "C" void func_00177E28()
{
}
#endif

//99.38%
INCLUDE_ASM("camera/race/directionchasealgo", func_00177E30__FPv);
#ifdef SKIP_ASM
void func_00177E30(void* self)
{
    func_00177650(1, 0xffff);
}
#endif
