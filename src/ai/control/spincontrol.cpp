#include "common.h"
#include "ai/airpredictor.h"
#include "ai/control/animslider.h"
#include "ai/control/sliders.h"
#include "ai/control/spincontrol.h"
#include "ai/controlcmd.h"
#include "ai/rider.h"
#include "ai/rideranim.h"
#include "ai/riderhandler.h"
#include "ai/ridermetrix.h"
#include "animation/animmodel.h"
#include "be/be.h"
#include "be/beintbagt.h"
#include "be/beintstat.h"
#include "bx/bxutil.h"
#include "bx/math3d.h"
#include "main/updaterate.h"
#include "pc_hook.h"
#include "replay/frameptr.h"
#include "sound/audiointerface.h"
#include "sound/ssxaudio.h"
#include "units.h"

// Spins, flips and grabs in the air.
//
// A spin goes in half turns and a flip in whole ones: DesSpin and DesFlip are where it ends, CurSpin and CurFlip where
// it is (radians; a spin to the right and a flip forward count up). Holding the stick adds another turn once the last
// is nearly done. The stick's other use, the air adjustment, leans the rider a little (AirAdjSpin, AirAdjFlip). What
// the body shows is the sum: TrickSpin + AirAdjSpin about the up axis, TrickFlip + AirAdjFlip about the side.
const float kMaxSpinAngVel = 7.000385f;             // radians a second, from a full prewind
const float kMaxLateSpinAngVel = 4.4996614f;        // from no prewind, or none to speak of
const float kMinSpinAngVel = 2.9995594f;
const float kStallSpinAngVel = 2.0001318f;          // with the stick held against the turn
const float kMinOutOf0SpinAngVel = 7.500269f;       // coming out: with nothing left to turn
const float kMinOutOf360SpinAngVel = 4.9999924f;    // and with a whole turn left
const float kFlipAngVelFactor = 2.0f / 3.0f;        // a flip is that much slower than a spin
const float kSpinAngVelDecay = 0.79995173f;         // each further turn is slower
const float kTrickBoostFactor = 1.9997503f;         // the trick power-up
const float kSPN_SpeedHi = 0.50025916f;             // what a rider's full spin attribute adds
const float kSPN_StallHi = 0.34949553f;
const float kAirAdjSpinAngVel = 2.9998269f;
const float kAirAdjFlipAngVel = 3.0003655f;
const float kAnimAirAdjRotRate = 10.0f;
const float kPartialLateSpinLagSec = 0.2f;          // how long the stick is held before a flip joins a spin
const float kNullFlipSpinThreshSec = 0.3f;          // how long it is let go before the turn is cut short
const float kNullFlipSpinInputAng = 1.0e30f;        // FlipSpinInputAng with the stick let go
const float kLandSpinoutScale = 0.750038f;

/** tPose::translate, its store kept out of a delay slot as retail has it here. */
static inline void translate(tPose& pose, const t4vect& offset)
{
    Vec4AddInPlaceNoReorder(pose.P, pose.Q.xform(offset));
}

/** What the rider's spin attribute is worth, 0 to 1. */
inline float cSpinControl::getSpinAttrib() const
{
    return ((cBEStatInterface*)cBE::getBE()->getInterface(kInt_Stat))->getSpinAttrib(mAIIndex, mStatsIndex);
}

/** The speed a turn needs to come to an end, the slower the more is left of it. */
static inline float getOutOfAngVel(float angLeft, float maxAngVel)
{
    float outOf = angLeft * (1.0f / deg2rad(360.0f));
    float angVel = outOf * kMinOutOf360SpinAngVel + (1.0f - outOf) * kMinOutOf0SpinAngVel;
    return MaxOf(angVel, maxAngVel);
}

/** How far the rider leans for the stick: all the way, or as he does with the stick let go. */
static inline float getDesAirAdj(float input, const float& maxAng, const float& curAng)
{
    if (input < 0.0f)
        return -maxAng;
    if (input <= 0.0f)
        return curAng;
    return maxAng;
}

/** Slows a turn down over its last kSpinOutOfAng, to a fifth. */
static inline void setOutOfAngVel(float& angVel, float angLeft, float maxAngVel)
{
    const float kSpinEndAbruptness = 0.8f;
    float outOf = angLeft / kSpinOutOfAng;
    float rate;
    if (outOf <= 1.0f)
        rate = maxAngVel * (outOf * kSpinEndAbruptness + (1.0f - kSpinEndAbruptness));
    else
        rate = maxAngVel;
    angVel = rate;
}

/** What is left of a turn of @p turn when it has gone too far to be called off. */
static inline float getAbortAng(float turn)
{
    return turn - kIntoSpinAbortAng;
}

/** One of eight animations by the angle of a spin (x, to the right) and a flip (y, forward). */
static inline int pickAnim(float ang, int left, int fwdLeft, int fwd, int fwdRight, int bwdLeft, int bwd, int bwdRight,
                           int right)
{
    if (AbsF(ang) > deg2rad(157.5f))
        return left;
    if (ang > deg2rad(112.5f))
        return fwdLeft;
    if (ang > deg2rad(67.5f))
        return fwd;
    if (ang > deg2rad(22.5f))
        return fwdRight;
    if (ang < -deg2rad(112.5f))
        return bwdLeft;
    if (ang < -deg2rad(67.5f))
        return bwd;
    if (ang < -deg2rad(22.5f))
        return bwdRight;
    return right;
}

/** 1, 0 or -1. */
static inline float getSign(float a, float b)
{
    if (a >= b) {
        if (a > b)
            return 1.0f;
        return 0.0f;
    }
    return -1.0f;
}

