#include "vtable.h"
#include "common.h"
#include "vu0.h"
#include "object/being.h"
#include "be/beintnewrace.h"
#include "intersect/worldrider.h"
#include "object/instancenode.h"
#include "ai/airpredictor.h"
#include "ai/rideranim.h"
#include "replay/playbackman.h"
#include "ai/ai.h"
#include "ai/riderhandler.h"
#include "sound/ssxaudio.h"
#include "ai/computer.h"
#include "ai/player.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "intersect/worldline.h"
#include "units.h"
#include "util/cfm_sav.h"
#include "worldpainter/regiontypes.h"
#include "be/beintstat.h"
#include "wscript/wscriptman.h"
#include "ai/control/handplantcontrol.h"
#include "ai/control/spincontrol.h"
#include "ai/control/wipeoutcontrol.h"
#include "ai/rider.h"
#include "ai/ridercollide.h"
#include "bx/cubicspline.h"
#include "bx/mathconst.h"
#include "bx/memory.h"
#include "bx/math3d.h"

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", func_0013F8B8);
#ifdef SKIP_ASM
/**
 * Returns its first argument and does nothing else.
 *
 * It is variadic: the 60 bytes only spill the argument registers. Nothing in the source calls it.
 *
 * @return its first argument
 */
extern "C" void* func_0013F8B8(void* self, ...)
{
    return self;
}
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", mergesort__);
#ifdef SKIP_ASM
struct sSortObj_F8F8 {
    char pad[0x78];
    unsigned int key;   // 0x78
};

/**
 * Merge-sorts the pointers from @p first to @p last by the unsigned key at +0x78 of each object, into @p buf.
 *
 * Two elements are compared directly; longer ranges sort each half recursively (the second half in place in @p first)
 * and merge them. The input range is used as scratch. @p cmp is not used. Nothing in the source calls it.
 *
 * @param first  the first pointer
 * @param last  one past the last pointer
 * @param buf  receives the sorted pointers; needs room for last - first entries
 * @param cmp  unused
 */
// Merge sort of an object-pointer array by key, using buf as scratch; the sorted result ends up in buf.
extern "C" void mergesort__(sSortObj_F8F8** first, sSortObj_F8F8** last, sSortObj_F8F8** buf, void* cmp)
{
    int n = last - first;
    if (n == 2) {
        if (first[0]->key < first[1]->key) {
            buf[0] = first[0];
            buf[1] = first[1];
        } else {
            buf[0] = first[1];
            buf[1] = first[0];
        }
        return;
    }
    sSortObj_F8F8** mid = first + (n + 1) / 2;
    sSortObj_F8F8** bmid = buf + n / 2;
    sSortObj_F8F8** bend = buf + n;
    if (n < 3)
        *bmid = *first;
    else
        mergesort__(first, mid, bmid, cmp);
    if (n < 4)
        *first = *mid;
    else
        mergesort__(mid, last, first, cmp);
    sSortObj_F8F8** rightCur = bmid;
    sSortObj_F8F8** bend2 = bmid + (n + 1) / 2;
    sSortObj_F8F8** leftCur = first;
    sSortObj_F8F8** aend = first + n / 2;
    sSortObj_F8F8** out = buf;
    while (out < bend) {
        if (leftCur < aend) {
            if (rightCur < bend2 && (*rightCur)->key < (*leftCur)->key)
                *out++ = *rightCur++;
            else
                *out++ = *leftCur++;
        } else {
            *out++ = *rightCur++;
        }
    }
}
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", mergesort);
#ifdef SKIP_ASM
// Sort entry point: small ranges are handled inline, larger ones go to the merge sort.
struct sSortObj_FAD8;
extern "C" void mergesort___FAD8(sSortObj_FAD8**, sSortObj_FAD8**, sSortObj_FAD8**, void*) __asm__("mergesort__");
/**
 * Merge-sorts the pointers from @p first to @p last into @p buf by each object's unsigned key at +0x78.
 *
 * A range of two or more goes to mergesort__; a single pointer is copied; an empty range does nothing. Called twice
 * by cFocusMan_update (focus and unfocus instance lists).
 *
 * @param first  the first pointer
 * @param last  one past the last pointer
 * @param buf  receives the sorted pointers
 * @param cmp  passed on unused (an InstanceCompare in the caller)
 */
extern "C" void mergesort(sSortObj_FAD8** first, sSortObj_FAD8** last, sSortObj_FAD8** buf, void* cmp)
{
    int n = last - first;
    if (n >= 2)
        mergesort___FAD8(first, last, buf, cmp);
    else if (n == 1)
        *buf = *first;
}
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", __sti__all_in_one_ai_cpp);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// Packed index word: low byte and upper 24 bits both hold the index (static-init objects).
struct sIdx { unsigned int id:8; int val:24; };
static inline void SetCol4(float* c, float r, float g, float b, float a) { c[0] = r; c[1] = g; c[2] = b; c[3] = a; }
static inline void SetKeys8(float* c, float a0, float a1, float a2, float a3, float a4, float a5, float a6, float a7) { c[0] = a0; c[1] = a1; c[2] = a2; c[3] = a3; c[4] = a4; c[5] = a5; c[6] = a6; c[7] = a7; }
static inline void InitIdx(sIdx* e, int n) { e->id = n; e->val = n; }
extern sIdx kAnimIDInvalid_ai;
extern float kMaxAdjSpinAng_view __asm__("kMaxAdjSpinAng");
extern float kMaxAdjFlipAng_view __asm__("kMaxAdjFlipAng");
WPR_DECLARE(ai)
CFM_SAV_DECLARE(ai)
extern float kRiderBoxOffset_view[4] __asm__("kRiderBoxOffset");
extern float D_004A61F0[8];
extern float D_004A6210[8];
extern float D_004A6230[8];
extern float D_004A6250[8];
extern float D_004A6270[8];
extern float D_004A6290[8];
extern float D_004A62B0[8];
extern float D_004A62D0[8];
extern float D_004A62F0[8];
void sti_0013FB20(int init, int prio) __asm__("__sti__all_in_one_ai_cpp");
/**
 * Static initializer of the AI unit (all_in_one_ai.cpp): sets its constant tables and builds the terminal-velocity
 * table.
 *
 * Runs only when @p init is set and @p prio is 0xFFFF. It writes dozens of 4-float colour/curve constants (cfm_sav_*
 * ... kRiderBoxOffset), the packed anim-id words kAnimIDInvalid_ai (-1) and kWPR_* (0 ... 13), kHighSpeedCollideThresh
 * = 2222.22 (80 kph in cm/s), nFinishLineControl_kFinishStopThreshCPS = 277.78 (10 kph), angle limits in radians (45,
 * 5, 100, 20 and 360 degrees) and seven 4-key (x, y) curves, and calls InitTerminalVelocityTable (On Tour
 * InitTerminalVelocityTable).
 *
 * The C definition is sti_0013FB20 with an asm label.
 *
 * @param init  nonzero when constructing (g++ passes 0 for the matching destructor pass)
 * @param prio  the init priority; only DEFAULT_INIT_PRIORITY (65535) does anything
 */
void sti_0013FB20(int init, int prio)
{
    if (prio == DEFAULT_INIT_PRIORITY && init) {
        CFM_SAV_CONSTRUCT(ai);
        SetCol4(kRiderBoxOffset_view, 15000.0f, 15000.0f, 15000.0f, 0.0f);
        InitIdx(&kAnimIDInvalid_ai, -1);
        kNullNameField_ai_word1 = 0;
        kNullNameField_ai = 0;
        WPR_CONSTRUCT(ai);
        kHighSpeedCollideThresh = kph2cps(80.0f);
        InitTerminalVelocityTable();
        nFinishLineControl_kFinishStopThreshCPS = kph2cps(10.0f);
        SetKeys8(D_004A61F0, 0.0f, 0.2f, 0.4f, 0.4f, 0.6f, 0.4f, 1.0f, 0.2f);
        SetKeys8(D_004A6210, 0.0f, 0.3f, 0.4f, 1.2f, 0.6f, 1.2f, 1.0f, 0.3f);
        kSpinOutOfAng = deg2rad(45.0f);
        kIntoSpinAbortAng = deg2rad(5.0f);
        kMaxAdjSpinAng_view = deg2rad(100.0f);
        kMaxAdjFlipAng_view = deg2rad(100.0f);
        kMaxPressFlipAng = deg2rad(20.0f);
        kSpinNoDecayThresh = deg2rad(360.0f);
        kFlipNoDecayThresh = deg2rad(360.0f);
        kAirAdjFwdMaxAng = deg2rad(45.0f);
        SetKeys8(D_004A6230, 0.0f, 0.2f, 16.0f, 0.2f, 80.0f, 1.0f, 120.0f, 1.0f);
        SetKeys8(D_004A6250, 0.0f, 30.498f, 20.0f, 30.498f, 50.0f, 30.498f, 120.0f, 30.498f);
        SetKeys8(D_004A6270, 0.0f, 1.0f, 20.0f, 1.0f, 50.0f, 1.0f, 120.0f, 1.0f);
        SetKeys8(D_004A6290, 0.0f, 0.2f, 20.0f, 0.7f, 50.0f, 0.8f, 120.0f, 1.0f);
        SetKeys8(D_004A62B0, 0.0f, 0.68162f, 20.0f, 0.68162f, 50.0f, 0.68162f, 120.0f, 0.68162f);
        SetKeys8(D_004A62D0, 0.0f, 0.81286f, 20.0f, 0.81286f, 50.0f, 0.81286f, 120.0f, 0.81286f);
        SetKeys8(D_004A62F0, 0.0f, 1.0f, 20.0f, 1.0f, 50.0f, 1.0f, 120.0f, 1.0f);
    }
}
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cBeing__cBeing);
#ifdef SKIP_ASM
#if RETAIL_VTABLES
/**
 * Destroys a cBeing: restores cBeing's vtable pointer, then frees the object when asked to.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cBeing__cBeing(cBeing* self, int flags)
{
    *(void***)self = cBeing_vtbl;
    if (flags & 1) {
        operator_delete(((int*)self));
    }
}
#else
/**
 * Destroys a cBeing: the interface has no state of its own.
 */
cBeing::~cBeing()
{
}
#endif /* RETAIL_VTABLES */
#endif


//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cBeing_getVelocity__FPv);
#ifdef SKIP_ASM
/**
 * Returns a cBeing's velocity: the base class has none, so this is the zero vector.
 *
 * cBeing's default for the virtual getVelocity; the rider classes override it.
 *
 * @return t4vect_Zero
 */
t4Vector* cBeing::getVelocity()
{
    return &t4vect_Zero;
}
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cBeing_isIntersecting__FPv);
#ifdef SKIP_ASM
/**
 * Tells whether the being intersects an instance: a plain cBeing never does.
 *
 * cBeing's default for the virtual isIntersecting. On Tour's version takes the tInstanceRecord to test as a second
 * argument; this body ignores it.
 *
 * @return 0
 */
bool cBeing::isIntersecting(tInstanceRecord*) const
{
    return false;
}
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cBeing_applyBoost__FPv);
#ifdef SKIP_ASM
/**
 * Applies no boost: cBeing's applyBoost has an empty body.
 */
void cBeing::applyBoost(const t4Vector&)
{
}
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cBeing_getPosition__FPv);
#ifdef SKIP_ASM
/**
 * Returns a cBeing's position: the base class has none, so this is the zero vector.
 *
 * cBeing's default for the virtual getPosition; the rider classes override it.
 *
 * @return t4vect_Zero
 */
t4Vector* cBeing::getPosition()
{
    return &t4vect_Zero;
}
#endif


//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cBeing_getTransform__FPv);
#ifdef SKIP_ASM
/**
 * Returns a cBeing's transform: the identity matrix for the base class.
 *
 * cBeing's default for the virtual getTransform. Derived classes that do not override it (several rider and effect
 * vtables) reuse this function.
 *
 * @return t4mat_Identity
 */
t4Matrix* cBeing::getTransform() const
{
    return &t4mat_Identity;
}
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cBeing_getAIIndex__FPv);
#ifdef SKIP_ASM
/**
 * Returns the being's AI index: 0 for a plain cBeing.
 *
 * cBeing's default for the virtual getAIIndex; riders return their slot in the race.
 *
 * @return 0
 */
