#include "common.h"
#include "vu0.h"
#include "eefpu.h"
#include "animation/mdfarchive.h"
#include "animation/animdatabase.h"
#include "vtable.h"
#include "animation/adfdatasource.h"
#include "render/ps2graphicsman.h"
#include "animation/animmodel.h"
#include "replay/bxreplayframe.h"
#include "render/graphicsman.h"

//100%
INCLUDE_ASM("animation/animmodel", cAnimModel_addModelPartLOD);
#ifdef SKIP_ASM
// PORT: operator_new__FUi is the game's tagged allocator (size, tag, flags, d); bound by asm label
// as operator new[] so the new-expressions below compute their destination before the call.
void* operator new[](unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");
extern char str_ModelVariant[];
extern "C" void MEM_fill(void* dst, int c, int n);

/**
 * Adds a model part (an MDF part header plus its data) to the model at one LOD and variant slot.
 *
 * Parts are matched by the header's signed byte at +0x52 (the part id). An existing part gets that LOD marked
 * used and refs[index] set to the header and its data (+0x60). A new part first gets four zeroed
 * "ModelVariant" ref arrays of numLodRefs entries, then its bone names, two more data tables, bone count, two
 * shorts from the header and refIndex = @p index; numParts is not bounds-checked.
 *
 * @param lod  LOD slot, 0-3
 * @param part  the part header (On Tour: tMdfModelHeader*), its data following at +0x60
 * @param index  variant slot in the LOD's ref array (On Tour: variant)
 */
void cAnimModel::addModelPartLOD(int lod, char* part, int index)
{
    char* data = part + 0x60;
    for (int i = 0; i < numParts; i++) {
        if (parts[i].id == *(signed char*)(part + 0x52)) {
            parts[i].lods[lod].used = 1;
            parts[i].lods[lod].refs[index].part = part;
            parts[i].lods[lod].refs[index].data = data;
            return;
        }
    }
    for (int k = 0; k < 4; k++) {
        parts[numParts].lods[k].refs = new (str_ModelVariant, 0, 0) sAnimModelLodRef[numLodRefs];
        MEM_fill(parts[numParts].lods[k].refs, 0, numLodRefs << 4);
    }
    parts[numParts].id = *(signed char*)(part + 0x52);
    parts[numParts].lods[lod].used = 1;
    parts[numParts].lods[lod].refs[index].part = part;
    parts[numParts].lods[lod].refs[index].data = data;
    parts[numParts].boneNames = data + *(int*)(part + 0x18);
    parts[numParts].MorphTargInfo = data + *(int*)(part + 0x2C);
    parts[numParts].HotSpots = data + *(int*)(part + 0x1C);
    parts[numParts].numBones = *(short*)(part + 0x4A);
    parts[numParts].NumHotSpots = *(short*)(part + 0x4E);
    parts[numParts].NumMorphTargs = *(short*)(part + 0x50);
    parts[numParts].refIndex = index;
    numParts++;
}
#endif

//100%
INCLUDE_ASM("animation/animmodel", cAnimModel_addTextureFile__FPvi);
#ifdef SKIP_ASM
struct sAnimModelList {
    char pad_0x00[0x60];
    int count;     // 0x60
    int items[1];  // 0x64
};

/**
 * Appends a texture file to the model's list: TextureFiles[NumTextureFiles++] = @p item (On Tour's count and 50-entry
 * array, here at +0x60 and +0x64, just before NumTextureRefs; no bounds check).
 *
 * cRider_loadRider calls it on the rider's mAnimModel for each 0x108-byte entry of its load list (mLoadList), passing
 * the entry's word at +0x104, then calls cAnimModel_compile.
 *
 * @param item  the texture file to add
 */
void cAnimModel::addTextureFile(int item)
{
    sAnimModelList* list = (sAnimModelList*)this;
    list->items[list->count++] = item;
}
#endif

//100%
INCLUDE_ASM("animation/animmodel", compareAnimModelPartIds);
#ifdef SKIP_ASM
/**
 * Compares two records by their first int: returns *self - *other (qsort-style comparator).
 *
 * cAnimModel_compile passes it to qsort to sort the model's 0x58-byte parts by sAnimModelPart::id.
 *
 * @param other  the second record
 * @return negative, zero or positive as the first int of @p self is below, equal to or above that of @p other
 */
extern "C" int compareAnimModelPartIds(void* self, void* other)
{
    return *(int*)self - *(int*)other;
}
#endif

//100%
INCLUDE_ASM("animation/animmodel", cAnimModel_setScale);
#ifdef SKIP_ASM
/**
 * Sets the model's scale vector unk_140 to (length, width, width, 1).
 *
 * cAnimModel_transform() scales the local bone positions by it, the skeleton build scales the second matrix
 * set by it and cAnimModel_render() passes its y to the draw call.
 *
 * @param lengthScale  scale along x
 * @param widthScale  scale along y and z
 */
void cAnimModel::setScale(float lengthScale, float widthScale)
{
    t4Vector scale;
    scale.x = lengthScale;
    scale.y = widthScale;
    scale.z = widthScale;
    scale.w = 1.0f;
    ScaleVect = scale;
}
#endif

INCLUDE_ASM("animation/animmodel", cAnimModel_compile);

//100%
INCLUDE_ASM("animation/animmodel", cAnimModel_enablePart);
#ifdef SKIP_ASM
/**
 * Enables model part number @p i: ORs the part's mask into the model's mask and marks LOD slot @p channel used.
 *
 * Does nothing when @p i > maxPartIndex, partIndex is null or partIndex[i] is negative (no such part). A negative
 * @p channel marks all four lods[] slots used. cAnimModel_disablePart is the reverse; ai/rider uses both to show and hide parts.
 *
 * @param i  the part number (index into partIndex)
 * @param channel  the LOD slot 0-3 to enable, or negative for all four
 */
void cAnimModel::enablePart(int i, int channel)
{
    if (i > maxPartIndex)
    {
        return;
    }
    if (partIndex == 0)
    {
        return;
    }
    int idx = partIndex[i];
    if (idx < 0)
    {
        return;
    }
    sAnimModelPart* animModelPart = &parts[idx];
    mask |= animModelPart->mask;
    if (channel < 0)
    {
        for (int k = 0; k < 4; k++)
        {
            animModelPart->lods[k].used = 1;
        }
    }
    else
    {
        animModelPart->lods[channel].used = 1;
    }
}
#endif

//100%
INCLUDE_ASM("animation/animmodel", cAnimModel_disablePart);
#ifdef SKIP_ASM
/**
 * Disables model part number @p i: clears the part's mask bits from the model's mask and its LOD slot @p channel.
 *
 * Does nothing when @p i > maxPartIndex, partIndex is null or partIndex[i] is negative. A negative @p channel clears
 * used on all four lods[] slots; a single slot is cleared alone, and if any other slot of the part is still used the
 * part's mask is OR'd back into the model's mask. Reverse of cAnimModel_enablePart.
 *
 * @param i  the part number (index into partIndex)
 * @param channel  the LOD slot 0-3 to disable, or negative for all four
 */
void cAnimModel::disablePart(int i, int channel)
{
    if (i > maxPartIndex)
    {
        return;
    }
    if (partIndex == 0)
    {
        return;
    }
    int idx = partIndex[i];
    if (idx < 0)
    {
        return;
    }
    sAnimModelPart* animModelPart = &parts[idx];
    mask &= ~animModelPart->mask;
    if (channel < 0)
    {
        for (int k = 0; k < 4; k++)
        {
            animModelPart->lods[k].used = 0;
        }
    }
    else
    {
        animModelPart->lods[channel].used = 0;
        for (int k = 0; k < 4; k++)
        {
            if (animModelPart->lods[k].used)
            {
                mask |= animModelPart->mask;
                break;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("animation/animmodel", cAnimModel_disableAllParts);
#ifdef SKIP_ASM
/**
 * Disables every part of the model: clears used on all four lods[] slots of each of the numParts parts and zeroes mask.
 */
void cAnimModel::disableAllParts()
{
    for (int j = 0; j < numParts; j++)
    {
        for (int k = 0; k < 4; k++)
        {
            parts[j].lods[k].used = 0;
        }
    }
    mask = 0;
}
#endif

//100%
INCLUDE_ASM("animation/animmodel", cAnimModel_isPartEnabled);
#ifdef SKIP_ASM
/**
 * Tells whether a model part is drawn at a given level of detail.
 *
 * @param i  the part id, looked up through partIndex (On Tour partID)
 * @param channel  the level of detail, 0-3 (On Tour lod)
 * @return the part's lods[channel].used flag, or 0 when the id is above maxPartIndex, there is no partIndex table or
 *         the id maps to no part
 */
int cAnimModel::isPartEnabled(int i, int channel)
{
    int idx;
    if (i > maxPartIndex || partIndex == 0 || (idx = partIndex[i]) < 0)
    {
        return 0;
    }
    return parts[idx].lods[channel].used;
}
#endif

//100%
INCLUDE_ASM("animation/animmodel", cAnimModel_setModelPartVariant);
#ifdef SKIP_ASM
/**
 * Picks which variant a model part shows and enables it at every level of detail.
 *
 * Ignores ids above maxPartIndex, a missing partIndex table or an unmapped id. Otherwise stores the variant in the
 * part's refIndex, ORs the part's mask into the model's mask and sets used on all four lods.
 *
 * @param i  the part id, looked up through partIndex (On Tour partID)
 * @param variant  the variant index (On Tour variant)
 */
void cAnimModel::setModelPartVariant(int i, int variant)
{
    if (i > maxPartIndex)
    {
        return;
    }
    if (partIndex == 0)
    {
        return;
    }
    int idx = partIndex[i];
    if (idx < 0)
    {
        return;
    }
    sAnimModelPart* animModelPart = &parts[idx];
    animModelPart->refIndex = variant;
    mask |= animModelPart->mask;
    for (int k = 0; k < 4; k++)
    {
        animModelPart->lods[k].used = 1;
    }
}
#endif

//100%
INCLUDE_ASM("animation/animmodel", cAnimModel_addAnimMinPart);
#ifdef SKIP_ASM
/**
 * Adds a part's bone mask to the model's second part mask (unk_158).
 *
 * The part number goes through partIndex without a range check. On Tour calls this addAnimMinPart, and its
 * blend() takes an animMinParts flag, so this is probably the set of parts blended in that mode.
 *
 * @param i  part number (On Tour: partID), mapped through partIndex
 */
void cAnimModel::addAnimMinPart(int i)
{
    sAnimModelPart* animModelPart = &parts[partIndex[i]];
    AnimMinPartsMask |= animModelPart->mask;
}
#endif

INCLUDE_ASM("animation/animmodel", func_0030ECD8);

//100%
INCLUDE_ASM("animation/animmodel", func_0030F2B0);
#ifdef SKIP_ASM
// Vector/quaternion with constructors (temps go straight into the return slot).
struct sAmQuat_F2B0
{
    float x, y, z, w;
    sAmQuat_F2B0() {}
    sAmQuat_F2B0(float ax, float ay, float az, float aw) { x = ax; y = ay; z = az; w = aw; }
} __attribute__((aligned(16)));

// Quaternion constructed w first.
struct sAmQuatW_F2B0 : sAmQuat_F2B0
{
    sAmQuatW_F2B0(float aw, float ax, float ay, float az) { w = aw; x = ax; y = ay; z = az; }
};

struct sAmXform_F2B0
{
    sAmQuat_F2B0 pos;
    sAmQuat_F2B0 rot;
};

// One animation layer (0x50 bytes): the clip key, its blend priority and weight, and the root transform.
struct sAnimLayer_F2B0
{
    unsigned int id;            // 0x00 low byte = bank (cAnimDataBase_TheAnimDataBase index), >> 8 = clip
    float time;                 // 0x04
    int priority;               // 0x08 a lower value starts a new blend pass
    float weight;               // 0x0C
    ulong mask;         // 0x10 bone/channel bits this layer may drive
    char pad18[0x8];
    sAmXform_F2B0 xf;           // 0x20 applied to root bones
    int unk_40;                 // 0x40 nonzero: per-bone remap, scale and swizzle from the bone info
    char pad44[0xC];
};

// One 0x14-byte clip header and one 8-byte channel entry (see cAdfDataSource_getFramePartData).
struct sAnimClip_F2B0
{
    int unk_00;
    int firstEntry;             // 0x04
    unsigned short numChannels; // 0x08
    unsigned short stride;      // 0x0A
    int unk_0C;
    int unk_10;
};

struct sAnimEntry_F2B0
{
    int offset;
    unsigned char part;         // 0x4 the channel's model part
    unsigned char slot;
    unsigned short size;
};

struct sAnimBank_F2B0
{
    char* unk_00;
    char* data;                 // 0x04
    sAnimClip_F2B0* clips;      // 0x08
    sAnimEntry_F2B0* entries;   // 0x0C
};

// One boneNames entry (0x50 bytes) as this function reads it.
struct sAmBoneInfo_F2B0
{
    char name[0x10];
    short unk_10;               // 0x10 -1: apply the layer's transform
    short unk_12;
    unsigned short flags;       // 0x14 1 = has position channels, 2 = has rotation channels
    short unk_16;               // 0x16 channel index used with layer->unk_40
    unsigned char swizzle[4];   // 0x18 source component per x, y, z, w; >= 4 = negated
    char pad1C[0x4];
    sAmQuat_F2B0 pos;           // 0x20 rest position
    sAmQuat_F2B0 rot;           // 0x30 rest rotation
    sAmQuat_F2B0 scale;         // 0x40
};

// One blend group: the bones it covers, each layer's weight in it, and its accumulated weight.
struct sAmGroup_F2B0
{
    ulong mask;         // 0x000
    float w[64];                // 0x008 per layer
    float acc;                  // 0x108
    float sum;                  // 0x10C
};


extern t4Vector t4vect_Origin;
extern "C" void MEM_fill(void* dst, int c, int n);
extern "C" void* MEM_copy(void* dst, const void* src, int n);
#ifdef HOST
// The definition's count is an int64_t: one 8-byte stack slot on i386.
extern "C" void cAdfDataSource_getFramePartData(void* bank, float* out, void* layer, int channel, int first,
                                                int64_t count);
#else
extern "C" void cAdfDataSource_getFramePartData(void* bank, float* out, void* layer, int channel, int first, int count);
#endif /* HOST */

// PORT: PS2-only VU0 macro-mode asm (quaternion product a * b).
static inline sAmQuat_F2B0 amQuatMul_F2B0(const sAmQuat_F2B0& a, const sAmQuat_F2B0& b)
{
#if EE_INLINE_ASM
    sAmQuat_F2B0 r;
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
    sAmQuat_F2B0 r;
    *(t4Vector*)&r = QuatMul(*(const t4Vector*)&a, *(const t4Vector*)&b);
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (a - b).
static inline sAmQuat_F2B0 amSub_F2B0(const sAmQuat_F2B0& a, const sAmQuat_F2B0& b)
{
#if EE_INLINE_ASM
    sAmQuat_F2B0 r;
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
    sAmQuat_F2B0 r;
    *(t4Vector*)&r = Vec4Sub(*(const t4Vector*)&a, *(const t4Vector*)&b);
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (a + b).
static inline sAmQuat_F2B0 amAdd_F2B0(const sAmQuat_F2B0& a, const sAmQuat_F2B0& b)
{
#if EE_INLINE_ASM
    sAmQuat_F2B0 r;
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
    sAmQuat_F2B0 r;
    *(t4Vector*)&r = Vec4Add(*(const t4Vector*)&a, *(const t4Vector*)&b);
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (v rotated by quaternion q).
static inline sAmQuat_F2B0 amRot_F2B0(const sAmQuat_F2B0& q, const sAmQuat_F2B0& v)
{
#if EE_INLINE_ASM
    sAmQuat_F2B0 r;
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
    sAmQuat_F2B0 r;
    *(t4Vector*)&r = QuatRotate(*(const t4Vector*)&q, *(const t4Vector*)&v);
    return r;
#endif /* EE_INLINE_ASM */
}

// v transformed by xf: a direction (w == 0) is only rotated, a point is rotated about t4vect_Origin and moved.
static inline sAmQuat_F2B0 amTransform_F2B0(const sAmXform_F2B0& xf, const sAmQuat_F2B0& v)
{
    if (v.w == 0.0f)
        return amRot_F2B0(xf.rot, v);
    return amAdd_F2B0(amRot_F2B0(xf.rot, amSub_F2B0(v, *(const sAmQuat_F2B0*)&t4vect_Origin)), xf.pos);
}

// PORT: PS2-only VU0/MMI asm. Per component of a (x, y, z): s = an approximation of sin, c = the matching
// cos (sqrt(1 - s*s) with the sign fixed up).
static inline void amSinCos_F2B0(const sAmQuat_F2B0& a, sAmQuat_F2B0& s, sAmQuat_F2B0& c)
{
#if EE_INLINE_ASM
    float t;
    __asm__(
        "lqc2       $vf3, %3\n"
        "vaddw.xyz  $vf4, $vf0, $vf0w\n"
        "vabs.xyz   $vf6, $vf3\n"
        "vftoi0.xyzw $vf8, $vf3\n"
        "vadd.xyz   $vf7, $vf3, $vf6\n"
        "qmfc2.ni   $4, $vf8\n"
        "vftoi0.xyz $vf6, $vf4\n"
        "qmfc2.ni   $5, $vf7\n"
        "pceqw      $5, $5, $0\n"
        "paddw      $4, $4, $5\n"
        "psraw      $5, $4, 1\n"
        "qmtc2.ni   $5, $vf7\n"
        "qmfc2.ni   $2, $vf6\n"
        "paddw      $2, $2, $4\n"
        "vitof0.xyzw $vf7, $vf7\n"
        "psllw      $4, $4, 15\n"
        "psllw      $4, $4, 15\n"
        "pceqw      $5, $4, $0\n"
        "vsuba.xyz  ACC, $vf3, $vf7\n"
        "vmsubw.xyz $vf3, $vf7, $vf0w\n"
        "pcgtw      $4, $4, $0\n"
        "por        $4, $4, $5\n"
        "vsubaw.xyz ACC, $vf3, $vf0w\n"
        "vmsubw.xyz $vf5, $vf4, $vf0w\n"
        "psllw      $2, $2, 15\n"
        "psllw      $2, $2, 15\n"
        "vmul.xyz   $vf5, $vf5, $vf3\n"
        "vsub.xyz   $vf9, $vf0, $vf5\n"
        "vmula.xyz  ACC, $vf9, $vf5\n"
        "vmaddw.xyz $vf10, $vf4, $vf0w\n"
        "qmfc2.ni   $5, $vf9\n"
        "pand       $5, $5, $4\n"
        "qmfc2.ni   $3, $vf5\n"
        "pnor       $4, $4, $0\n"
        "pand       $4, $4, $3\n"
        "por        $5, $5, $4\n"
        "sq         $5, %0\n"
        "sqc2       $vf10, %1\n"
        "lwc1       %2, 0+%1\n"
        "sqrt.s     %2, %2\n"
        "swc1       %2, 0+%1\n"
        "lwc1       %2, 4+%1\n"
        "sqrt.s     %2, %2\n"
        "swc1       %2, 4+%1\n"
        "lwc1       %2, 8+%1\n"
        "sqrt.s     %2, %2\n"
        "swc1       %2, 8+%1\n"
        "lqc2       $vf3, %1\n"
        "pceqw      $5, $2, $0\n"
        "pcgtw      $2, $2, $0\n"
        "por        $2, $2, $5\n"
        "vsub.xyz   $vf4, $vf0, $vf3\n"
        "qmfc2.ni   $5, $vf3\n"
        "pand       $5, $5, $2\n"
        "pnor       $2, $2, $0\n"
        "qmfc2.ni   $3, $vf4\n"
        "pand       $2, $2, $3\n"
        "por        $5, $5, $2\n"
        "sq         $5, %1\n"
        : "=m"(s), "=m"(c), "=&f"(t)
        : "m"(a)
        : "$2", "$3", "$4", "$5", "memory");
#else
    // PORT: the VU0 / MMI code's math, lane by lane on x, y and z: n = a truncated (vftoi0, saturating), less 1 where
    // a + |a| is +0.0 (a <= 0); r = a - 2 (n >> 1), in [0, 2] while |a| < 2^24; s = r (2 - r), or (r - 2) r where bit 1
    // of n is set; c = sqrt(1 - s * s) (sqrt.s takes |x|), or 0 - c where bit 1 of n + 1 is set; each step rounded as
    // the VU rounds it. The asm's w lanes are left-over VU register contents (callers read x, y, z); the host writes 0.
    const float* in = &a.x;
    float* so = &s.x;
    float* co = &c.x;
    for (int i = 0; i < 3; i++) {
        float x = in[i];
        float nonNeg = x + __builtin_fabsf(x);
        unsigned int nonNegBits;
        __builtin_memcpy(&nonNegBits, &nonNeg, 4);
        int whole = x >= 2147483648.0f ? 0x7FFFFFFF : x <= -2147483648.0f ? (int)0x80000000u : (int)x;
        unsigned int n = (unsigned int)whole - (nonNegBits == 0 ? 1u : 0u);
        float half = (float)((int)n >> 1);
        float acc = x - half;
        float r = acc - half;
        float rm1 = r - 1.0f;
        float lo = (rm1 - 1.0f) * r;            // (r - 2) r, <= 0
        float hi = 0.0f - lo;                   // r (2 - r)
        float sq = hi * lo;
        float cs = SqrtF(__builtin_fabsf(sq + 1.0f));
        so[i] = (n & 2u) == 0 ? hi : lo;
        co[i] = ((n + 1u) & 2u) == 0 ? cs : 0.0f - cs;
    }
    s.w = 0.0f;
    c.w = 0.0f;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm: d = d * (1 - t) + v * t.
static inline void amLerp_F2B0(sAmQuat_F2B0* d, const sAmQuat_F2B0* v, float t)
{
#if EE_INLINE_ASM
    int tmp;
    __asm__ __volatile__(
        "mfc1       %0, %3\n"
        "lqc2       $vf4, 0x0(%1)\n"
        "qmtc2.ni   %0, $vf3\n"
        "lqc2       $vf5, 0x0(%2)\n"
        "vmulaw.xyzw ACC, $vf4, $vf0w\n"
        "vmsubax.xyzw ACC, $vf4, $vf3x\n"
        "vmaddx.xyzw $vf4, $vf5, $vf3x\n"
        "sqc2       $vf4, 0x0(%1)\n"
        : "=&r"(tmp)
        : "r"(d), "r"(v), "f"(t)
        : "memory");
#else
    int tmp;
    // PORT: d = d * 1 - d * t + v * t on all four lanes, each step rounded as the VU's ACC chain rounds it.
    float* dp = &d->x;
    const float* vp = &v->x;
    for (int i = 0; i < 4; i++) {
        float acc = dp[i] - dp[i] * t;
        dp[i] = acc + vp[i] * t;
    }
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0/MMI inline asm: d = normalize(d * (1 - t) + v' * t), v' = v negated when dot(d, v) < 0.
static inline void amNlerp_F2B0(sAmQuat_F2B0* d, const sAmQuat_F2B0* v, float t)
{
#if EE_INLINE_ASM
    int tmp, sign;
    __asm__ __volatile__(
        "mfc1       %0, %4\n"
        "lqc2       $vf4, 0x0(%2)\n"
        "qmtc2.ni   %0, $vf3\n"
        "lqc2       $vf5, 0x0(%3)\n"
        "vaddw.x    $vf6, $vf0, $vf0w\n"
        "vmul.xyzw  $vf7, $vf4, $vf5\n"
        "vadday.x   ACC, $vf7, $vf7y\n"
        "vmaddaz.x  ACC, $vf6, $vf7z\n"
        "vmaddw.x   $vf7, $vf6, $vf7w\n"
        "qmfc2.ni   %0, $vf7\n"
        "lui        %1, 0x8000\n"
        "and        %1, %1, %0\n"
        "pextlw     %1, %1, %1\n"
        "pextlw     %1, %1, %1\n"
        "qmfc2.ni   %0, $vf5\n"
        "pxor       %0, %0, %1\n"
        "qmtc2.ni   %0, $vf5\n"
        "vmulaw.xyzw ACC, $vf4, $vf0w\n"
        "vmsubax.xyzw ACC, $vf4, $vf3x\n"
        "vmaddx.xyzw $vf3, $vf5, $vf3x\n"
        "vaddw.x    $vf6, $vf0, $vf0w\n"
        "vmul.xyzw  $vf4, $vf3, $vf3\n"
        "vadday.x   ACC, $vf4, $vf4y\n"
        "vmaddaz.x  ACC, $vf6, $vf4z\n"
        "vmaddw.x   $vf4, $vf6, $vf4w\n"
        "vrsqrt     Q, $vf0w, $vf4x\n"
        "vwaitq\n"
        "vmulq.xyzw $vf5, $vf3, Q\n"
        "sqc2       $vf5, 0x0(%2)\n"
        : "=&r"(tmp), "=&r"(sign)
        : "r"(d), "r"(v), "f"(t)
        : "memory");
#else
    int tmp, sign;
    // PORT: dot(d, v) over four lanes in the VU's order; when its sign bit is set (-0.0 too), all four of v's sign bits
    // are flipped (the MMI mask). Then d = (d - d * t + v * t) * (1 / sqrt(that sum's four-lane length squared)).
    float* dp = &d->x;
    const float* vp = &v->x;
    float dot = dp[0] * vp[0] + dp[1] * vp[1] + dp[2] * vp[2] + dp[3] * vp[3];
    unsigned int flip;
    __builtin_memcpy(&flip, &dot, 4);
    flip &= 0x80000000u;
    float mix[4];
    for (int i = 0; i < 4; i++) {
        unsigned int bits;
        __builtin_memcpy(&bits, &vp[i], 4);
        bits ^= flip;
        float vi;
        __builtin_memcpy(&vi, &bits, 4);
        float acc = dp[i] - dp[i] * t;
        mix[i] = acc + vi * t;
    }
    float len2 = mix[0] * mix[0] + mix[1] * mix[1] + mix[2] * mix[2] + mix[3] * mix[3];
    float q = 1.0f / SqrtF(len2);
    for (int i = 0; i < 4; i++)
        dp[i] = mix[i] * q;
#endif /* EE_INLINE_ASM */
}

struct sAmFloat4_F2B0
{
    float f[4];
};

// Component k of q (k = 0..3), or -component (k - 4) for k >= 4.
static inline float amSwizzle_F2B0(const sAmFloat4_F2B0* q, const unsigned char& k)
{
    if (k < 4)
        return q->f[k];
    return -q->f[k - 4];
}

// The bank of a layer's clip: banks (cAnimDataBase_TheAnimDataBase) is indexed by the id's low byte.
#define BANK_F2B0(banks, id) ((sAnimBank_F2B0*)(banks)->DataSources[(id) & 0xFF])

// Reads channel k of a layer's clip.
static inline void GetPart_F2B0(cAnimDataBase* banks, float* out, sAnimLayer_F2B0* r, int k, int cnt)
{
    cAdfDataSource_getFramePartData(BANK_F2B0(banks, (unsigned char)r->id), out, r, k, 0, cnt);
}

/**
 * Blends animation layers into the model's local pose (localPos, localRot) and its morph channels.
 *
 * Layers are taken in order; a layer with a lower priority than the one before closes the current pass. Bones the
 * layers share are split into groups, so that each group's weights add up separately; weights under 0.03 count as 0 and
 * those from 0.97 as 1. Bones and channels no layer drove fall back to the rest pose and to 0.
 *
 * On Tour: cAnimModel::blend(int numFrames, const tAnimBlendFrame* frames, bool animMinParts).
 *
 * @param self  the model
 * @param nLayers  the number of layers
 * @param layers  the layers (tAnimBlendFrame), highest priority first
 * @param useMask2  nonzero: only the parts in AnimMinPartsMask
 */
extern "C" void func_0030F2B0(cAnimModel* self, int nLayers, sAnimLayer_F2B0* layers, int useMask2)
{
    sAmQuat_F2B0 tmpPos;
    sAmQuat_F2B0 tmpRot;
    float chan[0x80];
    float remap[0x80];
    float data[0x80];
    int rotDone[0x40];
    int posDone[0x40];
    int chanDone[8];
    sAmGroup_F2B0 groups[0x40];
    cAnimDataBase* banks = cAnimDataBase_TheAnimDataBase;
    int nGroups;

    MEM_fill(rotDone, 0, sizeof(rotDone));
    nGroups = 1;
    MEM_fill(posDone, 0, sizeof(posDone));
    MEM_fill(chanDone, 0, sizeof(chanDone));
    groups[0].mask = (ulong)-1;
    groups[0].acc = 0.0f;
    groups[0].sum = 0.0f;
    int pri = layers->priority;

    for (int i = 0; i < nLayers; i++)
    {
        sAnimLayer_F2B0* r = &layers[i];
        if (r->weight < 0.03f)
        {
            for (int g = 0; g < nGroups; g++)
                groups[g].w[i] = 0.0f;
            continue;
        }
        if (r->priority < pri)
        {
            for (int g = 0; g < nGroups; g++)
            {
                groups[g].acc += (1.0f - groups[g].acc) * groups[g].sum;
                if (groups[g].acc > 1.0f)
                    groups[g].acc = 1.0f;
                groups[g].sum = 0.0f;
            }
            pri = r->priority;
        }

        ulong m = 0;
        sAnimBank_F2B0* bank = BANK_F2B0(banks, r->id);
        int n = bank->clips[r->id >> 8].numChannels;
        for (int k = 0; k < n; k++)
        {
            int part = bank->entries[bank->clips[r->id >> 8].firstEntry + k * bank->clips[r->id >> 8].stride].part;
            if (part <= self->maxPartIndex)
            {
                int idx = self->partIndex[part];
                if (idx >= 0)
                {
                    sAnimModelPart* pt = &self->parts[idx];
                    m |= pt->mask;
                }
            }
        }
        m &= self->mask;
        m &= r->mask;
        if (useMask2)
            m &= self->AnimMinPartsMask;

        int ng = nGroups;
        for (int g = 0; g < ng; g++)
        {
            ulong gm = groups[g].mask;
            ulong in = gm & m;
            ulong out = gm & ~m;
            if (in == 0)
            {
                groups[g].mask = out;
                groups[g].w[i] = 0.0f;
            }
            else
            {
                if (out != 0)
                {
                    groups[nGroups].mask = out;
                    groups[nGroups].acc = groups[g].acc;
                    groups[nGroups].sum = groups[g].sum;
                    groups[nGroups].w[i] = 0.0f;
                    if (i != 0)
                        MEM_copy(groups[nGroups].w, groups[g].w, i * 4);
                    nGroups++;
                }
                groups[g].mask = in;
                groups[g].sum += r->weight;
                float f = (1.0f - groups[g].acc) * r->weight / groups[g].sum;
                if (f < 0.03f)
                    f = 0.0f;
                else if (f >= 0.97f)
                    f = 1.0f;
                groups[g].w[i] = f;
            }
        }
    }

    for (int g = 0; g < nGroups; g++)
    {
        for (int i = 0; i < nLayers; i++)
        {
            float w = groups[g].w[i];
            if (w == 0.0f)
                continue;
            sAnimLayer_F2B0* r = &layers[i];
            int n = BANK_F2B0(banks, r->id)->clips[r->id >> 8].numChannels;
            for (int k = 0; k < n; k++)
            {
                sAnimBank_F2B0* bank = BANK_F2B0(banks, r->id);
                sAnimClip_F2B0* clip = &bank->clips[r->id >> 8];
                int part = bank->entries[clip->firstEntry + k * clip->stride].part;
                if (part > self->maxPartIndex)
                    continue;
                int idx = self->partIndex[part];
                if (idx < 0)
                    continue;
                sAnimModelPart* pt = &self->parts[idx];
                ulong gm = groups[g].mask;
                if ((pt->mask & gm) == 0)
                    continue;

                int cnt = pt->NumMorphTargs;
                int ch = pt->PartMorphIndex;
                if (cnt != 0 && (int)((gm >> (self->numBones + ch)) & 1))
                {
                    float* dst;
                    int off = pt->PartMorphOffset;
                    // MorphChannels: the model's channel values; PartMorphOffset is this part's first one
                    if (w == 1.0f)
                        dst = &self->MorphChannels[off];
                    else
                        dst = &chan[off];
                    if (r->unk_40 != 0)
                    {
                        GetPart_F2B0(banks, remap, r, k, cnt);
                        for (int j = 0; j < cnt; j++)
                            dst[j] = remap[((int*)pt->MorphTargInfo)[j]];
                    }
                    else
                    {
                        GetPart_F2B0(banks, dst, r, k, cnt);
                    }
                    if (w == 1.0f)
                    {
                        chanDone[ch] = 1;
                    }
                    else
                    {
                        // PORT: int arithmetic gives the target's offset-first addu.
                        float* d = (float*)((off << 2) + (int)self->MorphChannels);
                        float iw = 1.0f - w;
                        for (int j = 0; j < cnt; j++)
                            d[j] = iw * d[j] + w * dst[j];
                    }
                }

                if (pt->numBones > 0)
                    GetPart_F2B0(banks, data, r, k, 0x80);

                int first = pt->firstBone;
                sAmBoneInfo_F2B0* info = (sAmBoneInfo_F2B0*)pt->boneNames;
                for (int b = first; b < first + pt->numBones; b++, info++)
                {
                    if (((groups[g].mask >> b) & 1) == 0)
                        continue;
                    int c;
                    if (r->unk_40 != 0)
                        c = self->boneChannelIndex[info->unk_16 + first];
                    else
                        c = self->boneChannelIndex[b];
                    c -= self->boneChannelIndex[first];

                    if (info->flags & 1)
                    {
                        sAmQuat_F2B0* pos;
                        if (w == 1.0f)
                            pos = (sAmQuat_F2B0*)&self->localPos[b];
                        else
                            pos = &tmpPos;
                        pos->x = data[c];
                        pos->y = data[c + 1];
                        pos->z = data[c + 2];
                        pos->w = 1.0f;
                        c += 3;
                        if (r->unk_40 != 0)
                            *pos = sAmQuat_F2B0(pos->x * info->scale.x, pos->y * info->scale.y,
                                                pos->z * info->scale.z, info->scale.w);
                        if (info->unk_10 == -1)
                            *pos = amTransform_F2B0(r->xf, *pos);
                        if (w == 1.0f)
                            posDone[b] = 1;
                        else
                            amLerp_F2B0((sAmQuat_F2B0*)&self->localPos[b], pos, w);
                    }

                    if (info->flags & 2)
                    {
                        sAmQuat_F2B0* rot;
                        if (w == 1.0f)
                            rot = (sAmQuat_F2B0*)&self->localRot[b];
                        else
                            rot = &tmpRot;
                        {
                            float* v = &data[c];
                            sAmQuat_F2B0 a(v[0], v[1], v[2], 0.0f);
                            sAmQuat_F2B0 s, cs;
                            amSinCos_F2B0(a, s, cs);
                            float qw = s.x * s.y * s.z;
                            float qy = s.x * s.y * cs.z;
                            float qz = s.x * cs.y;
                            float qx = cs.x;
                            rot->x = qx;
                            rot->y = qy;
                            rot->z = qz;
                            rot->w = qw;
                        }
                        if (r->unk_40 != 0)
                        {
                            // The four components are read from *rot itself.
#define SWIZZLED(k) amSwizzle_F2B0((const sAmFloat4_F2B0*)rot, info->swizzle[k])
                            *rot = sAmQuatW_F2B0(SWIZZLED(3), SWIZZLED(0), SWIZZLED(1), SWIZZLED(2));
#undef SWIZZLED
                        }
                        if (info->unk_10 == -1)
                            *rot = amQuatMul_F2B0(r->xf.rot, *rot);
                        if (w == 1.0f)
                            rotDone[b] = 1;
                        else
                            amNlerp_F2B0((sAmQuat_F2B0*)&self->localRot[b], rot, w);
                    }
                }
            }
        }
    }

    for (int g = 0; g < self->numParts; g++)
    {
        // PORT: pointer arithmetic through int (offset-first addu).
        sAmBoneInfo_F2B0* info =
            (sAmBoneInfo_F2B0*)((sAnimModelPart*)(g * (int)sizeof(sAnimModelPart) + (int)self->parts))->boneNames;
        for (int j = 0; j < ((sAnimModelPart*)(g * (int)sizeof(sAnimModelPart) + (int)self->parts))->numBones; j++)
        {
            int b = j + ((sAnimModelPart*)(g * (int)sizeof(sAnimModelPart) + (int)self->parts))->firstBone;
            if (posDone[b] == 0)
                *(sAmQuat_F2B0*)((b << 4) + (int)self->localPos) = info[j].pos;
            if (rotDone[b] == 0)
                *(sAmQuat_F2B0*)((b << 4) + (int)self->localRot) = info[j].rot;
        }
        sAnimModelPart* pt = (sAnimModelPart*)(g * (int)sizeof(sAnimModelPart) + (int)self->parts);
        if (pt->PartMorphIndex >= 0 && chanDone[pt->PartMorphIndex] == 0)
            MEM_fill(&self->MorphChannels[pt->PartMorphOffset], 0, pt->NumMorphTargs * 4);
    }
}
#endif

//100%
INCLUDE_ASM("animation/animmodel", cAnimModel_setSkelMatrix);
#ifdef SKIP_ASM
/**
 * Builds one bone's skeleton matrices from its pose with VU0 macro code.
 *
 * Converts the pose's rotation quaternion (+0x00) into rows 0-2 and its position (+0x10) into row 3 of unk_030[@p i],
 * then writes unk_034[@p i] as that matrix with each row scaled by the matching component of the model's +0x140 scale
 * vector.
 *
 * @param i  the bone index (On Tour boneidx)
 * @param animModelBone  the bone's pose: rotation quaternion then position (On Tour const tPose& pose)
 */
// PORT: PS2-only VU0 macro-mode asm. Builds bone matrix unk_030[i] from the bone's quaternion
// (rot, rows 0-2) and position (pos, row 3), then unk_034[i] = unk_030[i] with each row scaled
// by the matching component of unk_140.
// PORT: index-first (int) address arithmetic (pointer in int).
void cAnimModel::setSkelMatrix(int i, sAnimModelBone* animModelBone)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        ".set push\n"
        ".set noreorder\n"
        "lqc2       $vf4, 0x10(%0)\n"
        "lqc2       $vf3, 0x0(%0)\n"
        "vaddw.xyz  $vf1, $vf0, $vf0w\n"
        "vadd.xyz   $vf5, $vf4, $vf4\n"
        "vsub.w     $vf10, $vf10, $vf10\n"
        "vsub.w     $vf11, $vf11, $vf11\n"
        "vsub.w     $vf12, $vf12, $vf12\n"
        "vmul.xyz   $vf6, $vf5, $vf4\n"
        "vmulw.xyz  $vf7, $vf5, $vf4w\n"
        "vopmula.xyz ACC, $vf5, $vf4\n"
        "vmadd.xyz  $vf8, $vf0, $vf0\n"
        "vsubay.x   ACC, $vf1, $vf6y\n"
        "vmsubz.x   $vf10, $vf1, $vf6z\n"
        "vsubaz.y   ACC, $vf1, $vf6z\n"
        "vmsubx.y   $vf11, $vf1, $vf6x\n"
        "vsubax.z   ACC, $vf1, $vf6x\n"
        "vmsuby.z   $vf12, $vf1, $vf6y\n"
        "vaddaz.y   ACC, $vf0, $vf8z\n"
        "vmaddz.y   $vf10, $vf1, $vf7z\n"
        "vaddax.z   ACC, $vf0, $vf8x\n"
        "vmaddx.z   $vf11, $vf1, $vf7x\n"
        "vaddax.y   ACC, $vf0, $vf8x\n"
        "vmsubx.y   $vf12, $vf1, $vf7x\n"
        "vadday.z   ACC, $vf0, $vf8y\n"
        "vmsuby.z   $vf10, $vf1, $vf7y\n"
        "vaddaz.x   ACC, $vf0, $vf8z\n"
        "vmsubz.x   $vf11, $vf1, $vf7z\n"
        "vadday.x   ACC, $vf0, $vf8y\n"
        "vmaddy.x   $vf12, $vf1, $vf7y\n"
        "sqc2       $vf3, 0x30(%1)\n"
        "sqc2       $vf10, 0x0(%1)\n"
        "sqc2       $vf11, 0x10(%1)\n"
        "sqc2       $vf12, 0x20(%1)\n"
        ".set pop\n"
        :
        : "r"(animModelBone), "r"((t4Matrix*)((i << 6) + (int)SkelMatrices))
        : "memory");
#else
    QuatPosToMat4Volatile(&SkelMatrices[i], animModelBone->rot, animModelBone->pos);
#endif /* EE_INLINE_ASM */
#if EE_INLINE_ASM
    __asm__ __volatile__(
        ".set push\n"
        ".set noreorder\n"
        "lqc2       $vf1, 0x140(%2)\n"
        "lqc2       $vf4, 0x0(%0)\n"
        "lqc2       $vf5, 0x10(%0)\n"
        "lqc2       $vf6, 0x20(%0)\n"
        "lqc2       $vf7, 0x30(%0)\n"
        "vmulx.xyzw $vf8, $vf4, $vf1x\n"
        "vmuly.xyzw $vf9, $vf5, $vf1y\n"
        "vmulz.xyzw $vf10, $vf6, $vf1z\n"
        "vmulw.xyzw $vf11, $vf7, $vf1w\n"
        "sqc2       $vf8, 0x0(%1)\n"
        "sqc2       $vf9, 0x10(%1)\n"
        "sqc2       $vf10, 0x20(%1)\n"
        "sqc2       $vf11, 0x30(%1)\n"
        ".set pop\n"
        :
        : "r"((t4Matrix*)((i << 6) + (int)SkelMatrices)), "r"((t4Matrix*)((i << 6) + (int)SkelMatricesScaled)),
                "r"(this)
        : "memory");
#else
    const t4Matrix& bone = SkelMatrices[i];
    t4Matrix& scaled = SkelMatricesScaled[i];
    scaled.row[0] = Vec4Scale(bone.row[0], ScaleVect.x);
    scaled.row[1] = Vec4Scale(bone.row[1], ScaleVect.y);
    scaled.row[2] = Vec4Scale(bone.row[2], ScaleVect.z);
    scaled.row[3] = Vec4Scale(bone.row[3], ScaleVect.w);
#endif /* EE_INLINE_ASM */
}
#endif

//100%
INCLUDE_ASM("animation/animmodel", cAnimModel_transform);
#ifdef SKIP_ASM
// Vector/quaternion with constructors (the result temps go straight into the return slot).
struct sAmQuat_0200
{
    float x, y, z, w;
    sAmQuat_0200() {}
    sAmQuat_0200(float ax, float ay, float az, float aw) { x = ax; y = ay; z = az; w = aw; }
} __attribute__((aligned(16)));


extern t4Vector t4vect_Origin;

// PORT: PS2-only VU0 macro-mode asm (quaternion product a * b).
static inline sAmQuat_0200 amQuatMul_0200(const sAmQuat_0200& a, const sAmQuat_0200& b)
{
#if EE_INLINE_ASM
    sAmQuat_0200 r;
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
    sAmQuat_0200 r;
    r.x = a.x * b.w + b.x * a.w + (a.y * b.z - b.y * a.z);
    r.y = a.y * b.w + b.y * a.w + (a.z * b.x - b.z * a.x);
    r.z = a.z * b.w + b.z * a.w + (a.x * b.y - b.x * a.y);
    r.w = a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (a - b).
static inline sAmQuat_0200 amSub_0200(const sAmQuat_0200& a, const sAmQuat_0200& b)
{
#if EE_INLINE_ASM
    sAmQuat_0200 r;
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
    sAmQuat_0200 r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
    r.w = a.w - b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (a + b).
static inline sAmQuat_0200 amAdd_0200(const sAmQuat_0200& a, const sAmQuat_0200& b)
{
#if EE_INLINE_ASM
    sAmQuat_0200 r;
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
    sAmQuat_0200 r;
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    r.z = a.z + b.z;
    r.w = a.w + b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (v rotated by quaternion q).
static inline sAmQuat_0200 amRot_0200(const sAmQuat_0200& q, const sAmQuat_0200& v)
{
#if EE_INLINE_ASM
    sAmQuat_0200 r;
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
    sAmQuat_0200 r;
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

// Child transform = parent transform a composed with local transform b.
static inline sAnimModelBone amCombine_0200(const sAnimModelBone& a, const sAnimModelBone& b)
{
    sAnimModelBone r;
    *(sAmQuat_0200*)&r.rot = amQuatMul_0200(*(sAmQuat_0200*)&a.rot, *(sAmQuat_0200*)&b.rot);
    *(sAmQuat_0200*)&r.pos = amAdd_0200(amRot_0200(*(sAmQuat_0200*)&a.rot, amSub_0200(*(sAmQuat_0200*)&b.pos, *(const sAmQuat_0200*)&t4vect_Origin)), *(sAmQuat_0200*)&a.pos);
    return r;
}


/**
 * Rebuilds every bone's world transform from the model's local pose.
 *
 * For each part's bones in order: the parent is bones[parent index], or the next entry of @p roots for a root
 * bone; the local position is localPos[k] scaled componentwise by unk_140 and the local rotation is
 * localRot[k]; bones[k] = parent combined with local (rotate, then translate).
 *
 * @param roots  root transforms (position, rotation), one per root bone in part order (On Tour also passes
 *               their count)
 */
// Rebuilds the world bones from the local pose: bone k = parent (or the next root transform) * local k.
void cAnimModel::transform(sAnimModelBone* roots)
{
    for (int i = 0; i < numParts; i++)
    {
        // PORT: pointer arithmetic through int (offset-first addu).
        tMdfBone* info = (tMdfBone*)((sAnimModelPart*)(i * (int)sizeof(sAnimModelPart) + (int)parts))->boneNames;
        for (int j = 0; j < ((sAnimModelPart*)(i * (int)sizeof(sAnimModelPart) + (int)parts))->numBones; j++)
        {
            int k = j + ((sAnimModelPart*)(i * (int)sizeof(sAnimModelPart) + (int)parts))->firstBone;
            sAnimModelBone* parent;
            tMdfBone* boneInfo = &info[j];
            short parentIndex = boneInfo->mParentId;
            if (parentIndex < 0)
                parent = roots++;
            else
                parent = &bones[parentIndex];
            t4Vector* lp = (t4Vector*)((k << 4) + (int)localPos);
            sAnimModelBone local;
            *(sAmQuat_0200*)&local.pos = sAmQuat_0200(lp->x * ScaleVect.x, lp->y * ScaleVect.y, lp->z * ScaleVect.z,
                    lp->w * ScaleVect.w);
            *(sAmQuat_0200*)&local.rot = *(sAmQuat_0200*)((k << 4) + (int)localRot);
            *(sAnimModelBone*)((k << 5) + (int)bones) = amCombine_0200(*parent, local);
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("animation/animmodel", cAnimModel_buildSkelMatrices);
#ifdef SKIP_ASM
extern "C" void cAnimModel_setSkelMatrix(cAnimModel* self, int i, sAnimModelBone* p);

/**
 * Builds the skeleton matrices of every bone from its world transform.
 *
 * cAnimModel_setSkelMatrix writes unk_030[i] from the bone's rotation and position, and unk_034[i] as that matrix with
 * its rows scaled by unk_140 (probably On Tour's getSkelMatrices and getSkelMatricesScaled).
 */
void cAnimModel::buildSkelMatrices()
{
    int i;
    for (i = 0; i < numBones; i++)
    {
        this->setSkelMatrix(i, &bones[i]);
    }
}
#endif

//100%
INCLUDE_ASM("animation/animmodel", cAnimModel_transformHotSpot);
#ifdef SKIP_ASM
extern t4Vector t4vect_Origin;


/**
 * Returns point @p index of the part whose id is @p id, transformed by its bone matrix, or t4vect_Origin if none.
 *
 * The part's point table (unk_3C) holds 16-byte entries: x, y, z and a bone number relative to the part's firstBone.
 * The point (x, y, z, 1) is multiplied on VU0 by the matrix of bone firstBone + bone in unk_034.
 *
 * @param id  the sAnimModelPart::id to look for
 * @param index  the point's index in the part's table
 * @return the transformed point, or t4vect_Origin when no part has @p id
 */
// Returns point `index` of the part with this id, transformed by its bone matrix (unk_034),
// or t4vect_Origin when no part has the id.
t4Vector cAnimModel::transformHotSpot(int id, int index)
{
    for (int i = 0; i < numParts; i++)
    {
        // PORT: pointer arithmetic through int (offset-first addu).
        sAnimModelPart* part = (sAnimModelPart*)(i * (int)sizeof(sAnimModelPart) + (int)parts);
        if (part->id == id)
        {
            tMdfHotSpot* pt = (tMdfHotSpot*)((index << 4) + (int)part->HotSpots);
            t4Matrix* boneMatrix = (t4Matrix*)(((pt->mBoneId + part->firstBone) << 6) + (int)SkelMatricesScaled);
            t4Vector localPoint;
            localPoint.x = pt->mOffset[0];
            localPoint.y = pt->mOffset[1];
            localPoint.z = pt->mOffset[2];
            localPoint.w = 1.0f;
            return Mat4MulVec(boneMatrix, localPoint);
        }
    }
    return t4vect_Origin;
}
#endif

//100%
INCLUDE_ASM("animation/animmodel", cAnimModel_applyOffset);
#ifdef SKIP_ASM
// PORT: PS2-only VU0 inline asm (vector add-assign).
static inline void amVecAddEq(t4Vector* dst, t4Vector* v)
{
#if EE_INLINE_ASM
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(*dst)
        : "m"(*dst), "m"(*v));
#else
    dst->x += v->x;
    dst->y += v->y;
    dst->z += v->z;
    dst->w += v->w;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (vector add).
static inline t4Vector amVecAdd(const t4Vector& src, t4Vector* b)
{
#if EE_INLINE_ASM
    t4Vector a = src;
    t4Vector r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(*b)
        : "memory");
    return r;
#else
    t4Vector a = src;
    t4Vector r;
    r.x = a.x + b->x;
    r.y = a.y + b->y;
    r.z = a.z + b->z;
    r.w = a.w + b->w;
    return r;
#endif /* EE_INLINE_ASM */
}

/**
 * Moves the whole posed model by an offset.
 *
 * Adds @p offset to every part bone's position and to row 3 (the translation) of its unk_030 and unk_034
 * matrices.
 *
 * @param offset  translation to add
 */
void cAnimModel::applyOffset(t4Vector* offset)
{
    for (int i = 0; i < numParts; i++) {
        for (int j = 0; j < parts[i].numBones; j++) {
            int k = j + parts[i].firstBone;
            amVecAddEq(&bones[k].pos, offset);
            {
                t4Vector shiftedPos = amVecAdd(SkelMatrices[k].row[3], offset);
                SkelMatrices[k].row[3] = shiftedPos;
            }
            {
                t4Vector shiftedPos = amVecAdd(SkelMatricesScaled[k].row[3], offset);
                SkelMatricesScaled[k].row[3] = shiftedPos;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("animation/animmodel", cAnimModel_render);
#ifdef SKIP_ASM
struct sAmMat_0640;

struct sAmMat_0640 {
    float m[16];
    sAmMat_0640() {}
    sAmMat_0640(const sAmMat_0640& s) { Mat4CopyVolatile(this, &s); }
    sAmMat_0640& operator=(const sAmMat_0640& s)
    {
        Mat4CopyVolatile(this, &s);
        return *this;
    }
    // placement array new for the one-time construction of the matrix palette.
    void* operator new[](unsigned int, void* p) { return p; }
} __attribute__((aligned(16)));


// PORT: PS2-only VU0 inline asm (4x4 matrix multiply, d = b * a).
static inline void vu0MulMat_0640(sAmMat_0640* d, const sAmMat_0640* a, const sAmMat_0640* b)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        "lqc2      $vf4, 0x0(%1)\n"
        "lqc2      $vf5, 0x10(%1)\n"
        "lqc2      $vf6, 0x20(%1)\n"
        "lqc2      $vf7, 0x30(%1)\n"
        "lqc2      $vf8, 0x0(%2)\n"
        "lqc2      $vf9, 0x10(%2)\n"
        "lqc2      $vf10, 0x20(%2)\n"
        "lqc2      $vf11, 0x30(%2)\n"
        "vmulax.xyzw ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw $vf12, $vf7, $vf8w\n"
        "vmulax.xyzw ACC, $vf4, $vf9x\n"
        "vmadday.xyzw ACC, $vf5, $vf9y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf9z\n"
        "vmaddw.xyzw $vf13, $vf7, $vf9w\n"
        "vmulax.xyzw ACC, $vf4, $vf10x\n"
        "vmadday.xyzw ACC, $vf5, $vf10y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf10z\n"
        "vmaddw.xyzw $vf14, $vf7, $vf10w\n"
        "vmulax.xyzw ACC, $vf4, $vf11x\n"
        "vmadday.xyzw ACC, $vf5, $vf11y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf11z\n"
        "vmaddw.xyzw $vf15, $vf7, $vf11w\n"
        "sqc2      $vf12, 0x0(%0)\n"
        "sqc2      $vf13, 0x10(%0)\n"
        "sqc2      $vf14, 0x20(%0)\n"
        "sqc2      $vf15, 0x30(%0)\n"
        :
        : "r"(d), "r"(a), "r"(b)
        : "memory");
#else
    sAmMat_0640 result;
    result.m[0] = a->m[0] * b->m[0] + a->m[4] * b->m[1] + a->m[8] * b->m[2] + a->m[12] * b->m[3];
    result.m[1] = a->m[1] * b->m[0] + a->m[5] * b->m[1] + a->m[9] * b->m[2] + a->m[13] * b->m[3];
    result.m[2] = a->m[2] * b->m[0] + a->m[6] * b->m[1] + a->m[10] * b->m[2] + a->m[14] * b->m[3];
    result.m[3] = a->m[3] * b->m[0] + a->m[7] * b->m[1] + a->m[11] * b->m[2] + a->m[15] * b->m[3];
    result.m[4] = a->m[0] * b->m[4] + a->m[4] * b->m[5] + a->m[8] * b->m[6] + a->m[12] * b->m[7];
    result.m[5] = a->m[1] * b->m[4] + a->m[5] * b->m[5] + a->m[9] * b->m[6] + a->m[13] * b->m[7];
    result.m[6] = a->m[2] * b->m[4] + a->m[6] * b->m[5] + a->m[10] * b->m[6] + a->m[14] * b->m[7];
    result.m[7] = a->m[3] * b->m[4] + a->m[7] * b->m[5] + a->m[11] * b->m[6] + a->m[15] * b->m[7];
    result.m[8] = a->m[0] * b->m[8] + a->m[4] * b->m[9] + a->m[8] * b->m[10] + a->m[12] * b->m[11];
    result.m[9] = a->m[1] * b->m[8] + a->m[5] * b->m[9] + a->m[9] * b->m[10] + a->m[13] * b->m[11];
    result.m[10] = a->m[2] * b->m[8] + a->m[6] * b->m[9] + a->m[10] * b->m[10] + a->m[14] * b->m[11];
    result.m[11] = a->m[3] * b->m[8] + a->m[7] * b->m[9] + a->m[11] * b->m[10] + a->m[15] * b->m[11];
    result.m[12] = a->m[0] * b->m[12] + a->m[4] * b->m[13] + a->m[8] * b->m[14] + a->m[12] * b->m[15];
    result.m[13] = a->m[1] * b->m[12] + a->m[5] * b->m[13] + a->m[9] * b->m[14] + a->m[13] * b->m[15];
    result.m[14] = a->m[2] * b->m[12] + a->m[6] * b->m[13] + a->m[10] * b->m[14] + a->m[14] * b->m[15];
    result.m[15] = a->m[3] * b->m[12] + a->m[7] * b->m[13] + a->m[11] * b->m[14] + a->m[15] * b->m[15];
    *d = result;
#endif /* EE_INLINE_ASM */
}

static inline sAmMat_0640 mulMat_0640(const sAmMat_0640& a, const sAmMat_0640& b)
{
    sAmMat_0640 t;
    vu0MulMat_0640(&t, &a, &b);
    return t;
}

struct sAmVEnt_0640 {
    short delta;
    short index;
    void* fn;
};

struct sAmCtx_0640 {
    char pad[0x10D8];
    sAmVEnt_0640* vt;           // 0x10D8
};

typedef void (*tSetMats_0640)(void*, sAmMat_0640*, int, int, int, int);
typedef void (*tDraw_0640)(void*, char*, char*, int, int, float);

extern int cAnimModel_render_initFlag;
extern sAmMat_0640 cAnimModel_render_skinMatrices[];

/**
 * Draws the model at one LOD with its skinning palette.
 *
 * Builds the static 64-matrix palette cAnimModel_render_skinMatrices (constructed once) as unk_034[i] times unk_038[i]; the bone
 * count is not checked against 64. With per-part refs (AllowVariance set), each used part's current variant ref
 * gets a set-matrices call (graphics virtual slot 111) and a draw (slot 99); otherwise one slot-111 call uses
 * lodInfo[lod] and each used part's first ref is drawn. Each draw also gets unk_140.y.
 *
 * @param lod  LOD slot, 0-3
 * @param x  draw flag for the board part (id sAnimModelPart::kPartBoard; On Tour: additiveBoard)
 * @param y  draw flag for every other part (On Tour: additivePlayer)
 */
void cAnimModel::render(int lod, int x, int y)
{
    cPS2GraphicsMan* ctx = cGraphicsMan_TheGraphicsMan;
    if (cAnimModel_render_initFlag == 0) {
        new ((void*)cAnimModel_render_skinMatrices) sAmMat_0640[64];
        cAnimModel_render_initFlag = 1;
    }
    for (int i = 0; i < numBones; i++) {
        cAnimModel_render_skinMatrices[i] = mulMat_0640(((sAmMat_0640*)SkelMatricesScaled)[i], ((sAmMat_0640*)InvDefaultMatrices)[i]);
    }
    if (AllowVariance != 0) {
        for (int j = 0; j < numParts; j++) {
            // PORT: pointer arithmetic through int (offset-first addu).
            sAnimModelPart* animModelPart = (sAnimModelPart*)(j * (int)sizeof(sAnimModelPart) + (int)parts);
            if (animModelPart->lods[lod].used != 0) {
                sAnimModelLodRef* animModelLodRef = &animModelPart->lods[lod].refs[animModelPart->refIndex];
                if (animModelLodRef->part != 0) {
                    ctx->GenerateBlendedMatrices((const t4Matrix*)cAnimModel_render_skinMatrices, 0,
                            (const tMdfBlendedMatrix*)animModelLodRef->BlendTable.Table,
                            animModelLodRef->BlendTable.NumEntries, 0);
                    int additive = parts[j].id == sAnimModelPart::kPartBoard ? x : y;
                    ctx->DrawCharModel((const tMdfModelHeader*)animModelLodRef->part, animModelLodRef->data,
                            ScaleVect.y, additive, 0);
                }
            }
        }
    } else {
        ctx->GenerateBlendedMatrices((const t4Matrix*)cAnimModel_render_skinMatrices, 0,
                (const tMdfBlendedMatrix*)lodInfo[lod].Table, lodInfo[lod].NumEntries, 0);
        for (int j = 0; j < numParts; j++) {
            // PORT: pointer arithmetic through int (offset-first addu).
            sAnimModelPart* animModelPart = (sAnimModelPart*)(j * (int)sizeof(sAnimModelPart) + (int)parts);
            if (animModelPart->lods[lod].used != 0) {
                sAnimModelLodRef* animModelLodRef = animModelPart->lods[lod].refs;
                if (animModelLodRef->part != 0) {
                    int additive = animModelPart->id == sAnimModelPart::kPartBoard ? x : y;
                    ctx->DrawCharModel((const tMdfModelHeader*)animModelLodRef->part, animModelLodRef->data,
                            ScaleVect.y, additive, 0);
                }
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("animation/animmodel", cAnimModel_rendershadow);
#ifdef SKIP_ASM
struct sAmMat_0948;

struct sAmMat_0948 {
    float m[16];
    sAmMat_0948() {}
    sAmMat_0948(const sAmMat_0948& s) { Mat4CopyVolatile(this, &s); }
    sAmMat_0948& operator=(const sAmMat_0948& s)
    {
        Mat4CopyVolatile(this, &s);
        return *this;
    }
    // placement array new for the one-time construction of the matrix palette.
    void* operator new[](unsigned int, void* p) { return p; }
} __attribute__((aligned(16)));


// PORT: PS2-only VU0 inline asm (4x4 matrix multiply, d = b * a).
static inline void vu0MulMat_0948(sAmMat_0948* d, const sAmMat_0948* a, const sAmMat_0948* b)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        "lqc2      $vf4, 0x0(%1)\n"
        "lqc2      $vf5, 0x10(%1)\n"
        "lqc2      $vf6, 0x20(%1)\n"
        "lqc2      $vf7, 0x30(%1)\n"
        "lqc2      $vf8, 0x0(%2)\n"
        "lqc2      $vf9, 0x10(%2)\n"
        "lqc2      $vf10, 0x20(%2)\n"
        "lqc2      $vf11, 0x30(%2)\n"
        "vmulax.xyzw ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw $vf12, $vf7, $vf8w\n"
        "vmulax.xyzw ACC, $vf4, $vf9x\n"
        "vmadday.xyzw ACC, $vf5, $vf9y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf9z\n"
        "vmaddw.xyzw $vf13, $vf7, $vf9w\n"
        "vmulax.xyzw ACC, $vf4, $vf10x\n"
        "vmadday.xyzw ACC, $vf5, $vf10y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf10z\n"
        "vmaddw.xyzw $vf14, $vf7, $vf10w\n"
        "vmulax.xyzw ACC, $vf4, $vf11x\n"
        "vmadday.xyzw ACC, $vf5, $vf11y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf11z\n"
        "vmaddw.xyzw $vf15, $vf7, $vf11w\n"
        "sqc2      $vf12, 0x0(%0)\n"
        "sqc2      $vf13, 0x10(%0)\n"
        "sqc2      $vf14, 0x20(%0)\n"
        "sqc2      $vf15, 0x30(%0)\n"
        :
        : "r"(d), "r"(a), "r"(b)
        : "memory");
#else
    sAmMat_0948 result;
    result.m[0] = a->m[0] * b->m[0] + a->m[4] * b->m[1] + a->m[8] * b->m[2] + a->m[12] * b->m[3];
    result.m[1] = a->m[1] * b->m[0] + a->m[5] * b->m[1] + a->m[9] * b->m[2] + a->m[13] * b->m[3];
    result.m[2] = a->m[2] * b->m[0] + a->m[6] * b->m[1] + a->m[10] * b->m[2] + a->m[14] * b->m[3];
    result.m[3] = a->m[3] * b->m[0] + a->m[7] * b->m[1] + a->m[11] * b->m[2] + a->m[15] * b->m[3];
    result.m[4] = a->m[0] * b->m[4] + a->m[4] * b->m[5] + a->m[8] * b->m[6] + a->m[12] * b->m[7];
    result.m[5] = a->m[1] * b->m[4] + a->m[5] * b->m[5] + a->m[9] * b->m[6] + a->m[13] * b->m[7];
    result.m[6] = a->m[2] * b->m[4] + a->m[6] * b->m[5] + a->m[10] * b->m[6] + a->m[14] * b->m[7];
    result.m[7] = a->m[3] * b->m[4] + a->m[7] * b->m[5] + a->m[11] * b->m[6] + a->m[15] * b->m[7];
    result.m[8] = a->m[0] * b->m[8] + a->m[4] * b->m[9] + a->m[8] * b->m[10] + a->m[12] * b->m[11];
    result.m[9] = a->m[1] * b->m[8] + a->m[5] * b->m[9] + a->m[9] * b->m[10] + a->m[13] * b->m[11];
    result.m[10] = a->m[2] * b->m[8] + a->m[6] * b->m[9] + a->m[10] * b->m[10] + a->m[14] * b->m[11];
    result.m[11] = a->m[3] * b->m[8] + a->m[7] * b->m[9] + a->m[11] * b->m[10] + a->m[15] * b->m[11];
    result.m[12] = a->m[0] * b->m[12] + a->m[4] * b->m[13] + a->m[8] * b->m[14] + a->m[12] * b->m[15];
    result.m[13] = a->m[1] * b->m[12] + a->m[5] * b->m[13] + a->m[9] * b->m[14] + a->m[13] * b->m[15];
    result.m[14] = a->m[2] * b->m[12] + a->m[6] * b->m[13] + a->m[10] * b->m[14] + a->m[14] * b->m[15];
    result.m[15] = a->m[3] * b->m[12] + a->m[7] * b->m[13] + a->m[11] * b->m[14] + a->m[15] * b->m[15];
    *d = result;
#endif /* EE_INLINE_ASM */
}

static inline sAmMat_0948 mulMat_0948(const sAmMat_0948& a, const sAmMat_0948& b)
{
    sAmMat_0948 t;
    vu0MulMat_0948(&t, &a, &b);
    return t;
}

struct sAmVEnt_0948 {
    short delta;
    short index;
    void* fn;
};

struct sAmCtx_0948 {
    char pad[0x10D8];
    sAmVEnt_0948* vt;           // 0x10D8
};

typedef void (*tSetMats_0948)(void*, sAmMat_0948*, int, int, int, int);
typedef void (*tDraw_0948)(void*, char*, char*, int);

extern int cAnimModel_rendershadow_initFlag;
extern sAmMat_0948 cAnimModel_rendershadow_skinMatrices[];

/**
 * Draws the model's shadow pass with one colour for board parts and another for the rest.
 *
 * First builds cAnimModel_rendershadow_skinMatrices (64 matrices, constructed once) as unk_030[i] * unk_038[i] for
 * each bone. With AllowVariance set, each part used at @p lod uploads the matrices for its selected variant (graphics
 * manager slot 111) and draws it
 * (slot 100); otherwise the lod's matrices from lodInfo are uploaded once and every used part's first variant is
 * drawn. Parts with id 1 or 2 are drawn with @p x, the others with @p y.
 *
 * @param lod  the level of detail to draw
 * @param x  colour for parts with id 1 or 2 (On Tour const tARGB& boardcol)
 * @param y  colour for all other parts (On Tour const tARGB& shdwcol)
 */
void cAnimModel::rendershadow(int lod, int x, int y)
{
    if (cAnimModel_rendershadow_initFlag == 0) {
        new ((void*)cAnimModel_rendershadow_skinMatrices) sAmMat_0948[64];
        cAnimModel_rendershadow_initFlag = 1;
    }
    cPS2GraphicsMan* ctx = cGraphicsMan_TheGraphicsMan;
    for (int i = 0; i < numBones; i++) {
        cAnimModel_rendershadow_skinMatrices[i] = mulMat_0948(((sAmMat_0948*)SkelMatrices)[i], ((sAmMat_0948*)InvDefaultMatrices)[i]);
    }
    if (AllowVariance != 0) {
        for (int j = 0; j < numParts; j++) {
            // PORT: pointer arithmetic through int (offset-first addu).
            sAnimModelPart* animModelPart = (sAnimModelPart*)(j * (int)sizeof(sAnimModelPart) + (int)parts);
            if (animModelPart->lods[lod].used != 0) {
                sAnimModelLodRef* animModelLodRef = &animModelPart->lods[lod].refs[animModelPart->refIndex];
                if (animModelLodRef->part != 0) {
                    ctx->GenerateBlendedMatrices((const t4Matrix*)cAnimModel_rendershadow_skinMatrices, 0,
                            (const tMdfBlendedMatrix*)animModelLodRef->BlendTable.Table,
                            animModelLodRef->BlendTable.NumEntries, 0);
                    int ok = (unsigned)(parts[j].id - 1) < 2;
                    int colour = ok ? x : y;
                    ctx->DrawCharShadowModel((const tMdfModelHeader*)animModelLodRef->part, animModelLodRef->data, *(const tARGB*)colour);
                }
            }
        }
    } else {
        ctx->GenerateBlendedMatrices((const t4Matrix*)cAnimModel_rendershadow_skinMatrices, 0,
                (const tMdfBlendedMatrix*)lodInfo[lod].Table, lodInfo[lod].NumEntries, 0);
        for (int j = 0; j < numParts; j++) {
            // PORT: pointer arithmetic through int (offset-first addu).
            sAnimModelPart* animModelPart = (sAnimModelPart*)(j * (int)sizeof(sAnimModelPart) + (int)parts);
            if (animModelPart->lods[lod].used != 0) {
                sAnimModelLodRef* animModelLodRef = animModelPart->lods[lod].refs;
                if (animModelLodRef->part != 0) {
                    int ok = (unsigned)(animModelPart->id - 1) < 2;
                    int colour = ok ? x : y;
                    ctx->DrawCharShadowModel((const tMdfModelHeader*)animModelLodRef->part, animModelLodRef->data, *(const tARGB*)colour);
                }
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("animation/animmodel", cAnimModel_getBoneSkelIndex);
#ifdef SKIP_ASM
extern "C" int strcmp(const void* a, const void* b);

struct sAmItem50 {
    char name[0x50];
};

/**
 * Finds a bone by name in one part and returns its skeleton index.
 *
 * Compares the part's 0x50-byte bone names with strcmp (strcmp); the part number is not range-checked.
 *
 * @param idx  part number (On Tour: partID), mapped through partIndex
 * @param name  bone name
 * @return the part's firstBone plus the bone's position in the part, or -1 when no bone has that name
 */
int cAnimModel::getBoneSkelIndex(int idx, const char* name)
{
    sAnimModelPart* animModelPart = &parts[partIndex[idx]];
    sAmItem50* items = (sAmItem50*)animModelPart->boneNames;
    for (int i = 0; i < animModelPart->numBones; i++)
    {
        if (strcmp(&items[i], name) == 0)
            return animModelPart->firstBone + i;
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("animation/animmodel", cAnimModel_getGraftMask);
#ifdef SKIP_ASM
extern "C" int strncmp(const char* a, const char* b, int n);
extern char str_morph[];

/**
 * Builds the 64-bit bone mask for a comma-separated list of bone names in one part.
 *
 * Each name sets bit firstBone + j of the part's bone with exactly that name. When the part has a channel bit
 * (PartMorphIndex >= 0), "morph" sets bit numBones + PartMorphIndex instead; that test compares only the name's own
 * length, so a prefix of "morph" matches too.
 *
 * @param idx  part number (On Tour: partID); an out-of-range or unmapped part gives 0
 * @param names  comma-separated bone names
 * @return the mask; unknown names add nothing
 */
ulong cAnimModel::getGraftMask(int idx, char* names)
{
    if (maxPartIndex < idx)
        return 0;
    int* tbl = partIndex;
    if (tbl == 0 || tbl[idx] < 0)
        return 0;
    char* token = names;
    ulong mask = 0;
    sAnimModelPart* part = &parts[tbl[idx]];
    while (*token) {
        char* tokenEnd = token;
        if (*tokenEnd != 0 && *tokenEnd != ',') {
            do
                tokenEnd++;
            while (*tokenEnd != 0 && *tokenEnd != ',');
        }
        int len = tokenEnd - token;
        if (part->PartMorphIndex >= 0 && strncmp(token, str_morph, len) == 0) {
            mask |= (ulong)1 << (part->PartMorphIndex + numBones);
        } else {
            char* list = part->boneNames;
            int j = 0;
            ulong one = 1;
            for (; j < part->numBones; j++) {
                if (strncmp(list + j * 80, token, len) == 0 && *(list + len + j * 80) == 0) {
                    mask |= one << (part->firstBone + j);
                    break;
                }
            }
        }
        token = tokenEnd + (*tokenEnd == ',');
    }
    return mask;
}
#endif

//100%
INCLUDE_ASM("animation/animmodel", cAnimModel_writeToReplayFrame);
#ifdef SKIP_ASM
class cAmStream {
public:
    virtual void read(void* data, int size);
    virtual void write(void* data, int size);
};

/**
 * Writes the model's bone transforms (numBones x 0x20 bytes) to a replay frame.
 *
 * Calls the stream's first virtual, which is the replay stream's write (as in cReplay_saveFrame()); the local
 * cAmStream class has the two names swapped and calls it read.
 *
 * @param data  the replay frame stream (On Tour: cBxReplayFrame*)
 */
void cAnimModel::writeToReplayFrame(cBxReplayFrame* data)
{
    data->write((const char*)bones, numBones << 5);
}
#endif

//100%
INCLUDE_ASM("animation/animmodel", cAnimModel_readFromReplayFrame);
#ifdef SKIP_ASM
/**
 * Reads the model's bone transforms (numBones x 0x20 bytes) back from a replay frame.
 *
 * Calls the stream's second virtual, which is the replay stream's read (as in cReplay_restoreFrame()); the
 * local cAmStream class has the two names swapped and calls it write.
 *
 * @param data  the replay frame stream (On Tour: cBxReplayFrame*)
 */
void cAnimModel::readFromReplayFrame(cBxReplayFrame* data)
{
    data->read((char*)bones, numBones << 5);
}
#endif

//100%
INCLUDE_ASM("animation/animmodel", gGenCacheBucket);
#ifdef SKIP_ASM
// PORT: operator_new__FUi is the game's tagged allocator (size, tag, flags, d); bound by asm label
// as operator new[] so the new-expressions below compute their destination before the call.
void* operator new[](unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");
extern char str_AnimChanCache[];



// Typed views of the pool tables (declared as int[] later in this unit).
extern tCmpChanCache* gChanCache_310F18[] __asm__("gChanCache");
extern tCmpChanCache* gChanCacheLRU_310F18[] __asm__("gChanCacheLRU");

/**
 * Allocates one channel-cache bucket: 20 nodes in a circular list, each with room for n channels.
 *
 * The 0x24-byte nodes and their n x 0x14-byte element buffers are tagged "AnimChanCache"; every node starts
 * unowned. The ring is stored in gChanCache[bank] and its head (the next node to reuse) in gChanCacheLRU[bank].
 *
 * @param bank  bucket number (On Tour: partID; cAdfDataSource_getFramePartData passes a block's kind byte)
 * @param n  number of channels per node (On Tour: numChan)
 * @return the first node, which is also the new head
 */
extern "C" tCmpChanCache* gGenCacheBucket(int bank, int n)
{
    gChanCache_310F18[bank] = new (str_AnimChanCache, 0x20000000, 0) tCmpChanCache[20];
    for (int i = 0; i < 20; i++)
    {
        gChanCache_310F18[bank][i].next = &gChanCache_310F18[bank][i] + 1;
        gChanCache_310F18[bank][i].prev = &gChanCache_310F18[bank][i] - 1;
        gChanCache_310F18[bank][i].animChunk = 0;
        gChanCache_310F18[bank][i].cmpAccess.mChannels = new (str_AnimChanCache, 0x20000000, 0) tCmpChannel[n];
    }
    gChanCache_310F18[bank][0].prev = &gChanCache_310F18[bank][19];
    gChanCache_310F18[bank][19].next = gChanCache_310F18[bank];
    return gChanCacheLRU_310F18[bank] = gChanCache_310F18[bank];
}
#endif

//100%
INCLUDE_ASM("animation/animmodel", __13cAnimDataBase);
#ifdef SKIP_ASM
extern "C" void memset(void* dst, int c, int n);
// PORT: prototype mismatch. cAnimDataBase_initChanCache is defined later in the unit as (void), but this
// caller passes the model in $4.
void cAnimDataBase_initChanCache_1(void* self) __asm__("cAnimDataBase_initChanCache");

/**
 * Constructs the animation database: makes it the global instance, zeroes it and clears the channel cache.
 *
 * Stores the object in cAnimDataBase_TheAnimDataBase (whose start is the bank table cScriptAnimBankManager_LinkBank() installs banks
 * into), zero-fills its 0x3FC bytes (memset) and calls cAnimDataBase_initChanCache().
 */
cAnimDataBase::cAnimDataBase()
{
    cAnimDataBase_TheAnimDataBase = (cAnimDataBase*)(this);
    memset(this, 0, 0x3FC);
    cAnimDataBase_initChanCache_1(this);
}
#endif

//100%
INCLUDE_ASM("animation/animmodel", _$_13cAnimDataBase);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
void operator_delete(int*);
// cAnimDataBase_purgeChanCache ignores its argument (matched as (void)); the call here passes self in a0.
extern "C" void cAnimDataBase_purgeChanCache_self(void* self) __asm__("cAnimDataBase_purgeChanCache");

/**
 * Destroys the animation database: clears cAnimDataBase_TheAnimDataBase and frees the channel cache.
 *
 * Calls cAnimDataBase_purgeChanCache (passing the object, which it ignores) and frees the object with operator_delete when bit 0 of
 * g++'s delete flag is set. Reverse of cAnimDataBase::cAnimDataBase.
 */
cAnimDataBase::~cAnimDataBase()
{
    cAnimDataBase_TheAnimDataBase = 0;
    cAnimDataBase_purgeChanCache_self(this);
}
#endif

//100%
INCLUDE_ASM("animation/animmodel", cAnimDataBase_initChanCache);
#ifdef SKIP_ASM
extern int gChanCache[];
extern int gChanCacheLRU[];

/**
 * Clears the 48 bucket pointers in both tables of the animation channel cache.
 *
 * Zeroes gChanCache[i] and gChanCacheLRU[i] for i 0-47: the bucket node rings gGenCacheBucket() allocates and their
 * current nodes. It takes no parameters here, though On Tour declares it as a cAnimDataBase method.
 */
extern "C" void cAnimDataBase_initChanCache(void)
{
    for (int i = 0; i < 48; i++)
    {
        gChanCache[i] = 0;
        gChanCacheLRU[i] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("animation/animmodel", cAnimDataBase_purgeChanCache);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
void cMemMan_free(void*);

struct sAnimNode_311110
{
    unsigned char* owner;       // 0x00
    void* data;                 // 0x04
    char pad8[0x14];
    sAnimNode_311110* prev;     // 0x1C
    sAnimNode_311110* next;     // 0x20
};

// Typed views of the pool tables (declared as int[] in this unit).
extern sAnimNode_311110* gChanCache_311110[] __asm__("gChanCache");
extern sAnimNode_311110* gChanCacheLRU_311110[] __asm__("gChanCacheLRU");

/**
 * Frees the animation channel cache: every allocated bucket of gChanCache, its nodes' data and the bucket itself.
 *
 * For each of the 48 buckets that is non-null, each of its 20 nodes (0x24 bytes) gets its owner's byte at +0x5 set to
 * 0xFF (no cached node) and its data freed with cMemMan_free; then the bucket array is freed and gChanCache[bank] and
 * gChanCacheLRU[bank] (the bucket's current node) are zeroed. Called by cAnimDataBase::~cAnimDataBase and before animation data is
 * unloaded (scripter/scanimmgr, fe/fereal, ai/ai).
 */
extern "C" void cAnimDataBase_purgeChanCache(void)
{
    for (int bank = 0; bank < 48; bank++)
    {
        if (gChanCache_311110[bank] != 0)
        {
            for (int i = 0; i < 20; i++)
            {
                if (gChanCache_311110[bank][i].owner != 0)
                {
                    gChanCache_311110[bank][i].owner[5] = 0xFF;
                }
                if (gChanCache_311110[bank][i].data != 0)
                {
                    cMemMan_free(gChanCache_311110[bank][i].data);
                }
            }
            if (gChanCache_311110[bank] != 0)
            {
                cMemMan_free(gChanCache_311110[bank]);
            }
            gChanCache_311110[bank] = 0;
            gChanCacheLRU_311110[bank] = 0;
        }
    }
}
#endif

//100%
INCLUDE_ASM("animation/animmodel", cAdfDataSource_cAdfDataSource1);
#ifdef SKIP_ASM
/**
 * Constructs an animation data source over @p data that is already in memory.
 *
 * Clears Data (the loaded file that ~cAdfDataSource frees, so the caller keeps ownership of @p data) and populates the
 * source from @p data (populateFromData). scripter/scanimmgr uses it for banks it has loaded.
 *
 * @param data  the animation file data
 */
cAdfDataSource::cAdfDataSource(tAdfArchive* data)
{
    Data = 0;
    populateFromData(data);
}
#endif

//100%
INCLUDE_ASM("animation/animmodel", cAdfDataSource_cAdfDataSource);
#ifdef SKIP_ASM
extern "C" char* FILE_loadpack(const char* src, int flags);

/**
 * Constructs an animation data source by loading file @p src.
 *
 * Loads the file with FILE_loadpack(@p src, 0), keeps the buffer in Data (freed by ~cAdfDataSource) and populates
 * the source from it (populateFromData). ai/ai and fe/fereal create their animation banks with it.
 *
 * @param src  the file name of the animation bank
 */
cAdfDataSource::cAdfDataSource(const char* src)
{
    char* data = FILE_loadpack(src, 0);
    Data = data;
    populateFromData((tAdfArchive*)data);
}
#endif

//100%
INCLUDE_ASM("animation/animmodel", cAdfDataSource_populateFromData);
#ifdef SKIP_ASM
/**
 * Points an animation data source at the sections of a loaded animation archive.
 *
 * Stores @p data (+0x4) and its section pointers: data + 0x10 (+0x8), and data plus the offsets in header words +0x4,
 * +0x8 and +0xC (+0xC, +0x10, +0x14). The release build drops On Tour's cookie and header checks.
 *
 * @param data  the loaded animation archive
 */
void cAdfDataSource::populateFromData(tAdfArchive* data)
{
    // ORIGINAL-PTR: a file blob: the loaded archive's header is followed by the animation headers and holds the byte
    // offsets of its other sections
    Archive = data;
    Anims = (tAdfAnimHeader*)(data + 1);
    Chunks = (tAdfAnimChunk*)((char*)data + data->mAnimChunkOffset);
    Tags = (tAdfTag*)((char*)data + data->mTagOffset);
    ChannelData = (unsigned char*)((char*)data + data->mChannelOffset);
}
#endif

//100%
INCLUDE_ASM("animation/animmodel", _$_14cAdfDataSource);
#ifdef SKIP_ASM
void cMemMan_free(void*);
void operator_delete(int*);

/**
 * Destroys an animation data source: frees its loaded file buffer (the first word) when there is one.
 *
 * Frees the object with operator_delete when bit 0 of g++'s delete flag is set; callers pass 3.
 */
cAdfDataSource::~cAdfDataSource()
{
    void* data = *(void**)this;
    if (data != 0)
    {
        cMemMan_free(data);
    }
}
#endif
#if !RETAIL_VTABLES
/**
 * Host build: retail's destructor under g++ 2.95's name, with its delete flag, for the C callers that name it.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cAdfDataSource__cAdfDataSource(cAdfDataSource* self, int flags) __asm__("_$_14cAdfDataSource");
extern "C" void cAdfDataSource__cAdfDataSource(cAdfDataSource* self, int flags)
{
    self->cAdfDataSource::~cAdfDataSource();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif /* !RETAIL_VTABLES */

//100%
INCLUDE_ASM("animation/animmodel", cAdfDataSource_getFramePartData);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
// From peak3project's fork (github.com/peak3project/ssx3).
struct sSeqAM {
    char pad_0x0[0x4];
    int base;                       // 0x4
    char pad_0x8[0x2];
    unsigned short a;               // 0xA
    unsigned short n;               // 0xC
    unsigned short b;               // 0xE
    char pad_0x10[4];
};
struct sEntAM {
    // slot when the chunk has no channel-cache node (name ours). [U] getFramePartData reuses the node while slot is
    // another value and otherwise takes one, storing this in the evicted owner's slot.
    enum { kNoSlot = 0xFF };

    int off;                        // 0x0
    unsigned char kind;             // 0x4
    unsigned char slot;             // 0x5
    unsigned short len;             // 0x6
};
struct sNodeAM {
    sEntAM* owner;                  // 0x00
    void* data;                     // 0x04
    char pad_0x8[0x14];
    sNodeAM* prev;                  // 0x1C
    sNodeAM* next;                  // 0x20
};
extern sNodeAM* D_pool_AM[] __asm__("gChanCache");
extern sNodeAM* D_head_AM[] __asm__("gChanCacheLRU");
// gGenCacheBucket reads an int count; the retail caller passes its 64-bit chunkChans local (a byte, so the value is
// the same). The host declares the definition's int.
#ifdef HOST
sNodeAM* gGenCacheBucket_AM(int kind, int n) __asm__("gGenCacheBucket");
#else
sNodeAM* gGenCacheBucket_AM(int kind, int64_t n) __asm__("gGenCacheBucket");
#endif /* HOST */
extern "C" void dcmpInitFrameAccessor(void* dst, void* src, int len);
// dcmpGetFrame takes (first, count, frameIndex); the retail calls here set the frame index up first and pass the
// 64-bit channel count, which this declaration keeps. The host passes the definition's order and an int count.
#ifdef HOST
extern "C" void dcmpGetFrame(void* node, int first, int count, float frameIndex, float* out);
static inline void dcmpGetFrame(void* node, float frameIndex, int first, int count, float* out)
{
    dcmpGetFrame(node, first, count, frameIndex, out);
}
#else
extern "C" void dcmpGetFrame(void* node, float frameIndex, int first, int64_t count, float* out);
#endif /* HOST */

/**
 * Decodes one animation frame's channels for a part, through a cache of unpacked channel blocks.
 *
 * The frame index is the time x 30; the animation's 0x14-byte sequence record gives the block (frames per
 * block at +0xE) and the block entry for the part. A cached block's node moves to the most-recently-used end
 * of its kind's ring; otherwise the ring's head node is taken from its previous owner (the bucket is created
 * on first use), set up with dcmpInitFrameAccessor() and claimed. dcmpGetFrame (dcmpGetFrame) then writes
 * the channels.
 *
 * @param dest  destination float buffer (On Tour: dest)
 * @param frame  the source frame: word 0 >> 8 = animation number, word 1 = time in seconds (On Tour:
 *            tAnimSourceFrame*)
 * @param part  part number (On Tour: part)
 * @param startChan  first channel to decode (On Tour: start)
 * @param numChans  number of channels, clamped to the block's channel count (On Tour: len)
 */
void cAdfDataSource::getFramePartData(float* dest, unsigned int* frame, int part, int startChan, int64_t numChans)
{
    float findex = *(float*)(frame + 1) * 30.0f;
    sSeqAM* seq = (sSeqAM*)&Anims[frame[0] >> 8];
    float lim = (float)(seq->n - 1);
    int idx;
    int numChunks;
    int chunkFrames;
    if (lim <= findex) {
        idx = seq->a - 1;
        findex = lim;
        chunkFrames = seq->b;
        numChunks = seq->a;
    } else {
        idx = (int)findex / (seq->b - 1);
        chunkFrames = seq->b;
        numChunks = seq->a;
    }
    sNodeAM* node;
    sEntAM* ent = (sEntAM*)((char*)&Chunks[seq->base] + part * numChunks * 8 + idx * 8);
    findex = findex - (float)(idx * (chunkFrames - 1));
    int64_t chunkChans = *(unsigned char*)(((char*)ChannelData) + ent->off);
    int kind = ent->kind;
    if (chunkChans < numChans) {
        numChans = chunkChans;
    }
    if (ent->slot != sEntAM::kNoSlot) {
        node = D_pool_AM[kind] + ent->slot;
        sNodeAM** head = &D_head_AM[kind];
        if (node == *head) {
            *head = node->next;
        } else if ((*head)->prev != node) {
            node->prev->next = node->next;
            node->next->prev = node->prev;
            node->prev = (*head)->prev;
            node->next = *head;
            (*head)->prev->next = node;
            (*head)->prev = node;
        }
        dcmpGetFrame((char*)node + 4, findex, startChan, numChans, dest);
    } else {
        int slot;
        node = D_head_AM[kind];
        if (node == 0) {
            node = gGenCacheBucket_AM(kind, chunkChans);
        } else if (node->owner != 0) {
            slot = node->owner->slot;
            node->owner->slot = sEntAM::kNoSlot;
            goto have_slot;
        }
        slot = (node - D_pool_AM[kind]);
have_slot:
        ent->slot = slot;
        node->owner = ent;
        D_head_AM[kind] = node->next;
        char* np = (char*)node + 4;
        dcmpInitFrameAccessor(np, ((char*)ChannelData) + ent->off, ent->len);
        dcmpGetFrame(np, findex, startChan, numChans, dest);
    }
}
#endif