//100%
INCLUDE_ASM("ai/control/spincontrol", cSpinControl_gainFocus);
#ifdef SKIP_ASM
/** Off the ground. A spin or flip wound up before the jump starts at once, the faster the more it was wound. */
void cSpinControl::gainFocus(eControlState prev)
{
    CurrentGrab = kNoGrab;
    GrabState = kGS_Start;
    CurFlip = 0.0f;
    CurSpin = 0.0f;
    DesFlip = 0.0f;
    DesSpin = 0.0f;
    TrickSpin = 0.0f;
    TrickFlip = 0.0f;
    AirAdjSpin = 0.0f;
    AirAdjFlip = 0.0f;
    TotalSpinAng = 0.0f;
    TotalFlipAng = 0.0f;
    MaxSpinAngVel = kMaxLateSpinAngVel;
    MaxFlipAngVel = kMaxLateSpinAngVel;
    FlipAxisWeight = 0.0f;
    IsPartialLateSpin = false;
    mSpinRate = 0.0f;
    mFlipRate = 0.0f;
    DesSpinInputSec = 0.0f;
    FlipSpinInputAng = kNullFlipSpinInputAng;
    DesFlipInputSec = 0.0f;
    NullFlipSpinInputSec = 0.0f;
    if (PrewindSpin.cur != 0.0f || PrewindFlip.cur != 0.0f) {
        SpinState = kSS_Into;
        float power = AbsF(PrewindFlip.cur) < AbsF(PrewindSpin.cur) ? AbsF(PrewindSpin.cur) : AbsF(PrewindFlip.cur);
        if (PrewindSpin.cur != 0.0f)
            mSpinRate = MaxSpinAngVel = MaxOf(power * kMaxSpinAngVel, kMaxLateSpinAngVel);
        if (PrewindFlip.cur != 0.0f)
            mFlipRate = MaxFlipAngVel = MaxOf(power * kMaxSpinAngVel, kMaxLateSpinAngVel) * kFlipAngVelFactor;
        FlipAxisWeight = calcFlipAxisWeight();
        initDesSpin(PrewindFlip.cur, PrewindSpin.cur);
        float spinAttrib = getSpinAttrib();
        float playRate = (spinAttrib * kSPN_SpeedHi + 1.0f) * MaxOf(mFlipRate, mSpinRate) * (1.0f / kMaxSpinAngVel);
        mRiderAnim->getCurrentAnimSequence(kSEQR_Body)->TimeScale = playRate;
        AirAdjState = kAS_Spin;
    } else {
        AirAdjState = kAS_AirAdj;
        SpinState = kSS_None;
    }
}
#endif

