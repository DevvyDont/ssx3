#include "common.h"
#include "minmax.h"
#include "eefpu.h"
#include "vu0.h"
#include "pc_hook.h"
#include "be/beintnewrace.h"
#include "world/patchrecord.h"
#include "intersect/worldrider.h"
#include "util/surfprop.h"
#include "object/instancenode.h"
#include "ai/rideranim.h"
#include "replay/playbackman.h"
#include "replay/frameptr.h"
#include "ai/ai.h"
#include "ai/riderhandler.h"
#include "sound/ssxaudio.h"
#include "ai/computer.h"
#include "ai/player.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "intersect/worldline.h"
#include "units.h"
#include "be/be.h"
#include "be/beintstat.h"
#include "intersect/overlaplist.h"
#include "wscript/wscriptman.h"
#include "ai/motion/groundmotion.h"
#include "ai/rider.h"
#include "bx/cubicspline.h"
#include "bx/mathconst.h"
#include "bx/memory.h"
#include "bx/ps2main.h"
#include "sound/audiointerface.h"
#include "bx/math3d.h"
#include "placementnew.h"

//100%
INCLUDE_ASM("ai/motion/groundmotion", cGroundMotion_cGroundMotion);
#ifdef SKIP_ASM
/**
 * Constructs the ground-motion part and clears the AI ticks.
 *
 * In a complete object the cRider virtual base (at +0x20) is built first. Then it zeroes AITickOnGainFocus,
 * AITickOnLoseFocus and the rider's ChatterMag (the board chatter value).
 */
cGroundMotion::cGroundMotion()
{
    AITickOnLoseFocus = 0;
    AITickOnGainFocus = 0;
    ChatterMag = 0.0f;
}
#endif

//100%
INCLUDE_ASM("ai/motion/groundmotion", cGroundMotion_gainFocus);
#ifdef SKIP_ASM
/**
 * Starts the ground motion: resets the ground state and cuts the speed after a quick re-landing.
 *
 * Clears ChatterTime and ForceNaturalAir, sets PowderDepth1G/3G from the surface's depths (tSurfData
 * PowderDepth1G / 3G) times the model scale (mAnimModel ScaleVect.x), copies mGroundNormal to DampGroundNormal
 * and stores the AI tick in AITickOnGainFocus. The velocity is scaled by 0.7 when the rider left the ground at
 * most 40 ticks ago, rising by 0.01 per tick to no cut at 70 ticks (cGroundMotion_loseFocus backdates the tick
 * after a natural-air pop, so then there is no cut).
 */
void cGroundMotion::gainFocus()
{
    ChatterTime = 0.0f;
    cRider* rider = this;
    tSurfData* tbl = (tSurfData*)SSXApp->Game->SurfPropCache;
    tSurfData* snow = &tbl[rider->mSurfaceType];
    float k = rider->mAnimModel->ScaleVect.x;
    PowderDepth1G = k * snow->PowderDepth1G;
    PowderDepth3G = k * snow->PowderDepth3G;
    *(&rider->DampGroundNormal) = *(&rider->mGroundNormal);
    ForceNaturalAir = 0;
    int aiTick = AITick();
    AITickOnGainFocus = aiTick;
    int ticksOutOfGround = aiTick - AITickOnLoseFocus;
    float penaltyFraction;
    if (ticksOutOfGround > 40)
        penaltyFraction = (ticksOutOfGround - 40) * 0.010000001f + 0.7f;
    else
        penaltyFraction = 0.7f;
    Vec4ScaleInPlaceNoClobber(mVelocity, MinOf(penaltyFraction, 1.0f));
}
#endif

//100%
INCLUDE_ASM("ai/motion/groundmotion", cGroundMotion_getSnowForce);
#ifdef SKIP_ASM
/**
 * Computes the snow's support force along the ground normal from the board's height in the powder.
 *
 * Above the surface it pulls down by g * height / 30 (g = snow +0x0), less damping (snow +0x1C) times an
 * upward normal velocity. Below it the push grows linearly to 1 g at PowderDepth1G and 3 g at PowderDepth3G
 * (the depth is capped there), less the damping times the normal velocity. Also sets mAudioPressure to the
 * depth / PowderDepth3G (at least 0). The caller passes a fifth argument (the time step) that this body does
 * not declare.
 *
 * @param snow  the surface data (SurfPropCache entry read as floats; On Tour tSurfData* snow)
 * @param height  the board's height above the snow surface (rider +0x454), negative when sunk in
 * @param normalVel  the velocity along the ground normal, relative to the ground
 * @return the normal force (positive pushes the board out of the snow)
 */
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
float cGroundMotion::getSnowForce(float* snow, float height, float normalVel)
{
    float force;
    if (height > 0.0f)
    {
        force = snow[0] * (height * -0.033333f);
        if (normalVel > 0.0f)
            force -= snow[7] * normalVel;
    }
    else if (-PowderDepth1G < height)
    {
        force = -snow[0] * height / PowderDepth1G;
        force -= snow[7] * normalVel;
    }
    else
    {
        height = MaxOf(-PowderDepth3G, height);
        force = snow[0] * (1.0f - (height + PowderDepth1G + (height + PowderDepth1G)) / (PowderDepth3G - PowderDepth1G));
        force -= snow[7] * normalVel;
    }
    mAudioPressure = MaxOf(-height / PowderDepth3G, 0.0f);
    return force;
}
#endif

//100%
INCLUDE_ASM("ai/motion/groundmotion", cGroundMotion_getBoostForce);
#ifdef SKIP_ASM
static inline float hpFloor_13C948(float x)
{
    float t = TruncF(x);
    if (x < t)
        t -= 1.0f;
    return t;
}

static inline float hpAtan2_13C948(float y, float x)
{
    if (x == 0.0f)
    {
        if (y == 0.0f)
            return y;
        if (y >= 0.0f)
            return 1.5707964f;
        return -1.5707964f;
    }
    float a = func_0031C228(y / x);
    if (x < 0.0f)
    {
        if (y > 0.0f)
            a += 3.1415927f;
        else
            a -= 3.1415927f;
    }
    return a;
}

static inline float hpVX_13C948(t4Vector v) { return v.x; }
static inline float hpVY_13C948(t4Vector v) { return v.y; }


