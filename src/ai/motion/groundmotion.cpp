#include "common.h"
#include "minmax.h"
#include "eefpu.h"
#include "vu0.h"
#include "units.h"
#include "pc_hook.h"
#include "ai/ai.h"
#include "ai/motion/groundmotion.h"
#include "ai/rider.h"
#include "ai/rideranim.h"
#include "ai/riderhandler.h"
#include "be/be.h"
#include "be/beintnewrace.h"
#include "be/beintstat.h"
#include "bx/bxutil.h"
#include "bx/cfmgraph.h"
#include "bx/math3d.h"
#include "bx/mathconst.h"
#include "bx/ps2main.h"
#include "intersect/overlaplist.h"
#include "intersect/worldline.h"
#include "intersect/worldrider.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "main/updaterate.h"
#include "object/instancenode.h"
#include "replay/frameptr.h"
#include "sound/audiointerface.h"
#include "sound/ssxaudio.h"
#include "util/surfprop.h"
#include "world/patchrecord.h"

// The tuning of the ride on snow. The names are On Tour's, the values retail's.

// getBoostForce
const float kSlowBoostScalar = 0.4999951f;         // boost and cruising speed off the race courses
const float kAndrewMurphyBoostFactor = 0.1699713f; // push per unit of boost
const float kTrickBoostPowerUp = 5.5f;             // the push of the boost power-up
const float kBoostWarpLeanCancel = 0.92000002f;    // a lean above 1 minus this cancels the boost
const float kBoostWarpWallSpeed = 1052.7748f;      // more push uphill
const float kBoostWarpGroundSpeed = 2350.0f;
const float kGetGoingBoostScalar = 1.0004451f;
const float kPathBoostScalar = 1.0f;
const float kTucBoost = 56.41298f;                 // push of a full crouch

// getSlipForce
const float kACC_SlipForceHi = 1.319414f;          // friction divided by up to this for a rider with full acceleration
const float kBRK_StopForceHi = 1.4621869f;         // brakes times up to this for a rider with full braking
const float kBrakePower = 3.0004208f;              // friction of full brakes
const float kSlidingFriction = 999.96f;            // and their constant drag
const float kUphillFriction = 0.5999583f;
const float kFakieFrictionScalar = 1.1147289f;
const float kImpassableFriction = 34.841446f;

const float kBoostWarpDig = 4.0086374f;            // getDigForce: how much a boost weakens the edges
const float kCrouchTurnRadius = 0.9955681f;        // step: how much a crouch widens a turn
const float kBrakeStopSpeed = 500.02664f;          // step: the brakes hold the rider still below this speed

//100%
INCLUDE_ASM("ai/motion/groundmotion", cGroundMotion_cGroundMotion);
#ifdef SKIP_ASM
cGroundMotion::cGroundMotion()
{
    AITickOnLoseFocus = 0;
    AITickOnGainFocus = 0;
    ChatterMag = 0.0f;
}
#endif

//100%
INCLUDE_ASM("ai/motion/groundmotion", gainFocus__13cGroundMotion12eMotionState);
#ifdef SKIP_ASM
/** Touches down. A rider back on the ground within 70 ticks loses up to 30 % of the speed, so hopping doesn't pay. */
void cGroundMotion::gainFocus(eMotionState prev)
{
    ChatterTime = 0.0f;
    const tSurfData* snow = SSXApp->Game->SurfPropCache->getSurfData(mSurfaceType);
    const float myScale = mAnimModel->ScaleVect.x;
    PowderDepth1G = myScale * snow->PowderDepth1G;
    PowderDepth3G = myScale * snow->PowderDepth3G;
    DampGroundNormal = mGroundNormal;
    ForceNaturalAir = 0;
    AITickOnGainFocus = AITick();
    int aiTicksOutOfGroundMotion = AITickOnGainFocus - AITickOnLoseFocus;
    float penaltyFraction;
    if (aiTicksOutOfGroundMotion > 40)
        penaltyFraction = (aiTicksOutOfGroundMotion - 40) * 0.010000001f + 0.7f;
    else
        penaltyFraction = 0.7f;
    mVelocity *= MinOf(penaltyFraction, 1.0f);
}
#endif