//100%
INCLUDE_ASM("ai/control/spincontrol", cSpinControl_update);
#ifdef SKIP_ASM
void cSpinControl::update(const tSpinCmd& cmd)
{
    if (checkForReset(cmd.Reset, eAR_None))
        return;
    if (cmd.Handplant && SpinState == kSS_None && checkHandplantCollisions(cmd.getAirAdjRotFB() > 0.5f))
        return;
    if (checkRailBoardCollisions())
        return;

    float flipAdj = cmd.getFlipAdjust();
    float spinAdj = cmd.getSpinAdjust();
    int grabID = cmd.GrabID;
    PC_HOOK(grab_id, static_cast<cRider*>(this), &grabID); // PC: a grab past kGrabDB is none (pc/net/race.cpp)
    float fbRotAdj = cmd.getAirAdjRotFB();
    float lrRotAdj = cmd.getAirAdjRotLR();

    // The left stick leans the rider in the air. With the late spin button it spins him instead, until both are let go.
    if (AirAdjState == kAS_AirAdj) {
        if (cmd.LateSpin) {
            if (lrRotAdj != 0.0f || fbRotAdj != 0.0f)
                AirAdjState = kAS_LateSpin;
        }
    } else if (spinAdj != 0.0f || flipAdj != 0.0f) {
        AirAdjState = kAS_AirAdj;
    }
    if (AirAdjState == kAS_LateSpin) {
        if (cmd.LateSpin)
            grabID = kNoGrab;
        else
            AirAdjState = kAS_Spin;
    }
    if (AirAdjState == kAS_Spin || AirAdjState == kAS_LateSpin) {
        if (lrRotAdj == 0.0f && fbRotAdj == 0.0f && NullFlipSpinInputSec > kNullFlipSpinThreshSec)
            AirAdjState = kAS_AirAdj;
        if (spinAdj == 0.0f)
            spinAdj = lrRotAdj;
        if (flipAdj == 0.0f)
            flipAdj = fbRotAdj;
        lrRotAdj = fbRotAdj = 0.0f;
    }

    bool isGrab = isGrabPlaying(grabID, cmd.Tweak);
    if (!isGrab && AirAdjState == kAS_None)
        AirAdjState = kAS_AirAdj;

    PressMode = kPM_None;
    float maxAdjFlip = kMaxAdjFlipAng;
    float fbPress = cmd.getBoardPress();
    if (fbPress != 0.0f) {
        fbRotAdj = fbPress;
        maxAdjFlip = kMaxPressFlipAng;
        if (AirAdjFlip < 0.0f || (AirAdjFlip == 0.0f && fbRotAdj < 0.0f))
            PressMode = kPM_Tail;
        else
            PressMode = kPM_Nose;
    }
    setupBoostWarp(false, false);

    int prevSpinState = SpinState;
    if (isGrab) {
        lrRotAdj = fbRotAdj = 0.0f;
        if (AirAdjState == kAS_AirAdj)
            AirAdjState = kAS_None;
    } else if (prevSpinState == kSS_None) {
        if (mRiderAnim->getCurrentAnimID(kSEQR_Body) != kAID_ChangeFakieAir && !checkChangeFakieAir() &&
            (spinAdj != 0.0f || flipAdj != 0.0f)) {
            snapAxisIncrement(flipAdj, spinAdj, deg2rad(45.0f), 0.0f);
            initDesSpin(flipAdj, spinAdj);
            TotalSpinAng = 0.0f;
            TotalFlipAng = 0.0f;
            mSpinRate = MaxSpinAngVel = kMaxLateSpinAngVel;
            mFlipRate = MaxFlipAngVel = kMaxLateSpinAngVel * kFlipAngVelFactor;
            SpinState = kSS_Into;
            flagEventBoostPowerUp(1, mMetrix->evLateSpin(IsRidingFakie != IsGoofyStance));
        }
    }

    if (SpinState == kSS_Into) {
        if (DesSpin == 0.0f && DesFlip == 0.0f) {
            spinAdj = 0.0f;
            flipAdj = 0.0f;
            if (CurSpin == 0.0f && CurFlip == 0.0f)
                SpinState = kSS_None;
        } else if (AbsF(CurSpin - DesSpin) < getAbortAng(deg2rad(180.0f)) &&
                   AbsF(CurFlip - DesFlip) < getAbortAng(deg2rad(360.0f))) {
            SpinState = kSS_Cycle;
        } else if (spinAdj == 0.0f && flipAdj == 0.0f) {
            // let go at once: no spin after all
            DesSpin = 0.0f;
            DesFlip = 0.0f;
        }
    } else if (SpinState == kSS_Cycle) {
        if (spinAdj == 0.0f && flipAdj == 0.0f) {
            // Let go: what is left ends at the nearer half turn (or whole flip).
            NullFlipSpinInputSec += kUpdateTime;
            float endSpin = DesSpin;
            if (AbsF(endSpin - CurSpin) > deg2rad(180.0f)) {
                if (endSpin < 0.0f)
                    endSpin += deg2rad(180.0f);
                else
                    endSpin -= deg2rad(180.0f);
            }
            float endFlip = DesFlip;
            if (AbsF(endFlip - CurFlip) > deg2rad(360.0f)) {
                if (endFlip < 0.0f)
                    endFlip += deg2rad(360.0f);
                else
                    endFlip -= deg2rad(360.0f);
            }
            float spinOutThreshAng = 0.0f;
            if (NullFlipSpinInputSec > kNullFlipSpinThreshSec) {
                DesSpin = endSpin;
                DesFlip = endFlip;
                spinOutThreshAng = kSpinOutOfAng;
            }
            if (AbsF(endSpin - CurSpin) <= spinOutThreshAng && AbsF(endFlip - CurFlip) <= spinOutThreshAng)
                SpinState = kSS_OutOf;
        } else {
            NullFlipSpinInputSec = 0.0f;
            if (spinAdj == 0.0f)
                DesSpinInputSec = 0.0f;
            else
                DesSpinInputSec += kUpdateTime;
            if (flipAdj == 0.0f)
                DesFlipInputSec = 0.0f;
            else
                DesFlipInputSec += kUpdateTime;

            // Still held as the turn comes round: one more, on the way it goes. A first one, joining a spin or a grab,
            // waits for kPartialLateSpinLagSec. From the second on they get slower.
            float& desSpin = DesSpin;
            if (AbsF(CurSpin - desSpin) <= kSpinOutOfAng) {
                float reqSpinSec = desSpin == 0.0f ? kPartialLateSpinLagSec : 0.0f;
                if (DesSpinInputSec > reqSpinSec) {
                    float nextSpin;
                    if (desSpin == 0.0f) {
                        IsPartialLateSpin = true;
                        nextSpin = spinAdj < 0.0f ? -deg2rad(180.0f) : deg2rad(180.0f);
                    } else {
                        nextSpin = desSpin < 0.0f ? desSpin - deg2rad(180.0f) : desSpin + deg2rad(180.0f);
                    }
                    desSpin = nextSpin;
                    if (AbsF(DesSpin) > kSpinNoDecayThresh)
                        MaxSpinAngVel = MaxOf(MaxSpinAngVel * kSpinAngVelDecay, kMinSpinAngVel);
                }
            }
            const float kFlipAngVelDecay = 0.6399228f;
            float& desFlip = DesFlip;
            if (AbsF(CurFlip - desFlip) <= kSpinOutOfAng) {
                float reqFlipSec = desFlip == 0.0f ? kPartialLateSpinLagSec : 0.0f;
                if (DesFlipInputSec > reqFlipSec) {
                    float nextFlip;
                    if (desFlip == 0.0f) {
                        IsPartialLateSpin = true;
                        nextFlip = flipAdj < 0.0f ? -deg2rad(360.0f) : deg2rad(360.0f);
                    } else {
                        nextFlip = desFlip < 0.0f ? desFlip - deg2rad(360.0f) : desFlip + deg2rad(360.0f);
                    }
                    desFlip = nextFlip;
                    if (AbsF(DesFlip) > kFlipNoDecayThresh)
                        MaxFlipAngVel = MaxOf(MaxFlipAngVel * kFlipAngVelDecay, kMinSpinAngVel);
                }
            }
            if (isGrab)
                IsPartialLateSpin = true;
        }
    } else if (SpinState == kSS_OutOf) {
        AirAdjState = kAS_AirAdj;
        spinAdj = 0.0f;
        flipAdj = 0.0f;
        if (CurSpin == DesSpin && CurFlip == DesFlip) {
            SpinState = kSS_None;
            CurSpin = 0.0f;
            DesSpin = 0.0f;
            CurFlip = 0.0f;
            DesFlip = 0.0f;
            IsPartialLateSpin = false;
        } else if (!isGrab && mRiderAnim->getCurrentAnimID(kSEQR_Body) != kAID_ChangeFakieAir) {
            checkChangeFakieAir();
        } else if (DesFlip != CurFlip) {
            if ((CurFlip < 0.0f && fbRotAdj > 0.0f) || (CurFlip > 0.0f && fbRotAdj < 0.0f))
                fbRotAdj = -fbRotAdj;
        }
    }

    // How fast it turns now.
    float afStall = 1.0f / (getSpinAttrib() * kSPN_StallHi + 1.0f);
    float afSpeed = getSpinAttrib() * kSPN_SpeedHi + 1.0f;
    if (flipAdj == 0.0f && spinAdj == 0.0f)
        FlipSpinInputAng = kNullFlipSpinInputAng;
    else
        FlipSpinInputAng = ATan2F(flipAdj, spinAdj);

    if (DesSpin == CurSpin) {
        mSpinRate = 0.0f;
    } else if (spinAdj * DesSpin < 0.0f) {
        mSpinRate = MinOf(MaxSpinAngVel, afStall * kStallSpinAngVel);
    } else {
        if (spinAdj != 0.0f) {
            mSpinRate = MaxSpinAngVel;
        } else {
            float angLeft = CurSpin - DesSpin;
            float maxRate = MaxSpinAngVel;
            if (flipAdj == 0.0f)
                maxRate = getOutOfAngVel(AbsF(angLeft), maxRate);
            setOutOfAngVel(mSpinRate, AbsF(angLeft), maxRate);
        }
        mSpinRate *= afSpeed;
        if (mPowerUpTrickTimer > 0.0f)
            mSpinRate *= kTrickBoostFactor;
    }

    if (DesFlip == CurFlip) {
        mFlipRate = 0.0f;
    } else if (flipAdj * DesFlip < 0.0f) {
        mFlipRate = MinOf(MaxFlipAngVel, afStall * kStallSpinAngVel);
    } else {
        if (flipAdj != 0.0f) {
            mFlipRate = MaxFlipAngVel;
        } else {
            float angLeft = CurFlip - DesFlip;
            float maxRate = MaxFlipAngVel;
            if (spinAdj == 0.0f)
                maxRate = getOutOfAngVel(AbsF(angLeft), maxRate);
            setOutOfAngVel(mFlipRate, AbsF(angLeft), maxRate);
        }
        mFlipRate *= afSpeed;
        if (mPowerUpTrickTimer > 0.0f)
            mFlipRate *= kTrickBoostFactor;
    }

    const float kAirAdjInputThresh = 0.2f;
    const float kAirAdjDampFactor = 10.0f;
    if (AbsF(lrRotAdj) < kAirAdjInputThresh)
        lrRotAdj = 0.0f;
    if (AbsF(fbRotAdj) < kAirAdjInputThresh)
        fbRotAdj = 0.0f;

    // Leaning the way the trick turns brings it on: that much less is left to turn.
    float prevTotalSpin = CurSpin;
    float prevTotalFlip = CurFlip;
    {
        float desLR = getDesAirAdj(lrRotAdj, kMaxAdjSpinAng, AirAdjSpin);
        float prevAirAdjSpin = AirAdjSpin;
        AirAdjSpin = rateslide(prevAirAdjSpin, desLR,
                               (AbsF(lrRotAdj) * 0.5f + 0.5f) *
                                       (bracket(0.1f, AbsF(desLR - prevAirAdjSpin) * kAirAdjDampFactor / kMaxAdjSpinAng,
                                                1.0f) *
                                        (kAirAdjSpinAngVel * kUpdateTime)));
        if (CurSpin < DesSpin)
            CurSpin = MinOf(DesSpin, CurSpin + AirAdjSpin - prevAirAdjSpin);
        else if (DesSpin < CurSpin)
            CurSpin = MaxOf(DesSpin, CurSpin + AirAdjSpin - prevAirAdjSpin);
        float prevSpin = CurSpin;
        CurSpin = rateslide(prevSpin, DesSpin, mSpinRate * kUpdateTime);
        TrickSpin += CurSpin - prevSpin;
    }
    {
        float desFB = getDesAirAdj(fbRotAdj, maxAdjFlip, AirAdjFlip);
        if (desFB > 0.0f)
            desFB = MinOf(kAirAdjFwdMaxAng, desFB);
        float prevAirAdjFlip = AirAdjFlip;
        AirAdjFlip = rateslide(prevAirAdjFlip, desFB,
                               (AbsF(fbRotAdj) * 0.5f + 0.5f) *
                                       (bracket(0.1f, AbsF(desFB - prevAirAdjFlip) * kAirAdjDampFactor / kMaxAdjFlipAng,
                                                1.0f) *
                                        (kAirAdjFlipAngVel * kUpdateTime)));
        if (CurFlip < DesFlip)
            CurFlip = MinOf(DesFlip, CurFlip + AirAdjFlip - prevAirAdjFlip);
        else if (DesFlip < CurFlip)
            CurFlip = MaxOf(DesFlip, CurFlip + AirAdjFlip - prevAirAdjFlip);
        float prevFlip = CurFlip;
        CurFlip = rateslide(prevFlip, DesFlip, mFlipRate * kUpdateTime);
        TrickFlip += CurFlip - prevFlip;
    }
    TotalSpinAng += CurSpin - prevTotalSpin;
    TotalFlipAng += CurFlip - prevTotalFlip;

    flagEventBoostPowerUp(1, mMetrix->evSpin(IsGoofyStance ? -TotalSpinAng : TotalSpinAng));
    flagEventBoostPowerUp(1, mMetrix->evFlip(TotalFlipAng));

    int curID = mRiderAnim->getCurrentAnimID(kSEQR_Body);
    int desID = curID;
    slideAirAdjRotLR(*this, AirAdjSpin * (1.0f / kMaxAdjSpinAng), kAnimAirAdjRotRate * kUpdateTime);
    slideAirAdjRotFB(*this, AirAdjFlip * (1.0f / kMaxAdjFlipAng), kAnimAirAdjRotRate * kUpdateTime);

    if (!isGrab && curID != kAID_ChangeFakieAir) {
        if (AirAdjSpin != 0.0f || AirAdjFlip != 0.0f) {
            if (mRiderAnim->getCurrentAnimCategory(kSEQR_Body) != kANCAT_IntoAir) {
                float ang = ATan2F(AirAdjRotFB.cur, IsRidingFakie ? -AirAdjRotLR.cur : AirAdjRotLR.cur);
                desID = pickAnim(ang, kAID_IntoAirAdjL, kAID_IntoAirAdjFwdL, kAID_IntoAirAdjFwd, kAID_IntoAirAdjFwdR,
                                 kAID_IntoAirAdjBwdL, kAID_IntoAirAdjBwd, kAID_IntoAirAdjBwdR, kAID_IntoAirAdjR);
            }
        } else if (prevSpinState == kSS_None && (SpinState == kSS_Into || SpinState == kSS_Cycle)) {
            float ang = IsRidingFakie ? ATan2F(flipAdj, -spinAdj) : ATan2F(flipAdj, spinAdj);
            desID = pickAnim(ang, kAID_IntoSpinFS, kAID_IntoMistyFS, kAID_IntoFlipFwd, kAID_IntoMistyBS,
                             kAID_IntoRodeoFS, kAID_IntoFlipBwd, kAID_IntoRodeoBS, kAID_IntoSpinBS);
            float playRate =
                    (getSpinAttrib() * kSPN_SpeedHi + 1.0f) * MaxOf(mFlipRate, mSpinRate) * (1.0f / kMaxSpinAngVel);
            mRiderAnim->FrameRateFactor = playRate;
        } else if (SpinState == kSS_Into && DesSpin == 0.0f && DesFlip == 0.0f) {
            desID = kAID_AirCycle;
        } else if (SpinState == kSS_Cycle) {
            // A flip that joined a spin, or a spin after a grab, shows once the body is free.
            if (IsPartialLateSpin && mRiderAnim->getCurrentAnimCategory(kSEQR_Body) == kANCAT_AirCycle &&
                !(CurSpin == DesSpin && CurFlip == DesFlip) &&
                (mRiderAnim->isCurrentAnimEndFlag(kSEQR_Body) || desID == kAID_AirCycle)) {
                float flipDir = getSign(DesFlip, CurFlip);
                float spinDir = getSign(DesSpin, CurSpin);
                float ang = IsRidingFakie ? ATan2F(flipDir, -spinDir) : ATan2F(flipDir, spinDir);
                desID = pickAnim(ang, kAID_MistyFSCycle, kAID_MistyFSCycle, kAID_MistyBSCycle, kAID_MistyBSCycle,
                                 kAID_RodeoFSCycle, kAID_RodeoFSCycle, kAID_RodeoBSCycle, kAID_RodeoBSCycle);
            }
        } else if (prevSpinState != kSS_OutOf && SpinState == kSS_OutOf) {
            switch (desID) {
            case kAID_IntoSpinBS:
            case kAID_RSBSIntoSpinBS:
            case kAID_RSFSIntoSpinBS:
            case kAID_SpinBSCycle:
                desID = kAID_OutOfSpinBS;
                break;
            case kAID_IntoSpinFS:
            case kAID_RSBSIntoSpinFS:
            case kAID_RSFSIntoSpinFS:
            case kAID_SpinFSCycle:
                desID = kAID_OutOfSpinFS;
                break;
            case kAID_IntoFlipBwd:
            case kAID_RSFSIntoFlipBwd:
            case kAID_FlipBwdCycle:
                desID = kAID_OutOfFlipBwd;
                break;
            case kAID_IntoFlipFwd:
            case kAID_RSBSIntoFlipBwd:
            case kAID_RSBSIntoFlipFwd:
            case kAID_RSFSIntoFlipFwd:
            case kAID_FlipFwdCycle:
                desID = kAID_OutOfFlipFwd;
                break;
            case kAID_IntoMistyBS:
            case kAID_MistyBSCycle:
                desID = kAID_OutOfMistyBS;
                break;
            case kAID_IntoMistyFS:
            case kAID_MistyFSCycle:
                desID = kAID_OutOfMistyFS;
                break;
            case kAID_IntoRodeoBS:
            case kAID_RodeoBSCycle:
                desID = kAID_OutOfRodeoBS;
                break;
            case kAID_IntoRodeoFS:
            case kAID_RodeoFSCycle:
                desID = kAID_OutOfRodeoFS;
                break;
            default:
                desID = kAID_AirCycle;
                break;
            }
            if (desID == curID)
                return;

            // The animation ends with the trick.
            float outOfAnimDur = mRiderAnim->getAIAnimDuration(desID);
            float outOfSpin = AbsF(CurSpin - DesSpin);
            float outOfFlip = AbsF(CurFlip - DesFlip);
            float spinSec = outOfSpin / getOutOfAngVel(outOfSpin, MaxSpinAngVel);
            float flipSec = outOfFlip / getOutOfAngVel(outOfFlip, MaxFlipAngVel);
            if (spinSec < flipSec)
                spinSec = flipSec;
            if (mPowerUpTrickTimer > 0.0f)
                spinSec *= 1.0f / kTrickBoostFactor;
            spinSec *= 1.0f / (getSpinAttrib() * kSPN_SpeedHi + 1.0f);
            float playRate = 2.0f;
            if (spinSec > 0.001f)
                playRate = outOfAnimDur / spinSec;
            mRiderAnim->FrameRateFactor = MinOf(playRate, 2.0f);
        } else if (mAirPredictor->isSimDone()) {
            float airTimeLeft = mAirPredictor->getAirTimeLeft();
            float outOfAirAnimDur = mRiderAnim->getAIAnimDuration(kAID_OutOfAir);
            if (desID == kAID_AirCycle && outOfAirAnimDur >= airTimeLeft) {
                float playRate = 1.0f;
                if (airTimeLeft > 0.001f)
                    playRate = outOfAirAnimDur / airTimeLeft;
                desID = kAID_OutOfAir;
                mRiderAnim->FrameRateFactor = MinOf(playRate, 2.0f);
            } else if (desID == kAID_OutOfAir && outOfAirAnimDur < airTimeLeft) {
                desID = kAID_AirCycle;
            }
        }
    }
    if (desID != curID) {
        mRiderAnim->play(desID, false, -1.0f);
        mRiderAnim->FrameRateFactor = 1.0f;
    }
}
#endif

