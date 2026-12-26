#include "common.h"
#include "ai/ai.h"
#include "ai/airpredictor.h"
#include "ai/rider.h"
#include "ai/rideranim.h"
#include "ai/riderhandler.h"
#include "ai/ridermetrix.h"
#include "animation/animmodel.h"
#include "be/be.h"
#include "be/beintcharacter.h"
#include "be/belocationid.h"
#include "bx/bxutil.h"
#include "bx/math3d.h"
#include "bx/ps2main.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "main/updaterate.h"
#include "pc_hook.h"
#include "replay/replay.h"
#include "sound/audiointerface.h"
#include "sound/ssxaudio.h"
#include "units.h"
#include "util/surfprop.h"
#include "wscript/wscriptman.h"

// What the rider's controls share: leaning, crouching and braking, the boost, the jump, and turning round to ride the
// other way. The sliders move toward what is asked of them over the next frames.
const float kLeanAvgRate = 12.002403f;
const float kLeanMaxRate = 14.001209f;
const float kLeanMaxSpeed = 694.5388f;              // 25 km/h; slower, the rider can lean only so far
const float kLeanRatePowderDamp = 0.756134f;
const float kRailBalanceAvgRate = 7.0f;
const float kRailBalanceMaxRate = 8.0f;
const float kCrouchRate = 6.000109f;
const float kBrakeRate = 2.4997447f;
const float kBoostPowerBarBurn = 0.09040796f;       // a full bar burns for eleven seconds
const float kMinPopStrength = 361.20312f;           // a jump's speed, in cm/s
const float kMaxPopStrength = 708.41425f;           // at kMaxPopStrengthSpeed (35 km/h) and faster
const float kMaxPopStrengthSpeed = 972.18085f;
const float kPopStrengthPerSpeed = 0.35714668f;     // from the one to the other
const float kNaturalAirPopStrength = 0.16339834f;
const float kMissedHalfPipePeakPenalty = 0.7999756f;
const float kMinHopPenaltyTime = 0.53888726f;       // hopping again this soon after landing costs the most speed
const float kMaxHopPenaltyTime = 1.3501327f;
const float kHopPenalty = 0.69398826f;

void cShutdownHandler::OnUpdate(cAI&)
{
}

void cShutdownHandler::OnLoseState(cAI&)
{
}

//100%
INCLUDE_ASM("ai/ridercontrol", setupLean__6cRiderf);
#ifdef SKIP_ASM
void cRider::setupLean(float desLean)
{
    float speedScale = Vec4Length(mVelocity) / kLeanMaxSpeed;
    if (speedScale < 1.0f)
        desLean *= speedScale;
    float desLeanRate = bracket(0.1f, AbsF(desLean - Lean.cur) * kLeanAvgRate, kLeanMaxRate);
    if (mSurfaceType == eST_Snow_Powder || mSurfaceType == eST_Snow_DeepPowder || mSurfaceType == eST_Impassable)
        desLeanRate *= kLeanRatePowderDamp;
    Lean.RateSlide(desLean, desLeanRate * kUpdateTime);
}
#endif

//100%
INCLUDE_ASM("ai/ridercontrol", setupRailBalance__6cRiderf);
#ifdef SKIP_ASM
void cRider::setupRailBalance(float desBal)
{
    float desRate = bracket(0.1f, AbsF(desBal - RailBalance.cur) * kRailBalanceAvgRate, kRailBalanceMaxRate);
    RailBalance.RateSlide(desBal, desRate * kUpdateTime);
}
#endif

//100%
INCLUDE_ASM("ai/ridercontrol", setupCrouchBrake__6cRiderff);
#ifdef SKIP_ASM
/** The brake is the board across the way: it goes to the side the rider leans to. */
static inline float getBrakeSide(const cRider& rider, float desBrake, float thresh)
{
    if (AbsF(rider.Brake.cur) <= thresh && rider.Lean.cur < 0.0f)
        return -desBrake;
    if (rider.Brake.cur < -thresh && rider.Lean.cur < thresh)
        return -desBrake;
    return desBrake;
}

