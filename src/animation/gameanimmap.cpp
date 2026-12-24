#include "common.h"
#include "animation/rideranimbase.h"
#include "util/cfm_sav.h"
#include "animation/gameanimmap.h"

//100%
INCLUDE_ASM("animation/gameanimmap", cGameAnimMap_testResolve__Fv);
#ifdef SKIP_ASM
void cGameAnimMap_testResolve() __asm__("cGameAnimMap_testResolve__Fv");
/**
 * Does nothing: the animation-map resolve test has an empty body.
 */
void cGameAnimMap::testResolve()
{
}
#endif

//100%
INCLUDE_ASM("animation/gameanimmap", func_003150B8);
#ifdef SKIP_ASM
/**
 * Returns @p self; any further arguments (it is variadic) are spilled to the stack and ignored.
 *
 * Only the register save area of a varargs function remains, so this is probably a compiled-out debug helper. No
 * callers or data references to it were found.
 *
 * @return @p self
 */
extern "C" void* func_003150B8(void* self, ...)
{
    return self;
}
#endif

//100%
INCLUDE_ASM("animation/gameanimmap", func_003150F8);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
CFM_SAV_DECLARE(animation)
extern int kAnimIDInvalid_animation;
void sti_003150F8(int init, int prio) __asm__("func_003150F8");
/**
 * Static initializer of this unit's first group of globals: sets kAnimIDInvalid to -1 and fills 56 float tables.
 *
 * Runs only for @p init nonzero and @p prio 0xFFFF (g++'s static initialization and destruction routine; called by
 * func_00315A00 with 1, 0xFFFF). kAnimIDInvalid gets all bits set (its low byte first, then the upper 24 bits); the
 * tables cfm_sav_* (four floats each) get constant values.
 *
 * @param init  nonzero to initialize (0 would be destruction; nothing is done then)
 * @param prio  the initialization priority; only DEFAULT_INIT_PRIORITY does anything
 */
void sti_003150F8(int init, int prio)
{
    if (prio == DEFAULT_INIT_PRIORITY && init) {
        *(char*)&kAnimIDInvalid_animation = -1;
        kAnimIDInvalid_animation = (kAnimIDInvalid_animation & 0xFF) | 0xFFFFFF00u;
        CFM_SAV_CONSTRUCT(animation);

    }
}
#endif

extern "C" void func_003150F8(int, int);

//100%
INCLUDE_ASM("animation/gameanimmap", cRiderAnimBase_getFrameRateFactor);
#ifdef SKIP_ASM
/**
 * Returns the rider animation's FrameRateFactor (the playback-rate factor copied into each sequence it starts).
 *
 * @return FrameRateFactor
 */
float cRiderAnimBase::getFrameRateFactor() const
{
    return (FrameRateFactor);
}
#endif
//100%
INCLUDE_ASM("animation/gameanimmap", cRiderAnimBase_getGraftingMask);
#ifdef SKIP_ASM
/**
 * Returns the rider animation's 64-bit GraftMask (the bone mask copied into each sequence it starts).
 *
 * @param riderAnim  the cRiderAnimBase
 * @return GraftMask
 */
int64_t cRiderAnimBase::getGraftingMask() const
{
    return ((int64_t)GraftMask);
}
#endif
//100%
INCLUDE_ASM("animation/gameanimmap", cRiderAnimBase_getOrientationOffset);
#ifdef SKIP_ASM
/**
 * Returns the address of the rider animation's OrientationOffset (the tPose at +0x30).
 *
 * @param riderAnim  the cRiderAnimBase (passed as an int)
 * @return @p riderAnim + 0x30
 */
extern "C" int cRiderAnimBase_getOrientationOffset(int riderAnim) {
    return riderAnim + 0x30;
}
#endif
//100%
INCLUDE_ASM("animation/gameanimmap", cRiderAnimBase_isFlipped);
#ifdef SKIP_ASM
/**
 * Returns the rider animation's IsFlipped flag (mirrored animations).
 *
 * @return IsFlipped
 */
int cRiderAnimBase::isFlipped() const
{
    return (IsFlipped);
}
#endif
//100%
INCLUDE_ASM("animation/gameanimmap", cRiderAnimBase_setIsFlipped);
#ifdef SKIP_ASM
/**
 * Sets the rider animation's IsFlipped flag; only sequences started afterwards pick it up.
 *
 * cRiderAnimBase_changeIsFlipped also changes the flag of the sequences already playing.
 *
 * @param isFlipped  nonzero to mirror the animations
 */
