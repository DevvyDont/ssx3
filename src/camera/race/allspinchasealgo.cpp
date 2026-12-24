#include "common.h"
#include "eefpu.h"
#include "vu0.h"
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
#include "main/game.h"
#include "main/ssxapp.h"
#include "ai/ai.h"
#include "ai/riderhandler.h"
#include "be/beintnewrace.h"
#include "placementnew.h"
#include "util/cfm_sav.h"
#include "bx/mathconst.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "bx/ps2main.h"
#include "camera/trigger/cameratriggerfactory.h"
#include "fe/ovstate.h"
#include "bx/math3d.h"

//100%
INCLUDE_ASM("camera/race/allspinchasealgo", cSPOKEChaseAlgorithm_cSPOKEChaseAlgorithm);
#ifdef SKIP_ASM
/**
 * Constructs the SPOKE chase camera algorithm on top of the look-at chase one: AlgorithmType
 * CAMERA_ALGORITHM_CHASE_SPOKE (0x42); LastLookDir is left for snap to set.
 */
cSPOKEChaseAlgorithm::cSPOKEChaseAlgorithm()
{
    AlgorithmType = CAMERA_ALGORITHM_CHASE_SPOKE;
}
#endif

//100%
INCLUDE_ASM("camera/race/allspinchasealgo", _$_20cSPOKEChaseAlgorithm);
#ifdef SKIP_ASM
/**
 * Destroys a SPOKE chase camera algorithm; the look-at chase part destroys the rest and frees it when asked.
 */
cSPOKEChaseAlgorithm::~cSPOKEChaseAlgorithm()
{
}
#endif

//100%
INCLUDE_ASM("camera/race/allspinchasealgo", cSPOKEChaseAlgorithm_getRestDrop);
#ifdef SKIP_ASM
/**
 * Returns the SPOKE chase camera's rest drop (vtable slot 13, On Tour getRestDrop): 61.688.
 *
 * @return 61.688
 */
float cSPOKEChaseAlgorithm::getRestDrop()
{
    return 61.68796f;
}
#endif

//100%
INCLUDE_ASM("camera/race/allspinchasealgo", cSPOKEChaseAlgorithm_getRaceCamFinalPhaseData);
#ifdef SKIP_ASM
/**
 * Fills the race-camera final-phase data for the SPOKE chase camera, turning pitch blending on.
 *
 * PitchBlendingMaxAngleUp 16.14 and MaxAngleDown 6.65 (degrees), SmoothnessUp 0.926 and SmoothnessDown 0.843,
 * DoPitchBlending (+0x10) 1.
 *
 * @param out  the cRaceCamFinalPhaseData to fill (On Tour data_outArg)
 */
void cSPOKEChaseAlgorithm::getRaceCamFinalPhaseData(cRaceCamFinalPhaseData* out)
{
    out->PitchBlendingMaxAngleDown = 6.6548877f;
    out->PitchBlendingMaxAngleUp = 16.140757f;
    out->PitchBlendingSmoothnessDown = 0.84256876f;
    out->PitchBlendingSmoothnessUp = 0.9264263f;
    out->DoPitchBlending = 1;
}
#endif

//100%
INCLUDE_ASM("camera/race/allspinchasealgo", cSPOKEChaseAlgorithm_getRiderPosition);
#ifdef SKIP_ASM
/**
 * Returns the point the SPOKE camera follows: 20 % of the rider's slot-5 vector and 80 % of the target position.
 *
 * Calls slot 5 of the rider's +0x6C0 interface (Target->Rider), which returns a vector pointer, and the target's
 * position (slot 1), and returns 0.2 * the first + 0.8 * the second.
 *
 * @return the blended rider position
 */
t4Vector cSPOKEChaseAlgorithm::getRiderPosition()
{
    t4Vector* riderPos = Target->Rider->getPosition();
    return Vec4Add(Vec4Scale(*riderPos, 0.19999999f),
                   Vec4Scale(Target->getPosition(), 0.8f));
}
#endif

//100%
INCLUDE_ASM("camera/race/allspinchasealgo", cSPOKEChaseAlgorithm_getDesiredPosition);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
#include "bx/math3d.h"