int cBeing::getAIIndex() const
{
    return 0;
}
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cBeing_isHuman__FPv);
#ifdef SKIP_ASM
/**
 * Tells whether the being is a human-controlled rider: never, for a plain cBeing.
 *
 * @return 0
 */
bool cBeing::isHuman() const
{
    return false;
}
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cBeing_isComputer__FPv);
#ifdef SKIP_ASM
/**
 * Tells whether the being is a computer-controlled rider: never, for a plain cBeing.
 *
 * @return 0
 */
bool cBeing::isComputer() const
{
    return false;
}
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cBeing_transport__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: cBeing's transport has an empty body.
 */
void cBeing::transport(const t4Matrix&)
{
}
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cBeing_resetToPath__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: cBeing's resetToPath has an empty body.
 */
void cBeing::resetToPath()
{
}
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cBeing_initForMission__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: cBeing's initForMission has an empty body.
 */
void cBeing::initForMission(const t4Matrix&)
{
}
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cBeing_flagEventSpeedBoost__FPv);
#ifdef SKIP_ASM
/**
 * Ignores a speed-boost event: cBeing's flagEventSpeedBoost has an empty body.
 */
void cBeing::flagEventSpeedBoost(float)
{
}
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cBeing_flagEventTrickBoost__FPv);
#ifdef SKIP_ASM
/**
 * Ignores a trick-boost event: cBeing's flagEventTrickBoost has an empty body.
 */
void cBeing::flagEventTrickBoost(float)
{
}
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cBeing_flagEventTrickMultiplier__FPv);
#ifdef SKIP_ASM
/**
 * Ignores a trick-multiplier event: cBeing's flagEventTrickMultiplier has an empty body.
 */
void cBeing::flagEventTrickMultiplier(float)
{
}
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRiderState_cRiderState);
#ifdef SKIP_ASM
/**
 * Constructs the rider's base state: clears the 19 mSlewed channels, sets mGroundPolyId to -1 and fills the 64 words
 * of mVisitedIds with -1.
 *
 * Called first by cRider's constructor.
 */
cRiderState::cRiderState()
{
    mSlewed[0].target = 0.0f;
    mSlewed[0].cur = 0.0f;
    mSlewed[0].rate = 0.0f;
    mSlewed[1].target = 0.0f;
    mSlewed[1].cur = 0.0f;
    mSlewed[1].rate = 0.0f;
    mSlewed[2].target = 0.0f;
    mSlewed[2].cur = 0.0f;
    mSlewed[2].rate = 0.0f;
    mSlewed[3].target = 0.0f;
    mSlewed[3].cur = 0.0f;
    mSlewed[3].rate = 0.0f;
    mSlewed[4].target = 0.0f;
    mSlewed[4].cur = 0.0f;
    mSlewed[4].rate = 0.0f;
    mSlewed[5].target = 0.0f;
    mSlewed[5].cur = 0.0f;
    mSlewed[5].rate = 0.0f;
    mSlewed[6].target = 0.0f;
    mSlewed[6].cur = 0.0f;
    mSlewed[6].rate = 0.0f;
    mSlewed[7].target = 0.0f;
    mSlewed[7].cur = 0.0f;
    mSlewed[7].rate = 0.0f;
    mSlewed[8].target = 0.0f;
    mSlewed[8].cur = 0.0f;
    mSlewed[8].rate = 0.0f;
    mSlewed[9].target = 0.0f;
    mSlewed[9].cur = 0.0f;
    mSlewed[9].rate = 0.0f;
    mSlewed[10].target = 0.0f;
    mSlewed[10].cur = 0.0f;
    mSlewed[10].rate = 0.0f;
    mSlewed[11].target = 0.0f;
    mSlewed[11].cur = 0.0f;
    mSlewed[11].rate = 0.0f;
    mSlewed[12].target = 0.0f;
    mSlewed[12].cur = 0.0f;
    mSlewed[12].rate = 0.0f;
    mSlewed[13].target = 0.0f;
    mSlewed[13].cur = 0.0f;
    mSlewed[13].rate = 0.0f;
    mSlewed[14].target = 0.0f;
    mSlewed[14].cur = 0.0f;
    mSlewed[14].rate = 0.0f;
    mSlewed[15].target = 0.0f;
    mSlewed[15].cur = 0.0f;
    mSlewed[15].rate = 0.0f;
    mSlewed[16].target = 0.0f;
    mSlewed[16].cur = 0.0f;
    mSlewed[16].rate = 0.0f;
    mSlewed[17].target = 0.0f;
    mSlewed[17].cur = 0.0f;
    mSlewed[17].rate = 0.0f;
    mSlewed[18].target = 0.0f;
    mSlewed[18].cur = 0.0f;
    mSlewed[18].rate = 0.0f;
    mGroundPolyId = 0xFFFFFFFF;
    unsigned int* visited = mVisitedIds;
    for (int i = 63; i != -1; i--, visited++) {
        *visited = 0xFFFFFFFF;
    }
}
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_setLocal);
#ifdef SKIP_ASM
/**
 * Sets the rider's mIsLocal flag.
 *
 * @param isLocal  the new value
 */
void cRider::setLocal(bool isLocal)
{
    mIsLocal = isLocal;
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_isLocal);
#ifdef SKIP_ASM
/**
 * Returns the rider's mIsLocal flag.
 *
 * @return mIsLocal
 */
int cRider::isLocal()
{
    return (mIsLocal);
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_getVerticalJump);
#ifdef SKIP_ASM
/**
 * Returns the rider's float at +0x5A4 (declared as the int unk_5A4).
 *
 * @return the float at +0x5A4
 */
float cRider::getVerticalJump()
{
    return VerticalJump;
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_didPop);
#ifdef SKIP_ASM
/**
 * Returns the rider's word at +0x5A8 (unk_5A8).
 *
 * @return the word at +0x5A8
 */
int cRider::didPop()
{
    return (DidPop);
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_isRidingFlexRail);
#ifdef SKIP_ASM
/**
 * Returns whether the rider is sliding a flex rail (RidingFlexRail, set by cRailslideMotion_step).
 *
 * @return RidingFlexRail
 */
int cRider::isRidingFlexRail()
{
    return (RidingFlexRail);
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_getAudioBraking_0_to_1);
#ifdef SKIP_ASM
/**
 * Returns the rider's mAudioBraking.
 *
 * @return mAudioBraking
 */
float cRider::getAudioBraking_0_to_1() const
{
    return (mAudioBraking);
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_getAudioEdging_0_to_1);
#ifdef SKIP_ASM
/**
 * Returns the rider's mAudioEdging.
 *
 * @return mAudioEdging
 */
float cRider::getAudioEdging_0_to_1() const
{
    return (mAudioEdging);
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_getAudioPressure_0_to_1);
#ifdef SKIP_ASM
/**
 * Returns the rider's mAudioPressure.
 *
 * @return mAudioPressure
 */
float cRider::getAudioPressure_0_to_1() const
{
    return (mAudioPressure);
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_getAudioSpeed_0_to_1);
#ifdef SKIP_ASM
/**
 * Returns the rider's mAudioSpeed.
 *
 * @return mAudioSpeed
 */
float cRider::getAudioSpeed_0_to_1() const
{
    return (mAudioSpeed);
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_getBoundBox);
#ifdef SKIP_ASM
/**
 * Returns the address of the rider's bounding box, mBoundsMin / mBoundsMax (+0x400).
 *
 * @param rider  the cRider
 * @return rider + 0x400
 */
extern "C" int cRider_getBoundBox(int rider) {
    return rider + 0x400;
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_getSphereTree);
#ifdef SKIP_ASM
/**
 * Returns the rider's mSphereTree.
 *
 * @return mSphereTree
 */
cRiderSphereTree* cRider::getSphereTree()
{
    return mSphereTree;
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_getFront);
#ifdef SKIP_ASM
/**
 * Copies the rider's front vector (mMatrix row 1, +0x1B0) into @p outFront.
 *
 * @param outFront  receives the vector
 * @param rider  the cRider
 * @return @p outFront
 */
extern "C" t4Vector* cRider_getFront(t4Vector* outFront, cRider* rider)
{
    *outFront = rider->mMatrix.row[1];
    return outFront;
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_getSide);
#ifdef SKIP_ASM
/**
 * Copies the rider's side vector (mMatrix row 0, +0x1A0) into @p outSide.
 *
 * @param outSide  receives the vector
 * @param rider  the cRider
 * @return @p outSide
 */
extern "C" t4Vector* cRider_getSide(t4Vector* outSide, cRider* rider)
{
    *outSide = rider->mMatrix.row[0];
    return outSide;
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_getUp);
#ifdef SKIP_ASM
/**
 * Copies the rider's up vector (mMatrix row 2, +0x1C0) into @p outUp.
 *
 * @param outUp  receives the vector
 * @param rider  the cRider
 * @return @p outUp
 */
extern "C" t4Vector* cRider_getUp(t4Vector* outUp, cRider* rider)
{
    *outUp = rider->mMatrix.row[2];
    return outUp;
}
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_getPosition__FPv);
#ifdef SKIP_ASM
/**
 * Returns the address of the rider's mPosition (+0x110).
 *
 * @return &mPosition (+0x110)
 */
t4Vector* cRider::getPosition()
{
    return &mPosition;
}
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_getPositionPointer);
#ifdef SKIP_ASM
/**
 * Returns the address of the rider's mPosition (+0x110), like cRider_getPosition.
 *
 * @param rider  the cRider
 * @return rider + 0x110
 */
extern "C" int cRider_getPositionPointer(int rider) {
    return rider + 272;
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_getRotation);
#ifdef SKIP_ASM
/**
 * Copies the rider's mRotation quaternion (+0x120) into @p outRotation.
 *
 * @param outRotation  receives the quaternion
 * @param rider  the cRider
 * @return @p outRotation
 */
extern "C" t4Vector* cRider_getRotation(t4Vector* outRotation, cRider* rider)
{
    *outRotation = rider->mRotation;
    return outRotation;
}
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_getVelocity__FPv);
#ifdef SKIP_ASM
/**
 * Returns the rider's velocity vector.
 *
 * @return a pointer to mVelocity (+0x1E0)
 */
t4Vector* cRider::getVelocity()
{
    return &mVelocity;
}
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_setVelocity);
#ifdef SKIP_ASM
/**
 * Sets the rider's mVelocity (+0x1E0) from @p velocity.
 *
 * @param rider  the cRider
 * @param velocity  the new velocity
 */
void cRider::setVelocity(const t4Vector& velocity)
{
    mVelocity = velocity;
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_getRoot);
#ifdef SKIP_ASM
/**
 * Copies the rider's 4x4 matrix at +0x160 (0x40 bytes) into @p out.
 *
 * @param out  receives the matrix
 * @return @p out
 */
extern "C" void* cRider_getRoot(void* out, cRider* self)
{
    Mat4CopySetReorderVolatile(out, &self->RiderRoot);
    return out;
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_getGroundNormal);
#ifdef SKIP_ASM
/**
 * Copies the rider's mGroundNormal (+0x370) into @p outNormal.
 *
 * @param outNormal  receives the vector
 * @param rider  the cRider
 * @return @p outNormal
 */
extern "C" t4Vector* cRider_getGroundNormal(t4Vector* outNormal, cRider* rider)
{
    *outNormal = rider->mGroundNormal;
    return outNormal;
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_getHeading);
#ifdef SKIP_ASM
#include "bx/math3d.h"

static inline t4Vector getVec_0968(cRider* self) {
    return self->mMatrix.row[1];
}

static inline float atan2_0968(float y, float x) {
    float a;

    if (x == 0.0f) {
        if (y == 0.0f) {
            return y;
        }
        if (y >= 0.0f) {
            return 1.5707964f;
        }
        return -1.5707964f;
    }
    a = func_0031C228(y / x);
    if (x < 0.0f) {
        if (y > 0.0f) {
            a += 3.1415927f;
        } else {
            a -= 3.1415927f;
        }
    }
    return a;
}

