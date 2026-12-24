#include "common.h"
#include "minmax.h"
#include "vu0.h"
#include "units.h"
#include "ai/ai.h"
#include "ai/airpredictor.h"
#include "ai/rider.h"
#include "ai/rideranim.h"
#include "ai/riderhandler.h"
#include "animation/animmodel.h"
#include "bx/bxutil.h"
#include "bx/cfmgraph.h"
#include "bx/math3d.h"
#include "bx/mathconst.h"
#include "bx/memnew.h"
#include "bx/ps2main.h"
#include "intersect/bxnash.h"
#include "intersect/overlaplist.h"
#include "intersect/riderspheretree.h"
#include "intersect/worldline.h"
#include "intersect/worldrider.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "main/updaterate.h"
#include "object/instancenode.h"
#include "replay/frameptr.h"
#include "util/surfprop.h"
#include "world/instancerecord.h"
#include "world/patchrecord.h"

const float kWipeoutGravity = -1800.0f;                 // names ours; the terminal velocity is On Tour's
const float kTerminalVelocity = kph2cps(120.0f);

//100%
INCLUDE_ASM("ai/motion/wipeoutmotion", cStaticMotion_step);
#ifdef SKIP_ASM
void cStaticMotion::step()
{
    updateOrientationImplicit();
}
#endif

//100%
INCLUDE_ASM("ai/motion/wipeoutmotion", cStaticMotion_resolve__FPv);
#ifdef SKIP_ASM
void cStaticMotion::resolve()
{
}
#endif

//100%
INCLUDE_ASM("ai/motion/wipeoutmotion", cWipeoutMotion_cWipeoutMotion);
#ifdef SKIP_ASM
cWipeoutMotion::cWipeoutMotion()
{
    BoardSphereTree = 0;
}
#endif

//100%
INCLUDE_ASM("ai/motion/wipeoutmotion", _$_14cWipeoutMotion);
#ifdef SKIP_ASM
cWipeoutMotion::~cWipeoutMotion()
{
    // delete BoardSphereTree: the class can't have its destructor yet, cWorldRider's would run it
    if (BoardSphereTree != 0)
        cRiderSphereTree__cRiderSphereTree(BoardSphereTree, 3);
}
#endif

//100%
INCLUDE_ASM("ai/motion/wipeoutmotion", cWipeoutMotion_gainFocus);
#ifdef SKIP_ASM
void cWipeoutMotion::gainFocus(eMotionState prev)
{
    if (BoardSphereTree == 0)
        BoardSphereTree = cRiderSphereTree_cRiderSphereTree(
            (cRiderSphereTree*)cMemMan_alloc(sizeof(cRiderSphereTree), "BoardSphereTree", 0, 0));
    BoardIntersectBox.MinPoint = mPosition;
    BoardIntersectBox.MaxPoint = mPosition;
    if (prev == MS_Ground) {
        mVelocity -= mGroundNormal * Vec4Dot(mVelocity, mGroundNormal);
        WipeoutMotionState = kWMS_Ground;
    } else {
        WipeoutMotionState = kWMS_Air;
        mAirPredictor->startLaunchIntoAir(mPosition, mVelocity, kTerminalVelocity);
    }
    ForceNaturalAir = 0;
    mSpinRate = 0.0f;
    mFlipRate = 0.0f;
}
#endif

//100%
INCLUDE_ASM("ai/motion/wipeoutmotion", cWipeoutMotion_throwItem);
#ifdef SKIP_ASM
/** The rider loses the board: from initPose on it flies by itself (stepThrownBoard). */
void cWipeoutMotion::throwItem(const t4Vector& initVel, const t4Vector& initAngVel, const tPose& initPose)
{
    getBoardOrientation() = initPose;
    mUseRootPoseOverride = 1;
    BoardAngVelocity = initAngVel;
    BoardVelocity = initVel;
    if (WipeoutMotionState == kWMS_Ground)
        BoardVelocity -= mGroundNormal * Vec4Dot(mGroundNormal, initVel);
}
#endif

//100%
INCLUDE_ASM("ai/motion/wipeoutmotion", cWipeoutMotion_throwRider);
#ifdef SKIP_ASM
void cWipeoutMotion::throwRider(const t4Vector& initVel, const t4Vector& initAngVel)
{
    RiderAngVelocity = initAngVel;
    mVelocity = initVel;
    if (WipeoutMotionState == kWMS_Ground) {
        mVelocity -= mGroundNormal * Vec4Dot(mGroundNormal, initVel);
    } else {
        mAirPredictor->startLaunchIntoAir(mPosition, mVelocity, kTerminalVelocity);
    }
    ForceNaturalAir = 0;
}
#endif

