#include "common.h"
#include "vtable.h"
#include "worldpainter/worldpainterquery.h"
#include "ai/rider.h"
#include "camera/cameraalgorithms.h"
#include "camera/script/scriptcontroller.h"
#include "camera/trigger/cameratriggeractions.h"
#include "camera/trigger/cameratriggervolumes.h"
#include "camera/script/scriptalgorithms.h"
#include "fe/debugfe.h"
#include "camera/trigger/triggeralgorithms.h"
#include "camera/camera.h"
#include "camera/race/allspinchasealgo.h"
#include "camera/race/directionchasealgo.h"
#include "render/ps2graphicsman.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "ai/ai.h"
#include "ai/riderhandler.h"
#include "be/beintnewrace.h"
#include "util/cfm_sav.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "camera/trigger/cameratriggerfactory.h"
#include "fe/ovstate.h"

//100%
INCLUDE_ASM("camera/race/directionchasealgo", cDEFAULT_2ChaseAlgorithm_cDEFAULT_2ChaseAlgorithm);
#ifdef SKIP_ASM
/**
 * Constructs the DEFAULT_2 chase camera algorithm (the near chase camera) on top of the look-at chase one:
 * AlgorithmType CAMERA_ALGORITHM_CHASE_DEFAULT_2 (0x3C).
 */
cDEFAULT_2ChaseAlgorithm::cDEFAULT_2ChaseAlgorithm()
{
    AlgorithmType = CAMERA_ALGORITHM_CHASE_DEFAULT_2;
}
#endif

//100%
INCLUDE_ASM("camera/race/directionchasealgo", _$_24cDEFAULT_2ChaseAlgorithm);
#ifdef SKIP_ASM
/**
 * Destroys a DEFAULT_2 chase camera algorithm; the look-at chase part destroys the rest and frees it when asked.
 */
cDEFAULT_2ChaseAlgorithm::~cDEFAULT_2ChaseAlgorithm()
{
}
#endif

//100%
INCLUDE_ASM("camera/race/directionchasealgo", cDEFAULT_2ChaseAlgorithm_getRestDrop);
#ifdef SKIP_ASM
/**
 * Returns the DEFAULT_2 chase camera's rest drop (vtable slot 13, On Tour getRestDrop): 61.688.
 *
 * @return 61.688
 */
float cDEFAULT_2ChaseAlgorithm::getRestDrop()
{
    return 61.68796f;
}
#endif

//100%
INCLUDE_ASM("camera/race/directionchasealgo", cDEFAULT_2ChaseAlgorithm_getRaceCamFinalPhaseData);
#ifdef SKIP_ASM
/**
 * Fills the race-camera final-phase data for the DEFAULT_2 chase camera, turning pitch blending on.
 *
 * PitchBlendingMaxAngleUp 16.14 and MaxAngleDown 6.65 (degrees), SmoothnessUp 0.926 and SmoothnessDown 0.843,
 * DoPitchBlending (+0x10) 1.
 *
 * @param out  the cRaceCamFinalPhaseData to fill (On Tour data_outArg)
 */
void cDEFAULT_2ChaseAlgorithm::getRaceCamFinalPhaseData(cRaceCamFinalPhaseData* out)
{
    out->PitchBlendingMaxAngleDown = 6.6548877f;
    out->PitchBlendingMaxAngleUp = 16.140757f;
    out->PitchBlendingSmoothnessDown = 0.84256876f;
    out->PitchBlendingSmoothnessUp = 0.9264263f;
    out->DoPitchBlending = 1;
}
#endif

//100%
INCLUDE_ASM("camera/race/directionchasealgo", cDEFAULT_2ChaseAlgorithm_update);
#ifdef SKIP_ASM
// PORT: the camera.cpp definition takes 7 floats; this caller passes an 8th in $f19.
extern "C" void cLookAtChaseAlgorithm_updateHandplant(void* self, void* info, float a, float b, float c, float d, float e, float f,
                              float g, float h);