/**
 * Returns the rider's heading: atan2(front.y, front.x) of mMatrix row 1, in radians.
 *
 * @return the angle in -pi..pi
 */
float cRider::getHeading()
{
    return atan2_0968(getVec_0968(this).y, getVec_0968(this).x);
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_getAnimModel);
#ifdef SKIP_ASM
/**
 * Returns the rider's mAnimModel.
 *
 * @return mAnimModel
 */
cAnimModel* cRider::getAnimModel()
{
    return mAnimModel;
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_getRiderAnim);
#ifdef SKIP_ASM
/**
 * Returns the rider's mRiderAnim.
 *
 * @return mRiderAnim
 */
cRiderAnim* cRider::getRiderAnim()
{
    return mRiderAnim;
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_getRiderHandler);
#ifdef SKIP_ASM
/**
 * Returns the rider's mRiderHandler.
 *
 * @return mRiderHandler
 */
cRiderHandler* cRider::getRiderHandler()
{
    return mRiderHandler;
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_getPatchRID);
#ifdef SKIP_ASM
/**
 * Returns the rider's mGroundPolyId (+0x430), the resource id of the ground patch under it.
 *
 * @return mGroundPolyId
 */
int cRider::getPatchRID()
{
    return ((int)mGroundPolyId);
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_getSectionID);
#ifdef SKIP_ASM
/**
 * Returns the rider's world section id (eBESectionID), the word at +0x434 (our header calls it mGroundMaterial).
 *
 * On Tour's cRider::getSectionID; cRider_isOnRaceCourse and cRider_isOnHalfPipeCourse test the same word.
 *
 * @return the section id
 */
int cRider::getSectionID()
{
    return (mGroundMaterial);
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_isOnRaceCourse);
#ifdef SKIP_ASM
/**
 * Returns whether the rider is on a race course: its section id (+0x434, cRider_getSectionID) is below 17
 * (kLOCATION_HUB_A, the first hub).
 *
 * On Tour's cRider::isOnRaceCourse.
 *
 * @return true when the section id is below 17
 */
bool cRider::isOnRaceCourse()
{
    return (mGroundMaterial) < 17;
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_isOnHalfPipeCourse);
#ifdef SKIP_ASM
/**
 * Returns whether the rider is on a half-pipe course: its section id (+0x434, cRider_getSectionID) is 11, 12 or 13
 * (kLOCATION_BHP1, kLOCATION_CHP2, kLOCATION_EHP3).
 *
 * On Tour's cRider::isOnHalfPipeCourse.
 *
 * @return true when the section id is 11, 12 or 13
 */
bool cRider::isOnHalfPipeCourse()
{
    return (unsigned int) (mGroundMaterial - 11) < 3U;
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_getPatchUV);
#ifdef SKIP_ASM
/**
 * Returns the address of the rider's ground patch UV pair (+0xAAC, PatchUV).
 *
 * @param rider  the cRider
 * @return rider + 0xAAC
 */
extern "C" int cRider_getPatchUV(int rider) {
    return rider + 2732;
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_getPathPos);
#ifdef SKIP_ASM
/**
 * Returns the address of the rider's vector at +0x490.
 *
 * @param rider  the cRider
 * @return rider + 0x490
 */
extern "C" int cRider_getPathPos(int rider) {
    return rider + 1168;
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_getIntersectPos);
#ifdef SKIP_ASM
/**
 * Returns the address of the rider's vector at +0x4A0.
 *
 * @param rider  the cRider
 * @return rider + 0x4A0
 */
extern "C" int cRider_getIntersectPos(int rider) {
    return rider + 1184;
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_getTrackPath);
#ifdef SKIP_ASM
/**
 * Returns the rider's track path pointer (+0xAB4).
 *
 * @return the word at +0xAB4
 */
cTrackPath* cRider::getTrackPath()
{
    return TrackPath;
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_setTrackPath);
#ifdef SKIP_ASM
/**
 * Sets the rider's track path pointer (+0xAB4).
 *
 * @param value  the new path
 */
void cRider::setTrackPath(cTrackPath* value)
{
    TrackPath = value;
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_getAIPath);
#ifdef SKIP_ASM
/**
 * Returns the rider's AI path pointer (+0xAB8).
 *
 * @return the word at +0xAB8
 */
cAIPath* cRider::getAIPath()
{
    return AIPath;
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_setAIPath);
#ifdef SKIP_ASM
/**
 * Sets the rider's AI path pointer (+0xAB8).
 *
 * @param value  the new path
 */
void cRider::setAIPath(cAIPath* value)
{
    AIPath = value;
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_setTotalPathDistance);
#ifdef SKIP_ASM
/**
 * Sets the rider's total path distance (+0x4D8), the float cRider_getTotalPathDistance returns.
 *
 * @param fparg0  the distance
 */
void cRider::setTotalPathDistance(float fparg0)
{
    TotalPathDistance = fparg0;
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_setPreviousRanking);
#ifdef SKIP_ASM
/**
 * Sets the rider's previous ranking (+0xE8).
 *
 * @param value  the ranking
 */
void cRider::setPreviousRanking(int value)
{
    PrevRanking = value;
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_getPreviousRanking);
#ifdef SKIP_ASM
/**
 * Returns the rider's previous ranking (+0xE8).
 *
 * @return the word at +0xE8
 */
int cRider::getPreviousRanking()
{
    return (PrevRanking);
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_setRaceUnfinished);
#ifdef SKIP_ASM
/**
 * Marks the rider as still racing: mFinishTime = -1.
 *
 */
void cRider::setRaceUnfinished()
{
    mFinishTime = -1.0f;
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_setFinishedRace);
#ifdef SKIP_ASM
/**
 * Marks the rider as past the finish line: a negative mFinishTime becomes 0 (counting starts).
 *
 */
void cRider::setFinishedRace()
{
    if (mFinishTime < 0.0f) {
        mFinishTime = 0.0f;
    }
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_isPastFinishLine);
#ifdef SKIP_ASM
/**
 * Returns whether the rider has crossed the finish line (mFinishTime >= 0).
 *
 * @return 1 when mFinishTime >= 0, else 0
 */
int cRider::isPastFinishLine()
{
    int var_2;

    var_2 = 1;
    if (!(mFinishTime >= 0.0f)) {
        var_2 = 0;
    }
    return var_2;
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_isFinishedRace);
#ifdef SKIP_ASM
/**
 * Returns whether the rider finished at least 10 seconds ago (mFinishTime >= 10).
 *
 * @return 1 when mFinishTime >= 10, else 0
 */
int cRider::isFinishedRace()
{
    int var_2;

    var_2 = 1;
    if (!(mFinishTime >= 10.0f)) {
        var_2 = 0;
    }
    return var_2;
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_setStartTick);
#ifdef SKIP_ASM
/**
 * Sets the rider's mStartTick.
 *
 * @param startTick  the tick
 */
void cRider::setStartTick(int startTick)
{
    mStartTick = startTick;
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_getStartTick);
#ifdef SKIP_ASM
/**
 * Returns the rider's mStartTick.
 *
 * @return mStartTick
 */
int cRider::getStartTick()
{
    return (mStartTick);
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_setFinishTick);
#ifdef SKIP_ASM
/**
 * Sets the rider's mFinishTick.
 *
 * @param finishTick  the tick
 */
void cRider::setFinishTick(int finishTick)
{
    mFinishTick = finishTick;
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_getFinishTick);
#ifdef SKIP_ASM
/**
 * Returns the rider's mFinishTick.
 *
 * @return mFinishTick
 */
int cRider::getFinishTick()
{
    return (mFinishTick);
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_setPenaltyTicks);
#ifdef SKIP_ASM
/**
 * Sets the rider's mPenaltyTicks.
 *
 * @param penaltyTicks  the penalty
 */
void cRider::setPenaltyTicks(int penaltyTicks)
{
    mPenaltyTicks = penaltyTicks;
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_getPenaltyTicks);
#ifdef SKIP_ASM
/**
 * Returns the rider's mPenaltyTicks.
 *
 * @return mPenaltyTicks
 */
int cRider::getPenaltyTicks()
{
    return (mPenaltyTicks);
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_setDidNotFinish);
#ifdef SKIP_ASM
/**
 * Sets the rider's mDidNotFinish flag.
 *
 * @param didNotFinish  the new value
 */
void cRider::setDidNotFinish(bool didNotFinish)
{
    mDidNotFinish = didNotFinish;
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_getDidNotFinish);
#ifdef SKIP_ASM
/**
 * Returns the rider's mDidNotFinish flag.
 *
 * @return mDidNotFinish
 */
int cRider::getDidNotFinish()
{
    return (mDidNotFinish);
}
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_getAIIndex__FPv);
#ifdef SKIP_ASM
/**
 * Returns the rider's AI index, which is also its character and stat lookup index.
 *
 * @return mAIIndex (cRider offset 0x86C)
 */
int cRider::getAIIndex() const
{
    return mAIIndex;
}
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_setAIIndex);
#ifdef SKIP_ASM
/**
 * Sets the rider's mAIIndex.
 *
 * @param aiIndex  the index
 */
void cRider::setAIIndex(int aiIndex)
{
    mAIIndex = aiIndex;
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_getViewIndex);
#ifdef SKIP_ASM
/**
 * Returns the rider's mViewIndex.
 *
 * @return mViewIndex
 */
int cRider::getViewIndex() const
{
    return (mViewIndex);
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_setViewIndex);
#ifdef SKIP_ASM
/**
 * Sets the rider's mViewIndex.
 *
 * @param viewIndex  the index
 */
void cRider::setViewIndex(int viewIndex)
{
    mViewIndex = viewIndex;
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_setHuman);
#ifdef SKIP_ASM
/**
 * Marks the rider as human: mIsHuman = true.
 *
 */
void cRider::setHuman()
{
    mIsHuman = true;
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_setActor);
#ifdef SKIP_ASM
/**
 * Marks the rider as an actor: mIsActor = 1.
 *
 */
void cRider::setActor()
{
    mIsActor = 1;
}
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_isHuman__FPv);
#ifdef SKIP_ASM
/**
 * Tells whether the rider is controlled by a human player.
 *
 * @return mIsHuman (cRider offset 0x874): true for a human rider, false for a computer one
 */
bool cRider::isHuman() const
{
    return mIsHuman;
}
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_isComputer);
#ifdef SKIP_ASM
/**
 * Whether this rider is driven by the computer rather than a player.
 *
 * @return true for an AI rider, false for a human one (the inverse of mIsHuman)
 */
bool cRider::isComputer() const
{
    return !mIsHuman;
}
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_isActor);
#ifdef SKIP_ASM
/**
 * Returns the rider's mIsActor flag.
 *
 * @return mIsActor
 */
int cRider::isActor() const
{
    return (mIsActor);
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_isLocalHuman);
#ifdef SKIP_ASM
/**
 * Returns whether the rider is a local human: mIsHuman and mIsLocal both set.
 *
 * @return 1 for a local human, else 0
 */
int cRider::isLocalHuman() const
{
    int var_3;

    var_3 = 0;
    if (mIsHuman != 0) {
        var_3 = mIsLocal != 0;
    }
    return var_3;
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_getRenderFlag);
#ifdef SKIP_ASM
/**
 * Returns the rider's mRenderFlag.
 *
 * @return mRenderFlag
 */
int cRider::getRenderFlag() const
{
    return (mRenderFlag);
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_setRenderFlag);
#ifdef SKIP_ASM
/**
 * Sets the rider's mRenderFlag and resets mSafeRenderTick to -1.
 *
 * @param renderFlag  the new value
 */
void cRider::setRenderFlag(bool renderFlag)
{
    mRenderFlag = renderFlag;
    mSafeRenderTick = -1;
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_getSafeRenderTick);
#ifdef SKIP_ASM
/**
 * Returns the rider's mSafeRenderTick.
 *
 * @return mSafeRenderTick
 */
int cRider::getSafeRenderTick() const
{
    return (mSafeRenderTick);
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_setSafeRenderTick);
#ifdef SKIP_ASM
/**
 * Sets the rider's mSafeRenderTick.
 *
 * @param safeRenderTick  the tick
 */