void cRiderAnimBase::setIsFlipped(bool isFlipped)
{
    IsFlipped = isFlipped;
}
#endif
//100%
INCLUDE_ASM("animation/gameanimmap", cRiderAnimBase_setFrameRateFactor);
#ifdef SKIP_ASM
/**
 * Sets the rider animation's FrameRateFactor (the playback-rate factor copied into each sequence it starts).
 *
 * @param fparg0  the new factor
 */
void cRiderAnimBase::setFrameRateFactor(float fparg0)
{
    FrameRateFactor = fparg0;
}
#endif
//100%
INCLUDE_ASM("animation/gameanimmap", cRiderAnimBase_setHeadingOffset);
#ifdef SKIP_ASM
#include "bx/math3d.h"
extern "C" void fSinCos(float *, float *, float);
extern t4Vector t4vect_Origin;
extern t4Vector t4vect_ZAxis;

/**
 * Sets the rider animation's OrientationOffset to a pure turn of @p angle about the heading axis.
 *
 * Position (+0x30) becomes t4vect_Origin; rotation (+0x40) the quaternion of -@p angle about t4vect_ZAxis (half-angle
 * sine and cosine from fSinCos). cRiderAnimBase_changeHeadingOffset applies the same transform on top of the
 * playing sequences instead.
 *
 * @param angle  the heading offset (applied with the opposite sign)
 */
void cRiderAnimBase::setHeadingOffset(float angle)
{
    t4Vector rotation;
    float sinHalf;
    float cosHalf;
    const t4Vector* axis = &t4vect_ZAxis;

    OrientationOffset.P = t4vect_Origin;
    fSinCos(&sinHalf, &cosHalf, -angle * 0.5f);
    rotation.w = cosHalf;
    rotation.x = sinHalf * axis->x;
    rotation.y = sinHalf * axis->y;
    rotation.z = sinHalf * axis->z;
    OrientationOffset.Q = rotation;
}
#endif
//100%
INCLUDE_ASM("animation/gameanimmap", cRiderAnimBase_setOrientationOffset);
#ifdef SKIP_ASM
/**
 * Copies the 32-byte pose @p offset (position, rotation) into the rider animation's OrientationOffset (+0x30).
 *
 * @param riderAnim  the cRiderAnimBase
 * @param offset  the new orientation offset (tPose)
 */
// PORT: 64-bit `long` (8 bytes on EE, 4 on Windows); use int64_t/uint64_t off-PS2.
void cRiderAnimBase::setOrientationOffset(const tPose& offset)
{
    (*(long long*)&OrientationOffset) = (long long) (*(long long*)&offset.P);
    (*(long long*)&OrientationOffset.Q) = (long long) (*(long long*)&offset.Q);
}
#endif
//100%
INCLUDE_ASM("animation/gameanimmap", cRiderAnimBase_setGraftingMask);
#ifdef SKIP_ASM
/**
 * Sets the rider animation's 64-bit GraftMask (the bones the sequences it starts may drive).
 *
 * @param riderAnim  the cRiderAnimBase
 * @param graftMask  the new mask
 */
void cRiderAnimBase::setGraftingMask(ulong graftMask)
{
    GraftMask = graftMask;
}
#endif
//100%
INCLUDE_ASM("animation/gameanimmap", cRiderAnimBase_clearGraftingMask);
#ifdef SKIP_ASM
/**
 * Resets the rider animation's GraftMask to -1 (all bits set: no bone is excluded).
 *
 * @param riderAnim  the cRiderAnimBase
 */
void cRiderAnimBase::clearGraftingMask()
{
    GraftMask = -1;
}
#endif
//100%
INCLUDE_ASM("animation/gameanimmap", tEventFlags_clear);
#ifdef SKIP_ASM
/**
 * Clears bit @p bit of the first 64-bit word of @p bits and, if it was set, sets it in the second word.
 *
 * The pair is an event flag set: word 0 says which events are set, word 1 which changed since last cleared (the
 * layout of cAnimSequence's event flags at +0xB0).
 *
 * @param bits  the two 64-bit words
 * @param bit  the bit number, 0-63
 */
extern "C" void tEventFlags_clear(int64_t* bits, int bit)
{
    int64_t old = bits[0];
    int64_t mask = (int64_t)1 << bit;
    bits[0] = old & ~mask;
    bits[1] = bits[1] | (mask & old);
}
#endif
//100%
INCLUDE_ASM("animation/gameanimmap", tEventFlags_isSet);
#ifdef SKIP_ASM
/**
 * Returns whether bit @p bit of the first 64-bit word of @p bits is set (see tEventFlags_clear).
 *
 * @param bits  the event flag words
 * @param bit  the bit number, 0-63
 * @return true when the bit is set
 */
