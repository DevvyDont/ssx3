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

// PORT: PS2-only VU0 inline asm (dst += b).
static inline void vu0AddD908(sRmVec4& dst, const sRmVec4& b)
{
    Vec4AddInPlaceSplitNoClobber(*(t4Vector*)&dst, *(const t4Vector*)&b);
}

// PORT: PS2-only VU0 inline asm (cross product, w = 0).
static inline sRmVec4 vu0CrossD908(const sRmVec4& a, const sRmVec4& b)
{
    sRmVec4 r;
    *(t4Vector*)&r = Vec3CrossNoClobber(*(const t4Vector*)&a, *(const t4Vector*)&b);
    return r;
}

static inline sRmVec4 mulD908(sRmBody* b)
{
    sRmVec4 d;
    d.x = b->rot.m[0][0] * b->pos.x + b->rot.m[1][0] * b->pos.y + b->rot.m[2][0] * b->pos.z;
    d.y = b->rot.m[0][1] * b->pos.x + b->rot.m[1][1] * b->pos.y + b->rot.m[2][1] * b->pos.z;
    d.z = b->rot.m[0][2] * b->pos.x + b->rot.m[1][2] * b->pos.y + b->rot.m[2][2] * b->pos.z;
    d.w = b->pos.w;
    return d;
}

// The unit now declares func_0035D908 with cRollerModifier / t4Vector types; defined here under an alias bound to it.
extern "C" void func_0035D908_raw(sRmBody* self, const sRmVec4* r, const sRmVec4* f) __asm__("func_0035D908");
extern "C" void func_0035D908_raw(sRmBody* self, const sRmVec4* r, const sRmVec4* f)
{
    vu0AddD908(self->dir, *f);
    vu0AddD908(self->pos, vu0CrossD908(*r, *f));
    self->outDir = vu0ScaleRM(self->dir, self->scale);
    self->outPos = mulD908(self);
}
