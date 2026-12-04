#include "minmax.h"   /* host: MinOf / MaxOf for g++'s <? / >? */
struct sWakeCfgE02B8 {
    char pad0[0x64];            // 0x00
    int i64;                    // 0x64
    char pad68[0x8];            // 0x68
    float f70;                  // 0x70
    float f74;                  // 0x74
    int i78;                    // 0x78
    float f7C;                  // 0x7C
    float f80;                  // 0x80
};

struct sWakeRecE02B8 {
    char pad0[0xD8];            // 0x00
    float fD8;                  // 0xD8
    float fDC;                  // 0xDC
    float fE0;                  // 0xE0
    float fE4;                  // 0xE4
};

struct sWakeElemE02B8 {
    t4Vector pts[5];            // 0x00
    char pad50[0x20];           // 0x50
};

// The board wake strip owned by the rider handler (same layout as the self of func_002DD0B8).
struct sWakeStripE02B8 {
    char pad0[0x4];             // 0x00
    int count;                  // 0x04
    int head;                   // 0x08
    sWakeElemE02B8* elems;      // 0x0C
    char pad10[0xA4];           // 0x10
    int n;                      // 0xB4
};

struct sWakeFxE02B8 {
    cRider* rider;              // 0x00 the PS2 virtual-base pointer; the host reads it through wakeRiderE02B8
    char pad4[0x24];            // 0x04
    char* em;                   // 0x28
    sWakeRecE02B8* recs;        // 0x2C
    t4Vector v30;               // 0x30
    t4Vector v40;               // 0x40
    t4Vector v50;               // 0x50
    char pad60[0x30];           // 0x60
    t4Vector col;               // 0x90
    t4Vector pos;               // 0xA0
    int iB0;                    // 0xB0
    float fB4;                  // 0xB4
    float fB8;                  // 0xB8
    float fBC;                  // 0xBC
    t4Vector dir;               // 0xC0
    sWakeCfgE02B8* cfg;         // 0xD0
    int iD4;                    // 0xD4
    char padD8[0x8];            // 0xD8
    float fE0;                  // 0xE0
    char padE4[0xC];            // 0xE4
    t4Vector vF0;               // 0xF0
    t4Vector v100;              // 0x100
    char pad110[0x4];           // 0x110
    int i114;                   // 0x114
};

// A t4Vector built from four components (constructed in place).
struct sWakeV4E02B8 : t4Vector {
    sWakeV4E02B8(float ax, float ay, float az, float aw)
    {
        x = ax;
        y = ay;
        z = az;
        w = aw;
    }
};

// A random spray vector: x, y in [lo, hi), z in [0, hi), w given.
struct sWakeRndE02B8 : t4Vector {
    sWakeRndE02B8(float lo, float hi, float aw);
};

struct sWakeVtE02B8 {
    short delta;
    short index;
    t4Vector* (*fn)(void*);
};

extern int D_004A3AFC;
extern t4Vector D_004FF120_E02B8 __asm__("t4vect_Zero");
extern "C" void func_003717C0(void* em, void* pos, void* d, void* vel, int alive, float dt) __asm__("cDynamicColourEmitter_update");
extern "C" void func_002DE398_E02B8(void* self, t4Vector* out) __asm__("cDynamicSprayFX_scatterEmitPosition");

// PORT: the seed is reinterpreted as a float in [1,2) through memory (type pun).
static inline float wakeRandE02B8()
{
    D_004A3AFC = ((D_004A3AFC * 0x18FCD + 0xE9507C) & 0x7FFFFF) | 0x3F800000;
    return *(float*)&D_004A3AFC - 1.0f;
}

static inline float wakeRangeE02B8(float lo, float hi)
{
    return lo + (hi - lo) * wakeRandE02B8();
}

// PORT: PS2-only inline asm (float absolute value).
static inline float wakeAbsE02B8(float x)
{
    float r;
    r = AbsF(x);
    return r;
}

// PORT: PS2-only VU0 inline asm (vector * scalar).
static inline t4Vector wakeScaleE02B8(const t4Vector& v, float s)
{
    t4Vector r;
    int t;
    r = Vec4Scale(v, s);
    return r;
}

// PORT: PS2-only VU0 inline asm (v *= s).
static inline void wakeScaleEqE02B8(t4Vector& v, float s)
{
    int t;
    Vec4ScaleInPlace(v, s);
}

// PORT: PS2-only VU0 inline asm (a + b).
static inline t4Vector wakeAddE02B8(const t4Vector& a, const t4Vector& b)
{
    t4Vector r;
    r = Vec4Add(a, b);
    return r;
}

