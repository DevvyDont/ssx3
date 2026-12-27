// The front of ai/all_in_one_ai: the unit's constants, and the copies of the inline functions that its headers declare
// (the lists of functions that retail has here).
#ifdef SKIP_ASM
#pragma implementation "being.h"
#pragma implementation "rider.h"
#pragma implementation "riderhandler.h"
#pragma implementation "groundmotion.h"
#pragma implementation "airmotion.h"
#pragma implementation "wipeoutmotion.h"
#pragma implementation "railslidemotion.h"
#pragma implementation "handplantmotion.h"
#pragma implementation "cruisecontrol.h"
#pragma implementation "boardpresscontrol.h"
#pragma implementation "prewindcontrol.h"
#pragma implementation "bumpcontrol.h"
#pragma implementation "naturalaircontrol.h"
#pragma implementation "spincontrol.h"
#pragma implementation "gatecontrol.h"
#pragma implementation "railslidecontrol.h"
#pragma implementation "ubergrindcontrol.h"
#pragma implementation "wipeoutcontrol.h"
#pragma implementation "finishlinecontrol.h"
#pragma implementation "resetcontrol.h"
#pragma implementation "voidcontrol.h"
#pragma implementation "handplantcontrol.h"
#endif
#include "common.h"
#include "units.h"
#include "ai/all_in_one_ai.h"
#include "ai/focusbox.h"
#include "ai/rider.h"
#include "ai/ridercollide.h"
#include "ai/riderhandler.h"
#include "bx/math3d.h"
#include "bx/memnew.h"
#include "object/instancenode.h"

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", func_0013F8B8);
#ifdef SKIP_ASM
// Gives back its first argument. Nothing calls it.
extern "C" void* func_0013F8B8(void* p, ...)
{
    return p;
}
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", mergesort__);
#ifdef SKIP_ASM
// Sorts [first, last), two or more, into out, the lowest number first. What is in [first, last) afterwards is of
// no use.
extern "C" void mergesort__(tInstanceRecord** first, tInstanceRecord** last, tInstanceRecord** out,
                            const InstanceCompare& compare)
{
    int n = last - first;
    if (n == 2) {
        if (compare(first[0], first[1])) {
            out[0] = first[0];
            out[1] = first[1];
        } else {
            out[0] = first[1];
            out[1] = first[0];
        }
        return;
    }

    // Each half is sorted into the place the other one doesn't need: the first into the back of out, the second into
    // the front of the input.
    tInstanceRecord** mid = first + (n + 1) / 2;
    tInstanceRecord** outMid = out + n / 2;
    tInstanceRecord** outEnd = out + n;
    if (n < 3) {
        *outMid = *first;
    } else {
        mergesort__(first, mid, outMid, compare);
    }
    if (n < 4) {
        *first = *mid;
    } else {
        mergesort__(mid, last, first, compare);
    }

    tInstanceRecord** a = outMid;
    tInstanceRecord** aEnd = outMid + (n + 1) / 2;
    tInstanceRecord** b = first;
    tInstanceRecord** bEnd = first + n / 2;
    tInstanceRecord** to = out;
    while (to < outEnd) {
        if (b < bEnd) {
            if (a < aEnd && compare(*a, *b)) {
                *to++ = *a++;
            } else {
                *to++ = *b++;
            }
        } else {
            *to++ = *a++;
        }
    }
}
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", mergesort);
#ifdef SKIP_ASM
extern "C" void mergesort(tInstanceRecord** first, tInstanceRecord** last, tInstanceRecord** out,
                          const InstanceCompare& compare)
{
    int n = last - first;
    if (n >= 2) {
        mergesort__(first, last, out, compare);
    } else if (n == 1) {
        *out = *first;
    }
}
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", __sti__all_in_one_ai_cpp);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

extern tAnimIDWord kAnimIDInvalid_ai;

// As ConstructColour (util/cfm_sav.h): the constructor, without placement new.
inline void ConstructVector(t4Vector& v, float x, float y, float z, float w)
{
    v.x = x;
    v.y = y;
    v.z = z;
    v.w = w;
}

