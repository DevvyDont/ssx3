struct sV3_4D00 {
    float x, y, z;
    sV3_4D00() {}
    sV3_4D00(float ax, float ay, float az) : x(ax), y(ay), z(az) {}
    sV3_4D00(const sV3_4D00& o) : x(o.x), y(o.y), z(o.z) {}
};

struct sV4_4D00 {
    float x, y, z, w;
} __attribute__((aligned(16)));

// PORT: PS2-only VU0 inline asm (4x4 matrix copy through VU0 registers).
static inline void vu0CopyMat_4D00(void* d, const void* s)
{
    Mat4CopyVolatile(d, s);
}


struct sMat_4D00 {
    float m[4][4];
    sMat_4D00() {}
    sMat_4D00(const sMat_4D00& s) { vu0CopyMat_4D00(this, &s); }
    sMat_4D00& operator=(const sMat_4D00& s)
    {
        vu0CopyMat_4D00(this, &s);
        return *this;
    }
} __attribute__((aligned(16)));

// Shadow projector (rider shadow): light-space basis, view matrix, three projections.
struct sShadow_4D00 {
    sV3_4D00 up;        // 0x00 normalised rider axis
    sV3_4D00 pos;       // 0x0C shadow centre
    sV3_4D00 dir;       // 0x18 normalised light direction
    float dist;         // 0x24 plane distance -dir.pos
    sV3_4D00 vy;        // 0x28
    sV3_4D00 vx;        // 0x34
    float left;         // 0x40
    float right;        // 0x44
    float top;          // 0x48
    float bottom;       // 0x4C
    sMat_4D00 view;     // 0x50
    sMat_4D00 proj;     // 0x90
    sMat_4D00 texProj;  // 0xD0
    sMat_4D00 clip;     // 0x110
    sV4_4D00 scale;     // 0x150
    sV4_4D00 offset;    // 0x160
    int pad170;         // 0x170
    int width;          // 0x174
    int height;         // 0x178
    int bone[6];        // 0x17C
};

extern float D_004A431C[];  // FLT_MAX
extern float D_004A4320[];  // -FLT_MAX

static inline sV3_4D00 operator-(const sV3_4D00& v)
{
    return sV3_4D00(-v.x, -v.y, -v.z);
}