void cRider::setSafeRenderTick(int safeRenderTick)
{
    mSafeRenderTick = safeRenderTick;
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_isInTunnel);
#ifdef SKIP_ASM
/**
 * Returns whether the rider is in a tunnel (InTunnel, which cRider_updateSplit1 clears each frame).
 *
 * @return InTunnel
 */
int cRider::isInTunnel()
{
    return (InTunnel);
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_setInTunnel);
#ifdef SKIP_ASM
/**
 * Sets whether the rider is in a tunnel (InTunnel).
 *
 * @param value  nonzero when in a tunnel
 */
void cRider::setInTunnel(bool value)
{
    InTunnel = value;
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_getMetrix);
#ifdef SKIP_ASM
/**
 * Returns the rider's mMetrix.
 *
 * @return mMetrix
 */
cRiderMetrix* cRider::getMetrix()
{
    return mMetrix;
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_getAirPredictor);
#ifdef SKIP_ASM
/**
 * Returns the rider's mAirPredictor.
 *
 * @return mAirPredictor
 */
cAirPredictor* cRider::getAirPredictor()
{
    return mAirPredictor;
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_GetWipeoutSlideHandle);
#ifdef SKIP_ASM
/**
 * Returns the rider's mWipeoutSlideHandle.
 *
 * @return mWipeoutSlideHandle
 */
int cRider::GetWipeoutSlideHandle()
{
    return (mWipeoutSlideHandle);
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_SetWipeoutSlideHandle);
#ifdef SKIP_ASM
/**
 * Sets the rider's mWipeoutSlideHandle.
 *
 * @param slideHandle  the sound handle
 */
void cRider::SetWipeoutSlideHandle(int slideHandle)
{
    mWipeoutSlideHandle = slideHandle;
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_GetWipeoutTumbleHandle);
#ifdef SKIP_ASM
/**
 * Returns the rider's mWipeoutTumbleHandle.
 *
 * @return mWipeoutTumbleHandle
 */
int cRider::GetWipeoutTumbleHandle()
{
    return (mWipeoutTumbleHandle);
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_SetWipeoutTumbleHandle);
#ifdef SKIP_ASM
/**
 * Sets the rider's mWipeoutTumbleHandle.
 *
 * @param tumbleHandle  the sound handle
 */
void cRider::SetWipeoutTumbleHandle(int tumbleHandle)
{
    mWipeoutTumbleHandle = tumbleHandle;
}
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_vibrationReset__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: the cRider base version of virtual slot 16 (kRiderVt_vibrationReset).
 */
void cRider::vibrationReset()
{
}
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_vibrationBump__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: the cRider base version of virtual slot 17 (kRiderVt_vibrationBump).
 */
void cRider::vibrationBump(float)
{
}
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_vibrationRumble__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: the cRider base version of virtual slot 18 (kRiderVt_vibrationRumble).
 */
void cRider::vibrationRumble(float)
{
}
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_vibrationUpdate__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: the cRider base version of virtual slot 19 (kRiderVt_vibrationUpdate).
 */
void cRider::vibrationUpdate()
{
}
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_GetRiderLOD);
#ifdef SKIP_ASM
/**
 * Returns the rider's mLOD (0-2).
 *
 * @return mLOD
 */
int cRider::GetRiderLOD()
{
    return (mLOD);
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_getFocusBox);
#ifdef SKIP_ASM
/**
 * Returns the rider's mFocusBox.
 *
 * @return mFocusBox
 */
void* cRider::getFocusBox()
{
    return mFocusBox;
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_getShadow);
#ifdef SKIP_ASM
/**
 * Returns the rider's mShadow.
 *
 * @return mShadow
 */
void* cRider::getShadow() const
{
    return mShadow;
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_getSmoothedHeading);
#ifdef SKIP_ASM
/**
 * Returns the rider's mSmoothedHeading (+0x5B4).
 *
 * @return mSmoothedHeading
 */
float cRider::getSmoothedHeading()
{
    return (mSmoothedHeading);
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_DoForceBoardVisualFXForNIS);
#ifdef SKIP_ASM
/**
 * Returns whether the rider is in an NIS with unk_AD0 clear and unk_AFC set.
 *
 * @return 1 when mIsInNIS and unk_AFC are set and unk_AD0 is 0, else 0
 */
int cRider::DoForceBoardVisualFXForNIS()
{
    int var_3;

    var_3 = 0;
    if ((mIsInNIS != 0) && (mHiddenNIS == 0)) {
        var_3 = mNISShowBoardVisualFX != 0;
    }
    return var_3;
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_IsOnGroundInNIS);
#ifdef SKIP_ASM
/**
 * Returns the rider's word at +0xB00 (unk_B00), which cRider_SetNISGroundVectors sets to 1.
 *
 * @return unk_B00
 */
int cRider::IsOnGroundInNIS()
{
    return (mOnGroundNIS);
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_IsInNIS);
#ifdef SKIP_ASM
/**
 * Returns the rider's mIsInNIS flag.
 *
 * @return mIsInNIS
 */
int cRider::IsInNIS()
{
    return (mIsInNIS);
}
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_GetAttachedRider__FPv);
#ifdef SKIP_ASM
/**
 * Returns the rider itself: the rider its cScriptObjRider base is attached to (that base's slot 6).
 *
 * @return this rider
 */
cRider* cRider::GetAttachedRider()
{
    return this;
}
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_IsRiderOnScreen);
#ifdef SKIP_ASM
/**
 * Returns the rider's mIsOnScreen.
 *
 * @return mIsOnScreen
 */
int cRider::IsRiderOnScreen()
{
    return (mIsOnScreen);
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_setBoostMode);
#ifdef SKIP_ASM
/**
 * Sets the rider's mBoostMode and re-initialises the boost (cRider_initBoost).
 *
 * @param boostMode  the mode, 0-3
 */
void cRider::setBoostMode(eBoostMode boostMode)
{
    mBoostMode = boostMode;
    initBoost();
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_setWipeoutRecoveryMode);
#ifdef SKIP_ASM
/**
 * Sets the rider's word at +0xB20 (unk_B20, 1 after construction).
 *
 * @param value  the new value
 */
void cRider::setWipeoutRecoveryMode(eWipeoutRecoveryMode value)
{
    mWipeoutRecoveryMode = value;
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_setInitialBoost);
#ifdef SKIP_ASM
/**
 * Sets the rider's mBoostMeterStart (+0xB24).
 *
 * @param fparg0  the starting boost
 */
void cRider::setInitialBoost(float fparg0)
{
    mBoostMeterStart = fparg0;
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_setBoostPowerSource);
#ifdef SKIP_ASM
/**
 * Sets the rider's mBoostSourceMask (+0xB28).
 *
 * @param sourceMask  the boost source flags
 */
void cRider::setBoostPowerSource(int sourceMask)
{
    mBoostSourceMask = sourceMask;
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_setLaunchDelaySecs);
#ifdef SKIP_ASM
/**
 * Sets the rider's mStartHandicap (+0xB30).
 *
 * @param handicap  the new value
 */
void cRider::setLaunchDelaySecs(int handicap)
{
    mStartHandicap = handicap;
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_setForcedAttribLevel);
#ifdef SKIP_ASM
/**
 * Sets the rider's mStatsIndex (+0xB34).
 *
 * @param statsIndex  the stat column
 */
void cRider::setForcedAttribLevel(int statsIndex)
{
    mStatsIndex = statsIndex;
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_setNaturalAirMode);
#ifdef SKIP_ASM
/**
 * Sets the rider's natural-air mode, the word at +0x308 (1 after construction) that cRider_getNaturalAirMode returns.
 *
 * On Tour's cRider::setNaturalAirMode.
 *
 * @param value  the new mode, stored in mAllowNaturalAir
 */
void cRider::setNaturalAirMode(int value)
{
    mAllowNaturalAir = value;
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_getBoostMode);
#ifdef SKIP_ASM
/**
 * Returns the rider's mBoostMode.
 *
 * @return mBoostMode
 */
int cRider::getBoostMode()
{
    return (mBoostMode);
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_getWipeoutRecoveryMode);
#ifdef SKIP_ASM
/**
 * Returns the rider's word at +0xB20 (unk_B20).
 *
 * @return unk_B20
 */
int cRider::getWipeoutRecoveryMode()
{
    return (mWipeoutRecoveryMode);
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_isUberGrabAllowed);
#ifdef SKIP_ASM
/**
 * Returns bit 0 of the rider's mUberFlags.
 *
 * @return mUberFlags & 1
 */
int cRider::isUberGrabAllowed()
{
    return (mUberFlags) & 1;
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_isUberRailAllowed);
#ifdef SKIP_ASM
/**
 * Returns bit 1 of the rider's mUberFlags.
 *
 * @return (mUberFlags >> 1) & 1
 */
int cRider::isUberRailAllowed()
{
    return ((int) (mUberFlags) >> 1) & 1;
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_getLaunchDelaySecs);
#ifdef SKIP_ASM
/**
 * Returns the rider's mStartHandicap (+0xB30).
 *
 * @return mStartHandicap
 */
int cRider::getLaunchDelaySecs()
{
    return (mStartHandicap);
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRider_getNaturalAirMode);
#ifdef SKIP_ASM
/**
 * Returns the rider's natural-air mode, the word at +0x308 that cRider_setNaturalAirMode stores.
 *
 * On Tour's cRider::getNaturalAirMode.
 *
 * @return mAllowNaturalAir
 */
int cRider::getNaturalAirMode()
{
    return (mAllowNaturalAir);
}
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cGroundMotion__cGroundMotion);
#ifdef SKIP_ASM
#if RETAIL_VTABLES
// From peak3project's fork (github.com/peak3project/ssx3).
#include "ai/control/handplantcontrol_classes.h"

/**
 * Destroys a cGroundMotion part; the source body is empty, so all the work is compiler-generated.
 *
 * The generated code points the cRider's vtables back at cGroundMotion's (cGroundMotion_cScriptObject_vtbl at +0x6E8, cGroundMotion_cRider_vtbl at
 * +0x6C0, the shared cRider_cScriptObjRider_vtbl at +0x6D0; stack copies with adjusted this-deltas when the flags are 0),
 * destroys the virtual cRider base with _$_6cRider() when bit 1 of the destructor flags is set, and frees
 * the object when bit 0 is set.
 */
cVbDtor00140D80::~cVbDtor00140D80()
{
}

// PORT: the compiler names this dtor _$_15cVbDtor00140D80; expose it under the address-derived name.
__asm__(".globl cGroundMotion__cGroundMotion\n.type cGroundMotion__cGroundMotion,@function\ncGroundMotion__cGroundMotion = _$_15cVbDtor00140D80\n.size cGroundMotion__cGroundMotion,0x15C\n");

// PORT: cRiderVb_hpc's dtor is cRider's (_$_6cRider).
__asm__("_$_12cRiderVb_hpc = _$_6cRider\n");

// PORT: cRiderVbB0_hpc's vtable is not emitted here (key function b01 elsewhere): retail cRider_cScriptObjRider_vtbl.
RETAIL_VTABLE_ALIAS("_vt$14cRiderVbB0_hpc", "cRider_cScriptObjRider_vtbl")

// PORT: the retail names of the vtables and dtors g++ references here.
__asm__("_vt$15cVbDtor00140D80$13cRiderVbC_hpc = cGroundMotion_cScriptObject_vtbl\n"
        "_vt$15cVbDtor00140D80$12cRiderVb_hpc = cGroundMotion_cRider_vtbl\n");
#else
/**
 * Destroys a cGroundMotion part; the source body is empty, so all the work is compiler-generated.
 *
 * The virtual cRider base is destroyed by the complete-object destructor. The PS2 build compiles this
 * destructor from the view above (cVbDtor00140D80).
 */
cGroundMotion::~cGroundMotion()
{
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cAirMotion__cAirMotion);
#ifdef SKIP_ASM
#if RETAIL_VTABLES
// From peak3project's fork (github.com/peak3project/ssx3).
#include "ai/control/handplantcontrol_classes.h"