//100%
INCLUDE_ASM("ai/motion/groundmotion", getSnowForce__13cGroundMotionPC9tSurfDatafff);
#ifdef SKIP_ASM
/**
 * The snow's push along the ground's normal: 1 g at PowderDepth1G below the surface, 3 g at PowderDepth3G, a slight
 * pull above it, and always some damping.
 *
 * @param d  the board's height over the snow, negative when it is sunk in
 * @param v  the speed along the normal
 */
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
float cGroundMotion::getSnowForce(const tSurfData* snow, float d, float v, float dt)
{
    float f;
    if (d > 0.0f) {
        f = snow->Gravity * (d * -0.033333f);
        if (v > 0.0f)
            f -= snow->PowderDamping * v;
    } else if (-PowderDepth1G < d) {
        f = -snow->Gravity * d / PowderDepth1G;
        f -= snow->PowderDamping * v;
    } else {
        d = MaxOf(-PowderDepth3G, d);
        f = snow->Gravity * (1.0f - (d + PowderDepth1G) * 2.0f / (PowderDepth3G - PowderDepth1G));
        f -= snow->PowderDamping * v;
    }
    mAudioPressure = MaxOf(-d / PowderDepth3G, 0.0f);
    return f;
}
#endif

//100%
INCLUDE_ASM("ai/motion/groundmotion", getBoostForce__13cGroundMotionPC9tSurfData);
#ifdef SKIP_ASM
/**
 * The push forward: the boost, a pull up to the snow's cruising speed while the rider follows the path, and a crouch's.
 * None with the brakes on or past the finish line.
 */
float cGroundMotion::getBoostForce(const tSurfData* snow)
{
    bool inSlowTerritory = mGroundMaterial < kLOCATION_HUB_A; // on a race course ...
    inSlowTerritory = !inSlowTerritory;                       // ... then not
    float slowTerritoryBoostScalar = inSlowTerritory ? kSlowBoostScalar : 1.0f;
    if (Brake.cur != 0.0f || mFinishTime >= 0.0f)
        return 0.0f;

    float totalBoost = 0.0f;
    float pathFactor = 0.0f; // 1 along the path, 0 from 90 degrees off it
    if (tIntersectInfo::isPatchBoostSurface(SurfaceFlags)) {
        pathFactor = 1.0f;
    } else {
        float angleLimit = deg2rad(90.0f);
        float heading = ATan2F(getFront().y, getFront().x);
        float offPathAngle = AbsF(minradian(heading - PathHeading));
        if (offPathAngle < angleLimit)
            pathFactor = 1.0f - offPathAngle * (1.0f / angleLimit);
    }
    float backwardsInSpokePenalty = pathFactor <= 0.0f && inSlowTerritory ? 0.0f : 1.0f;

    float boostWarp = mBoostStrength * kAndrewMurphyBoostFactor;
    if (0.0f < mPowerUpBoostTimer)
        boostWarp = MaxOf(pathFactor * kTrickBoostPowerUp, boostWarp);
    if (0.0f < boostWarp) {
        float delta = 1.0f - kBoostWarpLeanCancel - AbsF(Lean.cur);
        if (0.0f < delta)
            totalBoost += boostWarp * delta
                          * (kBoostWarpWallSpeed * (mGroundForward.z >= 0.0f ? mGroundForward.z : 0.0f)
                             + kBoostWarpGroundSpeed);
    }

    float speedLeft = kph2cps(snow->AutoBoostSpeed * slowTerritoryBoostScalar) - Vec4Length(mVelocity);
    float boostDelta = speedLeft < kph2cps(40.0f) ? speedLeft : kph2cps(40.0f);
    if (0.0f < boostDelta) {
        getStatInterface()->getAccelerationAttrib(mAIIndex, mStatsIndex); // not used here either
        float getGoingFactor = mRiderAnim->getCurrentAnimID(kSEQR_Body) == kAID_GetGoing ? 0.2f : 0.0f;
        int section = mGroundMaterial;
        if (section == kLOCATION_BHP1 || section == kLOCATION_CHP2 || section == kLOCATION_EHP3) // isOnHalfPipeCourse()
            boostDelta *= AbsF(mGroundNormal.z);
        totalBoost += MaxOf(pathFactor * kPathBoostScalar, getGoingFactor * kGetGoingBoostScalar) * boostDelta;
    }
    return backwardsInSpokePenalty
           * (snow->AutoBoostFactor * totalBoost * slowTerritoryBoostScalar + Crouch.cur * kTucBoost);
}
#endif

//100%
INCLUDE_ASM("ai/motion/groundmotion", getSlipForce__13cGroundMotionPC9tSurfDataff);
#ifdef SKIP_ASM
/**
 * The friction and the brakes, along the board.
 *
 * @param v  the forward speed over the ground
 */
