#include "common.h"
#include "ai/rider.h"
#include "ai/ridercollide.h"

#include "ai/ai.h"
#include "ai/airpredictor.h"
#include "ai/rideranim.h"
#include "ai/riderhandler.h"
#include "ai/ridermetrix.h"
#include "ai/surfacetype.h"
#include "animation/animmodel.h"
#include "animation/animsequencer.h"
#include "animation/gameanimmap.h"
#include "animation/rideranimbase.h"
#include "be/beintoption.h"
#include "be/beintstat.h"
#include "bx/bxutil.h"
#include "bx/math3d.h"
#include "camera/trigger/cameratriggerman.h"
#include "eefpu.h"
#include "intersect/intersectinfo.h"
#include "intersect/overlaplist.h"
#include "intersect/riderspheretree.h"
#include "intersect/worldrider.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "minmax.h"
#include "object/instancenode.h"
#include "pc_hook.h"
#include "sound/audiointerface.h"
#include "sound/ssxaudio.h"
#include "units.h"
#include "util/surfprop.h"
#include "world/instancerecord.h"
#include "world/worldrecords.h"

//100%
INCLUDE_ASM("ai/ridercollide", objectIntersect__6cRiderR19cWorldIntersectTypeR14tIntersectInfo);
#ifdef SKIP_ASM
// Something that throws the rider back, not just an obstacle to bump into (name ours).
static inline bool isWall(const tIntersectInfo& ti)
{
    const tCollideSurface* surface = ti.Inst->m_pCollideRecord->meshCollide(ti.Mesh);
    return (surface->Flags & kCollide_Solid) && surface->Bounce != 0.0f;
}

// (name ours)
static inline bool isFacing(const cRider* rider, const tIntersectInfo& ti)
{
    return Vec4Dot(ti.Ipos - rider->mSphereTree->boundCen, ti.Inorm) < 0.0f;
}

/**
 * Picks one hit from everything the rider touches: a wall before anything else, then what the rider is in front of,
 * then the nearest. The ids of all of them are kept for isIntersecting.
 *
 * @return how deep, or -1 for none
 */
float cRider::objectIntersect(cWorldIntersectType& w, tIntersectInfo& ti)
{
    int numVisited = 0;
    tIntersectInfo hits[64];
    int num = mOverlapList->staticObjectIntersect(w, hits, 64, false);
    PC_HOOK(track_object_hits, this, hits, num);  // PC: Tricky's Cracked panes read every hit (pc/tracks/hits.cpp)
    PC_HOOK(jam_object_hits, this, hits, &num);  // PC: a Jam rider's own taken pickups are not hit (pc/net/jampickups)
    if (num == 0)
        return -1.0f;

    if (hits[0].Inst)
        *(mVisitedIds + numVisited++) = hits[0].Inst->m_RID;
    int best = 0;
    float ideal = w.GetIdealParam();
    float bestDist = AbsF(hits[0].Iparam - ideal);
    bool bestIsWall = isWall(hits[0]);
    bool bestIsFacing = isFacing(this, hits[0]);
    for (int i = 1; i < num; i++) {
        if (hits[i].Inst) {
            int j;
            for (j = 0; j < numVisited; j++) {
                if (*(mVisitedIds + j) == hits[i].Inst->m_RID)
                    break;
            }
            if (j >= numVisited)
                *(mVisitedIds + numVisited++) = hits[i].Inst->m_RID;
        }

        float dist = AbsF(hits[i].Iparam - ideal);
        bool wall = isWall(hits[i]);
        if (wall && !bestIsWall) {
            best = i;
            bestDist = dist;
            bestIsWall = true;
            continue;
        } else if (bestIsWall && !wall) {
            continue;
        }
        bool facing = isFacing(this, hits[i]);
        if (facing && !bestIsFacing) {
            best = i;
            bestDist = dist;
            bestIsFacing = true;
            continue;
        } else if (bestIsFacing && !facing) {
            continue;
        }
        if (dist < bestDist) {
            best = i;
            bestDist = dist;
            continue;
        }
        if (dist == bestDist && orderIntersectInfo(hits[i], hits[best]))
            best = i;
    }
    ti = hits[best];

    // Between walls: away from all of them.
    if (num >= 2) {
        t4Vector sum = t4vect_Zero;
        for (int i = 0; i < num; i++) {
            if (isWall(hits[i]))
                sum += hits[i].Inorm;
        }
        float length = Vec4Length(sum);
        if (length > 0.001f)
            ti.Inorm = sum / length;
    }
    *(mVisitedIds + numVisited) = kInvalidRID;
    if (ti.Inst && ti.Inst->m_pActiveNode)
        ti.Inst->m_pActiveNode->updateIntersectInfo(ti);
    return ti.Iparam;
}
#endif

//100%
INCLUDE_ASM("ai/ridercollide", checkObjectCollisions__6cRiderPC8t4Vector);
#ifdef SKIP_ASM
/**
 * Runs into the objects in the way, and through the ones that only have a script.
 *
 * @param grndNorm  the ground's normal: the rider is pushed along the ground, not into it or off it. 0 for none; the
 *                  rider's own, when valid, comes first.
 */