/**
 * Runs one frame of the DEFAULT_2 (near) chase camera through the full look-at chase pipeline.
 *
 * Runs setupChaseData (cLookAtChaseAlgorithm_setupChaseData), setupHandplantBlend, setupHalfPipeCam, updateCamTarget, setupCamDirection,
 * updateFollowDistance (222.8 stopped, 5.92 per speed, boost 5.25), updateDropWithSpeed, updateFOVWithSpeed (0.965 *
 * pi/4), updateHandplant, updateCamTargetLate (base height 57.0), updateAirCam, updateHalfPipeCam (1.53 s),
 * updateRailCam (rise 120.9), updateViewCam (600, 300, 100) and updateSlowSpeedCam (15 km/h, 1.5 s each way).
 */
void cDEFAULT_2ChaseAlgorithm::update()
{
    cChaseSetup info;
    setupChaseData(info, 0.27136135f, 0.9f, 0.29420722f, 0.851393f, 0.85f, 0.97f, 0.1f, 0.6f);
    setupHandplantBlend(info);
    setupHalfPipeCam(info);
    updateCamTarget(info);
    setupCamDirection(info);
    cLookAtChaseAlgorithm_updateFollowDistance(((char*)this), (char*)(&info), 222.84578f, 5.916395f,
            76.68663f, 5.25f,
                  1.7668397f, 0.92397803f, 0.907415f);
    updateDropWithSpeed(&info, 5.748742f, 27.034973f, 8.82035f, 7.998478f, 0.97839177f);
    updateFOVWithSpeed(info, 0.0f, 0.9651794f, 1.0f, 0.95f);
    cLookAtChaseAlgorithm_updateHandplant(((char*)this), &info, 348.6411f, 66.33822f,
            162.29973f, 2.0036807f, 0.0f,
                  0.98f, 0.96f, 0.45526078f);
    updateCamTargetLate(info, 57.041004f, 1.5521312f, 10.378138f, 10.066483f, 0.9241908f);
    updateAirCam(info, 1.840967f, 2.494721f, 0.09493582f, 0.854659f);
    updateHalfPipeCam(info, 1.5269116f);
    updateRailCam(info, 120.85977f, 0.9706982f);
    updateViewCam(info, 600.0f, 300.0f, 100.0f, 0.98f);
    updateSlowSpeedCam(info, 15.0f, 1.5f, 1.5f);
}
#endif

//100%
INCLUDE_ASM("camera/race/directionchasealgo", cDEFAULT_2ChaseAlgorithm_snap);
#ifdef SKIP_ASM
/**
 * Snaps the DEFAULT_2 chase camera when @p id is the followed rider's subject id.
 *
 * Compares @p id with the followed rider's AI index (Target->Rider->getAIIndex(), cBeing slot 7). On a match runs the
 * look-at chase snap, setupInitialCamDir(559.744, 300) and the algorithm's update (vtable slot 5).
 *
 * @param id  the subject id to snap to (On Tour subjectID); other ids are ignored
 */
void cDEFAULT_2ChaseAlgorithm::snap(int id)
{
    if (id == Target->Rider->getAIIndex()) {
        cLookAtChaseAlgorithm::snap(id);
        setupInitialCamDir(559.744f, 300.0f);
        update();
    }
}
#endif

//100%
INCLUDE_ASM("camera/race/directionchasealgo", cDEFAULT_3ChaseAlgorithm_cDEFAULT_3ChaseAlgorithm);
#ifdef SKIP_ASM
/**
 * Constructs the DEFAULT_3 chase camera algorithm (the default race camera; cCamera embeds one at +0xC0) on top of the
 * look-at chase one: AlgorithmType CAMERA_ALGORITHM_CHASE_DEFAULT_3 (0x3D).
 */