// PORT: PS2-only VU0 inline asm (a += b).
static inline void wakeAddEqE02B8(t4Vector& a, const t4Vector& b)
{
    Vec4AddInPlaceSplit(a, b);
}

// PORT: PS2-only VU0 inline asm (cross product, w = 0).
static inline t4Vector wakeCrossE02B8(const t4Vector& a, const t4Vector& b)
{
    t4Vector r;
    r = Vec3Cross(a, b);
    return r;
}

// PORT: PS2-only VU0 inline asm (4-component vector length).
static inline float wakeLenE02B8(const t4Vector& v)
{
    float r;
    int t;
    r = Vec4Length(v);
    return r;
}

// PORT: PS2-only VU0 inline asm (4-component dot product).
static inline float wakeDotE02B8(const t4Vector& a, const t4Vector& b)
{
    float r;
    int t;
    r = Vec4Dot(a, b);
    return r;
}

// PORT: g++ minimum operator (<?).
static inline float wakeClampE02B8(float v, float lo, float hi)
{
    float r;
    if (v >= lo) {
        r = MinOf(v, hi);
    } else {
        r = lo;
    }
    return r;
}

static inline float wakeFracE02B8(float v, float range)
{
    return v / range;
}

static inline float wakeMinE02B8(float a, float b)
{
    return a <= b ? a : b;
}

inline sWakeRndE02B8::sWakeRndE02B8(float lo, float hi, float aw)
{
    x = wakeRangeE02B8(lo, hi);
    y = wakeRangeE02B8(lo, hi);
    z = wakeRandE02B8() * hi;
    w = aw;
}

// Host (round S0b): self is the rider handler's cDynamicSprayFX part. Its word 0 is g++ 2.95's virtual-base pointer
// on the PS2 and the vptr on the host, so the rider is the virtual-base conversion, its velocity the real cBeing
// virtual (slot 2; the draft called it through the retail vptr at rider + 0x6C0), and the wake strip the handler's
// cBoardWakeFX part (retail handler + 0x3B0).
static inline cRider* wakeRiderE02B8(sWakeFxE02B8* self)
{
    return &static_cast<cRider&>(*(cDynamicSprayFX*)self);
}

// mEmitters[k]: the host's cDynamicColourEmitter is 0x220 bytes (its vptr moved to 0 and the 16-byte members after
// it), so the draft's retail stride 0x210 is wrong there.
static inline void* wakeEmitterE02B8(sWakeFxE02B8* self, int k)
{
    return &((cDynamicColourEmitter*)self->em)[k];
}

static inline t4Vector* wakeVelE02B8(sWakeFxE02B8* self)
{
    return wakeRiderE02B8(self)->getVelocity();
}