/** Crouches or brakes, never both: the one has to end before the other begins. No braking while sliding backwards. */
void cRider::setupCrouchBrake(float desCrouch, float desBrake)
{
    if (desCrouch > 0.0f && Brake.cur != 0.0f) {
        Brake.RateSlide(0.0f, kBrakeRate * kUpdateTime);
        return;
    }
    if (desBrake > 0.0f && Crouch.cur != 0.0f) {
        Crouch.RateSlide(0.0f, kCrouchRate * kUpdateTime);
        return;
    }
    if (desCrouch > 0.0f && Brake.cur != 0.0f)
        desCrouch = 0.0f;
    float crouchDelta = AbsF(desCrouch - Crouch.cur);
    Crouch.RateSlide(desCrouch, crouchDelta >= 0.1f ? crouchDelta * (kCrouchRate * kUpdateTime)
                                               : 0.1f * (kCrouchRate * kUpdateTime));

    if (desBrake > 0.0f) {
        if (Crouch.cur > 0.0f)
            desBrake = 0.0f;
        else if (Vec4Dot(mVelocity, mGroundForward) < 0.0f)
            desBrake = 0.0f;
    }
    desBrake = getBrakeSide(*this, desBrake, 0.1f);
    Brake.RateSlide(desBrake, bracket(0.1f, AbsF(desBrake - Brake.cur), 1.0f) * (kBrakeRate * kUpdateTime));
}
#endif

//100%
INCLUDE_ASM("ai/ridercontrol", setupBoostWarp__6cRiderbT1);
#ifdef SKIP_ASM
/**
 * Boosts while the button is held and the bar lasts. How strong the boost is depends on how full the bar is when it
 * begins: there are three strengths.
 *
 * @param isPressed  the button went down just now
 */
void cRider::setupBoostWarp(bool isHeld, bool isPressed)
{
    const float kBoostWarpMax = 1.0f;
    const float kBoostWarpMin = 0.25f;

    if (isPressed)
        mRiderHandler->setCheatInput(cCheatFX::kCheatInput_Boost);
    if (isHeld) {
        if (BoostPowerBar > 0.0f) {
            if (mBoostStrength == 0.0f) {
                if (BoostPowerBar > 2.0f / 3.0f)
                    mBoostStrength = kBoostWarpMax;
                else if (BoostPowerBar > 1.0f / 3.0f)
                    mBoostStrength = (kBoostWarpMax + kBoostWarpMin) * 0.5f;
                else
                    mBoostStrength = kBoostWarpMin;
                bxAudio__15cAudioInterface()->TurboOn(this, isPressed);
            }
            if (mPowerUpBoostTimer == 0.0f && mBoostMode != 0 && mUberLevel < eUS_SuperUberMax)
                BoostPowerBar -= kBoostPowerBarBurn * kUpdateTime;
            return;
        }
        if (isPressed)
            bxAudio__15cAudioInterface()->TurboDeny(this);
    }
    if (mBoostStrength > 0.0f)
        bxAudio__15cAudioInterface()->TurboOff(this);
    mBoostStrength = 0.0f;
}
#endif

//100%
INCLUDE_ASM("ai/ridercontrol", applyJumpPop__6cRiderf);
#ifdef SKIP_ASM
// PORT: PS2-only VU0 inline asm: t4vect::operator/= in noreorder mode, for a store that stays out of a delay slot.
static inline void Vec4DivInPlaceNoReorder(t4vect& v, float s)
{
#if EE_INLINE_ASM
    int t;
    __asm__(
        "mfc1      %1, %2\n"
        "qmtc2.ni  %1, $vf3\n"
        "vdiv      Q, $vf0w, $vf3x\n"
        "lqc2      $vf4, %0\n"
        "vwaitq\n"
        "vmulq.xyzw $vf5, $vf4, Q\n"
        ".set push\n"
        ".set noreorder\n"
        "sqc2      $vf5, %0\n"
        ".set pop\n"
        : "+m"(v), "=&r"(t)
        : "f"(s)
        : "memory");
#else
    v /= s;
#endif /* EE_INLINE_ASM */
}

/** Whether a patch of the ground, by its flags, is the edge of a half-pipe. */
static inline int isPatchHalfpipePeak(short flags)
{
    return flags & 0x20;
}

/**
 * Leaves the ground.
 *
 * A jump goes off along the ground's normal and a little forward. On a wall steeper than 50 degrees, riding up, it
 * goes along the wall instead, so that the rider comes down where he left, and scores as a half-pipe's. A jump against
 * the way he moves takes less of his speed the faster he is, and one right after landing costs speed.
 *
 * @param jumpPower  how far he crouched, 0 to 1; negative without a jump (he rides over an edge)
 */
