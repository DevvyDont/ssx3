#include "common.h"
#include "vu0.h"
#include "ai/riderhandler.h"
#include "camera/cameracontroller.h"
#include "ai/rider.h"
#include "ai/ai.h"
#include "camera/race/racealgorithms.h"
#include "camera/cameraalgorithms.h"
#include "camera/camera.h"
#include "camera/race/racecontroller.h"
#include "camera/script/scriptcontroller.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "intersect/worldline.h"
#include "replay/replay.h"
#include "bx/mathconst.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "bx/math3d.h"

//100%
INCLUDE_ASM("camera/race/lazychasealgo", cLazyChaseAlgorithm_cLazyChaseAlgorithm);
#ifdef SKIP_ASM
/**
 * Constructs the lazy chase camera algorithm on top of the look-at chase one: AlgorithmType CAMERA_ALGORITHM_CHASE_LAZY
 * (0xD).
 */
cLazyChaseAlgorithm::cLazyChaseAlgorithm()
{
    AlgorithmType = CAMERA_ALGORITHM_CHASE_LAZY;
}
#endif


//100%
INCLUDE_ASM("camera/race/lazychasealgo", _$_19cLazyChaseAlgorithm);
#ifdef SKIP_ASM
/**
 * Destroys a lazy chase camera algorithm; the look-at chase part destroys the rest and frees it when asked.
 */
cLazyChaseAlgorithm::~cLazyChaseAlgorithm()
{
}
#endif

//100%
INCLUDE_ASM("camera/race/lazychasealgo", cLazyChaseAlgorithm_getRestDrop__FPv);
#ifdef SKIP_ASM
/**
 * Returns the lazy chase camera's rest drop (vtable slot 13, On Tour getRestDrop): always 0.
 *
 * @return 0
 */
