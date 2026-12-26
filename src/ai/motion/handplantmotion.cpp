#include "common.h"
#include "minmax.h"
#include "eefpu.h"
#include "vu0.h"
#include "units.h"
#include "ai/airpredictor.h"
#include "ai/rider.h"
#include "ai/riderhandler.h"
#include "bx/math3d.h"
#include "bx/ps2main.h"
#include "main/updaterate.h"
#include "replay/frameptr.h"
#include "world/worldrecords.h"

// The speeds a handplant ends with, in km/h (On Tour's names, retail's values). The rail ones are for the lip of a pipe
// or a rail, the others for the rest.
const float kExitReflectScale = 0.7f;
const float kExitRailReflectKPH = 15.0f;
const float kExitReflectKPH = 2.0f;
const float kExitRailReflectZBoostKPH = 10.0f;
const float kExitReflectZBoostKPH = 0.0f;
const float kExitRailBalanceKPH = 15.0f;
const float kExitBalanceKPH = 5.0f;
const float kExitRailBalanceZBoostKPH = 5.0f;
const float kExitBalanceZBoostKPH = 0.0f;
const float kExitRailCenterKPH = 30.0f;
const float kExitRailCenterZBoostKPH = 15.0f;

//100%
INCLUDE_ASM("ai/motion/handplantmotion", gainFocus__16cHandplantMotion12eMotionState);
#ifdef SKIP_ASM
void cHandplantMotion::gainFocus(eMotionState prev)
{
    mVelocity = (SplinePos - mPosition) / EnterSec;
}
#endif

//100%
INCLUDE_ASM("ai/motion/handplantmotion", init__16cHandplantMotionfRC14tIntersectInfo);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/** tQuaternion::invert, field by field: here retail copies the fields one after the other. */
static inline tQuaternion inverse(const tQuaternion& q)
{
    tQuaternion r;
    r.w = q.w;
    r.x = q.x;
    r.y = q.y;
    r.z = q.z;
    r.x = -r.x;
    r.y = -r.y;
    r.z = -r.z;
    return r;
}

/**
 * Starts a handplant on the lip ti names: works out the turn that brings the rider upright, a side along the lip, by
 * the time the hand is there.
 *
 * @param enterSec  how long the way to the lip takes
 * @param ti        the lip: its normal is the direction along it that the rider moves in
 */