void cRider::applyJumpPop(float jumpPower)
{
    bool isPipe = false;
    float speed = Vec4Length(mVelocity);
    const t4Vector savedVelocity = mVelocity;
    float netPower;
    if (jumpPower < 0.0f) {
        mRiderHandler->AITickOnLoseFocus = -1;
        netPower = kNaturalAirPopStrength;
    } else {
        netPower = jumpPower * jumpPower;
        netPower *= speed < kMaxPopStrengthSpeed
                            ? speed * kPopStrengthPerSpeed + kMinPopStrength
                            : kMaxPopStrength;
        netPower = bracket(kMinPopStrength, netPower, kMaxPopStrength);
    }

    const float kStartVPopCos = fCos(deg2rad(50.0f));
    const float kFullVPopCos = fCos(deg2rad(70.0f));
    if (getMotionState() == MS_Railslide) {
        mVelocity += getUp() * netPower;
    } else {
        const float kPopSlipFactor = 0.2f;
        float slopeFactor = (mGroundNormal.z - kStartVPopCos) * (1.0f / (kFullVPopCos - kStartVPopCos));
        t4Vector popDir = Vec4Normalize(mGroundNormal + mGroundForward * kPopSlipFactor);
        if (mGroundForward.z < 0.0f || slopeFactor < 0.0f || mVelocity.z < 0.0f) {
            mVelocity += popDir * netPower;
        } else {
            // the way he slips and moves, without what leads out from the wall
            t4Vector verticalNorm = Vec4Normalize(t4Vector(mGroundNormal.x, mGroundNormal.y, 0.0f, 0.0f));
            t4Vector verticalSlip =
                    Vec4Normalize(mGroundForward - verticalNorm * Vec4Dot(mGroundForward, verticalNorm));
            t4Vector verticalVel = Vec4Normalize(mVelocity - verticalNorm * Vec4Dot(mVelocity, verticalNorm));
            const float kStartVPopSlipSin = fSin(0.0f);
            const float kFullVPopSlipSin = fSin(deg2rad(20.0f));
            const float kWallPopFactor = 0.5f;
            float slipFactor = slopeFactor * (verticalSlip.z - kStartVPopSlipSin) *
                               (1.0f / (kFullVPopSlipSin - kStartVPopSlipSin));
            slipFactor = bracket(0.0f, slipFactor, 0.95f);
            isPipe = true;
            popDir = Vec4Normalize(popDir * (1.0f - slipFactor) + verticalSlip * slipFactor);
            mVelocity = mVelocity * (1.0f - slipFactor) + verticalVel * (slipFactor * speed) +
                        popDir * netPower * kWallPopFactor;
        }
    }
    SSXApp->Game->Replay->eventJump(mAIIndex, mMetrix->Totals);
    cWScriptMan::TheWScriptMan->eventJump();
    flagEventBoostPowerUp(1, mMetrix->evTakeoff(IsRidingFakie != IsGoofyStance, isPipe));

    // Back to the speed he had, if the jump pushed him back, and the more of it the faster he was.
    if (mGroundNormal.z > kFullVPopCos + 0.02f) {
        t4Vector deltaV = mVelocity - savedVelocity;
        t4Vector savedVelocityLevel = savedVelocity;
        savedVelocityLevel.z = 0.0f;
        deltaV.z = 0.0f;
        if (Vec4Dot(savedVelocityLevel, deltaV) < 0.0f) {
            const float lowerCutoffVel = TerminalVelocity * 0.5f;
            const float upperCutoffVel = TerminalVelocity * 0.7f;
            const float speedFactor = rampStep(lowerCutoffVel, upperCutoffVel, speed);
            mVelocity -= deltaV * speedFactor;
        }
    }

    // Off a wall that is nearly upright (a half-pipe's edge) he goes straight up, a little way off it.
    float lgnz = LastGroundNormal.z;
    t4Vector horizontalGroundNormal = LastGroundNormal;
    horizontalGroundNormal.z = 0.0f;
    if (AbsF(horizontalGroundNormal.x) > 0.0f || AbsF(horizontalGroundNormal.y) > 0.0f)
        Vec4DivInPlaceNoReorder(horizontalGroundNormal, Vec4Length(horizontalGroundNormal));
    else
        horizontalGroundNormal = t4vect_XAxis;
    HalfPipeNormal = horizontalGroundNormal;
    if (lgnz < 0.05f && lgnz > -0.05f) {
        t4Vector perpVel = horizontalGroundNormal * (Vec4Dot(mVelocity, horizontalGroundNormal) /
                                                     Vec4Dot(horizontalGroundNormal, horizontalGroundNormal));
        mVelocity -= perpVel;
        mPosition += horizontalGroundNormal * 4.0f;
        if (!isPatchHalfpipePeak(SurfaceFlags))
            mVelocity *= kMissedHalfPipePeakPenalty;
    }

    float lenv = Vec4Length(mVelocity);
    if (TerminalVelocity < lenv)
        mVelocity *= TerminalVelocity / lenv;
    if (jumpPower >= 0.0f && (mGroundMaterial < kLOCATION_BHP1 || mGroundMaterial > kLOCATION_EHP3) &&
        !PC_HOOK_HANDLED(takeoff_damping, this)) {
        float timeOnGround = (float)(AITick() - mRiderHandler->AITickOnGainFocus) * kUpdateTime;
        float penalty;
        if (timeOnGround <= kMinHopPenaltyTime) {
            penalty = kHopPenalty;
        } else {
            const float blendOutTime = kMaxHopPenaltyTime - kMinHopPenaltyTime;
            float fractionIntoBlendTime = MinOf((timeOnGround - kMinHopPenaltyTime) * (1.0f / blendOutTime), 1.0f);
            penalty = fractionIntoBlendTime + (1.0f - fractionIntoBlendTime) * kHopPenalty;
        }
        mVelocity *= penalty;
    }

    // How much of the jump goes up, for the camera.
    t4Vector levelLeft = Vec3Cross(t4vect_ZAxis, mVelocity);
    float levelLeftLen = Vec4Length(levelLeft);
    if (levelLeftLen > 0.0f) {
        levelLeft *= 1.0f / levelLeftLen;
        float normalTiltSin = Vec4Length(Vec3Cross(levelLeft, mGroundNormal));
        VerticalJump = Vec4Dot(mVelocity, mGroundNormal) * normalTiltSin;
    } else {
        VerticalJump = 0.0f;
    }
    DidPop = jumpPower > 0.0f;
}
#endif

