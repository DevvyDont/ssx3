#include "common.h"
#include "minmax.h"
#include "eefpu.h"
#include "vu0.h"
#include "units.h"
#include "pc_hook.h"
#include "ai/ai.h"
#include "ai/airpredictor.h"
#include "ai/motion/airmotion.h"
#include "ai/rider.h"
#include "ai/rideranim.h"
#include "ai/riderhandler.h"
#include "be/beintstat.h"
#include "bx/bxutil.h"
#include "bx/math3d.h"
#include "bx/mathconst.h"
#include "intersect/overlaplist.h"
#include "intersect/worldline.h"
#include "intersect/worldrider.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "main/updaterate.h"
#include "object/instancenode.h"
#include "replay/frameptr.h"
#include "util/surfprop.h"
#include "world/patchrecord.h"
#include "wscript/wscriptman.h"

// EA's names (On Tour), retail's values.
const float kLND_StabilityHi = 1.299991f;       // a rider with full landing skill lands with this much more tilt
const float kMinLandStability = 0.6999623f;     // the tilt that ends a landing: the board's up along the ground's front
const float kMaxLandingSpeedPenalty = 1.0f;     // the least a landing keeps of the speed: all of it

//100%
INCLUDE_ASM("ai/motion/airmotion", cAirMotion_gainFocus);
#ifdef SKIP_ASM
/** Takes off. A rider who comes out of a handplant also turns along the predicted landing's velocity (step). */
void cAirMotion::gainFocus(eMotionState prev)
{
    IsLandVelAlign = prev == MS_Handplant;
    mAirPredictor->startLaunchIntoAir(mPosition, mVelocity, kph2cps(120.0f));
}
#endif

//100%
INCLUDE_ASM("ai/motion/airmotion", loseFocus__10cAirMotion12eMotionState);
#ifdef SKIP_ASM
void cAirMotion::loseFocus(eMotionState next)
{
}
#endif

//100%
INCLUDE_ASM("ai/motion/airmotion", step__10cAirMotion);
#ifdef SKIP_ASM
/**
 * Flies one tick of the predicted path. Once the predictor has found the landing, the rider turns to meet it: the up
 * axis to the surface's, in time for the touchdown but by 80 degrees a second at most, and on a steep surface the front
 * along the landing's velocity too. A surface that ends the ride, or one that is marked, turns nobody.
 */
void cAirMotion::step()
{
    updateWind();
    mAirPredictor->updateFlightPath(mTimeScale * kUpdateTime, mPosition, mVelocity);
    mGroundNormal = getPosedUp();
    GroundVelocity = t4vect_Zero;
    if (mAirPredictor->isSimDone()) {
        int surfaceType = mAirPredictor->getLandSurfaceType();
        const tSurfData* snow = SSXApp->Game->SurfPropCache->getSurfData(surfaceType);
        bool orientableSurface = false;
        short surfaceFlags = mAirPredictor->getSurfaceFlags();
        if (surfaceFlags != cAirPredictor::kNoSurfaceFlags)
            orientableSurface = tIntersectInfo::isPatchOrientableSurface(surfaceFlags) != 0;

        if (surfaceType != eST_Rock_WipeOut && snow->IsResetSurface == 0 && orientableSurface) {
            float timeLeft = mAirPredictor->getAirTimeLeft();
            float timeScale = mTimeScale;
            float rateFactor = timeLeft >= kUpdateTime ? timeScale / timeLeft : timeScale * (1.0f / kUpdateTime);
            float maxRate = mTimeScale * deg2rad(80.0f);
            if (getControlState() == CS_Spin && mRiderHandler->isManualAirAdjSpin()) {
                alignRiderAxis(mAirPredictor->getLandNormal(), t4vect_Zero, rateFactor, maxRate);
            } else if (mAirPredictor->getLandNormal().z < 0.3f || IsLandVelAlign) {
                t4Vector frontAlign = mAirPredictor->getLandVelocity();
                if (Vec4Dot(frontAlign, getFront()) < 0.0f)
                    frontAlign *= -1.0f;
                alignRiderAxis(mAirPredictor->getLandNormal(), frontAlign, rateFactor, maxRate);
            } else {
                alignRiderAxis(mAirPredictor->getLandNormal(), t4vect_Zero, rateFactor, maxRate);
            }
        }
    }
    updateOrientationImplicit();
}
#endif

//100%
INCLUDE_ASM("ai/motion/airmotion", resolve__10cAirMotion);
#ifdef SKIP_ASM
/**
 * Lands the rider when the board meets a surface it moves into: takes over the ground's frame, takes the speed into it
 * away, and then either wipes the rider out (a trick held too long, the board not under the rider, too much tilt) or
 * rides on. Walls, objects and other riders come after that, in the air as on the ground.
 */