cDEFAULT_3ChaseAlgorithm::cDEFAULT_3ChaseAlgorithm()
{
    AlgorithmType = CAMERA_ALGORITHM_CHASE_DEFAULT_3;
}
#endif

//100%
INCLUDE_ASM("camera/race/directionchasealgo", _$_24cDEFAULT_3ChaseAlgorithm);
#ifdef SKIP_ASM
/**
 * Destroys a DEFAULT_3 chase camera algorithm; the look-at chase part destroys the rest and frees it when asked.
 */
cDEFAULT_3ChaseAlgorithm::~cDEFAULT_3ChaseAlgorithm()
{
}
#endif
#if !RETAIL_VTABLES
/**
 * Host build: retail's destructor under g++ 2.95's name, with its delete flag, for the C callers that name it.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cDEFAULT_3ChaseAlgorithm__cDEFAULT_3ChaseAlgorithm(cDEFAULT_3ChaseAlgorithm* self, int flags)
    __asm__("_$_24cDEFAULT_3ChaseAlgorithm");
extern "C" void cDEFAULT_3ChaseAlgorithm__cDEFAULT_3ChaseAlgorithm(cDEFAULT_3ChaseAlgorithm* self, int flags)
{
    self->cDEFAULT_3ChaseAlgorithm::~cDEFAULT_3ChaseAlgorithm();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif /* !RETAIL_VTABLES */

//100%
INCLUDE_ASM("camera/race/directionchasealgo", cDEFAULT_3ChaseAlgorithm_getRestDrop);
#ifdef SKIP_ASM
/**
 * Returns the DEFAULT_3 chase camera's rest drop (vtable slot 13, On Tour getRestDrop): 61.688.
 *
 * @return 61.688
 */
float cDEFAULT_3ChaseAlgorithm::getRestDrop()
{
    return 61.68796f;
}
#endif

//100%
INCLUDE_ASM("camera/race/directionchasealgo", cDEFAULT_3ChaseAlgorithm_getRaceCamFinalPhaseData);
#ifdef SKIP_ASM
/**
 * Fills the race-camera final-phase data for the DEFAULT_3 chase camera, turning pitch blending on.
 *
 * PitchBlendingMaxAngleUp 16.14 and MaxAngleDown 6.65 (degrees), SmoothnessUp 0.926 and SmoothnessDown 0.843,
 * DoPitchBlending (+0x10) 1.
 *
 * @param out  the cRaceCamFinalPhaseData to fill (On Tour data_outArg)
 */
void cDEFAULT_3ChaseAlgorithm::getRaceCamFinalPhaseData(cRaceCamFinalPhaseData* out)
{
    out->PitchBlendingMaxAngleDown = 6.6548877f;
    out->PitchBlendingMaxAngleUp = 16.140757f;
    out->PitchBlendingSmoothnessDown = 0.84256876f;
    out->PitchBlendingSmoothnessUp = 0.9264263f;
    out->DoPitchBlending = 1;
}
#endif

//100%
INCLUDE_ASM("camera/race/directionchasealgo", cDEFAULT_3ChaseAlgorithm_update);
#ifdef SKIP_ASM
// PORT: the camera.cpp definition takes 7 floats; this caller passes an 8th in $f19.


/**
 * Runs one frame of the DEFAULT_3 (default) chase camera through the full look-at chase pipeline.
 *
 * The same steps as cDEFAULT_2ChaseAlgorithm_update with its own tuning: updateFollowDistance (300.9 stopped, 11.55
 * per speed, boost 10.76), updateFOVWithSpeed (0.960 * pi/4), updateCamTargetLate (base height 31.1), updateAirCam
 * (amplitude 0.136) and updateRailCam (rise 146.4).
 */
