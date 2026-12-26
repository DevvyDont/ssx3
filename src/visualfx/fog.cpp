#include "common.h"
#include "eeasm.h"
#include "vu0.h"
#include "bx/math3d.h"
#include "vtable.h"
#include "visualfx/fog.h"
#include "render/ps2graphicsman.h"
#include "render/ps2scratchpad.h"
#include "bx/floatbits.h"
#include "bx/memory.h"
#include "libc.h"

//100%
INCLUDE_ASM("visualfx/fog", __15cFogParticleMan);
#ifdef SKIP_ASM
/**
 * Constructs the base fog-sprite manager with no queued sprites (miNumSphere 0).
 *
 * cGame::loadTrack's inline cPS2FogParticleMan constructor calls it, then stores the derived vtable.
 */
cFogParticleMan::cFogParticleMan()
{
    miNumSphere = 0;
}
#endif

//100%
INCLUDE_ASM("visualfx/fog", render__15cFogParticleMan);
#ifdef SKIP_ASM
extern "C" int cFogParticleMan__FogSortFuc(tFogSortKey* lhs, tFogSortKey* rhs);
struct RS_BF98 {
    unsigned int w0_lo : 2;
    unsigned int a : 2;
    unsigned int w0_hi : 28;
    unsigned int b : 2;
    unsigned int c : 5;
    unsigned int w1_p7 : 5;
    unsigned int d : 8;
    unsigned int e : 2;
    unsigned int f : 1;
    unsigned int g : 2;
    unsigned int w1_hi : 7;
    unsigned int w2_lo : 5;
    unsigned int h : 5;
    unsigned int i : 19;
    unsigned int w2_hi : 3;
    int w3;
    int w4;
};
// cGraphicsMan (render/graphicsman.h) as this unit reads it: the draw-state stack top and the effect textures. The
// host's cGraphicsMan has its vptr at 0 (g++ 2.95 put it at 0x10D8), which moves every member up 4 bytes: hostVptr
// stands for it there.
struct Ctx_BF98 {
#if !RETAIL_VTABLES
    void* hostVptr;
#endif /* RETAIL_VTABLES */
    char pad[0xE84];
    RS_BF98* top;
    char pad2[0xF50 - 0xE88];
    int _EffectTexMap[86];
};
#if !RETAIL_VTABLES
typedef char check_Ctx_BF98_top[
    DECOMP_OFFSETOF(Ctx_BF98, top) == DECOMP_OFFSETOF(cGraphicsMan, m_pCurrentDrawState) ? 1 : -1];
#endif /* RETAIL_VTABLES */
extern Ctx_BF98* GrMan_seg_1DCD10 __asm__("GrMan");

static inline void Push_BF98() {
    Ctx_BF98* ctx = GrMan_seg_1DCD10;
    ctx->top[1] = ctx->top[0];
    ctx->top++;
}
static inline void Pop_BF98() {
    GrMan_seg_1DCD10->top--;
}
static inline void G3_BF98(int c, int f, int g, int e, int d) {
    Ctx_BF98* ctx = GrMan_seg_1DCD10;
    ctx->top->c = c;
    ctx->top->f = f;
    ctx->top->g = g;
    ctx->top->e = e;
    ctx->top->d = d;
}

/**
 * Renders the frame's fog particles and empties the list.
 *
 * Does nothing while miNumSphere is 0. Otherwise sorts the first miNumSphere 8-byte sort keys at
 * cFogParticleMan::mSortKey (On Tour cFogParticleMan::mSortKey) with qsort and the comparator
 * cFogParticleMan__FogSortFuc, pushes a copy of the graphics manager's top render-state record (GrMan +0xE84) and sets
 * several of its fields, calls virtual slot 3 (platformrender, cPS2FogParticleMan::platformrender in
 * cPS2FogParticleMan), pops the state and resets miNumSphere to 0.
 */