/**
 * Destroys a cAirMotion part; the source body is empty, so all the work is compiler-generated.
 *
 * The generated code points the cRider's vtables back at cAirMotion's (cAirMotion_cScriptObject_vtbl at +0x6E8, cAirMotion_cRider_vtbl at
 * +0x6C0, the shared cRider_cScriptObjRider_vtbl at +0x6D0; stack copies with adjusted this-deltas when the flags are 0),
 * destroys the virtual cRider base with _$_6cRider() when bit 1 of the destructor flags is set, and frees
 * the object when bit 0 is set.
 */
cVbDtor00140EE0::~cVbDtor00140EE0()
{
}

// PORT: the compiler names this dtor _$_15cVbDtor00140EE0; expose it under the address-derived name.
__asm__(".globl cAirMotion__cAirMotion\n.type cAirMotion__cAirMotion,@function\ncAirMotion__cAirMotion = _$_15cVbDtor00140EE0\n.size cAirMotion__cAirMotion,0x15C\n");

// PORT: the retail names of the vtables and dtors g++ references here.
__asm__("_vt$15cVbDtor00140EE0$13cRiderVbC_hpc = cAirMotion_cScriptObject_vtbl\n"
        "_vt$14cRiderVbB0_hpc = cRider_cScriptObjRider_vtbl\n"
        "_vt$15cVbDtor00140EE0$12cRiderVb_hpc = cAirMotion_cRider_vtbl\n"
        "_$_12cRiderVb_hpc = _$_6cRider\n");
#else
/**
 * Destroys a cAirMotion part; the source body is empty, so all the work is compiler-generated.
 *
 * The virtual cRider base is destroyed by the complete-object destructor. The PS2 build compiles this
 * destructor from the view above (cVbDtor00140EE0).
 */
cAirMotion::~cAirMotion()
{
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRailslideMotion__cRailslideMotion);
#ifdef SKIP_ASM
#if RETAIL_VTABLES
// From peak3project's fork (github.com/peak3project/ssx3).
#include "ai/control/handplantcontrol_classes.h"

/**
 * Destroys a cRailslideMotion part; the source body is empty, so all the work is compiler-generated.
 *
 * The generated code points the cRider's vtables back at cRailslideMotion's (cRailslideMotion_cScriptObject_vtbl at +0x6E8, cRailslideMotion_cRider_vtbl
 * at +0x6C0, the shared cRider_cScriptObjRider_vtbl at +0x6D0; stack copies with adjusted this-deltas when the flags are 0),
 * destroys the virtual cRider base with _$_6cRider() when bit 1 of the destructor flags is set, and frees
 * the object when bit 0 is set.
 */
cVbDtor00141040::~cVbDtor00141040()
{
}

// PORT: the compiler names this dtor _$_15cVbDtor00141040; expose it under the address-derived name.
__asm__(".globl cRailslideMotion__cRailslideMotion\n.type cRailslideMotion__cRailslideMotion,@function\ncRailslideMotion__cRailslideMotion = _$_15cVbDtor00141040\n.size cRailslideMotion__cRailslideMotion,0x15C\n");

// PORT: the retail names of the vtables and dtors g++ references here.
__asm__("_vt$15cVbDtor00141040$13cRiderVbC_hpc = cRailslideMotion_cScriptObject_vtbl\n"
        "_vt$14cRiderVbB0_hpc = cRider_cScriptObjRider_vtbl\n"
        "_vt$15cVbDtor00141040$12cRiderVb_hpc = cRailslideMotion_cRider_vtbl\n"
        "_$_12cRiderVb_hpc = _$_6cRider\n");
#else
/**
 * Destroys a cRailslideMotion part; the source body is empty, so all the work is compiler-generated.
 *
 * The virtual cRider base is destroyed by the complete-object destructor. The PS2 build compiles this
 * destructor from the view above (cVbDtor00141040).
 */
cRailslideMotion::~cRailslideMotion()
{
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cWipeoutMotion_getBoardSphereTree);
#ifdef SKIP_ASM
/**
 * Returns the wipeout motion's BoardSphereTree.
 *
 * @return BoardSphereTree
 */
cRiderSphereTree* cWipeoutMotion::getBoardSphereTree()
{
    return BoardSphereTree;
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cWipeoutMotion_getBoardBoundBox);
#ifdef SKIP_ASM
/**
 * Returns the address of the wipeout motion's BoardIntersectBox (+0x50).
 *
 * @param wipeoutMotion  the cWipeoutMotion
 * @return wipeoutMotion + 0x50
 */
extern "C" int cWipeoutMotion_getBoardBoundBox(int wipeoutMotion) {
    return wipeoutMotion + 80;
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cWipeoutMotion_getWipeoutMotionState);
#ifdef SKIP_ASM
/**
 * Returns the wipeout motion's sub-state, WipeoutMotionState (its first word).
 *
 * @return the eWMotionState value: WMS_Ground (0) or WMS_Air (1)
 */
int cWipeoutMotion::getWipeoutMotionState()
{
    return WipeoutMotionState;
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cWipeoutMotion_getRiderAngVel);
#ifdef SKIP_ASM
/**
 * Returns the wipeout motion's RiderAngVelocity vector (+0x30).
 *
 * @return RiderAngVelocity (On Tour returns a const t4Vector&)
 */
const t4Vector& cWipeoutMotion::getRiderAngVel()
{
    return RiderAngVelocity;
}
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cStaticMotion__cStaticMotion);
#ifdef SKIP_ASM
#if RETAIL_VTABLES
// From peak3project's fork (github.com/peak3project/ssx3).
#include "ai/control/handplantcontrol_classes.h"

/**
 * Destroys a cStaticMotion part; the source body is empty, so all the work is compiler-generated.
 *
 * The generated code points the cRider's vtables back at cStaticMotion's (cStaticMotion_cScriptObject_vtbl at +0x6E8, cStaticMotion_cRider_vtbl at
 * +0x6C0, the shared cRider_cScriptObjRider_vtbl at +0x6D0; stack copies with adjusted this-deltas when the flags are 0),
 * destroys the virtual cRider base with _$_6cRider() when bit 1 of the destructor flags is set, and frees
 * the object when bit 0 is set.
 */
cHandPlant11C0::~cHandPlant11C0()
{
}

// PORT: the compiler names this dtor _$_14cHandPlant11C0; expose it under the address-derived name.
__asm__(".globl cStaticMotion__cStaticMotion\n.type cStaticMotion__cStaticMotion,@function\ncStaticMotion__cStaticMotion = _$_14cHandPlant11C0\n.size cStaticMotion__cStaticMotion,0x15C\n");

// PORT: the retail names of the vtables and dtors g++ references here.
__asm__("_vt$14cHandPlant11C0$13cRiderVbC_hpc = cStaticMotion_cScriptObject_vtbl\n"
        "_vt$14cRiderVbB0_hpc = cRider_cScriptObjRider_vtbl\n"
        "_vt$14cHandPlant11C0$12cRiderVb_hpc = cStaticMotion_cRider_vtbl\n"
        "_$_12cRiderVb_hpc = _$_6cRider\n");
#else
/**
 * Destroys a cStaticMotion part; the source body is empty, so all the work is compiler-generated.
 *
 * The virtual cRider base is destroyed by the complete-object destructor. The PS2 build compiles this
 * destructor from the view above (cHandPlant11C0).
 */
cStaticMotion::~cStaticMotion()
{
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cHandplantMotion__cHandplantMotion);
#ifdef SKIP_ASM
#if RETAIL_VTABLES
// From peak3project's fork (github.com/peak3project/ssx3).
#include "ai/control/handplantcontrol_classes.h"

/**
 * Destroys a cHandplantMotion part; the source body is empty, so all the work is compiler-generated.
 *
 * The generated code points the cRider's vtables back at cHandplantMotion's (cHandplantMotion_cScriptObject_vtbl at +0x6E8, cHandplantMotion_cRider_vtbl
 * at +0x6C0, the shared cRider_cScriptObjRider_vtbl at +0x6D0; stack copies with adjusted this-deltas when the flags are 0),
 * destroys the virtual cRider base with _$_6cRider() when bit 1 of the destructor flags is set, and frees
 * the object when bit 0 is set.
 */
cVbDtor00141320::~cVbDtor00141320()
{
}

// PORT: the compiler names this dtor _$_15cVbDtor00141320; expose it under the address-derived name.
__asm__(".globl cHandplantMotion__cHandplantMotion\n.type cHandplantMotion__cHandplantMotion,@function\ncHandplantMotion__cHandplantMotion = _$_15cVbDtor00141320\n.size cHandplantMotion__cHandplantMotion,0x15C\n");

// PORT: the retail names of the vtables and dtors g++ references here.
__asm__("_vt$15cVbDtor00141320$13cRiderVbC_hpc = cHandplantMotion_cScriptObject_vtbl\n"
        "_vt$14cRiderVbB0_hpc = cRider_cScriptObjRider_vtbl\n"
        "_vt$15cVbDtor00141320$12cRiderVb_hpc = cHandplantMotion_cRider_vtbl\n"
        "_$_12cRiderVb_hpc = _$_6cRider\n");
#else
/**
 * Destroys a cHandplantMotion part; the source body is empty, so all the work is compiler-generated.
 *
 * The virtual cRider base is destroyed by the complete-object destructor. The PS2 build compiles this
 * destructor from the view above (cVbDtor00141320).
 */
cHandplantMotion::~cHandplantMotion()
{
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cHandplantMotion_cHandplantMotion);
#ifdef SKIP_ASM
/**
 * Constructs the handplant-motion part; no state member is initialised here.
 *
 * In a complete object the cRider virtual base (at +0xB0) is built first.
 */
cHandplantMotion::cHandplantMotion()
{
}
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cCruiseControl__cCruiseControl);
#ifdef SKIP_ASM
#if RETAIL_VTABLES
// From peak3project's fork (github.com/peak3project/ssx3).
#include "ai/control/handplantcontrol_classes.h"

/**
 * Destroys a cCruiseControl part; the source body is empty, so all the work is compiler-generated.
 *
 * The generated code points the cRider's vtables back at cCruiseControl's (cCruiseControl_cScriptObject_vtbl at +0x6E8, cCruiseControl_cRider_vtbl
 * at +0x6C0, the shared cRider_cScriptObjRider_vtbl at +0x6D0; stack copies with adjusted this-deltas when the flags are 0),
 * destroys the virtual cRider base with _$_6cRider() when bit 1 of the destructor flags is set, and frees
 * the object when bit 0 is set.
 */
cVbDtor001415C8::~cVbDtor001415C8()
{
}

// PORT: the compiler names this dtor _$_15cVbDtor001415C8; expose it under the address-derived name.
__asm__(".globl cCruiseControl__cCruiseControl\n.type cCruiseControl__cCruiseControl,@function\ncCruiseControl__cCruiseControl = _$_15cVbDtor001415C8\n.size cCruiseControl__cCruiseControl,0x15C\n");

// PORT: the retail names of the vtables and dtors g++ references here.
__asm__("_vt$15cVbDtor001415C8$13cRiderVbC_hpc = cCruiseControl_cScriptObject_vtbl\n"
        "_vt$14cRiderVbB0_hpc = cRider_cScriptObjRider_vtbl\n"
        "_vt$15cVbDtor001415C8$12cRiderVb_hpc = cCruiseControl_cRider_vtbl\n"
        "_$_12cRiderVb_hpc = _$_6cRider\n");
#else
/**
 * Destroys a cCruiseControl part; the source body is empty, so all the work is compiler-generated.
 *
 * The virtual cRider base is destroyed by the complete-object destructor. The PS2 build compiles this
 * destructor from the view above (cVbDtor001415C8).
 */
cCruiseControl::~cCruiseControl()
{
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cBoardPressControl__cBoardPressControl);
#ifdef SKIP_ASM
#if RETAIL_VTABLES
// From peak3project's fork (github.com/peak3project/ssx3).
#include "ai/control/handplantcontrol_classes.h"

/**
 * Destroys a cBoardPressControl part; the source body is empty, so all the work is compiler-generated.
 *
 * The generated code points the cRider's vtables back at cBoardPressControl's (cBoardPressControl_cScriptObject_vtbl at +0x6E8,
 * cBoardPressControl_cRider_vtbl at +0x6C0, the shared cRider_cScriptObjRider_vtbl at +0x6D0; stack copies with adjusted this-deltas when the
 * flags are 0), destroys the virtual cRider base with _$_6cRider() when bit 1 of the destructor flags is
 * set, and frees the object when bit 0 is set.
 */