void cDEFAULT_3ChaseAlgorithm::update()
{
    cChaseSetup info;
    setupChaseData(info, 0.27136135f, 0.9f, 0.29420722f, 0.851393f, 0.85f, 0.97f, 0.1f, 0.6f);
    setupHandplantBlend(info);
    setupHalfPipeCam(info);
    updateCamTarget(info);
    setupCamDirection(info);
    cLookAtChaseAlgorithm_updateFollowDistance(((char*)this), (char*)(&info), 300.92493f, 11.549837f,
            76.68663f, 10.755208f,
                  1.7668397f, 0.92397803f, 0.907415f);
    updateDropWithSpeed(&info, 11.678784f, 31.225603f, 11.392387f, 9.33469f, 0.97839177f);
    updateFOVWithSpeed(info, 0.0f, 0.9599078f, 1.0f, 0.95f);
    cLookAtChaseAlgorithm_updateHandplant(((char*)this), &info, 348.6411f, 66.33822f,
            162.29973f, 2.0036807f, 0.0f,
                  0.98f, 0.96f, 0.45526078f);
    updateCamTargetLate(info, 31.102573f, 0.37469128f, 12.332657f, 10.589058f, 0.9241908f);
    updateAirCam(info, 1.8110173f, 2.494721f, 0.1364145f, 0.8536683f);
    updateHalfPipeCam(info, 1.5269116f);
    updateRailCam(info, 146.389f, 0.9706982f);
    updateViewCam(info, 600.0f, 300.0f, 100.0f, 0.98f);
    updateSlowSpeedCam(info, 15.0f, 1.5f, 1.5f);
}
#endif

//100%
INCLUDE_ASM("camera/race/directionchasealgo", cDEFAULT_3ChaseAlgorithm_snap);
#ifdef SKIP_ASM
/**
 * Snaps the DEFAULT_3 chase camera when @p id is the followed rider's subject id.
 *
 * Compares @p id with the followed rider's AI index (Target->Rider->getAIIndex(), cBeing slot 7). On a match runs the
 * look-at chase snap, setupInitialCamDir(559.744, 300) and the algorithm's update (vtable slot 5).
 *
 * @param id  the subject id to snap to (On Tour subjectID); other ids are ignored
 */
void cDEFAULT_3ChaseAlgorithm::snap(int id)
{
    if (id == Target->Rider->getAIIndex()) {
        cLookAtChaseAlgorithm::snap(id);
        setupInitialCamDir(559.744f, 300.0f);
        update();
    }
}
#endif

//100%
INCLUDE_ASM("camera/race/directionchasealgo", cDEFAULT_4ChaseAlgorithm_cDEFAULT_4ChaseAlgorithm);
#ifdef SKIP_ASM
/**
 * Constructs the DEFAULT_4 chase camera algorithm (the far chase camera) on top of the look-at chase one: AlgorithmType
 * CAMERA_ALGORITHM_CHASE_DEFAULT_4 (0x3E).
 */
cDEFAULT_4ChaseAlgorithm::cDEFAULT_4ChaseAlgorithm()
{
    AlgorithmType = CAMERA_ALGORITHM_CHASE_DEFAULT_4;
}
#endif

//100%
INCLUDE_ASM("camera/race/directionchasealgo", _$_24cDEFAULT_4ChaseAlgorithm);
#ifdef SKIP_ASM
/**
 * Destroys a DEFAULT_4 chase camera algorithm; the look-at chase part destroys the rest and frees it when asked.
 */
cDEFAULT_4ChaseAlgorithm::~cDEFAULT_4ChaseAlgorithm()
{
}
#endif

//100%
INCLUDE_ASM("camera/race/directionchasealgo", cDEFAULT_4ChaseAlgorithm_getRestDrop);
#ifdef SKIP_ASM
/**
 * Returns the DEFAULT_4 chase camera's rest drop (vtable slot 13, On Tour getRestDrop): 61.688.
 *
 * @return 61.688
 */
float cDEFAULT_4ChaseAlgorithm::getRestDrop()
{
    return 61.68796f;
}
#endif

