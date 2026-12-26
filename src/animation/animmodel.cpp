#include "common.h"
#include "animation/animdatabase.h"
#include "animation/animmodel.h"
#include "animation/animsequencer.h"
#include "animation/mdfarchive.h"
#include "bx/math3d.h"
#include "bx/mathconst.h"
#include "bx/matrixvu.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "ealib/mem.h"
#include "mem/memfill.h"
#include "eefpu.h"
#include "libc.h"
#include "render/graphicsman.h"
#include "render/ps2graphicsman.h"
#include "replay/bxreplayframe.h"
#include "vu0.h"

//100%
INCLUDE_ASM("animation/animmodel", __10cAnimModel);
#ifdef SKIP_ASM
cAnimModel::cAnimModel()
{
    InvDefaultMatrices = 0;
    SkelMatrices = 0;
    SkelMatricesScaled = 0;
    ScaleVect = t4Vector(1.0f, 1.0f, 1.0f, 1.0f);
    SkelPoses = 0;
    ModelRefs = 0;
    PartModelOffset = 0;
    MorphChannels = 0;
    NumModelParts = 0;
    NumTextureRefs = 0;
    TextureRefs = 0;
    BoneOffset = 0;
    BoneQuaternion = 0;
    BoneChannelOffset = 0;
    for (int lod = tModelPartRef::kNumLODs - 1; lod >= 0; lod--) {
        MatrixTable[lod].Table = 0;
    }
}
#endif

//100%
INCLUDE_ASM("animation/animmodel", _$_10cAnimModel);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
cAnimModel::~cAnimModel()
{
    cPS2GraphicsMan* GrMan = cGraphicsMan_TheGraphicsMan;
    int i;
    if (InvDefaultMatrices != 0) {
        cMemMan_free(InvDefaultMatrices);
    }
    if (ModelRefs != 0) {
        for (int lod = 0; lod < tModelPartRef::kNumLODs; lod++) {
            if (MatrixTable[lod].Table != 0) {
                cMemMan_free(MatrixTable[lod].Table);
            }
            for (i = 0; i < NumModelParts; i++) {
                for (int variant = 0; variant < MaxModelVariants; variant++) {
                    if (ModelRefs[i].ModelLOD[lod].Variants[variant].BlendTable.Table != 0) {
                        cMemMan_free(ModelRefs[i].ModelLOD[lod].Variants[variant].BlendTable.Table);
                    }
                    GrMan->PurgeCharModel(ModelRefs[i].ModelLOD[lod].Variants[variant].Header);
                    if (ModelRefs[i].ModelLOD[lod].Variants[variant].Header != 0) {
                        cMemMan_free(ModelRefs[i].ModelLOD[lod].Variants[variant].Header);
                    }
                }
                if (ModelRefs[i].ModelLOD[lod].Variants != 0) {
                    cMemMan_free(ModelRefs[i].ModelLOD[lod].Variants);
                }
            }
        }
    }
    if (TextureRefs != 0) {
        for (int i = 0; i < NumTextureRefs; i++) {
            int textureId = TextureRefs[i].TextureID;
            if (textureId >= 0) {
                GrMan->RemoveTexture(textureId);
            }
        }
    }
    if (SkelMatrices != 0) {
        cMemMan_free(SkelMatrices);
    }
    if (SkelMatricesScaled != 0) {
        cMemMan_free(SkelMatricesScaled);
    }
    if (SkelPoses != 0) {
        cMemMan_free(SkelPoses);
    }
    if (ModelRefs != 0) {
        cMemMan_free(ModelRefs);
    }
    if (PartModelOffset != 0) {
        cMemMan_free(PartModelOffset);
    }
    if (MorphChannels != 0) {
        cMemMan_free(MorphChannels);
    }
    if (TextureRefs != 0) {
        cMemMan_free(TextureRefs);
    }
    if (BoneOffset != 0) {
        cMemMan_free(BoneOffset);
    }
    if (BoneQuaternion != 0) {
        cMemMan_free(BoneQuaternion);
    }
    if (BoneChannelOffset != 0) {
        cMemMan_free(BoneChannelOffset);
    }
}
#endif

//100%
INCLUDE_ASM("animation/animmodel", init__10cAnimModelii);
#ifdef SKIP_ASM
void cAnimModel::init(int maxModels, int maxModelVariants)
{
    MaxModelVariants = maxModelVariants;
    MaxModelParts = maxModels;
    ModelRefs = (tModelPartRef*)operator_new(maxModels * sizeof(tModelPartRef), "ModelRefs", 0, 0);
    MEM_fill(ModelRefs, 0, MaxModelParts * sizeof(tModelPartRef));
    NumModelParts = 0;
    NumTextureFiles = 0;
}
#endif

