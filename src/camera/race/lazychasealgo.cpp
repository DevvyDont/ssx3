#include "common.h"
#include "ai/rider.h"
#include "bx/mathconst.h"
#include "camera/camera.h"
#include "camera/cameramath.h"
#include "camera/race/chasetuning.h"
#include "camera/race/racealgorithms.h"

// Parts of this file were first matched in peak3project's fork (github.com/peak3project/ssx3).

const float kLazyTargetRise_LAZY = 2.3602667f;
const float kLazyIdealDist_LAZY = 180.19183f;
const float kLazynessMinDist_LAZY = 188.07303f;             // from this distance to the next one the eye follows
const float kLazynessMaxDist_LAZY = 775.458f;               // less and less lazily
const float kLazynessMin_LAZY = 0.8601375f;
const float kLazynessMax_LAZY = 0.9916904f;

//100%
INCLUDE_ASM("camera/race/lazychasealgo", __19cLazyChaseAlgorithm);
#ifdef SKIP_ASM
cLazyChaseAlgorithm::cLazyChaseAlgorithm()
{
    AlgorithmType = CAMERA_ALGORITHM_CHASE_LAZY;
}
#endif

//100%
INCLUDE_ASM("camera/race/lazychasealgo", _$_19cLazyChaseAlgorithm);
#ifdef SKIP_ASM
cLazyChaseAlgorithm::~cLazyChaseAlgorithm()
{
}
#endif