//100%
INCLUDE_ASM("ai/ridercontrol", isChangeFakieGround__6cRider);
#ifdef SKIP_ASM
/** Slides backwards faster than 4 km/h: half a turn about his up axis, to ride that way. */
bool cRider::isChangeFakieGround()
{
    float kFakieSwitchSpeed = kph2cps(4.0f);
    if (Brake.cur != 0.0f)
        return false;
    if (Vec4Dot(mVelocity, mGroundForward) > -kFakieSwitchSpeed)
        return false;
    mRotation = QuatMul(t4Vector(t3Vector(getUp()), 0.0f), mRotation);
    updateOrientationImplicit();
    doChangeFakie();
    return true;
}
#endif

//100%
INCLUDE_ASM("ai/ridercontrol", isChangeFakieAir__6cRider);
#ifdef SKIP_ASM
extern const float kFakieChangeAngle[];     // -0.0: any angle over 90 degrees is backwards

/** About to land backwards: turns the rider round, about his hips. */
bool cRider::isChangeFakieAir()
{
    float kFakieSwitchSpeed = kph2cps(10.0f);
    if (!mAirPredictor->isSimDone())
        return false;

    // How he is to land; on rock, or where he is put back on the track, only the way he goes now counts.
    int surfaceType = mAirPredictor->GuessLandSurface;
    const tSurfData* snow = &SSXApp->Game->SurfPropCache->SurfData[surfaceType];
    t4Vector landNorm;
    t4Vector landVel;
    t4Vector up = RiderRoot.getZAxis();
    if (surfaceType == eST_Rock_WipeOut || snow->IsResetSurface) {
        landNorm = up;
        landVel = mVelocity;
    } else {
        landNorm = mAirPredictor->GuessLandNormal;
        landVel = mAirPredictor->GuessLandVelocity;
    }
    if (Vec4Dot(up, landNorm) < 0.0f)
        return false;
    t4Vector front = RiderRoot.getYAxis();
    float flDot = Vec4Dot(front, mVelocity);
    if (flDot > kFakieSwitchSpeed)
        return false;
    flDot = Vec4Dot(front, landNorm);
    if (flDot > 0.9f)
        return false;
    t4Vector slip = Vec4Normalize(front - landNorm * flDot);
    landVel = Vec4Normalize(landVel - landNorm * Vec4Dot(landVel, landNorm));
    if (Vec4Dot(slip, landVel) > kFakieChangeAngle[0])
        return false;

    t4Vector hip = mAnimModel->getBoneOffset(mBoneHips) - t4vect_Origin;
    hip.z = 0.0f;
    Vec4AddInPlaceNoReorder(mPosition, QuatRotate(mRotation, hip * 2.0f));
    updateOrientationImplicit();
    doChangeFakie();
    mAirPredictor->startLaunchIntoAir(mPosition, mVelocity, kph2cps(120.0f));
    return true;
}
#endif