//100%
INCLUDE_ASM("ai/control/spincontrol", cSpinControl_loseFocus);
#ifdef SKIP_ASM
/** Lands as he is turned; what was left of the spin turns him on over the ground. */
void cSpinControl::loseFocus(eControlState next)
{
    mRiderAnim->blendOutAll(kSEQR_Graft, kBlendOutGraft);
    setPrewindSpin(*this, 0.0f);
    setPrewindFlip(*this, 0.0f);
    slideAirAdjRotFB(*this, 0.0f, kUpdateTime);
    slideAirAdjRotLR(*this, 0.0f, kUpdateTime);
    applyFlipSpinAngle(getOrientation());
    updateOrientationImplicit();
    mSpinRate *= kLandSpinoutScale;
    if (mSpinRate > deg2rad(270.0f))
        mSpinRate = deg2rad(450.0f);
    else if (mSpinRate > deg2rad(180.0f))
        mSpinRate = deg2rad(270.0f);
    else if (mSpinRate > 0.0f)
        mSpinRate = deg2rad(90.0f);
    else
        mSpinRate = 0.0f;
    mFlipRate = 0.0f;
    if (CurSpin > DesSpin)
        mSpinRate = -mSpinRate;
}
#endif

//100%
INCLUDE_ASM("ai/control/spincontrol", cSpinControl_applyFlipSpinAngle);
#ifdef SKIP_ASM
/** Turns the rider by his spin and flip, about his hips. */
void cSpinControl::applyFlipSpinAngle(tPose& root)
{
    float spinAng = -(TrickSpin + AirAdjSpin);
    float flipAng = TrickFlip + AirAdjFlip;
    t4Vector center = mAnimModel->getBoneOffset(mBoneHips) - t4vect_Origin;
    translate(root, center);
    root.rotate(t4vect_ZAxis, spinAng);

    float desWeight = calcFlipAxisWeight();
    FlipAxisWeight = rateslide(FlipAxisWeight, desWeight, AbsF(FlipAxisWeight - desWeight) * (2.0f * kUpdateTime));
    t4Vector flipAxis = Vec4Normalize(t4vect_YAxis * FlipAxisWeight - t4vect_XAxis * (1.0f - FlipAxisWeight));
    root.rotate(flipAxis, flipAng);
    root.translate(-center);
}
#endif