float cGroundMotion::getSlipForce(const tSurfData* snow, float v, float gforce)
{
    float gforceMult = 1.0f;
    float absBrakeValue = AbsF(Brake.cur);
    getStatInterface()->getSpeedAttrib(mAIIndex, mStatsIndex); // retail does not use it; On Tour scales by it
    float afSpeed = 1.0f;
    float afAccel =
        1.0f / ((kACC_SlipForceHi - 1.0f) * getStatInterface()->getAccelerationAttrib(mAIIndex, mStatsIndex) + 1.0f);
    float afBrake = (kBRK_StopForceHi - 1.0f) * getStatInterface()->getBrakingAttrib(mAIIndex, mStatsIndex) + 1.0f;

    float s = cfmGraphEval(snow->SlipFriction, cps2kph(AbsF(v)));
    float t = bracket(0.0f, AbsF(v) / kph2cps(60.0f), 1.0f);
    float afCombine = afAccel * (1.0f - t) + afSpeed * t;
    s = s * (gforceMult * afCombine);

    const float slopeFactor = rampStep(0.1f, 0.2f, mGroundNormal.z); // no brakes on a wall
    float fb = slopeFactor * (absBrakeValue * kBrakePower) * absBrakeValue * afBrake;
    float fs = slopeFactor * (absBrakeValue * kSlidingFriction);

    float r = 1.0f;
    if (mSurfaceType == eST_Snow_Powder || mSurfaceType == eST_Snow_DeepPowder || mSurfaceType == eST_Impassable)
        r = 0.5f - SnowOffset / PowderDepth3G;
    float fu = 0.0f < mVelocity.z - GroundVelocity.z ? kUphillFriction : 1.0f;
    float ff = getFakie() && mBoostStrength == 0.0f ? kFakieFrictionScalar : 1.0f;
    float fi = 0.0f < v && 0.0f < mVelocity.z - GroundVelocity.z && mSurfaceType == eST_Impassable ? kImpassableFriction
                                                                                                   : 1.0f;
    return (-v * r * (s + fb) * fu * ff - fs) * fi;
}
#endif

//100%
INCLUDE_ASM("ai/motion/groundmotion", cGroundMotion_getDigForce);
#ifdef SKIP_ASM
/**
 * The board's edge against a sideways slide: it holds only when the rider leans against the slide.
 *
 * @param dv  the sideways speed over the ground
 * @param sv  the forward speed over the ground
 */
float cGroundMotion::getDigForce(const tSurfData* snow, float dv, float sv, float lean)
{
    if (dv < 0.0f && 0.0f < lean)
        dv = dv * lean;
    else if (0.0f < dv && lean < 0.0f)
        dv = dv * -lean;
    else
        return 0.0f;
    dv = dv * cfmGraphEval(kDigMult, cps2kph(AbsF(sv)));
    dv = dv * -snow->Dig;
    getStatInterface()->getEdgingAttrib(mAIIndex, mStatsIndex); // retail does not use it; On Tour scales by it
    float boostFactor = 1.0f;
    if (0.0f < mBoostStrength)
        dv = dv * (boostFactor / (mBoostStrength * kBoostWarpDig + boostFactor));
    return dv;
}
#endif

//100%
INCLUDE_ASM("ai/motion/groundmotion", cGroundMotion_setupGroundVectors);
#ifdef SKIP_ASM
/** Which of two hits at the same height counts: an object's before a patch's, then the lower id. */
static inline bool orderIntersectInfo(const tIntersectInfo& left, const tIntersectInfo& right)
{
    if (left.Inst != 0) {
        if (right.Inst == 0)
            return true;
        return left.Inst->m_RID < right.Inst->m_RID;
    }
    if (right.Inst != 0)
        return false;
    return left.Patch->m_RID < right.Patch->m_RID;
}

/**
 * Finds the ground under the board, from 1 m below to 2 m above it, and takes over its frame, surface and speed.
 * Without ground the frame goes back to upright.
 *
 * Of the hits, those within 72 degrees of the last normal come first; among them the nearest to the middle of the line.
 *
 * @param ti         the hit taken
 * @param latOffset  how far the board is beside that point
 */