/**
 * Computes the forward propulsion: the boost push plus the drive toward the surface's cruising speed.
 *
 * Zero while braking (slewed channel 2) or past the finish line. The boost term (mBoostStrength * 0.17,
 * raised to 5.5 times the path factor while the power-up boost timer +0x2E8 runs) needs |slewed channel 0|
 * (edging) below 0.08, weakens as it grows, and grows with mGroundForward.z when that is positive. The drive
 * term closes up to 1111.11 of the gap to the surface's speed (snow +0x20 * 27.78), weighted by the path
 * factor (1 on flag-0x10 triangles, else falling to 0 at 90 degrees off the path heading at rider +0x4CC).
 * Ground material (+0x434) 17 or above (On Tour's slow territory) halves the speed and the boost, and zeroes
 * everything when facing off the path; snow +0x24 scales the total and slewed channel 4 adds 56.4 per unit. On the
 * half-pipe courses (ground material kLOCATION_BHP1, kLOCATION_CHP2 or kLOCATION_EHP3, as cRider_isOnHalfPipeCourse)
 * the drive is scaled by |mGroundNormal.z|.
 *
 * @param snow  the surface data (SurfPropCache entry; On Tour tSurfData*)
 * @return the force along mGroundForward
 */
// cGroundMotion::getBoostForce(const tSurfData* snow) (SSX On Tour symbols; the retail state check stands in for
// !cRider::isOnRaceCourse, and the retail code has no getAccelerationAttrib scale).
float cGroundMotion::getBoostForce(const tSurfData* snow)
{
    float slowTerritoryBoostScalar = 1.0f;
    int inSlowTerritory = mGroundMaterial < 17;
    inSlowTerritory ^= 1;
    if (inSlowTerritory)
        slowTerritoryBoostScalar = 0.4999951f;
    if (mSlewed[3].cur != 0.0f || mFinishTime >= 0.0f)
        return 0.0f;
    float totalBoost = 0.0f;
    float pathFactor = 0.0f;
    int fl = (short)SurfaceFlags;
    if (fl & 0x10)
    {
        pathFactor = 1.0f;
    }
    else
    {
        float kAngleLimit = deg2rad(90.0f);
        float heading = hpAtan2_13C948(hpVY_13C948(mMatrix.row[1]), hpVX_13C948(mMatrix.row[1]));
        float headingDiff = heading - PathHeading;
        float offPathAngle =
            AbsF(headingDiff - hpFloor_13C948(headingDiff * (1.0f / 6.2831855f) + 0.5f) * 6.2831855f);
        if (offPathAngle < kAngleLimit)
            pathFactor = 1.0f - offPathAngle * (1.0f / kAngleLimit);
    }
    float backwardsInSpokePenalty = 1.0f;
    if (pathFactor <= 0.0f && inSlowTerritory)
        backwardsInSpokePenalty = 0.0f;
    float boostWarp = mBoostStrength * 0.1699713f;
    if (0.0f < mPowerUpBoostTimer)
        boostWarp = MaxOf(pathFactor * 5.5f, boostWarp);
    if (0.0f < boostWarp)
    {
        float delta = 0.07999998f - AbsF(mSlewed[0].cur);
        if (0.0f < delta)
            totalBoost += boostWarp * delta *
                          (1052.7748f * (mGroundForward.z >= 0.0f ? mGroundForward.z : 0.0f) + 2350.0f);
    }
    float speed = kph2cps(snow->AutoBoostSpeed * slowTerritoryBoostScalar) - Vec4Length(mVelocity);
    float boostDelta = speed < kph2cps(40.0f) ? speed : kph2cps(40.0f);
    if (0.0f < boostDelta)
    {
        ((cBEStatInterface*)cBE::getBE()->getInterface(3))->getAccelerationAttrib(mAIIndex, mStatsIndex);
        float getGoingFactor = mRiderAnim->getCurrentAnimID(2) == kAID_GetGoing ? 0.2f : 0.0f;
        int st = mGroundMaterial;
        if (st == kLOCATION_BHP1 || st == kLOCATION_CHP2 || st == kLOCATION_EHP3)
            boostDelta *= AbsF(mGroundNormal.z);
        totalBoost += MaxOf(pathFactor, getGoingFactor * 1.0004451f) * boostDelta;
    }
    return backwardsInSpokePenalty *
           (snow->AutoBoostFactor * totalBoost * slowTerritoryBoostScalar + mSlewed[4].cur * 56.41298f);
}
#endif

//100%
INCLUDE_ASM("ai/motion/groundmotion", cGroundMotion_getSlipForce);
#ifdef SKIP_ASM
struct sCurvePt_13CCF0 { float x, y; };

static inline float hpLerp_13CCF0(const sCurvePt_13CCF0& a, const sCurvePt_13CCF0& b, float x)
{
    float y0 = a.y;
    x -= a.x;
    return y0 + (b.y - y0) * x / (b.x - a.x);
}


static inline float hpCurve_13CCF0(const tSurfData* c, float x)
{
    if (((sCurvePt_13CCF0*)&c->SlipFriction[0][0])[1].x < x)
    {
        if (((sCurvePt_13CCF0*)&c->SlipFriction[0][0])[2].x < x)
        {
            if (((sCurvePt_13CCF0*)&c->SlipFriction[0][0])[3].x < x)
                return ((sCurvePt_13CCF0*)&c->SlipFriction[0][0])[3].y;
            return hpLerp_13CCF0(((sCurvePt_13CCF0*)&c->SlipFriction[0][0])[2], ((sCurvePt_13CCF0*)&c->SlipFriction[0][0])[3], x);
        }
        return hpLerp_13CCF0(((sCurvePt_13CCF0*)&c->SlipFriction[0][0])[1], ((sCurvePt_13CCF0*)&c->SlipFriction[0][0])[2], x);
    }
    if (x < ((sCurvePt_13CCF0*)&c->SlipFriction[0][0])[0].x)
        return ((sCurvePt_13CCF0*)&c->SlipFriction[0][0])[0].y;
    return hpLerp_13CCF0(((sCurvePt_13CCF0*)&c->SlipFriction[0][0])[0], ((sCurvePt_13CCF0*)&c->SlipFriction[0][0])[1], x);
}

static inline float hpClamp_13CCF0(float v, float lo, float hi)
{
    if (v >= lo)
        return MinOf(v, hi);
    return lo;
}

static inline float hpRamp_13CCF0(float v, float lo, float hi)
{
    if (v >= lo)
    {
        if (v <= hi)
            return (v - lo) / (hi - lo);
        return 1.0f;
    }
    return 0.0f;
}


/**
 * Computes the friction along the board's forward direction from the speed, braking and the surface.
 *
 * The base is the surface's friction curve (4 points at cfg +0x90) at the speed in km/h (|a| * 0.036), lowered at low
 * speed by a rider stat. Braking (b = |slewed channel 2|) adds 3 * b * b (times a stat factor) to the friction factor
 * and a constant drag of 1000 * b, both faded out on near-vertical ground (mGroundNormal.z 0.2 to 0.1). Powder surfaces
 * (eST_Snow_Powder, eST_Snow_DeepPowder, eST_Impassable) scale it with the sinking depth, rising relative to the ground
 * cuts it to 0.6, switch stance without boost raises it by 11%, and eST_Impassable multiplies it by 34.8 while moving
 * forward and rising. The caller's third argument (the normal force in g) is not declared.
 *
 * @param cfg  the surface data (SurfPropCache entry; On Tour tSurfData* snow)
 * @param forwardVel  the forward velocity relative to the ground (On Tour v)
 * @return the force along mGroundForward (the friction opposes a; the brake drag is always negative)
 */
