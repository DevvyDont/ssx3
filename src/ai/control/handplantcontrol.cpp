#include "common.h"
#include "minmax.h"
#include "eefpu.h"
#include "vu0.h"
#include "be/beintoption.h"
#include "camera/camera.h"
#include "replay/playbackman.h"
#include "visualfx/transitionman.h"
#include "be/beintplayer.h"
#include "animation/animsequencer.h"
#include "ai/airpredictor.h"
#include "ai/controlcmd.h"
#include "ai/rideranim.h"
#include "ai/missionrider.h"
#include "visualfx/transitionobj.h"
#include "ai/computer.h"
#include "replay/frameptr.h"
#include "bx/math3d.h"
#include "ai/riderhandler.h"
#include "sound/ssxaudio.h"
#include "ai/ai.h"
#include "world/worldrecords.h"
#include "be/beintnewrace.h"
#include "be/beintnetwork.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "ai/rider.h"
#include "units.h"
#include "be/beintbagt.h"
#include "be/beintstat.h"
#include "path/aipath.h"
#include "path/trackpath.h"
#include "wscript/wscriptman.h"
#include "ai/control/handplantcontrol.h"
#include "sound/audiointerface.h"
#include "visualfx/cutscenetransitionman.h"
#include "be/beintscore.h"

#ifdef SKIP_ASM
struct cRider;
// t4Vector with an element-wise constructor.
struct t4VectorInit : t4Vector
{
    t4VectorInit() {}
    t4VectorInit(float ax, float ay, float az, float aw) { x = ax; y = ay; z = az; w = aw; }
};
#endif

//100%
INCLUDE_ASM("ai/control/handplantcontrol", cHandplantControl_gainFocus);
#ifdef SKIP_ASM
extern "C" void cHandplantControl_playHandplantAnim(cHandplantControl* self, int a1, int a2);

/**
 * Starts a handplant: resets the steering channels, plays the sound and an entry anim timed to EnterSec.
 *
 * Sets the rider's handplant mode (HandplantMode) to 1 and scales the anim speed (+0x1C) so that mode's anim from
 * kHandplantAnim[mode][HandplantType] lasts EnterSec seconds while playHandplantAnim() starts it. Then clears
 * CurBalance and fades out anim layers 1 and 0 over 0.33 s.
 */
void cHandplantControl::gainFocus()
{
    float k = 0.050000004f;
    float blend = 0.33f;
    cRider* rider = this;
    rider->mSlewed[1].rate = k;
    rider->mSlewed[1].target = 0.0f;
    cRider* rider2 = this;
    rider2->mSlewed[0].rate = k;
    rider2->mSlewed[0].target = 0.0f;
    HandplantMode = 1;
    cAudioInterface_bxAudio()->HandPlantSound(this);
    cRider* rider3 = this;
    float enterAnimSec = rider3->mRiderAnim->getAIAnimDuration(
            kHandplantAnim[rider3->HandplantMode][HandplantType].TypeAnim);
    mRiderAnim->FrameRateFactor = enterAnimSec / EnterSec;
    playHandplantAnim(HandplantMode, HandplantType);
    mRiderAnim->FrameRateFactor = 1.0f;
    CurBalance = 0.0f;
    mRiderAnim->blendOutAll(1, blend);
    mRiderAnim->blendOutAll(0, blend);
}
#endif

//100%
INCLUDE_ASM("ai/control/handplantcontrol", cHandplantControl_init);
#ifdef SKIP_ASM
/**
 * Sets up a handplant from the intersection that started it: entry time, toeside, speed and a surface flag.
 *
 * Stores @p enterSec (EnterSec) and @p flag as a 0/1 bool (HandplantType), sets IsMissedHandplant when the rider's
 * mVelocity is longer than 2222.2222 (80 kph in cm/s), and sets IsRailSpline from bit 0 of m_iFlags of the intersect
 * info's Spline, or 0 when there is none.
 *
 * @param intersectInfo  the intersect info the handplant started from (On Tour tIntersectInfo)
 * @param flag  On Tour's isToeside: the hand goes down on the toe side
 * @param enterSec  On Tour's enterSec: the handplant's entry time
 */
