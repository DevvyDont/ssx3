#include "common.h"
#include "minmax.h"
#include "eefpu.h"
#include "vu0.h"
#include "units.h"
#include "pc_hook.h"
#include "ai/ai.h"
#include "ai/rider.h"
#include "ai/riderhandler.h"
#include "be/beintstat.h"
#include "bx/bxutil.h"
#include "bx/math3d.h"
#include "bx/mathconst.h"
#include "bx/ps2main.h"
#include "intersect/overlaplist.h"
#include "intersect/worldrider.h"
#include "main/updaterate.h"
#include "object/instancenode.h"
#include "replay/frameptr.h"
#include "sound/ssxaudio.h"
#include "world/worldrecords.h"

// The tuning of the rails. The names are On Tour's, the values retail's.
const float kRailCorrectionTime = 0.6f;         // seconds at first in which the rider is pulled onto the rail
const float kBoostWarpRailSpeed = 2450.0f;      // the boost's push along the rail
const float kRailSlideOffRateFSBS = 1.8f;       // how fast the rider slips off, across the rail ...
const float kRailSlideOffRate5050 = 0.3f;       // ... and along it
const float kHardRailBalFactor = 2.0f;          // times that on a hard rail
const float kRailAutoCorrectZone = 2.5f;        // this close to the middle the rider slips back to it
const float kBAL_RailBalanceHi = 2.6500762f;    // slower by up to this for a rider with full balance

//100%
INCLUDE_ASM("ai/motion/railslidemotion", gainFocus__16cRailslideMotion12eMotionState);
#ifdef SKIP_ASM
void cRailslideMotion::gainFocus(eMotionState prev)
{
    doLeanPoseAdjust(getOrientation());
    updateOrientationImplicit();
    Lean.Set(0.0f);
    TiltBwd.Set(0.0f);
    HandplantTilt.Set(0.0f);
    RailLeanAngle = 0.0f;
    RailTime = 0.0f;
    RailOffCenter = 0.0f;
    mSpinRate = 0.0f;
    RailBoardTolScale.RateSlide(0.0f, 0.050000004f);
    ForceNaturalAir = 0;
    CrookedSlideAngle = 0.0f;
    PrevPos = mPosition;
    StuckSec = 0.0f;
}
#endif

//100%
INCLUDE_ASM("ai/motion/railslidemotion", setCrookedAngle__16cRailslideMotionRC8t4Vector);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
/** Takes over how far the board is turned out of the rail's direction, 45 degrees at most. */
void cRailslideMotion::setCrookedAngle(const t4Vector& railnorm)
{
    t4Vector upnorm = getRailUpNorm(railnorm);
    t4Vector sidenorm = Vec3Cross(upnorm, railnorm);
    CrookedSlideAngle = ATan2F(Vec4Dot(getFront(), sidenorm), Vec4Dot(getFront(), railnorm));
    float maxAngle = deg2rad(45.0f);
    CrookedSlideAngle = bracket(-maxAngle, CrookedSlideAngle, maxAngle);
}
#endif

//100%
INCLUDE_ASM("ai/motion/railslidemotion", step__16cRailslideMotion);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// step's static kRailGravity(0, 0, -980, 0) and the flag that it has been set, by the names the retail data has.
extern int cRailslideMotion_step_kRailGravitySet;
extern t4Vector cRailslideMotion_step_kRailGravity;

/** v * k, but at least lo. */
static inline float scaleAtLeast(float v, float k, float lo)
{
    float r = lo;
    if (!(v < lo / k))
        r = v * k;
    return r;
}

/**
 * Slides one tick along the rail: holds the board to it, turns the speed into its direction and lets the rider slip off
 * to the side unless the player balances. A board that is off the rail gets a push away from it.
 */
