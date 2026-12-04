// Host: cRollerModifier_update's and func_0035D908's drafts copy the same views and are spliced into the same
// unit, so the copy that comes second skips them.
#ifndef RM_VIEWS_DRAFT
#define RM_VIEWS_DRAFT
// The unit's views when this draft was scored (retired there onto t4Vector / cRigidBody since), copied as they
// were; vu0ScaleRM is an overload of the unit's t4Vector one.
struct sRmVec4 {
    float x, y, z, w;
} __attribute__((aligned(16)));

struct sRmMat33 {
    float m[3][3];
};

// PORT: PS2-only VU0 inline asm (vector times scalar).
static inline sRmVec4 vu0ScaleRM(const sRmVec4& v, float s)
{
    sRmVec4 r;
    int t;
    *(t4Vector*)&r = Vec4ScaleNoClobber(*(const t4Vector*)&v, s);
    return r;
}

struct sRmBody {
    char pad_0x00[0x20];
    sRmVec4 dir;        // 0x20
    sRmVec4 pos;        // 0x30
    float scale;        // 0x40
    char pad_0x44[0xC];
    sRmMat33 rot;       // 0x50
    char pad_0x74[0xC];
    sRmVec4 outDir;     // 0x80
    sRmVec4 outPos;     // 0x90
};

#endif /* RM_VIEWS_DRAFT */

struct sRmXform {
    sRmVec4 pos;    // 0x00
    sRmVec4 quat;   // 0x10
};
// Defined in the unit when this draft was scored (now cRollerModifier_getBodyPose).
extern "C" sRmXform func_0035E770(void* self) __asm__("cRollerModifier_getBodyPose");
extern "C" void func_0035E248(void* self) __asm__("cRollerModifier_updateMOI");
extern "C" void func_0035D288(sRmBody* self) __asm__("cRigidBody_updateImplicit");
// The unit's helpers on those views as they were (they take t4Vector now); overloads.
// PORT: PS2-only VU0 inline asm (dot product).
static inline float DotD4A0(const sRmVec4& a, const sRmVec4& b)
{
    float r;
    int t;
    r = Vec4Dot(*(const t4Vector*)&a, *(const t4Vector*)&b);
    return r;
}

// PORT: PS2-only VU0 inline asm (unit quaternion + position -> 4x4 matrix).
static inline void QuatPosToMtx_DA70(void* m, const sRmVec4& q, const sRmVec4& p)
{
    QuatPosToMat4Volatile(m, *(const t4Vector*)&q, *(const t4Vector*)&p);
}

// PORT: PS2-only VU0 inline asm (vector times scalar).
static inline sRmVec4 ScaleD4A0(const sRmVec4& v, float s)
{
    sRmVec4 r;
    int t;
    *(t4Vector*)&r = Vec4Scale(*(const t4Vector*)&v, s);
    return r;
}

// PORT: PS2-only VU0 inline asm (a - b).
static inline sRmVec4 SubD4A0(const sRmVec4& a, const sRmVec4& b)
{
    sRmVec4 r;
    *(t4Vector*)&r = Vec4Sub(*(const t4Vector*)&a, *(const t4Vector*)&b);
    return r;
}



extern "C" void func_0035ED90(sRmBody* self, const sRmVec4* b) __asm__("cRollerModifier_translateMe");
extern void func_0035D340_E850(sRmBody* b, const sRmVec4* force, const sRmVec4* torque, float dt) __asm__("cRigidBody_stepMotion");
extern "C" void func_0032C648(void* p, void* m, float s) __asm__("SphereTree_TransformAbs");
extern void cRollerModifier_collide_s(void* self) __asm__("cRollerModifier_collide");

struct sV4_E850 : sRmVec4 {
    sV4_E850(float ax, float ay, float az, float aw) { x = ax; y = ay; z = az; w = aw; }
};

// The rail piece; its rigid body (sRmBody) starts at 0x30.
struct sRmPiece_E850 {
    char pad_0x0[0x4];
    float energy;       // 0x04
    char pad_0x8[0x18];
    float timer;        // 0x20
    char pad_0x24[0x4];
    float wobble;       // 0x28
    char pad_0x2C[0x4];
    sRmBody body;       // 0x30
    char pad_0xD0[0x10];
    char physObj[0x160]; // 0xE0
    char mtx[0x40];     // 0x240
};