bool cGroundMotion::setupGroundVectors(tIntersectInfo& ti, float& latOffset)
{
    LastGroundNormal = mGroundNormal;

    const float kLineBot = -100.0f;
    const float kLineTop = 200.0f;
    const float kIdealParam = 0.5f;
    t4Vector pos = mPosition + mGroundSide * (mAnimModel->ScaleVect.x * (Lean.cur * 45.0f));
    t4Vector p0 = pos + mGroundNormal * kLineBot;
    t4Vector p1 = pos + mGroundNormal * kLineTop;
    cWorldLine w(p0, p1, 0.5f, kIntPrecision_High);
    tIntersectInfo ii[64];
    int num = mOverlapList->terrainIntersect(w, ii, 64, mLineHint);
    if (num == 0) {
        mGroundNormal = t4vect_ZAxis;
        GroundVelocity = t4vect_Zero;
        mGroundForward = Vec4Normalize(getFront() - mGroundNormal * Vec4Dot(getFront(), mGroundNormal));
        mGroundSide = Vec3Cross(mGroundNormal, mGroundForward);
        mSurfaceType = eST_Default;
        latOffset = 0.0f;
        return false;
    }

    const float kPrefNormDotTol = 0.3f;
    int bestI = 0;
    float normDot0 = Vec4Dot(ii[0].Inorm, mGroundNormal);
    float bestParam = AbsF(ii[0].Iparam - kIdealParam);
    bool isPrefNormFound = normDot0 >= kPrefNormDotTol;
    for (int i = 1; i < num; i++) {
        float dParam = AbsF(ii[i].Iparam - kIdealParam);
        float normDot = Vec4Dot(ii[i].Inorm, mGroundNormal);
        if (!isPrefNormFound) {
            if (normDot >= kPrefNormDotTol) {
                bestParam = dParam;
                bestI = i;
                isPrefNormFound = true;
                continue;
            }
        } else if (normDot < kPrefNormDotTol) {
            continue;
        }
        if (dParam < bestParam) {
            bestParam = dParam;
            bestI = i;
        } else if (dParam == bestParam) {
            if (orderIntersectInfo(ii[i], ii[bestI]))
                bestI = i;
        }
    }

    ti = ii[bestI];
    if (ti.Patch != 0) {
        mGroundPolyId = ti.Patch->m_RID;
        PatchUV.x = ti.u;
        PatchUV.y = ti.v;
        SurfaceFlags = ti.Patch->m_sSurfaceFlags;
    } else {
        mGroundPolyId = 0xFFFFFFFF;
    }
    if (ti.Inst != 0) {
        cInstanceNode* activeNode = ti.Inst->m_pActiveNode;
        if (activeNode)
            activeNode->updateIntersectInfo(ti);
    }
    mSurfaceType = ti.Stype;
    if (mSurfaceType == eST_Undefined)
        mSurfaceType = eST_Default;
    PC_HOOK(track_ground_fx, static_cast<cRider*>(this), &ti); // PC: Tricky moving ground (pc/tracks)
    mGroundNormal = ti.Inorm;
    mGroundContactPoint = ti.Ipos;
    GroundVelocity = ti.Ivel;
    mGroundForward = Vec4Normalize(getFront() - mGroundNormal * Vec4Dot(getFront(), mGroundNormal));
    mGroundSide = Vec3Cross(mGroundNormal, mGroundForward);
    t4Vector delPos = pos - ti.Ipos;
    SnowOffset = Vec4Dot(delPos, mGroundNormal);
    latOffset = Vec4Length(delPos - mGroundNormal * SnowOffset);
    return true;
}
#endif

//100%
INCLUDE_ASM("ai/motion/groundmotion", step__13cGroundMotion);
#ifdef SKIP_ASM
static inline float slideToZero(float val, float step)
{
    if (step < val)
        return val - step;
    if (val < -step)
        return val + step;
    return 0.0f;
}