//100%
INCLUDE_ASM("animation/animmodel", addModelPartLOD__10cAnimModeliP15tMdfModelHeaderi);
#ifdef SKIP_ASM
// Another level of detail or variant of a part, or a new part.
void cAnimModel::addModelPartLOD(int lod, tMdfModelHeader* modelPart, int variant)
{
    char* data = (char*)(modelPart + 1);
    for (int i = 0; i < NumModelParts; i++) {
        if (ModelRefs[i].PartID == modelPart->mPartID) {
            ModelRefs[i].ModelLOD[lod].used = true;
            ModelRefs[i].ModelLOD[lod].Variants[variant].Header = modelPart;
            ModelRefs[i].ModelLOD[lod].Variants[variant].Data = data;
            return;
        }
    }
    for (int i = 0; i < tModelPartRef::kNumLODs; i++) {
        ModelRefs[NumModelParts].ModelLOD[i].Variants = new ("ModelVariant", 0, 0) tModelPartVariant[MaxModelVariants];
        MEM_fill(ModelRefs[NumModelParts].ModelLOD[i].Variants, 0, MaxModelVariants * sizeof(tModelPartVariant));
    }
    ModelRefs[NumModelParts].PartID = modelPart->mPartID;
    ModelRefs[NumModelParts].ModelLOD[lod].used = true;
    ModelRefs[NumModelParts].ModelLOD[lod].Variants[variant].Header = modelPart;
    ModelRefs[NumModelParts].ModelLOD[lod].Variants[variant].Data = data;
    ModelRefs[NumModelParts].Bones = (tMdfBone*)(data + modelPart->mOffsetBones);
    ModelRefs[NumModelParts].MorphTargInfo = (tMdfMorphTargetInfo*)(data + modelPart->mOffsetMorphTargs);
    ModelRefs[NumModelParts].HotSpots = (tMdfHotSpot*)(data + modelPart->mOffsetHotSpots);
    ModelRefs[NumModelParts].NumBones = modelPart->mNumBones;
    ModelRefs[NumModelParts].NumHotSpots = modelPart->mNumHotSpots;
    ModelRefs[NumModelParts].NumMorphTargs = modelPart->mNumMorphTargets;
    ModelRefs[NumModelParts].ActiveVariant = variant;
    NumModelParts++;
}
#endif

//100%
INCLUDE_ASM("animation/animmodel", addTextureFile__10cAnimModelPCv);
#ifdef SKIP_ASM
void cAnimModel::addTextureFile(const void* data)
{
    TextureFiles[NumTextureFiles++] = (const char*)data;
}
#endif

//100%
INCLUDE_ASM("animation/animmodel", compareAnimModelPartIds);
#ifdef SKIP_ASM
// For qsort: tModelPartRef.
extern "C" int compareAnimModelPartIds(const void* a, const void* b)
{
    return ((const tModelPartRef*)a)->PartID - ((const tModelPartRef*)b)->PartID;
}
#endif

//100%
INCLUDE_ASM("animation/animmodel", setScale__10cAnimModelff);
#ifdef SKIP_ASM
void cAnimModel::setScale(float lengthScale, float widthScale)
{
    ScaleVect = t4Vector(lengthScale, widthScale, widthScale, 1.0f);
}
#endif

INCLUDE_ASM("animation/animmodel", compile__10cAnimModelb);

//100%
INCLUDE_ASM("animation/animmodel", enablePart__10cAnimModelii);
#ifdef SKIP_ASM
// At one level of detail, or at all of them with a negative one.
void cAnimModel::enablePart(int partID, int lod)
{
    if (partID > MaxPartID) {
        return;
    }
    if (PartModelOffset == 0) {
        return;
    }
    int idx = PartModelOffset[partID];
    if (idx < 0) {
        return;
    }
    tModelPartRef* part = &ModelRefs[idx];
    AllEnabledPartsMask |= part->PartMask;
    if (lod < 0) {
        for (int i = 0; i < tModelPartRef::kNumLODs; i++) {
            part->ModelLOD[i].used = true;
        }
    } else {
        part->ModelLOD[lod].used = true;
    }
}
#endif

