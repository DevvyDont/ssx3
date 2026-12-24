#include "common.h"
#include "animation/rideranimbase.h"
#include "bx/bxutil.h"
#include "eefpu.h"
#include "animation/animdatabase.h"
#include "animation/adfdatasource.h"
#include "bx/math3d.h"
#include "vtable.h"
#include "animation/animsequencer.h"
#include "animation/gameanimmap.h"
#include "bx/mathconst.h"
#include "bx/memory.h"
#include "bx/ps2main.h"

//100%
INCLUDE_ASM("animation/rideranimbase", cAIAnimEventMap_getAnimPlayAttr);
#ifdef SKIP_ASM
/**
 * Returns an animation's play attributes: its 0x1C-byte entry of cAIAnimEventMap_AnimPlayAttr (On Tour's getAnimPlayAttr; this was
 * once named getBlendInTime). The blend-in time is the float at offset 0x18, and callers also read the entry's first
 * four words.
 *
 * @param animIndex  animation index
 * @return pointer to the entry
 */
extern "C" void *cAIAnimEventMap_getAnimPlayAttr(int animIndex) {
    return &cAIAnimEventMap_AnimPlayAttr[animIndex];
}
#endif

//100%
INCLUDE_ASM("animation/rideranimbase", cAIAnimEventMap_initMaps);
#ifdef SKIP_ASM
struct Range_15E0 {
    short start;
    short count;
};

struct RangeTable_15E0 {
    Range_15E0 r[0x1B6];
};

struct Groups_15E0 {
    int v[0x1D8];
};

extern Groups_15E0 cAIAnimEventMap_groupOfEntry;

// PORT: the unit declares this as void(int); defined under an asm label with its real type
extern "C" void cAIAnimEventMap_initMaps_impl(RangeTable_15E0* t) __asm__("cAIAnimEventMap_initMaps");
/**
 * Builds the AI animation event map's group ranges from the static group table.
 *
 * Clears the counts of the 437 groups, then walks the 472 entries of cAIAnimEventMap_groupOfEntry (a group number per entry)
 * and records, for each group, the index where its run starts and how many entries it has. A group is
 * expected to occupy one contiguous run; the start of a group with no entries is left as it was.
 *
 * @param rangeTable  the map: one (start, count) pair of shorts per group
 */
extern "C" void cAIAnimEventMap_initMaps_impl(RangeTable_15E0* rangeTable)
{
    Groups_15E0 tab = cAIAnimEventMap_groupOfEntry;
    int prev;
    int i, j;
    for (j = 436; j >= 0; j--) rangeTable->r[j].count = 0;
    prev = 438;
    for (i = 0; i < 472; i++) {
        int group = tab.v[i];
        if (group != prev) {
            prev = group;
            rangeTable->r[group].start = i;
        }
        rangeTable->r[prev].count++;
    }
}
#endif

//100%
INCLUDE_ASM("animation/rideranimbase", cAIAnimEventMap_mapAIDToGAD);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
struct sWeighted_1710 {
    int value;
    int weight;
    int flags;
};
extern sWeighted_1710 cAIAnimEventMap_weightedVariants[];

/**
 * Picks the game animation for an AI animation id: a weighted random choice among the id's variants that pass a filter.
 *
 * The id's run of variants (start, count) comes from @p eventMap's range table, built by cAIAnimEventMap_initMaps; the
 * variants are 12-byte entries of cAIAnimEventMap_weightedVariants (value, weight, flags). An id with one variant returns its value without
 * checking the filter. Otherwise the weights of the variants whose flags contain every bit of @p mask are summed,
 * AIrand() % total is drawn and reduced by each eligible weight in turn, and the first variant that brings it to 0 or
 * below wins; the run's last variant is the fallback.
 *
 * Quirks: when no variant passes the filter the total is 0 and the modulo divides by zero; because the test is <= 0,
 * the first eligible variant gets one draw more than its weight and the last one draw fewer (likely bug: < 0 was
 * meant).
 *
 * @param eventMap  the AI animation event map (only its range table is read)
 * @param idx  the AI animation id
 * @param mask  the filter bits a variant must have
 * @return the chosen variant's value (a game animation data id)
 */
extern "C" int cAIAnimEventMap_mapAIDToGAD(RangeTable_15E0* eventMap, int idx, int mask)
{
    int start = eventMap->r[idx].start;
    int i, end, total;
    if (eventMap->r[idx].count == 1) return cAIAnimEventMap_weightedVariants[start].value;
    end = start + eventMap->r[idx].count;
    total = 0;
    for (int j = start; j < end; j++) {
        if ((cAIAnimEventMap_weightedVariants[j].flags & mask) == mask) total += cAIAnimEventMap_weightedVariants[j].weight;
    }
    int roll = AIrand() % total;
    for (i = start; i < end; i++) {
        if ((cAIAnimEventMap_weightedVariants[i].flags & mask) == mask) {
            roll -= cAIAnimEventMap_weightedVariants[i].weight;
            if (roll <= 0) return cAIAnimEventMap_weightedVariants[i].value;
        }
    }
    return cAIAnimEventMap_weightedVariants[end - 1].value;
}
#endif

//100%
INCLUDE_ASM("animation/rideranimbase", func_00311860);
#ifdef SKIP_ASM
extern char str_error[];

/**
 * Returns str_error.
 *
 * cRiderAnimBase_getAIAnimName calls it (passing the animation id, which it ignores), so every AI animation name in
 * this build is that string.
 *
 * @return str_error
 */
