#include "common.h"
#include "minmax.h"
#include "eefpu.h"
#include "pc_hook.h"
#include "vu0.h"
#include "be/beintoption.h"
#include "camera/camera.h"
#include "replay/playbackman.h"
#include "visualfx/transitionman.h"
#include "be/beintplayer.h"
#include "ai/airpredictor.h"
#include "ai/controlcmd.h"
#include "ai/rideranim.h"
#include "ai/missionrider.h"
#include "visualfx/transitionobj.h"
#include "animation/animmodel.h"
#include "ai/computer.h"
#include "replay/frameptr.h"
#include "bx/math3d.h"
#include "ai/riderhandler.h"
#include "sound/ssxaudio.h"
#include "ai/ai.h"
#include "be/beintnewrace.h"
#include "be/beintnetwork.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "ai/rider.h"
#include "units.h"
#include "be/be.h"
#include "be/beintbagt.h"
#include "be/beintstat.h"
#include "path/aipath.h"
#include "path/trackpath.h"
#include "wscript/wscriptman.h"
#include "ai/control/handplantcontrol.h"
#include "ai/control/spincontrol.h"
#include "bx/cubicspline.h"
#include "bx/mathconst.h"
#include "bx/ps2main.h"
#include "sound/audiointerface.h"
#include "visualfx/cutscenetransitionman.h"
#include "be/beintscore.h"

#ifdef SKIP_ASM
struct cRider;
extern "C" int cRider_checkHandplantCollisions(void* rider, int on);
#endif

//100%
INCLUDE_ASM("ai/control/spincontrol", cSpinControl_gainFocus);
#ifdef SKIP_ASM
extern "C" float cSpinControl_calcFlipAxisWeight(cSpinControl* self);
extern "C" void cSpinControl_initDesSpin(cSpinControl* self, float a, float b);

/**
 * Prepares spin control on takeoff: clears the grab, spin and flip state and starts any spin wound up before.
 *
 * Resets the angles, MaxSpinAngVel/MaxFlipAngVel to about 4.5 rad/s and FlipSpinInputAng to 1e30 (none). If
 * the prewind channels mSlewed[15]/[16] (spin, flip) are nonzero it scales the rates up from the larger one
 * and runs initDesSpin() (AirAdjState 1, SpinState 0 = into); else AirAdjState 0 and SpinState 3 (none).
 */
void cSpinControl::gainFocus()
{
    float lo = 4.4996614f;
    CurrentGrab = -1;
    GrabState = 0;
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
    MaxSpinAngVel = lo;
    MaxFlipAngVel = lo;
    FlipAxisWeight = 0.0f;
    IsPartialLateSpin = 0;
    mSpinRate = 0.0f;
    mFlipRate = 0.0f;
    DesSpinInputSec = 0.0f;
    FlipSpinInputAng = 1.0e30f;
    cRider* rider = this;
    DesFlipInputSec = 0.0f;
    NullFlipSpinInputSec = 0.0f;
    if (rider->mSlewed[15].cur != 0.0f || rider->mSlewed[16].cur != 0.0f)
    {
        SpinState = 0;
        float x = rider->mSlewed[15].cur;
        float absSpin = __builtin_fabsf(x);
        float absFlip = __builtin_fabsf(rider->mSlewed[16].cur);
        float power;
        if (absFlip < absSpin)
            power = absSpin;
        else
            power = absFlip;
        if (x != 0.0f)
        {
            float angVel = MaxOf(power * 7.000385f, lo);
            MaxSpinAngVel = angVel;
            rider->mSpinRate = angVel;
        }
        rider = this;
        if (rider->mSlewed[16].cur != 0.0f)
        {
            float angVel = MaxOf(power * 7.000385f, lo) * (2.0f / 3.0f);
            MaxFlipAngVel = angVel;
            rider->mFlipRate = angVel;
        }
        FlipAxisWeight = calcFlipAxisWeight();
        cRider* rider2 = this;
        initDesSpin(rider2->mSlewed[16].cur, rider2->mSlewed[15].cur);
        float spinAttrib = ((cBEStatInterface*)cBE::getBE()->getInterface(3))->getSpinAttrib(mAIIndex, mStatsIndex);
        cRider* rider3 = this;
        float animRate = (spinAttrib * 0.50025916f + 1.0f) * MaxOf(rider3->mFlipRate, rider3->mSpinRate) *
                         0.1428493f;
        rider3->mRiderAnim->getCurrentAnimSequence(2)->TimeScale = animRate;
        AirAdjState = 1;
    }
    else
    {
        AirAdjState = 0;
        SpinState = 3;
    }
}
#endif

//100%
INCLUDE_ASM("ai/control/spincontrol", cSpinControl_update);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" int cSpinControl_isGrabPlaying(cSpinControl* self, int c, bool flag);
extern "C" int cSpinControl_checkChangeFakieAir(cSpinControl* self);
// Max spin/flip rates: computed once by the static initialiser (__sti__all_in_one_ai_cpp) and read as
// unchanging memory here (the reciprocal loads float above the channel stores).


static inline float aiAtan2_133308(float y, float x)
{
    if (x == 0.0f)
    {
        if (y == 0.0f) return y;
        if (y >= 0.0f) return 1.5707964f;
        return -1.5707964f;
    }
    float r = func_0031C228(y / x);
    if (x < 0.0f)
    {
        if (y > 0.0f) r += 3.1415927f;
        else r -= 3.1415927f;
    }
    return r;
}

// How far the current angle may trail the target turn before a new turn can be queued.
static inline float aiTurnLimit_133308(float turn)
{
    return turn - kIntoSpinAbortAng;
}

static inline float aiTarget_133308(float in, const float& max, const float& cur)
{
    if (in < 0.0f) return -max;
    if (in <= 0.0f) return cur;
    return max;
}

static inline float aiClamp_133308(float v, float lo, float hi)
{
    if (v >= lo) return MinOf(v, hi);
    return lo;
}

static inline float aiApproach_133308(float cur, float target, float step)
{
    if (target + step < cur) return cur - step;
    if (cur < target - step) return cur + step;
    return target;
}

// Fraction of the full turn rate to use: ramps down over the last tenth of the way to the target speed.
static inline float aiTurnScale_133308(float dist, float max)
{
    return aiClamp_133308(dist * 10.0f / max, 0.1f, 1.0f);
}

static inline bool aiIsGrinding_133308(cRider* rider)
{
    int st = rider->mAirPredictor->SimState;
    return st == 1 || st == 3;
}

static inline float aiSpeed_133308(float dist, float base)
{
    float t = dist * 0.15915492f;
    float s = t * 4.9999924f + (1.0f - t) * 7.500269f;
    return MaxOf(s, base);
}

static inline float aiSign_133308(float a, float b)
{
    if (a >= b)
    {
        if (a > b) return 1.0f;
        return 0.0f;
    }
    return -1.0f;
}

static inline int aiDir8_133308(float ang, int back, int r3, int r2, int r1, int l3, int l2, int l1, int fwd)
{
    if (AbsF(ang) > deg2rad(157.5f)) return back;
    if (ang > deg2rad(112.5f)) return r3;
    if (ang > deg2rad(67.5f)) return r2;
    if (ang > deg2rad(22.5f)) return r1;
    if (ang < -deg2rad(112.5f)) return l3;
    if (ang < -deg2rad(67.5f)) return l2;
    if (ang < -deg2rad(22.5f)) return l1;
    return fwd;
}

static inline void aiSetFalloff_133308(float& rate, float r, float sp)
{
    float v;
    if (r <= 1.0f)
        v = sp * (r * 0.8f + (1.0f - 0.8f));
    else
        v = sp;
    rate = v;
}

static inline void aiSetChannel_133308(cRider* rider, int i, float rate, float target)
{
    rider->mSlewed[i].rate = rate;
    rider->mSlewed[i].target = target;
}

/**
 * Runs one frame of in-air spin and grab control: turns the stick into target spins and flips, steps the
 * rotation toward them, scores it and picks the air anim.
 *
 * Leaves early on a reset (bit 12), a handplant (bit 13 while not spinning) or a rail or board collision.
 * SpinState goes none -> into (new input, snapped to 45 degrees) -> cycle (holding adds half spins and full
 * flips) -> out of; AirAdjState handles air adjust and late spin (bit 15), isGrabPlaying() the grab (byte 2,
 * tweak bit 14), and word 1 bits 18-19 the landing press (PressMode).
 *
 * @param input  the spin command (On Tour tSpinCmd): button bits, grab id and 6-bit spin and flip values
 */