//100%
INCLUDE_ASM("camera/race/lazychasealgo", getRestDrop__19cLazyChaseAlgorithm);
#ifdef SKIP_ASM
float cLazyChaseAlgorithm::getRestDrop()
{
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("camera/race/lazychasealgo", getRaceCamFinalPhaseData__19cLazyChaseAlgorithmP22cRaceCamFinalPhaseData);
#ifdef SKIP_ASM
void cLazyChaseAlgorithm::getRaceCamFinalPhaseData(cRaceCamFinalPhaseData* data_outArg)
{
    data_outArg->DoPitchBlending = false;
}
#endif

//100%
INCLUDE_ASM("camera/race/lazychasealgo", update__19cLazyChaseAlgorithm);
#ifdef SKIP_ASM
/** Pulls the eye toward a point kLazyIdealDist_LAZY behind the rider. */
void cLazyChaseAlgorithm::update()
{
    cChaseSetup setup;
    setupChaseData(setup, knormalVelMinSmoothness_COMMON, knormalVelMaxSmoothness_COMMON, knormalVelStartSlope_COMMON,
                   knormalVelEndSlope_COMMON, kpowderVelMinSmoothness_COMMON, kpowderVelMaxSmoothness_COMMON,
                   kpowderVelStartSlope_COMMON, kpowderVelEndSlope_COMMON);
    CamTargetPos = setup.TPos + t4vect_ZAxis * kLazyTargetRise_LAZY;
    t4Vector look = CamTargetPos - Position;
    float lookLen = Vec4Length(look);
    if (lookLen > 0.0f) {
        look *= kLazyIdealDist_LAZY / lookLen;
        t4Vector idealPos = CamTargetPos - look;
        float farness = rampStep(kLazynessMinDist_LAZY, kLazynessMaxDist_LAZY, lookLen);
        float lazyness = (1.0f - farness) * kLazynessMax_LAZY + farness * kLazynessMin_LAZY;
        Position = Position * lazyness + idealPos * (1.0f - lazyness);
    }
}
#endif

//100%
INCLUDE_ASM("camera/race/lazychasealgo", snap__19cLazyChaseAlgorithmi);
#ifdef SKIP_ASM
void cLazyChaseAlgorithm::snap(int subjectID)
{
    if (subjectID == Target->Rider->getAIIndex()) {
        Position = Target->getPosition() + t4vect_ZAxis * 100.0f - Target->getFront() * 200.0f;
        cLookAtChaseAlgorithm::snap(subjectID);
        setupInitialCamDir(100.0f, 100.0f);
        update();
    }
}
#endif

// The look-back camera: a chase camera first, then the eye goes past the rider to look the other way.
const float kStoppedDistance_LOOKBACK = 193.19983f;         // updateFollowDistance
const float kDistPerSpeed_LOOKBACK = 0.0f;
const float kBackReduceSpeed_LOOKBACK = 76.68663f;
const float kBoostDist_LOOKBACK = 0.0f;
const float kBoostBleed_LOOKBACK = 1.7668397f;
const float kDistHistoryAccel_LOOKBACK = 0.92397803f;
const float kDistHistoryDecel_LOOKBACK = 0.907415f;
const float kDropPerSpeed_LOOKBACK = 0.0f;                  // updateDropWithSpeed
const float kDefaultSpeedDropRise_LOOKBACK = 1.2432045f;
const float kBoostDrop_LOOKBACK = 0.0f;
const float kCrouchDrop_LOOKBACK = 0.0f;
const float kkSpeedView_LOOKBACK = 0.0f;                    // updateFOVWithSpeed
const float kDefaultViewScalar_LOOKBACK = 0.9927758f;
const float kFOVBoost_LOOKBACK = 1.0f;
const float kSpeedViewSticky_LOOKBACK = 0.95f;
const float kTargetUpDefault_LOOKBACK = 0.72122616f;        // updateCamTargetLate
const float kTargetUp_LOOKBACK = 0.0108226f;
const float kTargetCrouchCorrection_LOOKBACK = 0.22186217f;
const float kTargetBoostUp_LOOKBACK = 0.54256654f;
const float kTargetUpSmoothness_LOOKBACK = 0.9241908f;
const float kLateralShift_LOOKBACK = 0.13458502f;           // updateLateralShift
const float kLateralShiftTarget_LOOKBACK = 1.766399f;
const float kRestDrop_LOOKBACK = 0.0f;                      // getRestDrop
const float kDefaultBackDist_LOOKBACK = 559.744f;           // snap
const float kDefaultHeight_LOOKBACK = 300.0f;
const float kLookBackDistance = 294.93588f;                 // from the rider to the eye

//100%
INCLUDE_ASM("camera/race/lazychasealgo", __23cLookBackChaseAlgorithm);
#ifdef SKIP_ASM
cLookBackChaseAlgorithm::cLookBackChaseAlgorithm()
{
    AlgorithmType = CAMERA_ALGORITHM_CHASE_LOOKBACK;
}
#endif

//100%
INCLUDE_ASM("camera/race/lazychasealgo", _$_23cLookBackChaseAlgorithm);
#ifdef SKIP_ASM
cLookBackChaseAlgorithm::~cLookBackChaseAlgorithm()
{
}
#endif

//100%
INCLUDE_ASM("camera/race/lazychasealgo", getRestDrop__23cLookBackChaseAlgorithm);
#ifdef SKIP_ASM
float cLookBackChaseAlgorithm::getRestDrop()
{
    return kRestDrop_LOOKBACK;
}
#endif

//100%
INCLUDE_ASM("camera/race/lazychasealgo", getRaceCamFinalPhaseData__23cLookBackChaseAlgorithmP22cRaceCamFinalPhaseData);
#ifdef SKIP_ASM
void cLookBackChaseAlgorithm::getRaceCamFinalPhaseData(cRaceCamFinalPhaseData* data_outArg)
{
    data_outArg->DoPitchBlending = false;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("camera/race/lazychasealgo", update__23cLookBackChaseAlgorithm);
#ifdef SKIP_ASM
void cLookBackChaseAlgorithm::update()
{
    cChaseSetup setup;
    setupChaseData(setup, knormalVelMinSmoothness_COMMON, knormalVelMaxSmoothness_COMMON, knormalVelStartSlope_COMMON,
                   knormalVelEndSlope_COMMON, kpowderVelMinSmoothness_COMMON, kpowderVelMaxSmoothness_COMMON,
                   kpowderVelStartSlope_COMMON, kpowderVelEndSlope_COMMON);
    setupHalfPipeCam(setup);
    updateCamTarget(setup);
    setupCamDirection(setup);
    updateFollowDistance(setup, kStoppedDistance_LOOKBACK, kDistPerSpeed_LOOKBACK, kBackReduceSpeed_LOOKBACK,
                         kBoostDist_LOOKBACK, kBoostBleed_LOOKBACK, kDistHistoryAccel_LOOKBACK,
                         kDistHistoryDecel_LOOKBACK);
    updateDropWithSpeed(setup, kDropPerSpeed_LOOKBACK, kDefaultSpeedDropRise_LOOKBACK, kBoostDrop_LOOKBACK,
                        kCrouchDrop_LOOKBACK, kDropHistory_COMMON);
    updateFOVWithSpeed(setup, kkSpeedView_LOOKBACK, kDefaultViewScalar_LOOKBACK, kFOVBoost_LOOKBACK,
                       kSpeedViewSticky_LOOKBACK);
    updateCamTargetLate(setup, kTargetUpDefault_LOOKBACK, kTargetUp_LOOKBACK, kTargetCrouchCorrection_LOOKBACK,
                        kTargetBoostUp_LOOKBACK, kTargetUpSmoothness_LOOKBACK);
    updateSlowSpeedCam(setup, kSlowCamSlowSpeed_COMMON, kSlowCamBlendInTime_COMMON, kSlowCamBlendOutTime_COMMON);
    updateLateralShift(setup, kLateralShift_LOOKBACK, kLateralShiftTarget_LOOKBACK);

    t4Vector look = CamTargetPos - Position;
    float lookLen = Vec4Length(look);
    look *= (lookLen + kLookBackDistance) / lookLen;
    t4Vector newPos = Position + look;
    t4Vector posToRider = Target->getPosition() - newPos;
    t4Vector closestToRider = projectedOnto(posToRider, look) + newPos;
    CamTargetPos = closestToRider;
    Position = newPos;
}
#endif

//100%
INCLUDE_ASM("camera/race/lazychasealgo", snap__23cLookBackChaseAlgorithmi);
#ifdef SKIP_ASM
void cLookBackChaseAlgorithm::snap(int subjectID)
{
    if (subjectID == Target->Rider->getAIIndex()) {
        cLookAtChaseAlgorithm::snap(subjectID);
        setupInitialCamDir(kDefaultBackDist_LOOKBACK, kDefaultHeight_LOOKBACK);
        update();
    }
}
#endif

// The two cameras beside the rider.
const float kStoppedDistance_MIDSIDE = 555.0844f;           // updateFollowDistance
const float kDistPerSpeed_MIDSIDE = 11.549837f;
const float kBackReduceSpeed_MIDSIDE = 76.68663f;
const float kBoostDist_MIDSIDE = 307.05496f;
const float kBoostBleed_MIDSIDE = 1.7668397f;
const float kDistHistoryAccel_MIDSIDE = 0.92397803f;
const float kDistHistoryDecel_MIDSIDE = 0.907415f;
const float kDropPerSpeed_MIDSIDE = 12.331472f;             // updateDropWithSpeed
const float kDefaultSpeedDropRise_MIDSIDE = 84.090965f;
const float kBoostDrop_MIDSIDE = 38.643223f;
const float kCrouchDrop_MIDSIDE = 93.62935f;
const float kkSpeedView_MIDSIDE = 0.0f;                     // updateFOVWithSpeed
const float kDefaultViewScalar_MIDSIDE = 0.85670286f;
const float kFOVBoost_MIDSIDE = 1.0f;
const float kSpeedViewSticky_MIDSIDE = 0.95f;
const float kHandplantRise_MIDSIDE = 0.0f;                  // updateHandplant
const float kTargetUpDefault_MIDSIDE = -8.730511f;          // updateCamTargetLate
const float kTargetUp_MIDSIDE = 64.151985f;
const float kTargetCrouchCorrection_MIDSIDE = 58.114906f;
const float kTargetBoostUp_MIDSIDE = 5.9314246f;
const float kTargetUpSmoothness_MIDSIDE = 0.9241908f;
const float kFullScalar_MIDSIDE = 1.8786271f;               // updateAirCam
const float kAmplitudeScalar_MIDSIDE = 0.34134337f;
const float kAirExitSmoothness_MIDSIDE = 0.86729145f;
const float kHalfpipeBlendOutTime_MIDSIDE = 1.5269116f;     // updateHalfPipeCam
const float kRailRise_MIDSIDE = 200.33115f;                 // updateRailCam
const float kViewCamSide_MIDSIDE = 600.0f;                  // updateViewCam
const float kViewCamBack_MIDSIDE = 300.0f;
const float kViewCamUp_MIDSIDE = 100.0f;
const float kLateralShift_MIDSIDE = 0.29444468f;            // updateLateralShift
const float kLateralShiftTarget_MIDSIDE = 0.65218884f;
const float kRestDrop_MIDSIDE = 61.68796f;                  // getRestDrop
const float kPitchHistoryUp_MIDSIDE = 0.9264263f;           // getRaceCamFinalPhaseData
const float kPitchHistoryDown_MIDSIDE = 0.84256876f;
const float kDefaultBackDist_MIDSIDE = 559.744f;            // snap
const float kDefaultHeight_MIDSIDE = 300.0f;

//100%
INCLUDE_ASM("camera/race/lazychasealgo", __23cMidRightChaseAlgorithm);
#ifdef SKIP_ASM
cMidRightChaseAlgorithm::cMidRightChaseAlgorithm()
{
    AlgorithmType = CAMERA_ALGORITHM_CHASE_MID_RIGHT;
}
#endif

//100%
INCLUDE_ASM("camera/race/lazychasealgo", _$_23cMidRightChaseAlgorithm);
#ifdef SKIP_ASM
cMidRightChaseAlgorithm::~cMidRightChaseAlgorithm()
{
}
#endif

//100%
INCLUDE_ASM("camera/race/lazychasealgo", getRestDrop__23cMidRightChaseAlgorithm);
#ifdef SKIP_ASM
float cMidRightChaseAlgorithm::getRestDrop()
{
    return kRestDrop_MIDSIDE;
}
#endif

//100%
INCLUDE_ASM("camera/race/lazychasealgo", getRaceCamFinalPhaseData__23cMidRightChaseAlgorithmP22cRaceCamFinalPhaseData);
#ifdef SKIP_ASM
void cMidRightChaseAlgorithm::getRaceCamFinalPhaseData(cRaceCamFinalPhaseData* data_outArg)
{
    data_outArg->PitchBlendingMaxAngleDown = kMaxPitchBlendAngleDown_COMMON;
    data_outArg->PitchBlendingMaxAngleUp = kMaxPitchBlendAngleUp_COMMON;
    data_outArg->PitchBlendingSmoothnessDown = kPitchHistoryDown_MIDSIDE;
    data_outArg->PitchBlendingSmoothnessUp = kPitchHistoryUp_MIDSIDE;
    data_outArg->DoPitchBlending = true;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("camera/race/lazychasealgo", update__23cMidRightChaseAlgorithm);
#ifdef SKIP_ASM
void cMidRightChaseAlgorithm::update()
{
    cChaseSetup setup;
    setupChaseData(setup, knormalVelMinSmoothness_COMMON, knormalVelMaxSmoothness_COMMON, knormalVelStartSlope_COMMON,
                   knormalVelEndSlope_COMMON, kpowderVelMinSmoothness_COMMON, kpowderVelMaxSmoothness_COMMON,
                   kpowderVelStartSlope_COMMON, kpowderVelEndSlope_COMMON);
    setupHandplantBlend(setup);
    setupHalfPipeCam(setup);
    updateCamTarget(setup);
    setupCamDirection(setup);
    updateFollowDistance(setup, kStoppedDistance_MIDSIDE, kDistPerSpeed_MIDSIDE, kBackReduceSpeed_MIDSIDE,
                         kBoostDist_MIDSIDE, kBoostBleed_MIDSIDE, kDistHistoryAccel_MIDSIDE, kDistHistoryDecel_MIDSIDE);
    updateDropWithSpeed(setup, kDropPerSpeed_MIDSIDE, kDefaultSpeedDropRise_MIDSIDE, kBoostDrop_MIDSIDE,
                        kCrouchDrop_MIDSIDE, kDropHistory_COMMON);
    updateFOVWithSpeed(setup, kkSpeedView_MIDSIDE, kDefaultViewScalar_MIDSIDE, kFOVBoost_MIDSIDE,
                       kSpeedViewSticky_MIDSIDE);
    updateHandplant(setup, kSplineTangent_COMMON, kSplineOffset_COMMON, kSpeedToSpline_COMMON,
                    kExitHandplantDelay_COMMON, kHandplantRise_MIDSIDE, kHPRiseEnterSmoothness_COMMON,
                    kHPRiseExitSmoothness_COMMON, kHandplantZScale_COMMON);
    updateCamTargetLate(setup, kTargetUpDefault_MIDSIDE, kTargetUp_MIDSIDE, kTargetCrouchCorrection_MIDSIDE,
                        kTargetBoostUp_MIDSIDE, kTargetUpSmoothness_MIDSIDE);
    updateAirCam(setup, kFullScalar_MIDSIDE, kBlendTime_COMMON, kAmplitudeScalar_MIDSIDE, kAirExitSmoothness_MIDSIDE);
    updateHalfPipeCam(setup, kHalfpipeBlendOutTime_MIDSIDE);
    updateRailCam(setup, kRailRise_MIDSIDE, kRailSmoothness_COMMON);
    updateViewCam(setup, kViewCamSide_MIDSIDE, kViewCamBack_MIDSIDE, kViewCamUp_MIDSIDE, kViewCamSmoothness_COMMON);
    updateSlowSpeedCam(setup, kSlowCamSlowSpeed_COMMON, kSlowCamBlendInTime_COMMON, kSlowCamBlendOutTime_COMMON);
    updateLateralShift(setup, -kLateralShift_MIDSIDE, kLateralShiftTarget_MIDSIDE);
}
#endif

//100%
INCLUDE_ASM("camera/race/lazychasealgo", snap__23cMidRightChaseAlgorithmi);
#ifdef SKIP_ASM
void cMidRightChaseAlgorithm::snap(int subjectID)
{
    if (subjectID == Target->Rider->getAIIndex()) {
        cLookAtChaseAlgorithm::snap(subjectID);
        setupInitialCamDir(kDefaultBackDist_MIDSIDE, kDefaultHeight_MIDSIDE);
        update();
    }
}
#endif

//100%
INCLUDE_ASM("camera/race/lazychasealgo", __22cMidLeftChaseAlgorithm);
#ifdef SKIP_ASM
cMidLeftChaseAlgorithm::cMidLeftChaseAlgorithm()
{
    AlgorithmType = CAMERA_ALGORITHM_CHASE_MID_RIGHT; // sic: EA gave both sides the same type
}
#endif

//100%
INCLUDE_ASM("camera/race/lazychasealgo", _$_22cMidLeftChaseAlgorithm);
#ifdef SKIP_ASM
cMidLeftChaseAlgorithm::~cMidLeftChaseAlgorithm()
{
}
#endif

//100%
INCLUDE_ASM("camera/race/lazychasealgo", getRestDrop__22cMidLeftChaseAlgorithm);
#ifdef SKIP_ASM
float cMidLeftChaseAlgorithm::getRestDrop()
{
    return kRestDrop_MIDSIDE;
}
#endif

//100%
INCLUDE_ASM("camera/race/lazychasealgo", getRaceCamFinalPhaseData__22cMidLeftChaseAlgorithmP22cRaceCamFinalPhaseData);
#ifdef SKIP_ASM
void cMidLeftChaseAlgorithm::getRaceCamFinalPhaseData(cRaceCamFinalPhaseData* data_outArg)
{
    data_outArg->PitchBlendingMaxAngleDown = kMaxPitchBlendAngleDown_COMMON;
    data_outArg->PitchBlendingMaxAngleUp = kMaxPitchBlendAngleUp_COMMON;
    data_outArg->PitchBlendingSmoothnessDown = kPitchHistoryDown_MIDSIDE;
    data_outArg->PitchBlendingSmoothnessUp = kPitchHistoryUp_MIDSIDE;
    data_outArg->DoPitchBlending = true;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("camera/race/lazychasealgo", update__22cMidLeftChaseAlgorithm);
#ifdef SKIP_ASM
void cMidLeftChaseAlgorithm::update()
{
    cChaseSetup setup;
    setupChaseData(setup, knormalVelMinSmoothness_COMMON, knormalVelMaxSmoothness_COMMON, knormalVelStartSlope_COMMON,
                   knormalVelEndSlope_COMMON, kpowderVelMinSmoothness_COMMON, kpowderVelMaxSmoothness_COMMON,
                   kpowderVelStartSlope_COMMON, kpowderVelEndSlope_COMMON);
    setupHandplantBlend(setup);
    setupHalfPipeCam(setup);
    updateCamTarget(setup);
    setupCamDirection(setup);
    updateFollowDistance(setup, kStoppedDistance_MIDSIDE, kDistPerSpeed_MIDSIDE, kBackReduceSpeed_MIDSIDE,
                         kBoostDist_MIDSIDE, kBoostBleed_MIDSIDE, kDistHistoryAccel_MIDSIDE, kDistHistoryDecel_MIDSIDE);
    updateDropWithSpeed(setup, kDropPerSpeed_MIDSIDE, kDefaultSpeedDropRise_MIDSIDE, kBoostDrop_MIDSIDE,
                        kCrouchDrop_MIDSIDE, kDropHistory_COMMON);
    updateFOVWithSpeed(setup, kkSpeedView_MIDSIDE, kDefaultViewScalar_MIDSIDE, kFOVBoost_MIDSIDE,
                       kSpeedViewSticky_MIDSIDE);
    updateHandplant(setup, kSplineTangent_COMMON, kSplineOffset_COMMON, kSpeedToSpline_COMMON,
                    kExitHandplantDelay_COMMON, kHandplantRise_MIDSIDE, kHPRiseEnterSmoothness_COMMON,
                    kHPRiseExitSmoothness_COMMON, kHandplantZScale_COMMON);
    updateCamTargetLate(setup, kTargetUpDefault_MIDSIDE, kTargetUp_MIDSIDE, kTargetCrouchCorrection_MIDSIDE,
                        kTargetBoostUp_MIDSIDE, kTargetUpSmoothness_MIDSIDE);
    updateAirCam(setup, kFullScalar_MIDSIDE, kBlendTime_COMMON, kAmplitudeScalar_MIDSIDE, kAirExitSmoothness_MIDSIDE);
    updateHalfPipeCam(setup, kHalfpipeBlendOutTime_MIDSIDE);
    updateRailCam(setup, kRailRise_MIDSIDE, kRailSmoothness_COMMON);
    updateViewCam(setup, kViewCamSide_MIDSIDE, kViewCamBack_MIDSIDE, kViewCamUp_MIDSIDE, kViewCamSmoothness_COMMON);
    updateSlowSpeedCam(setup, kSlowCamSlowSpeed_COMMON, kSlowCamBlendInTime_COMMON, kSlowCamBlendOutTime_COMMON);
    updateLateralShift(setup, kLateralShift_MIDSIDE, kLateralShiftTarget_MIDSIDE);
}
#endif

//100%
INCLUDE_ASM("camera/race/lazychasealgo", snap__22cMidLeftChaseAlgorithmi);
#ifdef SKIP_ASM
void cMidLeftChaseAlgorithm::snap(int subjectID)
{
    if (subjectID == Target->Rider->getAIIndex()) {
        cLookAtChaseAlgorithm::snap(subjectID);
        setupInitialCamDir(kDefaultBackDist_MIDSIDE, kDefaultHeight_MIDSIDE);
        update();
    }
}
#endif