void cHandplantMotion::init(float enterSec, const tIntersectInfo& ti)
{
    InitPos = mPosition;
    ExitVel = t4vect_Zero;
    SplineDir = ti.Inorm;
    SplinePos = ti.Ipos;
    const sAnimModelBone* head = mAnimModel->SkelPoses + mBoneHead;
    ApproachDir = Vec4Normalize(SplinePos - head->pos);
    EnterSec = enterSec;
    ElapsedSec = 0.0f;
    InitTangentSpeed = Vec4Dot(mVelocity, SplineDir);
    int isRailSpline = 0;
    if (ti.Spline)
        isRailSpline = ti.Spline->m_iFlags & 1;
    IsRailSpline = isRailSpline;

    // Upright first ...
    tQuaternion idealOrientation = getOrientation().Q;
    tQuaternion drot;
    t4Vector rotAxis;
    rotAxis = Vec3Cross(getUp(), t4vect_ZAxis);
    float len = Vec4Length(rotAxis);
    if (0.001f < len) {
        rotAxis /= len;
        drot.setAxisAngle(rotAxis, ASinF(MinOf(len, 1.0f)));
        idealOrientation = drot * idealOrientation;
    }

    // ... then the side along the lip, whichever way is nearer.
    t4Vector side;
    side.x = 1.0f - 2.0f * (idealOrientation.y * idealOrientation.y + idealOrientation.z * idealOrientation.z);
    side.y = 2.0f * (idealOrientation.x * idealOrientation.y + idealOrientation.w * idealOrientation.z);
    side.z = 2.0f * (idealOrientation.x * idealOrientation.z - idealOrientation.w * idealOrientation.y);
    side.w = 0.0f;
    t4Vector splineDir = SplineDir;
    splineDir.z = 0.0f;
    t4Vector uSplineDir = Vec4Normalize(splineDir);
    IsToeside = Vec4Dot(uSplineDir, side) < 0.0f;
    if (IsToeside)
        uSplineDir *= -1.0f;
    if (IsRidingFakie)
        IsToeside = !IsToeside;
    rotAxis = Vec3Cross(side, uSplineDir);
    len = Vec4Length(rotAxis);
    if (0.001f < len) {
        rotAxis /= len;
        drot.setAxisAngle(rotAxis, ASinF(MinOf(len, 1.0f)));
        idealOrientation = drot * idealOrientation;
    }

    // The turn from here to there as an axis and an angle, the short way round.
    drot = idealOrientation * inverse(getOrientation().Q);
    float rotAng;
    if (0.0f < drot.w) {
        rotAng = ACosF(MinOf(drot.w, 1.0f)) * 2.0f;
        SnapRotationRate = rotAng;
        if (rotAng >= 0.00001f)
            SnapRotationAxis = t4Vector(drot.x, drot.y, drot.z, 0.0f) / fSin(rotAng * 0.5f);
        else
            SnapRotationAxis = t4vect_XAxis;
    } else {
        rotAng = ACosF(-MaxOf(drot.w, -1.0f)) * 2.0f;
        SnapRotationRate = rotAng;
        if (rotAng >= 0.00001f)
            SnapRotationAxis = t4Vector(drot.x, drot.y, drot.z, 0.0f) / fSin(rotAng * -0.5f);
        else
            SnapRotationAxis = t4vect_XAxis;
    }
    SnapRotationRate = SnapRotationRate / EnterSec;
}
#endif

//100%
INCLUDE_ASM("ai/motion/handplantmotion", loseFocus__16cHandplantMotion12eMotionState);
#ifdef SKIP_ASM
void cHandplantMotion::loseFocus(eMotionState next)
{
    calcExitVel();
    mVelocity = ExitVel;
}
#endif

//100%
INCLUDE_ASM("ai/motion/handplantmotion", step__16cHandplantMotion);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Swings the rider to the lip, then holds the handplant there. As soon as the exit is known, the flight after it is
 * predicted, and the rider turns to the landing already.
 */
void cHandplantMotion::step()
{
    const float dt = mTimeScale * kUpdateTime;
    ElapsedSec += dt;
    if (ElapsedSec <= EnterSec) {
        float p = ElapsedSec / EnterSec;
        mPosition = (InitPos - SplinePos) * (p * (p - 2.0f)) + InitPos; // slows down toward SplinePos
        mPosition.w = 1.0f;
        tQuaternion drot;
        drot.setAxisAngle(SnapRotationAxis, SnapRotationRate * dt);
        getOrientation().Q = drot * getOrientation().Q;
    } else {
        mPosition = SplinePos;
        mVelocity = t4vect_Zero;
        if (ExitVel == t4vect_Zero) {
            if (calcExitVel()) {
                AirPredictorPos = SplinePos + t4vect_ZAxis * 5.0f;
                AirPredictorVel = ExitVel;
                mAirPredictor->startLaunchIntoAir(AirPredictorPos, AirPredictorVel, kph2cps(120.0f));
                for (int i = 0; i < 8 || !mAirPredictor->isSimDone(); i++)
                    mAirPredictor->updateFlightPath(kUpdateTime, AirPredictorPos, AirPredictorVel);
            }
        } else if (mAirPredictor->isSimDone()) {
            if (0.0f < Vec4Dot(mAirPredictor->getLandNormal(), ExitVel))
                alignRiderAxis(mAirPredictor->getLandNormal(), mAirPredictor->getLandVelocity(), mTimeScale * 2.0f,
                               mTimeScale * deg2rad(380.0f));
        } else {
            mAirPredictor->updateFlightPath(kUpdateTime, AirPredictorPos, AirPredictorVel);
        }
    }
    updateOrientationImplicit();
}
#endif