void cSpinControl::update(const tSpinCmd& input)
{
    if (checkForReset((*(int*)&input >> 12) & 1, eAR_None))
        return;
    if ((input.Handplant) && SpinState == cSpinControl::kSS_None &&
        cRider_checkHandplantCollisions(static_cast<cRider*>(this), input.AirAdjRotFB * (1.0f / 31.0f) > 0.5f))
        return;
    if (checkRailBoardCollisions())
        return;

    float flip = input.FlipAdjust * (1.0f / 31.0f);
    float spin = input.SpinAdjust * (1.0f / 31.0f);
    int trick = input.GrabID;
    PC_HOOK(grab_id, static_cast<cRider*>(this), &trick);  // PC: a grab past kGrabDB is none (pc/net/race.cpp)
    float flipAdj = input.AirAdjRotFB * (1.0f / 31.0f);
    float spinAdj = input.AirAdjRotLR * (1.0f / 31.0f);

    if (AirAdjState == cSpinControl::kAS_AirAdj)
    {
        if (input.LateSpin)
        {
            if (spinAdj != 0.0f || flipAdj != 0.0f)
                AirAdjState = cSpinControl::kAS_LateSpin;
        }
    }
    else if (spin != 0.0f || flip != 0.0f)
    {
        AirAdjState = cSpinControl::kAS_AirAdj;
    }
    if (AirAdjState == cSpinControl::kAS_LateSpin)
    {
        if (input.LateSpin)
            trick = cSpinControl::kNoGrab;
        else
            AirAdjState = cSpinControl::kAS_Spin;
    }
    if (AirAdjState == cSpinControl::kAS_Spin || AirAdjState == cSpinControl::kAS_LateSpin)
    {
        if (spinAdj == 0.0f && flipAdj == 0.0f && NullFlipSpinInputSec > 0.3f)
            AirAdjState = cSpinControl::kAS_AirAdj;
        if (spin == 0.0f)
            spin = spinAdj;
        if (flip == 0.0f)
            flip = flipAdj;
        spinAdj = flipAdj = 0.0f;
    }

    int busy = isGrabPlaying(trick, (*(int*)&input >> 14) & 1);
    if (!busy && AirAdjState == cSpinControl::kAS_None)
        AirAdjState = cSpinControl::kAS_AirAdj;

    PressMode = kPM_None;
    float maxFlip = kMaxAdjFlipAng;
    int dir = input.BoardPress;
    float flipInput;
    switch (dir)
    {
    case 1:
        flipInput = 1.0f;
        break;
    default:
        flipInput = 0.0f;
        break;
    case -1:
        flipInput = -1.0f;
        break;
    }
    if (flipInput != 0.0f)
    {
        flipAdj = flipInput;
        maxFlip = kMaxPressFlipAng;
        if (AirAdjFlip < 0.0f || (AirAdjFlip == 0.0f && flipAdj < 0.0f))
            PressMode = kPM_Tail;
        else
            PressMode = kPM_Nose;
    }
    setupBoostWarp(false, false);

    int state0 = SpinState;
    if (busy)
    {
        spinAdj = flipAdj = 0.0f;
        if (AirAdjState == cSpinControl::kAS_AirAdj)
            AirAdjState = cSpinControl::kAS_None;
    }
    else if (state0 == cSpinControl::kSS_None)
    {
        if (mRiderAnim->getCurrentAnimID(2) != kAID_ChangeFakieAir && !checkChangeFakieAir() &&
            (spin != 0.0f || flip != 0.0f))
        {
            snapAxisIncrement(flip, spin, deg2rad(45.0f), 0.0f);
            initDesSpin(flip, spin);
            TotalSpinAng = 0.0f;
            TotalFlipAng = 0.0f;
            MaxSpinAngVel = 4.4996614f;
            mSpinRate = 4.4996614f;
            MaxFlipAngVel = 2.9997745f;
            mFlipRate = 2.9997745f;
            SpinState = cSpinControl::kSS_Into;
            flagEventBoostPowerUp(1, mMetrix->evLateSpin(IsRidingFakie != IsGoofyStance));
        }
    }

    if (SpinState == cSpinControl::kSS_Into)
    {
        if (DesSpin == 0.0f && DesFlip == 0.0f)
        {
            spin = 0.0f;
            flip = 0.0f;
            if (CurSpin == 0.0f && CurFlip == 0.0f)
                SpinState = cSpinControl::kSS_None;
        }
        else if (AbsF(CurSpin - DesSpin) < aiTurnLimit_133308(deg2rad(180.0f)) &&
                 AbsF(CurFlip - DesFlip) < aiTurnLimit_133308(deg2rad(360.0f)))
        {
            SpinState = cSpinControl::kSS_Cycle;
        }
        else if (spin == 0.0f && flip == 0.0f)
        {
            DesSpin = 0.0f;
            DesFlip = 0.0f;
        }
    }
    else if (SpinState == cSpinControl::kSS_Cycle)
    {
        if (spin == 0.0f && flip == 0.0f)
        {
            NullFlipSpinInputSec += 1.0f / 60.0f;
            float ds = DesSpin;
            if (AbsF(ds - CurSpin) > deg2rad(180.0f))
            {
                if (ds < 0.0f)
                    ds += deg2rad(180.0f);
                else
                    ds -= deg2rad(180.0f);
            }
            float df = DesFlip;
            if (AbsF(df - CurFlip) > deg2rad(360.0f))
            {
                if (df < 0.0f)
                    df += deg2rad(360.0f);
                else
                    df -= deg2rad(360.0f);
            }
            float tol = 0.0f;
            if (NullFlipSpinInputSec > 0.3f)
            {
                DesSpin = ds;
                DesFlip = df;
                tol = kSpinOutOfAng;
            }
            if (AbsF(ds - CurSpin) <= tol && AbsF(df - CurFlip) <= tol)
                SpinState = cSpinControl::kSS_OutOf;
        }
        else
        {
            NullFlipSpinInputSec = 0.0f;
            if (spin == 0.0f)
                DesSpinInputSec = 0.0f;
            else
                DesSpinInputSec += 1.0f / 60.0f;
            if (flip == 0.0f)
                DesFlipInputSec = 0.0f;
            else
                DesFlipInputSec += 1.0f / 60.0f;

            {
                float& des = DesSpin;
                if (AbsF(CurSpin - des) <= kSpinOutOfAng)
                {
                    float th = (des == 0.0f) ? 0.2f : 0.0f;
                    if (DesSpinInputSec > th)
                    {
                        float n;
                        if (des == 0.0f)
                        {
                            IsPartialLateSpin = 1;
                            n = (spin < 0.0f) ? -deg2rad(180.0f) : deg2rad(180.0f);
                        }
                        else
                            n = (des < 0.0f) ? des - deg2rad(180.0f) : des + deg2rad(180.0f);
                        des = n;
                        if (AbsF(DesSpin) > kSpinNoDecayThresh)
                            MaxSpinAngVel = MaxOf(MaxSpinAngVel * 0.79995173f, 2.9995594f);
                    }
                }
            }
            {
                float& des = DesFlip;
                if (AbsF(CurFlip - des) <= kSpinOutOfAng)
                {
                    float th = (des == 0.0f) ? 0.2f : 0.0f;
                    if (DesFlipInputSec > th)
                    {
                        float n;
                        if (des == 0.0f)
                        {
                            IsPartialLateSpin = 1;
                            n = (flip < 0.0f) ? -deg2rad(360.0f) : deg2rad(360.0f);
                        }
                        else
                            n = (des < 0.0f) ? des - deg2rad(360.0f) : des + deg2rad(360.0f);
                        des = n;
                        if (AbsF(DesFlip) > kFlipNoDecayThresh)
                            MaxFlipAngVel = MaxOf(MaxFlipAngVel * 0.6399228f, 2.9995594f);
                    }
                }
            }
            if (busy)
                IsPartialLateSpin = 1;
        }
    }
    else if (SpinState == cSpinControl::kSS_OutOf)
    {
        AirAdjState = cSpinControl::kAS_AirAdj;
        spin = 0.0f;
        flip = 0.0f;
        if (CurSpin == DesSpin && CurFlip == DesFlip)
        {
            CurSpin = 0.0f;
            SpinState = cSpinControl::kSS_None;
            DesSpin = 0.0f;
            CurFlip = 0.0f;
            DesFlip = 0.0f;
            IsPartialLateSpin = 0;
        }
        else if (!busy && mRiderAnim->getCurrentAnimID(2) != kAID_ChangeFakieAir)
        {
            checkChangeFakieAir();
        }
        else if (DesFlip != CurFlip)
        {
            if ((CurFlip < 0.0f && flipAdj > 0.0f) || (CurFlip > 0.0f && flipAdj < 0.0f))
                flipAdj = -flipAdj;
        }
    }

    float invSpinAttribScale = 1.0f / (((cBEStatInterface*)cBE::getBE()->getInterface(3))->getSpinAttrib(mAIIndex,
            mStatsIndex) * 0.34949553f + 1.0f);
    float spinAttribScale = ((cBEStatInterface*)cBE::getBE()->getInterface(3))->getSpinAttrib(mAIIndex,
            mStatsIndex) * 0.50025916f + 1.0f;
    if (flip == 0.0f && spin == 0.0f)
        FlipSpinInputAng = 1.0e30f;
    else
        FlipSpinInputAng = aiAtan2_133308(flip, spin);

    if (DesSpin == CurSpin)
    {
        mSpinRate = 0.0f;
    }
    else if (spin * DesSpin < 0.0f)
    {
        mSpinRate = MinOf(MaxSpinAngVel, invSpinAttribScale * 2.0001318f);
    }
    else
    {
        if (spin != 0.0f)
        {
            mSpinRate = MaxSpinAngVel;
        }
        else
        {
            float diff = CurSpin - DesSpin;
            float sp = MaxSpinAngVel;
            if (flip == 0.0f)
                sp = aiSpeed_133308(AbsF(diff), sp);
            float ratio = AbsF(diff) / kSpinOutOfAng;
            aiSetFalloff_133308(mSpinRate, ratio, sp);
        }
        mSpinRate *= spinAttribScale;
        if (mPowerUpTrickTimer > 0.0f)
            mSpinRate *= 1.9997503f;
    }

    if (DesFlip == CurFlip)
    {
        mFlipRate = 0.0f;
    }
    else if (flip * DesFlip < 0.0f)
    {
        mFlipRate = MinOf(MaxFlipAngVel, invSpinAttribScale * 2.0001318f);
    }
    else
    {
        if (flip != 0.0f)
        {
            mFlipRate = MaxFlipAngVel;
        }
        else
        {
            float diff = CurFlip - DesFlip;
            float sp = MaxFlipAngVel;
            if (spin == 0.0f)
                sp = aiSpeed_133308(AbsF(diff), sp);
            float ratio = AbsF(diff) / kSpinOutOfAng;
            aiSetFalloff_133308(mFlipRate, ratio, sp);
        }
        mFlipRate *= spinAttribScale;
        if (mPowerUpTrickTimer > 0.0f)
            mFlipRate *= 1.9997503f;
    }

    if (AbsF(spinAdj) < 0.2f)
        spinAdj = 0.0f;
    if (AbsF(flipAdj) < 0.2f)
        flipAdj = 0.0f;

    float spin0 = CurSpin;
    float flip0 = CurFlip;

    {
        float tgt = aiTarget_133308(spinAdj, kMaxAdjSpinAng, AirAdjSpin);
        float vel = AirAdjSpin;
        AirAdjSpin = aiApproach_133308(vel, tgt, (AbsF(spinAdj) * 0.5f + 0.5f) *
                                                    (aiTurnScale_133308(AbsF(tgt - vel), kMaxAdjSpinAng) *
                                                     0.049997117f));
        float cs = CurSpin;
        float ds = DesSpin;
        if (cs < ds)
            CurSpin = MinOf(ds, cs + AirAdjSpin - vel);
        else if (ds < cs)
            CurSpin = MaxOf(ds, cs + AirAdjSpin - vel);
        float old = CurSpin;
        float n = aiApproach_133308(old, DesSpin, mSpinRate * (1.0f / 60.0f));
        CurSpin = n;
        TrickSpin += n - old;
    }
    {
        float tgt = aiTarget_133308(flipAdj, maxFlip, AirAdjFlip);
        if (tgt > 0.0f)
            tgt = MinOf(kAirAdjFwdMaxAng, tgt);
        float vel = AirAdjFlip;
        AirAdjFlip = aiApproach_133308(vel, tgt, (AbsF(flipAdj) * 0.5f + 0.5f) *
                                                    (aiTurnScale_133308(AbsF(tgt - vel), kMaxAdjFlipAng) *
                                                     0.050006095f));
        float cf = CurFlip;
        float df = DesFlip;
        if (cf < df)
            CurFlip = MinOf(df, cf + AirAdjFlip - vel);
        else if (df < cf)
            CurFlip = MaxOf(df, cf + AirAdjFlip - vel);
        float old = CurFlip;
        float n = aiApproach_133308(old, DesFlip, mFlipRate * (1.0f / 60.0f));
        CurFlip = n;
        TrickFlip += n - old;
    }
    TotalSpinAng += CurSpin - spin0;
    TotalFlipAng += CurFlip - flip0;

    float stanceSpin = TotalSpinAng;
    if (IsGoofyStance)
        stanceSpin = -stanceSpin;
    flagEventBoostPowerUp(1, mMetrix->evSpin(stanceSpin));
    flagEventBoostPowerUp(1, mMetrix->evFlip(TotalFlipAng));

    int cur = mRiderAnim->getCurrentAnimID(2);
    int anim = cur;
    aiSetChannel_133308(this, 14, 1.0f / 6.0f, AirAdjSpin * (1.0f / kMaxAdjSpinAng));
    aiSetChannel_133308(this, 13, 1.0f / 6.0f, AirAdjFlip * (1.0f / kMaxAdjFlipAng));

    if (!busy && cur != kAID_ChangeFakieAir)
    {
        if (AirAdjSpin != 0.0f || AirAdjFlip != 0.0f)
        {
            if (mRiderAnim->getCurrentAnimCategory(2) != kANCAT_IntoAir)
            {
                cRider* rd = this;
                float x = rd->mSlewed[14].cur;
                if (rd->IsRidingFakie)
                    x = -x;
                float ang = aiAtan2_133308(rd->mSlewed[13].cur, x);
                anim = aiDir8_133308(ang, 297, 298, 299, 300, 304, 303, 302, 301);
            }
        }
        else if (state0 == cSpinControl::kSS_None
                 && (SpinState == cSpinControl::kSS_Into || SpinState == cSpinControl::kSS_Cycle))
        {
            float ang;
            if (IsRidingFakie)
                ang = aiAtan2_133308(flip, -spin);
            else
                ang = aiAtan2_133308(flip, spin);
            anim = aiDir8_133308(ang, 270, 274, 272, 273, 276, 271, 275, 269);
            float spinAttrib = ((cBEStatInterface*)cBE::getBE()->getInterface(3))->getSpinAttrib(mAIIndex, mStatsIndex);
            cRider* rd = this;
            float t = (spinAttrib * 0.50025916f + 1.0f) * MaxOf(rd->mFlipRate, rd->mSpinRate) *
                      0.1428493f;
            rd->mRiderAnim->FrameRateFactor = t;
        }
        else if (SpinState == cSpinControl::kSS_Into && DesSpin == 0.0f && DesFlip == 0.0f)
        {
            anim = kAID_AirCycle;
        }
        else if (SpinState == cSpinControl::kSS_Cycle)
        {
            if (IsPartialLateSpin && mRiderAnim->getCurrentAnimCategory(2) == kANCAT_AirCycle &&
                !(CurSpin == DesSpin && CurFlip == DesFlip) &&
                (mRiderAnim->isCurrentAnimEndFlag(2) || anim == kAID_AirCycle))
            {
                float y = aiSign_133308(DesFlip, CurFlip);
                float x = aiSign_133308(DesSpin, CurSpin);
                float ang;
                if (IsRidingFakie)
                    ang = aiAtan2_133308(y, -x);
                else
                    ang = aiAtan2_133308(y, x);
                anim = aiDir8_133308(ang, 294, 294, 293, 293, 296, 296, 295, 295);
            }
        }
        else if (state0 != cSpinControl::kSS_OutOf && SpinState == cSpinControl::kSS_OutOf)
        {
            switch (anim)
            {
            case kAID_IntoSpinBS:
            case kAID_RSBSIntoSpinBS:
            case kAID_RSFSIntoSpinBS:
            case kAID_SpinBSCycle:
                anim = kAID_OutOfSpinBS;
                break;
            case kAID_IntoSpinFS:
            case kAID_RSBSIntoSpinFS:
            case kAID_RSFSIntoSpinFS:
            case kAID_SpinFSCycle:
                anim = kAID_OutOfSpinFS;
                break;
            case kAID_IntoFlipBwd:
            case kAID_RSFSIntoFlipBwd:
            case kAID_FlipBwdCycle:
                anim = kAID_OutOfFlipBwd;
                break;
            case kAID_IntoFlipFwd:
            case kAID_RSBSIntoFlipBwd:
            case kAID_RSBSIntoFlipFwd:
            case kAID_RSFSIntoFlipFwd:
            case kAID_FlipFwdCycle:
                anim = kAID_OutOfFlipFwd;
                break;
            case kAID_IntoMistyBS:
            case kAID_MistyBSCycle:
                anim = kAID_OutOfMistyBS;
                break;
            case kAID_IntoMistyFS:
            case kAID_MistyFSCycle:
                anim = kAID_OutOfMistyFS;
                break;
            case kAID_IntoRodeoBS:
            case kAID_RodeoBSCycle:
                anim = kAID_OutOfRodeoBS;
                break;
            case kAID_IntoRodeoFS:
            case kAID_RodeoFSCycle:
                anim = kAID_OutOfRodeoFS;
                break;
            default:
                anim = kAID_AirCycle;
                break;
            }
            if (anim == cur)
                return;
            float len = mRiderAnim->getAIAnimDuration(anim);
            float dS = AbsF(CurSpin - DesSpin);
            float dF = AbsF(CurFlip - DesFlip);
            float t = dS / aiSpeed_133308(dS, MaxSpinAngVel);
            float tF = dF / aiSpeed_133308(dF, MaxFlipAngVel);
            if (t < tF)
                t = tF;
            if (mPowerUpTrickTimer > 0.0f)
                t *= 0.50006247f;
            t *= 1.0f / (((cBEStatInterface*)cBE::getBE()->getInterface(3))->getSpinAttrib(mAIIndex,
                    mStatsIndex) * 0.50025916f + 1.0f);
            float rate = 2.0f;
            if (t > 0.001f)
                rate = len / t;
            mRiderAnim->FrameRateFactor = MinOf(rate, 2.0f);
        }
        else
        {
            if (aiIsGrinding_133308(this))
            {
                float dur = mAirPredictor->TotalAirTime - mAirPredictor->CurAirTime;
                float len = mRiderAnim->getAIAnimDuration(305);
                if (anim == kAID_AirCycle && len >= dur)
                {
                    float ratio = 1.0f;
                    if (dur > 0.001f)
                        ratio = len / dur;
                    anim = kAID_OutOfAir;
                    mRiderAnim->FrameRateFactor = MinOf(ratio, 2.0f);
                }
                else if (anim == kAID_OutOfAir && len < dur)
                {
                    anim = kAID_AirCycle;
                }
            }
        }
    }
    if (anim != cur)
    {
        mRiderAnim->play(anim, false, -1.0f);
        mRiderAnim->FrameRateFactor = 1.0f;
    }
}
#endif