// g++ 2.95 vtable slot: this-pointer adjustment, index, function (F is the slot's function type;
// sVEntry<void> is a raw slot). Virtual calls in this unit go through these by hand.



// (prototype from their definition at line 4013)


// PORT: PS2-only VU0 inline asm (vector *= 1/len).
static inline void ctDivEq_7FC0(t4Vector& v, float len)
{
#if EE_INLINE_ASM
    int t;
    __asm__(
        "mfc1      %1, %3\n"
        "qmtc2.ni  %1, $vf3\n"
        "vdiv      Q, $vf0w, $vf3x\n"
        "lqc2      $vf4, %2\n"
        "vwaitq\n"
        "vmulq.xyzw $vf5, $vf4, Q\n"
        "sqc2      $vf5, %0\n"
        : "=m"(v), "=&r"(t)
        : "m"(v), "f"(len));
#else
    float inv = 1.0f / len;
    v.x *= inv;
    v.y *= inv;
    v.z *= inv;
    v.w *= inv;
#endif /* EE_INLINE_ASM */
}

/**
 * Returns where the SPOKE camera wants its eye: 250 units behind the rider along a slowly turning look direction, 30
 * up.
 *
 * The direction is @p in, or the target's handplant spline tangent (slot 10) while the rider's motion state
 * (cRider_getMotionState) is 5 (MS_Handplant); it is normalised, falling back to the target's front (slot 4) when shorter
 * than 0.01. LastLookDir = normalise(0.96 * LastLookDir + 0.04 * direction), or the direction itself when that sum is
 * under 0.02. The result is getRiderPosition + Z * 30 - LastLookDir * 250.
 *
 * @param in  the rider's velocity from the chase setup (On Tour vel)
 * @return the desired eye position
 */