//100%
INCLUDE_ASM("ai/motion/wipeoutmotion", cWipeoutMotion_step);
#ifdef SKIP_ASM
void cWipeoutMotion::step()
{
    stepThrownBoard();
    if (WipeoutMotionState == kWMS_Ground)
        stepGroundMotion();
    else
        stepAirMotion();
}
#endif

//100%
INCLUDE_ASM("ai/motion/wipeoutmotion", cWipeoutMotion_resolve);
#ifdef SKIP_ASM
void cWipeoutMotion::resolve()
{
    resolveThrownBoard();
    if (WipeoutMotionState == kWMS_Ground)
        resolveGroundMotion();
    else
        resolveAirMotion();
}
#endif

//100%
INCLUDE_ASM("ai/motion/wipeoutmotion", cWipeoutMotion_loseFocus__FPv);
#ifdef SKIP_ASM
void cWipeoutMotion::loseFocus(eMotionState next)
{
}
#endif

//100%
INCLUDE_ASM("ai/motion/wipeoutmotion", cWipeoutMotion_stepThrownBoard);
#ifdef SKIP_ASM
// PORT: PS2-only VU0 inline asm. On Tour's tquat::deriv: how the rotation q changes while it turns by w a second,
// 0.5 * (w, 0) * q.
static inline tQuaternion quatDeriv(const t4vect& q, const t4vect& w)
{
    tQuaternion r;
#if EE_INLINE_ASM
    __asm__(
        "qmtc2.ni  %3, $vf1\n"
        "lqc2      $vf4, %1\n"
        "lqc2      $vf5, %2\n"
        "vsuba.w   ACC, $vf0, $vf0\n"
        "vmsubx.w  $vf2, $vf0, $vf1x\n"
        "vmul.xyz  $vf7, $vf4, $vf5\n"
        "vmulw.xyz $vf3, $vf5, $vf4w\n"
        "vopmula.xyz ACC, $vf5, $vf4\n"
        "vopmsub.xyz $vf6, $vf4, $vf5\n"
        "vmulax.w  ACC, $vf2, $vf7x\n"
        "vmadday.w ACC, $vf2, $vf7y\n"
        "vmaddz.w  $vf8, $vf2, $vf7z\n"
        "vmulax.xyz ACC, $vf3, $vf1x\n"
        "vmaddx.xyz $vf8, $vf6, $vf1x\n"
        "sqc2      $vf8, %0\n"
        : "=m"(r)
        : "m"(q), "m"(w), "r"(0x3F000000)
        : "memory");
#else
    r.x = w.x * q.w * 0.5f + (w.y * q.z - q.y * w.z) * 0.5f;
    r.y = w.y * q.w * 0.5f + (w.z * q.x - q.z * w.x) * 0.5f;
    r.z = w.z * q.w * 0.5f + (w.x * q.y - q.x * w.y) * 0.5f;
    r.w = -0.5f * (q.x * w.x) + -0.5f * (q.y * w.y) + -0.5f * (q.z * w.z);
#endif /* EE_INLINE_ASM */
    return r;
}

/** Flies the thrown board one tick: gravity, some drag, and its spin. */
void cWipeoutMotion::stepThrownBoard()
{
    if (mUseRootPoseOverride == 0)
        return;
    float dt = mTimeScale * kUpdateTime;
    mRootPoseOverridePos += BoardVelocity * dt;

    const float kAirDamp = -0.2f;
    BoardVelocity += t4Vector(BoardVelocity.x * kAirDamp, BoardVelocity.y * kAirDamp, kWipeoutGravity, 0.0f) * dt;
    float speed = Vec4Length(BoardVelocity);
    if (kTerminalVelocity < speed)
        BoardVelocity *= kTerminalVelocity / speed;

    BoardAngVelocity *= 1.0f - dt * 0.5f;
    t4Vector turn = dt * quatDeriv(mRootPoseOverrideRot, BoardAngVelocity);
    tQuaternion& rot = getBoardOrientation().Q;
    rot.x += turn.x;
    rot.y += turn.y;
    rot.z += turn.z;
    rot.w += turn.w;
    Vec4NormalizeInPlace(mRootPoseOverrideRot);
}
#endif