//100%
INCLUDE_ASM("camera/race/directionchasealgo", cDEFAULT_4ChaseAlgorithm_getRaceCamFinalPhaseData);
#ifdef SKIP_ASM
/**
 * Fills the race-camera final-phase data for the DEFAULT_4 chase camera, turning pitch blending on.
 *
 * PitchBlendingMaxAngleUp 16.14 and MaxAngleDown 6.65 (degrees), SmoothnessUp 0.926 and SmoothnessDown 0.843,
 * DoPitchBlending (+0x10) 1.
 *
 * @param out  the cRaceCamFinalPhaseData to fill (On Tour data_outArg)
 */
void cDEFAULT_4ChaseAlgorithm::getRaceCamFinalPhaseData(cRaceCamFinalPhaseData* out)
{
    out->PitchBlendingMaxAngleDown = 6.6548877f;
    out->PitchBlendingMaxAngleUp = 16.140757f;
    out->PitchBlendingSmoothnessDown = 0.84256876f;
    out->PitchBlendingSmoothnessUp = 0.9264263f;
    out->DoPitchBlending = 1;
}
#endif

//100%
INCLUDE_ASM("camera/race/directionchasealgo", cDEFAULT_4ChaseAlgorithm_update);
#ifdef SKIP_ASM
// PORT: the camera.cpp definition takes 7 floats; this caller passes an 8th in $f19.


/**
 * Runs one frame of the DEFAULT_4 (far) chase camera through the full look-at chase pipeline.
 *
 * The same steps as cDEFAULT_2ChaseAlgorithm_update with its own tuning: updateFollowDistance (505.8 stopped, 11.55
 * per speed, boost 11.38), updateDropWithSpeed (rise 98.8), updateFOVWithSpeed (0.965 * pi/4), updateCamTargetLate
 * (base height 50.0), updateAirCam (amplitude 0.102) and updateRailCam (rise 167.9).
 */
void cDEFAULT_4ChaseAlgorithm::update()
{
    cChaseSetup info;
    setupChaseData(info, 0.27136135f, 0.9f, 0.29420722f, 0.851393f, 0.85f, 0.97f, 0.1f, 0.6f);
    setupHandplantBlend(info);
    setupHalfPipeCam(info);
    updateCamTarget(info);
    setupCamDirection(info);
    cLookAtChaseAlgorithm_updateFollowDistance(((char*)this), (char*)(&info), 505.79816f, 11.549837f,
            76.68663f, 11.381945f,
                  1.7668397f, 0.92397803f, 0.907415f);
    updateDropWithSpeed(&info, 13.021197f, 98.84776f, 12.293619f, 13.058301f, 0.97839177f);
    updateFOVWithSpeed(info, 0.0f, 0.965348f, 1.0f, 0.95f);
    cLookAtChaseAlgorithm_updateHandplant(((char*)this), &info, 348.6411f, 66.33822f,
            162.29973f, 2.0036807f, 0.0f,
                  0.98f, 0.96f, 0.45526078f);
    updateCamTargetLate(info, 50.02703f, 2.5781052f, 13.977444f, 10.748768f, 0.9241908f);
    updateAirCam(info, 1.8786271f, 2.494721f, 0.10213389f, 0.85999113f);
    updateHalfPipeCam(info, 1.5269116f);
    updateRailCam(info, 167.94658f, 0.9706982f);
    updateViewCam(info, 600.0f, 300.0f, 100.0f, 0.98f);
    updateSlowSpeedCam(info, 15.0f, 1.5f, 1.5f);
}
#endif

//100%
INCLUDE_ASM("camera/race/directionchasealgo", cDEFAULT_4ChaseAlgorithm_snap);
#ifdef SKIP_ASM
/**
 * Snaps the DEFAULT_4 chase camera when @p id is the followed rider's subject id.
 *
 * Compares @p id with the followed rider's AI index (Target->Rider->getAIIndex(), cBeing slot 7). On a match runs the
 * look-at chase snap, setupInitialCamDir(559.744, 300) and the algorithm's update (vtable slot 5).
 *
 * @param id  the subject id to snap to (On Tour subjectID); other ids are ignored
 */