//100%
INCLUDE_ASM("ai/ridercontrol", doChangeFakie__6cRider);
#ifdef SKIP_ASM
/** Rides the other way: his left is his right now, for his animations, the way he goes and his sliders. */
void cRider::doChangeFakie()
{
    IsRidingFakie ^= 1;
    mRiderAnim->changeHeadingOffset(3.1415927f);
    if (IsRidingFakie)
        mRiderAnim->setHeadingOffset(3.1415927f);
    else
        mRiderAnim->setHeadingOffset(0.0f);
    mRiderAnim->IsFlipped = IsRidingFakie;
    mGroundForward = -mGroundForward;
    mGroundSide = -mGroundSide;
    Lean.cur = -Lean.cur;
    Lean.target = -Lean.target;
    Brake.cur = -Brake.cur;
    Brake.target = -Brake.target;
    TiltBwd.cur = -TiltBwd.cur;
    TiltBwd.target = -TiltBwd.target;
    AnimLean.cur = -AnimLean.cur;
    AnimLean.target = -AnimLean.target;
    BoardPressPivot.cur = -BoardPressPivot.cur;
    BoardPressPivot.target = -BoardPressPivot.target;
}
#endif

//100%
INCLUDE_ASM("ai/ridercontrol", doRailslideModeOrientation__6cRider);
#ifdef SKIP_ASM
/**
 * Turns the rider for the way he rides the rail: along it, along it backwards, or across it. The quaternion (up, 0) is
 * half a turn about his up axis.
 */
void cRider::doRailslideModeOrientation()
{
    int mode = RailslideMode;
    if (mode == kRSM_Fakie) {
        if (!IsRidingFakie) {
            mRotation = QuatMul(t4Vector(t3Vector(getUp()), 0.0f), mRotation);
            updateOrientationImplicit();
            doChangeFakie();
        }
    } else if (mode == kRSM_Riding) {
        if (IsRidingFakie) {
            mRotation = QuatMul(t4Vector(t3Vector(getUp()), 0.0f), mRotation);
            updateOrientationImplicit();
            doChangeFakie();
        }
    } else {
        if (IsRidingFakie) {
            mRotation = QuatMul(t4Vector(t3Vector(getUp()), 0.0f), mRotation);
            updateOrientationImplicit();
            doChangeFakie();
        }
        if (RailslideMode == kRSM_BS) {
            rotateOrientation(getUp(), 1.5707964f);
            mRiderAnim->changeHeadingOffset(1.5707964f);
            mRiderAnim->setHeadingOffset(1.5707964f);
        } else {
            rotateOrientation(getUp(), -1.5707964f);
            mRiderAnim->changeHeadingOffset(-1.5707964f);
            mRiderAnim->setHeadingOffset(-1.5707964f);
        }
    }
    verifyRailslideModeDEBUG();
}
#endif

//100%
INCLUDE_ASM("ai/ridercontrol", undoRailslideModeOrientation__6cRider);
#ifdef SKIP_ASM
/** Off the rail: he faces the way he goes again. In the air only his animation turns back. */
void cRider::undoRailslideModeOrientation()
{
    if (RailslideMode == kRSM_None)
        return;
    if (getMotionState() == MS_Air) {
        if (RailslideMode == kRSM_FS || RailslideMode == kRSM_BS)
            mRiderAnim->setHeadingOffset(0.0f);
        if (RailslideMode == kRSM_FS)
            mRiderAnim->play(kAID_RSFSIntoAir, false, -1.0f);
        else if (RailslideMode == kRSM_BS)
            mRiderAnim->play(kAID_RSBSIntoAir, false, -1.0f);
        else
            mRiderAnim->play(kAID_IntoAir, false, -1.0f);
    } else if (getMotionState() == MS_Ground) {
        if (RailslideMode == kRSM_FS) {
            rotateOrientation(getUp(), 1.5707964f);
            mRiderAnim->changeHeadingOffset(1.5707964f);
            mRiderAnim->setHeadingOffset(0.0f);
        } else if (RailslideMode == kRSM_BS) {
            rotateOrientation(getUp(), -1.5707964f);
            mRiderAnim->changeHeadingOffset(-1.5707964f);
            mRiderAnim->setHeadingOffset(0.0f);
        }
        mRiderAnim->play(kAID_CruiseFwd, false, -1.0f);
    }
    RailslideMode = kRSM_None;
    verifyRailslideModeDEBUG();
}
#endif

