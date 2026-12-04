#include "eefpu.h"    /* host: SqrtF */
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

extern void* cAnimDataBase_TheAnimDataBase_raw __asm__("cAnimDataBase_TheAnimDataBase");
extern t4Vector t4vect_Origin;
extern "C" void MEM_fill(void* dst, int c, int n);
extern "C" void* MEM_copy(void* dst, const void* src, int n);
// Host: the count is the definition's int64_t (cAdfDataSource::getFramePartData): one 8-byte stack slot on i386.
extern "C" void cAdfDataSource_getFramePartData(void* bank, float* out, void* layer, int channel, int first,
                                                int64_t count);

// PORT: PS2-only VU0 macro-mode asm (quaternion product a * b).
static inline sAmQuat_F2B0 amQuatMul_F2B0(const sAmQuat_F2B0& a, const sAmQuat_F2B0& b)
{
    sAmQuat_F2B0 r;
    *(t4Vector*)&r = QuatMul(*(const t4Vector*)&a, *(const t4Vector*)&b);
    return r;
}

// PORT: PS2-only VU0 inline asm (a - b).
static inline sAmQuat_F2B0 amSub_F2B0(const sAmQuat_F2B0& a, const sAmQuat_F2B0& b)
{
    sAmQuat_F2B0 r;
    *(t4Vector*)&r = Vec4Sub(*(const t4Vector*)&a, *(const t4Vector*)&b);
    return r;
}

// PORT: PS2-only VU0 inline asm (a + b).
static inline sAmQuat_F2B0 amAdd_F2B0(const sAmQuat_F2B0& a, const sAmQuat_F2B0& b)
{
    sAmQuat_F2B0 r;
    *(t4Vector*)&r = Vec4Add(*(const t4Vector*)&a, *(const t4Vector*)&b);
    return r;
}

// PORT: PS2-only VU0 inline asm (v rotated by quaternion q).
static inline sAmQuat_F2B0 amRot_F2B0(const sAmQuat_F2B0& q, const sAmQuat_F2B0& v)
{
    sAmQuat_F2B0 r;
    *(t4Vector*)&r = QuatRotate(*(const t4Vector*)&q, *(const t4Vector*)&v);
    return r;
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

// PORT: PS2-only VU0 inline asm: d = d * (1 - t) + v * t.
static inline void amLerp_F2B0(sAmQuat_F2B0* d, const sAmQuat_F2B0* v, float t)
{
    int tmp;
// host/drafts: the PS2 branch (#if EE_INLINE_ASM) is not vendored; the harness draft has it
    // PORT: d = d * 1 - d * t + v * t on all four lanes, each step rounded as the VU's ACC chain rounds it.
    float* dp = &d->x;
    const float* vp = &v->x;
    for (int i = 0; i < 4; i++) {
        float acc = dp[i] - dp[i] * t;
        dp[i] = acc + vp[i] * t;
    }
}

// PORT: PS2-only VU0/MMI inline asm: d = normalize(d * (1 - t) + v' * t), v' = v negated when dot(d, v) < 0.
static inline void amNlerp_F2B0(sAmQuat_F2B0* d, const sAmQuat_F2B0* v, float t)
{
    int tmp, sign;
// host/drafts: the PS2 branch (#if EE_INLINE_ASM) is not vendored; the harness draft has it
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
#define BANK_F2B0(banks, id) (*(sAnimBank_F2B0**)((char*)(banks) + (((id) & 0xFF) << 2)))

// Blends the layers into the model's local pose. Layers are taken in order; a layer with a lower priority than
// the one before closes the current pass. Bones the layers share are split into groups so each group's
// weights add up separately; finally bones and channels no layer drove fall back to the rest pose / zero.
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
    void* banks = cAnimDataBase_TheAnimDataBase_raw;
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
                    // self + 0x3C: the model's channel values (part->unk_08 is this part's first one).
                    if (w == 1.0f)
                        dst = &(*(float**)((char*)self + 0x3C))[off];
                    else
                        dst = &chan[off];
                    if (r->unk_40 != 0)
                    {
                        cAdfDataSource_getFramePartData(BANK_F2B0(banks, (unsigned char)r->id), remap, r, k, 0, cnt);
                        for (int j = 0; j < cnt; j++)
                            dst[j] = *(remap + ((int*)pt->MorphTargInfo)[j]);
                    }
                    else
                    {
                        cAdfDataSource_getFramePartData(BANK_F2B0(banks, (unsigned char)r->id), dst, r, k, 0, cnt);
                    }
                    if (w == 1.0f)
                    {
                        chanDone[ch] = 1;
                    }
                    else
                    {
                        // PORT: int arithmetic gives the target's offset-first addu.
                        float* d = (float*)((off << 2) + (int)*(float**)((char*)self + 0x3C));                        float iw = 1.0f - w;
                        for (int j = 0; j < cnt; j++)
                            d[j] = iw * d[j] + w * dst[j];
                    }
                }

                if (pt->numBones > 0)
                    cAdfDataSource_getFramePartData(BANK_F2B0(banks, (unsigned char)r->id), data, r, k, 0, 0x80);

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
                            const sAmFloat4_F2B0* q = (const sAmFloat4_F2B0*)rot;
                            *rot = sAmQuatW_F2B0(amSwizzle_F2B0(q, info->swizzle[3]), amSwizzle_F2B0(q, info->swizzle[0]),
                                                 amSwizzle_F2B0(q, info->swizzle[1]), amSwizzle_F2B0(q, info->swizzle[2]));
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
        sAmBoneInfo_F2B0* info = (sAmBoneInfo_F2B0*)((sAnimModelPart*)(g * (int)sizeof(sAnimModelPart) + (int)self->parts))->boneNames;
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
            MEM_fill(&(*(float**)((char*)self + 0x3C))[pt->PartMorphOffset], 0, pt->NumMorphTargs * 4);
    }
}