extern "C" void *func_00311860(void) {
    return str_error;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("animation/rideranimbase", cRiderAnimBase_initAIAnimEventMap);
#ifdef SKIP_ASM
extern "C" int cMemMan_alloc(int, char *, int, int);
extern "C" void cAIAnimEventMap_initMaps(int);

/**
 * Allocates the shared AI animation event map and fills it.
 *
 * Allocates 0x6D4 bytes ("AIAnimEventMap"), keeps the pointer in cRiderAnimBase::AIAnimEventMap and runs
 * cAIAnimEventMap_initMaps() on it.
 */
void cRiderAnimBase::initAIAnimEventMap() {
    int temp_2;

    temp_2 = cMemMan_alloc(1748, "AIAnimEventMap", 0, 0);
    cRiderAnimBase::AIAnimEventMap = temp_2;
    cAIAnimEventMap_initMaps(temp_2);
}
#endif

//100%
INCLUDE_ASM("animation/rideranimbase", cRiderAnimBase_purgeAIAnimEventMap);
#ifdef SKIP_ASM
extern "C" void operator_delete__FPi(int);

/**
 * Frees the shared AI animation event map and clears its pointer.
 *
 * Deletes cRiderAnimBase::AIAnimEventMap (operator delete) and sets it to 0; the undo of
 * cRiderAnimBase_initAIAnimEventMap.
 */
void cRiderAnimBase::purgeAIAnimEventMap() {
    operator_delete__FPi(cRiderAnimBase::AIAnimEventMap);
    cRiderAnimBase::AIAnimEventMap = 0;
}
#endif

extern "C" void *cAIAnimEventMap_getAnimPlayAttr(int animIndex);

//100%
INCLUDE_ASM("animation/rideranimbase", cRiderAnimBase_cRiderAnimBase);
#ifdef SKIP_ASM
// PORT: operator_new__FUi really takes (size, tag, flags, d), like cMemMan_alloc.

/**
 * Constructs a rider animation player with six empty sequencers, in its reset state.
 *
 * Clears AnimModel, allocates the 0x30-byte "Sequencers" array (6 x 8 bytes, each cAnimSequencer_init'ed) into
 * Sequencer and calls cRiderAnimBase_reset().
 */
cRiderAnimBase::cRiderAnimBase()
{
    AnimModel = (cAnimModel*)0;
    Sequencer = (cAnimSequencer*)operator_new(0x30, "Sequencers", 0, 0);
    for (int i = 0; i < 6; i++)
    {
        Sequencer[i].init();
    }
    reset();
}
#endif

//100%
INCLUDE_ASM("animation/rideranimbase", _$_14cRiderAnimBase);
#ifdef SKIP_ASM
/**
 * Destroys a rider animation player: expires every sequence and frees the sequencers.
 *
 * Runs cAnimSequencer_expireAll() on each of the six sequencers and frees the Sequencer array with cMemMan_free().
 */
cRiderAnimBase::~cRiderAnimBase()
{
    for (int i = 0; i < 6; i++)
    {
        Sequencer[i].expireAll();
    }
    void* sequencer = Sequencer;
    if (sequencer)
        cMemMan_free(sequencer);
}
#endif
#if !RETAIL_VTABLES
/**
 * Host build: retail's destructor under g++ 2.95's name, with its delete flag, for the C callers that name it.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cRiderAnimBase__cRiderAnimBase(cRiderAnimBase* self, int flags) __asm__("_$_14cRiderAnimBase");
extern "C" void cRiderAnimBase__cRiderAnimBase(cRiderAnimBase* self, int flags)
{
    self->cRiderAnimBase::~cRiderAnimBase();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif /* !RETAIL_VTABLES */

//100%
INCLUDE_ASM("animation/rideranimbase", cRiderAnimBase_getSequencer);
#ifdef SKIP_ASM
/**
 * Returns the address of animation sequencer @p slot of the rider animation (Sequencer + @p slot * 8).
 *
 * @param slot  the sequencer slot, 0-5
 * @return the sequencer, as an int
 */
int cRiderAnimBase::getSequencer(int slot)
{
    return ((int)Sequencer) + (slot * 8);
}
#endif
//100%
INCLUDE_ASM("animation/rideranimbase", cRiderAnimBase_getAIAnimSequencerName);
#ifdef SKIP_ASM
/**
 * Returns the name of the sequencer that AI anim @p anim plays on.
 *
 * Word 3 of the anim's attribute record (cAIAnimEventMap_getAnimPlayAttr) is the sequencer slot; the name comes from
 * cRiderAnimBase::sequencerNames: "GraftCycle", "Graft", "Body", "HeadRel2nd", "TorsoRel2nd", "LegsRel2nd".
 *
 * @param anim  the AI anim id
 * @return the sequencer name (as an int)
 */
int cRiderAnimBase::getAIAnimSequencerName(int anim)
{
    int i = ((tAIAnimPlayAttr*)cAIAnimEventMap_getAnimPlayAttr(anim))->SequencerID;
    return cRiderAnimBase::sequencerNames[i];
}
#endif
//100%
INCLUDE_ASM("animation/rideranimbase", cRiderAnimBase_getAIAnimName);
#ifdef SKIP_ASM
// func_00311860 is matched as (void) but this caller passes the anim in $4.
extern "C" const char* func_00311860_anim(int anim) __asm__("func_00311860");

/**
 * Returns the name of AI anim @p anim via func_00311860, which in this build always returns str_error.
 *
 * @param anim  the AI anim id (passed through; func_00311860 ignores it)
 * @return str_error
 */
const char* cRiderAnimBase::getAIAnimName(int anim)
{
    return func_00311860_anim(anim);
}
#endif

//100%
INCLUDE_ASM("animation/rideranimbase", cRiderAnimBase_reset);
#ifdef SKIP_ASM
/**
 * Resets the animation player: expires all sequences and returns to the default playback state.
 *
 * Expires each sequencer and sets its CurrentAnimID to 0x1B6 (no anim), then IsFlipped = 0, FrameRateFactor =
 * 1.0, OrientationOffset = the identity pose (tPose::Identity) and GraftMask = -1 (cleared).
 *
 */
void cRiderAnimBase::reset()
{
    cRiderAnimBase* self = this;
    for (int i = 0; i < 6; i++)
    {
        self->Sequencer[i].expireAll();
        self->CurrentAnimID[i] = 438;
    }
    //START
    self->IsFlipped = 0;
    self->FrameRateFactor = 1.0f;
    self->OrientationOffset = tPose::Identity;
    self->GraftMask = -1;
    //END
}
#endif

//100%
INCLUDE_ASM("animation/rideranimbase", cRiderAnimBase_getCurrentAnimCategory);
#ifdef SKIP_ASM
/**
 * Returns the animation category of what a rider sequencer is currently playing.
 *
 * Reads the current AI anim of sequencer @p i (+@p i * 4); kAID_Invalid (no anim) gives 0, otherwise word 0 of its
 * attribute record. cAIAnimEventMap_getAnimPlayAttr returns the anim's whole attribute record (On Tour release:
 * cAIAnimEventMap::getAnimPlayAttr): word 0 is the category, 1 the update rule, 3 the sequencer and 4 the default
 * blend-in time (On Tour debug: getCategory, getUpdateRule, getSequencerID, getBlendInTime).
 *
 * @param i  the sequencer (On Tour tAIAnimSequencerID sid)
 * @return the anim category, 0 when the sequencer plays nothing
 */
int cRiderAnimBase::getCurrentAnimCategory(int i)
{
    int anim = CurrentAnimID[i];
    if (anim == kAID_Invalid) {
        return 0;
    }
    return ((tAIAnimPlayAttr*)cAIAnimEventMap_getAnimPlayAttr(anim))->AnimCategory;
}
#endif

//100%
INCLUDE_ASM("animation/rideranimbase", cRiderAnimBase_getCurrentAnimSequence);
#ifdef SKIP_ASM
/**
 * Returns the newest sequence playing on one of the rider's sequencers.
 *
 * cAnimSequencer_getSequence(&sequencers[@p i], 0), with the sequencer array at +0x50.
 *
 * @param i  the sequencer (On Tour tAIAnimSequencerID sid)
 * @return the sequence, or null
 */
cAnimSequence* cRiderAnimBase::getCurrentAnimSequence(int i)
{
    cAnimSequencer* seqs = Sequencer;
    return seqs[i].getSequence(0);
}
#endif

//100%
INCLUDE_ASM("animation/rideranimbase", cRiderAnimBase_changeHeadingOffset);
#ifdef SKIP_ASM
// The 4-float vector / quaternion the VU0 helpers return by value: t4Vector plus its constructors.
struct tRabVector4 : t4Vector
{
    tRabVector4() {}
    tRabVector4(float ax, float ay, float az, float aw) { x = ax; y = ay; z = az; w = aw; }
};


extern "C" void cRiderAnimBase_changeOrientationOffset(cRiderAnimBase* self, tPose* xf);

static inline tRabVector4 AxisAngle_00311B48(const t4Vector& axis, float angle)
{
    float s, c;
    fSinCos(&s, &c, angle * 0.5f);
    return tRabVector4(s * axis.x, s * axis.y, s * axis.z, c);
}

/**
 * Turns the orientation offset of every playing sequence by an angle about the heading axis.
 *
 * Builds a transform with position t4vect_Origin and the rotation quaternion of -angle about t4vect_ZAxis
 * (half-angle sine and cosine from fSinCos) and applies it with
 * cRiderAnimBase_changeOrientationOffset().
 *
 * @param angle  the heading change (probably radians); applied with the opposite sign
 */
void cRiderAnimBase::changeHeadingOffset(float angle)
{
    tPose xf;
    xf.P = t4vect_Origin;
    xf.Q = AxisAngle_00311B48(t4vect_ZAxis, -angle);
    changeOrientationOffset(xf);
}
#endif

//100%
INCLUDE_ASM("animation/rideranimbase", cRiderAnimBase_changeOrientationOffset);
#ifdef SKIP_ASM
// PORT: PS2-only VU0 macro-mode asm (quaternion product a * b).
static inline tRabVector4 QuatMul_00311BF0(const t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    tRabVector4 r;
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
    tRabVector4 r;
    r.x = a.x * b.w + b.x * a.w + (a.y * b.z - b.y * a.z);
    r.y = a.y * b.w + b.y * a.w + (a.z * b.x - b.z * a.x);
    r.z = a.z * b.w + b.z * a.w + (a.x * b.y - b.x * a.y);
    r.w = a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (a - b).
static inline tRabVector4 Sub_00311BF0(const t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    tRabVector4 r;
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
    tRabVector4 r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
    r.w = a.w - b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (a + b).
static inline tRabVector4 Add_00311BF0(const t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    tRabVector4 r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    return r;
#else
    tRabVector4 r;
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    r.z = a.z + b.z;
    r.w = a.w + b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (v rotated by quaternion q).
static inline tRabVector4 Rot_00311BF0(const t4Vector& q, const t4Vector& v)
{
#if EE_INLINE_ASM
    tRabVector4 r;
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
    tRabVector4 r;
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

static inline tPose Combine_00311BF0(const tPose& a, const tPose& b)
{
    tPose r;
    r.Q = QuatMul_00311BF0(a.Q, b.Q);
    r.P = Add_00311BF0(Rot_00311BF0(a.Q, Sub_00311BF0(b.P, t4vect_Origin)), a.P);
    return r;
}

/**
 * Applies a transform on top of the orientation offset of every sequence in the rider's six sequencers.
 *
 * For each sequence's offset (sequence +0x60): rotation = xf rotation * offset rotation, and position = xf
 * rotation applied to (offset position - t4vect_Origin), plus xf position. VU0 code. The OrientationOffset field
 * itself is not changed; cRiderAnimBase_changeHeadingOffset() calls this with a rotation about t4vect_ZAxis.
 *
 * @param xf  transform to apply: a position, then a rotation quaternion
 */
void cRiderAnimBase::changeOrientationOffset(const tPose& xf)
{
    for (int i = 0; i < 6; i++) {
        int j = 0;
        if (j < Sequencer[i].NumPlaying) {
            do {
            tPose* src = &Sequencer[i].getSequence(j)->OrientationOffset;
            tPose* dst = &Sequencer[i].getSequence(j)->OrientationOffset;
            *dst = Combine_00311BF0(xf, *src);
                j++;
            } while (j < Sequencer[i].NumPlaying);
        }
    }
}
#endif

//100%
INCLUDE_ASM("animation/rideranimbase", cRiderAnimBase_changeIsFlipped);
#ifdef SKIP_ASM
/**
 * Sets the flip flag (+0x80) of every playing sequence in all six sequencers to @p value.
 *
 * Only the sequences change; IsFlipped of the rider animation itself is not written (cRiderAnimBase_setIsFlipped sets that).
 *
 * @param value  nonzero to mirror the animations
 */
// Sets the field at 0x80 of every sequence node of all 6 sequencers.
void cRiderAnimBase::changeIsFlipped(int value)
{
    for (int i = 0; i < 6; i++)
    {
        int j = 0;
        if (j < Sequencer[i].NumPlaying)
        {
            do
            {
                Sequencer[i].getSequence(j++)->IsFlipped = value;
            } while (j < Sequencer[i].NumPlaying);
        }
    }
}
#endif
//100%
INCLUDE_ASM("animation/rideranimbase", cRiderAnimBase_removeAll);
#ifdef SKIP_ASM
/**
 * Stops everything on sequencer @p i: expires all its sequences and sets CurrentAnimID[@p i] to 0x1B6 (no anim).
 *
 * Uses cAnimSequencer_expireAll on Sequencer + @p i * 8. cRiderAnimBase_blendOutAll fades them out instead.
 *
 * @param i  the sequencer slot, 0-5
 */
// Resets sequencer i and marks its slot empty (0x1B6 = no anim, see cRiderAnimBase_getCurrentAnimCategory).
void cRiderAnimBase::removeAll(int i)
{
    Sequencer[i].expireAll();
    CurrentAnimID[i] = 438;
}
#endif

//100%
INCLUDE_ASM("animation/rideranimbase", cRiderAnimBase_blendOutAll);
#ifdef SKIP_ASM
/**
 * Fades out everything one of the rider's sequencers is playing.
 *
 * On sequencer @p i: cAnimSequencer_removeAllEndTriggers (removeAllEndTriggers, id 0x3F), cAnimSequencer_fadeOutAndExpireAll (fadeOutAndExpireAll, @p blendOut), then its
 * current AI anim becomes 0x1B6 (none).
 *
 * @param i  the sequencer (On Tour tAIAnimSequencerID sid)
 * @param blendOut  the fade-out time in seconds (On Tour blendOut)
 */
void cRiderAnimBase::blendOutAll(int i, float blendOut)
{
    Sequencer[i].removeAllEndTriggers(0x3F);
    Sequencer[i].fadeOutAndExpireAll(blendOut);
    CurrentAnimID[i] = 438;
}
#endif

//100%
INCLUDE_ASM("animation/rideranimbase", cRiderAnimBase_onInput);
#ifdef SKIP_ASM
struct cAnimSequence;

// Element i of a quaternion/vector (x, y, z, w), by reference (an operator[]-style accessor).
static inline const float& rabQuatElem_1F00(const t4Vector& q, int i)
{
    return (&q.x)[i];
}

static inline bool rabVecEq_1F00(const t4Vector& a, const t4Vector& b)
{
    return rabQuatElem_1F00(a, 0) == rabQuatElem_1F00(b, 0) && rabQuatElem_1F00(a, 1) == rabQuatElem_1F00(b, 1)
        && rabQuatElem_1F00(a, 2) == rabQuatElem_1F00(b, 2) && rabQuatElem_1F00(a, 3) == rabQuatElem_1F00(b, 3);
}

static inline bool rabXformEq_1F00(const tPose& a, const tPose& b)
{
    return rabVecEq_1F00(a.Q, b.Q) && rabVecEq_1F00(a.P, b.P);
}

/**
 * Starts an AI animation on a sequencer, blending it in over the sequences already playing.
 *
 * A zero @p blend expires everything first. Update rule 2 loops (cAnimSequencer_playAndLoop), others hold
 * (cAnimSequencer_playAndHold), with an end trigger 0x3F for rule 0 or when attribute word 2 is set. The new sequence
 * copies the rider's OrientationOffset, IsFlipped, FrameRateFactor and GraftMask, attribute word 6 (EndFadeTime) and
 * priority @p priority, and gets a timed trigger (cAnimSequence_addTrigger) per key frame of clip @p animid. Alone it
 * fades in over attribute word 5 when that is nonzero; otherwise all older sequences fade out over @p blend, and one
 * already playing the same anim with the same transform hands its sub-anims, times, speeds and weight to the new one
 * unless @p isDupSeqAllowed allows a duplicate.
 *
 * cAIAnimEventMap_getAnimPlayAttr returns the anim's whole attribute record (On Tour release:
 * cAIAnimEventMap::getAnimPlayAttr): word 0 is the category, 1 the update rule, 3 the sequencer and 4 the default
 * blend-in time (On Tour debug: getCategory, getUpdateRule, getSequencerID, getBlendInTime).
 *
 * @param vself  the rider anim (this)
 * @param vseq  the sequencer to play on (On Tour pSeqr)
 * @param anim  the AI anim (On Tour tAIAnimID anid)
 * @param animid  the animation clip: bank in the low byte, clip above it (On Tour tAnimID animid)
 * @param isDupSeqAllowed  On Tour isDupSeqAllowed: never take over a matching sequence
 * @param priority  the sequence priority (On Tour priority)
 * @param blend  the blend-in time in seconds; 0 cuts (On Tour blendIn)
 * @return @p anim
 */
// Starts anim (packed clip id h) on sequencer vseq, blending over `blend` seconds. A sequence already
// playing the same thing (same anim, flags and offset transform) hands over its tracks and weight.
int cRiderAnimBase::onInput(cAnimSequencer* vseq, int anim, int animid, bool isDupSeqAllowed, float blend, int priority)
{
    cRiderAnimBase* self = this;
    cAnimSequencer* seq = vseq;
    cAnimSequence* node;
    if (blend == 0.0f)
        seq->expireAll();
    if (((tAIAnimPlayAttr*)cAIAnimEventMap_getAnimPlayAttr(anim))->UpdateRule == kAAU_CYCLE)
    {
        node = (cAnimSequence*)seq->playAndLoop(anim, animid, 0.0f);
    }
    else
    {
        node = (cAnimSequence*)seq->playAndHold(anim, animid, 0.0f);
        if (((tAIAnimPlayAttr*)cAIAnimEventMap_getAnimPlayAttr(anim))->UpdateRule == kAAU_FWD
            || ((tAIAnimPlayAttr*)cAIAnimEventMap_getAnimPlayAttr(anim))->ExpireRule != kAAE_NOP)
            node->addEndTrigger(0x3F);
    }
    cAnimSequence* nd = node;
    nd->IsFlipped = self->IsFlipped;
    nd->OrientationOffset = self->OrientationOffset;
    nd->Mask = self->GraftMask;
    nd->TimeScale = self->FrameRateFactor;
    nd->CurrentWeight = nd->TargetWeight = 1.0f;
    nd->EndFadeTime = ((tAIAnimPlayAttr*)cAIAnimEventMap_getAnimPlayAttr(anim))->BlendOutTime;
    nd->Priority = priority;
    int n = cAnimDataBase_TheAnimDataBase->DataSources[(unsigned int)animid & 0xFF]
                ->Anims[(unsigned int)animid >> 8].mNumTags;
    for (int i = 0; i < n; i++)
    {
        cAdfDataSource* bank = cAnimDataBase_TheAnimDataBase->DataSources[(unsigned int)animid & 0xFF];
        tAdfTag* keys = bank->Tags;
        node->addTrigger(keys[bank->Anims[(unsigned int)animid >> 8].mTagIndex + i].mTagFrame * (1.0f / 30.0f), i);
    }
    if (seq->NumPlaying == 1)
    {
        float fadeTime = ((tAIAnimPlayAttr*)cAIAnimEventMap_getAnimPlayAttr(anim))->EmptySeqrBlendInTime;
        if (fadeTime != 0.0f)
        {
            nd->CurrentWeight = nd->TargetWeight = 0.0f;
            node->fadeWeight(1.0f, fadeTime);
        }
    }
    else if (blend != 0.0f)
    {
        cAnimSequence* match = 0;
        for (int i = 1; i < seq->NumPlaying; i++)
        {
            cAnimSequence* other = seq->getSequence(i);
            other->removeEndTrigger(0x3F);
            other->fadeOutAndExpire(blend);
            int type = ((tAIAnimPlayAttr*)cAIAnimEventMap_getAnimPlayAttr(anim))->UpdateRule;
            bool ok = other->SubAnims[0].AnimID == nd->SubAnims[0].AnimID
                      || (type != kAAU_FWD && type != kAAU_CYCLE && type != kAAU_HOLD_LAST);
            if (ok && other->SequenceID == nd->SequenceID && other->Mask == nd->Mask
                && other->IsFlipped == nd->IsFlipped)
            {
                if (rabXformEq_1F00(other->OrientationOffset, nd->OrientationOffset))
                    match = other;
            }
        }
        if (match != 0 && isDupSeqAllowed == 0)
        {
            for (int k = 0; k < 3; k++)
            {
                if (match->SubAnims[k].IsActive != 0)
                {
                    node->setSubAnim(k, match->SubAnims[k].AnimID);
                    node->setSubAnimTime(k, match->SubAnims[k].Time);
                    node->setSubAnimWeight(k, match->SubAnims[k].Weight);
                }
            }
            nd->CurrentWeight = nd->TargetWeight = match->CurrentWeight;
            if (match->CurrentWeight < 1.0f)
                node->fadeWeight(1.0f, blend * (1.0f - match->CurrentWeight));
            seq->expire(match);
        }
        else
        {
            nd->TargetWeight = 0.0f;
            nd->CurrentWeight = 0.0f;
            node->fadeWeight(1.0f, blend);
        }
    }
    return anim;
}
#endif

//100%
INCLUDE_ASM("animation/rideranimbase", cRiderAnimBase_updateAnimation);
#ifdef SKIP_ASM
extern "C" void cRiderAnimBase_setupAnimation(cRiderAnimBase* self, int a1);

/**
 * Advances every playing animation sequence by a time step and re-blends the rider's pose.
 *
 * For each of the 6 sequencers (Sequencer), calls updateRule (vtable slot 2) with the sequencer, the sequence and @p
 * timescale; the next pointer (Next) is read first so the call may expire the sequence. Then
 * cRiderAnimBase_setupAnimation (setupAnimation) with @p animMinParts.
 *
 * @param animMinParts  On Tour animMinParts: blend only the minimum parts
 * @param timescale  the time step (On Tour timescale)
 */
void cRiderAnimBase::updateAnimation(float timescale, int animMinParts)
{
    for (int i = 0; i < 6; i++)
    {
        cAnimSequence* node = Sequencer[i].getSequence(0);
        while (node)
        {
            cAnimSequence* next = node->Next;
            updateRule(&Sequencer[i], node, timescale);
            node = next;
        }
    }
    setupAnimation(animMinParts);
}
#endif

//100%
INCLUDE_ASM("animation/rideranimbase", cRiderAnimBase_expireAnimation);
#ifdef SKIP_ASM
/**
 * Expires every sequence that has reached its end trigger.
 *
 * Collects up to 32 (sequence, sequencer) pairs whose event 0x3F is set (tEventFlags_isSet1 on the sequence's Events),
 * then calls expireRule (vtable slot 3) on each. The release build drops On Tour's bound check on the 32-entry
 * list.
 */
void cRiderAnimBase::expireAnimation()
{
    tExpireInfo list[32];
    int n = 0;
    for (int i = 0; i < 6; i++)
    {
        cAnimSequence* node = Sequencer[i].getSequence(0);
        while (node)
        {
            if (node->Events.isSet1(0x3F) != 0)
            {
                (*(cAnimSequence**)&list[n].seq) = ((cAnimSequence*)node);
                list[n].seqr = &Sequencer[i];
                n++;
            }
            node = node->Next;
        }
    }
    for (int k = 0; k < n; k++)
    {
        expireRule(list[k].seqr, ((cAnimSequence*)list[k].seq));
    }
}
#endif

//100%
INCLUDE_ASM("animation/rideranimbase", cRiderAnimBase_setupAnimation);
#ifdef SKIP_ASM
extern "C" int cAnimSequencer_getAnimBlendFrames(void* seq, tAnimBlendFrame* out, int max);
extern "C" void func_0030F2B0(void* model, int count, tAnimBlendFrame* states, int a3);

/**
 * Blends the rider's model pose from the frames of all playing sequences.
 *
 * Fills a 64-entry frame array from each of the 6 sequencers (cAnimSequencer_getAnimBlendFrames, getAnimBlendFrames) and hands it to
 * func_0030F2B0 (On Tour cAnimModel::blend) on the model at +0x54.
 *
 * @param animMinParts  On Tour animMinParts: blend only the minimum parts
 */
void cRiderAnimBase::setupAnimation(int animMinParts)
{
    int n = 0;
    tAnimBlendFrame states[0x40];
    for (int i = 0; i < 6; i++)
    {
        n += cAnimSequencer_getAnimBlendFrames(&Sequencer[i], &states[n], 0x40 - n);
    }
    func_0030F2B0(AnimModel, n, states, animMinParts);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("animation/rideranimbase", cRiderAnimBase_getAIAnimFrame);
#ifdef SKIP_ASM
extern int kAnimIDInvalid_animation_view __asm__("kAnimIDInvalid_animation");



/**
 * Samples one frame of an AI animation on a scratch sequencer and returns its first blend state.
 *
 * Starts the anim on a local cAnimSequencer (cRiderAnimBase_onInput, no blend), sets sequence 0's track 0 time
 * (cAnimSequence_setSubAnimTime), gathers up to 64 states (cAnimSequencer_getAnimBlendFrames) and expires the scratch sequencer.
 *
 * Despite their names, @p startFrameTime is the clip and @p animid the time: On Tour's order is (anid, float
 * startFrameTime, tAnimID animid), and the int and the float travel in different registers.
 *
 * @param anim            the AI anim to sample (On Tour tAIAnimID anid)
 * @param startFrameTime  the clip to play (On Tour tAnimID animid); kAnimIDInvalid (-1) means the AI anim's own
 *                        clip, found from its index (mapAIDToGAD) in cGameAnimMap::TheGameAnimMap->GameAnimMap
 * @param animid          the time to sample, given to cAnimSequence_setSubAnimTime (On Tour startFrameTime)
 * @return the first 0x50-byte blend state (On Tour tAnimBlendFrame)
 */
// Samples anim at time t on a scratch sequencer and returns the first resulting state.
tAnimBlendFrame cRiderAnimBase::getAIAnimFrame(int anim, float startFrameTime, int animid)
{
    tAnimBlendFrame states[0x40];
    cAnimSequencer seq;
    seq.init();
    if (animid == kAnimIDInvalid_animation_view)
    {
        // GameAnimMap + gad, not GameAnimMap[gad]: the subscript puts the base first in the addu (retail: index
        // first).
        animid = *(cGameAnimMap::TheGameAnimMap->GameAnimMap + mapAIDToGAD(anim));
    }
    onInput(&seq, anim, animid, true, 0.0f, 0);
    seq.getSequence(0)->setSubAnimTime(0, startFrameTime);
    cAnimSequencer_getAnimBlendFrames(&seq, (tAnimBlendFrame*)states, 0x40);
    seq.expireAll();
    return states[0];
}
#endif

//100%
INCLUDE_ASM("animation/rideranimbase", cRiderAnimBase_getAIAnimDuration);
#ifdef SKIP_ASM
/**
 * Returns how long the clip behind an AI animation lasts, in seconds.
 *
 * mapAIDToGAD (vtable slot 4) gives the game anim for @p aid; kGAD_Invalid (none) returns 0. Otherwise the clip id
 * comes from cGameAnimMap::TheGameAnimMap->GameAnimMap and its length is (mNumAnimFrames - 1) / 30 from
 * cAnimDataBase_TheAnimDataBase.
 *
 * @param aid  the AI animation (On Tour aid)
 * @return the clip length in seconds, 0 when the anim has no clip
 */
float cRiderAnimBase::getAIAnimDuration(int aid) const
{
    int id = mapAIDToGAD(aid);
    if (id == kGAD_Invalid)
        return 0.0f;
    // GameAnimMap + gad, not GameAnimMap[gad]: the subscript puts the base first in the addu (retail: index
    // first).
    unsigned int animId = *(cGameAnimMap::TheGameAnimMap->GameAnimMap + id);
    cAdfDataSource* clip = cAnimDataBase_TheAnimDataBase->DataSources[animId & 0xFF];
    return (clip->Anims[animId >> 8].mNumAnimFrames - 1) * (1.0f / 30.0f);
}
#endif

//100%
INCLUDE_ASM("animation/rideranimbase", cRiderAnimBase_getAIAnimEventTime);
#ifdef SKIP_ASM
/**
 * Returns the time in seconds of tag number @p frame in the clip that AI anim @p anim plays, or -1 if it has fewer.
 *
 * Maps the AI anim to a game animation with mapAIDToGAD (vtable slot 4; 0 when that gives kGAD_Invalid), then
 * through the map (GameAnimMap) of cGameAnimMap::TheGameAnimMap to a bank and clip of cAnimDataBase_TheAnimDataBase.
 * The clip's tAdfAnimHeader holds the first tag (mTagIndex) and tag count (mNumTags); tag frames come from the bank's
 * Tags table, converted at 30 frames per second. ai/computer uses tags 1 and 2 as trick markers.
 *
 * @param anim  the AI anim id
 * @param frame  the tag number in the clip
 * @return the tag's time in seconds, -1 when the clip has no such tag, 0 when the anim has no game animation
 */
float cRiderAnimBase::getAIAnimEventTime(int anim, int frame) const
{
    int id = mapAIDToGAD(anim);
    if (id == kGAD_Invalid)
        return 0.0f;
    // GameAnimMap + gad, not GameAnimMap[gad]: the subscript puts the base first in the addu (retail: index
    // first).
    unsigned int mapEntry = *(cGameAnimMap::TheGameAnimMap->GameAnimMap + id);
    cAdfDataSource* clip = cAnimDataBase_TheAnimDataBase->DataSources[mapEntry & 0xFF];
    float frameTime;
    if (frame < clip->Anims[mapEntry >> 8].mNumTags)
    {
        tAdfTag* keys = clip->Tags;
        frameTime = keys[clip->Anims[mapEntry >> 8].mTagIndex + frame].mTagFrame * (1.0f / 30.0f);
    }
    else
    {
        frameTime = -1.0f;
    }
    return frameTime;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("animation/rideranimbase", cRiderAnimBase_play);
#ifdef SKIP_ASM
/**
 * Starts an AI animation on its sequencer slot and records it as that slot's current anim.
 *
 * Maps @p anim through mapAIDToGAD (vtable slot 4); the result kGAD_Invalid means it has no animation. A negative
 * @p blend takes the anim's default blend-in time from its event-map record (cAIAnimEventMap_getAnimPlayAttr()[4]),
 * whose [3] also gives the sequencer slot; cRiderAnimBase_onInput starts the clip there with the slot's constant
 * from kSequencerPriority (3, 2, 1, 0, 0, 0).
 *
 * @param anim   the AI anim to play (On Tour tAIAnimID anid)
 * @param flags  nonzero allows a duplicate sequence: a matching playing sequence then does not hand over its
 *               tracks (On Tour isDupSeqAllowed)
 * @param blend  blend-in time in seconds; negative for the anim's default
 * @return the started AI anim (also stored in CurrentAnimID[slot]), or kAID_Invalid when it has no animation
 */
int cRiderAnimBase::play(int anim, bool flags, float blend)
{
    int id = mapAIDToGAD(anim);
    if (id == kGAD_Invalid)
        return kAID_Invalid;
    if (blend < 0.0f)
    {
        blend = ((tAIAnimPlayAttr*)cAIAnimEventMap_getAnimPlayAttr(anim))->BlendInTime;
    }
    // GameAnimMap + gad, not GameAnimMap[gad]: the subscript puts the base first in the addu (retail: index
    // first).
    int animId = *(cGameAnimMap::TheGameAnimMap->GameAnimMap + id);
    int slot = ((tAIAnimPlayAttr*)cAIAnimEventMap_getAnimPlayAttr(anim))->SequencerID;
    return CurrentAnimID[slot] = onInput(&Sequencer[slot], anim, animId, flags,
            blend, kSequencerPriority[slot]);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("animation/rideranimbase", cRiderAnimBase_playFromAnimID);
#ifdef SKIP_ASM
/**
 * Plays a specific animation clip under an AI animation id, on that animation's sequencer.
 *
 * The sequencer is attribute word 3; a negative @p blend takes attribute word 4. Calls cRiderAnimBase_onInput with
 * duplicates allowed and the sequencer's priority from kSequencerPriority, and stores the result as the sequencer's current AI
 * anim (+slot * 4). cAIAnimEventMap_getAnimPlayAttr returns the anim's whole attribute record (On Tour release:
 * cAIAnimEventMap::getAnimPlayAttr): word 0 is the category, 1 the update rule, 3 the sequencer and 4 the default
 * blend-in time (On Tour debug: getCategory, getUpdateRule, getSequencerID, getBlendInTime).
 *
 * @param anim  the AI animation (On Tour anid)
 * @param animid  the clip to play: bank in the low byte, clip above it (On Tour tAnimID animid)
 * @param blend  the blend-in time in seconds; negative uses the anim's default (On Tour blendIn)
 */
void cRiderAnimBase::playFromAnimID(tAIAnimID anim, int animid, float blend)
{
    int slot = ((tAIAnimPlayAttr*)cAIAnimEventMap_getAnimPlayAttr(anim))->SequencerID;
    if (blend < 0.0f)
    {
        blend = ((tAIAnimPlayAttr*)cAIAnimEventMap_getAnimPlayAttr(anim))->BlendInTime;
    }
    CurrentAnimID[slot] = onInput(&Sequencer[slot], anim, animid, true, blend, kSequencerPriority[slot]);
}
#endif

//100%
INCLUDE_ASM("animation/rideranimbase", cRiderAnimBase_getCurrentAnimID__FPvi);
#ifdef SKIP_ASM
/**
 * Returns the AI animation a rider sequencer is currently playing.
 *
 * The current AI anim array starts at +0x0, one int per sequencer; 0x1B6 means none.
 *
 * @param i  the sequencer (On Tour tAIAnimSequencerID sid)
 * @return the current AI anim id
 */
int cRiderAnimBase::getCurrentAnimID(int i) const
{
    return CurrentAnimID[i];
}
#endif

//100%
INCLUDE_ASM("animation/rideranimbase", cRiderAnimBase_getCurrentAnimFramePercent);
#ifdef SKIP_ASM
/**
 * Returns how far the newest sequence of sequencer @p i has played: its first sub-animation's time over its length.
 *
 * Takes sequence 0 (cAnimSequencer_getSequence) of Sequencer[@p i] and divides its time (+0x8) by its total time
 * (+0x10). There is no check for an empty sequencer.
 *
 * @param i  the sequencer slot, 0-5
 * @return the fraction played, 0-1
 */
float cRiderAnimBase::getCurrentAnimFramePercent(int i) const
{
    cAnimSequencer* seqs = Sequencer;
    cAnimSequence* node = seqs[i].getSequence(0);
    return node->SubAnims[0].Time / node->SubAnims[0].TotalTime;
}
#endif

//100%
INCLUDE_ASM("animation/rideranimbase", cRiderAnimBase_isCurrentAnimEndFlag);
#ifdef SKIP_ASM
/**
 * Tells whether the animation a rider sequencer is playing has reached its end.
 *
 * Reads +0xC0 of cAnimSequencer_getSequence(&sequencers[@p i], 0) without a null check (the release build drops On
 * Tour's assert).
 *
 * @param i  the sequencer (On Tour tAIAnimSequencerID sid)
 * @return nonzero once the end event has fired
 */
int cRiderAnimBase::isCurrentAnimEndFlag(int i) const
{
    cAnimSequencer* seqs = Sequencer;
    return seqs[i].getSequence(0)->EndEvent;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("animation/rideranimbase", cRiderAnimBase_playInto);
#ifdef SKIP_ASM
struct cAnimSequence;

/**
 * Replaces sequence @p node with AI anim @p anim, carrying the old sequence's blend weight and fade over.
 *
 * Saves the node's CurrentWeight (+0x94), TargetWeight (+0x98) and WeightTimer (+0x9C, the fade time left), expires it
 * (cAnimSequencer_expire), plays @p anim with cRiderAnimBase_play(anim, 0, -1 = default blend), then gives the new
 * first sequence of @p seq the old current weight as both current and target weight and, if a fade was running,
 * restarts it with cAnimSequence_fadeWeight(old target, old time left).
 *
 * @param seq  the sequencer the sequence plays on
 * @param node  the sequence to replace
 * @param anim  the AI anim to play
 * @return @p anim
 */
int cRiderAnimBase::playInto(cAnimSequencer* seq, cAnimSequence* node, int anim)
{
    float currentWeight = node->CurrentWeight;
    float timeLeft = node->WeightTimer;
    float targetWeight = node->TargetWeight;
    seq->expire(node);
    play(anim, false, -1.0f);
    cAnimSequence* sequence = seq->getSequence(0);
    sequence->TargetWeight = currentWeight;
    sequence->CurrentWeight = currentWeight;
    if (timeLeft != 0.0f)
    {
        sequence->fadeWeight(targetWeight, timeLeft);
    }
    return anim;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("animation/rideranimbase", cRiderAnimBase_playBlendIn);
#ifdef SKIP_ASM
/**
 * Clears event bit 63 of sequence @p sequence's event flags (+0xB0) and plays AI anim @p anim with the default blend-in.
 *
 * The bit is cleared with tEventFlags_clear1 (the same clear-and-mark-changed operation as tEventFlags_clear); the anim starts
 * with cRiderAnimBase_play(anim, 0, -1). Unlike cRiderAnimBase_playInto the old sequence is left to blend out.
 *
 * @param sequencer  the sequencer the sequence plays on (unused)
 * @param sequence  the sequence (cAnimSequence) that ended
 * @param anim  the AI anim to play
 * @return the started AI anim (cRiderAnimBase_play's result)
 */
int cRiderAnimBase::playBlendIn(cAnimSequencer* sequencer, cAnimSequence* sequence, int anim)
{
    sequence->Events.clear1(0x3F);
    return play(anim, false, -1.0f);
}
#endif