//100%
INCLUDE_ASM("ai/control/spincontrol", cSpinControl_calcFlipAxisWeight);
#ifdef SKIP_ASM
/**
 * How far the flip's axis tilts from the rider's side toward his front: all the way for a fast spin and flip at the
 * same speed (a cork), not at all for one of them alone.
 */
float cSpinControl::calcFlipAxisWeight() const
{
    const float kMagCutoff = 0.3f;

    float mag = SqrtF(mSpinRate * mSpinRate + mFlipRate * mFlipRate) * (1.0f / kMaxSpinAngVel);
    float ang = ATan2F(AbsF(mFlipRate), AbsF(mSpinRate));
    float magScale = bracket(0.0f, mag - kMagCutoff, 1.0f - kMagCutoff) * (1.0f / (1.0f - kMagCutoff));
    float angScale = 1.0f - AbsF(ang - deg2rad(45.0f)) / deg2rad(45.0f);
    return magScale * angScale;
}
#endif

//100%
INCLUDE_ASM("ai/control/spincontrol", cSpinControl_isGrabPlaying);
#ifdef SKIP_ASM
/**
 * Runs the grab. It is locked once the hand is on its way, counts while it is held, can be tweaked (with an uber
 * running: the uber trick) and is over when it is let go; the next one starts once the body is free.
 *
 * @param grabHeld  the grab held now, or kNoGrab
 * @return true while the body plays a grab
 */
