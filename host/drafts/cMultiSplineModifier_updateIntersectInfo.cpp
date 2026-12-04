struct sSmVec4_B200 {
    float x, y, z, w;
} __attribute__((aligned(16)));

struct sSmMat_B200 {
    sSmVec4_B200 r[4];
};

struct sSmBody_B200 {
    sSmVec4_B200 pos;       // 0x00
    sSmVec4_B200 f10;       // 0x10
    sSmVec4_B200 vel;       // 0x20
    sSmVec4_B200 rot;       // 0x30
};

struct sSmElem_B200 {
    sSmVec4_B200 origin;    // 0x00
    sSmVec4_B200 dir;       // 0x10
    float f20;              // 0x20
    float f24;              // 0x24
    float f28;              // 0x28
    float f2C;              // 0x2C
    char pad_0x30[0x20];
    float f50;              // 0x50
    float f54;              // 0x54
    char pad_0x58[0x8];
};

struct cMultiSpline_B200 {
    void* vtable;           // 0x0
    int count;              // 0x4
    char pad_0x8[0xC];
    float speed;            // 0x14
    char pad_0x18[0x24];
    sSmElem_B200* elems;    // 0x3C
    char* model;            // 0x40
    char** insts;           // 0x44
};

struct sSmBody2_B200 {
    sSmVec4_B200 pos;       // 0x00
    sSmVec4_B200 f10;       // 0x10
    sSmVec4_B200 vel;       // 0x20
    sSmVec4_B200 rot;       // 0x30
    char pad_0x40[0x10];
    char* id;               // 0x50
};

// PORT: PS2 abs.s asm helper; use fabsf on PC.
static inline float Abs_B200(float x)
{
    float r;
    r = AbsF(x);
    return r;
}

// PORT: PS2 sqrt.s asm helper; use sqrtf on PC.
static inline float Sqrt_B200(float x)
{
    float r;
    r = SqrtF(x);
    return r;
}

// PORT: PS2-only VU0 inline asm (normalize).
static inline sSmVec4_B200 vu0Normalize_B200(const sSmVec4_B200& v)
{
    sSmVec4_B200 r;
    *(t4Vector*)&r = Vec4Normalize(*(const t4Vector*)&v);
    return r;
}

// PORT: PS2-only VU0 inline asm (vector * scalar).
static inline sSmVec4_B200 vu0Scale_B200(const sSmVec4_B200& v, float s)
{
    sSmVec4_B200 r;
    int t;
    *(t4Vector*)&r = Vec4Scale(*(const t4Vector*)&v, s);
    return r;
}

// PORT: PS2-only VU0 inline asm (4x4 matrix * vector).
static inline sSmVec4_B200 vu0MulMat_B200(const sSmMat_B200* m, const sSmVec4_B200& v)
{
    sSmVec4_B200 r;
    *(t4Vector*)&r = Mat4MulVec((const t4Matrix*)m, *(const t4Vector*)&v);
    return r;
}

// PORT: PS2-only VU0 inline asm (a - b).
static inline sSmVec4_B200 vu0Sub_B200(const sSmVec4_B200& a, const sSmVec4_B200& b)
{
    sSmVec4_B200 r;
    *(t4Vector*)&r = Vec4Sub(*(const t4Vector*)&a, *(const t4Vector*)&b);
    return r;
}

// PORT: PS2-only VU0 inline asm (a + b).
static inline sSmVec4_B200 vu0Add_B200(const sSmVec4_B200& a, const sSmVec4_B200& b)
{
    sSmVec4_B200 r;
    *(t4Vector*)&r = Vec4Add(*(const t4Vector*)&a, *(const t4Vector*)&b);
    return r;
}

// PORT: PS2-only VU0 inline asm (cross product, w = 0).
static inline sSmVec4_B200 vu0Cross_B200(const sSmVec4_B200& a, const sSmVec4_B200& b)
{
    sSmVec4_B200 r;
    *(t4Vector*)&r = Vec3Cross(*(const t4Vector*)&a, *(const t4Vector*)&b);
    return r;
}

// PORT: PS2-only VU0 inline asm (a += b).
static inline void vu0AddTo_B200(sSmVec4_B200& a, const sSmVec4_B200& b)
{
    Vec4AddInPlace(*(t4Vector*)&a, *(const t4Vector*)&b);
}

extern "C" void cMultiSplineModifier_updateIntersectInfo(cMultiSpline_B200* self, sSmBody2_B200* body)
{
    char* sub = (char*)self + 4;
    int i;
    for (i = 0; i < self->count; i++) {
        if (self->insts[i] == body->id) {
            break;
        }
    }
    if (i < self->count) {
        sSmElem_B200* e = &self->elems[i];
        float a = 0.0f;
        float b = a;
        float t = e->dir.x;
        if (9.999999747378752e-06f < Abs_B200(t)) {
            float c4 = e->f24;
            float c0 = e->f20;
            float d0 = e->f50;
            float sum = d0 + e->f54;
            b = -d0 / sum;
            b *= c4 / t - e->dir.y * c0 / d0;
            a = (1.0f / Sqrt_B200(sum)) * (e->f28 - e->dir.z * (c0 + c4) / sum);
        }
        sSmVec4_B200 vel = vu0Scale_B200(vu0Normalize_B200(e->dir), *(float*)(sub + 0x10));
        sSmVec4_B200 w;
        w.x = 0.0f;
        w.z = b * self->speed;
        w.y = a * self->speed;
        w.w = 0.0f;
        w = vu0MulMat_B200((sSmMat_B200*)(self->insts[i] + 0x10), w);
        sSmVec4_B200 d = vu0Sub_B200(body->pos, e->origin);
        vu0AddTo_B200(body->vel, vu0Add_B200(vel, vu0Cross_B200(d, w)));
        vu0AddTo_B200(body->rot, w);
    }
}