//100%
INCLUDE_ASM("ai/control/spincontrol", cSpinControl_loseFocus);
#ifdef SKIP_ASM
/**
 * Ends spin control: bakes the spin and flip into the rider's pose and leaves a bucketed spin rate behind.
 *
 * Fades out anim layer 1, clears the prewind channels mSlewed[15]/[16], relaxes [13]/[14], applies the
 * rotation to mPosition/mRotation (cSpinControl_applyFlipSpinAngle), then sets mSpinRate to 3/4 of itself bucketed to pi/2,
 * 3pi/2 or 5pi/2 (0 if not positive), negated when CurSpin > DesSpin, and clears mFlipRate.
 */
void cSpinControl::loseFocus()
{
    mRiderAnim->blendOutAll(1, 0.33f);
    cRider* rider = this;
    rider->mSlewed[15].target = 0.0f;
    rider->mSlewed[15].cur = 0.0f;
    rider->mSlewed[15].rate = 0.0f;
    cRider* rider2 = this;
    rider2->mSlewed[16].target = 0.0f;
    rider2->mSlewed[16].cur = 0.0f;
    rider2->mSlewed[16].rate = 0.0f;
    cRider* rider3 = this;
    rider3->mSlewed[13].rate = 1.0f / 60.0f;
    rider3->mSlewed[13].target = 0.0f;
    cRider* rider4 = this;
    rider4->mSlewed[14].rate = 1.0f / 60.0f;
    rider4->mSlewed[14].target = 0.0f;
    cSpinControl_applyFlipSpinAngle(this, (sXf*)(&mPosition));
    updateOrientationImplicit();
    mSpinRate *= 0.750038f;
    cRider* rider5 = this;
    float spinRate = rider5->mSpinRate;
    if (spinRate > deg2rad(270.0f))
        rider5->mSpinRate = deg2rad(450.0f);
    else if (spinRate > deg2rad(180.0f))
        rider5->mSpinRate = deg2rad(270.0f);
    else if (spinRate > 0.0f)
        rider5->mSpinRate = deg2rad(90.0f);
    else
        rider5->mSpinRate = 0.0f;
    mFlipRate = 0.0f;
    if (CurSpin > DesSpin)
    {
        mSpinRate = -mSpinRate;
    }
}
#endif