void cRailslideMotion::step()
{
    if (getControlState() == CS_UberGrind)
        CrookedSlideAngle = 0.0f;
    float lenv = Vec4Length(mVelocity);
    if (TerminalVelocity < lenv)
        mVelocity *= TerminalVelocity / lenv;
    float dt = mTimeScale * kUpdateTime;
    ForceNaturalAir = 1; // until the board is found on the rail
    RidingFlexRail = false;

    t4Vector& pos = mAnimModel->SkelPoses[mBoneBoardRoot].pos;
    tIntersectInfo ti;
    if (mOverlapList->splineIntersect(pos, &ti, 1, 300.0f)) {
        if (ti.Inst) {
            cInstanceNode* activeNode = ti.Inst->m_pActiveNode;
            if (activeNode && activeNode->isFlexRail())
                RidingFlexRail = true;
        }
        if (ti.Spline)
            SplineID = ti.Spline->m_RID;
        else
            SplineID = 0xFFFFFFFF;
        if (ti.Inst) {
            cInstanceNode* activeNode = ti.Inst->m_pActiveNode;
            if (activeNode)
                activeNode->updateIntersectInfo(ti);
        }
        mSurfaceType = ti.Stype;
        PC_HOOK(track_ground_fx, static_cast<cRider*>(this), &ti); // PC: Tricky moving ground (pc/tracks)
        mGroundContactPoint = ti.Ipos;
        GroundVelocity = ti.Ivel;

        // 1 at 40 km/h
        float railspeedfactor = scaleAtLeast(Vec4Length(mVelocity), 1.0f / kph2cps(40.0f), 0.5f);
        float railspeedfactor2 = railspeedfactor * railspeedfactor;
        if (RailTime < kRailCorrectionTime)
            RailBoardTolScale.cur = 2.0f;
        if (isRailBoardIntersect(ti.Ipos, ti.Inorm)) {
            ForceNaturalAir = 0;
            RailTime += dt;
            t4Vector netvelocity = mVelocity - GroundVelocity;
            float railspeed = Vec4Dot(netvelocity, ti.Inorm);
            if (railspeed < 0.0f) {
                railspeed = -railspeed;
                ti.Inorm *= -1.0f;
            }
            RailNorm = ti.Inorm;

            // Up or down to the rail, and the speed into its direction.
            t4Vector drail = ti.Ipos - pos;
            float maxUpCorrection = dt * 1000.0f;
            float dSide = Vec4Dot(getSide(), drail);
            float upCorrection = Vec4Dot(drail, getUp());
            upCorrection = bracket(-maxUpCorrection, upCorrection, maxUpCorrection);
            mPosition += getUp() * upCorrection;
            t4Vector railvelocity = ti.Inorm * railspeed;
            float velocityCorrection = dt * 30.0f;
            float velLenBefore = Vec4Length(netvelocity);
            netvelocity =
                railvelocity * velocityCorrection + netvelocity * (1.0f - velocityCorrection);
            float velLenAfter = Vec4Length(netvelocity);
            if (velLenAfter > 0.001f)
                netvelocity *= velLenBefore / velLenAfter;
            mVelocity = netvelocity + GroundVelocity;

            if (cRailslideMotion_step_kRailGravitySet == 0) {
                cRailslideMotion_step_kRailGravity.x = 0.0f;
                cRailslideMotion_step_kRailGravity.y = 0.0f;
                cRailslideMotion_step_kRailGravity.z = -980.0f;
                cRailslideMotion_step_kRailGravity.w = 0.0f;
                cRailslideMotion_step_kRailGravitySet = 1;
            }
            const float kRailFriction = 0.0f;
            t4Vector F =
                ti.Inorm * Vec4Dot(cRailslideMotion_step_kRailGravity, ti.Inorm) - railvelocity * kRailFriction;
            float boostWarp = mBoostStrength;
            if (boostWarp > 0.0f) {
                float boostSpeed = boostWarp * (railspeed > 0.0f ? kBoostWarpRailSpeed : -kBoostWarpRailSpeed);
                F += ti.Inorm * boostSpeed;
            }
            if (ti.Inst) {
                cInstanceNode* activeNode = ti.Inst->m_pActiveNode;
                if (activeNode)
                    activeNode->applyForce(ti, cRailslideMotion_step_kRailGravity - railvelocity * kRailFriction);
            }
            mVelocity += F * dt;
            mPosition += mVelocity * dt;

            // Across the rail: the player's balance against the slip, both upside down below a rail.
            float railOffCorrectionRate = bracket(0.5f, railspeedfactor, 2.0f) * 180.0f;
            float offCorrection = (getUp().z < 0.0f ? -RailBalance.cur : RailBalance.cur) * railOffCorrectionRate;
            bool isverticalrail = AbsF(ti.Inorm.z) > 0.92f;
            float railSlideOffConst;
            if (RailTime < kRailCorrectionTime || isverticalrail) {
                railSlideOffConst = -5.0f;
            } else {
                railSlideOffConst = kRailSlideOffRate5050;
                if (RailslideMode == kRSM_FS || RailslideMode == kRSM_BS)
                    railSlideOffConst = kRailSlideOffRateFSBS;
                bool isHardRail = ti.Spline && (ti.Spline->m_iFlags & 4);
                if (isHardRail)
                    railSlideOffConst *= kHardRailBalFactor;
                else if (AbsF(dSide) < kRailAutoCorrectZone)
                    railSlideOffConst = MinOf(railSlideOffConst, -1.0f);
                float balance = getStatInterface()->getBalanceAttrib(mAIIndex, mStatsIndex);
                railSlideOffConst *= 1.0f / (balance * (kBAL_RailBalanceHi - 1.0f) + 1.0f);
            }
            const float kMinApparentSide = 20.0f;
            float aside = dSide;
            if (railSlideOffConst >= 0.0f)
                aside = bracket(-kMinApparentSide, dSide, kMinApparentSide);
            offCorrection -= aside * (railSlideOffConst * bracket(1.0f, 1.0f / railspeedfactor2, 4.0f));
            if (getUp().z < 0.0f && AbsF(dSide) < kMinApparentSide) {
                if (dSide > 0.0f)
                    offCorrection = MinOf(offCorrection, -360.0f);
                else
                    offCorrection = MaxOf(offCorrection, 360.0f);
            }
            mPosition += getSide() * (offCorrection * dt);

            // The pose: leaning over the rail, and turned out of its direction.
            float desLean, desCrooked;
            if (RailslideMode == kRSM_FS || RailslideMode == kRSM_BS) {
                RailOffCenter = bracket(-1.0f, dSide * (1.0f / 70.0f), 1.0f);
                desLean = RailOffCenter * deg2rad(30.0f);
                float maxCrooked = deg2rad(40.0f);
                desCrooked = bracket(-maxCrooked, CrookedSlideAngle, maxCrooked);
            } else {
                RailOffCenter = bracket(-1.0f, dSide * (1.0f / 30.0f), 1.0f);
                desLean = RailOffCenter * deg2rad(20.0f);
                float maxCrooked = deg2rad(20.0f);
                desCrooked = bracket(-maxCrooked, CrookedSlideAngle, maxCrooked);
            }
            if (getUp().z < 0.0f)
                desLean = -desLean;
            RailLeanAngle = rateslide(RailLeanAngle, desLean, dt * 300.0f);
            float s, c;
            fSinCos(RailLeanAngle, s, c);
            t4Vector upnorm = getRailUpNorm(ti.Inorm);
            mGroundNormal = upnorm;
            t4Vector sidenorm = Vec3Cross(upnorm, ti.Inorm);
            t4Vector targetup = upnorm * c + sidenorm * s;
            float csas, csac;
            fSinCos(desCrooked, csas, csac);
            t4Vector newside = sidenorm * csac - ti.Inorm * csas;
            t4Vector targetfront = Vec4Normalize(Vec3Cross(newside, targetup));
            const float kRailOrientRateFactor = 1.0f;
            const float kRailOrientRateFactorBig = 15.0f;
            const float kRailOrientMaxRate = 1.0e10f;
            float r = Vec4Dot(targetfront, getFront()) * 0.5f + 0.5f; // 1 when the rider faces that way already
            alignRiderAxis(targetup, targetfront,
                           (r * kRailOrientRateFactorBig + (1.0f - r) * kRailOrientRateFactor) * mTimeScale,
                           kRailOrientMaxRate);
        } else {
            // Away from the rail: straight, or if the rider moves toward it across the way the rider goes.
            t4Vector fromRail = pos - ti.Ipos;
            t4Vector pushDir;
            float len = Vec4Length(fromRail);
            if (len < 0.001f) {
                pushDir = ti.Inorm;
            } else {
                pushDir = fromRail / len;
                if (AbsF(Vec4Dot(pushDir, ti.Inorm)) > 0.5f)
                    pushDir = ti.Inorm;
            }
            float pushSpeed = Vec4Dot(mVelocity, pushDir);
            if (pushSpeed < 0.0f) {
                float speed = Vec4Length(mVelocity);
                if (speed < 0.001f) {
                    pushDir = ti.Inorm;
                } else {
                    t4Vector across = pushDir - mVelocity * (pushSpeed / speed);
                    float acrossLen = Vec4Length(across);
                    if (acrossLen > 0.001f)
                        pushDir = across / acrossLen;
                    else
                        pushDir = mVelocity / speed;
                }
            }
            mVelocity += pushDir * kph2cps(10.0f);
        }
    }
    updateOrientationImplicit();
}
#endif

