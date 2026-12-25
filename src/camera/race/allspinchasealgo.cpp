#include "common.h"
#include "ai/ai.h"
#include "ai/rider.h"
#include "ai/riderhandler.h"
#include "bx/mathconst.h"
#include "camera/camera.h"
#include "camera/cameramath.h"
#include "camera/race/allspinchasealgo.h"
#include "camera/race/chasetuning.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "placementnew.h"
#include "util/cfm_sav.h"
#include "worldpainter/worldpainterquery.h"

// Parts of this file were first matched in peak3project's fork (github.com/peak3project/ssx3).

// The slow camera.
const float kAnimFraction_SPOKE = 0.8f;                     // the share of the hips in the point it follows
const float kDirBlend_SPOKE = 0.96f;                        // the smoothness of the direction
const float kLookLen_SPOKE = 250.0f;                        // from the rider to the eye
const float kTargetOffset_SPOKE = 37.0f;                    // it looks this far above the rider
const float kBlendPos_SPOKE = 0.988f;                       // the smoothness of the eye up to kNear_SPOKE from
const float kNear_SPOKE = 150.0f;                           // the rider; from kFar_SPOKE on it is 0
const float kFar_SPOKE = 1500.0f;
const float kRestDrop_SPOKE = 61.68796f;
const float kPitchHistoryUp_SPOKE = 0.9264263f;
const float kPitchHistoryDown_SPOKE = 0.84256876f;
const float kDefaultBackDist_SPOKE = 559.744f;
const float kDefaultHeight_SPOKE = 300.0f;

//100%
INCLUDE_ASM("camera/race/allspinchasealgo", __20cSPOKEChaseAlgorithm);
#ifdef SKIP_ASM
cSPOKEChaseAlgorithm::cSPOKEChaseAlgorithm()
{
    AlgorithmType = CAMERA_ALGORITHM_CHASE_SPOKE;
}
#endif

//100%
INCLUDE_ASM("camera/race/allspinchasealgo", _$_20cSPOKEChaseAlgorithm);
#ifdef SKIP_ASM
cSPOKEChaseAlgorithm::~cSPOKEChaseAlgorithm()
{
}
#endif

//100%
INCLUDE_ASM("camera/race/allspinchasealgo", getRestDrop__20cSPOKEChaseAlgorithm);
#ifdef SKIP_ASM
float cSPOKEChaseAlgorithm::getRestDrop()
{
    return kRestDrop_SPOKE;
}
#endif

//100%
INCLUDE_ASM("camera/race/allspinchasealgo", getRaceCamFinalPhaseData__20cSPOKEChaseAlgorithmP22cRaceCamFinalPhaseData);
#ifdef SKIP_ASM
void cSPOKEChaseAlgorithm::getRaceCamFinalPhaseData(cRaceCamFinalPhaseData* data_outArg)
{
    data_outArg->PitchBlendingMaxAngleDown = kMaxPitchBlendAngleDown_COMMON;
    data_outArg->PitchBlendingMaxAngleUp = kMaxPitchBlendAngleUp_COMMON;
    data_outArg->PitchBlendingSmoothnessDown = kPitchHistoryDown_SPOKE;
    data_outArg->PitchBlendingSmoothnessUp = kPitchHistoryUp_SPOKE;
    data_outArg->DoPitchBlending = true;
}
#endif

//100%
INCLUDE_ASM("camera/race/allspinchasealgo", getRiderPosition__20cSPOKEChaseAlgorithm);
#ifdef SKIP_ASM
/** The rider's hips, mostly: they move with the trick where the rider's own position does not. */
t4Vector cSPOKEChaseAlgorithm::getRiderPosition()
{
    return *Target->Rider->getPosition() * (1.0f - kAnimFraction_SPOKE) + Target->getPosition() * kAnimFraction_SPOKE;
}
#endif