//100%
INCLUDE_ASM("animation/animmodel", disablePart__10cAnimModelii);
#ifdef SKIP_ASM
void cAnimModel::disablePart(int partID, int lod)
{
    if (partID > MaxPartID) {
        return;
    }
    if (PartModelOffset == 0) {
        return;
    }
    int idx = PartModelOffset[partID];
    if (idx < 0) {
        return;
    }
    tModelPartRef* part = &ModelRefs[idx];
    AllEnabledPartsMask &= ~part->PartMask;
    if (lod < 0) {
        for (int i = 0; i < tModelPartRef::kNumLODs; i++) {
            part->ModelLOD[i].used = false;
        }
    } else {
        part->ModelLOD[lod].used = false;
        for (int i = 0; i < tModelPartRef::kNumLODs; i++) {
            if (part->ModelLOD[i].used) {
                AllEnabledPartsMask |= part->PartMask;
                break;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("animation/animmodel", disableAllParts__10cAnimModel);
#ifdef SKIP_ASM
void cAnimModel::disableAllParts()
{
    for (int i = 0; i < NumModelParts; i++) {
        for (int lod = 0; lod < tModelPartRef::kNumLODs; lod++) {
            ModelRefs[i].ModelLOD[lod].used = false;
        }
    }
    AllEnabledPartsMask = 0;
}
#endif

//100%
INCLUDE_ASM("animation/animmodel", isPartEnabled__C10cAnimModelii);
#ifdef SKIP_ASM
bool cAnimModel::isPartEnabled(int partID, int lod) const
{
    int idx;
    if (partID > MaxPartID || PartModelOffset == 0 || (idx = PartModelOffset[partID]) < 0) {
        return false;
    }
    return ModelRefs[idx].ModelLOD[lod].used;
}
#endif

//100%
INCLUDE_ASM("animation/animmodel", setModelPartVariant__10cAnimModelii);
#ifdef SKIP_ASM
void cAnimModel::setModelPartVariant(int partID, int variant)
{
    if (partID > MaxPartID) {
        return;
    }
    if (PartModelOffset == 0) {
        return;
    }
    int idx = PartModelOffset[partID];
    if (idx < 0) {
        return;
    }
    tModelPartRef* part = &ModelRefs[idx];
    part->ActiveVariant = variant;
    AllEnabledPartsMask |= part->PartMask;
    for (int i = 0; i < tModelPartRef::kNumLODs; i++) {
        part->ModelLOD[i].used = true;
    }
}
#endif

//100%
INCLUDE_ASM("animation/animmodel", addAnimMinPart__10cAnimModeli);
#ifdef SKIP_ASM
void cAnimModel::addAnimMinPart(int partID)
{
    tModelPartRef* part = &ModelRefs[PartModelOffset[partID]];
    AnimMinPartsMask |= part->PartMask;
}
#endif

//100%
INCLUDE_ASM("animation/animmodel", getFrameRoot__10cAnimModelRC15tAnimBlendFramei);
#ifdef SKIP_ASM
// PORT: PS2-only VU0/MMI asm. Per component of a (x, y, z): s = an approximation of sin, c = the matching
// cos (sqrt(1 - s*s) with the sign fixed up).
static inline void SinCosHalfPi(const t4Vector& a, t4Vector& s, t4Vector& c)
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
        : "$2", "$3", "$4", "$5");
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

// The rotation of three animated angles.
static inline void DecodeQuat(tQuaternion* q, const float* a)
{
    t4Vector angles(a[0], a[1], a[2], 0.0f);
    t4Vector s, c;
    SinCosHalfPi(angles, s, c);
    float qw = s.x * s.y * s.z;
    float qy = s.x * s.y * c.z;
    float qz = s.x * c.y;
    float qx = c.x;
    q->x = qx;
    q->y = qy;
    q->z = qz;
    q->w = qw;
}

// Part k of a bone's rotation in the mirrored pose: one of the four, negated for 4 to 7.
#define FLIPPED(q, bone, k) ((bone)->mFlipQuat[k] < 4 ? (q)[(bone)->mFlipQuat[k]] : -(q)[(bone)->mFlipQuat[k] - 4])

// v given in the pose's own space: a point (w is 1) is turned and moved, a direction (w is 0) only turned.
static inline t4Vector xformPose(const tPose& pose, const t4Vector& v)
{
    if (v.w == 0.0f)
        return QuatXformDoubled(pose.Q, v);
    return QuatXformDoubled(pose.Q, v - t4vect_Origin) + pose.P;
}

// Where a part's first bone is in one frame of an animation.
tPose cAnimModel::getFrameRoot(const tAnimBlendFrame& frame, int partID)
{
    int numFrameParts = cAnimDataBase_TheAnimDataBase->getNumFrameParts(frame.SourceFrame.AnimID);
    for (int i = 0; i < numFrameParts; i++) {
        int framePart = cAnimDataBase_TheAnimDataBase->getFramePartID(frame.SourceFrame.AnimID, i);
        if (framePart == partID) {
            tPose root;
            const tModelPartRef* part = &ModelRefs[PartModelOffset[framePart]];
            int boneOffset = part->PartBoneOffset;
            const tMdfBone* bone = part->Bones;
            int chan = frame.IsFlipped ? BoneChannelOffset[bone->mFlipSourceChanID + boneOffset]
                                       : BoneChannelOffset[boneOffset];
            chan -= BoneChannelOffset[boneOffset];
            float pos[3];
            cAnimDataBase_TheAnimDataBase->getFramePartData(pos, &frame.SourceFrame, i, chan, 3);
            root.P = t4Vector(pos[0], pos[1], pos[2], 1.0f);
            if (frame.IsFlipped)
                root.P = root.P.scale(bone->mFlipOffsetScale);
            if (bone->mParentPartId == -1)
                root.P = xformPose(frame.OrientationOffset, root.P);
            chan += 3;
            float euler[3];
            cAnimDataBase_TheAnimDataBase->getFramePartData(euler, &frame.SourceFrame, i, chan, 3);
            DecodeQuat(&root.Q, euler);
            if (frame.IsFlipped) {
                root.Q = tQuaternion(FLIPPED(root.Q, bone, 3), FLIPPED(root.Q, bone, 0), FLIPPED(root.Q, bone, 1),
                                     FLIPPED(root.Q, bone, 2));
            }
            if (bone->mParentPartId == -1)
                root.Q = frame.OrientationOffset.Q * root.Q;
            return root;
        }
    }
    return tPose::Identity;
}
#endif

//100%
INCLUDE_ASM("animation/animmodel", blend__10cAnimModeliPC15tAnimBlendFramei);
#ifdef SKIP_ASM
// PORT: PS2-only VU0 inline asm: d = d * (1 - t) + v * t.
static inline void lerpTo(t4vect* d, const t4vect* v, float t)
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
static inline void nlerpTo(t4vect* d, const t4vect* v, float t)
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

// Bones whose share of each frame is the same.
struct tBlendGroup {
    ulong Mask;                     // 0x000
    float Weights[64];              // 0x008 by frame
    float Settled;                  // 0x108 what the frames of higher priorities have taken
    float Sum;                      // 0x10C the weights of this priority's
};

static inline void mixMorphs(float* blended, const float* morphs, int numMorphs, float weight)
{
    float rest = 1.0f - weight;
    for (int i = 0; i < numMorphs; i++) blended[i] = rest * blended[i] + weight * morphs[i];
}

// Mixes frames of animations into the model's pose, the higher priorities first: those of one share what the ones above
// have left by their weights. A frame moves some of the bones only, so the bones are split into groups as the frames
// are gone through. What nothing moves is as the model was made.
void cAnimModel::blend(int numFrames, const tAnimBlendFrame* frames, int animMinParts)
{
    t4Vector blendedOffset;
    tQuaternion blendedQuaternion;
    float morphs[128];
    float unflippedMorphs[128];
    float channels[128];
    int isQuaternionSet[64];
    int isOffsetSet[64];
    int isMorphSet[8];
    tBlendGroup groups[64];
    cAnimDataBase* animDataBase = cAnimDataBase_TheAnimDataBase;
    int numGroups;

    MEM_fill(isQuaternionSet, 0, sizeof(isQuaternionSet));
    numGroups = 1;
    MEM_fill(isOffsetSet, 0, sizeof(isOffsetSet));
    MEM_fill(isMorphSet, 0, sizeof(isMorphSet));
    groups[0].Mask = (ulong)-1;
    groups[0].Settled = 0.0f;
    groups[0].Sum = 0.0f;
    int priority = frames->Priority;

    for (int i = 0; i < numFrames; i++) {
        const tAnimBlendFrame* frame = &frames[i];
        if (frame->Weight < 0.03f) {
            for (int g = 0; g < numGroups; g++) groups[g].Weights[i] = 0.0f;
            continue;
        }
        if (frame->Priority < priority) {
            for (int g = 0; g < numGroups; g++) {
                groups[g].Settled += (1.0f - groups[g].Settled) * groups[g].Sum;
                if (groups[g].Settled > 1.0f) groups[g].Settled = 1.0f;
                groups[g].Sum = 0.0f;
            }
            priority = frame->Priority;
        }

        ulong mask = 0;
        int numFrameParts = animDataBase->getNumFrameParts(frame->SourceFrame.AnimID);
        for (int k = 0; k < numFrameParts; k++) {
            int partID = animDataBase->getFramePartID(frame->SourceFrame.AnimID, k);
            if (partID <= MaxPartID) {
                int idx = PartModelOffset[partID];
                if (idx >= 0) {
                    tModelPartRef* part = &ModelRefs[idx];
                    mask |= part->PartMask;
                }
            }
        }
        mask &= AllEnabledPartsMask;
        mask &= frame->Mask;
        if (animMinParts) mask &= AnimMinPartsMask;

        int numOldGroups = numGroups;
        for (int g = 0; g < numOldGroups; g++) {
            ulong groupMask = groups[g].Mask;
            ulong in = groupMask & mask;
            ulong out = groupMask & ~mask;
            if (in == 0) {
                groups[g].Mask = out;
                groups[g].Weights[i] = 0.0f;
            } else {
                if (out != 0) {
                    groups[numGroups].Mask = out;
                    groups[numGroups].Settled = groups[g].Settled;
                    groups[numGroups].Sum = groups[g].Sum;
                    groups[numGroups].Weights[i] = 0.0f;
                    if (i != 0) MEM_copy(groups[numGroups].Weights, groups[g].Weights, i * sizeof(float));
                    numGroups++;
                }
                groups[g].Mask = in;
                groups[g].Sum += frame->Weight;
                float weight = (1.0f - groups[g].Settled) * frame->Weight / groups[g].Sum;
                if (weight < 0.03f)
                    weight = 0.0f;
                else if (weight >= 0.97f)
                    weight = 1.0f;
                groups[g].Weights[i] = weight;
            }
        }
    }

    for (int g = 0; g < numGroups; g++) {
        for (int i = 0; i < numFrames; i++) {
            float weight = groups[g].Weights[i];
            if (weight == 0.0f) continue;
            const tAnimBlendFrame* frame = &frames[i];
            int numFrameParts = animDataBase->getNumFrameParts(frame->SourceFrame.AnimID);
            for (int k = 0; k < numFrameParts; k++) {
                int partID = animDataBase->getFramePartID(frame->SourceFrame.AnimID, k);
                if (partID > MaxPartID) continue;
                int idx = PartModelOffset[partID];
                if (idx < 0) continue;
                tModelPartRef* part = &ModelRefs[idx];
                ulong groupMask = groups[g].Mask;
                if ((part->PartMask & groupMask) == 0) continue;

                int numMorphs = part->NumMorphTargs;
                int morphIndex = part->PartMorphIndex;
                if (numMorphs != 0 && (int)((groupMask >> (TotalBones + morphIndex)) & 1)) {
                    float* dest;
                    int morphOffset = part->PartMorphOffset;
                    if (weight == 1.0f)
                        dest = &MorphChannels[morphOffset];
                    else
                        dest = &morphs[morphOffset];
                    if (frame->IsFlipped) {
                        animDataBase->getFramePartData(unflippedMorphs, &frame->SourceFrame, k, 0, numMorphs);
                        for (int j = 0; j < numMorphs; j++)
                            dest[j] = unflippedMorphs[part->MorphTargInfo[j].mFlipSourceChanID];
                    } else {
                        animDataBase->getFramePartData(dest, &frame->SourceFrame, k, 0, numMorphs);
                    }
                    if (weight == 1.0f) {
                        isMorphSet[morphIndex] = 1;
                    } else {
                        mixMorphs(&MorphChannels[morphOffset], dest, numMorphs, weight);
                    }
                }

                if (part->NumBones > 0)
                    animDataBase->getFramePartData(channels, &frame->SourceFrame, k, 0, 128);

                int first = part->PartBoneOffset;
                tMdfBone* bone = part->Bones;
                for (int b = first; b < first + part->NumBones; b++, bone++) {
                    if (((groups[g].Mask >> b) & 1) == 0) continue;
                    int channel;
                    if (frame->IsFlipped)
                        channel = BoneChannelOffset[bone->mFlipSourceChanID + first];
                    else
                        channel = BoneChannelOffset[b];
                    channel -= BoneChannelOffset[first];

                    if (bone->mChanMask & tMdfBone::kChan_Offset) {
                        t4Vector* offset;
                        if (weight == 1.0f)
                            offset = &BoneOffset[b];
                        else
                            offset = &blendedOffset;
                        offset->x = channels[channel];
                        offset->y = channels[channel + 1];
                        offset->z = channels[channel + 2];
                        offset->w = 1.0f;
                        channel += 3;
                        if (frame->IsFlipped) *offset = offset->scale(bone->mFlipOffsetScale);
                        if (bone->mParentPartId == -1) *offset = xformPose(frame->OrientationOffset, *offset);
                        if (weight == 1.0f)
                            isOffsetSet[b] = 1;
                        else
                            lerpTo(&BoneOffset[b], offset, weight);
                    }

                    if (bone->mChanMask & tMdfBone::kChan_Quaternion) {
                        tQuaternion* quaternion;
                        if (weight == 1.0f)
                            quaternion = &BoneQuaternion[b];
                        else
                            quaternion = &blendedQuaternion;
                        const float* angles = &channels[channel];
                        DecodeQuat(quaternion, angles);
                        if (frame->IsFlipped) {
                            *quaternion = tQuaternion(FLIPPED(*quaternion, bone, 3), FLIPPED(*quaternion, bone, 0),
                                                      FLIPPED(*quaternion, bone, 1), FLIPPED(*quaternion, bone, 2));
                        }
                        if (bone->mParentPartId == -1) *quaternion = frame->OrientationOffset.Q * *quaternion;
                        if (weight == 1.0f)
                            isQuaternionSet[b] = 1;
                        else
                            nlerpTo(&BoneQuaternion[b], quaternion, weight);
                    }
                }
            }
        }
    }

    for (int i = 0; i < NumModelParts; i++) {
        tMdfBone* bones = ModelRefs[i].Bones;
        for (int j = 0; j < ModelRefs[i].NumBones; j++) {
            int b = j + ModelRefs[i].PartBoneOffset;
            if (!isOffsetSet[b]) BoneOffset[b] = bones[j].mOffset;
            if (!isQuaternionSet[b]) BoneQuaternion[b] = bones[j].mQuaternion;
        }
        tModelPartRef* part = &ModelRefs[i];
        if (part->PartMorphIndex >= 0 && !isMorphSet[part->PartMorphIndex])
            MEM_fill(&MorphChannels[part->PartMorphOffset], 0, part->NumMorphTargs * sizeof(float));
    }
}
#endif

//100%
INCLUDE_ASM("animation/animmodel", setSkelMatrix__10cAnimModeliP14sAnimModelBone);
#ifdef SKIP_ASM
static inline void scaleAxes(const t4Matrix* bone, t4Matrix* scaled, const t4vect& scale)
{
    Mat4ScaleRowsSetReorderVolatile(scaled, bone, scale);
}

void cAnimModel::setSkelMatrix(int boneidx, sAnimModelBone* pose)
{
    QuatPosToMat4Volatile(&SkelMatrices[boneidx], pose->rot, pose->pos);
    scaleAxes(&SkelMatrices[boneidx], &SkelMatricesScaled[boneidx], ScaleVect);
}
#endif

//100%
INCLUDE_ASM("animation/animmodel", transform__10cAnimModelPC5tPose);
#ifdef SKIP_ASM
// The bones' poses in the world, from their parents down. @p roots: where the bones without one go, in their order.
void cAnimModel::transform(const tPose* roots)
{
    for (int i = 0; i < NumModelParts; i++) {
        tMdfBone* bones = ModelRefs[i].Bones;
        for (int j = 0; j < ModelRefs[i].NumBones; j++) {
            int k = j + ModelRefs[i].PartBoneOffset;
            const tPose* parent;
            short parentId = bones[j].mParentId;
            if (parentId < 0)
                parent = roots++;
            else
                parent = &getSkelPose(parentId);
            tPose local;
            local.P = getBoneOffset(k);
            local.Q = BoneQuaternion[k];
            ((tPose*)SkelPoses)[k] = *parent * local;
        }
    }
}
#endif

//100%
INCLUDE_ASM("animation/animmodel", buildSkelMatrices__10cAnimModel);
#ifdef SKIP_ASM
void cAnimModel::buildSkelMatrices()
{
    for (int i = 0; i < TotalBones; i++) {
        setSkelMatrix(i, &SkelPoses[i]);
    }
}
#endif

//100%
INCLUDE_ASM("animation/animmodel", transformHotSpot__10cAnimModelii);
#ifdef SKIP_ASM
// Where one of a part's marked points is in the world.
t4Vector cAnimModel::transformHotSpot(int partID, int index)
{
    for (int i = 0; i < NumModelParts; i++) {
        if (ModelRefs[i].PartID == partID) {
            return SkelMatricesScaled[ModelRefs[i].HotSpots[index].mBoneId + ModelRefs[i].PartBoneOffset]
                * t4Vector(ModelRefs[i].HotSpots[index].mOffset, 1.0f);
        }
    }
    return t4vect_Origin;
}
#endif

//100%
INCLUDE_ASM("animation/animmodel", applyOffset__10cAnimModelRC8t4Vector);
#ifdef SKIP_ASM
void cAnimModel::applyOffset(const t4Vector& offset)
{
    for (int i = 0; i < NumModelParts; i++) {
        for (int j = 0; j < ModelRefs[i].NumBones; j++) {
            int k = j + ModelRefs[i].PartBoneOffset;
            SkelPoses[k].pos += offset;
            {
                t4Vector position = static_cast<const t4MatrixVU&>(SkelMatrices[k]).getOffset() + offset;
                SkelMatrices[k].row[3] = position;
            }
            {
                t4Vector position = static_cast<const t4MatrixVU&>(SkelMatricesScaled[k]).getOffset() + offset;
                SkelMatricesScaled[k].row[3] = position;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("animation/animmodel", render__10cAnimModelibi);
#ifdef SKIP_ASM
// static in both of the functions that draw.
extern int cAnimModel_render_initFlag;
extern t4MatrixVU cAnimModel_render_skinMatrices[64];
extern int cAnimModel_rendershadow_initFlag;
extern t4MatrixVU cAnimModel_rendershadow_skinMatrices[64];

inline void* operator new[](__SIZE_TYPE__, void* p) { return p; }

static inline t4MatrixVU multiply(const t4Matrix& a, const t4Matrix& b)
{
    t4MatrixVU product(a, b);
    return product;
}

void cAnimModel::render(int lod, bool additiveBoard, int additivePlayer)
{
    cPS2GraphicsMan* GrMan = cGraphicsMan_TheGraphicsMan;
    if (cAnimModel_render_initFlag == 0) {
        new (cAnimModel_render_skinMatrices) t4MatrixVU[64];
        cAnimModel_render_initFlag = 1;
    }
    for (int i = 0; i < TotalBones; i++) {
        cAnimModel_render_skinMatrices[i] = multiply(SkelMatricesScaled[i], InvDefaultMatrices[i]);
    }
    if (AllowVariance) {
        for (int i = 0; i < NumModelParts; i++) {
            if (ModelRefs[i].ModelLOD[lod].used) {
                tModelPartVariant* variant = &ModelRefs[i].ModelLOD[lod].Variants[ModelRefs[i].ActiveVariant];
                if (variant->Header != 0) {
                    GrMan->GenerateBlendedMatrices(cAnimModel_render_skinMatrices, 0, variant->BlendTable.Table,
                                                   variant->BlendTable.NumEntries, 0);
                    int additive = ModelRefs[i].PartID == tModelPartRef::kPartBoard ? additiveBoard : additivePlayer;
                    GrMan->DrawCharModel(variant->Header, variant->Data, ScaleVect.y, additive, 0);
                }
            }
        }
    } else {
        GrMan->GenerateBlendedMatrices(cAnimModel_render_skinMatrices, 0, MatrixTable[lod].Table,
                                       MatrixTable[lod].NumEntries, 0);
        for (int i = 0; i < NumModelParts; i++) {
            if (ModelRefs[i].ModelLOD[lod].used) {
                tModelPartVariant* variant = ModelRefs[i].ModelLOD[lod].Variants;
                if (variant->Header != 0) {
                    int additive = ModelRefs[i].PartID == tModelPartRef::kPartBoard ? additiveBoard : additivePlayer;
                    GrMan->DrawCharModel(variant->Header, variant->Data, ScaleVect.y, additive, 0);
                }
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("animation/animmodel", rendershadow__10cAnimModeliRC5tARGBT2);
#ifdef SKIP_ASM
static inline bool isBoard(int partID) { return (unsigned int)(partID - tModelPartRef::kPartBoots) < 2; }

// The boots are drawn with the board.
void cAnimModel::rendershadow(int lod, const tARGB& boardcol, const tARGB& shdwcol)
{
    if (cAnimModel_rendershadow_initFlag == 0) {
        new (cAnimModel_rendershadow_skinMatrices) t4MatrixVU[64];
        cAnimModel_rendershadow_initFlag = 1;
    }
    cPS2GraphicsMan* GrMan = cGraphicsMan_TheGraphicsMan;
    for (int i = 0; i < TotalBones; i++) {
        cAnimModel_rendershadow_skinMatrices[i] = multiply(SkelMatrices[i], InvDefaultMatrices[i]);
    }
    if (AllowVariance) {
        for (int i = 0; i < NumModelParts; i++) {
            if (ModelRefs[i].ModelLOD[lod].used) {
                tModelPartVariant* variant = &ModelRefs[i].ModelLOD[lod].Variants[ModelRefs[i].ActiveVariant];
                if (variant->Header != 0) {
                    GrMan->GenerateBlendedMatrices(cAnimModel_rendershadow_skinMatrices, 0, variant->BlendTable.Table,
                                                   variant->BlendTable.NumEntries, 0);
                    const tARGB& colour = isBoard(ModelRefs[i].PartID) ? boardcol : shdwcol;
                    GrMan->DrawCharShadowModel(variant->Header, variant->Data, colour);
                }
            }
        }
    } else {
        GrMan->GenerateBlendedMatrices(cAnimModel_rendershadow_skinMatrices, 0, MatrixTable[lod].Table,
                                       MatrixTable[lod].NumEntries, 0);
        for (int i = 0; i < NumModelParts; i++) {
            if (ModelRefs[i].ModelLOD[lod].used) {
                tModelPartVariant* variant = ModelRefs[i].ModelLOD[lod].Variants;
                if (variant->Header != 0) {
                    const tARGB& colour = isBoard(ModelRefs[i].PartID) ? boardcol : shdwcol;
                    GrMan->DrawCharShadowModel(variant->Header, variant->Data, colour);
                }
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("animation/animmodel", getBoneSkelIndex__10cAnimModeliPCc);
#ifdef SKIP_ASM
int cAnimModel::getBoneSkelIndex(int partID, const char* name)
{
    tModelPartRef* part = &ModelRefs[PartModelOffset[partID]];
    tMdfBone* bones = part->Bones;
    for (int i = 0; i < part->NumBones; i++) {
        if (strcmp(bones[i].mName, name) == 0) return part->PartBoneOffset + i;
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("animation/animmodel", getGraftMask__10cAnimModeliPCc);
#ifdef SKIP_ASM
// The bits of a part's bones, for a frame's Mask: @p names has them with commas between. "morph" is its morphing.
ulong cAnimModel::getGraftMask(int partID, const char* names)
{
    if (MaxPartID < partID) return 0;
    int* partOffsets = PartModelOffset;
    if (partOffsets == 0 || partOffsets[partID] < 0) return 0;
    const char* name = names;
    ulong mask = 0;
    tModelPartRef* part = &ModelRefs[partOffsets[partID]];
    while (*name) {
        const char* nameEnd = name;
        while (*nameEnd != 0 && *nameEnd != ',') {
            nameEnd++;
        }
        int length = nameEnd - name;
        if (part->PartMorphIndex >= 0 && strncmp(name, "morph", length) == 0) {
            mask |= (ulong)1 << (part->PartMorphIndex + TotalBones);
        } else {
            tMdfBone* bones = part->Bones;
            for (int i = 0; i < part->NumBones; i++) {
                if (strncmp(bones[i].mName, name, length) == 0 && bones[i].mName[length] == 0) {
                    mask |= (ulong)1 << (part->PartBoneOffset + i);
                    break;
                }
            }
        }
        name = nameEnd + (*nameEnd == ',');
    }
    return mask;
}
#endif

//100%
INCLUDE_ASM("animation/animmodel", writeToReplayFrame__10cAnimModelP14cBxReplayFrame);
#ifdef SKIP_ASM
void cAnimModel::writeToReplayFrame(cBxReplayFrame* data)
{
    data->write((const char*)SkelPoses, TotalBones * sizeof(sAnimModelBone));
}
#endif

//100%
INCLUDE_ASM("animation/animmodel", readFromReplayFrame__10cAnimModelP14cBxReplayFrame);
#ifdef SKIP_ASM
void cAnimModel::readFromReplayFrame(cBxReplayFrame* data)
{
    data->read((char*)SkelPoses, TotalBones * sizeof(sAnimModelBone));
}
#endif