extern "C" void func_002E02B8(sWakeFxE02B8* self)
{
    int ids[2] = { 2, 1 };
    float rates[2] = { self->cfg->f70, self->cfg->f74 };
    int i;
    if (55.55555725097656f < self->fE0 && self->i114 == 0) {
        for (i = 0; i < 2; i++) {
            float one = 1.0f;
            int id = ids[i];
            t4Vector pos = self->vF0;
            if (self->iD4 == 2) {
                wakeAddEqE02B8(pos, sWakeV4E02B8(wakeRangeE02B8(-55.0f, 55.0f), wakeRangeE02B8(-55.0f, 55.0f), 0.0f, 0.0f));
            }
            float a;
            float t = wakeFracE02B8(self->fB8, 2.5199999809265137f);
            if (t <= one) {
                a = t;
            } else {
                a = 1.0f;
            }
            a = a * a;
            if (self->cfg->i64 == 0) {
                a *= 0.4000000059604645f;
            }
            float b;
            t = wakeFracE02B8(self->fE0, 833.3333740234375f);
            if (t <= one) {
                b = t;
            } else {
                b = 1.0f;
            }
            a *= b;
            t4Vector vel = wakeAddE02B8(wakeScaleE02B8(self->v100, 1200.0f),
                sWakeRndE02B8(-500.0f, 500.0f, one));
            wakeScaleEqE02B8(vel, a);
            wakeAddEqE02B8(vel, wakeScaleE02B8(wakeRiderE02B8(self)->mVelocity, 0.75f));
            func_003717C0(wakeEmitterE02B8(self, id), &pos, &vel, &self->col, 1, 0.01666666753590107f);
        }
    } else {
        int moving = 0;
        if (0.009999999776482582f < self->cfg->f70 || 0.009999999776482582f < self->cfg->f74) {
            moving = 1;
        }
        if (self->iB0 != 0 && moving) {
            float x = wakeAbsE02B8(wakeDotE02B8(wakeRiderE02B8(self)->mGroundSide, self->dir)) * 1.5f;
            float d = x < 1.0f ? x : 1.0f;
            float k = wakeClampE02B8((wakeAbsE02B8(self->fB4) - -0.20000000298023224f) * 0.800000011920929f + d, 0.0f, 1.0f);
            float e = (wakeAbsE02B8(wakeRiderE02B8(self)->mSlewed[3].cur) - 0.20000000298023224f) * 3.0f;
            float f = wakeAbsE02B8(wakeRiderE02B8(self)->mSlewed[11].cur) - 0.4000000059604645f;
            float m = e <= f ? f : e;
            float g;
            if (m < k) {
                g = k * wakeClampE02B8((self->fB8 - 555.5555419921875f) / 1944.4444580078125f, 0.0f, 1.2000000476837158f);
            } else {
                g = m * wakeClampE02B8((self->fB8 - 416.66668701171875f) / 833.3333740234375f, 0.0f, 1.2000000476837158f);
            }
            t4Vector vel = D_004FF120_E02B8;
            t4Vector right = wakeCrossE02B8(self->v50, wakeRiderE02B8(self)->mGroundNormal);
            if (self->fB4 < 0.0f) {
                right = wakeScaleE02B8(right, -1.0f);
            }
            for (i = 0; i < 2; i++) {
                float one = 1.0f;
                t4Vector pos = self->pos;
                int alive = 0;
                func_002DE398_E02B8(self, &pos);
                int id = ids[i];
                if (wakeRandE02B8() < g * rates[i]) {
                    alive = 1;
                }
                if (m < k) {
                    cBoardWakeFX* wake = wakeRiderE02B8(self)->mRiderHandler;
                    sWakeStripE02B8* strip = (sWakeStripE02B8*)wake;
                    if (self->cfg->i78 != 0 && strip->count > 0) {
                        t4Vector tip = strip->elems[strip->head].pts[strip->n - 1];
                        float len = wakeLenE02B8(tip);
                        float s = wakeRangeE02B8(self->cfg->f7C, self->cfg->f80);
                        float u = wakeRangeE02B8(-0.30000001192092896f, 0.5f);
                        vel = wakeAddE02B8(wakeScaleE02B8(tip, s), wakeScaleE02B8(wakeScaleE02B8(wakeScaleE02B8(right, len), s), u));
                        wakeAddEqE02B8(vel, wakeAddE02B8(wakeScaleE02B8(self->v50, wakeRangeE02B8(0.05000000074505806f, -0.05f) * len),
                                                         wakeScaleE02B8(wakeRiderE02B8(self)->mGroundNormal, wakeLenE02B8(tip) * 0.8399999737739563f)));
                    } else {
                        t4Vector* v = wakeVelE02B8(self);
                        vel = wakeAddE02B8(
                            wakeAddE02B8(wakeAddE02B8(wakeScaleE02B8(*v, self->recs[ids[i]].fD8), wakeScaleE02B8(wakeRiderE02B8(self)->mGroundNormal, self->recs[ids[i]].fDC)),
                                         wakeScaleE02B8(wakeScaleE02B8(wakeRiderE02B8(self)->mGroundNormal, self->recs[ids[i]].fE0), self->fBC)),
                            wakeScaleE02B8(wakeScaleE02B8(wakeScaleE02B8(right, wakeAbsE02B8(self->fB4)), self->recs[ids[i]].fE4), self->fBC));
                    }
                } else {
                    float t = self->fB8 / 1250.0f;
                    t4Vector rnd;
                    rnd.w = 1.0f;
                    rnd.x = wakeRangeE02B8(-200.0f, 200.0f);
                    rnd.y = wakeRangeE02B8(-200.0f, 200.0f);
                    rnd.z = wakeRandE02B8() * 200.0f;
                    float w;
                    if (t <= one) {
                        w = t;
                    } else {
                        w = 1.0f;
                    }
                    t4Vector* v = wakeVelE02B8(self);
                    vel = wakeAddE02B8(wakeAddE02B8(wakeScaleE02B8(*v, 0.800000011920929f), wakeScaleE02B8(wakeScaleE02B8(wakeRiderE02B8(self)->mGroundNormal, 1100.0f), w)),
                                       wakeScaleE02B8(rnd, w));
                }
                func_003717C0(wakeEmitterE02B8(self, id), &pos, &vel, &self->col, alive, 0.01666666753590107f);
            }
        } else {
            for (i = 0; i < 2; i++) {
                func_003717C0(wakeEmitterE02B8(self, ids[i]), &self->pos, &D_004FF120_E02B8, 0, 0, 0.01666666753590107f);
            }
        }
    }
}