bool cSpinControl::isGrabPlaying(int grabHeld, bool isTweaked)
{
    // what the animations flag
    const int kEventEarlyBail = 0;
    const int kEventHold = 1;
    const int kEventLandable = 2;
    const int kEventLateBail = 3;

    float playRate = getGrabAnimSpeedScale();
    cBEBAGTInterface* grabTable = (cBEBAGTInterface*)cBE::getBE()->getInterface(kInt_BAGT);
    bool isSuperUber = mUberLevel >= eUS_SuperUberCapable;

    if (GrabState == kGS_Start) {
        if (grabHeld == kNoGrab) {
            if (CurrentGrab != grabHeld) {
                mRiderAnim->getCurrentAnimSequence(kSEQR_Body)->TimeScale = -1.0f;
                mRiderAnim->play(kAID_AirCycle, false, -1.0f);
                CurrentGrab = grabHeld;
            }
        } else if (CurrentGrab != grabHeld) {
            CurrentGrab = grabHeld;
            if (mRiderAnim->getCurrentAnimCategory(kSEQR_Body) == kANCAT_Grab)
                mRiderAnim->play(grabTable->getGrabAnim(mAIIndex, CurrentGrab), true, -1.0f);
            else
                mRiderAnim->play(grabTable->getGrabAnim(mAIIndex, CurrentGrab), false, -1.0f);
            mRiderAnim->getCurrentAnimSequence(kSEQR_Body)->TimeScale = playRate;
        } else if (mRiderAnim->getCurrentAnimSequence(kSEQR_Body)->isEventSet(kEventEarlyBail)) {
            GrabState = kGS_Locked;
        }
    }
    if (GrabState == kGS_Locked) {
        if (mRiderAnim->getCurrentAnimSequence(kSEQR_Body)->isEventSet(kEventHold)) {
            flagEventBoostPowerUp(1, mMetrix->evGrabHold(grabTable->getGrabName(mAIIndex, CurrentGrab)));
            mRiderAnim->getCurrentAnimSequence(kSEQR_Body)->TimeScale = 0.0f;
            if (grabTable->getGrabCycleAnim(mAIIndex, CurrentGrab) != kAID_Invalid) {
                mRiderAnim->play(grabTable->getGrabCycleAnim(mAIIndex, CurrentGrab), false, -1.0f);
                mRiderAnim->getCurrentAnimSequence(kSEQR_Graft)->TimeScale = playRate;
            }
            GrabState = kGS_Hold;
        }
    }
    if (GrabState == kGS_Hold) {
        if (grabHeld != CurrentGrab) {
            flagEventBoostPowerUp(1, mMetrix->evReleaseGrab(grabTable->getGrabName(mAIIndex, CurrentGrab)));
            mRiderAnim->blendOutAll(kSEQR_Graft, kBlendOutGraft);
            mRiderAnim->getCurrentAnimSequence(kSEQR_Body)->TimeScale = playRate;
            GrabState = kGS_Over;
        } else if (isTweaked) {
            mRiderAnim->blendOutAll(kSEQR_Graft, kBlendFast);
            mRiderAnim->blendOutAll(kSEQR_Body, kBlendFast);
            if (mUberTimer == 0.0f || (mUberFlags & 1) == 0 ||
                grabTable->getUberAnim(mAIIndex, CurrentGrab, isSuperUber) == kAID_Invalid)
                mRiderAnim->play(grabTable->getTweakAnim(mAIIndex, CurrentGrab), false, -1.0f);
            else
                mRiderAnim->play(grabTable->getUberAnim(mAIIndex, CurrentGrab, isSuperUber), false, -1.0f);
            cAudioInterface_bxAudio()->Tweak(this);
            mRiderAnim->getCurrentAnimSequence(kSEQR_Body)->TimeScale = playRate;
            GrabState = kGS_TweakLocked;
        }
    }
    if (GrabState == kGS_TweakLocked) {
        if (grabHeld == CurrentGrab && isTweaked &&
            mRiderAnim->getCurrentAnimSequence(kSEQR_Body)->isEventSet(kEventHold)) {
            mRiderAnim->getCurrentAnimSequence(kSEQR_Body)->TimeScale = 0.0f;
            if (mRiderAnim->getCurrentAnimCategory(kSEQR_Body) == kANCAT_Tweak) {
                flagEventBoostPowerUp(1, mMetrix->evGrabHold(grabTable->getTweakName(mAIIndex, CurrentGrab)));
                if (grabTable->getTweakCycleAnim(mAIIndex, CurrentGrab) != kAID_Invalid) {
                    mRiderAnim->play(grabTable->getTweakCycleAnim(mAIIndex, CurrentGrab), false, -1.0f);
                    mRiderAnim->getCurrentAnimSequence(kSEQR_Graft)->TimeScale = playRate;
                }
            } else {
                flagEventBoostPowerUp(1,
                                      mMetrix->evGrabHold(grabTable->getUberName(mAIIndex, CurrentGrab, isSuperUber)));
                if (grabTable->getUberCycleAnim(mAIIndex, CurrentGrab, isSuperUber) != kAID_Invalid) {
                    mRiderAnim->play(grabTable->getUberCycleAnim(mAIIndex, CurrentGrab, isSuperUber), false, -1.0f);
                    mRiderAnim->getCurrentAnimSequence(kSEQR_Graft)->TimeScale = playRate;
                }
            }
            GrabState = kGS_TweakHold;
        } else if (mRiderAnim->getCurrentAnimSequence(kSEQR_Body)->isEventSet(kEventHold) ||
                   mRiderAnim->getCurrentAnimSequence(kSEQR_Body)->isEventSet(kEventLateBail) ||
                   mRiderAnim->getCurrentAnimSequence(kSEQR_Body)->isEventSet(kEventLandable)) {
            // let go before the hold: it counts as held for no time
            if (mRiderAnim->getCurrentAnimCategory(kSEQR_Body) == kANCAT_Tweak) {
                flagEventBoostPowerUp(1, mMetrix->evGrabHold(grabTable->getTweakName(mAIIndex, CurrentGrab)));
                flagEventBoostPowerUp(1, mMetrix->evReleaseGrab(grabTable->getTweakName(mAIIndex, CurrentGrab)));
            } else {
                flagEventBoostPowerUp(1,
                                      mMetrix->evGrabHold(grabTable->getUberName(mAIIndex, CurrentGrab, isSuperUber)));
                flagEventBoostPowerUp(
                        1, mMetrix->evReleaseGrab(grabTable->getUberName(mAIIndex, CurrentGrab, isSuperUber)));
            }
            GrabState = kGS_Over;
        }
    }
    if (GrabState == kGS_TweakHold) {
        if (grabHeld != CurrentGrab || !isTweaked) {
            if (mRiderAnim->getCurrentAnimCategory(kSEQR_Body) == kANCAT_Tweak)
                flagEventBoostPowerUp(1, mMetrix->evReleaseGrab(grabTable->getTweakName(mAIIndex, CurrentGrab)));
            else
                flagEventBoostPowerUp(
                        1, mMetrix->evReleaseGrab(grabTable->getUberName(mAIIndex, CurrentGrab, isSuperUber)));
            mRiderAnim->blendOutAll(kSEQR_Graft, kBlendOutGraft);
            mRiderAnim->getCurrentAnimSequence(kSEQR_Body)->TimeScale = playRate;
            GrabState = kGS_Over;
        }
    }

    int anCat = mRiderAnim->getCurrentAnimCategory(kSEQR_Body);
    if (GrabState == kGS_Over) {
        if (anCat == kANCAT_AirCycle || mRiderAnim->getCurrentAnimSequence(kSEQR_Body)->isEventSet(kEventLateBail)) {
            if (anCat == kANCAT_Uber && isTweaked && grabHeld != kNoGrab &&
                grabTable->getUberAnim(mAIIndex, grabHeld, isSuperUber) != kAID_Invalid) {
                // from one uber trick straight into the next
                CurrentGrab = grabHeld;
                mRiderAnim->blendOutAll(kSEQR_Graft, kBlendOutGraft);
                mRiderAnim->play(grabTable->getUberAnim(mAIIndex, CurrentGrab, isSuperUber), true, -1.0f);
                mRiderAnim->getCurrentAnimSequence(kSEQR_Body)->TimeScale = playRate;
                GrabState = kGS_TweakLocked;
            } else {
                GrabState = kGS_Start;
                CurrentGrab = kNoGrab;
            }
        }
    }
    return anCat >= kANCAT_Grab && anCat <= kANCAT_Uber;
}
#endif