//100%
INCLUDE_ASM("ai/motion/railslidemotion", getRailUpNorm__16cRailslideMotionRC8t4Vector);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/** What is up on this rail: the sky's side of it, and on a vertical one the rider's own, turned by the lean. */
t4Vector cRailslideMotion::getRailUpNorm(const t4Vector& railnorm)
{
    float s, c;
    fSinCos(RailLeanAngle, s, c);
    bool isverticalrail = AbsF(railnorm.z) > 0.92f;
    t4Vector upnorm;
    if (!isverticalrail) {
        upnorm = Vec4Normalize(t4vect_ZAxis - railnorm * railnorm.z);
        if (Vec4Dot(upnorm, getUp()) < 0.0f)
            upnorm *= -1.0f;
    } else {
        t4Vector a = Vec4Normalize(Vec3Cross(getUp(), railnorm));
        t4Vector b = Vec3Cross(railnorm, a);
        upnorm = b * c - a * s;
    }
    return upnorm;
}
#endif

//100%
INCLUDE_ASM("ai/motion/railslidemotion", resolve__16cRailslideMotion);
#ifdef SKIP_ASM
struct tUberGrindMasks {
    int v[4];
};
extern tUberGrindMasks kOnRailUberGrindMask;

void cRailslideMotion::resolve()
{
    updateBoundBox(0);
    if (ForceNaturalAir != 0) {
        RailBalance.RateSlide(0.0f, 1.0f / 30.0f);
        applyJumpPop(-1.0f);
    }

    // The rider's spheres that meet objects, then those that meet the terrain. An uber grind hangs the rider elsewhere.
    const unsigned int kOnRailObjectMask = 0x16;
    const unsigned int kOnRailTerrainMask = 0x3;
    tUberGrindMasks uberGrindMask = kOnRailUberGrindMask;
    if (getControlState() == CS_UberGrind) {
        mSphereTree->sphMask = uberGrindMask.v[mRiderHandler->CurrentGrind];
    } else {
        mSphereTree->sphMask = kOnRailObjectMask;
        PC_HOOK(track_rail_spheres, static_cast<cRider*>(this)); // PC: an imported track's rail spheres (pc/tracks)
    }
    checkObjectCollisions(0);
    mSphereTree->sphMask = kOnRailTerrainMask;
    checkTerrainCollisions();
    mSphereTree->sphMask = 0xFFFFFFFF;
    checkOpponentCollisions();
    if (ForceNaturalAir != 0 && getMotionState() == MS_Railslide) {
        setMotionState(MS_Air);
        Lift__9cSSXAudioP6cRider(gSSXAudio, this);
    }
    float lenv = Vec4Length(mVelocity);
    if (TerminalVelocity < lenv)
        mVelocity *= TerminalVelocity / lenv;
}
#endif