void cRider::checkObjectCollisions(const t4Vector* grndNorm)
{
    tIntersectInfo ti;
    tCollideInfo tc;
    if (getControlState() == CS_Reset)
        return;
    checkRailBodyCollisions();
    cWorldRider w(mSphereTree, true);
    float param = objectIntersect(w, ti);
    if (param >= 0.0f) {
        if (isGroundNormalValid())
            grndNorm = &mGroundNormal;
        if (grndNorm) {
            t4Vector norm = ti.Inorm - Vec4Dot(ti.Inorm, *grndNorm) * *grndNorm;
            float length = Vec4Length(norm);
            if (length < 0.001f)
                ti.Inorm = *grndNorm;
            else
                ti.Inorm = norm / length;
        } else if (getMotionState() == MS_Railslide) {
            // Only along the rail.
            const t4Vector& railNorm = mRiderHandler->RailNorm;
            if (Vec4Dot(ti.Inorm, railNorm) > 0.0f)
                ti.Inorm = railNorm;
            else
                ti.Inorm = -1.0f * railNorm;
        }
        float normVel = Vec4Dot(-1.0f * ti.Inorm, mVelocity - ti.Ivel) >= 0.0f
                            ? Vec4Dot(-1.0f * ti.Inorm, mVelocity - ti.Ivel)
                            : 0.0f;
        tc.Pos = ti.Ipos;
        tc.Direct = Vec4Normalize(mVelocity);
        tc.Reflect = ti.Inorm;
        tc.Vel = normVel;

        // The object's script gets the hit after the riders' update (cRider::update).
        if ((ti.Inst->m_pCollideRecord->meshCollide(ti.Mesh)->Flags & kCollide_Script)
            && !(ti.Inst->m_iFlags & tInstanceRecord::kMadeInGame)) {
            CollideIntersectInfo = ti;
            CollideInfo = tc;
        }
        PC_HOOK(object_hit, this, &ti, &tc); // PC: SSX 2000's collide script before the response (pc/tracks)
        if (ti.Inst->m_pCollideRecord->meshCollide(ti.Mesh)->Flags & kCollide_Solid)
            doObjectCollision(ti.Inst, tc, ti, param);
        if (!(ti.Inst->m_iFlags & tInstanceRecord::kMadeInGame))
            gSSXAudio->CollisionSound(this, ti.Inst, ti.Mesh);
    }
    gCamTriggerMan.checkCollisions(*this);
}
#endif

//100%
INCLUDE_ASM("ai/ridercollide", doObjectCollision__6cRiderP15tInstanceRecordRC12tCollideInfoRC14tIntersectInfof);
#ifdef SKIP_ASM
// Has the predictor look where the rider comes down (name ours).
static inline void launchIntoAir(cRider* rider)
{
    t4Vector* pos = rider->getPosition();
    t4Vector* vel = rider->getVelocity();
    rider->mAirPredictor->startLaunchIntoAir(*pos, *vel, rider->TerminalVelocity);
}

// (name ours)
static inline float AtLeast(float v, float lo)
{
    return v <= lo ? lo : v;
}

static inline float AtMost(float v, float hi)
{
    return v <= hi ? v : hi;
}

/** Bounces the rider off an object, or the object off the rider. */
void cRider::doObjectCollision(tInstanceRecord* inst, const tCollideInfo& tc, const tIntersectInfo& ti, float param)
{
    if (getControlState() == CS_Reset)
        return;
    const tCollideSurface* surface = inst->m_pCollideRecord->meshCollide(ti.Mesh);
    float grip = bracket(0.0f, surface->Grip, 1.0f);
    float bounce = surface->Bounce;
    if (bounce == 0.0f) {
        doBump(tc, true);
        return;
    }

    float normVel = Vec4Dot(ti.Inorm, ti.Ivel - mVelocity) >= 0.0f ? Vec4Dot(ti.Inorm, ti.Ivel - mVelocity) : 0.0f;
    cInstanceNode* activeNode = inst->m_pActiveNode;
    if (activeNode == 0 || activeNode->shouldRebound()) {
        moveFromCollision(ti.Inorm * (param * 1.1f));
        if (normVel < 0.0f)
            normVel = 0.0f;
        bounce = normVel + bracket(kph2cps(2.0f), grip * normVel, kph2cps(50.0f));
        if (getMotionState() == MS_Ground)
            turnFromCollision(ti);
        updateOrientationImplicit();
    } else {
        // Something light: it flies off, and the rider loses only a part of the speed.
        float share = 1.0f / (100.0f / bounce + 1.0f);
        float linear = normVel * share;
        float constant = (1.0f - grip) * share;
        bounce = SqrtF(MaxOf(linear * linear - constant, 0.0f)) - linear;
    }

    float upDot = Vec4Dot(getPosedUp(), ti.Inorm);
    if (getMotionState() == MS_Air
        || (getMotionState() == MS_Wipeout && mRiderHandler->WipeoutMotionState == cWipeoutMotion::kWMS_Air)) {
        if (Vec4Length(mVelocity) < kph2cps(30.0f)) {
            float& accum = mImpactAccum2;
            accum += (2.5f - upDot) * (ti.Inorm.z >= 0.2f ? ti.Inorm.z : 0.2f);
        }
    }

    // On the feet out of a jump: jump on.
    int category = mRiderAnim->getCurrentAnimCategory(kSEQR_Body);
    int motionState = getMotionState();
    if (motionState == MS_Air
        && (category == kANCAT_IntoAir || category == kANCAT_AirCycle || category == kANCAT_OutOfAir
            || category == motionState)
        && upDot > 0.3f) {
        t4Vector along = mVelocity - ti.Ivel + ti.Inorm * normVel;
        float speed = Vec4Length(along);
        float pop = kph2cps(10.0f) < bounce - normVel ? bounce - normVel : kph2cps(10.0f);
        float scale = (speed + kph2cps(20.0f)) * 0.5f;
        if (speed <= kph2cps(1.0f))
            scale = scale / kph2cps(1.0f);
        else
            scale = scale / speed;
        along *= scale;
        mVelocity = along + ti.Inorm * pop;
        vibrationBump(normVel);
        if (mRiderAnim->getCurrentAnimID(kSEQR_Body) != kAID_IntoAir
            || mRiderAnim->getCurrentAnimFramePercent(kSEQR_Body) > 0.2f) {
            mSurfaceType = eST_Default;
            flagEventLand(false, kRSM_None, kPM_None, &ti, speed);
            mMetrix->evTakeoff(getFakie(), false);
            setControlState(CS_Void);
            setControlState(CS_Spin);
            mRiderAnim->play(kAID_IntoAir, true, -1.0f);
        }
        launchIntoAir(this);
        return;
    }
    mVelocity += ti.Inorm * bounce;
    reactToCollision(tc, ti.Stype);
}
#endif