void cHandplantControl::init(float enterSec, tIntersectInfo* intersectInfo, int flag)
{
    int on = 1;
    EnterSec = enterSec;
    HandplantType = flag ? on : 0;
    IsMissedHandplant = Vec4Length((*(&mVelocity))) > kph2cps(80.0f);
    bool surfaceFlag = false;
    tSplineRecord* hitSpline = intersectInfo->Spline;
    if (hitSpline != 0)
        surfaceFlag = (hitSpline->m_iFlags & 1) ? on : 0;
    IsRailSpline = surfaceFlag;
}
#endif

//100%
INCLUDE_ASM("ai/control/handplantcontrol", cHandplantControl_update);
#ifdef SKIP_ASM
static inline float clamp_2A30(float x, float lo, float hi)
{
    if (x >= lo) {
        return MinOf(x, hi);
    }
    return lo;
}

/**
 * Runs one frame of a handplant: the entry, the balanced hold on the wall and the exit to riding or air.
 *
 * kHM_Enter (HandplantMode) waits for the entry anim, then holds (kHM_Balance) if bit 13 is down and the plant was not
 * missed, else drops out (kHM_TransitionReflect). Holding moves CurBalance toward the balance input (bits 14-19) and
 * tilts mSlewed[8]; on release it picks exit mode kHM_ExitBalanceThrough, kHM_ExitBalanceReflect or
 * kHM_ExitBalanceCenter (rail spline). Exits switch to MS_Air and, when the anim ends or reaches event 1, to
 * CS_NaturalAir (kAID_AirCycle) or CS_Cruise (kAID_LandNormal).
 *
 * @param in  the handplant command (On Tour tHandplantCmd): button bits and the 6-bit balance value
 */
