#include "minmax.h"   /* host: MinOf / MaxOf for g++'s <? / >? */
// The unit's vector view when this draft was scored (retired there since).
struct sVec4_64D8 {
    float x, y, z, w;
    sVec4_64D8() {}
    sVec4_64D8(float ax, float ay, float az, float aw) : x(ax), y(ay), z(az), w(aw) {}
} __attribute__((aligned(16)));

// The unit's helpers on that view (they take t4Vector now; isBad_64D8 is unchanged); overloads, copied as they were.
// PORT: PS2-only VU0 inline asm (4-component vector length).
static inline float vLen_64D8(const sVec4_64D8& v)
{
    float r;
    int t;
    r = Vec4Length(*(const t4Vector*)&v);
    return r;
}

// PORT: PS2-only VU0 inline asm (normalize via rsqrt).
static inline sVec4_64D8 vNorm_64D8(const sVec4_64D8& v)
{
    sVec4_64D8 r;
    *(t4Vector*)&r = Vec4Normalize(*(const t4Vector*)&v);
    return r;
}

// PORT: PS2-only VU0 inline asm (vector times scalar).
static inline sVec4_64D8 vScale_64D8(const sVec4_64D8& v, float s)
{
    sVec4_64D8 r;
    int t;
    *(t4Vector*)&r = Vec4ScaleNoClobber(*(const t4Vector*)&v, s);
    return r;
}

// The unit defined it under this name when the draft was scored (now tAvalancheNode::fixVelocity).
extern "C" void func_002D64D8(void* self, sVec4_64D8* velocity) __asm__("tAvalancheNode_fixVelocity");