cVbDtor00141728::~cVbDtor00141728()
{
}

// PORT: the compiler names this dtor _$_15cVbDtor00141728; expose it under the address-derived name.
__asm__(".globl cBoardPressControl__cBoardPressControl\n.type cBoardPressControl__cBoardPressControl,@function\ncBoardPressControl__cBoardPressControl = _$_15cVbDtor00141728\n.size cBoardPressControl__cBoardPressControl,0x15C\n");

// PORT: the retail names of the vtables and dtors g++ references here.
__asm__("_vt$15cVbDtor00141728$13cRiderVbC_hpc = cBoardPressControl_cScriptObject_vtbl\n"
        "_vt$14cRiderVbB0_hpc = cRider_cScriptObjRider_vtbl\n"
        "_vt$15cVbDtor00141728$12cRiderVb_hpc = cBoardPressControl_cRider_vtbl\n"
        "_$_12cRiderVb_hpc = _$_6cRider\n");
#else
/**
 * Destroys a cBoardPressControl part; the source body is empty, so all the work is compiler-generated.
 *
 * The virtual cRider base is destroyed by the complete-object destructor. The PS2 build compiles this
 * destructor from the view above (cVbDtor00141728).
 */
cBoardPressControl::~cBoardPressControl()
{
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cPrewindControl__cPrewindControl);
#ifdef SKIP_ASM
#if RETAIL_VTABLES
// From peak3project's fork (github.com/peak3project/ssx3).
#include "ai/control/handplantcontrol_classes.h"

/**
 * Destroys a cPrewindControl part; the source body is empty, so all the work is compiler-generated.
 *
 * The generated code points the cRider's vtables back at cPrewindControl's (cPrewindControl_cScriptObject_vtbl at +0x6E8, cPrewindControl_cRider_vtbl
 * at +0x6C0, the shared cRider_cScriptObjRider_vtbl at +0x6D0; stack copies with adjusted this-deltas when the flags are 0),
 * destroys the virtual cRider base with _$_6cRider() when bit 1 of the destructor flags is set, and frees
 * the object when bit 0 is set.
 */
cVbDtor00141888::~cVbDtor00141888()
{
}

// PORT: the compiler names this dtor _$_15cVbDtor00141888; expose it under the address-derived name.
__asm__(".globl cPrewindControl__cPrewindControl\n.type cPrewindControl__cPrewindControl,@function\ncPrewindControl__cPrewindControl = _$_15cVbDtor00141888\n.size cPrewindControl__cPrewindControl,0x15C\n");

// PORT: the retail names of the vtables and dtors g++ references here.
__asm__("_vt$15cVbDtor00141888$13cRiderVbC_hpc = cPrewindControl_cScriptObject_vtbl\n"
        "_vt$14cRiderVbB0_hpc = cRider_cScriptObjRider_vtbl\n"
        "_vt$15cVbDtor00141888$12cRiderVb_hpc = cPrewindControl_cRider_vtbl\n"
        "_$_12cRiderVb_hpc = _$_6cRider\n");
#else
/**
 * Destroys a cPrewindControl part; the source body is empty, so all the work is compiler-generated.
 *
 * The virtual cRider base is destroyed by the complete-object destructor. The PS2 build compiles this
 * destructor from the view above (cVbDtor00141888).
 */
cPrewindControl::~cPrewindControl()
{
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cBumpControl__cBumpControl);
#ifdef SKIP_ASM
#if RETAIL_VTABLES
// From peak3project's fork (github.com/peak3project/ssx3).
#include "ai/control/handplantcontrol_classes.h"

/**
 * Destroys a cBumpControl part; the source body is empty, so all the work is compiler-generated.
 *
 * The generated code points the cRider's vtables back at cBumpControl's (cBumpControl_cScriptObject_vtbl at +0x6E8, cBumpControl_cRider_vtbl at
 * +0x6C0, the shared cRider_cScriptObjRider_vtbl at +0x6D0; stack copies with adjusted this-deltas when the flags are 0),
 * destroys the virtual cRider base with _$_6cRider() when bit 1 of the destructor flags is set, and frees
 * the object when bit 0 is set.
 */
cVbDtor001419E8::~cVbDtor001419E8()
{
}

// PORT: the compiler names this dtor _$_15cVbDtor001419E8; expose it under the address-derived name.
__asm__(".globl cBumpControl__cBumpControl\n.type cBumpControl__cBumpControl,@function\ncBumpControl__cBumpControl = _$_15cVbDtor001419E8\n.size cBumpControl__cBumpControl,0x15C\n");

// PORT: the retail names of the vtables and dtors g++ references here.
__asm__("_vt$15cVbDtor001419E8$13cRiderVbC_hpc = cBumpControl_cScriptObject_vtbl\n"
        "_vt$14cRiderVbB0_hpc = cRider_cScriptObjRider_vtbl\n"
        "_vt$15cVbDtor001419E8$12cRiderVb_hpc = cBumpControl_cRider_vtbl\n"
        "_$_12cRiderVb_hpc = _$_6cRider\n");
#else
/**
 * Destroys a cBumpControl part; the source body is empty, so all the work is compiler-generated.
 *
 * The virtual cRider base is destroyed by the complete-object destructor. The PS2 build compiles this
 * destructor from the view above (cVbDtor001419E8).
 */
cBumpControl::~cBumpControl()
{
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cNaturalAirControl__cNaturalAirControl);
#ifdef SKIP_ASM
#if RETAIL_VTABLES
// From peak3project's fork (github.com/peak3project/ssx3).
#include "ai/control/handplantcontrol_classes.h"

/**
 * Destroys a cNaturalAirControl part; the source body is empty, so all the work is compiler-generated.
 *
 * The generated code points the cRider's vtables back at cNaturalAirControl's (cNaturalAirControl_cScriptObject_vtbl at +0x6E8,
 * cNaturalAirControl_cRider_vtbl at +0x6C0, the shared cRider_cScriptObjRider_vtbl at +0x6D0; stack copies with adjusted this-deltas when the
 * flags are 0), destroys the virtual cRider base with _$_6cRider() when bit 1 of the destructor flags is
 * set, and frees the object when bit 0 is set.
 */
cVbDtor00141B48::~cVbDtor00141B48()
{
}

// PORT: the compiler names this dtor _$_15cVbDtor00141B48; expose it under the address-derived name.
__asm__(".globl cNaturalAirControl__cNaturalAirControl\n.type cNaturalAirControl__cNaturalAirControl,@function\ncNaturalAirControl__cNaturalAirControl = _$_15cVbDtor00141B48\n.size cNaturalAirControl__cNaturalAirControl,0x15C\n");

// PORT: the retail names of the vtables and dtors g++ references here.
__asm__("_vt$15cVbDtor00141B48$13cRiderVbC_hpc = cNaturalAirControl_cScriptObject_vtbl\n"
        "_vt$14cRiderVbB0_hpc = cRider_cScriptObjRider_vtbl\n"
        "_vt$15cVbDtor00141B48$12cRiderVb_hpc = cNaturalAirControl_cRider_vtbl\n"
        "_$_12cRiderVb_hpc = _$_6cRider\n");
#else
/**
 * Destroys a cNaturalAirControl part; the source body is empty, so all the work is compiler-generated.
 *
 * The virtual cRider base is destroyed by the complete-object destructor. The PS2 build compiles this
 * destructor from the view above (cVbDtor00141B48).
 */
cNaturalAirControl::~cNaturalAirControl()
{
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cSpinControl__cSpinControl);
#ifdef SKIP_ASM
#if RETAIL_VTABLES
// From peak3project's fork (github.com/peak3project/ssx3).
#include "ai/control/handplantcontrol_classes.h"

/**
 * Destroys a cSpinControl part; the source body is empty, so all the work is compiler-generated.
 *
 * The generated code points the cRider's vtables back at cSpinControl's (cSpinControl_cScriptObject_vtbl at +0x6E8, cSpinControl_cRider_vtbl at
 * +0x6C0, the shared cRider_cScriptObjRider_vtbl at +0x6D0; stack copies with adjusted this-deltas when the flags are 0),
 * destroys the virtual cRider base with _$_6cRider() when bit 1 of the destructor flags is set, and frees
 * the object when bit 0 is set.
 */
cVbDtor00141CA8::~cVbDtor00141CA8()
{
}

// PORT: the compiler names this dtor _$_15cVbDtor00141CA8; expose it under the address-derived name.
__asm__(".globl cSpinControl__cSpinControl\n.type cSpinControl__cSpinControl,@function\ncSpinControl__cSpinControl = _$_15cVbDtor00141CA8\n.size cSpinControl__cSpinControl,0x15C\n");

// PORT: the retail names of the vtables and dtors g++ references here.
__asm__("_vt$15cVbDtor00141CA8$13cRiderVbC_hpc = cSpinControl_cScriptObject_vtbl\n"
        "_vt$14cRiderVbB0_hpc = cRider_cScriptObjRider_vtbl\n"
        "_vt$15cVbDtor00141CA8$12cRiderVb_hpc = cSpinControl_cRider_vtbl\n"
        "_$_12cRiderVb_hpc = _$_6cRider\n");
#else
/**
 * Destroys a cSpinControl part; the source body is empty, so all the work is compiler-generated.
 *
 * The virtual cRider base is destroyed by the complete-object destructor. The PS2 build compiles this
 * destructor from the view above (cVbDtor00141CA8).
 */
cSpinControl::~cSpinControl()
{
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cGateControl__cGateControl);
#ifdef SKIP_ASM
#if RETAIL_VTABLES
// From peak3project's fork (github.com/peak3project/ssx3).
#include "ai/control/handplantcontrol_classes.h"

/**
 * Destroys a cGateControl part; the source body is empty, so all the work is compiler-generated.
 *
 * The generated code points the cRider's vtables back at cGateControl's (cGateControl_cScriptObject_vtbl at +0x6E8, cGateControl_cRider_vtbl at
 * +0x6C0, the shared cRider_cScriptObjRider_vtbl at +0x6D0; stack copies with adjusted this-deltas when the flags are 0),
 * destroys the virtual cRider base with _$_6cRider() when bit 1 of the destructor flags is set, and frees
 * the object when bit 0 is set.
 */
cVbDtor00141E08::~cVbDtor00141E08()
{
}

// PORT: the compiler names this dtor _$_15cVbDtor00141E08; expose it under the address-derived name.
__asm__(".globl cGateControl__cGateControl\n.type cGateControl__cGateControl,@function\ncGateControl__cGateControl = _$_15cVbDtor00141E08\n.size cGateControl__cGateControl,0x15C\n");

// PORT: the retail names of the vtables and dtors g++ references here.
__asm__("_vt$15cVbDtor00141E08$13cRiderVbC_hpc = cGateControl_cScriptObject_vtbl\n"
        "_vt$14cRiderVbB0_hpc = cRider_cScriptObjRider_vtbl\n"
        "_vt$15cVbDtor00141E08$12cRiderVb_hpc = cGateControl_cRider_vtbl\n"
        "_$_12cRiderVb_hpc = _$_6cRider\n");
#else
/**
 * Destroys a cGateControl part; the source body is empty, so all the work is compiler-generated.
 *
 * The virtual cRider base is destroyed by the complete-object destructor. The PS2 build compiles this
 * destructor from the view above (cVbDtor00141E08).
 */
cGateControl::~cGateControl()
{
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRailslideControl__cRailslideControl);
#ifdef SKIP_ASM
#if RETAIL_VTABLES
// From peak3project's fork (github.com/peak3project/ssx3).
#include "ai/control/handplantcontrol_classes.h"

/**
 * Destroys a cRailslideControl part; the source body is empty, so all the work is compiler-generated.
 *
 * The generated code points the cRider's vtables back at cRailslideControl's (cRailslideControl_cScriptObject_vtbl at +0x6E8,
 * cRailslideControl_cRider_vtbl at +0x6C0, the shared cRider_cScriptObjRider_vtbl at +0x6D0; stack copies with adjusted this-deltas when the
 * flags are 0), destroys the virtual cRider base with _$_6cRider() when bit 1 of the destructor flags is
 * set, and frees the object when bit 0 is set.
 */
