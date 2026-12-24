#include "eefpu.h"    /* host: SqrtF */
// Vector/quaternion with constructors (temps go straight into the return slot).
struct sAmQuat_ECD8
{
    float x, y, z, w;
    sAmQuat_ECD8() {}
    sAmQuat_ECD8(float ax, float ay, float az, float aw) { x = ax; y = ay; z = az; w = aw; }
    float operator[](int i) const;
} __attribute__((aligned(16)));

struct sAmXform_ECD8
{
    sAmQuat_ECD8 pos;
    sAmQuat_ECD8 rot;
};

// The animation key (see cAdfDataSource_getFramePartData): clip id, time, and the root transform.
struct sAnimKey_ECD8
{
    unsigned int id;            // 0x00 low byte = bank (cAnimDataBase_TheAnimDataBase index), >> 8 = clip
    float time;                 // 0x04
    char pad08[0x18];
    sAmXform_ECD8 xf;           // 0x20 applied to root bones
    int unk_40;                 // 0x40 nonzero: per-bone scale/swizzle from the bone info
};

// One 0x14-byte clip header and one 8-byte entry (see cAdfDataSource_getFramePartData).
struct sAnimClip_ECD8
{
    int unk_00;
    int firstEntry;             // 0x04
    unsigned short numChannels; // 0x08
    unsigned short numSegs;     // 0x0A
    int unk_0C;
    int unk_10;
};

struct sAnimEntry_ECD8
{
    int offset;
    unsigned char part;         // 0x4 channel's part
    unsigned char slot;
    unsigned short size;
};

// The bank object (func_00311290 sets it up).
struct sAnimBank_ECD8
{
    char* unk_00;
    char* data;                 // 0x04
    sAnimClip_ECD8* clips;      // 0x08
    sAnimEntry_ECD8* entries;   // 0x0C
};

// One boneNames entry (0x50 bytes) as this function reads it.
struct sAmBoneInfo_ECD8
{
    char name[0x10];
    short unk_10;               // 0x10 -1: apply the key's transform
    short unk_12;
    short unk_14;
    short unk_16;               // 0x16 offset index (with key->unk_40)
    unsigned char swizzle[4];   // 0x18 source component per x, y, z, w; >= 4 = negated
    char pad1C[0x24];
    sAmQuat_ECD8 scale;         // 0x40
};

extern void* cAnimDataBase_TheAnimDataBase_raw __asm__("cAnimDataBase_TheAnimDataBase");
extern const t4Vector t4vect_Origin;
// tPose::Identity: const, written only by the bx static initializer (func_00320550).
// Host: under its own name (cAnimModel_compile, spliced into the same unit, declares it as an sAnimModelBone).
extern const sAmXform_ECD8 tPose_Identity_ECD8 __asm__("tPose_Identity");
// Host: the count is the definition's int64_t (cAdfDataSource::getFramePartData): one 8-byte stack slot on i386.
extern "C" void cAdfDataSource_getFramePartData(void* bank, float* out, void* key, int channel, int first,
                                                int64_t count);

// PORT: PS2-only VU0 macro-mode asm (quaternion product a * b).
static inline sAmQuat_ECD8 amQuatMul_ECD8(const sAmQuat_ECD8& a, const sAmQuat_ECD8& b)
{
    sAmQuat_ECD8 r;
    *(t4Vector*)&r = QuatMul(*(const t4Vector*)&a, *(const t4Vector*)&b);
    return r;
}

// PORT: PS2-only VU0 inline asm (a - b).
static inline sAmQuat_ECD8 amSub_ECD8(const sAmQuat_ECD8& a, const sAmQuat_ECD8& b)
{
    sAmQuat_ECD8 r;
    *(t4Vector*)&r = Vec4Sub(*(const t4Vector*)&a, *(const t4Vector*)&b);
    return r;
}

// PORT: PS2-only VU0 inline asm (a + b).
static inline sAmQuat_ECD8 amAdd_ECD8(const sAmQuat_ECD8& a, const sAmQuat_ECD8& b)
{
    sAmQuat_ECD8 r;
    *(t4Vector*)&r = Vec4Add(*(const t4Vector*)&a, *(const t4Vector*)&b);
    return r;
}

// PORT: PS2-only VU0 inline asm (v rotated by quaternion q).
static inline sAmQuat_ECD8 amRot_ECD8(const sAmQuat_ECD8& q, const sAmQuat_ECD8& v)
{
    sAmQuat_ECD8 r;
    *(t4Vector*)&r = QuatRotate(*(const t4Vector*)&q, *(const t4Vector*)&v);
    return r;
}

// v transformed by xf: a direction (w == 0) is only rotated, a point is rotated about t4vect_Origin and moved.
static inline sAmQuat_ECD8 amTransform_ECD8(const sAmXform_ECD8& xf, const sAmQuat_ECD8& v)
{
    if (v.w == 0.0f)
        return amRot_ECD8(xf.rot, v);
    return amAdd_ECD8(amRot_ECD8(xf.rot, amSub_ECD8(v, *(const sAmQuat_ECD8*)&t4vect_Origin)), xf.pos);
}

// PORT: PS2-only VU0/MMI asm. Per component of a (x, y, z): s = an approximation of sin, c = the matching
// cos (sqrt(1 - s*s) with the sign fixed up).
static inline void amSinCos_ECD8(const sAmQuat_ECD8& a, sAmQuat_ECD8& s, sAmQuat_ECD8& c)
{
// host/drafts: the PS2 branch (#if EE_INLINE_ASM) is not vendored; the harness draft has it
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
}