//100%
INCLUDE_ASM("ai/ridercollide", reactToCollision__6cRiderRC12tCollideInfoi);
#ifdef SKIP_ASM
/**
 * Knocks the rider down or lets them stumble, after what hit them where and how hard.
 *
 * @param surfaceType  eSurfaceType, eST_Undefined for none
 */
void cRider::reactToCollision(const tCollideInfo& tc, int surfaceType)
{
    if (getControlState() == CS_Reset)
        return;
    mImpactAccum += 1.0f - MaxOf(Vec4Dot(tc.Reflect, mImpulse), 0.0f);
    mImpulse = tc.Reflect;
    if (surfaceType != eST_Undefined && SSXApp->Game->SurfPropCache->getSurfData(surfaceType)->IsResetSurface) {
        checkForReset(false, eAR_ResetSurface);
        return;
    }
    vibrationBump(tc.Vel);
    if (getMotionState() == MS_Wipeout) {
        if (mRiderHandler->WipeoutMotionState == cWipeoutMotion::kWMS_Air)
            launchIntoAir(this);
        cRiderHandler* handler = mRiderHandler;
        handler->IsNewImpact = true;
        handler->LatestImpact = mVelocity;
        return;
    }
    if (getMotionState() == MS_Air)
        launchIntoAir(this);

    float sideDot = Vec4Dot(getPosedSide(), tc.Reflect);
    float frontDot = Vec4Dot(getPosedFront(), tc.Reflect);
    float upDot = Vec4Dot(getPosedUp(), tc.Reflect);
    t4Vector root = getPosedPosition();
    t4Vector offset = tc.Pos - root;
    float height = Vec4Dot(offset, getPosedUp());
    int category = mRiderAnim->getCurrentAnimCategory(kSEQR_Body);
    int anim = kAID_Invalid;
    if (getControlState() != CS_Handplant) {
        if (getMotionState() == MS_Air && tc.Reflect.z > 0.8f) {
            // Came down on something.
            if (category == kANCAT_Uber || category == kANCAT_UberGrind) {
                anim = kAID_WH_NB_LandOnFace2FwdFaceDown;
            } else if (AbsF(frontDot) > AbsF(sideDot) && AbsF(frontDot) > AbsF(upDot)) {
                anim = frontDot < 0.0f ? kAID_WH_LandOnFace2FwdFaceDown : kAID_WH_LandOnBack2FwdFaceUp;
            } else if (AbsF(upDot) > AbsF(sideDot) && AbsF(upDot) > AbsF(frontDot)) {
                if (upDot < 0.0f)
                    anim = kAID_WH_LandOnHead2RollFwd;
                else if (category == kANCAT_Grab || category == kANCAT_Tweak)
                    anim = kAID_WH_LandOnFeet2CartFwd;
            } else {
                anim = sideDot < 0.0f ? kAID_WH_LandOnRight2RollRight : kAID_WH_LandOnLeft2RollLeft;
            }
        } else if (getMotionState() == MS_Air) {
            if (AbsF(frontDot) > AbsF(sideDot) && AbsF(frontDot) > AbsF(upDot)) {
                float minVel = 416.532f; // 15 km/h
                if (minVel < tc.Vel) {
                    if (frontDot < 0.0f) {
                        float speed = Vec4Length(mVelocity);
                        if (height < 60.0f && speed > kHighSpeedCollideThresh) {
                            anim = kAID_WH_AirFromFrontLow2CartFwd;
                        } else {
                            unsigned int pick;
                            if (speed > kHighSpeedCollideThresh)
                                pick = AIrand() % 6;
                            else
                                pick = AIrand() % 3;
                            if (pick == 0)
                                anim = kAID_WH_AirFromFront2FwdFaceUp;
                            else if (pick == 1)
                                anim = kAID_WH_AirFromFront2BwdFaceUp;
                            else if (pick == 2)
                                anim = kAID_WH_AirFromFront2BwdFaceDown;
                            else if (pick == 3)
                                anim = kAID_WH_AirFromFront2CartBwd;
                            else
                                anim = kAID_WH_AirFromFront2RollBwd;
                        }
                    } else {
                        anim = (AIrand() & 1) == 0 ? kAID_WH_AirFromBack2RollFwd : kAID_WH_AirFromBack2FwdFaceDown;
                    }
                }
            } else if (AbsF(upDot) > AbsF(sideDot) && AbsF(upDot) > AbsF(frontDot)) {
                if (upDot < 0.0f)
                    anim = kAID_WH_LandOnHead2RollFwd;
                else if (category >= kANCAT_Grab && category <= kANCAT_UberGrind)
                    anim = kAID_WH_LandOnFeet2CartFwd;
            } else {
                float minVel = 833.33765f; // 30 km/h
                if (minVel < tc.Vel)
                    anim = sideDot < 0.0f ? kAID_WH_AirFromRight2RollLeft : kAID_WH_AirFromLeft2RollRight;
            }
            if (anim != kAID_Invalid && (category == kANCAT_Uber || category == kANCAT_UberGrind))
                anim = kAID_WH_NB_LandOnFace2FwdFaceDown;
        } else {
            // On the ground, from 50 km/h or from 75 to the side; less on a slope or against something steep.
            float tolerance = bracket(0.2f, getUp().z + 1.0f - AbsF(tc.Reflect.z), 1.4f);
            if (AbsF(frontDot) > AbsF(sideDot) && AbsF(frontDot) > AbsF(upDot)) {
                if (tc.Vel > tolerance * 1388.8809f) {
                    if (frontDot < 0.0f) {
                        float speed = Vec4Length(mVelocity);
                        if (height < 60.0f && speed > kHighSpeedCollideThresh) {
                            anim = kAID_WH_GrndFromFrontLow2CartFwd;
                        } else {
                            unsigned int pick;
                            if (speed > kHighSpeedCollideThresh)
                                pick = AIrand() % 6;
                            else
                                pick = AIrand() % 3;
                            if (pick == 0)
                                anim = kAID_WH_GrndFromFront2FwdFaceUp;
                            else if (pick == 1)
                                anim = kAID_WH_GrndFromFront2BwdFaceUp;
                            else if (pick == 2)
                                anim = kAID_WH_GrndFromFront2BwdFaceDown;
                            else if (pick == 3)
                                anim = kAID_WH_GrndFromFront2CartBwd;
                            else
                                anim = kAID_WH_GrndFromFront2RollBwd;
                        }
                    } else {
                        anim = (AIrand() & 1) == 0 ? kAID_WH_GrndFromBack2RollFwd : kAID_WH_GrndFromBack2FwdFaceDown;
                    }
                }
            } else if (AbsF(upDot) > AbsF(sideDot) && AbsF(upDot) > AbsF(frontDot)) {
            } else if (tc.Vel > tolerance * 2083.2273f) {
                anim = sideDot < 0.0f ? kAID_WH_GrndFromRight2RollLeft : kAID_WH_GrndFromLeft2RollRight;
            }
        }
    }
    if (anim != kAID_Invalid)
        flagEventWipeout(anim, false, surfaceType, &tc);
    else
        doBump(tc, true);
}
#endif