t4Vector cSPOKEChaseAlgorithm::getDesiredPosition(const t4Vector& in)
{
    t4Vector dir;
    if (Target->Rider->getMotionState() == MS_Handplant)
        dir = Target->getHandplantSplineTangent();
    else
        dir = in;
    float len = Vec4Length(dir);
    if (len < 0.01f)
        dir = Target->getFront();
    else
        ctDivEq_7FC0(dir, len);
    t4Vector lookDir = Vec4Add(Vec4Scale(LastLookDir, 0.96f),
                               Vec4Scale(dir, 0.04000002f));
    len = Vec4Length(lookDir);
    if (len < 0.02f)
        lookDir = dir;
    else
        ctDivEq_7FC0(lookDir, len);
    LastLookDir = lookDir;
    t4Vector desiredPos = Vec4Sub(Vec4Add(getRiderPosition(),
                                          Vec4ScaleOffsettable(&t4vect_ZAxis, 30.0f)),
                                  Vec4Scale(lookDir, 250.0f));
    return desiredPos;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("camera/race/allspinchasealgo", cSPOKEChaseAlgorithm_update);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
#include "bx/math3d.h"


// The per-frame camera input record (0x70 bytes) that cLookAtChaseAlgorithm_setupChaseData_8208 (camera/camera) fills from the target.
struct sCamInfo {
    t4Vector f00;               // 0x00
    t4Vector pos;               // 0x10
    t4Vector dir;               // 0x20
    t4Vector out;               // 0x30
    int mode;                   // 0x40
    float speed;                // 0x44: length of dir
    char pad48[4];
    float f4C;                  // 0x4C
    float f50;                  // 0x50
    float f54;                  // 0x54
    int f58;                    // 0x58
    int f5C;                    // 0x5C
    int f60;                    // 0x60
    int f64;                    // 0x64
};




/**
 * Runs one frame of the SPOKE camera: eases the eye toward getDesiredPosition and aims 37 units above the followed
 * point.
 *
 * After setupChaseData (cLookAtChaseAlgorithm_setupChaseData) sets View to pi/4. The weight kept on the old eye falls from 0.988 at an eye
 * distance of 150 to 0 at 1500 (its square root while handplanting, motion state 5); Position = f * Position + (1 -
 * f) * getDesiredPosition(setup velocity), and CamTargetPos = getRiderPosition + Z * 37.
 */
void cSPOKEChaseAlgorithm::update()
{
    sCamInfo info;
    setupChaseData(*(cChaseSetup*)&info, 0.27136135f, 0.9f, 0.29420722f, 0.851393f, 0.85f, 0.97f, 0.1f, 0.6f);
    View = 0.7853982f;
    t4Vector scratchVec = Vec4Sub(CamTargetPos, Position);
    float len = Vec4Length(scratchVec);
    float distFrac;
    if (len >= 150.0f) {
        if (len <= 1500.0f) {
            distFrac = (len - 150.0f) / 1350.0f;
        } else {
            distFrac = 1.0f;
        }
    } else {
        distFrac = 0.0f;
    }
    float keepWeight = (1.0f - distFrac) * 0.988f;
    if (Target->Rider->getMotionState() == MS_Handplant) {
        keepWeight = SqrtF(keepWeight);
    }
    {
        t4Vector keptEye = Vec4Scale(Position, keepWeight);
        float newWeight = 1.0f - keepWeight;
        Vec4AddOutCopy(scratchVec, keptEye, Vec4Scale(getDesiredPosition(info.dir), newWeight));
        Position = scratchVec;
    }
    Vec4AddOutCopy(scratchVec, getRiderPosition(), Vec4ScaleOffsettable(&t4vect_ZAxis, 37.0f));
    CamTargetPos = scratchVec;
}
#endif

//100%
INCLUDE_ASM("camera/race/allspinchasealgo", cSPOKEChaseAlgorithm_snap);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
#include "bx/math3d.h"

// g++ 2.95 vtable slot: this-pointer adjustment, index, function (F is the slot's function type;
// sVEntry<void> is a raw slot). Virtual calls in this unit go through these by hand.





/**
 * Snaps the SPOKE chase camera straight to its subject when @p id is the AI index of the rider it follows.
 *
 * Takes the target's (+0x30) slot-4 vector into +0x390 and the desired position for its slot-3 vector
 * (cSPOKEChaseAlgorithm_getDesiredPosition, probably getDesiredPosition) into +0x40, and sets +0x20 to the rider position
 * (cSPOKEChaseAlgorithm_getRiderPosition) plus 37 along the Z axis (t4vect_ZAxis). Then runs the look-at chase snap (cLookAtChaseAlgorithm_snap),
 * setupInitialCamDir (cLookAtChaseAlgorithm_setupInitialCamDir, 559.744 and 300) and its virtual update (slot 5).
 *
 * @param id  the subject's AI index (On Tour subjectID); any other rider is ignored
 */
void cSPOKEChaseAlgorithm::snap(int id)
{
    cRider* rider = Target->Rider;
    if (id == rider->getAIIndex()) {
        cCameraTarget* subject = Target;
        LastLookDir = subject->getFront();
        subject = Target;
        Position = getDesiredPosition(subject->getVelocity());
        CamTargetPos = Vec4Add(getRiderPosition(),
                               Vec4ScaleOffsettable(&t4vect_ZAxis, 37.0f));
        cLookAtChaseAlgorithm::snap(id);
        setupInitialCamDir(559.744f, 300.0f);
        update();
    }
}
#endif

//100%
INCLUDE_ASM("camera/race/allspinchasealgo", cSUPERPIPEChaseAlgorithm_cSUPERPIPEChaseAlgorithm);
#ifdef SKIP_ASM
/**
 * Constructs the SUPERPIPE chase camera for one superpipe, given two points on its axis, on top of the look-at chase
 * one: AlgorithmType CAMERA_ALGORITHM_CHASE_SUPERPIPE (0x43), Point1 and Point2.
 *
 * @param point1  the first axis point, copied into Point1 (On Tour const t4Vector&)
 * @param point2  the second axis point, copied into Point2
 */
cSUPERPIPEChaseAlgorithm::cSUPERPIPEChaseAlgorithm(t4Vector* point1, t4Vector* point2)
{
    AlgorithmType = CAMERA_ALGORITHM_CHASE_SUPERPIPE;
    Point1 = *point1;
    Point2 = *point2;
}
#endif

//100%
INCLUDE_ASM("camera/race/allspinchasealgo", _$_24cSUPERPIPEChaseAlgorithm);
#ifdef SKIP_ASM
/**
 * Destroys a SUPERPIPE chase camera algorithm; the look-at chase part destroys the rest and frees it when asked.
 */
cSUPERPIPEChaseAlgorithm::~cSUPERPIPEChaseAlgorithm()
{
}
#endif

//100%
INCLUDE_ASM("camera/race/allspinchasealgo", cSUPERPIPEChaseAlgorithm_getRestDrop);
#ifdef SKIP_ASM
/**
 * Returns the SUPERPIPE chase camera's rest drop (vtable slot 13, On Tour getRestDrop): 61.688.
 *
 * @return 61.688
 */
float cSUPERPIPEChaseAlgorithm::getRestDrop()
{
    return 61.68796f;
}
#endif

//100%
INCLUDE_ASM("camera/race/allspinchasealgo", cSUPERPIPEChaseAlgorithm_getRaceCamFinalPhaseData);
#ifdef SKIP_ASM
/**
 * Fills the race-camera final-phase data for the SUPERPIPE chase camera, turning pitch blending on.
 *
 * PitchBlendingMaxAngleUp 16.14 and MaxAngleDown 6.65 (degrees), SmoothnessUp 0.926 and SmoothnessDown 0.843,
 * DoPitchBlending (+0x10) 1.
 *
 * @param out  the cRaceCamFinalPhaseData to fill (On Tour data_outArg)
 */
void cSUPERPIPEChaseAlgorithm::getRaceCamFinalPhaseData(cRaceCamFinalPhaseData* out)
{
    out->PitchBlendingMaxAngleDown = 6.6548877f;
    out->PitchBlendingMaxAngleUp = 16.140757f;
    out->PitchBlendingSmoothnessDown = 0.84256876f;
    out->PitchBlendingSmoothnessUp = 0.9264263f;
    out->DoPitchBlending = 1;
}
#endif

//100%
INCLUDE_ASM("camera/race/allspinchasealgo", cSUPERPIPEChaseAlgorithm_getIdealPosition);
#ifdef SKIP_ASM
/**
 * Returns the SUPERPIPE camera's ideal eye: on the pipe's axis level with the rider, 1500 units back toward Point2.
 *
 * With dir = normalise(Point1 - Point2), projects the target position (slot 1) onto the axis through Point1 and
 * returns that point - dir * 1500.
 *
 * @return the ideal eye position
 */
t4Vector cSUPERPIPEChaseAlgorithm::getIdealPosition()
{
    t4Vector dir = Vec4Normalize(Vec4Sub(Point1, Point2));
    t4Vector rel = Vec4Sub(Target->getPosition(), Point1);
    t4Vector off = Vec4Scale(dir, Vec4Dot(rel, dir) / Vec4Dot(dir, dir));
    t4Vector res = Vec4Sub(Vec4Add(Point1, off), Vec4Scale(dir, 1500.0f));
    return res;
}
#endif

//100%
INCLUDE_ASM("camera/race/allspinchasealgo", cSUPERPIPEChaseAlgorithm_getIdealTargetPos);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
#include "bx/math3d.h"

// g++ 2.95 vtable slot: this-pointer adjustment, index, function (F is the slot's function type;
// sVEntry<void> is a raw slot). Virtual calls in this unit go through these by hand.




/**
 * Returns the SUPERPIPE camera's ideal look-at point: the target position (slot 1) 100 units lower.
 *
 * @return the ideal look-at point
 */
t4Vector cSUPERPIPEChaseAlgorithm::getIdealTargetPos()
{
    return Vec4Add(Target->getPosition(), Vec4ScaleOffsettable(&t4vect_ZAxis, -100.0f));
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("camera/race/allspinchasealgo", cSUPERPIPEChaseAlgorithm_update);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
#include "bx/math3d.h"
#include "object/being.h"


// The per-frame camera input record (0x70 bytes) that cLookAtChaseAlgorithm_setupChaseData_87E0 (camera/camera) fills from the target.

/**
 * Runs one frame of the SUPERPIPE camera: eye on the pipe's axis, aimed just below the rider, at most 600 away.
 *
 * After setupChaseData (cLookAtChaseAlgorithm_setupChaseData) sets View to pi/4, Position to getIdealPosition and CamTargetPos to
 * getIdealTargetPos. When the two are over 600 apart the eye is pulled in to 600. When they are under 1 apart it
 * computes a fallback offset (X axis * 600) but never applies it, so the degenerate pose stays.
 */
void cSUPERPIPEChaseAlgorithm::update()
{
    sCamInfo info;
    setupChaseData(*(cChaseSetup*)&info, 0.27136135f, 0.9f, 0.29420722f, 0.851393f, 0.85f, 0.97f, 0.1f, 0.6f);
    View = 0.7853982f;
    Position = getIdealPosition();
    CamTargetPos = getIdealTargetPos();
    t4Vector look = Vec4Sub(CamTargetPos, Position);
    float len = Vec4Length(look);
    if (len < 1.0f) {
        look = Vec4ScaleOffsettable(&t4vect_XAxis, 600.0f);
    } else if (len > 600.0f) {
        Vec4ScaleInPlace(look, 600.0f / len);
        Position = Vec4Sub(CamTargetPos, look);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("camera/race/allspinchasealgo", cSUPERPIPEChaseAlgorithm_snap);
#ifdef SKIP_ASM
/**
 * Snaps the SUPERPIPE chase camera when @p id is the followed rider's subject id.
 *
 * Compares @p id with the followed rider's AI index (Target->Rider->getAIIndex(), cBeing slot 7). On a match sets
 * Position and CamTargetPos to getIdealPosition and getIdealTargetPos, then runs the look-at chase snap,
 * setupInitialCamDir(559.744, 300) and the algorithm's update (vtable slot 5).
 *
 * @param id  the subject id to snap to (On Tour subjectID); other ids are ignored
 */
void cSUPERPIPEChaseAlgorithm::snap(int id)
{
    if (id == Target->Rider->getAIIndex()) {
        *(&Position) = getIdealPosition();
        *(&CamTargetPos) = getIdealTargetPos();
        cLookAtChaseAlgorithm::snap(id);
        setupInitialCamDir(559.744f, 300.0f);
        update();
    }
}
#endif

//100%
INCLUDE_ASM("camera/race/allspinchasealgo", cPOST_RACE_1ChaseAlgorithm_cPOST_RACE_1ChaseAlgorithm);
#ifdef SKIP_ASM
/**
 * Constructs the post-race chase camera, fixing its start direction from the rider's motion.
 *
 * On top of the look-at chase part: AlgorithmType CAMERA_ALGORITHM_CHASE_POST_RACE_1 (0x44) and AgeInFrames 0.
 * StartDir is the target's velocity (slot 3) normalised when longer than 1, else its front (slot 4); z is then
 * cleared and it is renormalised, or set to the X axis (t4vect_XAxis) when under 0.01.
 *
 * @param src  the rider camera target (On Tour cRiderCameraTarget* target)
 */
cPOST_RACE_1ChaseAlgorithm::cPOST_RACE_1ChaseAlgorithm(cRiderCameraTarget* src)
{
    t4Vector* startDir = ((&StartDir));
    AlgorithmType = CAMERA_ALGORITHM_CHASE_POST_RACE_1;
    AgeInFrames = 0;
    t4Vector dir = (Vec4Length(src->getVelocity()) > 1.0f) ? Vec4Normalize(src->getVelocity())
                                                              : src->getFront();
    *startDir = dir;
    StartDir.z = 0.0f;
    float len = Vec4Length(*(&StartDir));
    if (len > 0.01f)
        Vec4DivInPlace(*(&StartDir), len);
    else
        *(&StartDir) = t4vect_XAxis;
}
#endif

//100%
INCLUDE_ASM("camera/race/allspinchasealgo", _$_26cPOST_RACE_1ChaseAlgorithm);
#ifdef SKIP_ASM
/**
 * Destroys a post-race chase camera algorithm; the look-at chase part destroys the rest and frees it when asked.
 */
cPOST_RACE_1ChaseAlgorithm::~cPOST_RACE_1ChaseAlgorithm()
{
}
#endif

//100%
INCLUDE_ASM("camera/race/allspinchasealgo", cPOST_RACE_1ChaseAlgorithm_getRestDrop__FPv);
#ifdef SKIP_ASM
/**
 * Returns the post-race chase camera's rest drop (vtable slot 13, On Tour getRestDrop): always 0.
 *
 * @return 0
 */
float cPOST_RACE_1ChaseAlgorithm::getRestDrop()
{
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("camera/race/allspinchasealgo", cPOST_RACE_1ChaseAlgorithm_getRaceCamFinalPhaseData__FPvT0);
#ifdef SKIP_ASM
/**
 * Fills the race-camera final-phase data for the post-race chase camera: only clears DoPitchBlending, so
 * doRaceCamFinalPhase skips pitch blending.
 *
 * @param other  the cRaceCamFinalPhaseData to fill (On Tour data_outArg)
 */
void cPOST_RACE_1ChaseAlgorithm::getRaceCamFinalPhaseData(cRaceCamFinalPhaseData* other)
{
    // the symbol keeps the untyped (void*, void*) signature; other is the caller's cRaceCamFinalPhaseData
    cRaceCamFinalPhaseData* data = (cRaceCamFinalPhaseData*)other;
    data->DoPitchBlending = 0;
}
#endif

//100%
INCLUDE_ASM("camera/race/allspinchasealgo", cPOST_RACE_1ChaseAlgorithm_update);
#ifdef SKIP_ASM
static inline float wrap_00178BB0(float x)
{
    return x - FloorF(x * (1.0f / 6.2831855f) + 0.5f) * 6.2831855f;
}

static inline t4Vector AxisAngle_00178BB0(const t4Vector& axis, float angle)
{
    float s, c;
    fSinCos(&s, &c, angle * 0.5f);
    t4Vector q;
    q.w = c;
    q.x = s * axis.x;
    q.y = s * axis.y;
    q.z = s * axis.z;
    return q;
}

/**
 * Runs one frame of the post-race camera: a slow side-to-side swing of the eye behind the rider's start direction.
 *
 * After setupChaseData (cLookAtChaseAlgorithm_setupChaseData) AgeInFrames advances modulo 1100 (18.3 s). The swing angle is (1 - cos(2pi *
 * age / 1100)) * 0.748 - 0.748, wrapped into [-pi, pi), and StartDir rotated by it about Z gives v. CamTargetPos is
 * the target position (slot 1) - Z * 3; Position = CamTargetPos - v * 126 - Z * 27, or v * 326 back and 123 up when
 * two or more riders are allocated (cAI::NumberOfRidersAllocated, AI + 0x78).
 */
void cPOST_RACE_1ChaseAlgorithm::update()
{
    cChaseSetup info;
    setupChaseData(info, 0.27136135f, 0.9f, 0.29420722f, 0.851393f, 0.85f, 0.97f, 0.1f, 0.6f);
    (AgeInFrames)++;
    AgeInFrames %= 1100;
    float ang = wrap_00178BB0((float)AgeInFrames * 0.0009090909f * 6.2831855f);
    float angle = (1.0f - fCos(ang)) * 0.74827886f + -0.74827886f;
    angle -= FloorF(angle * (1.0f / 6.2831855f) + 0.5f) * 6.2831855f;
    t4Vector rotation = AxisAngle_00178BB0(t4vect_ZAxis, angle);
    t4Vector look = QuatRotate(rotation, *(&StartDir));
    *(&CamTargetPos) = Vec4Add(Target->getPosition(), Vec4Scale(t4vect_ZAxis, -3.0f));
    int multi = SSXApp->Game->AI->NumberOfRidersAllocated >= 2;
    float multiplayerHeight = 0.0f;
    if (multi) {
        multiplayerHeight = 150.0f;
    }
    float multiplayerDistance = 0.0f;
    if (multi) {
        multiplayerDistance = 200.0f;
    }
    *(&Position) =
        Vec4Add(Vec4Sub(*(&CamTargetPos), Vec4Scale(look, multiplayerDistance + 126.0f)),
                Vec4Scale(t4vect_ZAxis, multiplayerHeight + -27.0f));
}
#endif

//100%
INCLUDE_ASM("camera/race/allspinchasealgo", cPOST_RACE_1ChaseAlgorithm_snap);
#ifdef SKIP_ASM
/**
 * Snaps the post-race chase camera when @p id is the followed rider's subject id.
 *
 * Compares @p id with the followed rider's AI index (Target->Rider->getAIIndex(), cBeing slot 7). On a match runs the
 * look-at chase snap, setupInitialCamDir(100, 100) and the algorithm's update (vtable slot 5).
 *
 * @param id  the subject id to snap to (On Tour subjectID); other ids are ignored
 */
void cPOST_RACE_1ChaseAlgorithm::snap(int id)
{
    if (id == Target->Rider->getAIIndex())
    {
        cLookAtChaseAlgorithm::snap(id);
        setupInitialCamDir(100.0f, 100.0f);
        update();
    }
}
#endif

//100%
INCLUDE_ASM("camera/race/allspinchasealgo", func_00178F18);
#ifdef SKIP_ASM
/**
 * Returns its first argument and ignores the rest (variadic).
 *
 * The body only spills the other argument registers. Nothing in the ELF calls it or stores its address; the unit has
 * one such stub, like func_00174808 in the camera trigger unit, placed just before its static initializer
 * (func_00178F58).
 *
 * @return the first argument
 */
extern "C" void* func_00178F18(void* self, ...)
{
    return self;
}
#endif

//100%
INCLUDE_ASM("camera/race/allspinchasealgo", func_00178F58);
#ifdef SKIP_ASM
CFM_SAV_DECLARE(coursecameras)


/**
 * Runs the static constructors of this unit's globals (g++'s static initialization; there is nothing to destroy).
 *
 * Only priority 0xFFFF with @p initialize set does anything: it constructs the 56 four-float constants
 * cfm_sav_* (the colour and blend vectors every unit of this kind sets up; nothing else in the ELF reads
 * these copies). func_00179738 calls it with (1, 0xFFFF).
 *
 * @param initialize  1 to construct; 0 does nothing
 * @param priority  the init priority; only 0xFFFF is handled
 */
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
/**
 * Does nothing; nothing calls it or stores its address.
 */
extern "C" void func_00179730(void) {

}
#endif

//99.38%
INCLUDE_ASM("camera/race/allspinchasealgo", func_00179738__FPv);
#ifdef SKIP_ASM
/**
 * Runs this unit's static constructors: calls func_00178F58 with (1, 0xFFFF).
 *
 * Listed in the global constructor table (word at 0x0043CE50).
 */
void func_00179738(void* self)
{
    func_00178F58(1, 0xffff);
}
#endif

//100%
INCLUDE_ASM("camera/race/allspinchasealgo", func_00179758);
#ifdef SKIP_ASM
/**
 * Returns its first argument and ignores the rest (variadic).
 *
 * The body only spills the other argument registers. Nothing in the ELF calls it or stores its address; the unit has
 * one such stub, like func_00174808 in the camera trigger unit, placed just before its static initializer
 * (func_00179798).
 *
 * @return the first argument
 */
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


/**
 * Runs the static constructors of this unit's globals (g++'s static initialization; there is nothing to destroy).
 *
 * Only priority 0xFFFF with @p initialize set does anything: it constructs the 56 four-float constants
 * cfm_sav_* (the colour and blend vectors every unit of this kind sets up; nothing else in the ELF reads
 * these copies), then the two-word slot D_004A4DF8 (a byte 0xFF followed by the 24-bit value 0xFFFFFF). func_00179FA8
 * calls it with (1, 0xFFFF).
 *
 * @param initialize  1 to construct; 0 does nothing
 * @param priority  the init priority; only 0xFFFF is handled
 */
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
/**
 * Runs this unit's static constructors: calls func_00179798 with (1, 0xFFFF).
 *
 * Listed in the global constructor table (word at 0x0043CE54).
 */
void func_00179FA8(void* self)
{
    func_00179798(1, 0xffff);
}
#endif