//100%
INCLUDE_ASM("ai/motion/railslidemotion", checkTerrainCollisions__16cRailslideMotion);
#ifdef SKIP_ASM
/** Pushes the rider out of the terrain. One who has been stuck for half a second gets 40 km/h forward, along it. */
void cRailslideMotion::checkTerrainCollisions()
{
    if (getControlState() == CS_Reset)
        return;
    tIntersectInfo ti;
    cWorldRider w(mSphereTree, !isHuman());
    float param = mOverlapList->terrainIntersect(w, ti, mWallHint);
    if (param < 0.0f)
        return;
    float dot = Vec4Dot(mGroundNormal, ti.Inorm);
    if (dot < -0.9999f)
        return;
    if (dot < 0.0f)
        ti.Inorm = Vec4Normalize(ti.Inorm - mGroundNormal * dot);

    t4Vector offset = ti.Inorm * 1.1f * param;
    moveFromCollision(offset);
    updateOrientationImplicit();
    t4Vector delPos = PrevPos - mPosition;
    float moved = Vec4Length(delPos);
    PrevPos = mPosition;
    if (2.0f < moved) {
        StuckSec = 0.0f;
    } else {
        StuckSec += kUpdateTime;
        if (0.5f < StuckSec) {
            t4Vector front = getFront();
            float fdot = Vec4Dot(front, ti.Inorm);
            float pushSpeed = kph2cps(40.0f);
            if (fdot < -0.999f) {
                mVelocity = front * pushSpeed;
            } else {
                t4Vector pushDir = front - ti.Inorm * fdot;
                mVelocity = Vec4Normalize(pushDir) * pushSpeed;
            }
        }
    }

    float normVel = Vec4Dot(ti.Inorm * -1.0f, mVelocity);
    if (normVel < 0.0f)
        return;
    t4Vector colDir = Vec4Normalize(mVelocity);
    const float kWallElasticity = 0.5f;
    float newNormVel = normVel * kWallElasticity < kph2cps(1.0f) ? kph2cps(1.0f) : normVel * kWallElasticity;
    mVelocity += ti.Inorm * (normVel + newNormVel);
    tCollideInfo tc;
    tc.Pos = ti.Ipos;
    tc.Direct = colDir;
    tc.Reflect = ti.Inorm;
    tc.Vel = newNormVel;
    reactToCollision(tc, ti.Stype);
}
#endif