float cGroundMotion::getSlipForce(tSurfData* cfg, float forwardVel)
{
    float one = 1.0f;
    float spd = AbsF(mSlewed[3].cur);
    ((cBEStatInterface*)cBE::getBE()->getInterface(3))->getSpeedAttrib(mAIIndex, mStatsIndex);
    float accelFactor = one / (((cBEStatInterface*)cBE::getBE()->getInterface(3))->getAccelerationAttrib(mAIIndex,
            mStatsIndex) * 0.31941402f + one);
    float brakeFactor = ((cBEStatInterface*)cBE::getBE()->getInterface(3))->getBrakingAttrib(mAIIndex,
            mStatsIndex) * 0.46218693f + one;
    float slipCurve = hpCurve_13CCF0(cfg, AbsF(forwardVel) * 0.036f);
    float speedBlend = hpClamp_13CCF0(AbsF(forwardVel) / kph2cps(60.0f), 0.0f, 1.0f);
    slipCurve = slipCurve * (one * (accelFactor * (1.0f - speedBlend) + one * speedBlend));
    float ramp = hpRamp_13CCF0(mGroundNormal.z, 0.1f, 0.2f);
    float lift = ramp * (spd * 3.0004208f) * spd * brakeFactor;
    float drag = ramp * (spd * 999.96f);
    float powderFactor = 1.0f;
    if (mSurfaceType == eST_Snow_Powder || mSurfaceType == eST_Snow_DeepPowder
        || mSurfaceType == eST_Impassable)
        powderFactor = 0.5f - SnowOffset / PowderDepth3G;
    float risingFactor = 1.0f;
    if (0.0f < mVelocity.z - GroundVelocity.z)
        risingFactor = 0.5999583f;
    float switchFactor = 1.0f;
    if (IsRidingFakie != IsGoofyStance && mBoostStrength == 0.0f)
        switchFactor = 1.1147289f;
    float climbFactor = 1.0f;
    if (0.0f < forwardVel && 0.0f < mVelocity.z - GroundVelocity.z
        && mSurfaceType == eST_Impassable)
        climbFactor = 34.841446f;
    return ((-forwardVel * powderFactor) * (slipCurve + lift) * risingFactor * switchFactor - drag) * climbFactor;
}
#endif

//100%
INCLUDE_ASM("ai/motion/groundmotion", cGroundMotion_getDigForce);
#ifdef SKIP_ASM
struct sCurvePt_13D028 { float x, y; };
extern sCurvePt_13D028* kDigMult;

static inline float hpLerp_13D028(const sCurvePt_13D028& a, const sCurvePt_13D028& b, float x)
{
    float y0 = a.y;
    x -= a.x;
    return y0 + (b.y - y0) * x / (b.x - a.x);
}

static inline float hpCurve_13D028(const sCurvePt_13D028* p, float x)
{
    if (p[1].x < x)
    {
        if (p[2].x < x)
        {
            if (p[3].x < x)
                return p[3].y;
            return hpLerp_13D028(p[2], p[3], x);
        }
        return hpLerp_13D028(p[1], p[2], x);
    }
    if (x < p[0].x)
        return p[0].y;
    return hpLerp_13D028(p[0], p[1], x);
}

/**
 * Computes the edge (dig) force across the board when the rider leans against a sideways slide.
 *
 * Zero unless the lean and the sideways velocity have opposite signs. Otherwise it is the sideways velocity
 * times |lean|, times the curve kDigMult at the forward speed in km/h (|b| * 0.036), times -(snow +0x8) so
 * a positive factor opposes the slide, divided by (1 + 4.0 * mBoostStrength) while boosting. The stat
 * cBEStatInterface_getEdgingAttrib() is read but unused.
 *
 * @param snow  the surface data (SurfPropCache entry read as floats; On Tour tSurfData* snow)
 * @param dv  the sideways velocity relative to the ground (along mGroundSide)
 * @param sv  the forward velocity relative to the ground
 * @param lean  the lean input (minus slewed channel 0)
 * @return the force along mGroundSide (0 when not digging in)
 */
float cGroundMotion::getDigForce(float* snow, float dv, float sv, float lean)
{
    if (dv < 0.0f && 0.0f < lean)
    {
        dv = dv * lean;
    }
    else if (0.0f < dv && lean < 0.0f)
    {
        dv = dv * -lean;
    }
    else
    {
        return 0.0f;
    }
    dv = dv * hpCurve_13D028(kDigMult, AbsF(sv) * 0.036f);
    dv = dv * -snow[2];
    ((cBEStatInterface*)cBE::getBE()->getInterface(3))->getEdgingAttrib(mAIIndex, mStatsIndex);
    float boostStrength = mBoostStrength;
    float one = 1.0f;
    if (0.0f < boostStrength)
        dv = dv * (one / (boostStrength * 4.0086374f + one));
    return dv;
}
#endif

//100%
INCLUDE_ASM("ai/motion/groundmotion", cGroundMotion_setupGroundVectors);
#ifdef SKIP_ASM
// The probe's hit array: retail runs an (empty) constructor loop over its 64 entries, so the element type has a
// user-written default constructor; tIntersectInfo itself is a plain struct.
struct tIntersectInfoInit : tIntersectInfo {
    tIntersectInfoInit() {}
};



// Non-POD by-value vector (user copy ctor => passed by invisible reference, no callee copy).
struct sVec4P_13D1B8 {
    float x, y, z, w;
    sVec4P_13D1B8(const t4Vector& v) { *(t4Vector*)this = v; }
    sVec4P_13D1B8(const sVec4P_13D1B8& v) { *(t4Vector*)this = *(const t4Vector*)&v; }
} __attribute__((aligned(16)));

static inline t4Vector vu0SubV_13D1B8(sVec4P_13D1B8 a, const t4Vector& b)
{
    return Vec4Sub(*(t4Vector*)&a, b);
}

static inline int isBetter_13D1B8(tIntersectInfo* a, tIntersectInfo* b)
{
    if (a->Inst != 0) {
        if (b->Inst == 0) {
            return 1;
        }
        return a->Inst->m_RID < b->Inst->m_RID;
    }
    if (b->Inst != 0) {
        return 0;
    }
    return a->Patch->m_RID < b->Patch->m_RID;
}