void cDEFAULT_4ChaseAlgorithm::snap(int id)
{
    if (id == Target->Rider->getAIIndex()) {
        cLookAtChaseAlgorithm::snap(id);
        setupInitialCamDir(559.744f, 300.0f);
        update();
    }
}
#endif

//100%
INCLUDE_ASM("camera/race/directionchasealgo", cDirectionChaseAlgorithm_update);
#ifdef SKIP_ASM
/**
 * Runs one frame of a direction chase camera: a chase pose whose eye always looks along one compass heading.
 *
 * Runs setupChaseData (cLookAtChaseAlgorithm_setupChaseData), setupHandplantBlend, setupHalfPipeCam, updateCamTarget, setupCamDirection,
 * updateFollowDistance (356.4, no speed or boost terms), updateDropWithSpeed (only a constant 168.6 drop),
 * updateFOVWithSpeed (0.971 * pi/4), updateCamTargetLate, updateAirCam, updateHalfPipeCam (1.53 s) and updateRailCam
 * (rise 0), then updateRotation with Angle to put the eye on the fixed heading. There is no handplant, view or
 * slow-speed step.
 */
void cDirectionChaseAlgorithm::update()
{
    cChaseSetup info;
    setupChaseData(info, 0.27136135f, 0.9f, 0.29420722f, 0.851393f, 0.85f, 0.97f, 0.1f, 0.6f);
    setupHandplantBlend(info);
    setupHalfPipeCam(info);
    updateCamTarget(info);
    setupCamDirection(info);
    cLookAtChaseAlgorithm_updateFollowDistance(((char*)this), (char*)(&info), 356.42517f, 0.0f, 76.68663f,
            0.0f, 1.6834967f,
                  0.92397803f, 0.907415f);
    updateDropWithSpeed(&info, 0.0f, -168.60406f, 0.0f, 0.0f, 0.97839177f);
    updateFOVWithSpeed(info, 0.0f, 0.970975f, 1.0f, 0.95f);
    updateCamTargetLate(info, -0.24752352f, 0.00860355f, 0.12915412f, 0.22476253f, 0.9241908f);
    updateAirCam(info, 1.8786271f, 2.494721f, 0.19890091f, 0.86729145f);
    updateHalfPipeCam(info, 1.5269116f);
    updateRailCam(info, 0.0f, 0.9706982f);
    updateRotation(Angle);
}
#endif

//100%
INCLUDE_ASM("camera/race/directionchasealgo", cDirectionChaseAlgorithm_cDirectionChaseAlgorithm);
#ifdef SKIP_ASM
/**
 * Constructs a direction chase camera for compass direction @p n on top of the look-at chase one: AlgorithmType
 * CAMERA_ALGORITHM_CHASE_DIRECTION_N + n and Angle = n * pi/4.
 *
 * @param n  the direction index 0..7: N, NW, W, SW, S, SE, E, NE by On Tour's enum (On Tour eCamDirection dir)
 */
cDirectionChaseAlgorithm::cDirectionChaseAlgorithm(int n)
{
    AlgorithmType = n + CAMERA_ALGORITHM_CHASE_DIRECTION_N;
    Angle = (float)n * 0.7853982f;
}
#endif

//100%
INCLUDE_ASM("camera/race/directionchasealgo", _$_24cDirectionChaseAlgorithm);
#ifdef SKIP_ASM
/**
 * Destroys a direction chase camera algorithm; the look-at chase part destroys the rest and frees it when asked.
 */
cDirectionChaseAlgorithm::~cDirectionChaseAlgorithm()
{
}
#endif