//100%
INCLUDE_ASM("ai/ridercollide", moveFromCollision__6cRiderRC8t4Vector);
#ifdef SKIP_ASM
void cRider::moveFromCollision(const t4Vector& offset)
{
    mPosition += offset;
    mModelOffset += offset;
    mSphereTree->ApplyOffset(offset);
    mBoundsMin += offset;
    mBoundsMax += offset;
}
#endif

//100%
INCLUDE_ASM("ai/ridercollide", turnFromCollision__6cRiderRC14tIntersectInfo);
#ifdef SKIP_ASM
// Applied before the rotation there is (name ours).
static inline void turnAbout(t4Vector& rotation, const t4Vector& axis, float angle)
{
    rotation = QuatMul(rotation, AxisAngle(axis, angle));
}

// Turns the rider away from a wall by up to 20 degrees at a time.
void cRider::turnFromCollision(const tIntersectInfo& ti)
{
    // Along the wall, and away from it, both level with the rider.
    t4Vector along = Vec4Normalize(Vec3Cross(getUp(), ti.Inorm));
    t4Vector away = Vec3Cross(getUp(), along);
    float alongDot = Vec4Dot(getFront(), away);
    float awayDot = Vec4Dot(getFront(), along);
    float angle = ATan2F(awayDot, alongDot);
    float target = deg2rad(110.0f);
    float maxTurn = deg2rad(20.0f);
    float turn;
    if (angle > 0.0f)
        turn = bracket(0.0f, target - angle, maxTurn);
    else
        turn = bracket(-maxTurn, -target - angle, 0.0f);
    if (turn != 0.0f)
        turnAbout(mRotation, getUp(), -turn);
}
#endif

//100%
INCLUDE_ASM("ai/ridercollide", updateCollideInfo__6cRider);
#ifdef SKIP_ASM
void cRider::updateCollideInfo()
{
    mSphereTree->Update1();
}
#endif

//100%
INCLUDE_ASM("ai/ridercollide", checkRailBoardCollisions__6cRider);
#ifdef SKIP_ASM
// The directions of a bone's axes: for the board its length, its way across and its top (names ours).
static inline t4Vector boneXAxis(const tPose& bone)
{
    return t4Vector(1.0f - 2.0f * (bone.Q.y * bone.Q.y + bone.Q.z * bone.Q.z),
                    2.0f * (bone.Q.x * bone.Q.y + bone.Q.w * bone.Q.z),
                    2.0f * (bone.Q.x * bone.Q.z - bone.Q.w * bone.Q.y), 0.0f);
}

static inline t4Vector boneYAxis(const tPose& bone)
{
    return t4Vector(2.0f * (bone.Q.y * bone.Q.x - bone.Q.w * bone.Q.z),
                    1.0f - 2.0f * (bone.Q.z * bone.Q.z + bone.Q.x * bone.Q.x),
                    2.0f * (bone.Q.y * bone.Q.z + bone.Q.w * bone.Q.x), 0.0f);
}

static inline t4Vector boneZAxis(const tPose& bone)
{
    return t4Vector(2.0f * (bone.Q.z * bone.Q.x + bone.Q.w * bone.Q.y),
                    2.0f * (bone.Q.z * bone.Q.y - bone.Q.w * bone.Q.x),
                    1.0f - 2.0f * (bone.Q.x * bone.Q.x + bone.Q.y * bone.Q.y), 0.0f);
}