//100%
INCLUDE_ASM("ai/control/spincontrol", cSpinControl_applyFlipSpinAngle);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// 16-byte vector with inline constructors (a non-POD sibling of t4Vector); stores x, y, z, w.
struct sVec4 : t4Vector
{
    sVec4() {}
    sVec4(float ax, float ay, float az, float aw) { x = ax; y = ay; z = az; w = aw; }
} __attribute__((aligned(16)));

// A bone transform read through sVec4 (cAnimModel::bones entries, 0x20 bytes): position, rotation quaternion.
struct sXf
{
    sVec4 pos;
    sVec4 rot;
};
// PORT: PS2-only VU0 macro-mode asm (quaternion product a * b).
static inline sVec4 QuatMul_12E010_4DD0(const sVec4& a, const sVec4& b)
{
#if EE_INLINE_ASM
    sVec4 r;
    __asm__(
        "lqc2       $vf4, %1\n"
        "lqc2       $vf5, %2\n"
        "vmul.xyzw  $vf7, $vf4, $vf5\n"
        "vopmula.xyz ACC, $vf4, $vf5\n"
        "vopmsub.xyz $vf6, $vf5, $vf4\n"
        "vmulaw.xyz ACC, $vf4, $vf5w\n"
        "vmaddaw.xyz ACC, $vf5, $vf4w\n"
        "vsubax.w   ACC, $vf7, $vf7x\n"
        "vmsubay.w  ACC, $vf0, $vf7y\n"
        "vmsubz.w   $vf8, $vf0, $vf7z\n"
        "vmaddw.xyz $vf8, $vf6, $vf0w\n"
        "sqc2       $vf8, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    return r;
#else
    sVec4 r;
    r.x = a.x * b.w + b.x * a.w + (a.y * b.z - b.y * a.z);
    r.y = a.y * b.w + b.y * a.w + (a.z * b.x - b.z * a.x);
    r.z = a.z * b.w + b.z * a.w + (a.x * b.y - b.x * a.y);
    r.w = a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z;
    return r;
#endif /* EE_INLINE_ASM */
}
// PORT: PS2-only VU0 inline asm (a - b).
static inline sVec4 Sub_12E010_4DD0(const sVec4& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    sVec4 r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vsub.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    return r;
#else
    sVec4 r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
    r.w = a.w - b.w;
    return r;
#endif /* EE_INLINE_ASM */
}
// PORT: PS2-only VU0 inline asm (v rotated by quaternion q).
static inline sVec4 Rot_12E010_4DD0(const sVec4& q, const sVec4& v)
{
#if EE_INLINE_ASM
    sVec4 r;
    __asm__(
        "lqc2      $vf4, %1\n"
        "lqc2      $vf5, %2\n"
        "vsub.w    $vf8, $vf8, $vf8\n"
        "vopmula.xyz ACC, $vf4, $vf5\n"
        "vopmsub.xyz $vf6, $vf5, $vf4\n"
        "vopmula.xyz ACC, $vf4, $vf6\n"
        "vopmsub.xyz $vf7, $vf6, $vf4\n"
        "vmulaw.xyz ACC, $vf5, $vf0w\n"
        "vmaddaw.xyz ACC, $vf6, $vf4w\n"
        "vmaddaw.xyz ACC, $vf6, $vf4w\n"
        "vmaddaw.xyz ACC, $vf7, $vf0w\n"
        "vmaddw.xyz $vf8, $vf7, $vf0w\n"
        "sqc2      $vf8, %0\n"
        : "=m"(r)
        : "m"(q), "m"(v)
        : "memory");
    return r;
#else
    sVec4 r;
    float diff = q.y * v.z - v.y * q.z;
    float prod = diff * q.w;
    float diff1 = q.x * v.y - v.x * q.y;
    float diff2 = q.z * v.x - v.z * q.x;
    float diff3 = q.y * diff1 - diff2 * q.z;
    float prod1 = diff2 * q.w;
    float diff4 = q.z * diff - diff1 * q.x;
    float prod2 = diff1 * q.w;
    float diff5 = q.x * diff2 - diff * q.y;
    r.x = v.x + prod + prod + diff3 + diff3;
    r.y = v.y + prod1 + prod1 + diff4 + diff4;
    r.z = v.z + prod2 + prod2 + diff5 + diff5;
    r.w = 0.0f;
    return r;
#endif /* EE_INLINE_ASM */
}
// PORT: PS2-only VU0 inline asm (vector times scalar).
static inline sVec4 Scale_12E010_4DD0(const sVec4& v, float s)
{
#if EE_INLINE_ASM
    sVec4 r;
    int t;
    __asm__(
        "mfc1      %1, %3\n"
        "lqc2      $vf4, %2\n"
        "qmtc2.ni  %1, $vf3\n"
        "vmulx.xyzw $vf5, $vf4, $vf3x\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r), "=&r"(t)
        : "m"(v), "f"(s)
        : "memory");
    return r;
#else
    sVec4 r;
    r.x = v.x * s;
    r.y = v.y * s;
    r.z = v.z * s;
    r.w = v.w * s;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (vector times scalar, constant vector through a register).
static inline sVec4 ScaleO_134DD0(const t4Vector& v, float s)
{
#if EE_INLINE_ASM
    sVec4 r;
    int t;
    __asm__(
        "mfc1      %1, %3\n"
        "lqc2      $vf4, %2\n"
        "qmtc2.ni  %1, $vf3\n"
        "vmulx.xyzw $vf5, $vf4, $vf3x\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r), "=&r"(t)
        : "o"(v), "f"(s)
        : "memory");
    return r;
#else
    sVec4 r;
    r.x = v.x * s;
    r.y = v.y * s;
    r.z = v.z * s;
    r.w = v.w * s;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (a - b, constant b through a register).
static inline sVec4 SubO_134DD0(const sVec4& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    sVec4 r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vsub.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "o"(b)
        : "memory");
    return r;
#else
    sVec4 r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
    r.w = a.w - b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (dst = normalize via rsqrt).
static inline void NormTo_134DD0(sVec4& dst, const sVec4& v)
{
    sVec4 r;
#if EE_INLINE_ASM
    __asm__(
        "lqc2      $vf3, %1\n"
        "vaddw.x   $vf6, $vf0, $vf0w\n"
        "vmul.xyzw $vf4, $vf3, $vf3\n"
        "vadday.x  ACC, $vf4, $vf4y\n"
        "vmaddaz.x ACC, $vf6, $vf4z\n"
        "vmaddw.x  $vf4, $vf6, $vf4w\n"
        "vrsqrt    Q, $vf0w, $vf4x\n"
        "vwaitq\n"
        "vmulq.xyzw $vf5, $vf3, Q\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(v)
        : "memory");
#else
    float inv = 1.0f / __builtin_sqrtf(v.x * v.x + v.y * v.y + v.z * v.z + v.w * v.w);
    r.x = v.x * inv;
    r.y = v.y * inv;
    r.z = v.z * inv;
    r.w = v.w * inv;
#endif /* EE_INLINE_ASM */
    dst = r;
}

// PORT: PS2-only VU0 inline asm (dst += b, label before a call).
static inline void AddToL_134DD0(sVec4& dst, const sVec4& b)
{
#if EE_INLINE_ASM
    __asm__(
        ".set noreorder\n"
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        ".set reorder\n"
        : "=m"(dst)
        : "m"(dst), "m"(b)
        : "memory");
#else
    dst.x += b.x;
    dst.y += b.y;
    dst.z += b.z;
    dst.w += b.w;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (normalize via rsqrt).
static inline sVec4 Norm_134DD0(const sVec4& v)
{
#if EE_INLINE_ASM
    sVec4 r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "vaddw.x   $vf6, $vf0, $vf0w\n"
        "vmul.xyzw $vf4, $vf3, $vf3\n"
        "vadday.x  ACC, $vf4, $vf4y\n"
        "vmaddaz.x ACC, $vf6, $vf4z\n"
        "vmaddw.x  $vf4, $vf6, $vf4w\n"
        "vrsqrt    Q, $vf0w, $vf4x\n"
        "vwaitq\n"
        "vmulq.xyzw $vf5, $vf3, Q\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(v)
        : "memory");
    return r;
#else
    sVec4 r;
    float inv = 1.0f / __builtin_sqrtf(v.x * v.x + v.y * v.y + v.z * v.z + v.w * v.w);
    r.x = v.x * inv;
    r.y = v.y * inv;
    r.z = v.z * inv;
    r.w = v.w * inv;
    return r;
#endif /* EE_INLINE_ASM */
}

// The quaternion turning by angle about axis. The PS2 build's form is g++'s named return value (r is the caller's
// result, stored w first); other compilers return a constructed value.
#if EE_INLINE_ASM
static inline sVec4 AxisAngleB_134DD0(const sVec4& axis, float angle) return r
{
    float s, c;
    fSinCos(&s, &c, angle * 0.5f);
    r.w = c;
    r.x = s * axis.x;
    r.y = s * axis.y;
    r.z = s * axis.z;
}
#else
static inline sVec4 AxisAngleB_134DD0(const sVec4& axis, float angle)
{
    float s, c;
    fSinCos(&s, &c, angle * 0.5f);
    return sVec4(s * axis.x, s * axis.y, s * axis.z, c);
}
#endif /* EE_INLINE_ASM */

static inline void SetAA_134DD0(sVec4& q, const t4Vector& axis, float angle)
{
    float s, c;
    fSinCos(&s, &c, angle * 0.5f);
    q.x = s * axis.x;
    q.y = s * axis.y;
    q.z = s * axis.z;
    q.w = c;
}

static inline sVec4 AxisAngle2_134DD0(const t4Vector& axis, float angle)
{
    sVec4 q;
    SetAA_134DD0(q, axis, angle);
    return q;
}

// rot *= q (quaternion product). Declared to return the quaternion by value but has no return statement (the
// classic forgotten return); the callers ignore the result, and that ignored by-value result is the unwritten
// 16-byte temp the retail frame keeps during both rotations.
static inline sVec4 operator*=(sVec4& a, const sVec4& b)
{
    a = QuatMul_12E010_4DD0(a, b);
#ifdef HOST
    return a; // retail returns no value here ($v0 holds the caller's return slot, never read)
#endif /* HOST */
}

/**
 * Rotates the rider's root pose by the current spin and flip angles, pivoting about a body bone.
 *
 * The pivot is the rider's bone offset (anim model bone table +0x24, indexed by rider +0x89C) scaled by the model's
 * scale (+0x140). The pose is moved to the pivot, turned by -(+0x20 + +0x28) about t4vect_ZAxis (spin), then by +0x24 +
 * +0x2C about an axis between t4vect_YAxis and t4vect_XAxis (flip), and moved back. The axis weight (+0x40) follows
 * cSpinControl_calcFlipAxisWeight, moving by at most |difference| / 30 per call.
 *
 * The C definition is cSpinControl_applyFlipSpinAngle with an asm label; the local operator*= declares a by-value result it never
 * returns (matching quirk, noted in the body).
 *
 * @param xf  the root pose to rotate (On Tour tPose &root): position, then rotation quaternion
 */
extern "C" void cSpinControl_applyFlipSpinAngle(void* vself, sXf* xf)
{
    cSpinControl* self = (cSpinControl*)vself;
    cRider& rd = *self;
    cAnimModel* trk = rd.mAnimModel;
    sVec4* n = (sVec4*)((rd.mBoneHips << 4) + (int)trk->localPos);
    float spinAngle = -(self->TrickSpin + self->AirAdjSpin);
    float flipAngle = self->TrickFlip + self->AirAdjFlip;
    sVec4 pivot = SubO_134DD0(sVec4(n->x * trk->ScaleVect.x, n->y * trk->ScaleVect.y,
                                              n->z * trk->ScaleVect.z, n->w * trk->ScaleVect.w),
                                 t4vect_Origin);
    {
        sVec4 rotPivot = Rot_12E010_4DD0(xf->rot, pivot);
        AddToL_134DD0(xf->pos, rotPivot);
        xf->rot *= AxisAngle2_134DD0(t4vect_ZAxis, spinAngle);
    }
    float cur = self->calcFlipAxisWeight();
    float old = self->FlipAxisWeight;
    float delta = __builtin_fabsf(old - cur) * (1.0f / 30.0f);
    float nv;
    if (cur + delta < old)
        nv = old - delta;
    else if (old < cur - delta)
        nv = old + delta;
    else
        nv = cur;
    self->FlipAxisWeight = nv;
    sVec4 ax = Norm_134DD0(Sub_12E010_4DD0(ScaleO_134DD0(t4vect_YAxis, nv),
                                             ScaleO_134DD0(t4vect_XAxis, 1.0f - self->FlipAxisWeight)));
    {
        sVec4 flipQuat;
        flipQuat = AxisAngleB_134DD0(ax, flipAngle);
        xf->rot *= flipQuat;
    }
    sVec4 w = Scale_12E010_4DD0(pivot, -1.0f);
    sVec4 backOffset = Rot_12E010_4DD0(xf->rot, w);
    Vec4AddInPlaceSplit(xf->pos, backOffset);
}
#endif

//100%
INCLUDE_ASM("ai/control/spincontrol", cSpinControl_calcFlipAxisWeight);
#ifdef SKIP_ASM
static inline float aiAtan2_135180(float y, float x)
{
    if (x == 0.0f)
    {
        if (y == 0.0f) return y;
        if (y >= 0.0f) return 1.5707964f;
        return -1.5707964f;
    }
    float r = func_0031C228(y / x);
    if (x < 0.0f)
    {
        if (y > 0.0f) r += 3.1415927f;
        else r -= 3.1415927f;
    }
    return r;
}

static inline float aiClamp_135180(float v, float lo, float hi)
{
    if (v >= lo) return MinOf(v, hi);
    return lo;
}

/**
 * Computes the flip-axis weight (FlipAxisWeight, which tilts the flip axis in cSpinControl_applyFlipSpinAngle) from the rates.
 *
 * The weight grows with the combined rate sqrt(mSpinRate^2 + mFlipRate^2) / 7 beyond 0.3 (full at 1.0) and
 * peaks when the two rates are equal, falling to 0 for a pure spin or a pure flip.
 *
 * @return the weight, 0 to 1
 */
float cSpinControl::calcFlipAxisWeight()
{
    cRider* rider = this;
    float x = rider->mSpinRate;
    float y = rider->mFlipRate;
    float ax = AbsF(x);
    float ay = AbsF(y);
    float mag = SqrtF(x * x + y * y) * 0.1428493f;
    float ang = aiAtan2_135180(ay, ax);
    float magScale = aiClamp_135180(mag - 0.3f, 0.0f, 0.7f);
    return magScale * 1.4285715f * (1.0f - AbsF(ang - deg2rad(45.0f)) / deg2rad(45.0f));
}
#endif

//100%
INCLUDE_ASM("ai/control/spincontrol", cSpinControl_isGrabPlaying);
#ifdef SKIP_ASM
/**
 * Advances the grab state machine (GrabState) for this frame and tells whether a grab anim is on layer 2.
 *
 * Anims and trick ids come from BE interface 6 (cBEBAGTInterface_getGrabAnim .. cBEBAGTInterface_getUberName). A new @p trick starts its
 * grab; anim events 0 and 1 reach the held pose (scored by cRiderMetrix_evGrabHold); @p held plays the tweak, or the
 * uber variant while the uber timer runs; letting go ends the trick (cRiderMetrix_evReleaseGrab) and returns to GS_Start.
 *
 * @param trick  the grab held this frame (kNoGrab for none; On Tour grabHeld)
 * @param held  nonzero while the tweak button is held (On Tour isTweaked)
 * @return true while layer 2 plays a grab, tweak or uber anim (kANCAT_Grab .. kANCAT_Uber), otherwise false
 */
bool cSpinControl::isGrabPlaying(int trick, bool held)
{
    cSpinControl* self = this;
    float speed = self->getGrabAnimSpeedScale();
    cBEBAGTInterface* iface = (cBEBAGTInterface*)cBE::getBE()->getInterface(6);
    int hi = self->mUberLevel >= 5;
    int anim;

    if (self->GrabState == kGS_Start) {
        if (trick == kNoGrab) {
            if (self->CurrentGrab != trick) {
                self->mRiderAnim->getCurrentAnimSequence(2)->TimeScale = -1.0f;
                self->mRiderAnim->play(kAID_AirCycle, false, -1.0f);
                self->CurrentGrab = trick;
            }
        } else if (self->CurrentGrab != trick) {
            self->CurrentGrab = trick;
            if (self->mRiderAnim->getCurrentAnimCategory(2) == kANCAT_Grab) {
                cRider* rider = this;
                rider->mRiderAnim->play(iface->getGrabAnim(rider->mAIIndex, self->CurrentGrab), true, -1.0f);
            } else {
                cRider* rider = this;
                rider->mRiderAnim->play(iface->getGrabAnim(rider->mAIIndex, self->CurrentGrab), false, -1.0f);
            }
            self->mRiderAnim->getCurrentAnimSequence(2)->TimeScale = speed;
        } else if (self->mRiderAnim->getCurrentAnimSequence(2)->Events.isSet1(0)) {
            self->GrabState = kGS_Locked;
        }
    }
    if (self->GrabState == kGS_Locked) {
        if (self->mRiderAnim->getCurrentAnimSequence(2)->Events.isSet1(1)) {
            cRider* rider = this;
            flagEventBoostPowerUp(1,
                                  rider->mMetrix->evGrabHold(iface->getGrabName(rider->mAIIndex, self->CurrentGrab)));
            self->mRiderAnim->getCurrentAnimSequence(2)->TimeScale = 0.0f;
            if (iface->getGrabCycleAnim(self->mAIIndex, self->CurrentGrab) != kAID_Invalid) {
                cRider* rider2 = this;
                rider2->mRiderAnim->play(iface->getGrabCycleAnim(rider2->mAIIndex, self->CurrentGrab), false, -1.0f);
                self->mRiderAnim->getCurrentAnimSequence(1)->TimeScale = speed;
            }
            self->GrabState = kGS_Hold;
        }
    }
    if (self->GrabState == kGS_Hold) {
        if (trick != self->CurrentGrab) {
            cRider* rider = this;
            flagEventBoostPowerUp(
                    1, rider->mMetrix->evReleaseGrab(iface->getGrabName(rider->mAIIndex, self->CurrentGrab)));
            self->mRiderAnim->blendOutAll(1, 0.33f);
            self->mRiderAnim->getCurrentAnimSequence(2)->TimeScale = speed;
            self->GrabState = kGS_Over;
        } else if (held != 0) {
            self->mRiderAnim->blendOutAll(1, 0.1f);
            self->mRiderAnim->blendOutAll(2, 0.1f);
            if (self->mUberTimer == 0.0f || (self->mUberFlags & 1) == 0
                || iface->getUberAnim(self->mAIIndex, self->CurrentGrab, hi) == kAID_Invalid) {
                cRider* rider = this;
                rider->mRiderAnim->play(iface->getTweakAnim(rider->mAIIndex, self->CurrentGrab), false, -1.0f);
            } else {
                cRider* rider = this;
                rider->mRiderAnim->play(iface->getUberAnim(rider->mAIIndex, self->CurrentGrab, hi), false, -1.0f);
            }
            cAudioInterface_bxAudio()->Tweak(this);
            self->mRiderAnim->getCurrentAnimSequence(2)->TimeScale = speed;
            self->GrabState = kGS_TweakLocked;
        }
    }
    if (self->GrabState == kGS_TweakLocked) {
        if (trick == self->CurrentGrab && held != 0
            && self->mRiderAnim->getCurrentAnimSequence(2)->Events.isSet1(1)) {
            self->mRiderAnim->getCurrentAnimSequence(2)->TimeScale = 0.0f;
            if (self->mRiderAnim->getCurrentAnimCategory(2) == kANCAT_Tweak) {
                cRider* rider = this;
                flagEventBoostPowerUp(
                        1, rider->mMetrix->evGrabHold(iface->getTweakName(rider->mAIIndex, self->CurrentGrab)));
                if (iface->getTweakCycleAnim(self->mAIIndex, self->CurrentGrab)
                    != kAID_Invalid) {
                    cRider* rider2 = this;
                    rider2->mRiderAnim->play(
                            iface->getTweakCycleAnim(rider2->mAIIndex, self->CurrentGrab), false, -1.0f);
                    self->mRiderAnim->getCurrentAnimSequence(1)->TimeScale = speed;
                }
            } else {
                cRider* rider = this;
                flagEventBoostPowerUp(
                        1, rider->mMetrix->evGrabHold(iface->getUberName(rider->mAIIndex, self->CurrentGrab, hi)));
                if (iface->getUberCycleAnim(self->mAIIndex, self->CurrentGrab, hi)
                    != kAID_Invalid) {
                    cRider* rider2 = this;
                    rider2->mRiderAnim->play(
                            iface->getUberCycleAnim(rider2->mAIIndex, self->CurrentGrab, hi), false, -1.0f);
                    self->mRiderAnim->getCurrentAnimSequence(1)->TimeScale = speed;
                }
            }
            self->GrabState = kGS_TweakHold;
        } else if (self->mRiderAnim->getCurrentAnimSequence(2)->Events.isSet1(1)
                   || self->mRiderAnim->getCurrentAnimSequence(2)->Events.isSet1(3)
                   || self->mRiderAnim->getCurrentAnimSequence(2)->Events.isSet1(2)) {
            if (self->mRiderAnim->getCurrentAnimCategory(2) == kANCAT_Tweak) {
                cRider* rider = this;
                flagEventBoostPowerUp(
                        1, rider->mMetrix->evGrabHold(iface->getTweakName(rider->mAIIndex, self->CurrentGrab)));
                cRider* rider2 = this;
                flagEventBoostPowerUp(
                        1, rider2->mMetrix->evReleaseGrab(iface->getTweakName(rider2->mAIIndex, self->CurrentGrab)));
            } else {
                cRider* rider = this;
                flagEventBoostPowerUp(
                        1, rider->mMetrix->evGrabHold(iface->getUberName(rider->mAIIndex, self->CurrentGrab, hi)));
                cRider* rider2 = this;
                flagEventBoostPowerUp(
                        1, rider2->mMetrix->evReleaseGrab(iface->getUberName(rider2->mAIIndex, self->CurrentGrab, hi)));
            }
            self->GrabState = kGS_Over;
        }
    }
    if (self->GrabState == kGS_TweakHold) {
        if (trick != self->CurrentGrab || held == 0) {
            if (self->mRiderAnim->getCurrentAnimCategory(2) == kANCAT_Tweak) {
                cRider* rider = this;
                flagEventBoostPowerUp(
                        1, rider->mMetrix->evReleaseGrab(iface->getTweakName(rider->mAIIndex, self->CurrentGrab)));
            } else {
                cRider* rider = this;
                flagEventBoostPowerUp(
                        1, rider->mMetrix->evReleaseGrab(iface->getUberName(rider->mAIIndex, self->CurrentGrab, hi)));
            }
            self->mRiderAnim->blendOutAll(1, 0.33f);
            self->mRiderAnim->getCurrentAnimSequence(2)->TimeScale = speed;
            self->GrabState = kGS_Over;
        }
    }
    anim = self->mRiderAnim->getCurrentAnimCategory(2);
    if (self->GrabState == kGS_Over) {
        if (anim == kANCAT_AirCycle
            || self->mRiderAnim->getCurrentAnimSequence(2)->Events.isSet1(3)) {
            if (anim == kANCAT_Uber && held != 0 && trick != kNoGrab
                && iface->getUberAnim(self->mAIIndex, trick, hi) != kAID_Invalid) {
                self->CurrentGrab = trick;
                self->mRiderAnim->blendOutAll(1, 0.33f);
                cRider* rider = this;
                rider->mRiderAnim->play(iface->getUberAnim(rider->mAIIndex, self->CurrentGrab, hi), true, -1.0f);
                self->mRiderAnim->getCurrentAnimSequence(2)->TimeScale = speed;
                self->GrabState = kGS_TweakLocked;
            } else {
                self->GrabState = kGS_Start;
                self->CurrentGrab = kNoGrab;
            }
        }
    }
    return anim >= kANCAT_Grab && anim <= kANCAT_Uber;
}
#endif

//100%
INCLUDE_ASM("ai/control/spincontrol", cSpinControl_initDesSpin);
#ifdef SKIP_ASM
/**
 * Sets the target spin and flip from the input signs and folds the pending air-adjust angles into the trick.
 *
 * DesSpin becomes +-pi (half a turn) by the sign of @p spin and DesFlip +-2pi by @p flip (0 for no input);
 * AirAdjSpin/AirAdjFlip are added to CurSpin/CurFlip and TrickSpin/TrickFlip, then cleared.
 *
 * @param flip  flip input (only its sign is used)
 * @param spin  spin input (only its sign is used)
 */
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
static inline float aiWrap_135BE0(float x)
{
    return x - FloorF(x * (1.0f / 6.2831855f) + 0.5f) * 6.2831855f;
}

/**
 * Switches the spin state to fakie when the rider changes stance in the air.
 *
 * If cRider_isChangeFakieAir (On Tour cRider::isChangeFakieAir) says the rider (+0x58) switched, the angle at +0x20
 * gets half a turn added (wrapped to -pi..pi), the values at +0x24, +0x2C, +0x18 and +0x10 are negated, and the rider's
 * animation base plays kAID_ChangeFakieAir with blend -1.
 *
 * @return true when the rider changed to fakie, else false
 */
bool cSpinControl::checkChangeFakieAir()
{
    cSpinControl* spinCtl = (cSpinControl*)this;
    if (cRider_isChangeFakieAir(static_cast<cRider*>(this)) != 0)
    {
    spinCtl->TrickSpin = aiWrap_135BE0(spinCtl->TrickSpin + 3.1415927f);
    spinCtl->TrickFlip = -spinCtl->TrickFlip;
    spinCtl->AirAdjFlip = -spinCtl->AirAdjFlip;
    spinCtl->CurFlip = -spinCtl->CurFlip;
    spinCtl->DesFlip = -spinCtl->DesFlip;
    spinCtl->mRiderAnim->play(kAID_ChangeFakieAir, false, -1.0f);
    return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("ai/control/spincontrol", cSpinControl_predictSpinSec);
#ifdef SKIP_ASM
/**
 * Predicts the time left in the current spin and the time one more half turn would take.
 *
 * Divides |CurSpin - DesSpin| (less pi when above pi) and pi by MaxSpinAngVel; both are halved while
 * mPowerUpTrickTimer runs and divided by 1 + 0.5 * a rider stat (cBEStatInterface_getSpinAttrib, BE interface 3).
 *
 * @param cur  receives the seconds left in the current spin
 * @param next  receives the seconds a further half turn would take
 */
void cSpinControl::predictSpinSec(float& cur, float& next)
{
    float pi = deg2rad(180.0f);
    float delSpin = AbsF(CurSpin - DesSpin);
    if (delSpin > pi) delSpin -= pi;
    cur = delSpin / MaxSpinAngVel;
    next = pi / MaxSpinAngVel;
    if (mPowerUpTrickTimer > 0.0f)
    {
        next *= 0.50006247f;
        cur *= 0.50006247f;
    }
    float airFactor = ((cBEStatInterface*)cBE::getBE()->getInterface(3))->getSpinAttrib(mAIIndex, mStatsIndex);
    float invAirFactor = 1.0f / (airFactor * 0.50025916f + 1.0f);
    next *= invAirFactor;
    cur *= invAirFactor;
}
#endif

//100%
INCLUDE_ASM("ai/control/spincontrol", cSpinControl_predictFlipSec);
#ifdef SKIP_ASM
/**
 * Predicts the time left in the current flip and the time one more full flip would take.
 *
 * Divides |CurFlip - DesFlip| (less 2pi when above 2pi) and 2pi by MaxFlipAngVel; both are halved while
 * mPowerUpTrickTimer runs and divided by 1 + 0.5 * a rider stat (cBEStatInterface_getSpinAttrib, BE interface 3).
 *
 * @param cur  receives the seconds left in the current flip
 * @param next  receives the seconds a further full flip would take
 */
void cSpinControl::predictFlipSec(float& cur, float& next)
{
    float twopi = deg2rad(360.0f);
    float delFlip = AbsF(CurFlip - DesFlip);
    if (delFlip > twopi) delFlip -= twopi;
    cur = delFlip / MaxFlipAngVel;
    next = twopi / MaxFlipAngVel;
    if (mPowerUpTrickTimer > 0.0f)
    {
        next *= 0.50006247f;
        cur *= 0.50006247f;
    }
    float airFactor = ((cBEStatInterface*)cBE::getBE()->getInterface(3))->getSpinAttrib(mAIIndex, mStatsIndex);
    float invAirFactor = 1.0f / (airFactor * 0.50025916f + 1.0f);
    next *= invAirFactor;
    cur *= invAirFactor;
}
#endif

//100%
INCLUDE_ASM("ai/control/spincontrol", cSpinControl_isGrabHeld);
#ifdef SKIP_ASM
/**
 * Tells whether the rider is holding a grab: GrabState kGS_Hold with a grab anim (kANCAT_Grab) on layer 2.
 *
 * @return 1 while the grab is held, otherwise 0
 */
int cSpinControl::isGrabHeld() const
{
    int held = 0;
    if (GrabState == kGS_Hold)
    {
        held = mRiderAnim->getCurrentAnimCategory(2) == kANCAT_Grab;
    }
    return held;
}
#endif

//100%
INCLUDE_ASM("ai/control/spincontrol", cSpinControl_isTweakHeld);
#ifdef SKIP_ASM
/**
 * Tells whether the rider is holding a tweak: GrabState kGS_TweakHold with a tweak anim (kANCAT_Tweak) on layer 2.
 *
 * @return 1 while the tweak is held, otherwise 0
 */
int cSpinControl::isTweakHeld() const
{
    int held = 0;
    if (GrabState == kGS_TweakHold)
    {
        held = mRiderAnim->getCurrentAnimCategory(2) == kANCAT_Tweak;
    }
    return held;
}
#endif

//100%
INCLUDE_ASM("ai/control/spincontrol", cSpinControl_isUberHeld);
#ifdef SKIP_ASM
/**
 * Tells whether the rider is holding an uber trick: GrabState kGS_TweakHold with an uber anim (kANCAT_Uber) on layer 2.
 *
 * @return 1 while the uber is held, otherwise 0
 */
int cSpinControl::isUberHeld() const
{
    int held = 0;
    if (GrabState == kGS_TweakHold)
    {
        held = mRiderAnim->getCurrentAnimCategory(2) == kANCAT_Uber;
    }
    return held;
}
#endif

//100%
INCLUDE_ASM("ai/control/spincontrol", cSpinControl_getFlipSpinAng);
#ifdef SKIP_ASM
static inline float aiSign_135F70(float v)
{
    if (v >= 0.0f)
    {
        if (v > 0.0f) return 1.0f;
        return 0.0f;
    }
    return -1.0f;
}

/**
 * Returns the direction of the current rotation as an angle from the signs of CurFlip and CurSpin.
 *
 * @param out  set to 1 when both are 0 (no rotation), else 0 (On Tour isNull)
 * @return atan2(sign(CurFlip), sign(CurSpin)), one of eight 45-degree directions, or 0 with no rotation
 */
float cSpinControl::getFlipSpinAng(int* out) const
{
    float y = aiSign_135F70(CurFlip);
    float x = aiSign_135F70(CurSpin);
    int isNull = 0;
    if (y == 0.0f && x == 0.0f) isNull = 1;
    *out = isNull;
    if (isNull) return 0.0f;
    return aiAtan2_135180(y, x);
}
#endif

//100%
INCLUDE_ASM("ai/control/spincontrol", cSpinControl_getFlipSpinInputAng);
#ifdef SKIP_ASM
/**
 * Returns the angle of the spin/flip stick input kept in FlipSpinInputAng.
 *
 * @param out  set to 1 when there is no input (the 1e30 marker), else 0 (On Tour isNull)
 * @return FlipSpinInputAng, or 0 with no input
 */
float cSpinControl::getFlipSpinInputAng(int* out)
{
    int isNull = FlipSpinInputAng == 1.0e30f;
    *out = isNull;
    if (isNull)
        return 0.0f;
    return FlipSpinInputAng;
}
#endif

//100%
INCLUDE_ASM("ai/control/spincontrol", cSpinControl_getInvertScale);
#ifdef SKIP_ASM
/**
 * Tells how upside down the flip has the rider: 0 within 90 degrees of upright, rising to 1 at 180.
 *
 * Wraps CurFlip to +-pi and returns max(|flip| / pi - 0.5, 0) * 2.
 *
 * @return the invert scale, 0 to 1
 */
float cSpinControl::getInvertScale() const
{
    float scale = __builtin_fabsf(aiWrap_135BE0(CurFlip)) * 0.31830987f - 0.5f;
    scale = MaxOf(scale, 0.0f);
    return scale * 2.0f;
}
#endif

//100%
INCLUDE_ASM("ai/control/spincontrol", cSpinControl_getOffAxisScale);
#ifdef SKIP_ASM
/**
 * Tells how sideways the spin has the rider: 0 within 22.5 degrees of forward or backward, 1 at 90.
 *
 * Wraps CurSpin to +-pi, folds it to quarter turns (|spin| * 2 / pi, mirrored above 1) and returns
 * max(q - 0.25, 0) * 4 / 3.
 *
 * @return the off-axis scale, 0 to 1
 */
float cSpinControl::getOffAxisScale() const
{
    float scale = __builtin_fabsf(aiWrap_135BE0(CurSpin)) * 0.63661975f;
    if (scale > 1.0f)
        scale = 2.0f - scale;
    scale = scale - 0.25f;
    scale = MaxOf(scale, 0.0f);
    return scale * 1.3333334f;
}
#endif

//100%
INCLUDE_ASM("ai/control/spincontrol", cSpinControl_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes the spin control state to a replay frame.
 *
 * Writes the 0x58 bytes at offset 0 (all of cSpinControlState) through the frame's write virtual (slot 1).
 *
 * @param obj  replay frame to write to (On Tour cReplayFramePtr*)
 */
void cSpinControl::writeToReplayFrame(cReplayFramePtr* obj)
{
    obj->write((const char*)static_cast<cSpinControlState*>(this), 88);
}
#endif

//100%
INCLUDE_ASM("ai/control/spincontrol", cSpinControl_readFromReplayFrame);
#ifdef SKIP_ASM
/**
 * Restores the spin control state from a replay frame.
 *
 * Reads the 0x58 bytes at offset 0 (all of cSpinControlState) through the frame's read virtual (slot 2).
 *
 * @param obj  replay frame to read from (On Tour cReplayFramePtr*)
 */
void cSpinControl::readFromReplayFrame(cReplayFramePtr* obj)
{
    obj->read((char*)static_cast<cSpinControlState*>(this), 88);
}
#endif