//100%
INCLUDE_ASM("camera/race/directionchasealgo", cDirectionChaseAlgorithm_getRestDrop__FPv);
#ifdef SKIP_ASM
/**
 * Returns the direction chase camera's rest drop (vtable slot 13, On Tour getRestDrop): always 0.
 *
 * @return 0
 */
float cDirectionChaseAlgorithm::getRestDrop()
{
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("camera/race/directionchasealgo", cDirectionChaseAlgorithm_getRaceCamFinalPhaseData);
#ifdef SKIP_ASM
/**
 * Fills the race-camera final-phase data for the direction chase camera, turning pitch blending on.
 *
 * PitchBlendingMaxAngleUp 16.14 and MaxAngleDown 6.65 (degrees), SmoothnessUp 0.926 and SmoothnessDown 0.843,
 * DoPitchBlending (+0x10) 1.
 *
 * @param out  the cRaceCamFinalPhaseData to fill (On Tour data_outArg)
 */
void cDirectionChaseAlgorithm::getRaceCamFinalPhaseData(cRaceCamFinalPhaseData* out)
{
    out->PitchBlendingMaxAngleDown = 6.6548877f;
    out->PitchBlendingMaxAngleUp = 16.140757f;
    out->PitchBlendingSmoothnessDown = 0.84256876f;
    out->PitchBlendingSmoothnessUp = 0.9264263f;
    out->DoPitchBlending = 1;
}
#endif

//100%
INCLUDE_ASM("camera/race/directionchasealgo", cDirectionChaseAlgorithm_snap);
#ifdef SKIP_ASM
/**
 * Snaps the direction chase camera when @p id is the followed rider's subject id.
 *
 * Compares @p id with the followed rider's AI index (Target->Rider->getAIIndex(), cBeing slot 7). On a match runs the
 * look-at chase snap, setupInitialCamDir(559.744, 300) and the algorithm's update (vtable slot 5).
 *
 * @param id  the subject id to snap to (On Tour subjectID); other ids are ignored
 */
void cDirectionChaseAlgorithm::snap(int id)
{
    if (id == Target->Rider->getAIIndex()) {
        cLookAtChaseAlgorithm::snap(id);
        setupInitialCamDir(559.744f, 300.0f);
        update();
    }
}
#endif

//100%
INCLUDE_ASM("camera/race/directionchasealgo", func_00177610);
#ifdef SKIP_ASM
/**
 * Returns its first argument and ignores the rest (variadic).
 *
 * The body only spills the other argument registers. Nothing in the ELF calls it or stores its address; the unit has
 * one such stub, like func_00174808 in the camera trigger unit, placed just before its static initializer
 * (func_00177650).
 *
 * @return the first argument
 */
extern "C" void* func_00177610(void* self, ...)
{
    return self;
}
#endif

//100%
INCLUDE_ASM("camera/race/directionchasealgo", func_00177650);
#ifdef SKIP_ASM
CFM_SAV_DECLARE(chasecameras)


/**
 * Runs the static constructors of this unit's globals (g++'s static initialization; there is nothing to destroy).
 *
 * Only priority 0xFFFF with @p initialize set does anything: it constructs the 56 four-float constants
 * cfm_sav_* (the colour and blend vectors every unit of this kind sets up; nothing else in the ELF reads
 * these copies). func_00177E30 calls it with (1, 0xFFFF).
 *
 * @param initialize  1 to construct; 0 does nothing
 * @param priority  the init priority; only 0xFFFF is handled
 */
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
/**
 * Does nothing; nothing calls it or stores its address.
 */
extern "C" void func_00177E28(void) {

}
#endif

//99.38%
INCLUDE_ASM("camera/race/directionchasealgo", func_00177E30__FPv);
#ifdef SKIP_ASM
/**
 * Runs this unit's static constructors: calls func_00177650 with (1, 0xFFFF).
 *
 * Listed in the global constructor table (word at 0x0043CE4C).
 */
void func_00177E30(void* self)
{
    func_00177650(1, 0xffff);
}
#endif