/**
 * Probes the ground under the rider and rebuilds its ground frame and contact data from the best hit.
 *
 * Saves mGroundNormal in LastGroundNormal, then casts a capsule (radius 0.5) along mGroundNormal from 100 below
 * to 200 above the rider's position, shifted sideways by the edging channel, keeping up to 64 hits. It
 * prefers hits whose normal is within about 72 degrees of the old one (dot >= 0.3) and that lie nearest the
 * probe's middle (ties go to the lower instance, else patch, m_RID), then stores the patch data, surface type,
 * normal, contact point, ground velocity, mGroundForward and mGroundSide and the height above ground, and reports
 * the hit to its instance's active node (updateIntersectInfo). With no hit the frame is reset to world up and
 * surface type eST_Default (an eST_Undefined hit also becomes eST_Default).
 *
 * @param out  receives the chosen hit
 * @param dist  receives the probe point's distance from the contact point across the normal (On Tour
 *              latOffset; 0 with no hit)
 * @return true when ground was found
 */
bool cGroundMotion::setupGroundVectors(tIntersectInfo* out, float& dist)
{
    LastGroundNormal = mGroundNormal;
    t4Vector pos = Vec4Add(mPosition, Vec4Scale(mGroundSide,
            mAnimModel->ScaleVect.x * (mSlewed[0].cur * 45.0f)));
    t4Vector lineBottom = Vec4Add(pos, Vec4Scale(mGroundNormal, -100.0f));
    t4Vector lineTop = Vec4Add(pos, Vec4Scale(mGroundNormal, 200.0f));
    cWorldLine seg(lineBottom, lineTop, 0.5f, kIntPrecision_High);
    tIntersectInfoInit hits[64];
    int n = mOverlapList->terrainIntersect(seg, hits, 0x40, mLineHint);
    if (n == 0) {
        mGroundNormal = t4vect_ZAxis;
        GroundVelocity = t4vect_Zero;
        mGroundForward = Vec4Normalize(vu0SubV_13D1B8(mMatrix.row[1],
                Vec4Scale(mGroundNormal, Vec4DotByValue(mMatrix.row[1], mGroundNormal))));
        mGroundSide = Vec3Cross(mGroundNormal, mGroundForward);
        mSurfaceType = 0;
        dist = 0.0f;
        return false;
    }
    int best = 0;
    float up0 = Vec4Dot(hits[0].Inorm, mGroundNormal);
    float bestDiff = AbsF(hits[0].Iparam - 0.5f);
    int ok = up0 >= 0.3f;
    for (int i = 1; i < n; i++) {
        float paramDiff = AbsF(hits[i].Iparam - 0.5f);
        float up = Vec4Dot(hits[i].Inorm, mGroundNormal);
        if (!ok) {
            if (up >= 0.3f) {
                bestDiff = paramDiff;
                best = i;
                ok = 1;
                continue;
            }
        } else if (up < 0.3f) {
            continue;
        }
        if (paramDiff < bestDiff) {
            bestDiff = paramDiff;
            best = i;
        } else if (paramDiff == bestDiff) {
            if (isBetter_13D1B8(&hits[i], &hits[best])) {
                best = i;
            }
        }
    }
    *out = hits[best];
    if (out->Patch != 0) {
        mGroundPolyId = out->Patch->m_RID;
        PatchUV.x = out->u;
        PatchUV.y = out->v;
        SurfaceFlags = out->Patch->m_sSurfaceFlags;
    } else {
        mGroundPolyId = 0xFFFFFFFF;
    }
    if (out->Inst != 0) {
        cInstanceNode* handler = out->Inst->m_pActiveNode;
        if (handler) {
            handler->updateIntersectInfo(*out);
        }
    }
    mSurfaceType = out->Stype;
    if (mSurfaceType == eST_Undefined) {
        mSurfaceType = eST_Default;
    }
    PC_HOOK(track_ground_fx, static_cast<cRider*>(this), out); // PC: Tricky moving ground (pc/tracks)
    mGroundNormal = out->Inorm;
    mGroundContactPoint = out->Ipos;
    GroundVelocity = out->Ivel;
    mGroundForward = Vec4Normalize(vu0SubV_13D1B8(mMatrix.row[1],
            Vec4Scale(mGroundNormal, Vec4DotByValue(mMatrix.row[1], mGroundNormal))));
    mGroundSide = Vec3Cross(mGroundNormal, mGroundForward);
    t4Vector delta = Vec4Sub(pos, out->Ipos);
    SnowOffset = Vec4Dot(delta, mGroundNormal);
    dist = Vec4Length(Vec4Sub(delta, Vec4Scale(mGroundNormal, SnowOffset)));
    return true;
}
#endif

//100%
INCLUDE_ASM("ai/motion/groundmotion", cGroundMotion_step);
#ifdef SKIP_ASM



struct sCurvePt_13D818 { float x, y; };
extern sCurvePt_13D818* kPowderTiltBwd;
extern sCurvePt_13D818* kMaxTurnKickAngle;
extern sCurvePt_13D818* kKickAngleSpeed;
extern sCurvePt_13D818* kSteerTuneMinAttribEffect;
extern sCurvePt_13D818* kSteerTuneMaxAttribEffect;
extern sCurvePt_13D818* kLowSpeedRotation;

extern "C" float cGroundMotion_getSnowForce_13D818(void* self, tSurfData* e, float h, float vn, float dt) __asm__("cGroundMotion_getSnowForce");
extern "C" float cGroundMotion_getSlipForce_13D818(void* self, tSurfData* e, float a, float b) __asm__("cGroundMotion_getSlipForce");



// Wrap an angle to [-pi, pi).
static inline float wrap_13D818(float x)
{
    return x - FloorF(x * (1.0f / 6.2831855f) + 0.5f) * 6.2831855f;
}

static inline float clamp_13D818(float v, float lo, float hi)
{
    return (lo <= v) ? MinOf(v, hi) : lo;
}

// The rider's front and up rows, by value.
static inline t4Vector front_13D818(cRider* rider) { return rider->mMatrix.row[1]; }
static inline t4Vector up_13D818(cRider* rider) { return rider->mMatrix.row[2]; }

// A t4Vector built from four floats, stored in x, y, z, w order.
struct sVec4XYZW : t4Vector {
    sVec4XYZW(float a, float b, float c, float d) { x = a; y = b; z = c; w = d; }
};

// Move cur toward target by at most step.
static inline float approach_13D818(float cur, float target, float step)
{
    if (target + step < cur)
        return cur - step;
    if (cur < target - step)
        return cur + step;
    return target;
}

static inline float lerp_13D818(const sCurvePt_13D818& a, const sCurvePt_13D818& b, float x)
{
    float y0 = a.y;
    x -= a.x;
    return y0 + (b.y - y0) * x / (b.x - a.x);
}