//100%
INCLUDE_ASM("ai/motion/wipeoutmotion", cWipeoutMotion_resolveThrownBoard);
#ifdef SKIP_ASM
/** Collides the thrown board with the world: a hard hit or a steep surface bounces it, the rest lets it lie. */
void cWipeoutMotion::resolveThrownBoard()
{
    if (mUseRootPoseOverride == 0)
        return;
    updateBoardSphereTree();
    tIntersectInfo ti;
    cWorldRider w(BoardSphereTree, true);
    tBoundBox box;
    box.MinPoint = w.boxMin;
    box.MaxPoint = w.boxMax;
    BoardIntersectBox = box;
    float param = SSXApp->Game->BXNash->terrainIntersect1(w, ti, 0);
    if (param < 0.0f)
        return;

    t4Vector offset = ti.Inorm * 1.1f * param;
    mRootPoseOverridePos += offset;
    BoardSphereTree->ApplyOffset(offset);
    box = BoardIntersectBox; // not used again; retail does it
    BoardIntersectBox.MinPoint += offset;
    BoardIntersectBox.MaxPoint += offset;

    float normVel = Vec4Dot(ti.Inorm * -1.0f, BoardVelocity);
    const float kMassFactor = 0.05f; // of the board's push on what it hits
    if (kph2cps(20.0f) <= normVel || ti.Inorm.z < 0.8f) {
        const float kElasticity = 0.5f;
        float newNormVel = normVel * kElasticity < kph2cps(1.0f) ? kph2cps(1.0f) : normVel * kElasticity;
        t4Vector impulse = ti.Inorm * (normVel + newNormVel);
        BoardVelocity += impulse;
        if (ti.Inst != 0) {
            cInstanceNode* activeNode = ti.Inst->m_pActiveNode;
            if (activeNode != 0)
                activeNode->applyForce(ti, impulse * ((float)SSXApp->TimerHz * -kMassFactor));
        }
        BoardAngVelocity *= 0.85f;
        if (Vec4Length(BoardAngVelocity) < deg2rad(720.0f)) {
            // Spin it up again, about any axis.
            float phi = AIrandf(-1.5707964f, 1.5707964f);
            float theta = AIrandf(-3.1415927f, 3.1415927f);
            float ps, pc, ts, tc;
            fSinCos(phi, ps, pc);
            fSinCos(theta, ts, tc);
            float angMag = AIrandf(45.0f, 180.0f);
            BoardAngVelocity += t4Vector(pc * ts, pc * tc, ps, 0.0f) * deg2rad(angMag);
        }
    } else {
        if (ti.Inst != 0) {
            cInstanceNode* activeNode = ti.Inst->m_pActiveNode;
            if (activeNode != 0)
                activeNode->applyForce(ti, BoardVelocity * ((float)SSXApp->TimerHz * kMassFactor));
        }
        BoardVelocity = t4vect_Zero;
        BoardAngVelocity = t4vect_Zero;
    }
}
#endif

//100%
INCLUDE_ASM("ai/motion/wipeoutmotion", cWipeoutMotion_updateBoardSphereTree);
#ifdef SKIP_ASM
/** The x axis of the space a rotation turns into. */
static inline t4Vector xAxis(const t4Vector& q)
{
    return t4Vector(1.0f - 2.0f * (q.y * q.y + q.z * q.z), 2.0f * (q.x * q.y + q.w * q.z),
                        2.0f * (q.x * q.z - q.w * q.y), 0.0f);
}

struct tBoardSphereRadii {
    float r[4];
};
extern const tBoardSphereRadii kBoardSphereRadii; // 20 each

/** Lays four spheres along the board's length. */
void cWipeoutMotion::updateBoardSphereTree()
{
    t4Vector sphCen[4];
    tBoardSphereRadii sphRad = kBoardSphereRadii;
    const sAnimModelBone& boardPose = mAnimModel->bones[mBoneBoardChild];
    const t4Vector& boardCen = boardPose.pos;
    float myScale = mAnimModel->ScaleVect.x;
    t4Vector boardLen = xAxis(boardPose.rot) * myScale;
    sphCen[0] = boardCen + boardLen * 70.0f;
    sphCen[1] = boardCen + boardLen * 30.0f;
    sphCen[2] = boardCen - boardLen * 30.0f;
    sphCen[3] = boardCen - boardLen * 70.0f;
    BoardSphereTree->Update(4, sphCen, sphRad.r, boardCen, mAnimModel->ScaleVect.x * 90.0f);
}
#endif