cVbDtor00141F68::~cVbDtor00141F68()
{
}

// PORT: the compiler names this dtor _$_15cVbDtor00141F68; expose it under the address-derived name.
__asm__(".globl cRailslideControl__cRailslideControl\n.type cRailslideControl__cRailslideControl,@function\ncRailslideControl__cRailslideControl = _$_15cVbDtor00141F68\n.size cRailslideControl__cRailslideControl,0x15C\n");

// PORT: the retail names of the vtables and dtors g++ references here.
__asm__("_vt$15cVbDtor00141F68$13cRiderVbC_hpc = cRailslideControl_cScriptObject_vtbl\n"
        "_vt$14cRiderVbB0_hpc = cRider_cScriptObjRider_vtbl\n"
        "_vt$15cVbDtor00141F68$12cRiderVb_hpc = cRailslideControl_cRider_vtbl\n"
        "_$_12cRiderVb_hpc = _$_6cRider\n");
#else
/**
 * Destroys a cRailslideControl part; the source body is empty, so all the work is compiler-generated.
 *
 * The virtual cRider base is destroyed by the complete-object destructor. The PS2 build compiles this
 * destructor from the view above (cVbDtor00141F68).
 */
cRailslideControl::~cRailslideControl()
{
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cUberGrindControl__cUberGrindControl);
#ifdef SKIP_ASM
#if RETAIL_VTABLES
// From peak3project's fork (github.com/peak3project/ssx3).
#include "ai/control/handplantcontrol_classes.h"

/**
 * Destroys a cUberGrindControl part; the source body is empty, so all the work is compiler-generated.
 *
 * The generated code points the cRider's vtables back at cUberGrindControl's (cUberGrindControl_cScriptObject_vtbl at +0x6E8,
 * cUberGrindControl_cRider_vtbl at +0x6C0, the shared cRider_cScriptObjRider_vtbl at +0x6D0; stack copies with adjusted this-deltas when the
 * flags are 0), destroys the virtual cRider base with _$_6cRider() when bit 1 of the destructor flags is
 * set, and frees the object when bit 0 is set.
 */
cVbDtor001420C8::~cVbDtor001420C8()
{
}

// PORT: the compiler names this dtor _$_15cVbDtor001420C8; expose it under the address-derived name.
__asm__(".globl cUberGrindControl__cUberGrindControl\n.type cUberGrindControl__cUberGrindControl,@function\ncUberGrindControl__cUberGrindControl = _$_15cVbDtor001420C8\n.size cUberGrindControl__cUberGrindControl,0x15C\n");

// PORT: the retail names of the vtables and dtors g++ references here.
__asm__("_vt$15cVbDtor001420C8$13cRiderVbC_hpc = cUberGrindControl_cScriptObject_vtbl\n"
        "_vt$14cRiderVbB0_hpc = cRider_cScriptObjRider_vtbl\n"
        "_vt$15cVbDtor001420C8$12cRiderVb_hpc = cUberGrindControl_cRider_vtbl\n"
        "_$_12cRiderVb_hpc = _$_6cRider\n");
#else
/**
 * Destroys a cUberGrindControl part; the source body is empty, so all the work is compiler-generated.
 *
 * The virtual cRider base is destroyed by the complete-object destructor. The PS2 build compiles this
 * destructor from the view above (cVbDtor001420C8).
 */
cUberGrindControl::~cUberGrindControl()
{
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cWipeoutControl__cWipeoutControl);
#ifdef SKIP_ASM
#if RETAIL_VTABLES
// From peak3project's fork (github.com/peak3project/ssx3).
#include "ai/control/handplantcontrol_classes.h"

/**
 * Destroys a cWipeoutControl part; the source body is empty, so all the work is compiler-generated.
 *
 * The generated code points the cRider's vtables back at cWipeoutControl's (cWipeoutControl_cScriptObject_vtbl at +0x6E8, cWipeoutControl_cRider_vtbl
 * at +0x6C0, the shared cRider_cScriptObjRider_vtbl at +0x6D0; stack copies with adjusted this-deltas when the flags are 0),
 * destroys the virtual cRider base with _$_6cRider() when bit 1 of the destructor flags is set, and frees
 * the object when bit 0 is set.
 */
cVbDtor00142228::~cVbDtor00142228()
{
}

// PORT: the compiler names this dtor _$_15cVbDtor00142228; expose it under the address-derived name.
__asm__(".globl cWipeoutControl__cWipeoutControl\n.type cWipeoutControl__cWipeoutControl,@function\ncWipeoutControl__cWipeoutControl = _$_15cVbDtor00142228\n.size cWipeoutControl__cWipeoutControl,0x15C\n");

// PORT: the retail names of the vtables and dtors g++ references here.
__asm__("_vt$15cVbDtor00142228$13cRiderVbC_hpc = cWipeoutControl_cScriptObject_vtbl\n"
        "_vt$14cRiderVbB0_hpc = cRider_cScriptObjRider_vtbl\n"
        "_vt$15cVbDtor00142228$12cRiderVb_hpc = cWipeoutControl_cRider_vtbl\n"
        "_$_12cRiderVb_hpc = _$_6cRider\n");
#else
/**
 * Destroys a cWipeoutControl part; the source body is empty, so all the work is compiler-generated.
 *
 * The virtual cRider base is destroyed by the complete-object destructor. The PS2 build compiles this
 * destructor from the view above (cVbDtor00142228).
 */
cWipeoutControl::~cWipeoutControl()
{
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cWipeoutControl_cWipeoutControl);
#ifdef SKIP_ASM
/**
 * Constructs the wipeout-control part; no state member is initialised here.
 *
 * In a complete object the cRider virtual base (at +0x90) is built first.
 */
cWipeoutControl::cWipeoutControl()
{
}
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cFinishLineControl__cFinishLineControl);
#ifdef SKIP_ASM
#if RETAIL_VTABLES
// From peak3project's fork (github.com/peak3project/ssx3).
#include "ai/control/handplantcontrol_classes.h"

/**
 * Destroys a cFinishLineControl part; the source body is empty, so all the work is compiler-generated.
 *
 * The generated code points the cRider's vtables back at cFinishLineControl's (cFinishLineControl_cScriptObject_vtbl at +0x6E8,
 * cFinishLineControl_cRider_vtbl at +0x6C0, the shared cRider_cScriptObjRider_vtbl at +0x6D0; stack copies with adjusted this-deltas when the
 * flags are 0), destroys the virtual cRider base with _$_6cRider() when bit 1 of the destructor flags is
 * set, and frees the object when bit 0 is set.
 */
cVbDtor001424D0::~cVbDtor001424D0()
{
}

// PORT: the compiler names this dtor _$_15cVbDtor001424D0; expose it under the address-derived name.
__asm__(".globl cFinishLineControl__cFinishLineControl\n.type cFinishLineControl__cFinishLineControl,@function\ncFinishLineControl__cFinishLineControl = _$_15cVbDtor001424D0\n.size cFinishLineControl__cFinishLineControl,0x15C\n");

// PORT: the retail names of the vtables and dtors g++ references here.
__asm__("_vt$15cVbDtor001424D0$13cRiderVbC_hpc = cFinishLineControl_cScriptObject_vtbl\n"
        "_vt$14cRiderVbB0_hpc = cRider_cScriptObjRider_vtbl\n"
        "_vt$15cVbDtor001424D0$12cRiderVb_hpc = cFinishLineControl_cRider_vtbl\n"
        "_$_12cRiderVb_hpc = _$_6cRider\n");
#else
/**
 * Destroys a cFinishLineControl part; the source body is empty, so all the work is compiler-generated.
 *
 * The virtual cRider base is destroyed by the complete-object destructor. The PS2 build compiles this
 * destructor from the view above (cVbDtor001424D0).
 */
cFinishLineControl::~cFinishLineControl()
{
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cResetControl__cResetControl);
#ifdef SKIP_ASM
#if RETAIL_VTABLES
// From peak3project's fork (github.com/peak3project/ssx3).
#include "ai/control/handplantcontrol_classes.h"

/**
 * Destroys a cResetControl part; the source body is empty, so all the work is compiler-generated.
 *
 * The generated code points the cRider's vtables back at cResetControl's (cResetControl_cScriptObject_vtbl at +0x6E8, cResetControl_cRider_vtbl at
 * +0x6C0, the shared cRider_cScriptObjRider_vtbl at +0x6D0; stack copies with adjusted this-deltas when the flags are 0),
 * destroys the virtual cRider base with _$_6cRider() when bit 1 of the destructor flags is set, and frees
 * the object when bit 0 is set.
 */
cVbDtor00142630::~cVbDtor00142630()
{
}

// PORT: the compiler names this dtor _$_15cVbDtor00142630; expose it under the address-derived name.
__asm__(".globl cResetControl__cResetControl\n.type cResetControl__cResetControl,@function\ncResetControl__cResetControl = _$_15cVbDtor00142630\n.size cResetControl__cResetControl,0x15C\n");

// PORT: the retail names of the vtables and dtors g++ references here.
__asm__("_vt$15cVbDtor00142630$13cRiderVbC_hpc = cResetControl_cScriptObject_vtbl\n"
        "_vt$14cRiderVbB0_hpc = cRider_cScriptObjRider_vtbl\n"
        "_vt$15cVbDtor00142630$12cRiderVb_hpc = cResetControl_cRider_vtbl\n"
        "_$_12cRiderVb_hpc = _$_6cRider\n");
#else
/**
 * Destroys a cResetControl part; the source body is empty, so all the work is compiler-generated.
 *
 * The virtual cRider base is destroyed by the complete-object destructor. The PS2 build compiles this
 * destructor from the view above (cVbDtor00142630).
 */
cResetControl::~cResetControl()
{
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cVoidControl__cVoidControl);
#ifdef SKIP_ASM
#if RETAIL_VTABLES
// From peak3project's fork (github.com/peak3project/ssx3).
#include "ai/control/handplantcontrol_classes.h"

/**
 * Destroys a cVoidControl part; the source body is empty, so all the work is compiler-generated.
 *
 * The generated code points the cRider's vtables back at cVoidControl's (cVoidControl_cScriptObject_vtbl at +0x6E8, cVoidControl_cRider_vtbl at
 * +0x6C0, the shared cRider_cScriptObjRider_vtbl at +0x6D0; stack copies with adjusted this-deltas when the flags are 0),
 * destroys the virtual cRider base with _$_6cRider() when bit 1 of the destructor flags is set, and frees
 * the object when bit 0 is set.
 */
cVbDtor00142790::~cVbDtor00142790()
{
}

// PORT: the compiler names this dtor _$_15cVbDtor00142790; expose it under the address-derived name.
__asm__(".globl cVoidControl__cVoidControl\n.type cVoidControl__cVoidControl,@function\ncVoidControl__cVoidControl = _$_15cVbDtor00142790\n.size cVoidControl__cVoidControl,0x15C\n");

// PORT: the retail names of the vtables and dtors g++ references here.
__asm__("_vt$15cVbDtor00142790$13cRiderVbC_hpc = cVoidControl_cScriptObject_vtbl\n"
        "_vt$14cRiderVbB0_hpc = cRider_cScriptObjRider_vtbl\n"
        "_vt$15cVbDtor00142790$12cRiderVb_hpc = cVoidControl_cRider_vtbl\n"
        "_$_12cRiderVb_hpc = _$_6cRider\n");
#else
/**
 * Destroys a cVoidControl part; the source body is empty, so all the work is compiler-generated.
 *
 * The virtual cRider base is destroyed by the complete-object destructor. The PS2 build compiles this
 * destructor from the view above (cVbDtor00142790).
 */
cVoidControl::~cVoidControl()
{
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cHandplantControl__cHandplantControl);
#ifdef SKIP_ASM
#if RETAIL_VTABLES
// From peak3project's fork (github.com/peak3project/ssx3).
#include "ai/control/handplantcontrol_classes.h"