// Piecewise-linear 4-point curve.
static inline float curve_13D818(const sCurvePt_13D818* p, float x)
{
    if (p[1].x < x)
    {
        if (p[2].x < x)
        {
            if (p[3].x < x)
                return p[3].y;
            return lerp_13D818(p[2], p[3], x);
        }
        return lerp_13D818(p[1], p[2], x);
    }
    if (x < p[0].x)
        return p[0].y;
    return lerp_13D818(p[0], p[1], x);
}

// Lerp with scalar endpoints: the y loads happen at the call site (see curveB).
static inline float lerpB_13D818(float x0, float y0, float x1, float y1, float x)
{
    return y0 + (y1 - y0) * (x - x0) / (x1 - x0);
}

// Piecewise-linear 4-point curve, scalar-endpoint lerp (the kKickAngleSpeed table).
static inline float curveB_13D818(const sCurvePt_13D818* p, float x)
{
    if (p[1].x < x)
    {
        if (p[2].x < x)
        {
            if (p[3].x < x)
                return p[3].y;
            return lerpB_13D818(p[2].x, p[2].y, p[3].x, p[3].y, x);
        }
        return lerpB_13D818(p[1].x, p[1].y, p[2].x, p[2].y, x);
    }
    if (x < p[0].x)
        return p[0].y;
    return lerpB_13D818(p[0].x, p[0].y, p[1].x, p[1].y, x);
}


// atan2(y, x) built on a single-argument atan.
static inline float atan2_13D818(float y, float x)
{
    if (x == 0.0f)
    {
        if (y == 0.0f)
            return y;
        if (y >= 0.0f)
            return 1.5707964f;
        return -1.5707964f;
    }
    float r = func_0031C228(y / x);
    if (x < 0.0f)
    {
        if (y > 0.0f)
            r += 3.1415927f;
        else
            r -= 3.1415927f;
    }
    return r;
}

/**
 * Advances the rider one frame on the ground: forces, steering, the ground probe and board chatter.
 *
 * Caps the speed at rider +0x2E4 and eases PowderDepth1G/3G toward the surface's values. The velocity
 * relative to the ground is split along the ground frame and feeds getSnowForce (normal), getBoostForce and
 * getSlipForce (forward) and getDigForce (side); up to 2 g of the normal force is redirected along the normal
 * tilted by the edge angle, and the surface gravity (0, 0, -g) is added. A board sunk below PowderDepth3G is
 * lifted out (at most 10 per frame). After integrating it yaws the rider about the ground normal from lean,
 * speed curves and surface grip (or the spin-out decay while mSpinRate is set), re-probes with
 * setupGroundVectors(), removes 40% of the normal velocity on non-powder surfaces (keeping the speed) and
 * sets ForceNaturalAir when the ground is lost or too far below (surface +0x10). On ground it tilts toward
 * the normal and drives slewed channels 2, 17 and 18 and the chatter (ChatterTime, rider +0x31C).
 */