/** Rides one tick on the ground: the forces, the turn toward where the rider leans, then the ground there. */
void cGroundMotion::step()
{
    updateWind();
    float lenv = Vec4Length(mVelocity);
    if (TerminalVelocity < lenv)
        mVelocity *= TerminalVelocity / lenv;

    const float dt = mTimeScale * kUpdateTime;
    const tSurfData* snow = SSXApp->Game->SurfPropCache->getSurfData(mSurfaceType);
    const float myScale = mAnimModel->ScaleVect.x;
    PowderDepth1G = rateslide(PowderDepth1G, myScale * snow->PowderDepth1G, dt * 100.0f);
    PowderDepth3G = rateslide(PowderDepth3G, myScale * snow->PowderDepth3G, dt * 100.0f);

    // The forces, in the ground's frame.
    t4Vector netVelocity = mVelocity - GroundVelocity;
    float dSnowV = Vec4Dot(netVelocity, mGroundNormal);
    float sv = Vec4Dot(netVelocity, mGroundForward);
    float dv = Vec4Dot(netVelocity, mGroundSide);
    float lean = -Lean.cur;
    float Fsnow = getSnowForce(snow, SnowOffset, dSnowV, dt);
    float Fboost = getBoostForce(snow);
    float Fslip = getSlipForce(snow, sv, Fsnow / snow->Gravity);
    float Fdig = getDigForce(snow, dv, sv, lean);
    if (mGroundNormal.z < 0.0f && Fsnow < 0.0f)
        Fsnow = 0.0f;
    DigForce = Fslip; // EA's; On Tour has it too

    // Up to 2 g of the snow's push goes where the rider leans.
    float minEffect = cfmGraphEval(kSteerTuneMinAttribEffect, cps2kph(lenv));
    float maxEffect = cfmGraphEval(kSteerTuneMaxAttribEffect, cps2kph(lenv));
    float edging = getStatInterface()->getEdgingAttrib(mAIIndex, mStatsIndex);
    float effectRange = maxEffect - minEffect;
    float s, c;
    fSinCos(deg2rad(snow->MaxLeanAngle * (minEffect + (edging * effectRange + effectRange))) * lean, s, c);
    float Flean = MinOf(Fsnow, snow->Gravity * 2.0f) / c;
    t4Vector leanup = mGroundNormal * c + mGroundSide * s;
    Fsnow -= Flean;
    t4Vector Fgrav(0.0f, 0.0f, -snow->Gravity, 0.0f);
    t4Vector F =
        mGroundNormal * Fsnow + leanup * Flean + mGroundForward * (Fslip + Fboost) + mGroundSide * Fdig + Fgrav;
    if (mAllowNaturalAir == 0)
        F += mGroundNormal * -1000.0f;

    // A board that sank too deep comes up, 10 cm a tick at most.
    float del = MaxOf(PowderDepth3G + SnowOffset, -10.000001f);
    if (del < 0.0f) {
        mPosition -= mGroundNormal * del;
        SnowOffset -= del;
        if (dSnowV < 0.0f) {
            netVelocity -= mGroundNormal * dSnowV;
            mVelocity = netVelocity + GroundVelocity;
        }
        float normF = Vec4Dot(F, mGroundNormal);
        if (normF < 0.0f)
            F -= mGroundNormal * normF;
    }
    if (mAllowNaturalAir == 0 && 0.0f <= SnowOffset) {
        mPosition -= mGroundNormal * SnowOffset;
        SnowOffset = 0.0f;
    }

    // Slow and with the brakes on, the rider stands still unless it is steep (30 degrees).
    float speedSqr = Vec4Dot(netVelocity, netVelocity);
    float knee0 = Vec4Dot(mPosition, DampGroundNormal);
    const float maxTiltAngleCos = 0.8661f;
    if (0.5f < AbsF(Brake.cur) && speedSqr < kBrakeStopSpeed * kBrakeStopSpeed) {
        t4Vector groundNormal = mGroundNormal;
        if (maxTiltAngleCos < groundNormal.z) {
            netVelocity *= speedSqr < 2.0f ? 0.0f : 0.9f;
            mVelocity = GroundVelocity + netVelocity;
            F = t4vect_Zero;
        }
    }

    t4Vector groundForce = Fgrav - F;
    mPosition += mVelocity * dt;
    mVelocity += F * dt;
    netVelocity = mVelocity - GroundVelocity;

    // The knees take up the bumps.
    float knee1 = Vec4Dot(mPosition, DampGroundNormal);
    const float kKneeDamp = 20.0f;
    const float kMinLoKnee = -20.0f;
    const float kMaxHiKnee = 10.0f;
    float loKnee = (1.0f - Crouch.cur) * kMinLoKnee;
    float hiKnee = Crouch.cur * kMaxHiKnee;
    float desKnee = KneeOffset.cur + (knee0 - knee1) * 10.0f;
    desKnee *= 1.0f - dt * kKneeDamp;
    desKnee = bracket(loKnee, desKnee, hiKnee);
    if (mRiderAnim->getCurrentAnimCategory(kSEQR_Body) == kANCAT_Land
        || mRiderAnim->getCurrentAnimCategory(kSEQR_Body) == kANCAT_BoardPress
        || mRiderAnim->getCurrentAnimCategory(kSEQR_Body) == kANCAT_Bobble
        || mRiderAnim->getCurrentAnimID(kSEQR_Body) == kAID_GetGoing)
        desKnee = 0.0f;
    KneeOffset.RateSlide(desKnee * myScale, dt * 100.0f);

    // Turn the board toward its track, kicked out by the lean.
    float speed = Vec4Length(netVelocity);
    float rotAdj = 0.0f;
    if ((getControlState() != CS_Prewind || (getControlState() == CS_Prewind && 0.65f < mGroundNormal.z))
        && 0.00001f < speed) {
        t4Vector vcrossf = Vec3Cross(netVelocity, mGroundForward) / speed;
        float dHead = -ASinF(bracket(-1.0f, Vec4Dot(vcrossf, mGroundNormal), 1.0f));
        float kickFlare = snow->TurnKickFlare;
        float kick = (kickFlare * ((1.0f - lean * lean) * 0.4f) + 1.1f) * lean
                     * deg2rad(cfmGraphEval(kMaxTurnKickAngle, cps2kph(speed)));
        kick /= Crouch.cur * kCrouchTurnRadius + 1.0f;
        kick *= cfmGraphEval(kKickAngleSpeed, cps2kph(speed));
        dHead += kick;
        if (Vec4Dot(netVelocity, mGroundForward) < 0.0f)
            dHead = -dHead;
        float headRate = MinOf(snow->TurnHeadAdjustRate * (speed * 0.000001f) * speed * dt, 1.0f);

        // Across the slope the board turns back faster.
        const float kSlopeFactorThresh = 0.5f;
        float slopeFactorSpeedThresh = kph2cps(20.0f);
        t4Vector downHill;
        t4Vector side = Vec3Cross(mGroundNormal, t4vect_ZAxis);
        float lside = Vec4Length(side);
        if (0.001f < lside) {
            side /= lside;
            downHill = Vec3Cross(mGroundNormal, side);
        } else {
            downHill = getFront();
        }
        float slopeFactor = AbsF(Vec4Dot(netVelocity, downHill)) / speed;
        float speedFactor = MinOf(speed / slopeFactorSpeedThresh, 1.0f);
        float slopeFactorHeadMult =
            MaxOf(speedFactor * (kSlopeFactorThresh - slopeFactor) * (snow->SlopeFactorHeadMult / kSlopeFactorThresh),
                  0.0f);
        float netBackTurnHeadMult = MinOf(snow->BackTurnHeadMult + slopeFactorHeadMult, 1.0f);
        if (netBackTurnHeadMult <= (dHead <= 0.0f ? -lean : lean) * 0.9f)
            headRate = dHead <= 0.0f ? headRate * 0.9f * -lean : headRate * 0.9f * lean;
        else
            headRate *= netBackTurnHeadMult;
        if (mSpinRate != 0.0f)
            headRate = 0.0f;
        float maxHeadRate = deg2rad(360.0f);
        rotAdj = bracket(dt * -maxHeadRate, dHead * headRate, dt * maxHeadRate);
    }

    // Spinning out: on to the next time the board points along its track.
    if (mSpinRate != 0.0f) {
        float maxSpinOutRate = deg2rad(470.0f);
        float spinOutDecelAng = deg2rad(45.0f);
        float spinOutEndAng = deg2rad(15.0f);
        t4Vector projVel = netVelocity - mGroundNormal * Vec4Dot(netVelocity, mGroundNormal);
        float delAng;
        if (IsRidingFakie)
            delAng = ATan2F(-Vec4Dot(projVel, mGroundSide), -Vec4Dot(projVel, mGroundForward));
        else
            delAng = ATan2F(Vec4Dot(projVel, mGroundSide), Vec4Dot(projVel, mGroundForward));
        float desAng;
        if (0.0f < delAng * mSpinRate)
            desAng = minradian(3.1415927f - delAng);
        else
            desAng = -delAng;
        if (3.1415927f < AbsF(mSpinRate)) {
            desAng += desAng < 0.0f ? -3.1415927f : 3.1415927f;
            mSpinRate = slideToZero(mSpinRate, maxSpinOutRate * dt);
        }
        if (AbsF(desAng) < spinOutEndAng) {
            mSpinRate = 0.0f;
        } else {
            float step = -dt * bracket(-maxSpinOutRate, desAng * (maxSpinOutRate / spinOutDecelAng), maxSpinOutRate);
            if (step < 0.0f && rotAdj < 0.0f)
                rotAdj = MinOf(rotAdj, step);
            else if (0.0f < step && 0.0f < rotAdj)
                rotAdj = MaxOf(rotAdj, step);
            else
                rotAdj += step;
        }
    }

    float lowSpeedBearingFactor = 0.0f < speed ? Vec4Dot(netVelocity, getFront()) / speed : 0.0f;
    lowSpeedBearingFactor = MaxOf(lowSpeedBearingFactor - 0.1f, 0.0f);
    rotAdj -= lowSpeedBearingFactor * Lean.cur * cfmGraphEval(kLowSpeedRotation, cps2kph(speed));
    if (rotAdj != 0.0f)
        rotateOrientation(mGroundNormal, rotAdj);

    // The ground at the new place.
    tIntersectInfo ti;
    float latOffset;
    bool isGroundInt = setupGroundVectors(ti, latOffset);
    bool ignoreNaturalAirProperty = false;
    if (!isGroundInt) {
        ignoreNaturalAirProperty = mAllowNaturalAir == 0;
    } else if (ti.Inst != 0) {
        cInstanceNode* activeNode = ti.Inst->m_pActiveNode;
        if (activeNode)
            activeNode->applyForce(ti, groundForce);
    }

    // On hard snow the speed follows the ground: 40 % of what goes through it a tick, at the same length.
    if (!(mSurfaceType == eST_Snow_Powder || mSurfaceType == eST_Snow_DeepPowder || mSurfaceType == eST_Impassable)) {
        float normVel = Vec4Dot(netVelocity, mGroundNormal);
        float preSpeed = Vec4Length(netVelocity);
        t4Vector dVel = mGroundNormal * (normVel * -0.4f);
        const float maxDown = -40.0f;
        if (dVel.z < maxDown)
            dVel.z = maxDown;
        netVelocity += dVel;
        float postSpeed = Vec4Length(netVelocity);
        if (postSpeed != 0.0f)
            netVelocity *= preSpeed / postSpeed;
        mVelocity = GroundVelocity + netVelocity;
    }

    float airHeight = snow->AirHeight;
    if (!isGroundInt || airHeight < SnowOffset) {
        if (mAllowNaturalAir != 0 || ignoreNaturalAirProperty)
            ForceNaturalAir = 1;
    } else {
        if (latOffset < 5.0f) {
            t4Vector up = Vec4Normalize(mGroundNormal + t4Vector(0.0f, 0.0f, mGroundNormal.z * 0.5f, 0.0f));
            t4Vector ucrossu = Vec3Cross(up, getUp());
            float len = Vec4Length(ucrossu);
            if (0.001f < len) {
                ucrossu /= len;
                float dup = -ASinF(MinOf(len, 1.0f)) * kUpdateTime * snow->TurnAdjustRate;
                rotateOrientation(ucrossu, dup);
            }
        }

        int ancat = mRiderAnim->getCurrentAnimCategory(kSEQR_Body);
        int anid = mRiderAnim->getCurrentAnimID(kSEQR_Body);
        bool isTilt = getControlState() != CS_BoardPress
                      && (mSurfaceType == eST_Snow_Powder || mSurfaceType == eST_Snow_DeepPowder);
        bool isBoardAlign = !isTilt && ancat != kANCAT_Land && ancat != kANCAT_Bobble && anid != kAID_GetGoing
                            && anid != kAID_SitToCruiseFwd;
        if (isTilt) {
            float desTilt = cfmGraphEval(kPowderTiltBwd, cps2kph(Vec4Length(netVelocity)));
            TiltBwd.RateSlide(desTilt, AbsF(TiltBwd.cur - desTilt) * (dt * 3.0f));
        } else {
            TiltBwd.RateSlide(0.0f, dt * 3.0f);
        }
        if (isBoardAlign)
            BoardAlign.RateSlide(1.0f, dt * 3.0f);
        else
            BoardAlign.RateSlide(0.0f, dt * 3.0f);

        const float kChatterFreqFactor = 2.65f;
        const float kChatterMagFactor = 7.5f;
        float al = AbsF(lean) + AbsF(Brake.cur) + 0.1f;
        float sc = Vec4Length(netVelocity) * 0.00036f;
        if (1.0f < sc)
            sc = 1.0f;
        float chatter = sc * al;
        ChatterTime += chatter * kChatterFreqFactor;
        if (deg2rad(360.0f) <= ChatterTime)
            ChatterTime -= deg2rad(360.0f);
        ChatterMag = chatter * (fCos(ChatterTime) * kChatterMagFactor);
    }
    updateOrientationImplicit();
}
#endif