void cAirMotion::resolve()
{
    tIntersectInfo ti;
    float intParam = intersectBoard(ti);
    float normSpeed = 0.0f;
    if (intParam >= 0.5f)
        normSpeed = Vec4Dot(mVelocity - ti.Ivel, ti.Inorm);
    if (intParam >= 0.5f && normSpeed < 0.0f) {
        float speed = Vec4Length(mVelocity);
        PC_HOOK(track_rider_touchdown, static_cast<cRider*>(this), &ti);  // PC: Tricky's Cracked panes (pc/tracks)
        if (getControlState() == CS_Spin)
            setControlState(CS_Void);
        mAirPredictor->land(mPosition, mVelocity);

        const tSurfData* snow = SSXApp->Game->SurfPropCache->getSurfData(ti.Stype);
        if (snow->IsResetSurface != 0
            || (ti.Patch != 0 && tIntersectInfo::isPatchResetSurface(ti.Patch->m_sSurfaceFlags))) {
            checkForReset(false, eAR_ResetSurface);
            return;
        }

        float depth = Vec4Dot(ti.Ipos - mPosition, ti.Inorm) - snow->PowderDepth3G;
        if (0.0f < depth) {
            t4Vector moveVect = ti.Inorm * depth;
            moveFromCollision(moveVect);
        }
        mGroundNormal = ti.Inorm;
        GroundVelocity = ti.Ivel;
        LastLandSpeed = -normSpeed;
        LastGroundNormal = mGroundNormal;
        if (ti.Patch != 0) {
            mGroundPolyId = ti.Patch->m_RID;
            PatchUV.x = ti.u;
            PatchUV.y = ti.v;
        } else {
            mGroundPolyId = 0xFFFFFFFF;
        }

        // The harder the surface, the less of the speed into it is left; powder takes the rest, up to a limit.
        t4Vector impulse = mGroundNormal * -normSpeed;
        impulse *= snow->LandingHardness;
        mVelocity += impulse;
        float penetratingSpeed = -Vec4Dot(mVelocity, mGroundNormal);
        if (snow->MaxLandingPenetrationVel < penetratingSpeed) {
            float over = penetratingSpeed - snow->MaxLandingPenetrationVel;
            mVelocity += mGroundNormal * over;
        }
        if (ti.Inst != 0) {
            cInstanceNode* activeNode = ti.Inst->m_pActiveNode;
            if (activeNode != 0)
                activeNode->applyForce(ti, impulse * -1.0f * (float)SSXApp->TimerHz);
        }

        int desID = kAID_Invalid; // the wipeout this landing ends in
        mGroundForward =
            Vec4Normalize(getFront() - mGroundNormal * Vec4Dot(getFront(), mGroundNormal));
        mGroundSide = Vec3Cross(mGroundNormal, mGroundForward);
        mSurfaceType = ti.Stype;
        mGroundContactPoint = ti.Ipos;
        SnowOffset = Vec4Dot(mPosition - ti.Ipos, mGroundNormal);

        // The events of a trick's animation say when it can be landed.
        const int kEventEarlyBail = 0;
        const int kEventLandable = 2;
        const int kEventLateBail = 3;
        if (mRiderAnim->getCurrentAnimCategory(kSEQR_Body) == kANCAT_Uber) {
            if (!mRiderAnim->getCurrentAnimSequence(kSEQR_Body)->Events.isSet1(kEventLandable))
                desID = kAID_WH_NB_LandOnFace2FwdFaceDown;
        } else if (mRiderAnim->getCurrentAnimCategory(kSEQR_Body) == kANCAT_UberGrind) {
            if (!mRiderAnim->getCurrentAnimSequence(kSEQR_Body)->Events.isSet1(kEventLateBail))
                desID = kAID_WH_NB_LandOnFace2FwdFaceDown;
        } else {
            bool badOrientation = false;
            if (mRiderAnim->getCurrentAnimCategory(kSEQR_Body) == kANCAT_Tweak) {
                badOrientation = !mRiderAnim->getCurrentAnimSequence(kSEQR_Body)->Events.isSet1(kEventLandable);
            } else if (mRiderAnim->getCurrentAnimCategory(kSEQR_Body) == kANCAT_Grab
                       && !mRiderAnim->getCurrentAnimSequence(kSEQR_Body)->Events.isSet1(kEventLandable)) {
                badOrientation = mRiderAnim->getCurrentAnimSequence(kSEQR_Body)->Events.isSet1(kEventEarlyBail);
            }
            if (Vec4Dot(getUp(), mGroundNormal) < 0.0f)
                badOrientation = true;

            if (badOrientation) {
                // Falls toward the side the rider hits the ground with.
                float sideDot = Vec4Dot(getSide(), mGroundNormal);
                float frontDot = Vec4Dot(getFront(), mGroundNormal);
                float upDot = Vec4Dot(getUp(), mGroundNormal);
                if (AbsF(frontDot) > AbsF(sideDot) && AbsF(frontDot) > AbsF(upDot)) {
                    desID = frontDot < 0.0f ? kAID_WH_LandOnFace2FwdFaceDown : kAID_WH_LandOnBack2FwdFaceUp;
                } else if (AbsF(upDot) > AbsF(sideDot) && AbsF(upDot) > AbsF(frontDot)) {
                    if (upDot < 0.0f) {
                        desID = kAID_WH_LandOnHead2RollFwd;
                    } else {
                        int opt; // a fast rider may cartwheel too
                        if (Vec4Length(mVelocity) > kph2cps(80.0f))
                            opt = (int)AIrand() & 3;
                        else
                            opt = (int)AIrand() & 1;
                        if (opt == 0)
                            desID = kAID_WH_LandOnFeet2BwdFaceUp;
                        else if (opt == 1)
                            desID = kAID_WH_LandOnFeet2FwdFaceDown;
                        else
                            desID = kAID_WH_LandOnFeet2CartFwd;
                    }
                } else {
                    desID = sideDot < 0.0f ? kAID_WH_LandOnRight2RollRight : kAID_WH_LandOnLeft2RollLeft;
                }
            } else if (PressMode == kPM_None) {
                float tiltDot = Vec4Dot(getUp(), mGroundForward);
                float af =
                    (kLND_StabilityHi - 1.0f) * getStatInterface()->getLandingAttrib(mAIIndex, mStatsIndex) + 1.0f;
                if (af * kMinLandStability < tiltDot)
                    desID = kAID_WH_LandTiltFwd2FwdFaceDown;
                else if (tiltDot < af * -kMinLandStability)
                    desID = kAID_WH_LandTiltBwd2BwdFaceDown;
            }
        }

        if (desID != kAID_Invalid) {
            tCollideInfo tc;
            tc.Pos = ti.Ipos;
            tc.Direct = Vec4Normalize(mVelocity);
            tc.Reflect = ti.Inorm;
            tc.Vel = AbsF(normSpeed);
            flagEventWipeout(desID, false, mSurfaceType, &tc);
        } else {
            flagEventLand(mGroundNormal.z < 0.7f, kRSM_None, PressMode, &ti, speed);
            setMotionState(MS_Ground);
            if (getControlState() != CS_UberGrind) {
                if (getControlState() == CS_Prewind) {
                    undoRailslideModeOrientation();
                    if (normSpeed < -kph2cps(50.0f))
                        chooseLandAnim(normSpeed);
                } else if (PressMode != kPM_None) {
                    if (getControlState() != CS_BoardPress) {
                        if (PressMode == kPM_Nose)
                            mRiderAnim->play(kAID_NoseLand, false, -1.0f);
                        else
                            mRiderAnim->play(kAID_TailLand, false, -1.0f);
                        setControlState(CS_BoardPress);
                    }
                } else {
                    undoRailslideModeOrientation();
                    setControlState(CS_Cruise);
                    if (isChangeFakieGround())
                        chooseFakieLandAnim(normSpeed);
                    else
                        chooseLandAnim(normSpeed);
                }
            }
            // A crooked landing could cost speed; retail's penalty is none.
            float straightness = AbsF(Vec4Dot(getFront(), Vec4Normalize(mVelocity)));
            mVelocity *= bracket(kMaxLandingSpeedPenalty, straightness, 1.0f);
            cWScriptMan::TheWScriptMan->eventLand();
        }
    }

    updateBoundBox(0);
    t4Vector terrainNorm;
    mSphereTree->sphMask = kInAirSphereMask;
    bool isHit = checkTerrainCollisions(terrainNorm);
    mSphereTree->sphMask = 0xFFFFFFFF;
    if (isHit)
        checkObjectCollisions(&terrainNorm);
    else
        checkObjectCollisions(0);
    checkOpponentCollisions();
}
#endif

