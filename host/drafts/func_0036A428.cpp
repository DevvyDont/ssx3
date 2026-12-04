#include "minmax.h"   /* host: MinOf / MaxOf for g++'s <? / >? */
extern void* SPRMan;
extern "C" char* func_0038F460(void* self, unsigned int addr, int size, int flags);
extern "C" void func_0038F598(void* self, int size, int a2);
extern int D_004A41A8[2];
extern int D_004A5A28[2];
extern int D_004A5A30[2];
extern unsigned int D_004A5A38[2];
extern int D_004A5A40[2];
extern float D_004A5A48[2];

struct sGmV4_A428 {
    float x, y, z, w;
    sGmV4_A428() {}
    sGmV4_A428(float ax, float ay, float az, float aw) : x(ax), y(ay), z(az), w(aw) {}
    // PORT: 128-bit integer copy (one lq/sq pair).
    sGmV4_A428(const sGmV4_A428& o) { *(cQuad128*)this = *(const cQuad128*)&o; }
} __attribute__((aligned(16)));

struct sGmMtx_A428 {
    float m[4][4];
} __attribute__((aligned(16)));

struct sGmFog_A428 {
    float nearZ;            // 0x0
    float farZ;             // 0x4
    int mode;               // 0x8: 0 linear, 1 exp, 2 exp2
    float density;          // 0xC
    float pad10;            // 0x10
    float r;                // 0x14
    float g;                // 0x18
    float b;                // 0x1C
};

struct sGmFogOwner_A428 {
    char pad_0x0[0x6C64];
    sGmFog_A428 fog[2];     // 0x6C64
};

// PORT: PS2-only VU0 inline asm (m * v).
static inline sGmV4_A428 vu0Apply_A428(const sGmMtx_A428* m, const sGmV4_A428& v)
{
    sGmV4_A428 r;
    *(t4Vector*)&r = Mat4MulVec((const t4Matrix*)m, *(const t4Vector*)&v);
    return r;
}

// PORT: PS2-only VU0 inline asm (v *= s).
static inline void vu0ScaleIn_A428(sGmV4_A428& v, float s)
{
    int t;
    Vec4ScaleInPlaceSplit(*(t4Vector*)&v, s);
}

static inline float clampf_A428(float v, float lo, float hi)
{
    return v >= lo ? MinOf(v, hi) : lo; // PORT: g++ minimum operator (min.s)
}

static inline int clampi_A428(int v, int lo, int hi)
{
    return v < lo ? lo : MinOf(v, hi); // PORT: g++ minimum operator
}

static inline int clampa_A428(int v, int lo, int hi)
{
    if (v >= lo) {
        return MinOf(v, hi); // PORT: g++ minimum operator
    }
    return lo;
}

// CLUT index swizzle (bits 3 and 4 swapped).
static inline int clutIdx_A428(int i)
{
    return (i & ~0x18) | ((i & 8) << 1) | ((i & 0x10) >> 1);
}

static inline float expTaylor_A428(float x)
{
    float t = (((x * 0.0001984127302421257f + 0.0013888890389353037f) * x + 0.008333333767950535f) * x + 0.0416666679084301f) * x + 0.1666666716337204f;
    t = t * x + 0.5f;
    return (t * x + 1.0f) * x + 1.0f;
}

// Builds fog table `idx` (256 swizzled CLUT entries: fog colour, alpha from depth) when its parameters changed.
extern "C" void func_0036A428(void* self, void* vaddr, int idx)
{
    sGmFog_A428* fog = &((sGmFogOwner_A428*)self)->fog[idx];
    sGmV4_A428 n = vu0Apply_A428(&((sGmMtx_A428*)((char*)self + 0x5930))[idx], sGmV4_A428(0.0f, 0.0f, fog->nearZ, 1.0f));
    sGmV4_A428 f = vu0Apply_A428(&((sGmMtx_A428*)((char*)self + 0x5930))[idx], sGmV4_A428(0.0f, 0.0f, fog->farZ, 1.0f));
    vu0ScaleIn_A428(n, 1.0f / n.w);
    vu0ScaleIn_A428(f, 1.0f / f.w);
    int zn = clampi_A428((int)n.z >> 8, 0, 0xFF);
    int zf = clampi_A428((int)f.z >> 8, 0, 0xFF);
    int range = zn - zf + 1;
    if (range <= 0) {
        range = 1;
    }
    unsigned int color = (int)(fog->r * 255.0f) | ((int)(fog->g * 255.0f) << 8) | ((int)(fog->b * 255.0f) << 16);
    float inv = 1.0f / (float)range;
    if (D_004A41A8[idx] != 0 && zn == D_004A5A28[idx] && zf == D_004A5A30[idx] && color == D_004A5A38[idx] &&
        fog->mode == D_004A5A40[idx] && fog->density == D_004A5A48[idx]) {
        return;
    }
    D_004A41A8[idx] = 1;
    D_004A5A28[idx] = zn;
    D_004A5A30[idx] = zf;
    D_004A5A38[idx] = color;
    void* dma = SPRMan;
    D_004A5A40[idx] = fog->mode;
    D_004A5A48[idx] = fog->density;
    unsigned int* buf = (unsigned int*)func_0038F460(dma, (unsigned int)vaddr, 0x400, 0);
    int a;
    switch (fog->mode) {
    case 0:
        for (int i = 0; i < zn; i++) {
            int j = clutIdx_A428(i);
            a = (((i > zf ? i : zf) - zf) << 7) / range;
            buf[j] = color | (clampa_A428(a, 0, 0x80) << 24);
        }
        break;
    case 1:
        for (int i = 0; i < zn; i++) {
            float x = -(fog->density * 0.1f * (float)(zn - (i > zf ? i : zf) + 1) * inv);
            float e = expTaylor_A428(x);
            buf[clutIdx_A428(i)] = color | ((int)(clampf_A428(e, 0.0f, 1.0f) * 128.0f) << 24);
        }
        break;
    case 2:
        for (int i = 0; i < zn; i++) {
            float x = fog->density * 0.1f * (float)(zn - (i > zf ? i : zf) + 1) * inv;
            float e = expTaylor_A428(-(x * x));
            buf[clutIdx_A428(i)] = color | ((int)(clampf_A428(e, 0.0f, 1.0f) * 128.0f) << 24);
        }
        break;
    }
    for (int i = zn; i < 0x100; i++) {
        a = 0x80;
        buf[clutIdx_A428(i)] = color | (a << 24);
    }
    func_0038F598(dma, 0x400, 4);
}