// body.rot * body.pos (the angular velocity from the angular momentum).
static inline sRmVec4 xform_E850(sRmPiece_E850* p)
{
    sRmVec4 r;
    float x = p->body.pos.x;
    float y = p->body.pos.y;
    float z = p->body.pos.z;
    r.x = p->body.rot.m[0][0] * x + p->body.rot.m[1][0] * y + p->body.rot.m[2][0] * z;
    r.y = p->body.rot.m[0][1] * x + p->body.rot.m[1][1] * y + p->body.rot.m[2][1] * z;
    r.z = p->body.rot.m[0][2] * x + p->body.rot.m[1][2] * y + p->body.rot.m[2][2] * z;
    r.w = p->body.pos.w;
    return r;
}

static inline float Clamp_E850(float x, float lo, float hi)
{
    if (x >= lo) {
        return MinOf(x, hi);  // host: minmax.h (g++ 2.95 expands it to `x <? hi`, min.s)
    }
    return lo;
}

// Set the linear momentum and the velocity it implies.
static inline void SetMomentum_E850(sRmPiece_E850* p, const sRmVec4& P)
{
    p->body.dir = P;
    p->body.outDir = vu0ScaleRM(P, p->body.scale);
}

// Set the angular momentum and the angular velocity it implies.
static inline void SetAngMomentum_E850(sRmPiece_E850* p, const sRmVec4& L)
{
    p->body.pos = L;
    p->body.outPos = xform_E850(p);
}

// Host: the draft called it as func_0035E770_out(&x, self), its hidden return-slot pointer passed explicitly. On
// i386 a callee returning a struct pops that pointer (ret $4) and a void callee does not, so both calls use the
// by-value declaration above (the same call on the PS2).

// Per-frame update of a falling rail piece.
extern "C" void cRollerModifier_update(sRmPiece_E850* self)
{
    self->timer += 0.01666666753590107f;
    if (self->timer >= 11.0f) {
        if (self->timer >= 16.0f) {
            sRmVec4 drop;
            drop.x = 0.0f;
            drop.y = 0.0f;
            drop.z = -10.0f;
            drop.w = 0.0f;
            func_0035ED90((sRmBody*)self, &drop);
            sRmXform x = func_0035E770(self);
            QuatPosToMtx_DA70(self->mtx, x.quat, x.pos);
            func_0032C648(self->physObj, self->mtx, 1.0f);
        }
        return;
    }
    float m = self->body.scale;
    float e = DotD4A0(self->body.outDir, self->body.dir) + DotD4A0(self->body.outPos, self->body.pos);
    float im;
    if (m != 0.0f) {
        im = 1.0f / m;
    } else {
        im = -1.0f;
    }
    self->energy = self->energy * 0.949999988079071f + e * 0.05000000074505806f / im;
    if (self->energy < 10000.0f || self->timer >= 10.0f) {
        self->timer = 11.0f;
        SetMomentum_E850(self, sV4_E850(0.0f, 0.0f, 0.0f, 0.0f));
        SetAngMomentum_E850(self, sV4_E850(0.0f, 0.0f, 0.0f, 0.0f));
        return;
    }
    float zero = 0.0f;
    float one = 1.0f;
    self->wobble *= 0.8333333134651184f;
    float c = Clamp_E850(self->wobble * 10.0f, zero, 2.0f);
    float k = c * (self->timer * 2.0f + one);
    sRmVec4 force = SubD4A0(sV4_E850(zero, zero, -980.0f / self->body.scale, zero), ScaleD4A0(self->body.dir, k));
    sRmVec4 torque = SubD4A0(sV4_E850(zero, zero, zero, zero), ScaleD4A0(self->body.pos, k));
    func_0035D340_E850(&self->body, &force, &torque, 0.01666666753590107f);
    func_0035E248(self);
    func_0035D288(&self->body);
    sRmXform x = func_0035E770(self);
    QuatPosToMtx_DA70(self->mtx, x.quat, x.pos);
    func_0032C648(self->physObj, self->mtx, one);
    cRollerModifier_collide_s(self);
    x = func_0035E770(self);
    QuatPosToMtx_DA70(self->mtx, x.quat, x.pos);
}