/** Puts the rider on a rail the board touches. */
bool cRider::checkRailBoardCollisions()
{
    tIntersectInfo ti;
    if (!isRailLandSuccess(ti))
        return false;

    // Go the rail's way: at least 20 km/h, but not faster than now.
    float railVel = Vec4Dot(mVelocity, ti.Inorm);
    if (railVel < 0.0f) {
        railVel = -railVel;
        ti.Inorm *= -1.0f;
    }
    railVel = AtLeast(railVel, kph2cps(20.0f));
    float speed = AtMost(Vec4Length(mVelocity), railVel);
    t4Vector delVel = mVelocity;
    mVelocity = ti.Inorm * speed;
    mVelocity.z = mVelocity.z * 0.1f;
    delVel = mVelocity - delVel;
    if (ti.Inst != 0) {
        cInstanceNode* activeNode = ti.Inst->m_pActiveNode;
        if (activeNode != 0)
            activeNode->applyForce(ti, delVel * -1.0f);
    }

    // How the board lies on it.
    const tPose* board = &mAnimModel->getSkelPose()[mBoneBoardRoot];
    t4Vector boardSide = boneXAxis(*board);
    t4Vector boardUp = boneZAxis(*board);
    float sideDot = Vec4Dot(boardSide, ti.Inorm);
    float upDot = Vec4Dot(boardUp, ti.Inorm);
    float angle = ATan2F(upDot, sideDot);
    int prevMode = RailslideMode;
    if (getControlState() == CS_BoardPress) {
        if (IsRidingFakie == 0)
            RailslideMode = kRSM_Riding;
        else
            RailslideMode = kRSM_Fakie;
    } else if (PressMode != kPM_None) {
        if (AbsF(angle) > deg2rad(90.0f))
            RailslideMode = kRSM_Fakie;
        else
            RailslideMode = kRSM_Riding;
    } else if (getControlState() == CS_UberGrind) {
        RailslideMode = kRSM_FS;
    } else {
        t4Vector boardFront = boneYAxis(*board);
        if (boardFront.z < 0.0f) {
            if (upDot < 0.0f)
                RailslideMode = kRSM_BS;
            else
                RailslideMode = kRSM_FS;
        } else if (AbsF(angle) > deg2rad(150.0f)) {
            RailslideMode = kRSM_Fakie;
        } else if (AbsF(angle) < deg2rad(30.0f)) {
            RailslideMode = kRSM_Riding;
        } else if (angle < -deg2rad(30.0f)) {
            RailslideMode = kRSM_BS;
        } else {
            RailslideMode = kRSM_FS;
        }
    }

    mSurfaceType = ti.Stype;
    if (getMotionState() == MS_Air) {
        flagEventLand(false, RailslideMode, PressMode, &ti, speed);
    } else {
        flagEventBoostPowerUp(1, mMetrix->evLand(getFakie(), false, RailslideMode, PressMode));
    }
    gSSXAudio->mRailType = ti.Stype;
    setMotionState(MS_Railslide);
    if (getControlState() == CS_Cruise || getControlState() == CS_NaturalAir || getControlState() == CS_Spin
        || getControlState() == CS_Handplant) {
        bool isFromAir = false;
        if (getControlState() == CS_Spin || getControlState() == CS_NaturalAir)
            isFromAir = true;
        setControlState(CS_Void);
        doRailslideModeOrientation();
        int pressMode = PressMode;
        if (pressMode != kPM_None) {
            if (pressMode == kPM_Nose)
                mRiderAnim->play(kAID_NoseLand, false, -1.0f);
            else
                mRiderAnim->play(kAID_TailLand, false, -1.0f);
            setControlState(CS_BoardPress);
        } else {
            mRiderHandler->playGainFocusAnim(isFromAir);
            setControlState(CS_Railslide);
        }
    } else if (prevMode != RailslideMode) {
        if (prevMode == kRSM_FS) {
            rotateOrientation(getUp(), 1.5707964f);
            mRiderAnim->changeHeadingOffset(1.5707964f);
            mRiderAnim->setHeadingOffset(0.0f);
        } else if (prevMode == kRSM_BS) {
            rotateOrientation(getUp(), -1.5707964f);
            mRiderAnim->changeHeadingOffset(-1.5707964f);
            mRiderAnim->setHeadingOffset(0.0f);
        }
        doRailslideModeOrientation();
    }
    mRiderHandler->setCrookedAngle(ti.Inorm);
    return true;
}
#endif

//100%
INCLUDE_ASM("ai/ridercollide", checkRailBodyCollisions__6cRider);
#ifdef SKIP_ASM
/** Pushes the rider off a rail that is not under the board but in the way. */
bool cRider::checkRailBodyCollisions()
{
    if (getMotionState() == MS_Railslide)
        return false;
    const tPose* hips = &mAnimModel->getSkelPose()[mBoneHips];
    const t4Vector& spine = boneYAxis(*hips);
    tIntersectInfo ti;
    if (!mOverlapList->splineIntersect(hips->P, &ti, 1, 300.0f))
        return false;

    // Not one that is behind the rider ...
    float speed = Vec4Length(mVelocity);
    if (speed > 0.001f) {
        float ahead = Vec4Dot(ti.Ipos - hips->P, mVelocity);
        if (ahead < speed * -0.2f)
            return false;
    }
    // ... nor one that misses the body, half a metre up and down and as thick.
    float along = bracket(-50.0f, Vec4Dot(spine, ti.Ipos - hips->P), 50.0f);
    t4Vector delta = hips->P + spine * along - ti.Ipos;
    if (Vec4Length(delta) > 50.0f)
        return false;
    tIntersectInfo landInfo;
    if (isRailLandSuccess(landInfo))
        return false;

    float railVel = Vec4Dot(mVelocity, ti.Inorm);
    if (railVel < 0.0f) {
        railVel = -railVel;
        ti.Inorm *= -1.0f;
    }
    if (ti.Inst != 0) {
        cInstanceNode* activeNode = ti.Inst->m_pActiveNode;
        if (activeNode != 0)
            activeNode->updateIntersectInfo(ti);
    }
    tCollideInfo tc;
    tc.Pos = ti.Ipos;
    tc.Direct = Vec4Normalize(mVelocity);
    tc.Vel = railVel;

    // Away from the rail, square to it and to the ground.
    t4Vector norm = hips->P - ti.Ipos;
    Vec4SubInPlaceSetReorder(norm, ti.Inorm * Vec4Dot(norm, ti.Inorm));
    if (isGroundNormalValid())
        Vec4SubInPlaceSetReorder(norm, mGroundNormal * Vec4Dot(norm, mGroundNormal));
    float length = Vec4Length(norm);
    if (length < 0.001f)
        norm = ti.Inorm;
    else
        norm /= length;
    tc.Reflect = norm;
    float distance = Vec4Dot(delta, norm);
    if (distance < 50.0f)
        moveFromCollision(norm * (50.0f - distance));

    t4Vector prevVelocity = mVelocity;
    float push = MaxOf(Vec4Dot(norm, ti.Ivel - mVelocity), 0.0f) + kph2cps(2.0f);
    mVelocity += norm * push;
    t4Vector force = (prevVelocity - mVelocity) * (float)SSXApp->TimerHz;
    if (ti.Inst != 0) {
        cInstanceNode* activeNode = ti.Inst->m_pActiveNode;
        if (activeNode != 0)
            activeNode->applyForce(ti, force);
    }
    if (getMotionState() == MS_Ground) {
        ti.Inorm = norm;
        turnFromCollision(ti);
        updateOrientationImplicit();
    }
    reactToCollision(tc, ti.Stype);
    return true;
}
#endif