void cHandplantControl::update(const tHandplantCmd& in)
{
    if (checkForReset((*(int*)&in >> 12) & 1, eAR_None) != 0) {
        return;
    }
    cRider* rider = this;
    int st = rider->HandplantMode;
    if (st == kHM_Enter) {
        if (rider->mRiderAnim->isCurrentAnimEndFlag(2) == 0) {
            return;
        }
        if (in.Handplant && IsMissedHandplant == 0) {
            HandplantMode = kHM_Balance;
            flagEventBoostPowerUp(1, mMetrix->evHandplantStart(1));
        } else {
            HandplantMode = kHM_TransitionReflect;
            flagEventBoostPowerUp(1, mMetrix->evHandplantStart(2));
        }
        playHandplantAnim(HandplantMode, HandplantType);
        EnterSec = 0.0f;
        return;
    }
    if (st == kHM_Balance) {
        float dt = rider->mTimeScale * (1.0f / 60.0f);
        EnterSec += dt;
        if (in.Handplant && __builtin_fabsf(rider->mSlewed[8].cur) < 1.0f) {
            float desBal = in.HandplantBalance * (1.0f / 31.0f);
            if (rider->IsRidingFakie != 0) desBal = -desBal;
            if (HandplantType == kHT_TS) desBal = -desBal;
            rider->mSlewed[7].target = desBal;
            rider->mSlewed[7].rate = dt * 5.0f;
            float k = dt * 3.0f;
            float prevBalance = CurBalance;
            float np;
            if (desBal + k < prevBalance) {
                np = prevBalance - k;
            } else if (prevBalance < desBal - k) {
                np = prevBalance + k;
            } else {
                np = desBal;
            }
            CurBalance = np;
            float desTilt = np;
            if (np < 0.0f) {
                desTilt = -1.0f;
            } else if (np > 0.0f) {
                desTilt = 1.0f;
            } else if (EnterSec > 0.5013384f || mSlewed[8].cur != 0.0f) {
                desTilt = 1.0f;
                if (mSlewed[8].cur < 0.0f) desTilt = -1.0f;
            }
            rider = this;
            float weight = MinOf(EnterSec * 0.19999132f, 1.0f);
            float invWeight = 1.0f - weight;
            float absTilt = AbsF(rider->mSlewed[8].cur);
            rider->mSlewed[8].target = desTilt;
            float cenRate = weight * 4.0f + invWeight;
            float edgeRate = weight * 5.5f + invWeight * 1.5f;
            rider->mSlewed[8].rate = (edgeRate * absTilt + cenRate * (1.0f - absTilt)) * dt;
            return;
        }
        if (IsRailSpline != 0 && __builtin_fabsf(mSlewed[8].cur) < 0.25f) {
            HandplantMode = kHM_ExitBalanceCenter;
        } else if (mSlewed[8].cur < -0.05f) {
            HandplantMode = kHM_ExitBalanceThrough;
        } else {
            HandplantMode = kHM_ExitBalanceReflect;
        }
        cRider_doLeanPoseAdjust(static_cast<cRider*>(this), (sXf_LP*)(&mPosition));
        updateOrientationImplicit();
        cRider* rider2 = this;
        rider2->mSlewed[0].target = 0.0f;
        rider2->mSlewed[0].cur = 0.0f;
        rider2->mSlewed[0].rate = 0.0f;
        cRider* rider3 = this;
        rider3->mSlewed[2].target = 0.0f;
        rider3->mSlewed[2].cur = 0.0f;
        rider3->mSlewed[2].rate = 0.0f;
        cRider* rider4 = this;
        rider4->mSlewed[8].target = 0.0f;
        rider4->mSlewed[8].cur = 0.0f;
        rider4->mSlewed[8].rate = 0.0f;
        playHandplantAnim(HandplantMode, HandplantType);
        return;
    }
    if (rider->getMotionState() == MS_Handplant) {
        flagEventBoostPowerUp(1, mMetrix->evHandplantEnd());
        setMotionState(MS_Air);
    }
    if (mRiderAnim->getCurrentAnimSequence(2)->Events.isSet1(1)) {
        if (checkRailBoardCollisions()) {
            return;
        }
        if (getMotionState() == MS_Ground) {
            mRiderAnim->play(kAID_LandNormal, false, -1.0f);
            setControlState(CS_Cruise);
            return;
        }
    } else {
        int motionState = getMotionState();
        if (motionState == MS_Air) {
            int ok = mAirPredictor->SimState == cAirPredictor::kSS_SimDone
                || mAirPredictor->SimState == cAirPredictor::kSS_SimCheckObjectsDone;
            if (ok) {
                cAirPredictor* airPredictor = mAirPredictor;
                float airTimeLeft = airPredictor->TotalAirTime - airPredictor->CurAirTime;
                if (airTimeLeft > 0.0f) {
                    cAnimSequence* seq = mRiderAnim->getCurrentAnimSequence(2);
                    float animRate = (seq->SubAnims[0].TotalTime - seq->SubAnims[0].Time) / airTimeLeft;
                    seq->TimeScale = clamp_2A30(animRate, 0.5f, 2.0f);
                }
            }
        }
    }
    if (mRiderAnim->isCurrentAnimEndFlag(2) == 0) {
        return;
    }
    if (getMotionState() == MS_Air) {
        mRiderAnim->play(kAID_AirCycle, false, -1.0f);
        setControlState(CS_NaturalAir);
    } else {
        mRiderAnim->play(kAID_LandNormal, false, -1.0f);
        setControlState(CS_Cruise);
    }
}
#endif

//100%
INCLUDE_ASM("ai/control/handplantcontrol", cHandplantControl_loseFocus);
#ifdef SKIP_ASM
/**
 * Leaves a handplant: clears the rider's handplant mode (HandplantMode) and releases the balance channel
 * mSlewed[7] (target 0, rate 0.05).
 */