//100%
INCLUDE_ASM("ai/motion/groundmotion", resolve__13cGroundMotion);
#ifdef SKIP_ASM
/** What the step led to: off the ground, a surface that ends the ride, walls, objects and other riders. */
void cGroundMotion::resolve()
{
    if (ForceNaturalAir != 0) {
        applyJumpPop(-1.0f);
    } else {
        const tSurfData* snow = SSXApp->Game->SurfPropCache->getSurfData(mSurfaceType);
        if (mSurfaceType == eST_Rock_WipeOut) {
            tCollideInfo ci;
            ci.Pos = mPosition;
            ci.Direct = Vec4Normalize(mVelocity);
            ci.Reflect = mGroundNormal;
            ci.Vel = 0.0f;
            flagEventWipeout(kAID_WH_LB_FromFront2FwdFaceDown, 0, mSurfaceType, &ci);
        } else if (snow->IsResetSurface != 0 || tIntersectInfo::isPatchResetSurface(SurfaceFlags)) {
            checkForReset(false, eAR_ResetSurface);
        }
    }
    updateBoundBox(0);
    mSphereTree->sphMask = kOnGroundSphereMask;
    checkWallCollisions();
    mSphereTree->sphMask = 0xFFFFFFFF;
    checkObjectCollisions(0);
    checkOpponentCollisions();
    if (ForceNaturalAir != 0 && getMotionState() == MS_Ground) {
        setMotionState(MS_Air);
        Lift__9cSSXAudioP6cRider(gSSXAudio, this);
    }

    DampGroundNormal = Vec4Normalize(DampGroundNormal + mGroundNormal * 0.5f);
    float lenv = Vec4Length(mVelocity);
    if (TerminalVelocity < lenv)
        mVelocity *= TerminalVelocity / lenv;

    float audioSpeed = 0.0f;
    float maxAudioSpeed = kph2cps(120.0f);
    if (0.0f <= lenv) {
        audioSpeed = 1.0f;
        if (lenv <= maxAudioSpeed)
            audioSpeed = lenv / maxAudioSpeed;
    }
    mAudioSpeed = audioSpeed;
    mAudioEdging = AbsF(Lean.cur);
    mAudioBraking = AbsF(Brake.cur);
}
#endif