//100%
INCLUDE_ASM("camera/race/allspinchasealgo", getDesiredPosition__20cSPOKEChaseAlgorithmRC8t4Vector);
#ifdef SKIP_ASM
/** Where the eye wants to be: behind the rider's direction, which on a handplant is the way of the swing. */
t4Vector cSPOKEChaseAlgorithm::getDesiredPosition(const t4Vector& vel)
{
    t4Vector lookDir;
    if (Target->Rider->getMotionState() == MS_Handplant)
        lookDir = Target->getHandplantSplineTangent();
    else
        lookDir = vel;
    float lookDirLen = Vec4Length(lookDir);
    if (lookDirLen < 0.01f)
        lookDir = Target->getFront();
    else
        lookDir /= lookDirLen;
    t4Vector actualLookDir = LastLookDir * kDirBlend_SPOKE + lookDir * (1.0f - kDirBlend_SPOKE);
    float actualLookDirLen = Vec4Length(actualLookDir);
    if (actualLookDirLen < 0.02f)
        actualLookDir = lookDir;
    else
        actualLookDir /= actualLookDirLen;
    LastLookDir = actualLookDir;
    t4Vector desiredPos = getRiderPosition() + t4vect_ZAxis * 30.0f - actualLookDir * kLookLen_SPOKE;
    return desiredPos;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("camera/race/allspinchasealgo", update__20cSPOKEChaseAlgorithm);
#ifdef SKIP_ASM
void cSPOKEChaseAlgorithm::update()
{
    cChaseSetup setup;
    setupChaseData(setup, knormalVelMinSmoothness_COMMON, knormalVelMaxSmoothness_COMMON, knormalVelStartSlope_COMMON,
                   knormalVelEndSlope_COMMON, kpowderVelMinSmoothness_COMMON, kpowderVelMaxSmoothness_COMMON,
                   kpowderVelStartSlope_COMMON, kpowderVelEndSlope_COMMON);
    View = 0.7853982f;
    float lookLen = Vec4Length(CamTargetPos - Position);
    float smoothness = (1.0f - rampStep(kNear_SPOKE, kFar_SPOKE, lookLen)) * kBlendPos_SPOKE;
    if (Target->Rider->getMotionState() == MS_Handplant)
        smoothness = SqrtF(smoothness);
    Position = smoothness * Position + (1.0f - smoothness) * getDesiredPosition(setup.TVel);
    CamTargetPos = getRiderPosition() + t4vect_ZAxis * kTargetOffset_SPOKE;
}
#endif

//100%
INCLUDE_ASM("camera/race/allspinchasealgo", snap__20cSPOKEChaseAlgorithmi);
#ifdef SKIP_ASM
void cSPOKEChaseAlgorithm::snap(int subjectID)
{
    if (subjectID == Target->Rider->getAIIndex()) {
        LastLookDir = Target->getFront();
        Position = getDesiredPosition(Target->getVelocity());
        CamTargetPos = getRiderPosition() + t4vect_ZAxis * kTargetOffset_SPOKE;
        cLookAtChaseAlgorithm::snap(subjectID);
        setupInitialCamDir(kDefaultBackDist_SPOKE, kDefaultHeight_SPOKE);
        update();
    }
}
#endif

// The superpipe camera.
const float kLineShift_SUPERPIPE = 1500.0f;                 // how far along the pipe the eye is from the rider
const float kTargetOffset_SUPERPIPE = -100.0f;              // it looks this far above the rider
const float kMaxLookLen_SUPERPIPE = 600.0f;                 // and comes this near
const float kRestDrop_SUPERPIPE = 61.68796f;
const float kPitchHistoryUp_SUPERPIPE = 0.9264263f;
const float kPitchHistoryDown_SUPERPIPE = 0.84256876f;
const float kDefaultBackDist_SUPERPIPE = 559.744f;
const float kDefaultHeight_SUPERPIPE = 300.0f;

//100%
INCLUDE_ASM("camera/race/allspinchasealgo", __24cSUPERPIPEChaseAlgorithmRC8t4VectorT1);
#ifdef SKIP_ASM
cSUPERPIPEChaseAlgorithm::cSUPERPIPEChaseAlgorithm(const t4Vector& point1, const t4Vector& point2)
{
    AlgorithmType = CAMERA_ALGORITHM_CHASE_SUPERPIPE;
    Point1 = point1;
    Point2 = point2;
}
#endif

//100%
INCLUDE_ASM("camera/race/allspinchasealgo", _$_24cSUPERPIPEChaseAlgorithm);
#ifdef SKIP_ASM
cSUPERPIPEChaseAlgorithm::~cSUPERPIPEChaseAlgorithm()
{
}
#endif

//100%
INCLUDE_ASM("camera/race/allspinchasealgo", getRestDrop__24cSUPERPIPEChaseAlgorithm);
#ifdef SKIP_ASM
float cSUPERPIPEChaseAlgorithm::getRestDrop()
{
    return kRestDrop_SUPERPIPE;
}
#endif

//100%
INCLUDE_ASM("camera/race/allspinchasealgo", getRaceCamFinalPhaseData__24cSUPERPIPEChaseAlgorithmP22cRaceCamFinalPhaseData);
#ifdef SKIP_ASM
void cSUPERPIPEChaseAlgorithm::getRaceCamFinalPhaseData(cRaceCamFinalPhaseData* data_outArg)
{
    data_outArg->PitchBlendingMaxAngleDown = kMaxPitchBlendAngleDown_COMMON;
    data_outArg->PitchBlendingMaxAngleUp = kMaxPitchBlendAngleUp_COMMON;
    data_outArg->PitchBlendingSmoothnessDown = kPitchHistoryDown_SUPERPIPE;
    data_outArg->PitchBlendingSmoothnessUp = kPitchHistoryUp_SUPERPIPE;
    data_outArg->DoPitchBlending = true;
}
#endif

//100%
INCLUDE_ASM("camera/race/allspinchasealgo", getIdealPosition__24cSUPERPIPEChaseAlgorithm);
#ifdef SKIP_ASM
/** On the pipe's axis, level with the rider and then back toward Point2. */
t4Vector cSUPERPIPEChaseAlgorithm::getIdealPosition()
{
    t4Vector line = Vec4Normalize(Point1 - Point2);
    t4Vector toPlayer = Target->getPosition() - Point1;
    t4Vector lineShadow = projectedOnto(toPlayer, line);
    t4Vector observationPoint = Point1 + lineShadow - line * kLineShift_SUPERPIPE;
    return observationPoint;
}
#endif

//100%
INCLUDE_ASM("camera/race/allspinchasealgo", getIdealTargetPos__24cSUPERPIPEChaseAlgorithm);
#ifdef SKIP_ASM
t4Vector cSUPERPIPEChaseAlgorithm::getIdealTargetPos()
{
    return Target->getPosition() + t4vect_ZAxis * kTargetOffset_SUPERPIPE;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("camera/race/allspinchasealgo", update__24cSUPERPIPEChaseAlgorithm);
#ifdef SKIP_ASM
void cSUPERPIPEChaseAlgorithm::update()
{
    cChaseSetup setup;
    setupChaseData(setup, knormalVelMinSmoothness_COMMON, knormalVelMaxSmoothness_COMMON, knormalVelStartSlope_COMMON,
                   knormalVelEndSlope_COMMON, kpowderVelMinSmoothness_COMMON, kpowderVelMaxSmoothness_COMMON,
                   kpowderVelStartSlope_COMMON, kpowderVelEndSlope_COMMON);
    View = 0.7853982f;
    Position = getIdealPosition();
    CamTargetPos = getIdealTargetPos();
    t4Vector look = CamTargetPos - Position;
    float len = Vec4Length(look);
    if (len < 1.0f) {
        look = t4vect_XAxis * kMaxLookLen_SUPERPIPE; // retail bug: Position never gets it
    } else if (len > kMaxLookLen_SUPERPIPE) {
        look *= kMaxLookLen_SUPERPIPE / len;
        Position = CamTargetPos - look;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("camera/race/allspinchasealgo", snap__24cSUPERPIPEChaseAlgorithmi);
#ifdef SKIP_ASM
void cSUPERPIPEChaseAlgorithm::snap(int subjectID)
{
    if (subjectID == Target->Rider->getAIIndex()) {
        Position = getIdealPosition();
        CamTargetPos = getIdealTargetPos();
        cLookAtChaseAlgorithm::snap(subjectID);
        setupInitialCamDir(kDefaultBackDist_SUPERPIPE, kDefaultHeight_SUPERPIPE);
        update();
    }
}
#endif

// The camera after the finish.
const float kHorizontalOffset_POST_RACE_1 = 126.0f;
const float kVerticalTargetOffset_POST_RACE_1 = -3.0f;
const float kVerticalPositionOffset_POST_RACE_1 = -27.0f;

//100%
INCLUDE_ASM("camera/race/allspinchasealgo", __26cPOST_RACE_1ChaseAlgorithmP18cRiderCameraTarget);
#ifdef SKIP_ASM
cPOST_RACE_1ChaseAlgorithm::cPOST_RACE_1ChaseAlgorithm(cRiderCameraTarget* target)
{
    AlgorithmType = CAMERA_ALGORITHM_CHASE_POST_RACE_1;
    AgeInFrames = 0;
    StartDir = Vec4Length(target->getVelocity()) > 1.0f ? Vec4Normalize(target->getVelocity()) : target->getFront();
    StartDir.z = 0.0f;
    float len = Vec4Length(StartDir);
    if (len > 0.01f)
        StartDir /= len;
    else
        StartDir = t4vect_XAxis;
}
#endif

//100%
INCLUDE_ASM("camera/race/allspinchasealgo", _$_26cPOST_RACE_1ChaseAlgorithm);
#ifdef SKIP_ASM
cPOST_RACE_1ChaseAlgorithm::~cPOST_RACE_1ChaseAlgorithm()
{
}
#endif

//100%
INCLUDE_ASM("camera/race/allspinchasealgo", getRestDrop__26cPOST_RACE_1ChaseAlgorithm);
#ifdef SKIP_ASM
float cPOST_RACE_1ChaseAlgorithm::getRestDrop()
{
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("camera/race/allspinchasealgo", getRaceCamFinalPhaseData__26cPOST_RACE_1ChaseAlgorithmP22cRaceCamFinalPhaseData);
#ifdef SKIP_ASM
void cPOST_RACE_1ChaseAlgorithm::getRaceCamFinalPhaseData(cRaceCamFinalPhaseData* data_outArg)
{
    data_outArg->DoPitchBlending = false;
}
#endif

//100%
INCLUDE_ASM("camera/race/allspinchasealgo", update__26cPOST_RACE_1ChaseAlgorithm);
#ifdef SKIP_ASM
/** The swing: 43 degrees to either side, 18 seconds there and back. With two riders the eye is further off. */
void cPOST_RACE_1ChaseAlgorithm::update()
{
    cChaseSetup setup;
    setupChaseData(setup, knormalVelMinSmoothness_COMMON, knormalVelMaxSmoothness_COMMON, knormalVelStartSlope_COMMON,
                   knormalVelEndSlope_COMMON, kpowderVelMinSmoothness_COMMON, kpowderVelMaxSmoothness_COMMON,
                   kpowderVelStartSlope_COMMON, kpowderVelEndSlope_COMMON);
    const int period = 1100;
    AgeInFrames++;
    AgeInFrames %= period;
    float periodFraction = (float)AgeInFrames * (1.0f / period);
    const float rotationOffset = 0.74827886f;
    float angle = (1.0f - fCos(minradian(periodFraction * 6.2831855f))) * rotationOffset + -rotationOffset;
    angle = minradian(angle);
    tQuaternion rotation;
    rotation.setAxisAngle(t4vect_ZAxis, angle);
    t4Vector look = QuatXformDoubled(rotation, StartDir);
    CamTargetPos = Target->getPosition() + t4vect_ZAxis * kVerticalTargetOffset_POST_RACE_1;
    bool multiplayer = SSXApp->Game->AI->NumberOfRidersAllocated >= 2;
    const float multiplayerHeight = multiplayer ? 150.0f : 0.0f;
    const float multiplayerDistance = multiplayer ? 200.0f : 0.0f;
    Position = CamTargetPos - look * (multiplayerDistance + kHorizontalOffset_POST_RACE_1) +
               t4vect_ZAxis * (multiplayerHeight + kVerticalPositionOffset_POST_RACE_1);
}
#endif

//100%
INCLUDE_ASM("camera/race/allspinchasealgo", snap__26cPOST_RACE_1ChaseAlgorithmi);
#ifdef SKIP_ASM
void cPOST_RACE_1ChaseAlgorithm::snap(int subjectID)
{
    if (subjectID == Target->Rider->getAIIndex()) {
        cLookAtChaseAlgorithm::snap(subjectID);
        setupInitialCamDir(100.0f, 100.0f);
        update();
    }
}
#endif

//100%
INCLUDE_ASM("camera/race/allspinchasealgo", func_00178F18);
#ifdef SKIP_ASM
/** Returns its first argument; nothing calls it (a debug print that is gone). */
extern "C" void* func_00178F18(void* self, ...)
{
    return self;
}
#endif

//100%
INCLUDE_ASM("camera/race/allspinchasealgo", func_00178F58);
#ifdef SKIP_ASM
CFM_SAV_DECLARE(coursecameras)

/** The file's static constructors: EA's colour table, which nothing here reads. */
extern "C" void func_00178F58(int initialize, int priority)
{
    if (priority == DEFAULT_INIT_PRIORITY && initialize != 0) {
        CFM_SAV_CONSTRUCT(coursecameras);
    }
}
#endif

//100%
INCLUDE_ASM("camera/race/allspinchasealgo", func_00179730);
#ifdef SKIP_ASM
/** Empty; nothing calls it. */
extern "C" void func_00179730()
{
}
#endif

//99.38%
INCLUDE_ASM("camera/race/allspinchasealgo", func_00179738__FPv);
#ifdef SKIP_ASM
void func_00179738(void* self)
{
    func_00178F58(1, 0xffff);
}
#endif

//100%
INCLUDE_ASM("camera/race/allspinchasealgo", func_00179758);
#ifdef SKIP_ASM
/** Returns its first argument; nothing calls it (a debug print that is gone). */
extern "C" void* func_00179758(void* self, ...)
{
    return self;
}
#endif

//100%
INCLUDE_ASM("camera/race/allspinchasealgo", func_00179798);
#ifdef SKIP_ASM
extern tWorldPainterRegionType D_004A4DF8;
CFM_SAV_DECLARE(unit7)

/** Another file's static constructors: the colour table and one of the world painter's region types. */
extern "C" void func_00179798(int initialize, int priority)
{
    if (priority == DEFAULT_INIT_PRIORITY && initialize != 0) {
        CFM_SAV_CONSTRUCT(unit7);
        new (&D_004A4DF8) tWorldPainterRegionType(0xFF, 0xFFFFFF);
    }
}
#endif

//99.38%
INCLUDE_ASM("camera/race/allspinchasealgo", func_00179FA8__FPv);
#ifdef SKIP_ASM
void func_00179FA8(void* self)
{
    func_00179798(1, 0xffff);
}
#endif