void cFogParticleMan::render()
{
    if (miNumSphere) {
        qsort(cFogParticleMan::mSortKey, miNumSphere, 8,
              (int (*)(const void*, const void*))cFogParticleMan__FogSortFuc);
        Push_BF98();
        {
            Ctx_BF98* ctx = GrMan_seg_1DCD10;
            int texId = ctx->_EffectTexMap[4];
            ctx->top->h = 7;
            ctx->top->b = 2;
            ctx->top->i = 0x3FF;
            *(short*)((char*)ctx->top + 0x10) = texId;
        }
        {
            Ctx_BF98* ctx = GrMan_seg_1DCD10;
            ctx->top->a = 3;
            *(short*)((char*)ctx->top + 0x12) = -1;
        }
        G3_BF98(5, 1, 0, 3, 0);
        platformrender();
        Pop_BF98();
        miNumSphere = 0;
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/fog", cFogParticleMan__FogSortFuc);
#ifdef SKIP_ASM
/**
 * Compares two fog sort keys by their view depth (miZ, +4), for the qsort in cFogParticleMan::render: the deeper key
 * sorts first.
 *
 * @param lhs  the first key
 * @param rhs  the second key
 * @return 1 when @p lhs is nearer, -1 when it is farther, 0 when equal
 */
extern "C" int cFogParticleMan__FogSortFuc(tFogSortKey* lhs, tFogSortKey* rhs)
{
    int lhsZ = lhs->miZ;
    int rhsZ = rhs->miZ;
    if (lhsZ >= rhsZ) {
        return (rhsZ >= lhsZ) ? 0 : -1;
    }
    return 1;
}
#endif

//100%
INCLUDE_ASM("visualfx/fog", addFogInstance__18cPS2FogParticleManPCP23tParticleInstanceRecordii);
#ifdef SKIP_ASM
struct sV4_C190 {
    float x, y, z, w;
    sV4_C190() {}
    sV4_C190(const t3Vector& v, const float& vw) : x(v.x), y(v.y), z(v.z), w(vw) {}
    sV4_C190(float vx, float vy, float vz, const float& vw) : x(vx), y(vy), z(vz), w(vw) {}
    sV4_C190(float vx, float vy) : x(vx), y(vy), z(0.0f), w(0.0f) {}
} __attribute__((aligned(16)));


struct sMat_C190;

// PORT: PS2-only VU0 inline asm (4x4 matrix multiply, d = a * b).
static inline void mulMat_C190(sMat_C190* d, const sMat_C190* a, const sMat_C190* b)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        "lqc2      $vf4, 0x0(%1)\n"
        "lqc2      $vf5, 0x10(%1)\n"
        "lqc2      $vf6, 0x20(%1)\n"
        "lqc2      $vf7, 0x30(%1)\n"
        "lqc2      $vf8, 0x0(%2)\n"
        "lqc2      $vf9, 0x10(%2)\n"
        "lqc2      $vf10, 0x20(%2)\n"
        "lqc2      $vf11, 0x30(%2)\n"
        "vmulax.xyzw ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw $vf12, $vf7, $vf8w\n"
        "vmulax.xyzw ACC, $vf4, $vf9x\n"
        "vmadday.xyzw ACC, $vf5, $vf9y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf9z\n"
        "vmaddw.xyzw $vf13, $vf7, $vf9w\n"
        "vmulax.xyzw ACC, $vf4, $vf10x\n"
        "vmadday.xyzw ACC, $vf5, $vf10y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf10z\n"
        "vmaddw.xyzw $vf14, $vf7, $vf10w\n"
        "vmulax.xyzw ACC, $vf4, $vf11x\n"
        "vmadday.xyzw ACC, $vf5, $vf11y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf11z\n"
        "vmaddw.xyzw $vf15, $vf7, $vf11w\n"
        "sqc2      $vf12, 0x0(%0)\n"
        "sqc2      $vf13, 0x10(%0)\n"
        "sqc2      $vf14, 0x20(%0)\n"
        "sqc2      $vf15, 0x30(%0)\n"
        :
        : "r"(d), "r"(a), "r"(b)
        : "memory");
#else
    Mat4MulVolatile(d, a, b); // sMat_C190 is still incomplete here
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (4x4 matrix copy through VU0 registers).
static inline void copyMat_C190(sMat_C190* d, const sMat_C190* s)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        "lqc2      $vf1, 0x0(%1)\n"
        "lqc2      $vf2, 0x10(%1)\n"
        "lqc2      $vf3, 0x20(%1)\n"
        "lqc2      $vf4, 0x30(%1)\n"
        "sqc2      $vf1, 0x0(%0)\n"
        "sqc2      $vf2, 0x10(%0)\n"
        "sqc2      $vf3, 0x20(%0)\n"
        "sqc2      $vf4, 0x30(%0)\n"
        :
        : "r"(d), "r"(s)
        : "memory");