//100%
INCLUDE_ASM("ai/motion/airmotion", intersectBoard__10cAirMotionR14tIntersectInfo);
#ifdef SKIP_ASM
/**
 * The surface under the board, on a line of 2 m each way along the rider's up axis.
 *
 * @return where on the line: 0.5 is the board, more is a surface above it; negative without one
 */
float cAirMotion::intersectBoard(tIntersectInfo& ti)
{
    const t4Vector& groundPos = mAnimModel->SkelPoses[mBoneBoardRoot].pos;
    t4Vector groundNorm = getPosedUp();
    const float kIntersectLineHalfLen = 200.0f;
    cWorldLine line(groundPos - groundNorm * kIntersectLineHalfLen,
                    groundPos + groundNorm * kIntersectLineHalfLen,
                    0.575f, kIntPrecision_High);
    float param = mOverlapList->terrainIntersect(line, ti, mLineHint);
    if (param >= 0.0f && ti.Inst) {
        cInstanceNode* activeNode = ti.Inst->m_pActiveNode;
        if (activeNode)
            activeNode->updateIntersectInfo(ti);
    }
    return param;
}
#endif

//100%
INCLUDE_ASM("ai/motion/airmotion", chooseFakieLandAnim__10cAirMotionf);
#ifdef SKIP_ASM
/** @param normSpeed  the speed along the ground's normal, negative into the ground */
void cAirMotion::chooseFakieLandAnim(float normSpeed)
{
    if (normSpeed < -kph2cps(80.0f)) {
        mRiderAnim->play(kAID_LandChangeFakieHard, false, -1.0f);
        mSpinRate = 0.0f;
    } else {
        mRiderAnim->play(kAID_LandChangeFakie, false, -1.0f);
    }
}
#endif