static inline float Dot_4D00(const sV3_4D00& a, const sV3_4D00& b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

static inline int Equal_4D00(const sV3_4D00& a, const sV3_4D00& b)
{
    return a.x == b.x && a.y == b.y && a.z == b.z;
}

static inline sV3_4D00 Cross_4D00(const sV3_4D00& a, const sV3_4D00& b)
{
    return sV3_4D00(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
}

static inline sV3_4D00 Normalized_4D00(const sV3_4D00& v)
{
    float d2 = v.x * v.x + v.y * v.y + v.z * v.z;
    float d;
    // PORT: sqrt.s (sqrtf without errno check)
    d = SqrtF(d2);
    if (d != 0.0f) {
        float k = 1.0f / d;
        return sV3_4D00(v.x * k, v.y * k, v.z * k);
    }
    return v;
}

static inline sV4_4D00 Mul_4D00(const sMat_4D00& m, const sV4_4D00& v)
{
    sV4_4D00 r;
    r.x = v.x * m.m[0][0] + v.y * m.m[0][1] + v.z * m.m[0][2] + v.w * m.m[0][3];
    r.y = v.x * m.m[1][0] + v.y * m.m[1][1] + v.z * m.m[1][2] + v.w * m.m[1][3];
    r.z = v.x * m.m[2][0] + v.y * m.m[2][1] + v.z * m.m[2][2] + v.w * m.m[2][3];
    r.w = v.x * m.m[3][0] + v.y * m.m[3][1] + v.z * m.m[3][2] + v.w * m.m[3][3];
    return r;
}

// PORT: PS2-only VU0 inline asm (4x4 matrix multiply, d = b * a).
static inline void vu0MulMat_4D00(sMat_4D00* d, const sMat_4D00* a, const sMat_4D00* b)
{
    Mat4MulVolatile(d, a, b);
}

typedef unsigned int u128_4D00 __attribute__((mode(TI)));

// PORT: PS2-only MMI inline asm (4x4 transpose in place, as libvu0's sceVu0TransposeMatrix).
static inline void Transpose_4D00(sMat_4D00* m)
{
    u128_4D00 r0, r1, r2, r3, t0, t1, t2, t3;
// host/drafts: the PS2 branch (#if EE_INLINE_ASM) is not vendored; the harness draft has it
    // PORT: the transpose in plain C: element (i, j) of the result is element (j, i) of the input.
    float in[4][4];
    __builtin_memcpy(in, m->m, sizeof(in));
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
            m->m[i][j] = in[j][i];
}

static inline sMat_4D00 operator*(const sMat_4D00& a, const sMat_4D00& b)
{
    sMat_4D00 r;
    vu0MulMat_4D00(&r, &a, &b);
    return r;
}

// Retail passes a zero vector it never reads (the three zero stores at sp+0x10).
static inline sV3_4D00 Copy_4D00(const sV3_4D00& a, const sV3_4D00& b)
{
    return a;
}

static inline void Normalize_4D00(sV3_4D00& out, const sV3_4D00& in)
{
    out = Normalized_4D00(in);
}

static inline int UpIsDir_4D00(sShadow_4D00* s)
{
    return s->up.x == s->dir.x && s->up.y == s->dir.y && s->up.z == s->dir.z;
}

static inline int UpIsNegDir_4D00(sShadow_4D00* s)
{
    sV3_4D00 n(-s->dir.x, -s->dir.y, -s->dir.z);
    return s->up.x == n.x && s->up.y == n.y && s->up.z == n.z;
}

static inline sV4_4D00 MulView_4D00(sShadow_4D00* s, const sV4_4D00& v)
{
    sV4_4D00 r;
    r.x = v.x * s->view.m[0][0] + v.y * s->view.m[0][1] + v.z * s->view.m[0][2] + v.w * s->view.m[0][3];
    r.y = v.x * s->view.m[1][0] + v.y * s->view.m[1][1] + v.z * s->view.m[1][2] + v.w * s->view.m[1][3];
    r.z = v.x * s->view.m[2][0] + v.y * s->view.m[2][1] + v.z * s->view.m[2][2] + v.w * s->view.m[2][3];
    r.w = v.x * s->view.m[3][0] + v.y * s->view.m[3][1] + v.z * s->view.m[3][2] + v.w * s->view.m[3][3];
    return r;
}

extern "C" void func_00374D00(sShadow_4D00* obj, sV3_4D00* pos, sV3_4D00* up, sV3_4D00* dir, sMat_4D00* bones, int f)
{
    Normalize_4D00(obj->up, *up);
    Normalize_4D00(obj->dir, *dir);
    float zero = 0.0f;
    obj->pos = Copy_4D00(*pos, sV3_4D00(zero, zero, zero));
    {
        sV3_4D00 n(-obj->dir.x, -obj->dir.y, -obj->dir.z);
        obj->dist = n.x * obj->pos.x + n.y * obj->pos.y + n.z * obj->pos.z;
    }
    if (UpIsDir_4D00(obj) || UpIsNegDir_4D00(obj)) {
        obj->up.x += 0.01f;
    }
    sV3_4D00& vx = obj->vx;
    vx = Normalized_4D00(sV3_4D00(obj->up.y * obj->dir.z - obj->up.z * obj->dir.y, obj->up.z * obj->dir.x - obj->up.x * obj->dir.z,
                                  obj->up.x * obj->dir.y - obj->up.y * obj->dir.x));
    sV3_4D00& vy = obj->vy;
    vy = Normalized_4D00(sV3_4D00(obj->dir.y * obj->vx.z - obj->dir.z * obj->vx.y, obj->dir.z * obj->vx.x - obj->dir.x * obj->vx.z,
                                  obj->dir.x * obj->vx.y - obj->dir.y * obj->vx.x));

    obj->view.m[0][0] = obj->vx.x;
    obj->view.m[0][1] = obj->vx.y;
    obj->view.m[0][2] = obj->vx.z;
    obj->view.m[1][0] = obj->vy.x;
    obj->view.m[1][1] = obj->vy.y;
    obj->view.m[1][2] = obj->vy.z;
    obj->view.m[2][0] = obj->dir.x;
    obj->view.m[2][1] = obj->dir.y;
    obj->view.m[2][2] = obj->dir.z;
    obj->view.m[3][0] = 0.0f;
    obj->view.m[3][1] = 0.0f;
    obj->view.m[3][2] = 0.0f;
    obj->view.m[3][3] = 1.0f;
    sV4_4D00 eye;
        eye.x = obj->pos.x;
        eye.y = obj->pos.y;
        eye.z = obj->pos.z;
        eye.w = 1.0f;
        sV4_4D00 t;
        t.x = eye.x * obj->vx.x + eye.y * obj->vx.y + eye.z * obj->vx.z;
        t.y = eye.x * obj->vy.x + eye.y * obj->vy.y + eye.z * obj->vy.z;
        t.z = eye.x * obj->dir.x + eye.y * obj->dir.y + eye.z * obj->dir.z;
        t.w = 1.0f;
    float minX = D_004A431C[0];
    float maxX = D_004A4320[0];
    float minY = minX;
    float maxY = maxX;
    float minZ = minX;
    float maxZ = maxX;
        sV4_4D00 nt = t;
        obj->view.m[0][3] = -nt.x;
        obj->view.m[1][3] = -nt.y;
        obj->view.m[2][3] = -nt.z;

    int i;
    for (i = 0; i < 6; i++) {
        sV4_4D00 p = *(sV4_4D00*)&bones[obj->bone[i]].m[3][0];
        sV4_4D00 q = MulView_4D00(obj, p);
        if (q.x < minX) minX = q.x;
        if (maxX < q.x) maxX = q.x;
        if (q.y < minY) minY = q.y;
        if (maxY < q.y) maxY = q.y;
        if (q.z < minZ) minZ = q.z;
        if (maxZ < q.z) maxZ = q.z;
    }

    obj->left = minX - 70.0f;
    obj->right = maxX + 70.0f;
    obj->top = maxY + 70.0f;
    obj->bottom = minY - 70.0f;

    sMat_4D00 p;
    {
        float l = obj->left;
        float r = obj->right;
        float t = obj->top;
        float b = obj->bottom;
        p.m[0][0] = 2.0f / (r - l);
        p.m[0][1] = 0.0f;
        p.m[0][2] = 0.0f;
        p.m[0][3] = -(r + l) / (r - l);
        p.m[1][0] = 0.0f;
        p.m[1][1] = 2.0f / (t - b);
        p.m[1][2] = 0.0f;
        p.m[1][3] = -(t + b) / (t - b);
        p.m[2][0] = 0.0f;
        p.m[2][1] = 0.0f;
        p.m[2][2] = 0.0006668889545835555f;
        p.m[2][3] = -1.000666856765747f;
        p.m[3][0] = 0.0f;
        p.m[3][1] = 0.0f;
        p.m[3][2] = 0.0f;
        p.m[3][3] = 1.0f;
    }
    obj->proj = obj->view * p;
    {
        float l = obj->left;
        float r = obj->right;
        float t = obj->top;
        float b = obj->bottom;
        p.m[0][0] = 1.0f / (r - l);
        p.m[0][1] = 0.0f;
        p.m[0][2] = 0.0f;
        p.m[0][3] = -l / (r - l);
        p.m[1][0] = 0.0f;
        p.m[1][1] = -1.0f / (t - b);
        p.m[1][2] = 0.0f;
        p.m[1][3] = b / (t - b) + 1.0f;
        p.m[2][0] = 0.0f;
        p.m[2][1] = 0.0f;
        p.m[2][2] = 0.0f;
        p.m[2][3] = 1.0f;
        p.m[3][0] = 0.0f;
        p.m[3][1] = 0.0f;
        p.m[3][2] = 0.0f;
        p.m[3][3] = 1.0f;
    }
    obj->texProj = obj->view * p;
    {
        float l = obj->left;
        float r = obj->right;
        float t = obj->top;
        float b = obj->bottom;
        p.m[0][0] = 2.0f / (r - l);
        p.m[0][1] = 0.0f;
        p.m[0][2] = 0.0f;
        p.m[0][3] = -(r + l) / (r - l);
        p.m[1][0] = 0.0f;
        p.m[1][1] = -2.0f / (t - b);
        p.m[1][2] = 0.0f;
        p.m[1][3] = (t + b) / (t - b);
        p.m[2][0] = 0.0f;
        p.m[2][1] = 0.0f;
        p.m[2][2] = 0.0f;
        p.m[2][3] = 1.0f;
        p.m[3][0] = 0.0f;
        p.m[3][1] = 0.0f;
        p.m[3][2] = 0.0f;
        p.m[3][3] = 1.0f;
    }
    obj->clip = obj->view * p;

    obj->scale.x = (float)obj->width * 0.5f;
    obj->scale.y = (float)obj->height * 0.5f;
    obj->scale.z = 0.0f;
    obj->scale.w = 0.0f;
    obj->offset.x = 2048.0f;
    obj->offset.y = 2048.0f;
    obj->offset.z = 0.0f;
    obj->offset.w = 0.0f;

    Transpose_4D00(&obj->proj);
    Transpose_4D00(&obj->clip);
    Transpose_4D00(&obj->texProj);
}