#else
    __builtin_memcpy(d, s, sizeof(t4Matrix)); // the asm copies four quadwords
#endif /* EE_INLINE_ASM */
}


struct sMat_C190 {
    t4vect r[4];
    sMat_C190() {}
    // Product constructor: *this = a * b.
    sMat_C190(const sMat_C190& a, const sMat_C190& b) { mulMat_C190(this, &a, &b); }
    sMat_C190& operator=(const sMat_C190& s)
    {
        copyMat_C190(this, &s);
        return *this;
    }
};

struct sCtx_C190 {
    char pad_0x0[0x6AF0];
    float sx;                       // 0x6AF0
    char pad_0x6AF4[0x10];
    float sy;                       // 0x6B04
    char pad_0x6B08[0x28];
    sMat_C190 view;                 // 0x6B30
    sV4_C190 clipMin;               // 0x6B70
    sV4_C190 clipMax;               // 0x6B80
    int ready;                      // 0x6B90
};

struct sVert_C190 {
    t3Vector pos;                   // 0x0
    float col[3];                   // 0xC
    float size;                     // 0x18
};

struct sPart_C190 {
    char pad_0x0[0x1C];
    int count;                      // 0x1C
    sVert_C190* verts;              // 0x20
};

struct sList_C190 {
    int f0;
    sPart_C190* part;               // 0x4
};

struct sMesh_C190 {
    int f0;
    int count;                      // 0x4
    sList_C190* list;               // 0x8
};

struct sObj_C190 {
    char pad_0x0[0x10];
    sMat_C190 mat;                  // 0x10
    char pad_0x50[0x14];
    sMesh_C190* mesh;               // 0x64
    t3Vector min;                   // 0x68
    t3Vector max;                   // 0x74
};


extern sCtx_C190* D_C190 __asm__("cGraphicsMan_TheGraphicsMan");
extern "C" void computeMatrices__15cPS2GraphicsMan(void* self);

static inline t3Vector operator*(const t3Vector& a, float s)
{
    return t3Vector(a.x * s, a.y * s, a.z * s);
}