void cHandplantControl::loseFocus()
{
    cRider* rider = this;
    rider->HandplantMode = 0;
    cRider* rider2 = this;
    rider2->mSlewed[7].rate = 0.050000004f;
    rider2->mSlewed[7].target = 0.0f;
}
#endif

//100%
INCLUDE_ASM("ai/control/handplantcontrol", cHandplantControl_playHandplantAnim);
#ifdef SKIP_ASM
// t3Vector made from the xyz of a t4Vector (taken by value).
struct t3VectorFrom4 : t3Vector
{
    t3VectorFrom4(t4Vector v) { x = v.x; y = v.y; z = v.z; }
};

// t4Vector made from a t3Vector and a w.
struct t4VectorFrom3 : t4Vector
{
    t4VectorFrom3(const t3Vector& v, float aw) { x = v.x; y = v.y; z = v.z; w = aw; }
};

// PORT: PS2-only VU0 macro-mode asm (quaternion product a * b).
static inline t4VectorInit QuatMul_132FB8(const t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    t4VectorInit r;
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
    t4VectorInit r;
    r.x = a.x * b.w + b.x * a.w + (a.y * b.z - b.y * a.z);
    r.y = a.y * b.w + b.y * a.w + (a.z * b.x - b.z * a.x);
    r.z = a.z * b.w + b.z * a.w + (a.x * b.y - b.x * a.y);
    r.w = a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z;
    return r;
#endif /* EE_INLINE_ASM */
}

/**
 * Plays the handplant anim for a mode and type from kHandplantAnim, first turning the rider round if asked.
 *
 * When the entry's IsRotate180 is set it rotates the rider 180 degrees about its up axis (mMatrix row 2),
 * refreshes the orientation and adds pi to the anim heading offset.
 *
 * @param mode  handplant mode (On Tour eHandplantMode; the rider's HandplantMode)
 * @param type  handplant type (eHandplantType: HT_HS 0, HT_TS 1)
 */
void cHandplantControl::playHandplantAnim(int mode, int type)
{
    if (kHandplantAnim[mode][type].IsRotate180 != 0)
    {
        cRider* rider = this;
        t4VectorInit newRotation = QuatMul_132FB8(t4VectorFrom3(t3VectorFrom4(rider->mMatrix.row[2]), 0.0f),
                                                  rider->mRotation);
        mRotation = newRotation;
        updateOrientationImplicit();
        mRiderAnim->changeHeadingOffset(3.1415927f);
    }
    mRiderAnim->play(kHandplantAnim[mode][type].TypeAnim, false, -1.0f);
}
#endif

//100%
INCLUDE_ASM("ai/control/handplantcontrol", cHandplantControl_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes the handplant state to a replay frame.
 *
 * Writes the 0x14 bytes at offset 0 (EnterSec .. HandplantType) through the frame's write virtual (slot 1).
 *
 * @param obj  replay frame to write to (On Tour cReplayFramePtr*)
 */
void cHandplantControl::writeToReplayFrame(cReplayFramePtr* obj)
{
    obj->write((const char*)static_cast<cHandplantControlState*>(this), 20);
}
#endif

//100%
INCLUDE_ASM("ai/control/handplantcontrol", cHandplantControl_readFromReplayFrame);
#ifdef SKIP_ASM
/**
 * Restores the handplant state from a replay frame.
 *
 * Reads the 0x14 bytes at offset 0 (EnterSec .. HandplantType) through the frame's read virtual (slot 2).
 *
 * @param obj  replay frame to read from (On Tour cReplayFramePtr*)
 */
void cHandplantControl::readFromReplayFrame(cReplayFramePtr* obj)
{
    obj->read((char*)static_cast<cHandplantControlState*>(this), 20);
}
#endif