extern "C" bool tEventFlags_isSet(int64_t* bits, int bit)
{
    int64_t mask = (int64_t)1 << bit;
    return (*bits & mask) != 0;
}
#endif

//99.38%
INCLUDE_ASM("animation/gameanimmap", func_00315A00__FPv);
#ifdef SKIP_ASM
/**
 * Runs this unit's first static initializer: func_003150F8(1, 0xFFFF) (a g++ global-constructor entry).
 */
void func_00315A00(void* self)
{
    func_003150F8(1, 0xffff);
}
#endif

//100%
INCLUDE_ASM("animation/gameanimmap", func_00315A20);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern float cfm_sav_Physics_BoardPress_kBPEasyBalanceRate[8];
extern float cfm_sav_Physics_BoardPress_kBPHardBalanceRate[8];
extern float cfm_sav_Physics_Cruise_kPowderTiltBwd[8];
extern float cfm_sav_Physics_Turn_kDigMult[8];
extern float cfm_sav_Physics_Turn_kMaxTurnKickAngle[8];
extern float cfm_sav_Physics_Turn_kKickAngleSpeed[8];
extern float cfm_sav_Physics_Turn_kLowSpeedRotation[8];
extern float cfm_sav_Physics_Turn_kSteerTuneMaxAttribEffect[8];
extern float cfm_sav_Physics_Turn_kSteerTuneMinAttribEffect[8];
CFM_SAV_DECLARE(confman)
extern float cfm_sav_Surface_Physics_BlackIce_BlackIceSlipFriction[8];
extern float cfm_sav_Surface_Physics_Concrete_ConcreteSlipFriction[8];
extern float cfm_sav_Surface_Physics_DeepPowder_DeepPowderSlipFriction[8];
extern float cfm_sav_Surface_Physics_Grass_GrassSlipFriction[8];
extern float cfm_sav_Surface_Physics_Gravel_GravelSlipFriction[8];
extern float cfm_sav_Surface_Physics_Ice_IceSlipFriction[8];
extern float cfm_sav_Surface_Physics_Impassable_ImpassableSlipFriction[8];
extern float cfm_sav_Surface_Physics_Loose_LooseSlipFriction[8];
extern float cfm_sav_Surface_Physics_Metal_MetalSlipFriction[8];
extern float cfm_sav_Surface_Physics_Packed_PackedSlipFriction[8];
extern float cfm_sav_Surface_Physics_Pavement_PavementSlipFriction[8];
extern float cfm_sav_Surface_Physics_Powder_PowderSlipFriction[8];
extern float cfm_sav_Surface_Physics_RidableRock_RidableRockSlipFriction[8];
extern float cfm_sav_Surface_Physics_Sand_SandSlipFriction[8];
extern float cfm_sav_Surface_Physics_Slush_SlushSlipFriction[8];
extern float cfm_sav_Surface_Physics_Water_WaterSlipFriction[8];
extern float cfm_sav_Surface_Physics_WipeoutRock_WipeoutRockSlipFriction[8];
extern float cfm_sav_Surface_Physics_Wood_WoodSlipFriction[8];
void sti_00315A20(int init, int prio) __asm__("func_00315A20");
/**
 * Static initializer of this unit's second group of globals: fills 83 float tables (cfm_sav_Physics_BoardPress_kBPEasyBalanceRate .. ) with constants.
 *
 * Runs only for @p init nonzero and @p prio 0xFFFF (called by func_00316878 with 1, 0xFFFF). The tables are four or
 * eight floats; the eight-float ones read as four (x, y) points of a piecewise curve (e.g. cfm_sav_Physics_BoardPress_kBPEasyBalanceRate = (0, 0.2),
 * (0.4, 0.4), (0.6, 0.4), (1, 0.2)), and the AI code reaches several through pointers in .sdata (kBPEasyBalanceRate ->
 * cfm_sav_Physics_BoardPress_kBPEasyBalanceRate, kBPHardBalanceRate -> cfm_sav_Physics_BoardPress_kBPHardBalanceRate).
 *
 * @param init  nonzero to initialize (0 would be destruction; nothing is done then)
 * @param prio  the initialization priority; only DEFAULT_INIT_PRIORITY does anything
 */