//100%
INCLUDE_ASM("ai/ridercontrol", snapAxisIncrement__6cRiderRfT1ff);
#ifdef SKIP_ASM
/** Turns a stick (y, x) to the nearest multiple of @p rad. An axis within @p deadZone of the middle counts as 0. */
void cRider::snapAxisIncrement(float& y, float& x, float rad, float deadZone)
{
    if (AbsF(x) <= deadZone)
        x = 0.0f;
    if (AbsF(y) <= deadZone)
        y = 0.0f;
    float mag = SqrtF(x * x + y * y);
    if (mag == 0.0f)
        return;
    float ang = ATan2F(y, x);
    float div = ang / rad;
    float num = ang < 0.0f ? div + -0.5f : div + 0.5f;
    float s, c;
    fSinCos((float)(int)num * rad, s, c);
    x = bracket(-1.0f, c * mag, 1.0f);
    y = bracket(-1.0f, s * mag, 1.0f);
    if (AbsF(x) < 0.001f)
        x = 0.0f;
    if (AbsF(y) < 0.001f)
        y = 0.0f;
}
#endif

//100%
INCLUDE_ASM("ai/ridercontrol", getStartGateKneeOffset__6cRider);
#ifdef SKIP_ASM
/** In the start gate a small rider bends his knees more than a big one. */
float cRider::getStartGateKneeOffset()
{
    const float myScale = ((cBECharacterInterface*)cBE::getBE()->getInterface(kInt_Character))->getScale(mAIIndex);
    return myScale * -90.0f + 75.0f;
}
#endif

//100%
INCLUDE_ASM("ai/ridercontrol", getStartGateHorizOffset__6cRider);
#ifdef SKIP_ASM
/** How far forward of the others a rider starts for his size: at scale 1, not at all. */
float cRider::getStartGateHorizOffset()
{
    const float myScale = ((cBECharacterInterface*)cBE::getBE()->getInterface(kInt_Character))->getScale(mAIIndex);
    return myScale * 90.0f - 90.0f;
}
#endif

//100%
INCLUDE_ASM("ai/ridercontrol", checkForReaction__6cRider);
#ifdef SKIP_ASM
/** Plays with the upper body only. */
static inline void playReaction(cRider& rider, int animID)
{
    rider.mRiderAnim->GraftMask = rider.GraftFromUpperSpine;
    rider.mRiderAnim->play(animID, false, -1.0f);
    rider.mRiderAnim->GraftMask = (ulong)-1;
}

/** Shows how he likes what flagEventReaction noted, as soon as his arms are free, or not at all after 3 seconds. */
void cRider::checkForReaction()
{
    const int kReactionDecayTime = 180;

    if (ReactionEventType == kREACT_None)
        return;
    if (mRiderAnim->getCurrentAnimCategory(kSEQR_Body) == kANCAT_Bobble)
        return;
    if (mRiderAnim->getCurrentAnimCategory(kSEQR_Graft) != kANCAT_None)
        return;
    if (mRiderAnim->getCurrentAnimCategory(kSEQR_Body) == kANCAT_Land)
        return;
    int delTick = AITick() - ReactionEventTick;
    if (delTick < kReactionDecayTime) {
        if (delTick < 0)
            return;
        switch (ReactionEventType) {
        case kREACT_Pos:
            playReaction(*this, kAID_ReactPositive);
            bxAudio__15cAudioInterface()->SpeakCheer(this, 0);
            break;
        case kREACT_UberPos:
            playReaction(*this, kAID_ReactPositive);
            bxAudio__15cAudioInterface()->SpeakCheer(this, 1);
            break;
        case kREACT_EarnComboPos:
            playReaction(*this, kAID_ReactPositive);
            break;
        case kREACT_Neg:
            playReaction(*this, kAID_ReactNegative);
            break;
        case kREACT_UberOn:
        case kREACT_UberOff:
            if (AbsF(AnimLean.cur) < 0.75f && getControlState() == CS_Cruise)
                mRiderAnim->play(kAID_CruiseBuckleBindings, false, -1.0f);
            break;
        }
    }
    ReactionEventType = kREACT_None;
    ReactionEventTick = -1;
}
#endif