/**
 * Destroys a cHandplantControl part; the source body is empty, so all the work is compiler-generated.
 *
 * The generated code points the cRider's vtables back at cHandplantControl's (cHandplantControl_cScriptObject_vtbl at +0x6E8,
 * cHandplantControl_cRider_vtbl at +0x6C0, the shared cRider_cScriptObjRider_vtbl at +0x6D0; stack copies with adjusted this-deltas when the
 * flags are 0), destroys the virtual cRider base with _$_6cRider() when bit 1 of the destructor flags is
 * set, and frees the object when bit 0 is set.
 */
cVbDtor001428F0::~cVbDtor001428F0()
{
}

// PORT: the compiler names this dtor _$_15cVbDtor001428F0; expose it under the address-derived name.
__asm__(".globl cHandplantControl__cHandplantControl\n.type cHandplantControl__cHandplantControl,@function\ncHandplantControl__cHandplantControl = _$_15cVbDtor001428F0\n.size cHandplantControl__cHandplantControl,0x15C\n");

// PORT: the retail names of the vtables and dtors g++ references here.
__asm__("_vt$15cVbDtor001428F0$13cRiderVbC_hpc = cHandplantControl_cScriptObject_vtbl\n"
        "_vt$14cRiderVbB0_hpc = cRider_cScriptObjRider_vtbl\n"
        "_vt$15cVbDtor001428F0$12cRiderVb_hpc = cHandplantControl_cRider_vtbl\n"
        "_$_12cRiderVb_hpc = _$_6cRider\n");
#else
/**
 * Destroys a cHandplantControl part; the source body is empty, so all the work is compiler-generated.
 *
 * The virtual cRider base is destroyed by the complete-object destructor. The PS2 build compiles this
 * destructor from the view above (cVbDtor001428F0).
 */
cHandplantControl::~cHandplantControl()
{
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRiderHandler__cRiderHandler);
#ifdef SKIP_ASM
#if RETAIL_VTABLES
// From peak3project's fork (github.com/peak3project/ssx3).
#include "ai/control/handplantcontrol_classes.h"

/**
 * Destroys a rider handler; the source body is empty, so all the work is compiler-generated.
 *
 * The generated code restores cRiderHandler's vtable (cRiderHandler_vtbl at +0xDE8), destroys the FX parts with their
 * own destructors (cCheatFX__cCheatFX back to cBoardWakeFX__cBoardWakeFX), runs the inlined motion and
 * control part destructors (their cRider vtable fix-ups) and cWipeoutMotion__cWipeoutMotion(), destroys the
 * virtual cRider base with _$_6cRider() when bit 1 of the destructor flags is set, and frees the object
 * when bit 0 is set.
 */
cVbDtor00142A50::~cVbDtor00142A50()
{
}

// PORT: the compiler names this dtor _$_15cVbDtor00142A50; expose it under the address-derived name.
__asm__(".globl cRiderHandler__cRiderHandler\n.type cRiderHandler__cRiderHandler,@function\ncRiderHandler__cRiderHandler = _$_15cVbDtor00142A50\n.size cRiderHandler__cRiderHandler,0x15A0\n");

// PORT: the retail names of the vtables and dtors g++ references here.
__asm__("_vt$15cVbDtor00142A50 = cRiderHandler_vtbl\n"
        "_vt$15cVbDtor00142A50$13cRiderVbC_hpc = cRiderHandler_cScriptObject_vtbl\n"
        "_vt$15cVbDtor00142A50$12cRiderVb_hpc = cRiderHandler_cRider_vtbl\n"
        "_vt$14cRiderVbB0_hpc = cRider_cScriptObjRider_vtbl\n"
        "_$_15cVbDtor002F6388 = _$_8cCheatFX\n"
        "_$_15cVbDtor002F0FE8 = _$_8cPunchFX\n"
        "_$_15cVbDtor002DF1C8 = cDynamicSprayFX__cDynamicSprayFX\n"
        "_$_15cVbDtor002E37D0 = _$_18cPlayerIndicatorFX\n"
        "_$_15cVbDtor002D4A70 = cAngerFX__cAngerFX\n"
        "_$_15cVbDtor002EF530 = _$_14cAirStreamerFX\n"
        "_$_15cVbDtor002EAC60 = _$_13cTrickBoostFX\n"
        "_$_15cVbDtor002E64C0 = _$_13cSpeedBoostFX\n"
        "_$_15cVbDtor002E83F0 = _$_13cBoardTrailFX\n"
        "_$_15cVbDtor002DA8E8 = _$_13cBoardSparkFX\n"
        "_$_15cVbDtor002DCDA0 = _$_12cBoardWakeFX\n"
        "_vt$13cVbIn00142790$13cRiderVbC_hpc = cVoidControl_cScriptObject_vtbl\n"
        "_vt$13cVbIn00142790$12cRiderVb_hpc = cVoidControl_cRider_vtbl\n"
        "_vt$13cVbIn001420C8$13cRiderVbC_hpc = cUberGrindControl_cScriptObject_vtbl\n"
        "_vt$13cVbIn001420C8$12cRiderVb_hpc = cUberGrindControl_cRider_vtbl\n"
        "_vt$13cVbIn001428F0$13cRiderVbC_hpc = cHandplantControl_cScriptObject_vtbl\n"
        "_vt$13cVbIn001428F0$12cRiderVb_hpc = cHandplantControl_cRider_vtbl\n"
        "_vt$13cVbIn001424D0$13cRiderVbC_hpc = cFinishLineControl_cScriptObject_vtbl\n"
        "_vt$13cVbIn001424D0$12cRiderVb_hpc = cFinishLineControl_cRider_vtbl\n"
        "_vt$13cVbIn00142630$13cRiderVbC_hpc = cResetControl_cScriptObject_vtbl\n"
        "_vt$13cVbIn00142630$12cRiderVb_hpc = cResetControl_cRider_vtbl\n"
        "_vt$13cVbIn00142228$13cRiderVbC_hpc = cWipeoutControl_cScriptObject_vtbl\n"
        "_vt$13cVbIn00142228$12cRiderVb_hpc = cWipeoutControl_cRider_vtbl\n"
        "_vt$13cVbIn00141F68$13cRiderVbC_hpc = cRailslideControl_cScriptObject_vtbl\n"
        "_vt$13cVbIn00141F68$12cRiderVb_hpc = cRailslideControl_cRider_vtbl\n"
        "_vt$13cVbIn00141E08$13cRiderVbC_hpc = cGateControl_cScriptObject_vtbl\n"
        "_vt$13cVbIn00141E08$12cRiderVb_hpc = cGateControl_cRider_vtbl\n"
        "_vt$13cVbIn00141CA8$13cRiderVbC_hpc = cSpinControl_cScriptObject_vtbl\n"
        "_vt$13cVbIn00141CA8$12cRiderVb_hpc = cSpinControl_cRider_vtbl\n"
        "_vt$13cVbIn00141B48$13cRiderVbC_hpc = cNaturalAirControl_cScriptObject_vtbl\n"
        "_vt$13cVbIn00141B48$12cRiderVb_hpc = cNaturalAirControl_cRider_vtbl\n"
        "_vt$13cVbIn001419E8$13cRiderVbC_hpc = cBumpControl_cScriptObject_vtbl\n"
        "_vt$13cVbIn001419E8$12cRiderVb_hpc = cBumpControl_cRider_vtbl\n"
        "_vt$13cVbIn00141888$13cRiderVbC_hpc = cPrewindControl_cScriptObject_vtbl\n"
        "_vt$13cVbIn00141888$12cRiderVb_hpc = cPrewindControl_cRider_vtbl\n"
        "_vt$13cVbIn00141728$13cRiderVbC_hpc = cBoardPressControl_cScriptObject_vtbl\n"
        "_vt$13cVbIn00141728$12cRiderVb_hpc = cBoardPressControl_cRider_vtbl\n"
        "_vt$13cVbIn001415C8$13cRiderVbC_hpc = cCruiseControl_cScriptObject_vtbl\n"
        "_vt$13cVbIn001415C8$12cRiderVb_hpc = cCruiseControl_cRider_vtbl\n"
        "_vt$13cVbIn00141320$13cRiderVbC_hpc = cHandplantMotion_cScriptObject_vtbl\n"
        "_vt$13cVbIn00141320$12cRiderVb_hpc = cHandplantMotion_cRider_vtbl\n"
        "_vt$13cVbIn00141040$13cRiderVbC_hpc = cRailslideMotion_cScriptObject_vtbl\n"
        "_vt$13cVbIn00141040$12cRiderVb_hpc = cRailslideMotion_cRider_vtbl\n"
        "_vt$13cVbIn001411C0$13cRiderVbC_hpc = cStaticMotion_cScriptObject_vtbl\n"
        "_vt$13cVbIn001411C0$12cRiderVb_hpc = cStaticMotion_cRider_vtbl\n"
        "_$_15cVbDtor00136AD0 = _$_14cWipeoutMotion\n"
        "_vt$13cVbIn00140EE0$13cRiderVbC_hpc = cAirMotion_cScriptObject_vtbl\n"
        "_vt$13cVbIn00140EE0$12cRiderVb_hpc = cAirMotion_cRider_vtbl\n"
        "_vt$13cVbIn00140D80$13cRiderVbC_hpc = cGroundMotion_cScriptObject_vtbl\n"
        "_vt$13cVbIn00140D80$12cRiderVb_hpc = cGroundMotion_cRider_vtbl\n"
        "_$_12cRiderVb_hpc = _$_6cRider\n");
#else
/**
 * Destroys a rider handler; the source body is empty, so all the work is compiler-generated: the parts are
 * destroyed in reverse order, then the virtual cRider base in the complete-object destructor. The PS2 build
 * compiles this destructor from the view above (cVbDtor00142A50).
 */
cRiderHandler::~cRiderHandler()
{
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRiderHandler__getMotionState);
#ifdef SKIP_ASM
/**
 * Returns the rider handler's current motion state (MotionState, +0xDE0).
 *
 * @return the eMotionState value (MS_Ground 0 .. MS_Handplant 5; MS_Num before the first state is set)
 */
int cRiderHandler::_getMotionState() const
{
    return MotionState;
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cRiderHandler__getControlState);
#ifdef SKIP_ASM
/**
 * Returns the rider handler's current control state (ControlState, +0xDE4).
 *
 * @return the eControlState value (CS_Cruise 0 .. CS_Void 13; CS_Num before the first state is set)
 */
int cRiderHandler::_getControlState() const
{
    return ControlState;
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cComputer_setInput);
#ifdef SKIP_ASM
/**
 * Sets the computer's Input (+0xF40).
 *
 * @param input  the cInput
 */
void cComputer::setInput(cInput* input)
{
    Input = input;
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cComputer_getCurrentTarget);
#ifdef SKIP_ASM
/**
 * Returns the computer's mTargetID.
 *
 * @return mTargetID
 */
int cComputer::getCurrentTarget()
{
    return (mTargetID);
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cComputer_isAboutToRail);
#ifdef SKIP_ASM
/**
 * Returns whether the computer is about to land on a rail: mToRail is set and @p fparg0 is under 1.
 *
 * @param fparg0  the air time left, in seconds
 * @return 1 when about to rail, else 0
 */
int cComputer::isAboutToRail(float fparg0)
{
    int var_3;

    var_3 = 0;
    if ((mToRail != 0) && (fparg0 < 1.0f)) {
        var_3 = 1;
    }
    return var_3;
}
#endif
//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cComputer_setCruiseLogic);
#ifdef SKIP_ASM
/**
 * Selects a computer rider's cruise logic: copies entry @p idx of the cruise-logic table (cComputer::mCruiseLogic) into
 * cruiseLogic.
 *
 * Also records the index in mCruiseLogicID.
 *
 * @param idx  the cruise-logic index (On Tour logic)
 */
void cComputer::setCruiseLogic(int idx)
{
    cruiseLogic = cComputer::mCruiseLogic[idx];
    mCruiseLogicID = idx;
}
#endif

//100%
INCLUDE_ASM("ai/all_in_one_ai_begin", cAIStateHandler_OnLoseState__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing when the AI state handler loses its state; the body is empty.
 */
void cAIStateHandler::OnLoseState(cAI&)
{
}
#endif