//100%
INCLUDE_ASM("ai/motion/railslidemotion", loseFocus__16cRailslideMotion12eMotionState);
#ifdef SKIP_ASM
/** For 0.6 s after a rail the board has to be nearer to the next one to land on it. */
void cRailslideMotion::loseFocus(eMotionState next)
{
    RailBoardTolScale.Set(-0.25f);
    RailBoardTolScale.RateSlide(1.0f, 1.0f / 30.0f);
    RidingFlexRail = false;
}
#endif

//100%
INCLUDE_ASM("ai/motion/railslidemotion", writeToReplayFrame__16cRailslideMotionP15cReplayFramePtr);
#ifdef SKIP_ASM
void cRailslideMotion::writeToReplayFrame(cReplayFramePtr* data)
{
    cRailslideMotionState* r = this;
    data->write((const char*)r, sizeof(cRailslideMotionState));
}
#endif

//100%
INCLUDE_ASM("ai/motion/railslidemotion", readFromReplayFrame__16cRailslideMotionP15cReplayFramePtr);
#ifdef SKIP_ASM
void cRailslideMotion::readFromReplayFrame(cReplayFramePtr* data)
{
    cRailslideMotionState* r = this;
    data->read((char*)r, sizeof(cRailslideMotionState));
}
#endif