//100%
INCLUDE_ASM("ai/ridercollide", checkHandplantCollisions__6cRiderb);
#ifdef SKIP_ASM
// Matched by peak3project (github.com/peak3project/ssx3).
/** Starts a handplant on an edge in front of the rider. */
bool cRider::checkHandplantCollisions(bool isTransThrough)
{
    mRiderHandler->setCheatInput(cCheatFX::kCheatInput_Handplant);
    if (getMotionState() == MS_Air) {
        float maxFall = kph2cps(-20.0f);
        if (mVelocity.z < maxFall)
            return false;
        if (getPosedUp().z < 0.0f)
            return false;
        int category = mRiderAnim->getCurrentAnimCategory(kSEQR_Body);
        if (category == kANCAT_Grab || category == kANCAT_Tweak || category == kANCAT_Uber)
            return false;
    }

    // Is there an upright rail three metres ahead?
    float speed = Vec4Length(mVelocity);
    t4Vector dir;
    tIntersectInfo ti;
    if (speed > kph2cps(1.0f))
        dir = mVelocity / speed;
    else
        dir = getFront();
    t4Vector probePos = mPosition + dir * 300.0f;
    if (!mOverlapList->splineIntersect(probePos, &ti, 2, 300.0f))
        return false;
    if (AbsF(ti.Inorm.z) > 0.9f)
        return false;
    t4Vector delta = ti.Ipos - probePos;
    if (Vec4Length(delta) > 300.0f)
        return false;
    delta = ti.Ipos - mPosition;
    if (Vec4Dot(mVelocity, delta) < 0.0f)
        return false;

    speed = MaxOf(speed, kph2cps(10.0f));
    float speedRatio = bracket(0.5f, kph2cps(50.0f) / speed, 1.5f);
    float enterSec = speedRatio * 0.5f;
    if (Vec4Dot(ti.Inorm, mVelocity) < 0.0f)
        ti.Inorm *= -1.0f;
    setControlState(CS_Void);
    mRiderHandler->cHandplantMotion::init(enterSec, ti);
    mRiderHandler->cHandplantControl::init(enterSec, ti, mRiderHandler->IsToeside);
    setControlState(CS_Handplant);
    setMotionState(MS_Handplant);
    return true;
}
#endif

//100%
INCLUDE_ASM("ai/ridercollide", checkOpponentCollisions__6cRider);
#ifdef SKIP_ASM
/** Keeps the riders apart, and lands this one's punches. */
void cRider::checkOpponentCollisions()
{
    bool isNotPunching = false;
    float mass = getMass();
    if (mRiderAnim->getCurrentAnimCategory(kSEQR_Graft) != kANCAT_Punch
        || mRiderAnim->getCurrentAnimSequence(kSEQR_Graft)->isEventSet(1)
        || !mRiderAnim->getCurrentAnimSequence(kSEQR_Graft)->isEventSet(0))
        isNotPunching = true;

    for (int i = 0; i < 6; i++) {
        if (!mRelations[i].mValid)
            continue;
        cRider* other = SSXApp->Game->AI->Riders[i];
        if (other->mIsActor)
            continue;
        if (PC_HOOK_HANDLED(net_contact_off, this, other)) // PC: online, a ghosted pair (pc/net/format.cpp)
            continue;
        sRiderPair* otherPair = &other->mRelations[mAIIndex];

        // Two that overlap push each other apart, once a tick for the pair.
        if (otherPair->OverlapTick < AITick()) {
            sRiderPair* pair = &mRelations[other->mAIIndex];
            pair->OverlapTick = AITick();
            otherPair->OverlapTick = AITick();
            t4Vector offset;
            t4Vector pos;
            if (mSphereTree->IsRiderCollision(*other->mSphereTree, offset, pos)) {
                float otherMass = other->getMass();
                t4Vector push = offset * -0.55f;
                t4Vector otherPush = offset * 0.55f;
                if (isGroundNormalValid())
                    push -= mGroundNormal * Vec4Dot(push, mGroundNormal);
                if (other->isGroundNormalValid())
                    otherPush -= other->mGroundNormal * Vec4Dot(otherPush, other->mGroundNormal);
                moveFromCollision(push);
                other->moveFromCollision(otherPush);
                if (pair->CollideTick < AITick() - 3) {
                    t4Vector norm = Vec4Normalize(offset);
                    float impulse = (Vec4Dot(other->mVelocity, norm) - Vec4Dot(mVelocity, norm)) / (mass + otherMass);
                    doOpponentCollision(other, otherMass * impulse, norm, false);
                    other->doOpponentCollision(this, -mass * impulse, norm, false);
                    pair->CollideTick = AITick();
                    otherPair->CollideTick = AITick();
                }
            }
        }

        if (isNotPunching)
            continue;
        if (otherPair->PunchTick >= AITick() - 3)
            continue;
        if (other->mRiderAnim->getCurrentAnimCategory(kSEQR_Graft) == kANCAT_Block
            && other->mRiderAnim->getCurrentAnimSequence(kSEQR_Graft)->isEventSet(0)
            && !other->mRiderAnim->getCurrentAnimSequence(kSEQR_Graft)->isEventSet(1))
            continue;
        t4Vector toOther = other->mPosition - mPosition;
        float distance = Vec4Length(toOther);
        if (distance > 150.0f)
            continue;
        if (distance < 0.001f)
            continue;
        t4Vector dir = toOther / distance;
        if (!(Vec4Dot(dir, PunchVect) > 0.0f))
            continue;
        float attrib = getStatInterface()->getStrikingAttrib(mAIIndex, mStatsIndex);
        float speed = Vec4Length(mVelocity);
        float strength = (attrib * 3.0001144f + 1.0f) * (PunchStrength + 0.5f) * 599.974f;
        if (0.001f < speed)
            dir = dir * 0.5f + mVelocity * (0.5f / speed);
        other->doOpponentCollision(this, strength, dir, true);
        otherPair->PunchTick = AITick();
    }
}
#endif