void cGroundMotion::step()
{
    updateWind();
    float spd = Vec4Length(mVelocity);
    if (TerminalVelocity < spd)
        Vec4ScaleInPlace(mVelocity, TerminalVelocity / spd);

    float dt = mTimeScale * (1.0f / 60.0f);
    tSurfData* snow = &((tSurfData*)SSXApp->Game->SurfPropCache)[mSurfaceType];
    float scale = mAnimModel->ScaleVect.x;
    PowderDepth1G = approach_13D818(PowderDepth1G, scale * snow->PowderDepth1G, dt * 100.0f);
    PowderDepth3G = approach_13D818(PowderDepth3G, scale * snow->PowderDepth3G, dt * 100.0f);

    t4Vector rel = Vec4Sub(mVelocity, GroundVelocity);
    float dN = Vec4Dot(rel, mGroundNormal);
    float dF = Vec4Dot(rel, mGroundForward);
    float dS = Vec4Dot(rel, mGroundSide);
    float lean = -mSlewed[0].cur;
    float push = cGroundMotion_getSnowForce_13D818((this), snow, SnowOffset, dN, dt);
    float drag = getBoostForce(snow);
    float steer = cGroundMotion_getSlipForce_13D818((this), snow, dF, push / snow->Gravity);
    float edge = getDigForce((float*)snow, dS, dF, lean);
    if (mGroundNormal.z < 0.0f && push < 0.0f)
        push = 0.0f;
    ((cGroundMotion*)unk_3F8)->ChatterTime = steer;

    float lo = curve_13D818(kSteerTuneMinAttribEffect, spd * 0.036f);
    float hi = curve_13D818(kSteerTuneMaxAttribEffect, spd * 0.036f);
    float k = ((cBEStatInterface*)cBE::getBE()->getInterface(3))->getEdgingAttrib(mAIIndex, mStatsIndex);
    float curveRange = hi - lo;
    float sinBank, c;
    fSinCos(&sinBank, &c, deg2rad(snow->MaxLeanAngle * (lo + (k * curveRange + curveRange))) * lean);
    float lift = MinOf(push, snow->Gravity + snow->Gravity) / c;
    t4Vector up = Vec4Add(Vec4Scale(mGroundNormal, c), Vec4Scale(mGroundSide, sinBank));
    push -= lift;
    sVec4XYZW grav(0.0f, 0.0f, -snow->Gravity, 0.0f);
    t4Vector force = Vec4Add(Vec4Add(Vec4Add(Vec4Add(
        Vec4Scale(mGroundNormal, push), Vec4Scale(up, lift)),
        Vec4Scale(mGroundForward, steer + drag)),
        Vec4Scale(mGroundSide, edge)), grav);
    if (mAllowNaturalAir == 0)
        Vec4AddInPlaceSplit(force, Vec4Scale(mGroundNormal, -1000.0f));

    float pen = MaxOf(PowderDepth3G + SnowOffset, -10.000001f);
    if (pen < 0.0f) {
        Vec4SubInPlaceSplit(mPosition, Vec4Scale(mGroundNormal, pen));
        SnowOffset -= pen;
        if (dN < 0.0f) {
            Vec4SubInPlaceSplit(rel, Vec4Scale(mGroundNormal, dN));
            mVelocity = Vec4Add(rel, GroundVelocity);
        }
        float fn = Vec4Dot(force, mGroundNormal);
        if (fn < 0.0f)
            Vec4SubInPlaceSplit(force, Vec4Scale(mGroundNormal, fn));
    }
    if (mAllowNaturalAir == 0 && 0.0f <= SnowOffset) {
        Vec4SubInPlaceSplit(mPosition, Vec4Scale(mGroundNormal, SnowOffset));
        SnowOffset = 0.0f;
    }

    float vv = Vec4Dot(rel, rel);
    float heightBefore = Vec4Dot(mPosition, DampGroundNormal);
    if (0.5f < AbsF(mSlewed[3].cur) && vv < 250026.64f) {
        t4Vector n = mGroundNormal;
        if (0.8661f < n.z) {
            float damp = 0.9f;
            if (vv < 2.0f)
                damp = 0.0f;
            Vec4ScaleInPlace(rel, damp);
            mVelocity = Vec4Add(GroundVelocity, rel);
            force = t4vect_Zero;
        }
    }

    t4Vector diff = Vec4Sub(grav, force);
    Vec4AddInPlaceSplit(mPosition, Vec4Scale(mVelocity, dt));
    Vec4AddInPlaceSplit(mVelocity, Vec4Scale(force, dt));
    rel = Vec4Sub(mVelocity, GroundVelocity);
    float heightAfter = Vec4Dot(mPosition, DampGroundNormal);
    float lo2 = (1.0f - mSlewed[4].cur) * -20.0f;
    float hi2 = mSlewed[4].cur * 10.0f;
    float ch = mSlewed[18].cur + (heightBefore - heightAfter) * 10.0f;
    ch *= 1.0f - dt * 20.0f;
    ch = clamp_13D818(ch, lo2, hi2);
    if (mRiderAnim->getCurrentAnimCategory(2) == kANCAT_Land
        || mRiderAnim->getCurrentAnimCategory(2) == kANCAT_BoardPress
        || mRiderAnim->getCurrentAnimCategory(2) == kANCAT_Bobble
        || mRiderAnim->getCurrentAnimID(2) == kAID_GetGoing)
        ch = 0.0f;
    cRider* rider = this;
    rider->mSlewed[18].target = ch * scale;
    rider->mSlewed[18].rate = dt * 100.0f;

    float yawRate = 0.0f;
    float relSpeed = Vec4Length(rel);
    int st = static_cast<cRider*>(this)->getControlState();
    if ((st != CS_Prewind
         || (static_cast<cRider*>(this)->getControlState() == CS_Prewind && 0.65f < mGroundNormal.z))
        && 0.00001f < relSpeed) {
        t4Vector ax = Vec4Div(Vec3CrossOffsettableSecond(rel, mGroundForward), relSpeed);
        float yaw = -func_0031C128(clamp_13D818(Vec4Dot(ax, mGroundNormal), -1.0f, 1.0f));
        float turnKickFlare = snow->TurnKickFlare;
        float turn = (turnKickFlare * ((1.0f - lean * lean) * 0.4f) + 1.1f) * lean *
                     (deg2rad(curve_13D818(kMaxTurnKickAngle, relSpeed * 0.036f)));
        turn /= mSlewed[4].cur * 0.9955681f + 1.0f;
        turn *= curveB_13D818(kKickAngleSpeed, relSpeed * 0.036f);
        yaw += turn;
        if (Vec4Dot(rel, mGroundForward) < 0.0f)
            yaw = -yaw;
        float rate = MinOf(snow->TurnHeadAdjustRate * (relSpeed * 0.000001f) * relSpeed * dt, 1.0f);
        float lowSpd = kph2cps(20.0f); // kph2cps(20)
        t4Vector dir;
        t4Vector side = Vec3CrossOffsettableSecond(mGroundNormal, t4vect_ZAxis);
        float sl = Vec4Length(side);
        if (0.001f < sl) {
            Vec4DivInPlaceNoClobber(side, sl);
            dir = Vec3CrossOffsettableSecond(mGroundNormal, side);
        } else {
            dir = front_13D818(static_cast<cRider*>(this));
        }
        float fallLineAlign = AbsF(Vec4Dot(rel, dir)) / relSpeed;
        float speedRatio = MinOf(relSpeed / lowSpd, 1.0f);
        float c =
            MaxOf(speedRatio * (0.5f - fallLineAlign) * (snow->SlopeFactorHeadMult + snow->SlopeFactorHeadMult), 0.0f);
        float grip = MinOf(snow->BackTurnHeadMult + c, 1.0f);
        if (grip <= (yaw <= 0.0f ? -lean : lean) * 0.9f)
            rate = (yaw <= 0.0f) ? rate * 0.9f * -lean : rate * 0.9f * lean;
        else
            rate *= grip;
        if (mSpinRate != 0.0f)
            rate = 0.0f;
        float maxTurn = deg2rad(360.0f);
        yawRate = clamp_13D818(yaw * rate, dt * -maxTurn, dt * maxTurn);
    }

    if (mSpinRate != 0.0f) {
        float spinDecay = deg2rad(470.0f);       // deg2rad(470): kMaxSpinOutRate
        float spinDecelAng = deg2rad(45.0f);   // deg2rad(45): kSpinOutDecelAng
        float spinEndAng = deg2rad(15.0f);     // deg2rad(15): kSpinOutEndAng
        t4Vector flat = Vec4Sub(rel, Vec4Scale(mGroundNormal, Vec4Dot(rel, mGroundNormal)));
        float ang;
        if (IsRidingFakie != 0)
            ang = atan2_13D818(-Vec4Dot(flat, mGroundSide), -Vec4Dot(flat, mGroundForward));
        else
            ang = atan2_13D818(Vec4Dot(flat, mGroundSide), Vec4Dot(flat, mGroundForward));
        if (0.0f < ang * mSpinRate)
            ang = wrap_13D818(3.1415927f - ang);
        else
            ang = -ang;
        if (3.1415927f < AbsF(mSpinRate)) {
            ang += (ang < 0.0f) ? -3.1415927f : 3.1415927f;
            float step = spinDecay * dt;
            float sr = mSpinRate;
            float nsr;
            if (step < sr)
                nsr = sr - step;
            else if (sr < -step)
                nsr = sr + step;
            else
                nsr = 0.0f;
            mSpinRate = nsr;
        }
        if (AbsF(ang) < spinEndAng) {
            mSpinRate = 0.0f;
        } else {
            float spinYaw = -dt * clamp_13D818(ang * (spinDecay / spinDecelAng), -spinDecay, spinDecay);
            if (spinYaw < 0.0f && yawRate < 0.0f)
                yawRate = MinOf(yawRate, spinYaw);
            else if (0.0f < spinYaw && 0.0f < yawRate)
                yawRate = MaxOf(yawRate, spinYaw);
            else
                yawRate += spinYaw;
        }
    }

    float fwd = (0.0f < relSpeed) ? Vec4Dot(rel, front_13D818(static_cast<cRider*>(this))) / relSpeed : 0.0f;
    fwd = MaxOf(fwd - 0.1f, 0.0f);
    float kf = curve_13D818(kLowSpeedRotation, relSpeed * 0.036f);
    yawRate -= fwd * mSlewed[0].cur * kf;
    if (yawRate != 0.0f)
        rotateOrientation(mGroundNormal, yawRate);

    tIntersectInfo hit;
    float dist;
    int got = setupGroundVectors(&hit, dist);
    int lost = 0;
    if (got == 0) {
        lost = mAllowNaturalAir == 0;
    } else if (hit.Inst != 0) {
        cInstanceNode* handler = hit.Inst->m_pActiveNode;
        if (handler) {
            handler->applyForce(hit, diff);
        }
    }

    int surf = mSurfaceType;
    if (!(surf == eST_Snow_Powder || surf == eST_Snow_DeepPowder || surf == eST_Impassable)) {
        float vn = Vec4Dot(rel, mGroundNormal);
        float lenBefore = Vec4Length(rel);
        t4Vector bump = Vec4Scale(mGroundNormal, vn * -0.4f);
        if (bump.z < -40.0f)
            bump.z = -40.0f;
        Vec4AddInPlaceSplit(rel, bump);
        float lenAfter = Vec4Length(rel);
        if (lenAfter != 0.0f)
            Vec4ScaleInPlace(rel, lenBefore / lenAfter);
        mVelocity = Vec4Add(GroundVelocity, rel);
    }

    float maxH = snow->AirHeight;
    if (got == 0 || maxH < SnowOffset) {
        if (mAllowNaturalAir != 0 || lost)
            ForceNaturalAir = 1;
    } else {
        if (dist < 5.0f) {
            t4Vector biasedNormal = Vec4Normalize(Vec4Add(mGroundNormal,
                sVec4XYZW(0.0f, 0.0f, mGroundNormal.z * 0.5f, 0.0f)));
            t4Vector axis = Vec3CrossOffsettableSecond(biasedNormal, up_13D818(this));
            float al = Vec4Length(axis);
            if (0.001f < al) {
                Vec4DivInPlaceNoClobber(axis, al);
                float tilt = -func_0031C128(MinOf(al, 1.0f)) * (1.0f / 60.0f) * snow->TurnAdjustRate;
                rotateOrientation(axis, tilt);
            }
        }
        int layer = mRiderAnim->getCurrentAnimCategory(2);
        int anim = mRiderAnim->getCurrentAnimID(2);
        int onSlope = static_cast<cRider*>(this)->getControlState() != CS_BoardPress
                      && (mSurfaceType == eST_Snow_Powder
                          || mSurfaceType == eST_Snow_DeepPowder);
        int brace = !onSlope && layer != kANCAT_Land && layer != kANCAT_Bobble && anim != kAID_GetGoing
                    && anim != kAID_SitToCruiseFwd;
        if (onSlope) {
            float tgt = curve_13D818(kPowderTiltBwd, Vec4Length(rel) * 0.036f);
            cRider* rider2 = this;
            rider2->mSlewed[2].target = tgt;
            rider2->mSlewed[2].rate = AbsF(rider2->mSlewed[2].cur - tgt) * (dt * 3.0f);
        } else {
            cRider* rider2 = this;
            rider2->mSlewed[2].target = 0.0f;
            rider2->mSlewed[2].rate = dt * 3.0f;
        }
        if (brace) {
            cRider* rider3 = this;
            rider3->mSlewed[17].target = 1.0f;
            rider3->mSlewed[17].rate = dt * 3.0f;
        } else {
            cRider* rider3 = this;
            rider3->mSlewed[17].target = 0.0f;
            rider3->mSlewed[17].rate = dt * 3.0f;
        }
        float base = AbsF(lean) + AbsF(mSlewed[3].cur) + 0.1f;
        float amt = Vec4Length(rel) * 0.00036f;
        if (1.0f < amt)
            amt = 1.0f;
        float amp = amt * base;
        ChatterTime += amp * 2.65f;
        if (deg2rad(360.0f) <= ChatterTime)
            ChatterTime -= deg2rad(360.0f);
        ChatterMag = amp * (fCos(ChatterTime) * 7.5f);
    }
    updateOrientationImplicit();
}
#endif