// The constants of ai/ that are computed when the program starts.
extern "C" void __sti__all_in_one_ai_cpp(int init, int priority)
{
    if (priority == DEFAULT_INIT_PRIORITY && init) {
        CFM_SAV_CONSTRUCT(ai);
        ConstructVector(kRiderBoxOffset, 15000.0f, 15000.0f, 15000.0f, 0.0f);
        new (&kAnimIDInvalid_ai) tAnimIDWord(-1);
        kNullNameField_ai_word1 = 0;
        kNullNameField_ai = 0;
        WPR_CONSTRUCT(ai);
        kHighSpeedCollideThresh = kph2cps(80.0f);
        InitTerminalVelocityTable();
        nFinishLineControl_kFinishStopThreshCPS = kph2cps(10.0f);
        kUnreadCurve1.set(0.0f, 0.2f, 0.4f, 0.4f, 0.6f, 0.4f, 1.0f, 0.2f);
        kUnreadCurve2.set(0.0f, 0.3f, 0.4f, 1.2f, 0.6f, 1.2f, 1.0f, 0.3f);
        kSpinOutOfAng = deg2rad(45.0f);
        kIntoSpinAbortAng = deg2rad(5.0f);
        const_cast<float&>(kMaxAdjSpinAng) = deg2rad(100.0f);
        const_cast<float&>(kMaxAdjFlipAng) = deg2rad(100.0f);
        kMaxPressFlipAng = deg2rad(20.0f);
        kSpinNoDecayThresh = deg2rad(360.0f);
        kFlipNoDecayThresh = deg2rad(360.0f);
        kAirAdjFwdMaxAng = deg2rad(45.0f);
        kUnreadCurve3.set(0.0f, 0.2f, 16.0f, 0.2f, 80.0f, 1.0f, 120.0f, 1.0f);
        kUnreadCurve4.set(0.0f, 30.498f, 20.0f, 30.498f, 50.0f, 30.498f, 120.0f, 30.498f);
        kUnreadCurve5.set(0.0f, 1.0f, 20.0f, 1.0f, 50.0f, 1.0f, 120.0f, 1.0f);
        kUnreadCurve6.set(0.0f, 0.2f, 20.0f, 0.7f, 50.0f, 0.8f, 120.0f, 1.0f);
        kUnreadCurve7.set(0.0f, 0.68162f, 20.0f, 0.68162f, 50.0f, 0.68162f, 120.0f, 0.68162f);
        kUnreadCurve8.set(0.0f, 0.81286f, 20.0f, 0.81286f, 50.0f, 0.81286f, 120.0f, 0.81286f);
        kUnreadCurve9.set(0.0f, 1.0f, 20.0f, 1.0f, 50.0f, 1.0f, 120.0f, 1.0f);
    }
}
#endif

HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", _$_6cBeing);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", getVelocity__6cBeing);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", isIntersecting__C6cBeingP15tInstanceRecord);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", applyBoost__6cBeingRC8t4Vector);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", getPosition__6cBeing);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", getTransform__C6cBeing);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", getAIIndex__C6cBeing);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", isHuman__C6cBeing);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", isComputer__C6cBeing);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", transport__6cBeingRC8t4Matrix);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", resetToPath__6cBeing);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", initForMission__6cBeingRC8t4Matrix);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", flagEventSpeedBoost__6cBeingf);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", flagEventTrickBoost__6cBeingf);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", flagEventTrickMultiplier__6cBeingf);

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", __11cRiderState);
#ifdef SKIP_ASM
// The members of the union can't have a constructor, which is what EA's cSlider has here.
#define AT_REST(slider) \
    slider.target = 0.0f; \
    slider.cur = 0.0f; \
    slider.rate = 0.0f

cRiderState::cRiderState()
{
    AT_REST(Lean);
    AT_REST(AnimLean);
    AT_REST(TiltBwd);
    AT_REST(Brake);
    AT_REST(Crouch);
    AT_REST(RailBalance);
    AT_REST(AnimRailBalance);
    AT_REST(HandplantBalance);
    AT_REST(HandplantTilt);
    AT_REST(RailBoardTolScale);
    AT_REST(BoardPressInto);
    AT_REST(BoardPressBal);
    AT_REST(BoardPressPivot);
    AT_REST(AirAdjRotFB);
    AT_REST(AirAdjRotLR);
    AT_REST(PrewindSpin);
    AT_REST(PrewindFlip);
    AT_REST(BoardAlign);
    AT_REST(KneeOffset);
    mGroundPolyId = tResourceID();
    unsigned int* id = mVisitedIds;
    for (int i = 63; i != -1; i--, id++) {
        *id = kInvalidRID;
    }
}
#undef AT_REST
#endif

HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", setLocal__6cRiderb);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", isLocal__6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", getVerticalJump__6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", didPop__6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", isRidingFlexRail__6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", getAudioBraking_0_to_1__C6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", getAudioEdging_0_to_1__C6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", getAudioPressure_0_to_1__C6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", getAudioSpeed_0_to_1__C6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", getBoundBox__6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", getSphereTree__6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", getFront__C6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", getSide__C6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", getUp__C6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", getPosition__6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", getPositionPointer__C6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", getRotation__C6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", getVelocity__6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", setVelocity__6cRiderRC8t4Vector);

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_getRoot);
#ifdef SKIP_ASM
// EA's inline cRider::getRoot. Nothing calls it.
extern "C" t4Matrix* cRider_getRoot(t4Matrix* root, const cRider* rider)
{
    Mat4CopySetReorderVolatile(root, &rider->RiderRoot);
    return root;
}
#endif

HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", getGroundNormal__C6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", getHeading__6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", getAnimModel__6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", getRiderAnim__6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", getRiderHandler__6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", getPatchRID__6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", getSectionID__6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", isOnRaceCourse__6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", isOnHalfPipeCourse__6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", getPatchUV__6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", getPathPos__6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", getIntersectPos__6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", getTrackPath__6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", setTrackPath__6cRiderP10cTrackPath);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", getAIPath__6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", setAIPath__6cRiderP7cAIPath);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", setTotalPathDistance__6cRiderf);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", setPreviousRanking__6cRideri);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", getPreviousRanking__6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", setRaceUnfinished__6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", setFinishedRace__6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", isPastFinishLine__6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", isFinishedRace__6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", setStartTick__6cRideri);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", getStartTick__6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", setFinishTick__6cRideri);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", getFinishTick__6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", setPenaltyTicks__6cRideri);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", getPenaltyTicks__6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", setDidNotFinish__6cRiderb);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", getDidNotFinish__6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", getAIIndex__C6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", setAIIndex__6cRideri);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", getViewIndex__C6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", setViewIndex__6cRideri);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", setHuman__6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", setActor__6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", isHuman__C6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", isComputer__C6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", isActor__C6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", isLocalHuman__C6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", getRenderFlag__C6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", setRenderFlag__6cRiderb);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", getSafeRenderTick__C6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", setSafeRenderTick__6cRideri);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", isInTunnel__6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", setInTunnel__6cRiderb);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", getMetrix__6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", getAirPredictor__6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", GetWipeoutSlideHandle__6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", SetWipeoutSlideHandle__6cRideri);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", GetWipeoutTumbleHandle__6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", SetWipeoutTumbleHandle__6cRideri);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", vibrationReset__6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", vibrationBump__6cRiderf);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", vibrationRumble__6cRiderf);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", vibrationUpdate__6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", GetRiderLOD__6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", getFocusBox__6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", getShadow__C6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", getSmoothedHeading__6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", DoForceBoardVisualFXForNIS__6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", IsOnGroundInNIS__6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", IsInNIS__6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", GetAttachedRider__6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", IsRiderOnScreen__6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", setBoostMode__6cRider10eBoostMode);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", setWipeoutRecoveryMode__6cRider20eWipeoutRecoveryMode);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", setInitialBoost__6cRiderf);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", setBoostPowerSource__6cRideri);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", setLaunchDelaySecs__6cRideri);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", setForcedAttribLevel__6cRideri);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", setNaturalAirMode__6cRideri);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", getBoostMode__6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", getWipeoutRecoveryMode__6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", isUberGrabAllowed__6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", isUberRailAllowed__6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", getLaunchDelaySecs__6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", getNaturalAirMode__6cRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", _$_13cGroundMotion);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", _$_10cAirMotion);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", _$_16cRailslideMotion);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", getBoardSphereTree__14cWipeoutMotion);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", getBoardBoundBox__14cWipeoutMotion);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", getWipeoutMotionState__14cWipeoutMotion);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", getRiderAngVel__14cWipeoutMotion);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", _$_13cStaticMotion);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", _$_16cHandplantMotion);

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", __16cHandplantMotioni);
#ifdef SKIP_ASM
cHandplantMotion::cHandplantMotion()
{
}
#endif

HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", _$_14cCruiseControl);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", _$_18cBoardPressControl);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", _$_15cPrewindControl);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", _$_12cBumpControl);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", _$_18cNaturalAirControl);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", _$_12cSpinControl);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", _$_12cGateControl);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", _$_17cRailslideControl);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", _$_17cUberGrindControl);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", _$_15cWipeoutControl);

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", __15cWipeoutControli);
#ifdef SKIP_ASM
cWipeoutControl::cWipeoutControl()
{
}
#endif

HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", _$_18cFinishLineControl);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", _$_13cResetControl);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", _$_12cVoidControl);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", _$_17cHandplantControl);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", _$_13cRiderHandler);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", _getMotionState__C13cRiderHandler);
HEADER_INCLUDE_ASM("ai/all_in_one_ai_begin", _getControlState__C13cRiderHandler);