void sti_00315A20(int init, int prio)
{
    if (prio == DEFAULT_INIT_PRIORITY && init) {
        cfm_sav_Physics_BoardPress_kBPEasyBalanceRate[0] = 0.0f;
        cfm_sav_Physics_BoardPress_kBPEasyBalanceRate[1] = 0.2f;
        cfm_sav_Physics_BoardPress_kBPEasyBalanceRate[2] = 0.4f;
        cfm_sav_Physics_BoardPress_kBPEasyBalanceRate[3] = 0.4f;
        cfm_sav_Physics_BoardPress_kBPEasyBalanceRate[4] = 0.6f;
        cfm_sav_Physics_BoardPress_kBPEasyBalanceRate[5] = 0.4f;
        cfm_sav_Physics_BoardPress_kBPEasyBalanceRate[6] = 1.0f;
        cfm_sav_Physics_BoardPress_kBPEasyBalanceRate[7] = 0.2f;
        cfm_sav_Physics_BoardPress_kBPHardBalanceRate[0] = 0.0f;
        cfm_sav_Physics_BoardPress_kBPHardBalanceRate[1] = 0.3f;
        cfm_sav_Physics_BoardPress_kBPHardBalanceRate[2] = 0.4f;
        cfm_sav_Physics_BoardPress_kBPHardBalanceRate[3] = 1.2f;
        cfm_sav_Physics_BoardPress_kBPHardBalanceRate[4] = 0.6f;
        cfm_sav_Physics_BoardPress_kBPHardBalanceRate[5] = 1.2f;
        cfm_sav_Physics_BoardPress_kBPHardBalanceRate[6] = 1.0f;
        cfm_sav_Physics_BoardPress_kBPHardBalanceRate[7] = 0.3f;
        cfm_sav_Physics_Cruise_kPowderTiltBwd[0] = 0.0f;
        cfm_sav_Physics_Cruise_kPowderTiltBwd[1] = 0.2f;
        cfm_sav_Physics_Cruise_kPowderTiltBwd[2] = 40.5176f;
        cfm_sav_Physics_Cruise_kPowderTiltBwd[3] = 0.805553f;
        cfm_sav_Physics_Cruise_kPowderTiltBwd[4] = 50.9451f;
        cfm_sav_Physics_Cruise_kPowderTiltBwd[5] = 0.356078f;
        cfm_sav_Physics_Cruise_kPowderTiltBwd[6] = 120.0f;
        cfm_sav_Physics_Cruise_kPowderTiltBwd[7] = 0.250163f;
        cfm_sav_Physics_Turn_kDigMult[0] = 0.0f;
        cfm_sav_Physics_Turn_kDigMult[1] = 1.75079f;
        cfm_sav_Physics_Turn_kDigMult[2] = 49.3754f;
        cfm_sav_Physics_Turn_kDigMult[3] = 1.73486f;
        cfm_sav_Physics_Turn_kDigMult[4] = 79.9712f;
        cfm_sav_Physics_Turn_kDigMult[5] = 1.75106f;
        cfm_sav_Physics_Turn_kDigMult[6] = 120.0f;
        cfm_sav_Physics_Turn_kDigMult[7] = 0.885143f;
        cfm_sav_Physics_Turn_kMaxTurnKickAngle[0] = 0.0f;
        cfm_sav_Physics_Turn_kMaxTurnKickAngle[1] = 40.9596f;
        cfm_sav_Physics_Turn_kMaxTurnKickAngle[2] = 20.8278f;
        cfm_sav_Physics_Turn_kMaxTurnKickAngle[3] = 10.0f;
        cfm_sav_Physics_Turn_kMaxTurnKickAngle[4] = 50.0837f;
        cfm_sav_Physics_Turn_kMaxTurnKickAngle[5] = 10.0f;
        cfm_sav_Physics_Turn_kMaxTurnKickAngle[6] = 120.0f;
        cfm_sav_Physics_Turn_kMaxTurnKickAngle[7] = 10.0f;
        cfm_sav_Physics_Turn_kKickAngleSpeed[0] = 0.0f;
        cfm_sav_Physics_Turn_kKickAngleSpeed[1] = 1.06141f;
        cfm_sav_Physics_Turn_kKickAngleSpeed[2] = 20.6548f;
        cfm_sav_Physics_Turn_kKickAngleSpeed[3] = 1.1026f;
        cfm_sav_Physics_Turn_kKickAngleSpeed[4] = 68.0f;
        cfm_sav_Physics_Turn_kKickAngleSpeed[5] = 1.02288f;
        cfm_sav_Physics_Turn_kKickAngleSpeed[6] = 120.0f;
        cfm_sav_Physics_Turn_kKickAngleSpeed[7] = 1.0f;
        cfm_sav_Physics_Turn_kLowSpeedRotation[0] = 0.0f;
        cfm_sav_Physics_Turn_kLowSpeedRotation[1] = 0.0f;
        cfm_sav_Physics_Turn_kLowSpeedRotation[2] = 22.6156f;
        cfm_sav_Physics_Turn_kLowSpeedRotation[3] = 0.0f;
        cfm_sav_Physics_Turn_kLowSpeedRotation[4] = 41.7135f;
        cfm_sav_Physics_Turn_kLowSpeedRotation[5] = 0.0f;
        cfm_sav_Physics_Turn_kLowSpeedRotation[6] = 120.0f;
        cfm_sav_Physics_Turn_kLowSpeedRotation[7] = 0.0f;
        cfm_sav_Physics_Turn_kSteerTuneMaxAttribEffect[0] = 0.0f;
        cfm_sav_Physics_Turn_kSteerTuneMaxAttribEffect[1] = 0.951111f;
        cfm_sav_Physics_Turn_kSteerTuneMaxAttribEffect[2] = 45.6113f;
        cfm_sav_Physics_Turn_kSteerTuneMaxAttribEffect[3] = 0.952905f;
        cfm_sav_Physics_Turn_kSteerTuneMaxAttribEffect[4] = 100.227f;
        cfm_sav_Physics_Turn_kSteerTuneMaxAttribEffect[5] = 0.950553f;
        cfm_sav_Physics_Turn_kSteerTuneMaxAttribEffect[6] = 120.0f;
        cfm_sav_Physics_Turn_kSteerTuneMaxAttribEffect[7] = 0.903347f;
        cfm_sav_Physics_Turn_kSteerTuneMinAttribEffect[0] = 0.0f;
        cfm_sav_Physics_Turn_kSteerTuneMinAttribEffect[1] = 0.80397f;
        cfm_sav_Physics_Turn_kSteerTuneMinAttribEffect[2] = 40.0975f;
        cfm_sav_Physics_Turn_kSteerTuneMinAttribEffect[3] = 0.764116f;
        cfm_sav_Physics_Turn_kSteerTuneMinAttribEffect[4] = 90.9056f;
        cfm_sav_Physics_Turn_kSteerTuneMinAttribEffect[5] = 0.765603f;
        cfm_sav_Physics_Turn_kSteerTuneMinAttribEffect[6] = 120.0f;
        cfm_sav_Physics_Turn_kSteerTuneMinAttribEffect[7] = 0.700026f;
        CFM_SAV_CONSTRUCT_RENDER(confman);
        cfm_sav_Surface_Physics_BlackIce_BlackIceSlipFriction[0] = 0.0f;
        cfm_sav_Surface_Physics_BlackIce_BlackIceSlipFriction[1] = 0.004f;
        cfm_sav_Surface_Physics_BlackIce_BlackIceSlipFriction[2] = 40.0f;
        cfm_sav_Surface_Physics_BlackIce_BlackIceSlipFriction[3] = 0.017f;
        cfm_sav_Surface_Physics_BlackIce_BlackIceSlipFriction[4] = 80.0f;
        cfm_sav_Surface_Physics_BlackIce_BlackIceSlipFriction[5] = 0.04f;
        cfm_sav_Surface_Physics_BlackIce_BlackIceSlipFriction[6] = 120.0f;
        cfm_sav_Surface_Physics_BlackIce_BlackIceSlipFriction[7] = 0.07f;
        cfm_sav_Surface_Physics_Concrete_ConcreteSlipFriction[0] = 0.0f;
        cfm_sav_Surface_Physics_Concrete_ConcreteSlipFriction[1] = 0.004f;
        cfm_sav_Surface_Physics_Concrete_ConcreteSlipFriction[2] = 40.0f;
        cfm_sav_Surface_Physics_Concrete_ConcreteSlipFriction[3] = 0.017f;
        cfm_sav_Surface_Physics_Concrete_ConcreteSlipFriction[4] = 80.0f;
        cfm_sav_Surface_Physics_Concrete_ConcreteSlipFriction[5] = 0.04f;
        cfm_sav_Surface_Physics_Concrete_ConcreteSlipFriction[6] = 120.0f;
        cfm_sav_Surface_Physics_Concrete_ConcreteSlipFriction[7] = 0.07f;
        cfm_sav_Surface_Physics_DeepPowder_DeepPowderSlipFriction[0] = 0.0f;
        cfm_sav_Surface_Physics_DeepPowder_DeepPowderSlipFriction[1] = 0.011993f;
        cfm_sav_Surface_Physics_DeepPowder_DeepPowderSlipFriction[2] = 25.0f;
        cfm_sav_Surface_Physics_DeepPowder_DeepPowderSlipFriction[3] = 0.133337f;
        cfm_sav_Surface_Physics_DeepPowder_DeepPowderSlipFriction[4] = 81.0f;
        cfm_sav_Surface_Physics_DeepPowder_DeepPowderSlipFriction[5] = 0.266671f;
        cfm_sav_Surface_Physics_DeepPowder_DeepPowderSlipFriction[6] = 120.0f;
        cfm_sav_Surface_Physics_DeepPowder_DeepPowderSlipFriction[7] = 0.350004f;
        cfm_sav_Surface_Physics_Grass_GrassSlipFriction[0] = 0.0f;
        cfm_sav_Surface_Physics_Grass_GrassSlipFriction[1] = 0.004f;
        cfm_sav_Surface_Physics_Grass_GrassSlipFriction[2] = 40.0f;
        cfm_sav_Surface_Physics_Grass_GrassSlipFriction[3] = 0.017f;
        cfm_sav_Surface_Physics_Grass_GrassSlipFriction[4] = 80.0f;
        cfm_sav_Surface_Physics_Grass_GrassSlipFriction[5] = 0.04f;
        cfm_sav_Surface_Physics_Grass_GrassSlipFriction[6] = 120.0f;
        cfm_sav_Surface_Physics_Grass_GrassSlipFriction[7] = 0.07f;
        cfm_sav_Surface_Physics_Gravel_GravelSlipFriction[0] = 0.0f;
        cfm_sav_Surface_Physics_Gravel_GravelSlipFriction[1] = 0.0f;
        cfm_sav_Surface_Physics_Gravel_GravelSlipFriction[2] = 67.0f;
        cfm_sav_Surface_Physics_Gravel_GravelSlipFriction[3] = 0.14641f;
        cfm_sav_Surface_Physics_Gravel_GravelSlipFriction[4] = 101.0f;
        cfm_sav_Surface_Physics_Gravel_GravelSlipFriction[5] = 0.413075f;
        cfm_sav_Surface_Physics_Gravel_GravelSlipFriction[6] = 120.0f;
        cfm_sav_Surface_Physics_Gravel_GravelSlipFriction[7] = 0.900004f;
        cfm_sav_Surface_Physics_Ice_IceSlipFriction[0] = 0.0f;
        cfm_sav_Surface_Physics_Ice_IceSlipFriction[1] = 0.00385f;
        cfm_sav_Surface_Physics_Ice_IceSlipFriction[2] = 18.0f;
        cfm_sav_Surface_Physics_Ice_IceSlipFriction[3] = 0.070517f;
        cfm_sav_Surface_Physics_Ice_IceSlipFriction[4] = 82.0f;
        cfm_sav_Surface_Physics_Ice_IceSlipFriction[5] = 0.070517f;
        cfm_sav_Surface_Physics_Ice_IceSlipFriction[6] = 120.0f;
        cfm_sav_Surface_Physics_Ice_IceSlipFriction[7] = 0.070517f;
        cfm_sav_Surface_Physics_Impassable_ImpassableSlipFriction[0] = 0.0f;
        cfm_sav_Surface_Physics_Impassable_ImpassableSlipFriction[1] = 0.017f;
        cfm_sav_Surface_Physics_Impassable_ImpassableSlipFriction[2] = 67.0f;
        cfm_sav_Surface_Physics_Impassable_ImpassableSlipFriction[3] = 0.256667f;
        cfm_sav_Surface_Physics_Impassable_ImpassableSlipFriction[4] = 97.0f;
        cfm_sav_Surface_Physics_Impassable_ImpassableSlipFriction[5] = 0.756667f;
        cfm_sav_Surface_Physics_Impassable_ImpassableSlipFriction[6] = 120.0f;
        cfm_sav_Surface_Physics_Impassable_ImpassableSlipFriction[7] = 1.67f;
        cfm_sav_Surface_Physics_Loose_LooseSlipFriction[0] = 0.0f;
        cfm_sav_Surface_Physics_Loose_LooseSlipFriction[1] = 0.0f;
        cfm_sav_Surface_Physics_Loose_LooseSlipFriction[2] = 67.0f;
        cfm_sav_Surface_Physics_Loose_LooseSlipFriction[3] = 0.14641f;
        cfm_sav_Surface_Physics_Loose_LooseSlipFriction[4] = 101.0f;
        cfm_sav_Surface_Physics_Loose_LooseSlipFriction[5] = 0.413075f;
        cfm_sav_Surface_Physics_Loose_LooseSlipFriction[6] = 120.0f;
        cfm_sav_Surface_Physics_Loose_LooseSlipFriction[7] = 0.900004f;
        cfm_sav_Surface_Physics_Metal_MetalSlipFriction[0] = 0.0f;
        cfm_sav_Surface_Physics_Metal_MetalSlipFriction[1] = 0.0f;
        cfm_sav_Surface_Physics_Metal_MetalSlipFriction[2] = 67.0f;
        cfm_sav_Surface_Physics_Metal_MetalSlipFriction[3] = 0.14641f;
        cfm_sav_Surface_Physics_Metal_MetalSlipFriction[4] = 101.0f;
        cfm_sav_Surface_Physics_Metal_MetalSlipFriction[5] = 0.413075f;
        cfm_sav_Surface_Physics_Metal_MetalSlipFriction[6] = 120.0f;
        cfm_sav_Surface_Physics_Metal_MetalSlipFriction[7] = 0.900004f;
        cfm_sav_Surface_Physics_Packed_PackedSlipFriction[0] = 0.0f;
        cfm_sav_Surface_Physics_Packed_PackedSlipFriction[1] = 0.0f;
        cfm_sav_Surface_Physics_Packed_PackedSlipFriction[2] = 30.0f;
        cfm_sav_Surface_Physics_Packed_PackedSlipFriction[3] = 0.05f;
        cfm_sav_Surface_Physics_Packed_PackedSlipFriction[4] = 80.0f;
        cfm_sav_Surface_Physics_Packed_PackedSlipFriction[5] = 0.116666f;
        cfm_sav_Surface_Physics_Packed_PackedSlipFriction[6] = 120.0f;
        cfm_sav_Surface_Physics_Packed_PackedSlipFriction[7] = 0.133333f;
        cfm_sav_Surface_Physics_Pavement_PavementSlipFriction[0] = 0.0f;
        cfm_sav_Surface_Physics_Pavement_PavementSlipFriction[1] = 0.004f;
        cfm_sav_Surface_Physics_Pavement_PavementSlipFriction[2] = 40.0f;
        cfm_sav_Surface_Physics_Pavement_PavementSlipFriction[3] = 0.017f;
        cfm_sav_Surface_Physics_Pavement_PavementSlipFriction[4] = 80.0f;
        cfm_sav_Surface_Physics_Pavement_PavementSlipFriction[5] = 0.04f;
        cfm_sav_Surface_Physics_Pavement_PavementSlipFriction[6] = 120.0f;
        cfm_sav_Surface_Physics_Pavement_PavementSlipFriction[7] = 0.07f;
        cfm_sav_Surface_Physics_Powder_PowderSlipFriction[0] = 0.0f;
        cfm_sav_Surface_Physics_Powder_PowderSlipFriction[1] = 0.012039f;
        cfm_sav_Surface_Physics_Powder_PowderSlipFriction[2] = 28.0f;
        cfm_sav_Surface_Physics_Powder_PowderSlipFriction[3] = 0.133334f;
        cfm_sav_Surface_Physics_Powder_PowderSlipFriction[4] = 83.0f;
        cfm_sav_Surface_Physics_Powder_PowderSlipFriction[5] = 0.266667f;
        cfm_sav_Surface_Physics_Powder_PowderSlipFriction[6] = 120.0f;
        cfm_sav_Surface_Physics_Powder_PowderSlipFriction[7] = 0.316667f;
        cfm_sav_Surface_Physics_RidableRock_RidableRockSlipFriction[0] = 0.0f;
        cfm_sav_Surface_Physics_RidableRock_RidableRockSlipFriction[1] = 0.0566666f;
        cfm_sav_Surface_Physics_RidableRock_RidableRockSlipFriction[2] = 50.0f;
        cfm_sav_Surface_Physics_RidableRock_RidableRockSlipFriction[3] = 0.0566666f;
        cfm_sav_Surface_Physics_RidableRock_RidableRockSlipFriction[4] = 80.6f;
        cfm_sav_Surface_Physics_RidableRock_RidableRockSlipFriction[5] = 0.123333f;
        cfm_sav_Surface_Physics_RidableRock_RidableRockSlipFriction[6] = 120.0f;
        cfm_sav_Surface_Physics_RidableRock_RidableRockSlipFriction[7] = 0.123333f;
        cfm_sav_Surface_Physics_Sand_SandSlipFriction[0] = 0.0f;
        cfm_sav_Surface_Physics_Sand_SandSlipFriction[1] = 0.0f;
        cfm_sav_Surface_Physics_Sand_SandSlipFriction[2] = 67.0f;
        cfm_sav_Surface_Physics_Sand_SandSlipFriction[3] = 0.14641f;
        cfm_sav_Surface_Physics_Sand_SandSlipFriction[4] = 101.0f;
        cfm_sav_Surface_Physics_Sand_SandSlipFriction[5] = 0.413075f;
        cfm_sav_Surface_Physics_Sand_SandSlipFriction[6] = 120.0f;
        cfm_sav_Surface_Physics_Sand_SandSlipFriction[7] = 0.900004f;
        cfm_sav_Surface_Physics_Slush_SlushSlipFriction[0] = 0.0f;
        cfm_sav_Surface_Physics_Slush_SlushSlipFriction[1] = 0.0f;
        cfm_sav_Surface_Physics_Slush_SlushSlipFriction[2] = 67.0f;
        cfm_sav_Surface_Physics_Slush_SlushSlipFriction[3] = 0.14641f;
        cfm_sav_Surface_Physics_Slush_SlushSlipFriction[4] = 101.0f;
        cfm_sav_Surface_Physics_Slush_SlushSlipFriction[5] = 0.413075f;
        cfm_sav_Surface_Physics_Slush_SlushSlipFriction[6] = 120.0f;
        cfm_sav_Surface_Physics_Slush_SlushSlipFriction[7] = 0.900004f;
        cfm_sav_Surface_Physics_Water_WaterSlipFriction[0] = 0.0f;
        cfm_sav_Surface_Physics_Water_WaterSlipFriction[1] = 0.0f;
        cfm_sav_Surface_Physics_Water_WaterSlipFriction[2] = 67.0f;
        cfm_sav_Surface_Physics_Water_WaterSlipFriction[3] = 0.14641f;
        cfm_sav_Surface_Physics_Water_WaterSlipFriction[4] = 101.0f;
        cfm_sav_Surface_Physics_Water_WaterSlipFriction[5] = 0.413075f;
        cfm_sav_Surface_Physics_Water_WaterSlipFriction[6] = 120.0f;
        cfm_sav_Surface_Physics_Water_WaterSlipFriction[7] = 0.900004f;
        cfm_sav_Surface_Physics_WipeoutRock_WipeoutRockSlipFriction[0] = 0.0f;
        cfm_sav_Surface_Physics_WipeoutRock_WipeoutRockSlipFriction[1] = 0.004f;
        cfm_sav_Surface_Physics_WipeoutRock_WipeoutRockSlipFriction[2] = 40.0f;
        cfm_sav_Surface_Physics_WipeoutRock_WipeoutRockSlipFriction[3] = 0.017f;
        cfm_sav_Surface_Physics_WipeoutRock_WipeoutRockSlipFriction[4] = 80.0f;
        cfm_sav_Surface_Physics_WipeoutRock_WipeoutRockSlipFriction[5] = 0.04f;
        cfm_sav_Surface_Physics_WipeoutRock_WipeoutRockSlipFriction[6] = 120.0f;
        cfm_sav_Surface_Physics_WipeoutRock_WipeoutRockSlipFriction[7] = 0.07f;
        cfm_sav_Surface_Physics_Wood_WoodSlipFriction[0] = 0.0f;
        cfm_sav_Surface_Physics_Wood_WoodSlipFriction[1] = 0.0f;
        cfm_sav_Surface_Physics_Wood_WoodSlipFriction[2] = 67.0f;
        cfm_sav_Surface_Physics_Wood_WoodSlipFriction[3] = 0.14641f;
        cfm_sav_Surface_Physics_Wood_WoodSlipFriction[4] = 101.0f;
        cfm_sav_Surface_Physics_Wood_WoodSlipFriction[5] = 0.413075f;
        cfm_sav_Surface_Physics_Wood_WoodSlipFriction[6] = 120.0f;
        cfm_sav_Surface_Physics_Wood_WoodSlipFriction[7] = 0.900004f;
        CFM_SAV_CONSTRUCT_HUD(confman);
    }
}
#endif

extern "C" void func_00315A20(int, int);

//99.38%
INCLUDE_ASM("animation/gameanimmap", func_00316878__FPv);
#ifdef SKIP_ASM
/**
 * Runs this unit's second static initializer: func_00315A20(1, 0xFFFF) (a g++ global-constructor entry).
 */
void func_00316878(void* self)
{
    func_00315A20(1, 0xffff);
}
#endif