//100%
INCLUDE_ASM("ai/motion/wipeoutmotion", cWipeoutMotion_stepAirMotion);
#ifdef SKIP_ASM
/** Tumbles one tick along the predicted path, turning to lie the way it will land. */
void cWipeoutMotion::stepAirMotion()
{
    float dt = mTimeScale * kUpdateTime;
    mAirPredictor->updateFlightPath(dt, mPosition, mVelocity);
    if (mAirPredictor->isSimDone()) {
        float timeLeft = mAirPredictor->getAirTimeLeft();
        float timeScale = mTimeScale;
        float rateFactor = timeLeft >= kUpdateTime ? timeScale / timeLeft : timeScale * (1.0f / kUpdateTime);
        float maxRate = deg2rad(380.0f);
        alignRiderAxis(mAirPredictor->getLandNormal(), mAirPredictor->getLandVelocity(), rateFactor,
                       mTimeScale * maxRate);
    }
    const float kAirAngVelDamp = 1.5f;
    RiderAngVelocity *= 1.0f - dt * kAirAngVelDamp;
    updateOrientationImplicit();
}
#endif

//100%
INCLUDE_ASM("ai/motion/wipeoutmotion", cWipeoutMotion_resolveAirMotion);
#ifdef SKIP_ASM
/**
 * What the tumbling rider hits in the air. Ground near the feet is a landing: the wipeout goes on there. Anything else
 * pushes the rider out, and the flight is predicted anew from there.
 */
void cWipeoutMotion::resolveAirMotion()
{
    tIntersectInfo sti;
    cWorldRider w(mSphereTree, !isHuman());
    tIntersectInfo ti;
    float sparam = mOverlapList->terrainIntersect1(w, sti, mWallHint);
    if (sparam >= 0.0f) {
        const float kWipeoutSurfaceAirHeight = 10.0f;
        float param = intersectGround(ti, sti.Inorm);
        float normSpeed = 0.0f;
        float height = 0.0f;
        if (param >= 0.4f) {
            normSpeed = Vec4Dot(mVelocity, ti.Inorm);
            height = Vec4Dot(mPosition - ti.Ipos, ti.Inorm);
        }
        if (param >= 0.4f && normSpeed <= 0.0f && height <= kWipeoutSurfaceAirHeight) {
            mAirPredictor->land(mPosition, mVelocity);
            mRiderHandler->recordSprayBurst(&ti.Ipos, &ti.Inorm, ti.Stype, normSpeed);
            mRiderHandler->impact(mVelocity);
            GroundVelocity = ti.Ivel;
            mGroundNormal = ti.Inorm;
            mSurfaceType = ti.Stype;
            mGroundContactPoint = ti.Ipos;
            SnowOffset = Vec4Dot(mPosition - ti.Ipos, mGroundNormal);
            t4Vector impulse = mGroundNormal * -normSpeed;
            mVelocity += impulse;
            if (ti.Inst != 0) {
                cInstanceNode* activeNode = ti.Inst->m_pActiveNode;
                if (activeNode != 0)
                    activeNode->applyForce(ti, impulse * -1.0f * (float)SSXApp->TimerHz);
            }
            float depth = Vec4Dot(mPosition - ti.Ipos, ti.Inorm);
            if (depth < 0.0f)
                moveFromCollision(ti.Inorm * -depth);
            WipeoutMotionState = kWMS_Ground;
        } else {
            t4Vector offset = sti.Inorm * 1.1f * sparam;
            moveFromCollision(offset);
            if (param < 0.0f || Vec4Dot(ti.Inorm, sti.Inorm) < 0.9f) {
                float normSpeed = Vec4Dot(sti.Inorm, mVelocity);
                if (normSpeed < 0.0f)
                    mVelocity -= sti.Inorm * normSpeed;
            }
            mAirPredictor->startLaunchIntoAir(mPosition, mVelocity, kTerminalVelocity);
        }
    }
    updateBoundBox(0);
    checkObjectCollisions(0);
    checkOpponentCollisions();
}
#endif