struct sAmFloat4_ECD8
{
    float f[4];
};

// Component k of q (k = 0..3), or -component (k - 4) for k >= 4.
static inline float amSwizzle_ECD8(const sAmFloat4_ECD8* q, const unsigned char& k)
{
    if (k < 4)
        return q->f[k];
    return -q->f[k - 4];
}

// tquat::operator[](int) const: component i.
inline float sAmQuat_ECD8::operator[](int i) const
{
    return ((const sAmFloat4_ECD8*)this)->f[i];
}

// Quaternion constructed w first.
struct sAmQuatW_ECD8 : sAmQuat_ECD8
{
    sAmQuatW_ECD8(float aw, float ax, float ay, float az) { w = aw; x = ax; y = ay; z = az; }
};

// The bank of a key: cAnimDataBase_TheAnimDataBase is the bank table (low byte of the id indexes it).
static inline sAnimBank_ECD8* amBank_ECD8(const sAnimKey_ECD8* key)
{
    return *(sAnimBank_ECD8**)((char*)cAnimDataBase_TheAnimDataBase_raw + ((key->id & 0xFF) << 2));
}

// On Tour's DecodeQuat(tQuaternion*, const float*): Euler angles to a rotation.
static inline void amDecodeQuat_ECD8(sAmQuat_ECD8* q, const float* a)
{
    sAmQuat_ECD8 angles(a[0], a[1], a[2], 0.0f);
    sAmQuat_ECD8 s, c;
    amSinCos_ECD8(angles, s, c);
    float qw = s.x * s.y * s.z;
    float qy = s.x * s.y * c.z;
    float qz = s.x * c.y;
    float qx = c.x;
    q->x = qx;
    q->y = qy;
    q->z = qz;
    q->w = qw;
}

// cAnimModel::getFrameRoot(const tAnimBlendFrame&, int) (On Tour): the root pose of part wantPartID in the frame.
static sAmXform_ECD8 getFrameRoot_ECD8(cAnimModel* self, const sAnimKey_ECD8& frame, int wantPartID)
{
    int numParts = amBank_ECD8(&frame)->clips[frame.id >> 8].numChannels;
    for (int part = 0; part < numParts; part++)
    {
        sAnimClip_ECD8* clip = &amBank_ECD8(&frame)->clips[frame.id >> 8];
        int partID = amBank_ECD8(&frame)->entries[clip->firstEntry + part * clip->numSegs].part;
        if (partID == wantPartID)
        {
            sAmXform_ECD8 rootPose;
            sAnimModelPart* modelRef = &self->parts[self->partIndex[wantPartID]];
            int boneStart = modelRef->firstBone;
            sAmBoneInfo_ECD8* bone = (sAmBoneInfo_ECD8*)modelRef->boneNames;
            int channel = frame.unk_40 != 0 ? self->boneChannelIndex[bone->unk_16 + boneStart]
                                            : self->boneChannelIndex[boneStart];
            channel -= self->boneChannelIndex[boneStart];
            float data[3];
            cAdfDataSource_getFramePartData(amBank_ECD8(&frame), data, (void*)&frame, part, channel, 3);
            rootPose.pos = sAmQuat_ECD8(data[0], data[1], data[2], 1.0f);
            if (frame.unk_40 != 0)
                rootPose.pos = sAmQuat_ECD8(rootPose.pos.x * bone->scale.x, rootPose.pos.y * bone->scale.y,
                                            rootPose.pos.z * bone->scale.z, rootPose.pos.w * bone->scale.w);
            if (bone->unk_10 == -1)
                rootPose.pos = amTransform_ECD8(frame.xf, rootPose.pos);
            channel += 3;
            float tmp[3];
            cAdfDataSource_getFramePartData(amBank_ECD8(&frame), tmp, (void*)&frame, part, channel, 3);
            amDecodeQuat_ECD8(&rootPose.rot, tmp);
            if (frame.unk_40 != 0)
            {
                rootPose.rot = sAmQuatW_ECD8(bone->swizzle[3] < 4 ? rootPose.rot[bone->swizzle[3]] : -rootPose.rot[bone->swizzle[3] - 4],
                                             bone->swizzle[0] < 4 ? rootPose.rot[bone->swizzle[0]] : -rootPose.rot[bone->swizzle[0] - 4],
                                             bone->swizzle[1] < 4 ? rootPose.rot[bone->swizzle[1]] : -rootPose.rot[bone->swizzle[1] - 4],
                                             bone->swizzle[2] < 4 ? rootPose.rot[bone->swizzle[2]] : -rootPose.rot[bone->swizzle[2] - 4]);
            }
            if (bone->unk_10 == -1)
                rootPose.rot = amQuatMul_ECD8(frame.xf.rot, rootPose.rot);
            return rootPose;
        }
    }
    return tPose_Identity_ECD8;
}

// Host: the callers (ai/ai, ai/computer, ai/rider) declare the out-pointer form, void(pose*, model, frame, part). The
// same on the PS2; on i386 a record result's callee pops its hidden pointer (ret $4) and those callers don't expect it.
extern "C" void func_0030ECD8(sAmXform_ECD8* out, cAnimModel* self, const sAnimKey_ECD8& frame, int wantPartID)
{
    *out = getFrameRoot_ECD8(self, frame, wantPartID);
}