float cLazyChaseAlgorithm::getRestDrop()
{
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("camera/race/lazychasealgo", cLazyChaseAlgorithm_getRaceCamFinalPhaseData__FPvT0);
#ifdef SKIP_ASM
/**
 * Fills the race-camera final-phase data for the lazy chase camera: only clears DoPitchBlending (+0x10), so
 * doRaceCamFinalPhase skips pitch blending.
 *
 * @param other  the cRaceCamFinalPhaseData to fill (On Tour data_outArg)
 */
void cLazyChaseAlgorithm::getRaceCamFinalPhaseData(cRaceCamFinalPhaseData* other)
{
    other->DoPitchBlending = 0;
}
#endif

//100%
INCLUDE_ASM("camera/race/lazychasealgo", cLazyChaseAlgorithm_update);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
#include "bx/math3d.h"




/**
 * Runs one frame of the lazy chase camera: the eye trails the rider on a loose leash.
 *
 * After setupChaseData (cLookAtChaseAlgorithm_setupChaseData) sets CamTargetPos to the setup's position + Z * 2.36. With d = CamTargetPos -
 * Position, the wanted eye is 180.2 units back from the target along d; Position eases toward it, keeping 0.992 of
 * the old eye at distances up to 188.1 and 0.860 from 775.5 on (linear between).
 */
void cLazyChaseAlgorithm::update()
{
    cChaseSetup info;
    setupChaseData(info, 0.27136135f, 0.9f, 0.29420722f, 0.851393f, 0.85f, 0.97f, 0.1f, 0.6f);
    CamTargetPos = Vec4Add(info.TPos, Vec4ScaleOffsettable(&t4vect_ZAxis, 2.3602667f));
    t4Vector offset = Vec4Sub(CamTargetPos, Position);
    float len = Vec4Length(offset);
    if (len > 0.0f) {
        Vec4ScaleInPlace(offset, 180.19183f / len);
        t4Vector wantedEye = Vec4Sub(CamTargetPos, offset);
        float blend;
        if (len >= 188.07303f) {
            if (len <= 775.458f) {
                blend = (len - 188.07303f) / 587.385f;
            } else {
                blend = 1.0f;
            }
        } else {
            blend = 0.0f;
        }
        float keepFraction = (1.0f - blend) * 0.9916904f + blend * 0.8601375f;
        Position = Vec4Add(Vec4Scale(Position, keepFraction), Vec4Scale(wantedEye,
                1.0f - keepFraction));
    }
}
#endif

//100%
INCLUDE_ASM("camera/race/lazychasealgo", cLazyChaseAlgorithm_snap);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
#include "bx/math3d.h"
#include "object/being.h"

// g++ 2.95 vtable slot: this-pointer adjustment, index, function (F is the slot's function type;
// sVEntry<void> is a raw slot). Virtual calls in this unit go through these by hand.




/**
 * Snaps the lazy chase camera when @p id is the followed rider's subject id.
 *
 * Compares @p id with slot 7 of the rider's +0x6C0 interface (Target->Rider). On a match puts Position at the rider
 * position (target slot 1) + Z * 100 - front (slot 4) * 200, then runs the look-at chase snap,
 * setupInitialCamDir(100, 100) and the algorithm's update (vtable slot 5).
 *
 * @param id  the subject id to snap to (On Tour subjectID); other ids are ignored
 */
void cLazyChaseAlgorithm::snap(int id)
{
    if (id == Target->Rider->getAIIndex())
    {
        t4Vector nv = Vec4Sub(Vec4Add(Target->getPosition(), Vec4ScaleOffsettable(&t4vect_ZAxis,
                100.0f)), Vec4Scale(Target->getFront(), 200.0f));
        Position = nv;
        cLookAtChaseAlgorithm::snap(id);
        setupInitialCamDir(100.0f, 100.0f);
        update();
    }
}
#endif

//100%
INCLUDE_ASM("camera/race/lazychasealgo", cLookBackChaseAlgorithm_cLookBackChaseAlgorithm);
#ifdef SKIP_ASM
/**
 * Constructs the look-back chase camera algorithm on top of the look-at chase one: AlgorithmType
 * CAMERA_ALGORITHM_CHASE_LOOKBACK (0x20).
 */
cLookBackChaseAlgorithm::cLookBackChaseAlgorithm()
{
    AlgorithmType = CAMERA_ALGORITHM_CHASE_LOOKBACK;
}
#endif


//100%
INCLUDE_ASM("camera/race/lazychasealgo", _$_23cLookBackChaseAlgorithm);
#ifdef SKIP_ASM
/**
 * Destroys a look-back chase camera algorithm; the look-at chase part destroys the rest and frees it when asked.
 */
cLookBackChaseAlgorithm::~cLookBackChaseAlgorithm()
{
}
#endif

//100%
INCLUDE_ASM("camera/race/lazychasealgo", cLookBackChaseAlgorithm_getRestDrop__FPv);
#ifdef SKIP_ASM
/**
 * Returns the look-back chase camera's rest drop (vtable slot 13, On Tour getRestDrop): always 0.
 *
 * @return 0
 */
float cLookBackChaseAlgorithm::getRestDrop()
{
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("camera/race/lazychasealgo", cLookBackChaseAlgorithm_getRaceCamFinalPhaseData__FPvT0);
#ifdef SKIP_ASM
/**
 * Fills the race-camera final-phase data for the look-back chase camera: only clears DoPitchBlending (+0x10), so
 * doRaceCamFinalPhase skips pitch blending.
 *
 * @param other  the cRaceCamFinalPhaseData to fill (On Tour data_outArg)
 */
void cLookBackChaseAlgorithm::getRaceCamFinalPhaseData(cRaceCamFinalPhaseData* other)
{
    other->DoPitchBlending = 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("camera/race/lazychasealgo", cLookBackChaseAlgorithm_update);
#ifdef SKIP_ASM
/**
 * Runs one frame of the look-back camera: builds a normal chase pose, then moves the eye past the rider to look back
 * at them.
 *
 * Runs setupChaseData (cLookAtChaseAlgorithm_setupChaseData), setupHalfPipeCam, updateCamTarget, setupCamDirection, updateFollowDistance
 * (193.2 base, no speed or boost terms), updateDropWithSpeed (rise 1.24), updateFOVWithSpeed (0.993 * pi/4),
 * updateCamTargetLate, updateSlowSpeedCam (15 km/h, 1.5 s each way) and updateLateralShift (0.135, 1.77). Then
 * Position moves along the look line to 294.9 units beyond the look-at point, and CamTargetPos becomes the rider
 * position (target slot 1) projected onto that line, behind the new eye.
 */
void cLookBackChaseAlgorithm::update()
{
    cChaseSetup info;
    setupChaseData(info, 0.27136135f, 0.9f, 0.29420722f, 0.851393f, 0.85f, 0.97f, 0.1f, 0.6f);
    float zero = 0.0f;
    setupHalfPipeCam(*(cChaseSetup*)((char*)&info));
    updateCamTarget(info);
    setupCamDirection(info);
    cLookAtChaseAlgorithm_updateFollowDistance(((char*)this), (char*)(&info), 193.19983f, zero, 76.68663f,
            zero, 1.7668397f,
                  0.92397803f, 0.907415f);
    updateDropWithSpeed(&info, zero, 1.2432045f, zero, zero, 0.97839177f);
    this->updateFOVWithSpeed(info, zero, 0.9927758f, 1.0f, 0.95f);
    updateCamTargetLate(info, 0.72122616f, 0.0108226f, 0.22186217f, 0.54256654f, 0.9241908f);
    updateSlowSpeedCam(info, 15.0f, 1.5f, 1.5f);
    this->updateLateralShift(info, 0.13458502f, 1.766399f);

    t4Vector look = Vec4Sub(*(&CamTargetPos), *(&Position));
    float len = Vec4Length(look);
    Vec4ScaleInPlace(look, (len + 294.93588f) / len);
    t4Vector pos = Vec4Add(*(&Position), look);
    t4Vector off = Vec4Sub(Target->getPosition(), pos);
    float alongLook = Vec4Dot(off, look) / Vec4Dot(look, look);
    t4Vector np = Vec4Add(Vec4Scale(look, alongLook), pos);
    *(&CamTargetPos) = np;
    *(&Position) = pos;
}
#endif

//100%
INCLUDE_ASM("camera/race/lazychasealgo", cLookBackChaseAlgorithm_snap);
#ifdef SKIP_ASM
/**
 * Snaps the look-back chase camera when @p id is the followed rider's subject id.
 *
 * Compares @p id with slot 7 of the rider's +0x6C0 interface (Target->Rider). On a match runs the look-at chase snap,
 * setupInitialCamDir(559.744, 300) and the algorithm's update (vtable slot 5).
 *
 * @param id  the subject id to snap to (On Tour subjectID); other ids are ignored
 */
void cLookBackChaseAlgorithm::snap(int id)
{
    cRider* rider = Target->Rider;
    if (id == rider->getAIIndex()) {
        cLookAtChaseAlgorithm::snap(id);
        setupInitialCamDir(559.744f, 300.0f);
        update();
    }
}
#endif

//100%
INCLUDE_ASM("camera/race/lazychasealgo", cMidRightChaseAlgorithm_cMidRightChaseAlgorithm);
#ifdef SKIP_ASM
/**
 * Constructs the mid-right chase camera algorithm on top of the look-at chase one: AlgorithmType
 * CAMERA_ALGORITHM_CHASE_MID_RIGHT (9).
 */
cMidRightChaseAlgorithm::cMidRightChaseAlgorithm()
{
    AlgorithmType = CAMERA_ALGORITHM_CHASE_MID_RIGHT;
}
#endif


//100%
INCLUDE_ASM("camera/race/lazychasealgo", _$_23cMidRightChaseAlgorithm);
#ifdef SKIP_ASM
/**
 * Destroys a mid-right chase camera algorithm; the look-at chase part destroys the rest and frees it when asked.
 */
cMidRightChaseAlgorithm::~cMidRightChaseAlgorithm()
{
}
#endif

//100%
INCLUDE_ASM("camera/race/lazychasealgo", cMidRightChaseAlgorithm_getRestDrop);
#ifdef SKIP_ASM
/**
 * Returns the mid-right chase camera's rest drop (vtable slot 13, On Tour getRestDrop): 61.688.
 *
 * @return 61.688
 */
float cMidRightChaseAlgorithm::getRestDrop()
{
    return 61.68796f;
}
#endif

//100%
INCLUDE_ASM("camera/race/lazychasealgo", cMidRightChaseAlgorithm_getRaceCamFinalPhaseData);
#ifdef SKIP_ASM
/**
 * Fills the race-camera final-phase data for the mid-right chase camera, turning pitch blending on.
 *
 * PitchBlendingMaxAngleUp 16.14 and MaxAngleDown 6.65 (degrees), SmoothnessUp 0.926 and SmoothnessDown 0.843,
 * DoPitchBlending (+0x10) 1.
 *
 * @param out  the cRaceCamFinalPhaseData to fill (On Tour data_outArg)
 */
void cMidRightChaseAlgorithm::getRaceCamFinalPhaseData(cRaceCamFinalPhaseData* out)
{
    out->PitchBlendingMaxAngleDown = 6.6548877f;
    out->PitchBlendingMaxAngleUp = 16.140757f;
    out->PitchBlendingSmoothnessDown = 0.84256876f;
    out->PitchBlendingSmoothnessUp = 0.9264263f;
    out->DoPitchBlending = 1;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("camera/race/lazychasealgo", cMidRightChaseAlgorithm_update);
#ifdef SKIP_ASM
// PORT: cLookAtChaseAlgorithm_updateHandplant is defined with 7 float parameters; this caller passes 8.
void cLookAtChaseAlgorithm_updateHandplant_8(char* self, char* trig, float a, float b, float c, float d, float e, float f, float g,
                     float h) __asm__("cLookAtChaseAlgorithm_updateHandplant");

/**
 * Runs one frame of the mid-right chase camera: the full look-at chase pipeline with the rider shifted off centre.
 *
 * Runs setupChaseData (cLookAtChaseAlgorithm_setupChaseData), setupHandplantBlend, setupHalfPipeCam, updateCamTarget, setupCamDirection,
 * updateFollowDistance (555.1 stopped, boost 307.1), updateDropWithSpeed, updateFOVWithSpeed (0.857 * pi/4),
 * updateHandplant, updateCamTargetLate, updateAirCam, updateHalfPipeCam (1.53 s), updateRailCam (rise 200.3),
 * updateViewCam (600, 300, 100), updateSlowSpeedCam (15 km/h) and updateLateralShift (-0.294, 0.652).
 * cMidLeftChaseAlgorithm_update is the same with a +0.294 shift.
 */
void cMidRightChaseAlgorithm::update()
{
    cChaseSetup info;
    setupChaseData(info, 0.27136135f, 0.9f, 0.29420722f, 0.851393f, 0.85f, 0.97f, 0.1f, 0.6f);
    float zero = 0.0f;
    float k = 0.98f;
    setupHandplantBlend(info);
    setupHalfPipeCam(*(cChaseSetup*)((char*)&info));
    updateCamTarget(info);
    setupCamDirection(info);
    cLookAtChaseAlgorithm_updateFollowDistance(((char*)this), (char*)(&info), 555.0844f, 11.549837f,
            76.68663f, 307.05496f,
                  1.7668397f, 0.92397803f, 0.907415f);
    updateDropWithSpeed(&info, 12.331472f, 84.090965f, 38.643223f, 93.62935f, 0.97839177f);
    this->updateFOVWithSpeed(info, zero, 0.85670286f, 1.0f, 0.95f);
    cLookAtChaseAlgorithm_updateHandplant_8(((char*)this), (char*)&info, 348.6411f, 66.33822f,
            162.29973f, 2.0036807f,
                    zero, k, 0.96f, 0.45526078f);
    updateCamTargetLate(info, -8.730511f, 64.151985f, 58.114906f, 5.9314246f, 0.9241908f);
    this->updateAirCam(info, 1.8786271f, 2.494721f, 0.34134337f, 0.86729145f);
    this->updateHalfPipeCam(info, 1.5269116f);
    updateRailCam(info, 200.33115f, 0.9706982f);
    updateViewCam(info, 600.0f, 300.0f, 100.0f, k);
    updateSlowSpeedCam(info, 15.0f, 1.5f, 1.5f);
    this->updateLateralShift(info, -0.29444468f, 0.65218884f);
}
#endif

//100%
INCLUDE_ASM("camera/race/lazychasealgo", cMidRightChaseAlgorithm_snap);
#ifdef SKIP_ASM
/**
 * Snaps the mid-right chase camera when @p id is the followed rider's subject id.
 *
 * Compares @p id with slot 7 of the rider's +0x6C0 interface (Target->Rider). On a match runs the look-at chase snap,
 * setupInitialCamDir(559.744, 300) and the algorithm's update (vtable slot 5).
 *
 * @param id  the subject id to snap to (On Tour subjectID); other ids are ignored
 */
void cMidRightChaseAlgorithm::snap(int id)
{
    cRider* rider = Target->Rider;
    if (id == rider->getAIIndex()) {
        cLookAtChaseAlgorithm::snap(id);
        setupInitialCamDir(559.744f, 300.0f);
        update();
    }
}
#endif

//100%
INCLUDE_ASM("camera/race/lazychasealgo", cMidLeftChaseAlgorithm_cMidLeftChaseAlgorithm);
#ifdef SKIP_ASM
/**
 * Constructs the mid-left chase camera algorithm on top of the look-at chase one: AlgorithmType
 * CAMERA_ALGORITHM_CHASE_MID_RIGHT (9: the mid-right camera's type; On Tour's CHASE_MID_LEFT is 10, so retail tags both
 * mid cameras alike).
 */
cMidLeftChaseAlgorithm::cMidLeftChaseAlgorithm()
{
    AlgorithmType = CAMERA_ALGORITHM_CHASE_MID_RIGHT;
}
#endif


//100%
INCLUDE_ASM("camera/race/lazychasealgo", _$_22cMidLeftChaseAlgorithm);
#ifdef SKIP_ASM
/**
 * Destroys a mid-left chase camera algorithm; the look-at chase part destroys the rest and frees it when asked.
 */
cMidLeftChaseAlgorithm::~cMidLeftChaseAlgorithm()
{
}
#endif

//100%
INCLUDE_ASM("camera/race/lazychasealgo", cMidLeftChaseAlgorithm_getRestDrop);
#ifdef SKIP_ASM
/**
 * Returns the mid-left chase camera's rest drop (vtable slot 13, On Tour getRestDrop): 61.688.
 *
 * @return 61.688
 */
float cMidLeftChaseAlgorithm::getRestDrop()
{
    return 61.68796f;
}
#endif

//100%
INCLUDE_ASM("camera/race/lazychasealgo", cMidLeftChaseAlgorithm_getRaceCamFinalPhaseData);
#ifdef SKIP_ASM
/**
 * Fills the race-camera final-phase data for the mid-left chase camera, turning pitch blending on.
 *
 * PitchBlendingMaxAngleUp 16.14 and MaxAngleDown 6.65 (degrees), SmoothnessUp 0.926 and SmoothnessDown 0.843,
 * DoPitchBlending (+0x10) 1.
 *
 * @param out  the cRaceCamFinalPhaseData to fill (On Tour data_outArg)
 */
void cMidLeftChaseAlgorithm::getRaceCamFinalPhaseData(cRaceCamFinalPhaseData* out)
{
    out->PitchBlendingMaxAngleDown = 6.6548877f;
    out->PitchBlendingMaxAngleUp = 16.140757f;
    out->PitchBlendingSmoothnessDown = 0.84256876f;
    out->PitchBlendingSmoothnessUp = 0.9264263f;
    out->DoPitchBlending = 1;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("camera/race/lazychasealgo", cMidLeftChaseAlgorithm_update);
#ifdef SKIP_ASM
/**
 * Runs one frame of the mid-left chase camera: the full look-at chase pipeline with the rider shifted off centre.
 *
 * The same calls and constants as cMidRightChaseAlgorithm_update (setupChaseData, the setup steps, follow distance
 * 555.1, drop, FOV 0.857 * pi/4, handplant, late target, air, half-pipe, rail, view and slow-speed cams), except that
 * updateLateralShift gets +0.294 instead of -0.294, putting the eye on the other side.
 */
void cMidLeftChaseAlgorithm::update()
{
    cChaseSetup info;
    setupChaseData(info, 0.27136135f, 0.9f, 0.29420722f, 0.851393f, 0.85f, 0.97f, 0.1f, 0.6f);
    float zero = 0.0f;
    float k = 0.98f;
    setupHandplantBlend(info);
    setupHalfPipeCam(*(cChaseSetup*)((char*)&info));
    updateCamTarget(info);
    setupCamDirection(info);
    cLookAtChaseAlgorithm_updateFollowDistance(((char*)this), (char*)(&info), 555.0844f, 11.549837f,
            76.68663f, 307.05496f,
                  1.7668397f, 0.92397803f, 0.907415f);
    updateDropWithSpeed(&info, 12.331472f, 84.090965f, 38.643223f, 93.62935f, 0.97839177f);
    this->updateFOVWithSpeed(info, zero, 0.85670286f, 1.0f, 0.95f);
    cLookAtChaseAlgorithm_updateHandplant_8(((char*)this), (char*)&info, 348.6411f, 66.33822f,
            162.29973f, 2.0036807f,
                    zero, k, 0.96f, 0.45526078f);
    updateCamTargetLate(info, -8.730511f, 64.151985f, 58.114906f, 5.9314246f, 0.9241908f);
    this->updateAirCam(info, 1.8786271f, 2.494721f, 0.34134337f, 0.86729145f);
    this->updateHalfPipeCam(info, 1.5269116f);
    updateRailCam(info, 200.33115f, 0.9706982f);
    updateViewCam(info, 600.0f, 300.0f, 100.0f, k);
    updateSlowSpeedCam(info, 15.0f, 1.5f, 1.5f);
    this->updateLateralShift(info, 0.29444468f, 0.65218884f);
}
#endif

//100%
INCLUDE_ASM("camera/race/lazychasealgo", cMidLeftChaseAlgorithm_snap);
#ifdef SKIP_ASM
/**
 * Snaps the mid-left chase camera when @p id is the followed rider's subject id.
 *
 * Compares @p id with slot 7 of the rider's +0x6C0 interface (Target->Rider). On a match runs the look-at chase snap,
 * setupInitialCamDir(559.744, 300) and the algorithm's update (vtable slot 5).
 *
 * @param id  the subject id to snap to (On Tour subjectID); other ids are ignored
 */
void cMidLeftChaseAlgorithm::snap(int id)
{
    cRider* rider = Target->Rider;
    if (id == rider->getAIIndex()) {
        cLookAtChaseAlgorithm::snap(id);
        setupInitialCamDir(559.744f, 300.0f);
        update();
    }
}
#endif