// PORT: PS2-only VU0 inline asm (4x4 matrix * vector).
static inline sV4_C190 mulMatVec_C190(const sMat_C190* m, const sV4_C190& v)
{
#if EE_INLINE_ASM
    sV4_C190 r;
    __asm__(
        "lqc2      $vf8, %2\n"
        "lqc2      $vf4, 0x0(%1)\n"
        "lqc2      $vf5, 0x10(%1)\n"
        "lqc2      $vf6, 0x20(%1)\n"
        "lqc2      $vf7, 0x30(%1)\n"
        "vmulax.xyzw ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw $vf12, $vf7, $vf8w\n"
        "sqc2      $vf12, %0\n"
        : "=m"(r)
        : "r"(m), "m"(v)
        : "memory");
    return r;
#else
    sV4_C190 r;
    r.x = m->r[0].x * v.x + m->r[1].x * v.y + m->r[2].x * v.z + m->r[3].x * v.w;
    r.y = m->r[0].y * v.x + m->r[1].y * v.y + m->r[2].y * v.z + m->r[3].y * v.w;
    r.z = m->r[0].z * v.x + m->r[1].z * v.y + m->r[2].z * v.z + m->r[3].z * v.w;
    r.w = m->r[0].w * v.x + m->r[1].w * v.y + m->r[2].w * v.z + m->r[3].w * v.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (a - b).
static inline sV4_C190 sub_C190(const sV4_C190& a, const sV4_C190& b)
{
#if EE_INLINE_ASM
    sV4_C190 r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vsub.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    return r;
#else
    sV4_C190 r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
    r.w = a.w - b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (a + b).
static inline sV4_C190 add4_C190(const sV4_C190& a, const sV4_C190& b)
{
#if EE_INLINE_ASM
    sV4_C190 r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    return r;
#else
    sV4_C190 r;
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    r.z = a.z + b.z;
    r.w = a.w + b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

static inline int outcode_C190(const sCtx_C190* g, const sV4_C190& v)
{
    int code = 0;
    if (v.x < g->clipMin.x)
        code |= 2;
    if (g->clipMax.x < v.x)
        code |= 1;
    if (v.y < g->clipMin.y)
        code |= 8;
    if (g->clipMax.y < v.y)
        code |= 4;
    if (v.w < 0.0f) {
        code ^= 0x2F;
    } else {
        if (g->clipMin.z < v.z)
            code |= 0x20;
        if (v.z < g->clipMax.z)
            code |= 0x10;
    }
    return code;
}

/**
 * Adds fog sprites for a list of fog-sphere instances.
 *
 * Uses cGraphicsMan_TheGraphicsMan (refreshing its matrices with cPS2GraphicsMan::computeMatrices when +0x6B90 is 0). For each instance it
 * projects the centre of its bounding box (+0x68, +0x74) with the view matrix; at a depth of 25000 or more the instance
 * is skipped, beyond 18000 it fades out linearly. Each point of each part of its mesh (+0x64) is projected with view *
 * instance matrix (+0x10); points at a depth of 500 or less, or behind, are skipped, and the fade ramps in up to 2500.
 * Each remaining point gets a sort key in cFogParticleMan::mSortKey (index and depth) and a sprite in mSprites:
 * corners from the point's size (+0x18) scaled by +0x6AF0 / +0x6B04, colour alpha * 128 then the point's colour * 128.
 * With @p clip set, a sprite whose two corners lie outside the same clip edge is dropped. miNumSphere counts the
 * sprites; nothing checks it against the 256 sprites of the manager. It is word 5 (slot 2) of cPS2FogParticleMan_vtbl.
 *
 * @param instances  the fog-sphere instances (an array of instance pointers)
 * @param count  how many
 * @param clip  nonzero to drop sprites outside the clip rectangle
 */
void cPS2FogParticleMan::addFogInstance(tParticleInstanceRecord* const* instances, int count, int clip)
{
    sObj_C190** objs = (sObj_C190**)instances;
    sCtx_C190* graphicsMan = D_C190;
    if (graphicsMan->ready == 0)
        computeMatrices__15cPS2GraphicsMan(graphicsMan);
    for (int i = 0; i < count; i++) {
        sObj_C190* obj = objs[i];
        sV4_C190 viewCentre = mulMatVec_C190(&graphicsMan->view,
                sV4_C190(t3Vector(obj->min.x + obj->max.x, obj->min.y + obj->max.y, obj->min.z + obj->max.z) * 0.5f,
                1.0f));
        float centreDepth = (int)viewCentre.w;
        if (centreDepth >= 25000.0f)
            continue;
        float fade;
        if (centreDepth < 18000.0f)
            fade = 1.0f;
        else
            fade = (25000.0f - centreDepth) * 0.00014285714f;
        sMat_C190 modelView;
        modelView = sMat_C190(graphicsMan->view, obj->mat);
        sMesh_C190* mesh = obj->mesh;
        sList_C190* list = mesh->list;
        for (int j = 0; j < mesh->count; j++) {
            sPart_C190* part = list->part;
            if (part != 0 && part->count != 0) {
                sVert_C190* vertex = part->verts;
                for (int k = 0; k < part->count; k++, vertex++) {
                    sV4_C190 viewPos = mulMatVec_C190(&modelView, sV4_C190(vertex->pos.x, vertex->pos.y, vertex->pos.z, 1.0f));
                    int depth = (int)viewPos.w;
                    if (depth > 0) {
                        float fd = depth;
                        float nearFade;
                        if (fd <= 500.0f)
                            nearFade = 0.0f;
                        else if (fd < 2499.6675f)
                            nearFade = (fd - 500.0f) * 0.00050008314f;
                        else
                            nearFade = 1.0f;
                        float alpha = fade * nearFade;
                        if (alpha != 0.0f) {
                            viewPos.w = 1.0f / viewPos.w;
                            unsigned short id = miNumSphere;
                            mSortKey[id].mIdx = id;
                            mSortKey[id].miZ = depth;
                            viewPos.x *= viewPos.w;
                            viewPos.y *= viewPos.w;
                            float spriteSize = vertex->size * viewPos.w;
                            sV4_C190 off(graphicsMan->sx * spriteSize, graphicsMan->sy * spriteSize);
                            (*(sV4_C190*)&mSprites[miNumSphere].mTopLeft) = sub_C190(viewPos, off);
                            (*(sV4_C190*)&mSprites[miNumSphere].mBottomRight) = add4_C190(viewPos, off);
                            if (clip != 0) {
                                if (outcode_C190(graphicsMan, (*(sV4_C190*)&mSprites[miNumSphere].mTopLeft)) & outcode_C190(graphicsMan, (*(sV4_C190*)&mSprites[miNumSphere].mBottomRight)))
                                    continue;
                            }
                            mSprites[miNumSphere].mColour[0] = alpha * 128.0f;
                            mSprites[miNumSphere].mColour[1] = vertex->col[0] * 128.0f;
                            mSprites[miNumSphere].mColour[2] = vertex->col[1] * 128.0f;
                            mSprites[miNumSphere].mColour[3] = vertex->col[2] * 128.0f;
                            miNumSphere++;
                        }
                    }
                }
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/fog", platformrender__18cPS2FogParticleMan);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
// Draws the sprites render() has sorted, far to near, in packets of what a scratchpad block holds.
void cPS2FogParticleMan::platformrender()
{
    int left = miNumSphere;
    int start = 0;
    int max = ((SPRMan->GetMaxBlockSize() >> 4) - 4) * 2 / 5 - 1;      // five doublewords a sprite
    cPS2GraphicsMan* gfx = cGraphicsMan_TheGraphicsMan;
    if (left <= 0) return;
    float one = 1.0f;
    do {
        int n = max;
        ulong* packetStart = gfx->mVifCursor;
        if (left < n) n = left;
        ulong* packet = SPRMan->claimBuffer(packetStart, -1, 0);
        int odd;
        int quads;
        t2Vector uv0;
        t2Vector uv1;
        uv0.x = 0.0f;
        uv0.y = 0.0f;
        uv1.x = one;
        uv1.y = one;
        if ((n & 1) == 0) {
            odd = 0;
            quads = (n * 5 >> 1) + 3;
        } else {
            odd = 1;
            quads = (n * 5 >> 1) + 4;
        }
        packet[0] = DMA_TAG(kDMATag_CNT, quads + 1);
        packet[1] = 0;
        packet[2] = 0;
        packet[3] = VIF_PAIR(0, VIF_DIRECT(quads));
        packet[4] = GIF_TAG(1, 1, 0, 0, kGIF_REGLIST, 1);
        packet[5] = kGIF_PRIM;
        packet[6] = 0x56;       // sprites, textured and blended
        packet[7] = 0;
        packet[8] = GIF_TAG(n, 1, 0, 0, kGIF_REGLIST, 5);
        packet[9] = 0x52512;    // ST RGBAQ XYZ2, ST XYZ2
        int rest = left - n;
        packet += 10;
        for (int i = start; i < start + n; i++) {
            tFogSprite* sprite = &mSprites[mSortKey[i].mIdx];
            float invW = sprite->mTopLeft.w;
            packet[0] = GS_ST(floatBits(uv0.x * invW), floatBits(uv0.y * invW));
            packet[1] = GS_RGBAQ((int)sprite->mColour[1], (int)sprite->mColour[2], (int)sprite->mColour[3],
                                 (int)sprite->mColour[0], floatBits(invW));
            packet[2] = GS_XYZ((int)sprite->mTopLeft.x, (int)sprite->mTopLeft.y, (int)(sprite->mTopLeft.z * invW));
            packet[3] = GS_ST(floatBits(uv1.x * invW), floatBits(uv1.y * invW));
            packet[4] = GS_XYZ((int)sprite->mBottomRight.x, (int)sprite->mBottomRight.y,
                               (int)(sprite->mBottomRight.z * invW));
            packet += 5;
        }
        if (odd) *packet++ = 0;
        ulong* packetEnd = SPRMan->flushBufferTo(packet, 4);
        gfx->AddDMAToWorld(packetStart, packetEnd, false);
        gfx->mVifCursor = packetEnd + 2;
        left = rest;
        start += n;
    } while (left > 0);
}
#endif