//100%
INCLUDE_ASM("ai/motion/wipeoutmotion", cWipeoutMotion_stepGroundMotion);
#ifdef SKIP_ASM
/** Slides the fallen rider one tick over the ground: friction, gravity, and the ground at the new place. */
void cWipeoutMotion::stepGroundMotion()
{
    // The tumbling follows the speed, as a wheel of 80 cm radius would.
    const float kGroundAngVelDamp = 5.0f;
    float curAngVel = Vec4Length(RiderAngVelocity);
    float idealAngVel = Vec4Length(mVelocity) * 0.0125f;
    float dt = mTimeScale * kUpdateTime;
    float newAngVel = curAngVel + (idealAngVel - curAngVel) * kGroundAngVelDamp * dt;
    if (0.001f < curAngVel)
        RiderAngVelocity *= newAngVel / curAngVel;

    // More friction than the board has; a slow slide stops soon, and a wall hardly brakes.
    const tSurfData* snow = SSXApp->Game->SurfPropCache->getSurfData(mSurfaceType);
    t4Vector netVelocity = mVelocity - GroundVelocity;
    t4Vector vnorm = mGroundNormal * Vec4Dot(netVelocity, mGroundNormal);
    t4Vector vperp = netVelocity - vnorm;
    float vperplen = Vec4Length(vperp);
    float wipeoutfriction = cfmGraphEval(snow->SlipFriction, cps2kph(vperplen)) * 3.0f + 1.5f;
    if (vperplen < kph2cps(40.0f)
        && (mUseRootPoseOverride != 0
            || mRiderAnim->getCurrentAnimCategory(kSEQR_Body) == kANCAT_WSlide
            || mRiderAnim->getCurrentAnimCategory(kSEQR_Body) == kANCAT_WSlideNoBoard)) {
        float factor = 1.0f - vperplen * (1.0f / kph2cps(40.0f));
        factor *= factor;
        factor *= factor;
        wipeoutfriction = factor * 40.0f + (1.0f - factor) * wipeoutfriction;
    }
    wipeoutfriction *= bracket(0.0f, mGroundNormal.z + 0.3f, 1.0f);
    if (1.0f / dt < wipeoutfriction)
        wipeoutfriction = 1.0f / dt;

    t4Vector Fgrav = t4vect_ZAxis * kWipeoutGravity;
    t4Vector Ffric = vperp * -wipeoutfriction;
    t4Vector F = Fgrav + Ffric;
    mPosition += mVelocity * dt;
    mVelocity += F * dt;
    float speed = Vec4Length(mVelocity);
    if (kTerminalVelocity < speed)
        mVelocity *= kTerminalVelocity / speed;
    t4Vector wantfront = Vec4Normalize(getFront() + mVelocity * 0.0036000002f);
    alignRiderAxis(mGroundNormal, wantfront, mTimeScale * 2.0f, mTimeScale * deg2rad(380.0f));

    tIntersectInfo ti;
    float param = intersectGround(ti, mGroundNormal);
    if (0.0f <= param) {
        GroundVelocity = ti.Ivel;
        mGroundNormal = ti.Inorm;
        mSurfaceType = ti.Stype;
        mGroundContactPoint = ti.Ipos;
        SnowOffset = Vec4Dot(mPosition - ti.Ipos, mGroundNormal);
        float depth3g = mAnimModel->ScaleVect.x * snow->PowderDepth3G;
        float depth = Vec4Dot(mPosition - ti.Ipos, ti.Inorm);
        if (depth < -depth3g) {
            float speed = Vec4Length(ti.Ivel);
            float normSpeed = Vec4Dot(mVelocity, ti.Inorm);
            if (normSpeed < 0.0f)
                mVelocity -= ti.Inorm * normSpeed;
            mPosition -= ti.Inorm * (depth + depth3g);
            mRiderHandler->recordSprayBurst(&ti.Ipos, &ti.Inorm, ti.Stype, speed);
        } else if (depth < 0.0f) {
            float speed = Vec4Length(mVelocity);
            float force = depth * -2700.0f / depth3g - Vec4Dot(mVelocity, mGroundNormal);
            mVelocity += mGroundNormal * (dt * force);
            mRiderHandler->recordSprayBurst(&ti.Ipos, &ti.Inorm, ti.Stype, speed);
        } else if (10.0f < depth) {
            float normSpeed = Vec4Dot(mVelocity, mGroundNormal);
            if (normSpeed < 0.0f)
                mVelocity -= mGroundNormal * normSpeed;
            mAirPredictor->startLaunchIntoAir(mPosition, mVelocity, kTerminalVelocity);
            ForceNaturalAir = 1;
        }
        if (ti.Inst != 0) {
            cInstanceNode* activeNode = ti.Inst->m_pActiveNode;
            if (activeNode != 0)
                activeNode->applyForce(ti, (netVelocity - mVelocity + GroundVelocity) / dt);
        }
        const tSurfData* ground = SSXApp->Game->SurfPropCache->getSurfData(ti.Stype);
        if (ground->IsResetSurface != 0
            || (ti.Patch != 0 && tIntersectInfo::isPatchResetSurface(ti.Patch->m_sSurfaceFlags)))
            checkForReset(false, eAR_ResetSurface);
    } else {
        mAirPredictor->startLaunchIntoAir(mPosition, mVelocity, kTerminalVelocity);
        ForceNaturalAir = 1;
    }
    updateOrientationImplicit();
}
#endif