//100%
INCLUDE_ASM("ai/control/spincontrol", cSpinControl_initDesSpin);
#ifdef SKIP_ASM
/** Starts a half spin and a whole flip the ways @p flip and @p spin point; the lean he has becomes part of them. */
void cSpinControl::initDesSpin(float flip, float spin)
{
    if (spin > 0.0f)
        DesSpin = deg2rad(180.0f);
    else if (spin < 0.0f)
        DesSpin = -deg2rad(180.0f);
    else
        DesSpin = 0.0f;
    if (flip > 0.0f)
        DesFlip = deg2rad(360.0f);
    else if (flip < 0.0f)
        DesFlip = -deg2rad(360.0f);
    else
        DesFlip = 0.0f;
    CurSpin += AirAdjSpin;
    CurFlip += AirAdjFlip;
    TrickSpin += AirAdjSpin;
    TrickFlip += AirAdjFlip;
    AirAdjSpin = 0.0f;
    AirAdjFlip = 0.0f;
}
#endif

//100%
INCLUDE_ASM("ai/control/spincontrol", cSpinControl_checkChangeFakieAir);
#ifdef SKIP_ASM
/** The other way round, half a turn on, forward is backward. */
bool cSpinControl::checkChangeFakieAir()
{
    if (isChangeFakieAir()) {
        TrickSpin = minradian(TrickSpin + 3.1415927f);
        TrickFlip = -TrickFlip;
        AirAdjFlip = -AirAdjFlip;
        CurFlip = -CurFlip;
        DesFlip = -DesFlip;
        mRiderAnim->play(kAID_ChangeFakieAir, false, -1.0f);
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("ai/control/spincontrol", cSpinControl_predictSpinSec);
#ifdef SKIP_ASM
/**
 * For the computer riders, who must be done before they land.
 *
 * @param cur  how long the spin takes to its end
 * @param next  how long another half turn would take
 */
void cSpinControl::predictSpinSec(float& cur, float& next)
{
    float delSpin = AbsF(CurSpin - DesSpin);
    if (delSpin > deg2rad(180.0f))
        delSpin -= deg2rad(180.0f);
    cur = delSpin / MaxSpinAngVel;
    next = deg2rad(180.0f) / MaxSpinAngVel;
    if (mPowerUpTrickTimer > 0.0f) {
        next *= 1.0f / kTrickBoostFactor;
        cur *= 1.0f / kTrickBoostFactor;
    }
    float iaf = 1.0f / (getSpinAttrib() * kSPN_SpeedHi + 1.0f);
    next *= iaf;
    cur *= iaf;
}
#endif

//100%
INCLUDE_ASM("ai/control/spincontrol", cSpinControl_predictFlipSec);
#ifdef SKIP_ASM
/** predictSpinSec for the flip, which goes on by whole turns. */
void cSpinControl::predictFlipSec(float& cur, float& next)
{
    float delFlip = AbsF(CurFlip - DesFlip);
    if (delFlip > deg2rad(360.0f))
        delFlip -= deg2rad(360.0f);
    cur = delFlip / MaxFlipAngVel;
    next = deg2rad(360.0f) / MaxFlipAngVel;
    if (mPowerUpTrickTimer > 0.0f) {
        next *= 1.0f / kTrickBoostFactor;
        cur *= 1.0f / kTrickBoostFactor;
    }
    float iaf = 1.0f / (getSpinAttrib() * kSPN_SpeedHi + 1.0f);
    next *= iaf;
    cur *= iaf;
}
#endif

//100%
INCLUDE_ASM("ai/control/spincontrol", cSpinControl_isGrabHeld);
#ifdef SKIP_ASM
bool cSpinControl::isGrabHeld() const
{
    return GrabState == kGS_Hold && mRiderAnim->getCurrentAnimCategory(kSEQR_Body) == kANCAT_Grab;
}
#endif

//100%
INCLUDE_ASM("ai/control/spincontrol", cSpinControl_isTweakHeld);
#ifdef SKIP_ASM
bool cSpinControl::isTweakHeld() const
{
    return GrabState == kGS_TweakHold && mRiderAnim->getCurrentAnimCategory(kSEQR_Body) == kANCAT_Tweak;
}
#endif

//100%
INCLUDE_ASM("ai/control/spincontrol", cSpinControl_isUberHeld);
#ifdef SKIP_ASM
bool cSpinControl::isUberHeld() const
{
    return GrabState == kGS_TweakHold && mRiderAnim->getCurrentAnimCategory(kSEQR_Body) == kANCAT_Uber;
}
#endif

//100%
INCLUDE_ASM("ai/control/spincontrol", cSpinControl_getFlipSpinAng);
#ifdef SKIP_ASM
/**
 * Which way the trick turns.
 *
 * @param isNull  set to true if it doesn't, else to false
 * @return one of eight directions in radians, as the stick's: 0 a spin to the right, pi / 2 a flip forward
 */
float cSpinControl::getFlipSpinAng(bool& isNull) const
{
    float flipDir = getSign(CurFlip, 0.0f);
    float spinDir = getSign(CurSpin, 0.0f);
    isNull = flipDir == 0.0f && spinDir == 0.0f;
    if (isNull)
        return 0.0f;
    return ATan2F(flipDir, spinDir);
}
#endif

//100%
INCLUDE_ASM("ai/control/spincontrol", cSpinControl_getFlipSpinInputAng);
#ifdef SKIP_ASM
/** Which way the stick points, as getFlipSpinAng. */
float cSpinControl::getFlipSpinInputAng(bool& isNull) const
{
    isNull = FlipSpinInputAng == kNullFlipSpinInputAng;
    if (isNull)
        return 0.0f;
    return FlipSpinInputAng;
}
#endif

//100%
INCLUDE_ASM("ai/control/spincontrol", cSpinControl_getInvertScale);
#ifdef SKIP_ASM
/** How far upside down the flip has the rider: 0 up to a quarter turn, 1 on his head. */
float cSpinControl::getInvertScale() const
{
    const float kInvertThresh = 0.5f;

    float scale = AbsF(minradian(CurFlip)) * (1.0f / 3.1415927f) - kInvertThresh;
    scale = MaxOf(scale, 0.0f);
    return scale * (1.0f / (1.0f - kInvertThresh));
}
#endif

//100%
INCLUDE_ASM("ai/control/spincontrol", cSpinControl_getOffAxisScale);
#ifdef SKIP_ASM
/** How far across his way the spin has the rider: 0 up to 22.5 degrees off forward or backward, 1 sideways. */
float cSpinControl::getOffAxisScale() const
{
    const float kOffAxisThresh = 0.25f;

    float scale = AbsF(minradian(CurSpin)) * (2.0f / 3.1415927f);
    if (scale > 1.0f)
        scale = 2.0f - scale;
    scale = scale - kOffAxisThresh;
    scale = MaxOf(scale, 0.0f);
    return scale * (1.0f / (1.0f - kOffAxisThresh));
}
#endif

//100%
INCLUDE_ASM("ai/control/spincontrol", cSpinControl_writeToReplayFrame);
#ifdef SKIP_ASM
void cSpinControl::writeToReplayFrame(cReplayFramePtr* data)
{
    data->write((const char*)static_cast<cSpinControlState*>(this), sizeof(cSpinControlState));
}
#endif

//100%
INCLUDE_ASM("ai/control/spincontrol", cSpinControl_readFromReplayFrame);
#ifdef SKIP_ASM
void cSpinControl::readFromReplayFrame(cReplayFramePtr* data)
{
    data->read((char*)static_cast<cSpinControlState*>(this), sizeof(cSpinControlState));
}
#endif