//100%
INCLUDE_ASM("ai/ridercollide", doOpponentCollision__6cRiderP6cRiderfR8t4Vectorb);
#ifdef SKIP_ASM
/**
 * Another rider bumps or punches this one.
 *
 * @param delVel   how hard, as a change of speed
 * @param norm     which way it pushes
 */
void cRider::doOpponentCollision(cRider* other, float delVel, t4Vector& norm, bool isPunch)
{
    if (getControlState() == CS_FinishLine)
        return;
    float strength = AbsF(delVel);
    float maxVel = kph2cps(20.0f);
    float vel = bracket(-maxVel, delVel, maxVel);
    t4Vector push = norm * vel;
    if (isGroundNormalValid()) {
        Vec4AddInPlaceSplitNoReorder(mVelocity, push - mGroundNormal * Vec4Dot(push, mGroundNormal));
    } else {
        Vec4AddInPlaceSplitNoReorder(mVelocity, push);
        if (getMotionState() == MS_Air
            || (getMotionState() == MS_Wipeout && mRiderHandler->WipeoutMotionState == cWipeoutMotion::kWMS_Air)) {
            launchIntoAir(this);
            if (Vec4Dot(norm, getUp()) * vel > 0.0f)
                strength = 0.0f;
        }
    }
    if (getMotionState() == MS_Wipeout)
        return;
    if (getControlState() == CS_Reset)
        return;
    if (strength < 39.995327f)
        return;

    float distance = mRelations[other->mAIIndex].mDistance;
    tCollideInfo tc;
    tc.Pos = mPosition + norm * distance;
    tc.Direct = Vec4Normalize(mVelocity);
    tc.Reflect = norm;
    tc.Vel = vel;
    if (cBERules_mRules.getNoKnockDowns())
        strength = 599.974f;
    if (strength > 599.974f) {
        float sideDot = Vec4Dot(getPosedSide(), norm);
        float frontDot = Vec4Dot(getPosedFront(), norm);
        float upDot = Vec4Dot(getPosedUp(), norm);
        int anim;
        if (AbsF(sideDot) < AbsF(frontDot) && AbsF(upDot) < AbsF(frontDot)) {
            if (frontDot < 0.0f) {
                unsigned int pick;
                if (Vec4Length(mVelocity) > kHighSpeedCollideThresh)
                    pick = AIrand() % 6;
                else
                    pick = AIrand() % 3;
                if (pick == 0)
                    anim = kAID_WH_GrndFromFront2FwdFaceUp;
                else if (pick == 1)
                    anim = kAID_WH_GrndFromFront2BwdFaceUp;
                else if (pick == 2)
                    anim = kAID_WH_GrndFromFront2BwdFaceDown;
                else if (pick == 3)
                    anim = kAID_WH_GrndFromFront2CartBwd;
                else
                    anim = kAID_WH_GrndFromFront2RollBwd;
            } else {
                anim = (AIrand() & 1) == 0 ? kAID_WH_GrndFromBack2RollFwd : kAID_WH_GrndFromBack2FwdFaceDown;
            }
        } else if (AbsF(sideDot) < AbsF(upDot) && AbsF(frontDot) < AbsF(upDot)) {
            anim = kAID_WH_GrndFromBack2FwdFaceDown;
        } else if (sideDot < 0.0f) {
            anim = kAID_WH_GrndFromRight2RollLeft;
        } else {
            anim = kAID_WH_GrndFromLeft2RollRight;
        }
        flagEventWipeout(anim, isPunch, 0, &tc);
        if (isPunch)
            flagEventPunchKnockdown(other);
        else
            flagEventBumpKnockdown(other);
    } else {
        doBump(tc, false);
        if (isPunch)
            flagEventPunch(other);
        else
            flagEventBump(other);
    }
}
#endif