//100%
INCLUDE_ASM("ai/motion/wipeoutmotion", cWipeoutMotion_resolveGroundMotion);
#ifdef SKIP_ASM
/** Pushes the sliding rider out of walls and bounces the speed off them; under 50 cm/s the slide is over. */
void cWipeoutMotion::resolveGroundMotion()
{
    tIntersectInfo ti;
    cWorldRider w(mSphereTree, true);
    w.useRejectNormal = 1;
    w.rejectNormal = mGroundNormal;
    float param = mOverlapList->terrainIntersect1(w, ti, mWallHint);
    if (0.0f <= param) {
        float dot = Vec4Dot(mGroundNormal, ti.Inorm);
        if (-0.9999f < dot) {
            if (dot < 0.0f)
                ti.Inorm = Vec4Normalize(ti.Inorm - mGroundNormal * dot);
            if (ti.Inst != 0) {
                cInstanceNode* activeNode = ti.Inst->m_pActiveNode;
                if (activeNode != 0)
                    activeNode->updateIntersectInfo(ti);
            }
            t4Vector offset = ti.Inorm * 1.1f * param;
            moveFromCollision(offset);
            t4Vector netVelocity = mVelocity - ti.Ivel;
            float normVel = Vec4Dot(ti.Inorm * -1.0f, netVelocity);
            if (0.0f <= normVel) {
                const float kWallElasticity = 0.5f;
                float newNormVel = bracket(kph2cps(1.0f), normVel * kWallElasticity, kph2cps(20.0f));
                mVelocity += ti.Inorm * (normVel + newNormVel);
            }
        }
    }
    updateBoundBox(0);
    checkObjectCollisions(0);
    checkOpponentCollisions();
    if (ForceNaturalAir != 0) {
        ForceNaturalAir = 0;
        WipeoutMotionState = kWMS_Air;
    }
    const float slowSpeed = 50.0f;
    if (Vec4Length(mVelocity) < slowSpeed)
        mVelocity = t4vect_Zero;
}
#endif

//100%
INCLUDE_ASM("ai/motion/wipeoutmotion", cWipeoutMotion_intersectGround);
#ifdef SKIP_ASM
/**
 * The ground on a line of 2 m each way along groundNorm; takes over its patch and tells its object.
 *
 * @return where on the line: 0.5 is the rider's position; negative without ground
 */
float cWipeoutMotion::intersectGround(tIntersectInfo& ti, const t4Vector& groundNorm)
{
    const t4Vector& groundPos = mPosition;
    const float kIntersectLineHalfLen = 200.0f;
    cWorldLine line(groundPos - groundNorm * kIntersectLineHalfLen,
                    groundPos + groundNorm * kIntersectLineHalfLen,
                    0.575f, kIntPrecision_High);
    float param = mOverlapList->terrainIntersect1(line, ti, mLineHint);
    if (param >= 0.0f) {
        if (ti.Patch) {
            mGroundPolyId = ti.Patch->m_RID;
            PatchUV.x = ti.u;
            PatchUV.y = ti.v;
            SurfaceFlags = ti.Patch->m_sSurfaceFlags;
        } else {
            mGroundPolyId = 0xFFFFFFFF;
        }
        if (ti.Inst) {
            cInstanceNode* activeNode = ti.Inst->m_pActiveNode;
            if (activeNode)
                activeNode->updateIntersectInfo(ti);
        }
    }
    return param;
}
#endif

//100%
INCLUDE_ASM("ai/motion/wipeoutmotion", cWipeoutMotion_writeToReplayFrame);
#ifdef SKIP_ASM
void cWipeoutMotion::writeToReplayFrame(cReplayFramePtr* data)
{
    cWipeoutMotionState* r = this;
    data->write((const char*)r, sizeof(cWipeoutMotionState));
}
#endif

//100%
INCLUDE_ASM("ai/motion/wipeoutmotion", cWipeoutMotion_readFromReplayFrame);
#ifdef SKIP_ASM
void cWipeoutMotion::readFromReplayFrame(cReplayFramePtr* data)
{
    cWipeoutMotionState* r = this;
    data->read((char*)r, sizeof(cWipeoutMotionState));
}
#endif