//100%
INCLUDE_ASM("ai/motion/airmotion", chooseLandAnim__10cAirMotionf);
#ifdef SKIP_ASM
/** @param normSpeed  the speed along the ground's normal, negative into the ground */
void cAirMotion::chooseLandAnim(float normSpeed)
{
    if (normSpeed < -kph2cps(80.0f)) {
        mRiderAnim->play(kAID_LandHard, false, -1.0f);
        mSpinRate = 0.0f;
    } else {
        float halfTurn = deg2rad(180.0f);
        if (mSpinRate < -halfTurn)
            mRiderAnim->play(kAID_LandSpin180CCW, false, -1.0f);
        else if (mSpinRate > halfTurn)
            mRiderAnim->play(kAID_LandSpin180CW, false, -1.0f);
        else if (normSpeed < -kph2cps(45.0f))
            mRiderAnim->play(kAID_LandMedium, false, -1.0f);
        else
            mRiderAnim->play(kAID_LandNormal, false, -1.0f);
    }
}
#endif

//100%
INCLUDE_ASM("ai/motion/airmotion", checkTerrainCollisions__10cAirMotionR8t4Vector);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Pushes the flying rider out of the terrain and bounces the speed off it.
 *
 * @param terrainNorm  the terrain's normal, when it returns true
 * @return whether the rider moved into the terrain
 */
bool cAirMotion::checkTerrainCollisions(t4Vector& terrainNorm)
{
    if (getControlState() == CS_Reset)
        return false;
    tIntersectInfo ti;
    cWorldRider w(mSphereTree, !isHuman());
    w.rejectNormal = getPosedUp();
    w.useRejectNormal = 1;
    float param = mOverlapList->terrainIntersect(w, ti, mWallHint);
    if (param < 0.0f)
        return false;

    t4Vector offset = ti.Inorm * 1.1f * param;
    moveFromCollision(offset);
    float normVel = Vec4Dot(ti.Inorm * -1.0f, mVelocity);
    if (normVel < 0.0f)
        return false;
    t4Vector colDir = Vec4Normalize(mVelocity);
    const float kTerrainElasticity = 0.05f;
    float newNormVel = normVel * kTerrainElasticity < kph2cps(1.0f) ? kph2cps(1.0f) : normVel * kTerrainElasticity;
    mVelocity += ti.Inorm * (normVel + newNormVel);
    updateOrientationImplicit();
    tCollideInfo tc;
    tc.Pos = ti.Ipos;
    tc.Direct = colDir;
    tc.Reflect = ti.Inorm;
    tc.Vel = normVel;
    reactToCollision(tc, ti.Stype);
    terrainNorm = ti.Inorm;
    return true;
}
#endif

//100%
INCLUDE_ASM("ai/motion/airmotion", writeToReplayFrame__10cAirMotionP15cReplayFramePtr);
#ifdef SKIP_ASM
void cAirMotion::writeToReplayFrame(cReplayFramePtr* data)
{
    cAirMotionState* r = this;
    data->write((const char*)r, sizeof(cAirMotionState));
}
#endif

//100%
INCLUDE_ASM("ai/motion/airmotion", readFromReplayFrame__10cAirMotionP15cReplayFramePtr);
#ifdef SKIP_ASM
void cAirMotion::readFromReplayFrame(cReplayFramePtr* data)
{
    cAirMotionState* r = this;
    data->read((char*)r, sizeof(cAirMotionState));
}
#endif
