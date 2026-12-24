#include "common.h"
#include "minmax.h"
#include "eefpu.h"
#include "vu0.h"
#include "pc_hook.h"
#include "be/beintnewrace.h"
#include "world/worldrecords.h"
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
#include "ai/rider.h"
#include "bx/cubicspline.h"
#include "bx/mathconst.h"
#include "bx/memory.h"
#include "bx/ps2main.h"
#include "bx/math3d.h"
#include "placementnew.h"

//100%
INCLUDE_ASM("ai/motion/railslidemotion", cRailslideMotion_gainFocus);
#ifdef SKIP_ASM
/**
 * Starts the rail motion: resets the rider's lean channels and the rail-slide state.
 *
 * Runs cRider_doLeanPoseAdjust() on the position and rebuilds the orientation, zeroes slewed channels 0
 * (edging), 2 (braking) and 8, sets channel 9's rate to 0.05 and target to 0, clears mSpinRate,
 * RailLeanAngle, RailTime, RailOffCenter, ForceNaturalAir, CrookedSlideAngle and StuckSec, and starts PrevPos
 * at the rider's position.
 */
void cRailslideMotion::gainFocus()
{
    cRider* rider = this;
    cRider_doLeanPoseAdjust(rider, (sXf_LP*)(&rider->mPosition));
    updateOrientationImplicit();
    cRider* rider1 = this;
    // G1
    rider1->mSlewed[0].target = 0.0f;
    rider1->mSlewed[0].cur = 0.0f;
    rider1->mSlewed[0].rate = 0.0f;
    // E1
    cRider* rider2 = this;
    rider2->mSlewed[2].target = 0.0f;
    rider2->mSlewed[2].cur = 0.0f;
    rider2->mSlewed[2].rate = 0.0f;
    cRider* rider3 = this;
    rider3->mSlewed[8].target = 0.0f;
    rider3->mSlewed[8].cur = 0.0f;
    rider3->mSlewed[8].rate = 0.0f;
    RailLeanAngle = 0.0f;
    RailTime = 0.0f;
    RailOffCenter = 0.0f;
    mSpinRate = 0.0f;
    cRider* rider4 = this;
    rider4->mSlewed[9].rate = 0.050000004f;
    rider4->mSlewed[9].target = 0.0f;
    ForceNaturalAir = 0;
    CrookedSlideAngle = 0.0f;
    *(&PrevPos) = *(&mPosition);
    StuckSec = 0.0f;
}
#endif

//100%
INCLUDE_ASM("ai/motion/railslidemotion", cRailslideMotion_setCrookedAngle);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
extern "C" t4Vector cRailslideMotion_getRailUpNorm(void* self, t4Vector* p);