//100%
INCLUDE_ASM("ai/motion/groundmotion", cGroundMotion_resolve);
#ifdef SKIP_ASM
extern "C" void cGroundMotion_checkWallCollisions(cGroundMotion* self);
// PORT: cRider_setMotionState is defined with one parameter but this caller passes (rider, 1).




/**
 * Resolves the ground motion: natural-air pop or fatal surfaces, collisions, and the audio values.
 *
 * With ForceNaturalAir set it pops the rider with cRider_applyJumpPop(rider, -1) and, while still in MS_Ground
 * after the checks, switches to MS_Air with the lift sound. Otherwise surface type eST_Rock_WipeOut starts a wipeout
 * (anim 0x168) and reset surfaces (+0x44) or triangles with flag 0x2 force an auto reset. Walls
 * (cGroundMotion_checkWallCollisions, sphere-tree filter kOnGroundSphereMask), cRider_checkObjectCollisions() and opponents are
 * checked; rider +0x390 is blended toward mGroundNormal, the speed is capped at rider +0x2E4, and mAudioSpeed
 * (speed / 3333.33, at most 1), mAudioEdging (|channel 0|) and mAudioBraking (|channel 2|) are set.
 */
void cGroundMotion::resolve()
{
    if (ForceNaturalAir != 0) {
        applyJumpPop(-1.0f);
    } else {
        cRider* rider = (cRider*)(((char*)static_cast<cRider*>(this)));
        int idx = rider->mSurfaceType;
        tSurfData* snow = &SSXApp->Game->SurfPropCache->SurfData[idx];
        int fl;
        if (idx == eST_Rock_WipeOut) {
            tCollideInfo info;
            (info.Pos) = rider->mPosition;
            (info.Direct) = Vec4Normalize(rider->mVelocity);
            (info.Reflect) = mGroundNormal;
            info.Vel = 0.0f;
            flagEventWipeout(360, 0, mSurfaceType, &info);
        } else if (snow->IsResetSurface != 0 || (fl = (short)rider->SurfaceFlags, (fl & 2) != 0)) {
            rider->checkForReset(0, eAR_ResetSurface);
        }
    }
    cRider_updateBoundBox((cRider*)((char*)static_cast<cRider*>(this)), 0);
    mSphereTree->sphMask = kOnGroundSphereMask;
    checkWallCollisions();
    mSphereTree->sphMask = 0xFFFFFFFF;
    cRider_checkObjectCollisions((cRider*)((char*)static_cast<cRider*>(this)), 0);
    checkOpponentCollisions();
    if (ForceNaturalAir != 0 && static_cast<cRider*>(this)->getMotionState() == 0) {
        setMotionState(1);
        cSSXAudio_Lift((cSSXAudio*)((char*)gSSXAudio), (cRider*)((char*)static_cast<cRider*>(this)));
    }
    cRider* rider = (cRider*)(((char*)static_cast<cRider*>(this)));
    rider->DampGroundNormal = Vec4Normalize(Vec4Add(DampGroundNormal,
            Vec4Scale(rider->mGroundNormal, 0.5f)));
    cRider* rider3 = (cRider*)(((char*)static_cast<cRider*>(this)));
    float len = Vec4Length(rider3->mVelocity);
    if (rider3->TerminalVelocity < len) {
        Vec4ScaleInPlaceNoClobber(rider3->mVelocity, rider3->TerminalVelocity / len);
    }
    float k = 0.0f;
    float vmax = kph2cps(120.0f);
    if (0.0f <= len) {
        k = 1.0f;
        if (len <= vmax) {
            k = len / vmax;
        }
    }
    mAudioSpeed = k;
    cRider* rider4 = (cRider*)(((char*)static_cast<cRider*>(this)));
    rider4->mAudioEdging = AbsF(rider4->mSlewed[0].cur);
    cRider* rider5 = (cRider*)(((char*)static_cast<cRider*>(this)));
    rider5->mAudioBraking = AbsF(rider5->mSlewed[3].cur);
}
#endif