//100%
INCLUDE_ASM("ai/motion/handplantmotion", resolve__16cHandplantMotion);
#ifdef SKIP_ASM
void cHandplantMotion::resolve()
{
    updateBoundBox(0);
}
#endif

//100%
INCLUDE_ASM("ai/motion/handplantmotion", calcExitVel__16cHandplantMotion);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * The speed the handplant ends with, once the player has chosen how: on along the lip and back down, over the lip, back
 * from it, or straight along it.
 *
 * @return whether it is known
 */
bool cHandplantMotion::calcExitVel()
{
    if (ExitVel != t4vect_Zero)
        return true;
    if (HandplantMode == kHM_TransitionReflect) {
        t4Vector splineSide = Vec4Normalize(Vec3Cross(t4vect_ZAxis, SplineDir));
        float vFront = InitTangentSpeed * kExitReflectScale;
        float sideKPH = IsRailSpline ? kExitRailReflectKPH : kExitReflectKPH;
        float vSide = kph2cps(sideKPH);
        if (Vec4Dot(ApproachDir, splineSide) < 0.0f)
            vSide = -vSide;
        ExitVel = SplineDir * vFront - splineSide * vSide;
        float zBoostKPH = IsRailSpline ? kExitRailReflectZBoostKPH : kExitReflectZBoostKPH;
        ExitVel.z = kph2cps(zBoostKPH);
        return true;
    }
    if (HandplantMode == kHM_ExitBalanceThrough) {
        t4Vector uExitDir = Vec4Normalize(Vec3Cross(SplineDir, t4vect_ZAxis));
        if (Vec4Dot(uExitDir, ApproachDir) < 0.0f)
            uExitDir *= -1.0f;
        float exitKPH = IsRailSpline ? kExitRailBalanceKPH : kExitBalanceKPH;
        ExitVel = uExitDir * kph2cps(exitKPH);
        float zBoostKPH = IsRailSpline ? kExitRailBalanceZBoostKPH : kExitBalanceZBoostKPH;
        ExitVel.z = kph2cps(zBoostKPH);
        return true;
    }
    if (HandplantMode == kHM_ExitBalanceReflect) {
        t4Vector uExitDir = Vec4Normalize(Vec3Cross(SplineDir, t4vect_ZAxis));
        if (0.0f < Vec4Dot(uExitDir, ApproachDir))
            uExitDir *= -1.0f;
        float exitKPH = IsRailSpline ? kExitRailBalanceKPH : kExitBalanceKPH;
        ExitVel = uExitDir * kph2cps(exitKPH);
        float zBoostKPH = IsRailSpline ? kExitRailBalanceZBoostKPH : kExitBalanceZBoostKPH;
        ExitVel.z = kph2cps(zBoostKPH);
        return true;
    }
    if (HandplantMode == kHM_ExitBalanceCenter) {
        ExitVel = SplineDir * kph2cps(kExitRailCenterKPH);
        ExitVel.z += kph2cps(kExitRailCenterZBoostKPH);
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("ai/motion/handplantmotion", writeToReplayFrame__16cHandplantMotionP15cReplayFramePtr);
#ifdef SKIP_ASM
void cHandplantMotion::writeToReplayFrame(cReplayFramePtr* data)
{
    cHandplantMotionState* r = this;
    data->write((const char*)r, sizeof(cHandplantMotionState));
}
#endif

//100%
INCLUDE_ASM("ai/motion/handplantmotion", readFromReplayFrame__16cHandplantMotionP15cReplayFramePtr);
#ifdef SKIP_ASM
void cHandplantMotion::readFromReplayFrame(cReplayFramePtr* data)
{
    cHandplantMotionState* r = this;
    data->read((char*)r, sizeof(cHandplantMotionState));
}
#endif