// PORT: operator_new really takes (size, tag, flags, d); bound by asm label
void* operator_new_tag(unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");
int BXrand();
extern "C" void func_00416210(void* dst, int c, int n) __asm__("memset");
// PORT: the unit defines func_002D9738 later with its own struct types; bound by asm label.
extern "C" void func_002D9738_66A0(void* self, int step, void* node) __asm__("tAvalanche_addGroundCollision");
extern "C" void* func_0032FB48(void* sphere, sVec4_64D8* centre, int flag, float r) __asm__("cWorldSphere_cWorldSphere");
extern "C" float func_003378C0(void* tree, void* sphere, void* hit, int a3) __asm__("cBXNash_staticObjectIntersect1");
extern "C" float func_00336850(void* tree, void* sphere, void* hit, int a3) __asm__("cBXNash_terrainIntersect1");
extern "C" int func_00350698(void* obj) __asm__("hasAnimationChannels");
// Host: in the definition's order (static cRenderStateMan::calculatePatchColour(patch, pu, pv, base, lightmap)); the
// PS2 passes the floats in their own registers, so the order only matters on i386.
extern "C" void func_002EDB20(void* tri, float u, float v, void* col, void* out)
    __asm__("cRenderStateMan_calculatePatchColour");
extern "C" void func_002D55C0(void* key, float a, float b, float c) __asm__("tAvalanchePackedFrameData_setColour");
extern "C" void func_002D5598(void* key, float x, float y, float z) __asm__("tAvalanchePackedFrameData_setPositionOffset");
extern "C" void func_002D5658(void* key, float x, float y, float z, float w) __asm__("tAvalanchePackedFrameData_setRotation");
extern "C" void func_00418EF8(void* base, int n, int size, int (*cmp)(const void*, const void*)) __asm__("qsort");
extern "C" int func_002D5718(const void* a, const void* b) __asm__("compareAvalancheCollisions");
extern "C" int func_002D5750(const void* a, const void* b) __asm__("compareAvalancheGroundCollisions");
extern char D_00487538[];
extern char* SSXApp_raw __asm__("SSXApp");
extern float cAvalanche_m_MinImpactVelocity;
extern float cAvalanche_m_RotationalVelocityScale;
extern float cAvalanche_m_RandomBounceChance;
extern float cAvalanche_m_RandomBounceVelocityScaleXY;
extern float cAvalanche_m_RandomBounceVelocityScaleZ;
extern float cAvalanche_m_RandomBounceVelocityScale;
extern float cAvalanche_m_Gravity;
extern float cAvalanche_m_VelocityDamping;
extern float cAvalanche_m_NormalVelocityScale;
extern float cAvalanche_m_ForwardVelocityScale;
extern float cAvalanche_m_NormalToForwardScale;
extern float cAvalanche_m_PatchColourScale;
extern int D_004A3AC8;
extern int D_004A3ACC;
extern char** cWorld_m_pTheWorld;
extern sVec4_64D8 D_004FF120_66A0 __asm__("t4vect_Zero");
extern sVec4_64D8 D_004FF140_66A0 __asm__("t4vect_XAxis");

struct sCol_66A0 {
    float x, y, z, w;
};

struct sHit_66A0 {
    sVec4_64D8 pos;             // 0x00
    sVec4_64D8 normal;          // 0x10
    char pad20[0x4C - 0x20];
    int id;                     // 0x4C
    char* obj;                  // 0x50
    char* tri;                  // 0x54
    char pad58[0x6C - 0x58];
    float u;                    // 0x6C
    float v;                    // 0x70
    char pad74[0x80 - 0x74];
} __attribute__((aligned(16)));

struct sSphere_66A0 {
    char pad[0xA0];
} __attribute__((aligned(16)));

struct sAvNode_66A0 {
    char pad0[0xE0];
    sVec4_64D8 pos;             // 0xE0
    unsigned short type;        // 0xF0
    char padF2;
    unsigned char built;        // 0xF3
    char padF4[4];
    char* src;                  // 0xF8
    signed char* keys;          // 0xFC
    float duration;             // 0x100
    char pad104[4];
    float fadeTime;             // 0x108
    char pad10C[4];
    float radius;               // 0x110
};

struct sAvHitRec_66A0 {
    float time;
    char* obj;
};

struct sAvSelf_66A0 {
    char pad0[0xC];
    unsigned short nHits;       // 0x0C
    unsigned short nTris;       // 0x0E
    sAvHitRec_66A0 hits[32];    // 0x10
    struct { short a; short b; } tris[64]; // 0x110
};

// PORT: PS2-only VU0 inline asm (4-component dot product).
static inline float vDot_66A0(const sVec4_64D8& a, const sVec4_64D8& b)
{
    float r;
    int t;
    r = Vec4Dot(*(const t4Vector*)&a, *(const t4Vector*)&b);
    return r;
}

// PORT: PS2-only VU0 inline asm (vector add).
static inline sVec4_64D8 vAdd_66A0(const sVec4_64D8& a, const sVec4_64D8& b)
{
    sVec4_64D8 r;
    *(t4Vector*)&r = Vec4Add(*(const t4Vector*)&a, *(const t4Vector*)&b);
    return r;
}

// PORT: PS2-only VU0 inline asm (in-place vector add).
static inline void vAddEq_66A0(sVec4_64D8& a, const sVec4_64D8& b)
{
    Vec4AddInPlaceNoReorder(*(t4Vector*)&a, *(const t4Vector*)&b);
}

// PORT: PS2-only VU0 inline asm (in-place vector subtract).
static inline void vSubEq_66A0(sVec4_64D8& a, const sVec4_64D8& b)
{
    Vec4SubInPlaceSplitNoReorder(*(t4Vector*)&a, *(const t4Vector*)&b);
}

// PORT: PS2-only VU0 inline asm (in-place vector times scalar).
static inline void vScaleEq_66A0(sVec4_64D8& v, float s)
{
    int t;
    Vec4ScaleInPlace(*(t4Vector*)&v, s);
}

// PORT: PS2-only VU0 inline asm (cross product, w = 0).
static inline sVec4_64D8 vCross_66A0(const sVec4_64D8& a, const sVec4_64D8& b)
{
    sVec4_64D8 r;
    *(t4Vector*)&r = Vec3Cross(*(const t4Vector*)&a, *(const t4Vector*)&b);
    return r;
}

// PORT: PS2 FPU sqrt.s / abs.s via inline asm.
static inline float sqrt_66A0(float x)
{
    float r;
    r = SqrtF(x);
    return r;
}

static inline float absf_66A0(float x)
{
    float r;
    r = AbsF(x);
    return r;
}

static inline float rand01_66A0()
{
    union { int i; float f; } u;
    u.i = (BXrand() & 0x7FFFFF) | 0x3F800000;
    return u.f - 1.0f;
}

// On Tour: frand(float lo, float hi)
static inline float frand_66A0(float lo, float hi)
{
    return lo + (hi - lo) * rand01_66A0();
}

// On Tour: t4Vector::t4Vector(float, float, float, float)
static inline void set4_66A0(sVec4_64D8& v, float x, float y, float z, float w)
{
    v.x = x;
    v.y = y;
    v.z = z;
    v.w = w;
}

// On Tour: t4Vector(float, float, float, float) as a temporary
static inline sVec4_64D8 mk4_66A0(float x, float y, float z, float w)
{
    sVec4_64D8 v;
    v.x = x;
    v.y = y;
    v.z = z;
    v.w = w;
    return v;
}

static inline int isSnow_66A0(char* tri)
{
    char* mat = *cWorld_m_pTheWorld;
    int m = *(short*)(tri + 0x156);
    if (m < 0) {
        return 0;
    }
    int snow = *(int*)(mat + *(unsigned char*)(tri + 0x155) * 8 + 0x24) == 6;
    if (!snow) {
        return 0;
    }
    return *(int*)(mat + m * 0x18 + 0x3F0) == 3;
}

static inline int isBadV_66A0(const sVec4_64D8& v)
{
    return isBad_64D8(&v.x) || isBad_64D8(&v.y) || isBad_64D8(&v.z) || isBad_64D8(&v.w);
}

extern "C" void tAvalancheNode_calculate(void* vnode, void* vself)
{
    sAvNode_66A0* node = (sAvNode_66A0*)vnode;
    sAvSelf_66A0* self = (sAvSelf_66A0*)vself;
    sVec4_64D8 rot;
    sVec4_64D8 dir;
    sVec4_64D8 vel;
    sVec4_64D8 pos;
    sCol_66A0 prevCol;
    sVec4_64D8 grav;
    sVec4_64D8 tan;
    sVec4_64D8 start;
    sCol_66A0 col;
    sCol_66A0 colOut;
    sHit_66A0 hit;
    void* tree = *(void**)(*(char**)(SSXApp_raw + 0x84) + 0x20);
    int n = (int)node->duration;
    rot = *(sVec4_64D8*)(node->src + 0x40);
    node->pos = rot;
    node->pos.w = 1.0f;
    signed char* keys = (signed char*)operator_new_tag(n * 10, D_00487538, 0, 0);
    node->built = 1;
    node->keys = keys;
    func_00416210(keys, 0, 4);
    set4_66A0(rot, 0.0f, 0.0f, 0.0f, 1.0f);
    dir = D_004FF140_66A0;
    float spin = 0.0f;
    vel = D_004FF120_66A0;
    pos = node->pos;
    int lastStep = -1;
    float g = cAvalanche_m_Gravity;
    set4_66A0(grav, frand_66A0(-g * 0.05f, g * 0.05f), frand_66A0(-g * 0.05f, g * 0.05f), g, 0.0f);
    float clearance = -1.0f;
    for (int step = 0; (float)step < node->duration; step++) {
        {
            float r;
            tan.x = 0.0f;
            tan.w = 0.4f;
            tan.y = 0.0f;
            tan.z = 0.0f;
            if ((float)step <= node->duration - node->fadeTime) {
                r = node->radius;
            } else {
                r = node->radius * (node->duration - (float)step) / node->fadeTime;
                if (0.0f < r) {
                    r = sqrt_66A0(r);
                }
            }
            r = MinOf(r, 280.0f);
            r = MaxOf(r, 60.0f);
            start = pos;
            clearance = -1.0f;
            {
                float neg = clearance;
                for (int i = 0; i < D_004A3AC8; i++) {
                    vSubEq_66A0(vel, grav);
                    pos = vAdd_66A0(pos, vel);
                    func_002D64D8(node, &vel);
                    rot = dir;
                    rot.w = spin;
                    sSphere_66A0 sph1;
                    func_0032FB48(&sph1, &pos, 0, r);
                    if ((int)func_003378C0(tree, &sph1, &hit, 1) > 0 && hit.obj != 0) {
                        if (self->nHits < 0x20 && func_00350698(hit.obj)) {
                            int k;
                            int cnt = self->nHits;
                            for (k = 0; k < cnt; k++) {
                                if (self->hits[k].obj == hit.obj) break;
                            }
                            if (k == cnt) {
                                self->hits[k].time = (float)step * 0.03333333507180214f;
                                self->hits[self->nHits].obj = hit.obj;
                                self->nHits++;
                            }
                        }
                        if (D_004A3ACC != 0) {
                            sVec4_64D8 nproj = vScale_64D8(vScale_64D8(hit.normal, vDot_66A0(hit.normal, vel)), neg);
                            sVec4_64D8 tang = vAdd_66A0(vel, nproj);
                            sVec4_64D8 extra = vScale_64D8(vNorm_64D8(tang), vLen_64D8(nproj) * cAvalanche_m_NormalToForwardScale);
                            if (isBadV_66A0(extra)) extra = D_004FF120_66A0;
                            vAddEq_66A0(tang, extra);
                            vel = vScale_64D8(tang, cAvalanche_m_ForwardVelocityScale);
                            pos = vAdd_66A0(hit.pos, vScale_64D8(hit.normal, r));
                            func_002D64D8(node, &vel);
                            dir = vNorm_64D8(vCross_66A0(vel, hit.normal));
                            dir.w = 0.0f;
                            if (isBadV_66A0(dir)) {
                                spin = 0.0f;
                                dir = D_004FF140_66A0;
                            } else {
                                spin = cAvalanche_m_RotationalVelocityScale * vLen_64D8(vel) / (r * 6.2831854820251465f);
                            }
                            spin = MinOf(spin, 2.094395160675049f);
                        }
                    }
                    sSphere_66A0 sph2;
                    func_0032FB48(&sph2, &pos, 0, r);
                    clearance = func_00336850(tree, &sph2, &hit, 0);
                    if (0.0f <= clearance && hit.id != -1) {
                        if (absf_66A0(vDot_66A0(hit.normal, vel)) > cAvalanche_m_MinImpactVelocity) {
                            func_002D9738_66A0(self, step, node);
                        }
                        if (node->type == 0 && rand01_66A0() < cAvalanche_m_RandomBounceChance) {
                            sVec4_64D8 nproj = vScale_64D8(vScale_64D8(hit.normal, vDot_66A0(hit.normal, vel)), neg);
                            tan = vAdd_66A0(vel, nproj);
                            sVec4_64D8 extra = vScale_64D8(vNorm_64D8(tan), vLen_64D8(nproj) * cAvalanche_m_NormalToForwardScale);
                            vAddEq_66A0(tan, extra);
                            vel = vAdd_66A0(vScale_64D8(nproj, cAvalanche_m_NormalVelocityScale), vScale_64D8(tan, cAvalanche_m_ForwardVelocityScale));
                            sVec4_64D8 side = vNorm_64D8(vCross_66A0(hit.normal, tan));
                            if (isBadV_66A0(side)) side = D_004FF120_66A0;
                            float s = cAvalanche_m_RandomBounceVelocityScaleXY;
                            float ns = -s;
                            vAddEq_66A0(vel, vScale_64D8(side, ns + (s - ns) * rand01_66A0()));
                            sVec4_64D8 up = vNorm_64D8(hit.normal);
                            vAddEq_66A0(vel, vScale_64D8(up, cAvalanche_m_RandomBounceVelocityScaleZ * rand01_66A0()));
                            vScaleEq_66A0(vel, cAvalanche_m_RandomBounceVelocityScale);
                        } else {
                            sVec4_64D8 nproj = vScale_64D8(vScale_64D8(hit.normal, vDot_66A0(hit.normal, vel)), neg);
                            tan = vAdd_66A0(vel, nproj);
                            sVec4_64D8 extra = vScale_64D8(vNorm_64D8(tan), vLen_64D8(nproj) * cAvalanche_m_NormalToForwardScale);
                            if (isBadV_66A0(extra)) extra = D_004FF120_66A0;
                            vAddEq_66A0(tan, extra);
                            vel = vScale_64D8(tan, cAvalanche_m_ForwardVelocityScale);
                        }
                        pos = vAdd_66A0(hit.pos, vScale_64D8(hit.normal, r));
                        vScaleEq_66A0(vel, 1.0f - cAvalanche_m_VelocityDamping);
                        func_002D64D8(node, &vel);
                        dir = vNorm_64D8(vCross_66A0(vel, hit.normal));
                        dir.w = 0.0f;
                        if (isBadV_66A0(dir)) {
                            spin = 0.0f;
                            dir = D_004FF140_66A0;
                        } else {
                            spin = cAvalanche_m_RotationalVelocityScale * vLen_64D8(vel) / (r * 6.2831854820251465f);
                        }
                        spin = MinOf(spin, 2.094395160675049f);
                    }
                    vScaleEq_66A0(vel, 1.0f - cAvalanche_m_VelocityDamping);
                    func_002D64D8(node, &vel);
                }
            }
            if (0.0f <= clearance && hit.tri != 0) {
                if (isSnow_66A0(hit.tri)) {
                    func_002EDB20(hit.tri, hit.u, hit.v, &col, &colOut);
                    sCol_66A0 one;
                    sCol_66A0 lerp;
                    sCol_66A0 sc;
                    sCol_66A0 inv;
                    inv.x = 1.0f - col.x;
                    inv.y = 1.0f - col.y;
                    inv.z = 1.0f - col.z;
                    inv.w = 1.0f - col.w;
                    float k = cAvalanche_m_PatchColourScale;
                    one.x = 1.0f;
                    one.y = 1.0f;
                    one.z = 1.0f;
                    one.w = 1.0f;
                    lerp.x = one.x - inv.x * k;
                    lerp.y = one.y - inv.y * k;
                    lerp.z = one.z - inv.z * k;
                    lerp.w = one.w - inv.w * k;
                    sc.x = inv.x * k;
                    sc.y = inv.y * k;
                    sc.z = inv.z * k;
                    sc.w = inv.w * k;
                    col = lerp;
                    if (lastStep == -1) {
                        prevCol = col;
                        lastStep = 0;
                    }
                    int j = 0;
                    int span = step - lastStep;
                    lerp = prevCol;
                    if (span > 0) {
                        float den = (float)step - (float)lastStep;
                        int off = lastStep * 10;
                        do {
                            float f = (float)j / den;
                            j++;
                            sCol_66A0 d;
                            d.x = col.x - prevCol.x;
                            d.y = col.y - prevCol.y;
                            d.z = col.z - prevCol.z;
                            d.w = col.w - prevCol.w;
                            inv.x = d.x * f;
                            inv.y = d.y * f;
                            inv.z = d.z * f;
                            inv.w = d.w * f;
                            sc.x = inv.x + prevCol.x;
                            sc.y = inv.y + prevCol.y;
                            sc.z = inv.z + prevCol.z;
                            sc.w = inv.w + prevCol.w;
                            lerp = sc;
                            func_002D55C0(node->keys + off, lerp.y, lerp.z, lerp.w);
                            off += 10;
                        } while (j < span);
                    }
                    lastStep = step;
                    func_002D55C0(node->keys + step * 10, col.y, col.z, col.w);
                    prevCol = col;
                }
            }
            int off = step * 10;
            func_002D5658(node->keys + off, rot.x, rot.y, rot.z, rot.w * 0.47746482491493225f);
            sVec4_64D8 mv;
            mv.x = (pos.x - start.x) * 0.5f;
            mv.y = (pos.y - start.y) * 0.5f;
            mv.z = (pos.z - start.z) * 0.5f;
            mv.w = 0.0f;
            if (120.0f < vLen_64D8(mv)) {
                mv = vScale_64D8(vNorm_64D8(mv), 120.0f);
            }
            func_002D5598(node->keys + off, mv.x, mv.y, mv.z);
            signed char* k = node->keys + off;
            pos = vAdd_66A0(start, mk4_66A0((float)k[0] * 2.0f, (float)k[1] * 2.0f, (float)k[2] * 2.0f, 0.0f));
        }
    }
    {
        int i;
        for (i = self->nHits; i < 0x20; i++) {
            self->hits[i].time = 999999.0f;
            self->hits[i].obj = 0;
        }
        for (i = self->nTris; i < 0x40; i++) {
            self->tris[i].a = -1;
            self->tris[i].b = 0;
        }
        func_00418EF8(self->hits, self->nHits, 8, func_002D5718);
        func_00418EF8(self->tris, self->nTris, 4, func_002D5750);
    }
}