//100%
INCLUDE_ASM("ai/motion/groundmotion", loseFocus__13cGroundMotion12eMotionState);
#ifdef SKIP_ASM
/** A jump pop leaves AITickOnLoseFocus at -1: then the next landing costs no speed. */
void cGroundMotion::loseFocus(eMotionState next)
{
    BoardAlign.RateSlide(0.0f, 0.050000004f);
    TiltBwd.RateSlide(0.0f, 0.050000004f);
    KneeOffset.RateSlide(0.0f, 1.6666667f);
    if (AITickOnLoseFocus == -1)
        AITickOnLoseFocus = AITick() - 500;
    else
        AITickOnLoseFocus = AITick();
}
#endif

//100%
INCLUDE_ASM("ai/motion/groundmotion", checkWallCollisions__13cGroundMotion);
#ifdef SKIP_ASM
/** Pushes the rider out of a wall and bounces the speed off it. A computer rider on its path rides through. */
void cGroundMotion::checkWallCollisions()
{
    if (getControlState() == CS_Reset)
        return;
    if (!isHuman() && PathDistXY < 50.0f && AbsF(PathPos.z - mPosition.z) < 50.0f)
        return;

    tIntersectInfo ti;
    cWorldRider w(mSphereTree, !isHuman());
    w.useRejectNormal = 1;
    w.rejectNormal = mGroundNormal;
    float param = mOverlapList->terrainIntersect1(w, ti, mWallHint);
    if (param < 0.0f)
        return;
    if (ti.Inst != 0) {
        cInstanceNode* activeNode = ti.Inst->m_pActiveNode;
        if (activeNode)
            activeNode->updateIntersectInfo(ti);
    }

    // An overhang pushes sideways, not into the ground.
    float dot = Vec4Dot(mGroundNormal, ti.Inorm);
    if (dot < -0.9999f)
        return;
    if (dot < 0.0f)
        ti.Inorm = Vec4Normalize(ti.Inorm - mGroundNormal * dot);

    t4Vector offset = ti.Inorm * 1.1f * param;
    moveFromCollision(offset);
    t4Vector netVelocity = mVelocity - ti.Ivel;
    float normVel = Vec4Dot(ti.Inorm * -1.0f, netVelocity);
    if (normVel < 0.0f)
        return;
    t4Vector colDir = Vec4Normalize(netVelocity);
    const float kWallElasticity = 0.05f;
    float newNormVel = normVel * kWallElasticity < kph2cps(1.0f) ? kph2cps(1.0f) : normVel * kWallElasticity;
    mVelocity += ti.Inorm * (normVel + newNormVel);
    turnFromCollision(ti);
    updateOrientationImplicit();
    tCollideInfo tc;
    tc.Pos = ti.Ipos;
    tc.Direct = colDir;
    tc.Reflect = ti.Inorm;
    tc.Vel = normVel;
    reactToCollision(&tc, ti.Stype);
    cAudioInterface::bxAudio()->WallCollision(this);
}
#endif

//100%
INCLUDE_ASM("ai/motion/groundmotion", writeToReplayFrame__13cGroundMotionP15cReplayFramePtr);
#ifdef SKIP_ASM
void cGroundMotion::writeToReplayFrame(cReplayFramePtr* data)
{
    cGroundMotionState* r = this;
    data->write((const char*)r, sizeof(cGroundMotionState));
}
#endif

//100%
INCLUDE_ASM("ai/motion/groundmotion", readFromReplayFrame__13cGroundMotionP15cReplayFramePtr);
#ifdef SKIP_ASM
void cGroundMotion::readFromReplayFrame(cReplayFramePtr* data)
{
    cGroundMotionState* r = this;
    data->read((char*)r, sizeof(cGroundMotionState));
}
#endif