//100%
INCLUDE_ASM("ai/motion/groundmotion", cGroundMotion_loseFocus);
#ifdef SKIP_ASM
/**
 * Ends the ground motion: eases slewed channels 2, 17 and 18 back to 0 and records the AI tick.
 *
 * Channels 2 and 17 get rate 0.05 and channel 18 rate 1.67. AITickOnLoseFocus becomes the current AI tick, or
 * that tick minus 500 when it was -1 (marked by a natural-air pop), so cGroundMotion_gainFocus() makes no
 * landing speed cut then.
 */
void cGroundMotion::loseFocus()
{
    cRider* rider = this;
    rider->mSlewed[17].target = 0.0f;
    rider->mSlewed[17].rate = 0.050000004f;
    cRider* rider2 = this;
    rider2->mSlewed[2].rate = 0.050000004f;
    rider2->mSlewed[2].target = 0.0f;
    cRider* rider3 = this;
    rider3->mSlewed[18].rate = 1.6666667f;
    rider3->mSlewed[18].target = 0.0f;
    if (AITickOnLoseFocus == -1)
        AITickOnLoseFocus = AITick() - 500;
    else
        AITickOnLoseFocus = AITick();
}
#endif

//100%
INCLUDE_ASM("ai/motion/groundmotion", cGroundMotion_checkWallCollisions);
#ifdef SKIP_ASM
/**
 * Pushes the grounded rider out of walls and bounces its velocity off them.
 *
 * Skipped in CS_Reset, and for computer riders while rider +0x4C8 < 50 and |rider +0x498 - mPosition.z| < 50
 * (probably: close to their AI path). A sphere-tree query (mWallHint) finds the overlap and reports it to the
 * hit object (handler slot 42); hits straight against mGroundNormal are ignored and downward ones lose their
 * mGroundNormal part. The rider moves out by 1.1 times the depth; when moving into the wall (relative to the
 * wall's velocity) the inward velocity is removed plus a bounce of max(5% of it, 27.78), then
 * cRider_turnFromCollision(), cRider_reactToCollision() and the wall sound (cSSXAudio_WallCollision) follow.
 */
void cGroundMotion::checkWallCollisions()
{
    if (static_cast<cRider*>(this)->getControlState() == CS_Reset)
        return;
    if (!isHuman()) {
        cRider* rider = (cRider*)(((char*)static_cast<cRider*>(this)));
        if (rider->PathDistXY < 50.0f && AbsF(rider->PathPos.z - rider->mPosition.z) < 50.0f)
            return;
    }
    tIntersectInfo hit;
    cRider* rider = (cRider*)(((char*)static_cast<cRider*>(this)));
    cWorldRider sph(rider->mSphereTree, !rider->isHuman());
    sph.useRejectNormal = 1;
    (sph.rejectNormal) = mGroundNormal;
    float penetration = mOverlapList->terrainIntersect1(sph, hit, mWallHint);
    if (penetration < 0.0f)
        return;
    if (hit.Inst != 0) {
        cInstanceNode* handler = hit.Inst->m_pActiveNode;
        if (handler) {
            handler->updateIntersectInfo(hit);
        }
    }
    {
        float dot = Vec4Dot(mGroundNormal, hit.Inorm);
        if (dot < -0.9999f)
            return;
        if (dot < 0.0f)
            (hit.Inorm) = Vec4Normalize(Vec4Sub(hit.Inorm,
                    Vec4Scale(mGroundNormal, dot)));
    }
    {
        t4Vector push = Vec4Scale(Vec4Scale(hit.Inorm, 1.1f), penetration);
        moveFromCollision(push);
        t4Vector netVelocity = Vec4Sub(mVelocity, hit.Ivel);
        float dot2 = Vec4Dot(Vec4Scale(hit.Inorm, -1.0f), netVelocity);
        if (dot2 < 0.0f)
            return;
        t4Vector n = Vec4Normalize(netVelocity);
        float k = dot2 * 0.05f;
        if (k < kph2cps(1.0f))
            k = kph2cps(1.0f);
        Vec4AddInPlaceNoClobber(mVelocity, Vec4Scale(hit.Inorm, dot2 + k));
        turnFromCollision(hit);
        updateOrientationImplicit();
        tCollideInfo info;
        info.Pos = hit.Ipos;
        info.Direct = n;
        info.Reflect = hit.Inorm;
        info.Vel = dot2;
        reactToCollision(&info, hit.Stype);
        cAudioInterface_bxAudio()->WallCollision(this);
    }
}
#endif

//100%
INCLUDE_ASM("ai/motion/groundmotion", cGroundMotion_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes the ground-motion state (its first 0x18 bytes, cGroundMotionState) to a replay frame.
 *
 * Calls the stream's write virtual (slot 1) with this object and the size 0x18.
 *
 * @param obj  replay stream to write to (On Tour cReplayFramePtr*)
 */
void cGroundMotion::writeToReplayFrame(cReplayFramePtr* obj)
{
    obj->write((const char*)static_cast<cGroundMotionState*>(this), 0x18);
}
#endif

//100%
INCLUDE_ASM("ai/motion/groundmotion", cGroundMotion_readFromReplayFrame);
#ifdef SKIP_ASM
/**
 * Reads the ground-motion state (its first 0x18 bytes, cGroundMotionState) back from a replay frame.
 *
 * Calls the stream's read virtual (slot 2) with this object and the size 0x18.
 *
 * @param obj  replay stream to read from (On Tour cReplayFramePtr*)
 */
void cGroundMotion::readFromReplayFrame(cReplayFramePtr* obj)
{
    obj->read((char*)static_cast<cGroundMotionState*>(this), 0x18);
}
#endif