// atan2(y, x) built on a single-argument atan.
static inline float Atan2_13ADC0(float y, float x)
{
    if (x == 0.0f)
    {
        if (y == 0.0f)
            return y;
        return y >= 0.0f ? 1.5707964f : -1.5707964f;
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

static inline float Clamp_13ADC0(float x, float lo, float hi)
{
    return (lo <= x) ? MinOf(x, hi) : lo;
}

/**
 * Sets CrookedSlideAngle, the signed angle between the rider's front axis and the rail (at most 45 degrees).
 *
 * The angle is atan2 of the front axis's parts along (rail up x rail) and along the rail, with the rail's up
 * vector from cRailslideMotion_getRailUpNorm().
 *
 * @param railnorm  the rail direction (On Tour railnorm; the caller passes the rail hit's normal)
 */
// Signed angle (clamped to +-45 degrees) between the rider's velocity at +0x1B0 and the target direction p.
void cRailslideMotion::setCrookedAngle(const t4Vector& railnorm)
{
    t4Vector upNorm = getRailUpNorm(railnorm);
    t4Vector sideNorm = Vec3Cross(upNorm, railnorm);
    cRider* rider = this;
    CrookedSlideAngle = Atan2_13ADC0(Vec4DotByValue(rider->mMatrix.row[1], sideNorm),
                                          Vec4DotByValue(rider->mMatrix.row[1], railnorm));
    float lim = deg2rad(45.0f);
    CrookedSlideAngle = Clamp_13ADC0(CrookedSlideAngle, -lim, lim);
}
#endif

//100%
INCLUDE_ASM("ai/motion/railslidemotion", cRailslideMotion_step);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
#include "bx/math3d.h"

// Function-local static `gravity(0, 0, -980, 0)` and its init guard, spelled out as globals. The guard
// is a separate scalar at 0x004A4C04 (splat only names D_004A4C00; a D_004A4C00[] view schedules differently).
extern int D_004A4C04;
extern t4Vector cRailslideMotion_step_kRailGravity;

static inline float Clamp_AF28(float v, float lo, float hi)
{
    return (v >= lo) ? MinOf(v, hi) : lo;
}

static inline float Min_AF28(float a, float b)
{
    return MinOf(a, b);
}

static inline float Max_AF28(float a, float b)
{
    return MaxOf(a, b);
}

static inline float ClampAbs_AF28(float v, const float& lim)
{
    return Clamp_AF28(v, -lim, lim);
}

static inline float Approach_AF28(float cur, float target, float step)
{
    float r;
    if (target + step < cur)
        r = cur - step;
    else if (cur < target - step)
        r = cur + step;
    else
        r = target;
    return r;
}

static inline t4Vector side_AF28(cRailslideMotion* p) { return p->mMatrix.row[0]; }
static inline t4Vector fwd_AF28(cRailslideMotion* p) { return p->mMatrix.row[1]; }
static inline t4Vector up_AF28(cRailslideMotion* p) { return p->mMatrix.row[2]; }

// v * k, but never below lo (the threshold is where v * k reaches lo).
static inline float ScaleAtLeast_AF28(float v, float k, float lo)
{
    float r = lo;
    if (!(v < lo / k))
        r = v * k;
    return r;
}

/**
 * Advances the rider one frame on a rail: keeps it on the rail, moves it along and leans it into the pose.
 *
 * Caps the speed at the rider's TerminalVelocity, sets ForceNaturalAir (cleared while the rail holds) and looks for
 * the rail near the board-root bone (cOverlapList_splineIntersect, radius 300), recording SplineID, the contact data
 * and the rail object's answer to its node's isFlexRail() (the rider's RidingFlexRail). While
 * cRider_isRailBoardIntersect() accepts the contact, RailNorm becomes the rail direction of travel, the height snaps
 * toward the rail, the velocity turns onto the rail and gains gravity (0, 0, -980) along it plus a boost push
 * (mBoostStrength * 2450). The sideways offset gets the lean input (the rider's mSlewed[5]) plus a drift: a pull
 * back to the rail for the first 0.6 s or on steep rails, otherwise a push outward (doubled on splines with flag
 * 0x4, a pull within 2.5 units of the centre elsewhere) whose gain a rider stat reduces, probably the balance.
 * RailOffCenter, RailLeanAngle and CrookedSlideAngle then set the pose for cRider_alignRiderAxis(). A rejected
 * contact instead adds 277.78 to the velocity, pointing away from the rail.
 */
void cRailslideMotion::step()
{
    if (static_cast<cRider*>(this)->getControlState() == CS_UberGrind)
        CrookedSlideAngle = 0.0f;
    cRider* rider = this;
    float len = Vec4Length(rider->mVelocity);
    if (rider->TerminalVelocity < len)
        Vec4ScaleInPlace(rider->mVelocity, rider->TerminalVelocity / len);
    float dt = mTimeScale * (1.0f / 60.0f);
    ForceNaturalAir = 1;
    RidingFlexRail = false;
    cRider* rider2 = this;
    t4Vector* pt = &rider2->mAnimModel->bones[rider2->mBoneBoardRoot].pos;
    tIntersectInfo hit;
    if (rider2->mOverlapList->splineIntersect(pt, &hit, 1, 300.0f)) {
        if (hit.Inst) {
            cInstanceNode* handler = hit.Inst->m_pActiveNode;
            if (handler) {
                if (handler->isFlexRail())
                    RidingFlexRail = true;
            }
        }
        if (hit.Spline)
            SplineID = hit.Spline->m_RID;
        else
            SplineID = 0xFFFFFFFF;
        if (hit.Inst) {
            cInstanceNode* handler = hit.Inst->m_pActiveNode;
            if (handler) {
                handler->updateIntersectInfo(hit);
            }
        }
        mSurfaceType = hit.Stype;
        PC_HOOK(track_ground_fx, static_cast<cRider*>(this), &hit); // PC: Tricky moving ground (pc/tracks)
        mGroundContactPoint = hit.Ipos;
        GroundVelocity = hit.Ivel;
        cRider* rider3 = this;
        float spd = ScaleAtLeast_AF28(Vec4Length(rider3->mVelocity), 0.00090000004f, 0.5f);
        float speedSq = spd * spd;
        if (RailTime < 0.6f)
            rider3->mSlewed[9].cur = 2.0f;
        if (isRailBoardIntersect(hit.Ipos, hit.Inorm)) {
            ForceNaturalAir = 0;
            RailTime += dt;
            t4Vector relVel = Vec4Sub(mVelocity, GroundVelocity);
            float dn = Vec4Dot(relVel, hit.Inorm);
            if (dn < 0.0f) {
                dn = -dn;
                Vec4ScaleInPlace(hit.Inorm, -1.0f);
            }
            RailNorm = hit.Inorm;
            t4Vector rel = Vec4Sub(hit.Ipos, *pt);
            float lim = dt * 1000.0f;
            float side = Vec4Dot(side_AF28(this), rel);
            float up = Vec4Dot(rel, up_AF28(this));
            up = ClampAbs_AF28(up, lim);
            Vec4AddInPlaceSplit(mPosition, Vec4Scale(up_AF28(this), up));
            t4Vector nv = Vec4Scale(hit.Inorm, dn);
            float normalBlend = dt * 30.0f;
            float vl = Vec4Length(relVel);
            relVel = Vec4Add(Vec4Scale(nv, normalBlend), Vec4Scale(relVel, 1.0f - normalBlend));
            float nl = Vec4Length(relVel);
            if (nl > 0.001f)
                Vec4ScaleInPlace(relVel, vl / nl);
            mVelocity = Vec4Add(relVel, GroundVelocity);
            if (D_004A4C04 == 0) {
                cRailslideMotion_step_kRailGravity.x = 0.0f;
                cRailslideMotion_step_kRailGravity.y = 0.0f;
                cRailslideMotion_step_kRailGravity.z = -980.0f;
                cRailslideMotion_step_kRailGravity.w = 0.0f;
                D_004A4C04 = 1;
            }
            t4Vector acc = Vec4Sub(Vec4Scale(hit.Inorm, Vec4Dot(cRailslideMotion_step_kRailGravity, hit.Inorm)),
                                   Vec4Scale(nv, 0.0f));
            float boostStrength = mBoostStrength;
            if (boostStrength > 0.0f)
                Vec4AddInPlaceSplit(acc, Vec4Scale(hit.Inorm, boostStrength * (dn > 0.0f ? 2450.0f : -2450.0f)));
            if (hit.Inst) {
                cInstanceNode* handler = hit.Inst->m_pActiveNode;
                if (handler) {
                    handler->applyForce(hit, Vec4Sub(cRailslideMotion_step_kRailGravity, Vec4Scale(nv, 0.0f)));
                }
            }
            Vec4AddInPlaceSplit(mVelocity, Vec4Scale(acc, dt));
            Vec4AddInPlaceSplit(mPosition, Vec4Scale(mVelocity, dt));
            float ang = Clamp_AF28(spd, 0.5f, 2.0f) * 180.0f;
            float turn = (up_AF28(this).z < 0.0f ? -mSlewed[5].cur : mSlewed[5].cur) * ang;
            int steep = AbsF(hit.Inorm.z) > 0.92f;
            float k;
            if (RailTime < 0.6f || steep) {
                k = -5.0f;
            } else {
                k = 0.3f;
                int st = RailslideMode;
                if (st == kRSM_FS || st == kRSM_BS)
                    k = 1.8f;
                int grab = hit.Spline && (hit.Spline->m_iFlags & 4);
                if (grab)
                    k = k + k;
                else if (AbsF(side) < 2.5f)
                    k = Min_AF28(k, -1.0f);
                k *= 1.0f / (((cBEStatInterface*)cBE::getBE()->getInterface(3))->getBalanceAttrib(mAIIndex, mStatsIndex)
                                 * 1.6500762f + 1.0f);
            }
            float clampedSide = side;
            if (k >= 0.0f)
                clampedSide = Clamp_AF28(side, -20.0f, 20.0f);
            turn -= clampedSide * (k * Clamp_AF28(1.0f / speedSq, 1.0f, 4.0f));
            int flip = up_AF28(this).z < 0.0f && AbsF(side) < 20.0f;
            if (flip) {
                if (side > 0.0f)
                    turn = Min_AF28(turn, -360.0f);
                else
                    turn = Max_AF28(turn, 360.0f);
            }
            Vec4AddInPlaceSplit(mPosition, Vec4Scale(side_AF28(this), turn * dt));
            float target, roll;
            int st2 = RailslideMode;
            if (st2 == kRSM_FS || st2 == kRSM_BS) {
                float lean = Clamp_AF28(side * 0.014285714f, -1.0f, 1.0f);
                RailOffCenter = lean;
                target = lean * deg2rad(30.0f);
                roll = ClampAbs_AF28(CrookedSlideAngle, deg2rad(40.0f));
            } else {
                float lean = Clamp_AF28(side * (1.0f / 30.0f), -1.0f, 1.0f);
                RailOffCenter = lean;
                target = lean * deg2rad(20.0f);
                roll = ClampAbs_AF28(CrookedSlideAngle, deg2rad(20.0f));
            }
            if (up_AF28(this).z < 0.0f)
                target = -target;
            float leanAngle = Approach_AF28(RailLeanAngle, target, dt * 300.0f);
            RailLeanAngle = leanAngle;
            float sinLean, cosLean;
            fSinCos(&sinLean, &cosLean, leanAngle);
            t4Vector dir = getRailUpNorm(hit.Inorm);
            mGroundNormal = dir;
            t4Vector cr = Vec3Cross(dir, hit.Inorm);
            t4Vector leanDir = Vec4Add(Vec4Scale(dir, cosLean), Vec4Scale(cr, sinLean));
            float sinRoll, cosRoll;
            fSinCos(&sinRoll, &cosRoll, roll);
            t4Vector rollDir = Vec4Sub(Vec4Scale(cr, cosRoll), Vec4Scale(hit.Inorm, sinRoll));
            t4Vector axis = Vec4Normalize(Vec3Cross(rollDir, leanDir));
            float forwardWeight = Vec4Dot(axis, fwd_AF28(this)) * 0.5f + 0.5f;
            cRider* rider4 = this;
            rider4->alignRiderAxis(leanDir, axis,
                                   (forwardWeight * 15.0f + (1.0f - forwardWeight)) * rider4->mTimeScale,
                                   1.0e10f);
        } else {
            t4Vector fromHit = Vec4Sub(*pt, hit.Ipos);
            t4Vector dirn;
            float dl = Vec4Length(fromHit);
            if (dl < 0.001f) {
                dirn = hit.Inorm;
            } else {
                dirn = Vec4DivNoClobber(fromHit, dl);
                if (AbsF(Vec4Dot(dirn, hit.Inorm)) > 0.5f)
                    dirn = hit.Inorm;
            }
            float vd = Vec4Dot(mVelocity, dirn);
            if (vd < 0.0f) {
                cRider* rider5 = this;
                float vl = Vec4Length(rider5->mVelocity);
                if (vl < 0.001f) {
                    dirn = hit.Inorm;
                } else {
                    t4Vector pushDir = Vec4Sub(dirn, Vec4Scale(rider5->mVelocity, vd / vl));
                    float pl = Vec4Length(pushDir);
                    if (pl > 0.001f)
                        dirn = Vec4DivNoClobber(pushDir, pl);
                    else
                        dirn = Vec4DivNoClobber(mVelocity, vl);
                }
            }
            Vec4AddInPlaceSplit(mVelocity, Vec4Scale(dirn, kph2cps(10.0f)));
        }
    }
    updateOrientationImplicit();
}
#endif

//100%
INCLUDE_ASM("ai/motion/railslidemotion", cRailslideMotion_getRailUpNorm);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
#include "bx/math3d.h"

static inline t4Vector up_BD80(cRailslideMotion* p) { return p->mMatrix.row[2]; }

/**
 * Returns the up direction to use on a rail with normal @p n, tilted by the rail lean angle.
 *
 * For a rail whose normal is not steep (|n.z| <= 0.92) it is the Z axis with its component along @p n removed,
 * normalised and flipped to agree with the rider's up (mMatrix row 2). For a steep one it builds a = normalised (up x
 * n) and b = n x a, and returns b cos(RailLeanAngle) - a sin(RailLeanAngle) (fSinCos).
 *
 * @param n  the rail normal
 * @return the up vector
 */
t4Vector cRailslideMotion::getRailUpNorm(const t4Vector& n)
{
    float sinLean, cosLean;
    fSinCos(&sinLean, &cosLean, RailLeanAngle);
    bool steep = AbsF(n.z) > 0.92f;
    t4Vector railUp;
    if (!steep) {
        railUp = Vec4Normalize(Vec4SubOffsettableFirst(t4vect_ZAxis, Vec4Scale(n, n.z)));
        if (Vec4Dot(railUp, up_BD80(this)) < 0.0f)
            Vec4ScaleInPlaceNoClobber(railUp, -1.0f);
    } else {
        t4Vector sideDir = Vec4Normalize(Vec3Cross(up_BD80(this), n));
        t4Vector perpDir = Vec3Cross(n, sideDir);
        railUp = Vec4SubOffsettableFirst(Vec4Scale(perpDir, cosLean), Vec4Scale(sideDir, sinLean));
    }
    return railUp;
}
#endif

//100%
INCLUDE_ASM("ai/motion/railslidemotion", cRailslideMotion_resolve);
#ifdef SKIP_ASM
extern "C" void cRailslideMotion_checkTerrainCollisions(cRailslideMotion* self);
// PORT: cRider_setMotionState is defined with one parameter but this caller passes (rider, 1).

struct sTbl_BFA8 {
    int v[4];
};
extern sTbl_BFA8 D_00458230;



/**
 * Resolves the rail motion: pops the rider off a lost rail, runs the collision checks and caps the speed.
 *
 * With ForceNaturalAir set it eases slewed channel 5 to 0 and pops the rider with cRider_applyJumpPop(rider, -1).
 * cRider_checkObjectCollisions() runs with the sphere tree's filter word (+0x28) set to the current uber grind's entry of
 * D_00458230 in CS_UberGrind (0x16 otherwise), cRailslideMotion_checkTerrainCollisions() with 3, then the
 * filter is reset to -1 and opponents are checked. A rider that lost the rail switches to MS_Air with the
 * lift sound (cSSXAudio_Lift), and the speed is capped at rider +0x2E4.
 */
void cRailslideMotion::resolve()
{
    cRider_updateBoundBox((cRider*)((char*)static_cast<cRider*>(this)), 0);
    if (ForceNaturalAir != 0) {
        cRider* rider = (cRider*)(((char*)static_cast<cRider*>(this)));
        rider->mSlewed[5].target = 0.0f;
        rider->mSlewed[5].rate = 1.0f / 30.0f;
        applyJumpPop(-1.0f);
    }
    sTbl_BFA8 tbl = D_00458230;
    if (static_cast<cRider*>(this)->getControlState() == CS_UberGrind) {
        cRider* rider = (cRider*)(((char*)static_cast<cRider*>(this)));
        rider->mSphereTree->sphMask = tbl.v[rider->mRiderHandler->CurrentGrind];
    } else {
        mSphereTree->sphMask = 22;
        PC_HOOK(track_rail_spheres, static_cast<cRider*>(this)); // PC: an imported track's rail spheres (pc/tracks)
    }
    cRider_checkObjectCollisions((cRider*)((char*)static_cast<cRider*>(this)), 0);
    mSphereTree->sphMask = 3;
    checkTerrainCollisions();
    mSphereTree->sphMask = 0xFFFFFFFF;
    checkOpponentCollisions();
    if (ForceNaturalAir != 0 && static_cast<cRider*>(this)->getMotionState() == MS_Railslide) {
        setMotionState(1);
        cSSXAudio_Lift((cSSXAudio*)((char*)gSSXAudio), (cRider*)((char*)static_cast<cRider*>(this)));
    }
    cRider* rider = (cRider*)(((char*)static_cast<cRider*>(this)));
    float len = Vec4Length(rider->mVelocity);
    if (rider->TerminalVelocity < len)
        Vec4ScaleInPlaceNoClobber(rider->mVelocity, rider->TerminalVelocity / len);
}
#endif

//100%
INCLUDE_ASM("ai/motion/railslidemotion", cRailslideMotion_checkTerrainCollisions);
#ifdef SKIP_ASM
/**
 * Pushes a rail-sliding rider out of terrain and frees it when it stays stuck against it.
 *
 * Skipped in CS_Reset. A sphere-tree query against the overlap list (mWallHint) finds the overlap; hits
 * facing straight against mGroundNormal (the rail's up) are ignored and downward ones lose their
 * mGroundNormal part. The rider moves out by 1.1 times the depth. When it has moved no more than 2 units
 * since the previous hit for over 0.5 s (StuckSec, counted at 1/60 per call, and PrevPos), its velocity
 * becomes 1111.11 along its front, less the part into the surface. Inward velocity is then removed plus a
 * bounce of max(half of it, 27.78), and the impact goes to cRider_reactToCollision() with that bounce as its speed.
 */
void cRailslideMotion::checkTerrainCollisions()
{
    if (static_cast<cRider*>(this)->getControlState() == CS_Reset)
        return;
    tIntersectInfo hit;
    cRider* rider = this;
    cWorldRider sph(rider->mSphereTree, !rider->isHuman());
    float penetration = mOverlapList->terrainIntersect1(sph, hit, mWallHint);
    if (penetration < 0.0f) return;
    {
        float dot = Vec4Dot(mGroundNormal, hit.Inorm);
        if (dot < -0.9999f) return;
        if (dot < 0.0f)
            (hit.Inorm) = Vec4Normalize(Vec4Sub(hit.Inorm,
                    Vec4Scale(mGroundNormal, dot)));
    }
    {
        t4Vector push = Vec4Scale(Vec4Scale(hit.Inorm, 1.1f), penetration);
        moveFromCollision(push);
        updateOrientationImplicit();
        t4Vector posDelta = Vec4Sub(PrevPos, mPosition);
        float len = Vec4Length(posDelta);
        PrevPos = mPosition;
        if (2.0f < len) {
            StuckSec = 0.0f;
        } else {
            StuckSec += 1.0f / 60.0f;
            if (0.5f < StuckSec) {
                t4Vector fwd = mMatrix.row[1];
                float dd = Vec4Dot(fwd, hit.Inorm);
                float spd = kph2cps(40.0f);
                if (dd < -0.999f) {
                    mVelocity = Vec4Scale(fwd, spd);
                } else {
                    t4Vector pushDir = Vec4Sub(fwd, Vec4Scale(hit.Inorm, dd));
                    mVelocity = Vec4Scale(Vec4Normalize(pushDir), spd);
                }
            }
        }
        float dot2 = Vec4Dot(Vec4Scale(hit.Inorm, -1.0f), mVelocity);
        if (dot2 < 0.0f) return;
        t4Vector n = Vec4Normalize(mVelocity);
        float newNormVel = dot2 * 0.5f < kph2cps(1.0f) ? kph2cps(1.0f) : dot2 * 0.5f;
        Vec4AddInPlaceNoClobber(mVelocity, Vec4Scale(hit.Inorm, dot2 + newNormVel));
        tCollideInfo info;
        info.Pos = hit.Ipos;
        info.Direct = n;
        info.Reflect = hit.Inorm;
        info.Vel = newNormVel;
        reactToCollision(&info, hit.Stype);
    }
}
#endif

//100%
INCLUDE_ASM("ai/motion/railslidemotion", cRailslideMotion_loseFocus);
#ifdef SKIP_ASM
/**
 * Ends the rail motion: restarts the rider's slewed channel 9 and clears its RidingFlexRail.
 *
 * Channel 9 is set to -0.25 and eased toward 1 at rate 1/30 (its target is written -0.25, then 1).
 */
void cRailslideMotion::loseFocus()
{
    cRider* rider = this;
    rider->mSlewed[9].cur = rider->mSlewed[9].target = -0.25f;
    rider->mSlewed[9].rate = 0.0f;
    cRider* rider2 = this;
    rider2->mSlewed[9].target = 1.0f;
    rider2->mSlewed[9].rate = 1.0f / 30.0f;
    RidingFlexRail = false;
}
#endif

//100%
INCLUDE_ASM("ai/motion/railslidemotion", cRailslideMotion_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes the rail-slide state (its first 0x50 bytes, cRailslideMotionState) to a replay frame.
 *
 * Calls the stream's write virtual (slot 1) with this object and the size 0x50.
 *
 * @param obj  replay stream to write to (On Tour cReplayFramePtr*)
 */
void cRailslideMotion::writeToReplayFrame(cReplayFramePtr* obj)
{
    obj->write((const char*)static_cast<cRailslideMotionState*>(this), 80);
}
#endif

//100%
INCLUDE_ASM("ai/motion/railslidemotion", cRailslideMotion_readFromReplayFrame);
#ifdef SKIP_ASM
/**
 * Reads the rail-slide state (its first 0x50 bytes, cRailslideMotionState) back from a replay frame.
 *
 * Calls the stream's read virtual (slot 2) with this object and the size 0x50.
 *
 * @param obj  replay stream to read from (On Tour cReplayFramePtr*)
 */
void cRailslideMotion::readFromReplayFrame(cReplayFramePtr* obj)
{
    obj->read((char*)static_cast<cRailslideMotionState*>(this), 80);
}
#endif