//100%
INCLUDE_ASM("ai/ridercollide", doBump__6cRiderRC12tCollideInfob);
#ifdef SKIP_ASM
/** Has the rider stumble: only one who stands on the board and does nothing special. */
void cRider::doBump(const tCollideInfo& tc, bool isSpeak)
{
    if (getMotionState() != MS_Ground && getMotionState() != MS_Railslide)
        return;
    if (getControlState() == CS_BoardPress) {
        mRiderHandler->forceExit();
    } else if (getControlState() != CS_Cruise && getControlState() != CS_Prewind
               && getControlState() != CS_Railslide) {
        return;
    }

    bool isHard = false;
    float frontDot = Vec4Dot(getFront(), tc.Reflect);
    if (frontDot > 0.70710677f) {
        mRiderAnim->play(kAID_BumpFromBehind, false, -1.0f);
    } else if (frontDot < -0.70710677f) {
        mRiderAnim->play(kAID_BumpFromFront, false, -1.0f);
    } else {
        float sideDot = Vec4Dot(getSide(), tc.Reflect);
        if (IsRidingFakie)
            sideDot = -sideDot;
        if (tc.Vel < kph2cps(40.0f) && Vec4Length(mVelocity) > kph2cps(50.0f) && getMotionState() != MS_Railslide) {
            // A glancing blow at speed spins the rider round: up to a turn a second, the way they turn already.
            float spinRate = mSpinRate;
            if (AbsF(spinRate) < 6.2831855f) {
                if (spinRate < 0.0f)
                    mSpinRate += (int)(AIrand() % 3) * -3.1415927f;
                else if (spinRate > 0.0f)
                    mSpinRate += (int)(AIrand() % 3) * 3.1415927f;
                else
                    mSpinRate += ((int)(AIrand() % 5) - 2) * 3.1415927f;
            }
            mRiderAnim->play(sideDot < 0.0f ? kAID_BumpHardFromTS : kAID_BumpHardFromHS, false, -1.0f);
            isHard = true;
        } else {
            mRiderAnim->play(sideDot < 0.0f ? kAID_BumpFromTS : kAID_BumpFromHS, false, -1.0f);
        }
    }
    if (isSpeak)
        cAudioInterface::bxAudio()->SpeakBump(this, isHard);
    setControlState(CS_Bump);
}
#endif

//100%
INCLUDE_ASM("ai/ridercollide", isRailBoardIntersect__6cRiderRC8t4VectorT1);
#ifdef SKIP_ASM
// From lo to hi as t goes from 0 to 1 (name ours).
static inline float blend(float hi, float lo, float t)
{
    return t * hi + (1.0f - t) * lo;
}

/** Whether the board touches a rail that goes through @p railPos in the direction @p railDir. */
bool cRider::isRailBoardIntersect(const t4Vector& railPos, const t4Vector& railDir)
{
    const tPose* board = &mAnimModel->getSkelPose()[mBoneBoardRoot];
    const t4Vector& boardDir = boneXAxis(*board);
    t4Vector boardPos = board->P + mModelOffset;

    // The board is a rod with round ends, bigger than it is: the more so, the higher RailBoardTolScale.
    float tolScale = RailBoardTolScale.cur;
    float radius = blend(50.0f, 30.0f, tolScale);
    float halfLength;
    if (!PressMode)
        halfLength = blend(170.0f, 100.0f, tolScale);
    else
        halfLength = blend(170.0f, 50.0f, tolScale);
    float along = Vec4Dot(boardDir, railPos - boardPos);
    float back = radius - halfLength;
    float front = halfLength - radius;
    t4Vector delta = boardPos + boardDir * bracket(back, along, front) - railPos;
    if (Vec4Length(delta) <= radius)
        return true;

    // Where the board comes nearest to the rail's line, if they aren't parallel.
    float dot = Vec4Dot(railDir, boardDir);
    float sinSquared = 1.0f - dot * dot;
    if (sinSquared < 0.001f)
        return false;
    t4Vector scaled = (boardPos - railPos) / sinSquared;
    along = Vec4Dot(scaled, railDir * dot - boardDir);
    t4Vector probePos = boardPos + boardDir * bracket(back, along, front);
    tIntersectInfo ti;
    if (!mOverlapList->splineIntersect(probePos, &ti, 1, 300.0f))
        return false;
    delta = probePos - ti.Ipos;
    return Vec4Length(delta) <= radius;
}
#endif

//100%
INCLUDE_ASM("ai/ridercollide", isRailLandSuccess__6cRiderR14tIntersectInfo);
#ifdef SKIP_ASM
/** Finds a rail the board can come down on. */
bool cRider::isRailLandSuccess(tIntersectInfo& ti)
{
    if (getMotionState() != MS_Ground && getMotionState() != MS_Air)
        return false;
    const tPose* board = &mAnimModel->getSkelPose()[mBoneBoardRoot];
    t4Vector boardPos = board->P + mModelOffset;
    if (!mOverlapList->splineIntersect(boardPos, &ti, 1, 300.0f))
        return false;
    float speed = Vec4Length(mVelocity);
    if (0.001f < speed) {
        t4Vector toRail = ti.Ipos - boardPos;
        if (Vec4Dot(toRail, mVelocity) < speed * -0.2f)
            return false;
    }

    // Not in the middle of a grab, before it lets go of the board (event 2).
    if (mRiderAnim->getCurrentAnimCategory(kSEQR_Body) == kANCAT_Grab) {
        if (!mRiderAnim->getCurrentAnimSequence(kSEQR_Body)->isEventSet(2)
            && mRiderAnim->getCurrentAnimSequence(kSEQR_Body)->isEventSet(0))
            return false;
    } else if (mRiderAnim->getCurrentAnimCategory(kSEQR_Body) == kANCAT_Tweak
               || mRiderAnim->getCurrentAnimCategory(kSEQR_Body) == kANCAT_Uber) {
        if (!mRiderAnim->getCurrentAnimSequence(kSEQR_Body)->isEventSet(2))
            return false;
    }
    return isRailBoardIntersect(ti.Ipos, ti.Inorm);
}
#endif

//100%
INCLUDE_ASM("ai/ridercollide", isIntersecting__C6cRiderP15tInstanceRecord);
#ifdef SKIP_ASM
bool cRider::isIntersecting(tInstanceRecord* inst) const
{
    int i = 0;
    if (tResourceID(mVisitedIds[0]) != tResourceID::Invalid()) {
        do {
            if (mVisitedIds[i] == inst->m_RID)
                return true;
            i++;
        } while (i < 64 && mVisitedIds[i] != kInvalidRID);
    }
    return false;
}
#endif
