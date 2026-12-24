#include "common.h"
#include "minmax.h"
#include "eefpu.h"
#include "vu0.h"
#include "render/bezierman.h"
#include "visualfx/snowbox.h"
#include "visualfx/worldlightman.h"
#include "visualfx/visualeffectsman.h"
#include "visualfx/transitionman.h"
#include "render/simpletube.h"
#include "render/ps2gridmesh.h"
#include "render/irradiance.h"
#include "render/particle.h"
#include "render/ps2bezierman.h"
#include "render/ps2graphicsman.h"
#include "bx/cubicspline.h"
#include "bx/mathconst.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "bx/ps2main.h"
#include "libc.h"
#include "bx/math3d.h"

//100%
INCLUDE_ASM("render/irradiance", cIrradiance_setVectors);
#ifdef SKIP_ASM
/**
 * Fills @p dst with ten vectors built from 30 floats taken three at a time: vector i = (f[3i], f[3i + 1], f[3i + 2], 0)
 * and returns @p dst.
 *
 * The floats arrive in fparg0-7 and then on the stack (arg_sp0 to arg_spA8); the w words are stored as 0 (sw $zero).
 * Nothing in the retail code references it.
 *
 * @param dst  the ten 16-byte vectors to fill
 * @param fparg0  x of vector 0
 * @param fparg1  y of vector 0
 * @param fparg2  z of vector 0
 * @param fparg3  x of vector 1
 * @param fparg4  y of vector 1
 * @param fparg5  z of vector 1
 * @param fparg6  x of vector 2
 * @param fparg7  y of vector 2
 * @param arg_sp0  z of vector 2
 * @param arg_sp8  x of vector 3
 * @param arg_sp10  y of vector 3
 * @param arg_sp18  z of vector 3
 * @param arg_sp20  x of vector 4
 * @param arg_sp28  y of vector 4
 * @param arg_sp30  z of vector 4
 * @param arg_sp38  x of vector 5
 * @param arg_sp40  y of vector 5
 * @param arg_sp48  z of vector 5
 * @param arg_sp50  x of vector 6
 * @param arg_sp58  y of vector 6
 * @param arg_sp60  z of vector 6
 * @param arg_sp68  x of vector 7
 * @param arg_sp70  y of vector 7
 * @param arg_sp78  z of vector 7
 * @param arg_sp80  x of vector 8
 * @param arg_sp88  y of vector 8
 * @param arg_sp90  z of vector 8
 * @param arg_sp98  x of vector 9
 * @param arg_spA0  y of vector 9
 * @param arg_spA8  z of vector 9
 * @return @p dst
 */
t4Vector* cIrradiance::setVectors(t4Vector* dst, float fparg0, float fparg1, float fparg2, float fparg3, float fparg4,
                                  float fparg5, float fparg6, float fparg7, float arg_sp0, float arg_sp8,
                                  float arg_sp10, float arg_sp18, float arg_sp20, float arg_sp28, float arg_sp30,
                                  float arg_sp38, float arg_sp40, float arg_sp48, float arg_sp50, float arg_sp58,
                                  float arg_sp60, float arg_sp68, float arg_sp70, float arg_sp78, float arg_sp80,
                                  float arg_sp88, float arg_sp90, float arg_sp98, float arg_spA0, float arg_spA8) {
    dst[1].x = fparg3;
    dst[2].x = fparg6;
    dst[3].x = arg_sp8;
    dst[4].x = arg_sp20;
    dst[5].x = arg_sp38;
    dst[6].x = arg_sp50;
    dst[7].x = arg_sp68;
    dst[8].x = arg_sp80;
    dst[9].x = arg_sp98;
    dst[0].y = fparg1;
    dst[0].x = fparg0;
    dst[1].y = fparg4;
    dst[2].y = fparg7;
    dst[3].y = arg_sp10;
    dst[4].y = arg_sp28;
    dst[5].y = arg_sp40;
    dst[6].y = arg_sp58;
    dst[7].y = arg_sp70;
    dst[8].y = arg_sp88;
    dst[9].y = arg_spA0;
    dst[0].z = fparg2;
    dst[1].z = fparg5;
    dst[2].z = arg_sp0;
    dst[3].z = arg_sp18;
    dst[4].z = arg_sp30;
    dst[5].z = arg_sp48;
    dst[6].z = arg_sp60;
    dst[7].z = arg_sp78;
    dst[8].z = arg_sp90;
    dst[9].z = arg_spA8;
    dst[0].w = 0.0f;
    dst[1].w = 0.0f;
    dst[2].w = 0.0f;
    dst[3].w = 0.0f;
    dst[4].w = 0.0f;
    dst[5].w = 0.0f;
    dst[6].w = 0.0f;
    dst[7].w = 0.0f;
    dst[8].w = 0.0f;
    dst[9].w = 0.0f;
    return dst;
}
#endif

//100%
INCLUDE_ASM("render/irradiance", cIrradiance_Clear);
#ifdef SKIP_ASM
/**
 * Zeroes an irradiance set: all four components of its ten coefficient vectors.
 *
 * cIrradiance_buildDefault, the front-end rider lighting in fe/feridermanager and cRider_SetRiderLights call it before adding
 * lights.
 *
 * @param vecs  the ten vectors
 */
void cIrradiance::Clear(t4Vector* vecs)
{
    for (int i = 0; i < 10; i++) {
        vecs[i].x = vecs[i].y = vecs[i].z = vecs[i].w = 0.0f;
    }
}
#endif

//100%
INCLUDE_ASM("render/irradiance", cIrradiance_unpackFloatRows);
#ifdef SKIP_ASM
/**
 * Copies ten rows of four floats from @p src, whose rows start three floats apart, into @p dst's 16-byte rows, with row
 * 2 the negation of row 1.
 *
 * dst row 0 = src[0..3], row 1 = src[3..6], row 2 = -src[3..6], and rows 3 to 9 = src[6..9] up to src[24..27]; each row
 * read takes the next row's first float as its fourth. Nothing in the retail code references it.
 *
 * @param dst  the ten output rows
 * @param src  the input floats (at least 28)
 */
extern "C" void cIrradiance_unpackFloatRows(float* dst, float* src)
{
    for (int i = 0; i < 4; i++) {
        dst[0] = src[0];
        dst[4] = src[3];
        dst[8] = -src[3];
        dst[12] = src[6];
        dst[16] = src[9];
        dst[20] = src[12];
        dst[24] = src[15];
        dst[28] = src[18];
        dst[32] = src[21];
        dst[36] = src[24];
        dst++;
        src++;
    }
}
#endif

INCLUDE_ASM("render/irradiance", func_00389308);

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("render/irradiance", cIrradiance_addLightFromDirection);
#ifdef SKIP_ASM
/**
 * Adds a light of colour @p dst arriving from direction @p normal to irradiance set @p self: calls func_00389308(self,
 * dst, 1.0, normal x, y, z).
 *
 * The parameter named dst is an input (the colour). cIrradiance_addWorldLight and cRider_SetRiderLights call it.
 *
 * @param normal  the direction the light comes from (x, y, z)
 * @param dst  the light colour (r, g, b)
 */
void cIrradiance::addLightFromDirection(const float* normal, void* dst)
{
    func_00389308(this, dst, 1.0f, normal[0], normal[1], normal[2]);
}
#endif

//100%
INCLUDE_ASM("render/irradiance", addVec3InPlace);
#ifdef SKIP_ASM
/**
 * Adds @p src's first three floats to @p dst's.
 *
 * cRider_SetRiderLights uses it to add a colour to the first vector of the rider's irradiance set.
 *
 * @param dst  the three floats to add to
 * @param src  the three floats to add
 */
extern "C" void addVec3InPlace(float* dst, float* src)
{
    dst[0] += src[0];
    dst[1] += src[1];
    dst[2] += src[2];
}
#endif

//100%
INCLUDE_ASM("render/irradiance", cIrradiance_addTinted);
#ifdef SKIP_ASM
/**
 * Adds a tinted copy of irradiance set @p src to @p dst: each of the ten vectors gains src * @p scale times the tint, x
 * by @p weights' y, y by its z, z by its w and w by its x (the tint is a, r, g, b).
 *
 * cIrradiance_buildDefault adds the irradiance database's default entry with it, and the front-end rider lighting
 * (cFERider_render) adds the entry for the rider's name, both tinted by cIrradiance::kv4White.
 *
 * @param dst  the set to add to
 * @param src  the set to add
 * @param weights  the tint, as a, r, g, b
 * @param scale  overall factor
 */
void cIrradiance::addTinted(t4Vector* dst, t4Vector* src, t4Vector* weights, float scale)
{
    float kx = scale * weights->x;
    float ky = scale * weights->y;
    float kz = scale * weights->z;
    float kw = scale * weights->w;
    for (int i = 0; i < 10; i++) {
        dst[i].x += src[i].x * ky;
        dst[i].y += src[i].y * kz;
        dst[i].z += src[i].z * kw;
        dst[i].w += src[i].w * kx;
    }
}
#endif

//100%
INCLUDE_ASM("render/irradiance", cIrradiance_addScaledW);
#ifdef SKIP_ASM
/**
 * Adds @p src's fourth components times @p dt to @p dst's, for the ten vectors of an irradiance set; x, y and z are not
 * touched.
 *
 * cIrradiance_addSunTerm adds its sun term with it.
 *
 * @param src  the set whose w components are added
 * @param dt  the factor
 */
void cIrradiance::addScaledW(cIrradiance* src, float dt)
{
    float* srcW = &src->mVectors[0].w;
    float* dstW = &mVectors[0].w;
    for (int i = 0; i < 10; i++) {
        *dstW += *srcW * dt;
        dstW += 4;
        srcW += 4;
    }
}
#endif

//100%
INCLUDE_ASM("render/irradiance", cIrradiance_tint);
#ifdef SKIP_ASM
/**
 * Tints irradiance set @p vecs in place: x of each of the ten vectors times @p weights[1], y times [2], z times [3] and
 * w times [0] (the tint is a, r, g, b).
 *
 * Nothing in the retail code references it.
 *
 * @param vecs  the set to tint
 * @param weights  the tint, as a, r, g, b
 */
void cIrradiance::tint(float* weights)
{
    for (int i = 0; i < 10; i++) {
        mVectors[i].x *= weights[1];
        mVectors[i].y *= weights[2];
        mVectors[i].z *= weights[3];
        mVectors[i].w *= weights[0];
    }
}
#endif
//100%
INCLUDE_ASM("render/irradiance", cIrradiance_Scale);
#ifdef SKIP_ASM
/**
 * Scales irradiance set @p vecs in place by @p scale and a tint: x of each of the ten vectors times scale *
 * @p weights[1], y times scale * [2], z times scale * [3], w times scale * [0].
 *
 * Nothing in the retail code calls it directly.
 *
 * @param vecs  the set to scale
 * @param weights  the tint, as a, r, g, b
 * @param scale  overall factor
 */
void cIrradiance::Scale(t4Vector* vecs, float* weights, float scale)
{
    for (int i = 0; i < 10; i++) {
        vecs[i].x = vecs[i].x * scale * weights[1];
        vecs[i].y = vecs[i].y * scale * weights[2];
        vecs[i].z = vecs[i].z * scale * weights[3];
        vecs[i].w = vecs[i].w * scale * weights[0];
    }
}
#endif

//100%
INCLUDE_ASM("render/irradiance", cIrradiance_operatorPlus);
#ifdef SKIP_ASM
struct sPartVec4x10 {
    t4Vector v[10];
};

// PORT: VU0 macro-mode vector add; the PC port needs plain C.
static inline t4Vector sPartVec4_add(const t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    t4Vector r;
    __asm__(
        "lqc2       $vf3, 0x0(%1)\n"
        "lqc2       $vf4, 0x0(%2)\n"
        "vadd.xyzw  $vf5, $vf3, $vf4\n"
        "sqc2       $vf5, %0\n"
        : "=m"(r)
        : "r"(&a), "r"(&b));
    return r;
#else
    t4Vector r;
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    r.z = a.z + b.z;
    r.w = a.w + b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

/**
 * Returns the sum of irradiance sets @p lhs and @p rhs, vector by vector (VU0 adds).
 *
 * cRenderStateMan_update calls it.
 *
 * @param lhs  the first set
 * @param rhs  the second set
 * @return the sum (returned through the hidden result pointer)
 */
extern "C" sPartVec4x10 cIrradiance_operatorPlus(sPartVec4x10* lhs, sPartVec4x10* rhs)
{
    sPartVec4x10 sum;
    for (int i = 0; i < 10; i++) {
        sum.v[i] = sPartVec4_add(lhs->v[i], rhs->v[i]);
    }
    return sum;
}
#endif

//100%
INCLUDE_ASM("render/irradiance", cIrradiance_operatorMul1);
#ifdef SKIP_ASM
// PORT: VU0 macro-mode vector scale; the PC port needs plain C.
static inline t4Vector sPartVec4_scale(const t4Vector& a, float s)
{
#if EE_INLINE_ASM
    t4Vector r;
    __asm__(
        "mfc1       $2, %2\n"
        "lqc2       $vf4, 0x0(%1)\n"
        "qmtc2.ni   $2, $vf3\n"
        "vmulx.xyzw $vf5, $vf4, $vf3x\n"
        "sqc2       $vf5, %0\n"
        : "=m"(r)
        : "r"(&a), "f"(s)
        : "$2");
    return r;
#else
    t4Vector r;
    r.x = a.x * s;
    r.y = a.y * s;
    r.z = a.z * s;
    r.w = a.w * s;
    return r;
#endif /* EE_INLINE_ASM */
}

/**
 * Returns irradiance set @p src scaled by @p scale (all four components of each vector, VU0).
 *
 * cRenderStateMan_update calls it.
 *
 * @param src  the set to scale
 * @param scale  the factor
 * @return the scaled copy (returned through the hidden result pointer)
 */
extern "C" sPartVec4x10 cIrradiance_operatorMul1(sPartVec4x10* src, float scale)
{
    sPartVec4x10 scaled;
    for (int i = 0; i < 10; i++) {
        scaled.v[i] = sPartVec4_scale(src->v[i], scale);
    }
    return scaled;
}
#endif

//100%
INCLUDE_ASM("render/irradiance", cIrradiance_operatorMul);
#ifdef SKIP_ASM
/**
 * Scales irradiance set @p vecs in place by @p scale (all four components of each vector, VU0) and returns it.
 *
 * cRenderStateMan_update calls it.
 *
 * @param vecs  the set to scale
 * @param scale  the factor
 * @return @p vecs
 */
// PORT: VU0 macro-mode vector scale (vec4 *= s); the PC port needs plain C.
extern "C" t4Vector* cIrradiance_operatorMul(t4Vector* vecs, float scale)
{
    for (int i = 0; i < 10; i++) {
#if EE_INLINE_ASM
        __asm__ __volatile__(
            "mfc1       $2, %1\n"
            "lqc2       $vf4, 0x0(%0)\n"
            "qmtc2.ni   $2, $vf3\n"
            "vmulx.xyzw $vf5, $vf4, $vf3x\n"
            "sqc2       $vf5, 0x0(%0)\n"
            :
            : "r"(&vecs[i]), "f"(scale)
            : "$2", "memory");
#else
        vecs[i].x *= scale;
        vecs[i].y *= scale;
        vecs[i].z *= scale;
        vecs[i].w *= scale;
#endif /* EE_INLINE_ASM */
    }
    return vecs;
}
#endif

INCLUDE_ASM("render/irradiance", func_00389840);

//100%
INCLUDE_ASM("render/irradiance", cIrradiance_buildDefault);
#ifdef SKIP_ASM
extern "C" cIrradiance* cIrradianceDataBase_Get(cIrradianceDataBase* self, int i);
extern "C" void cIrradiance_addSunTerm(t4Vector* self, void* p, float s);


/**
 * Builds the default irradiance set in @p self: clears it, adds the irradiance database's default entry and, when
 * @p sunPos is given, a sun term.
 *
 * Clears the set (cIrradiance_Clear); when the database cIrradianceDataBase::TheDataBase has entries, adds entry
 * cIrradianceDataBase::mDefaultId (cIrradianceDataBase_Get) tinted by cIrradiance::kv4White (cIrradiance_addTinted,
 * scale 1); when @p sunPos is not 0 adds the sun term for that position with
 * cIrradiance_addSunTerm (scale 1). setDefaultIrradiance in ai/rider calls it with @p sunPos = 0.
 *
 * @param sunPos  the sun position passed to cIrradiance_addSunTerm, or 0 for none
 */
extern "C" void cIrradiance_buildDefault(t4Vector* self, void* sunPos)
{
    cIrradiance::Clear(self);
    cIrradianceDataBase* lib = &cIrradianceDataBase::TheDataBase;
    if (lib->mNumItem > 0) {
        cIrradiance::addTinted(
                self, (t4Vector*)lib->Get(cIrradianceDataBase::mDefaultId), &cIrradiance::kv4White, 1.0f);
    }
    if (sunPos != 0) {
        cIrradiance::addSunTerm(self, sunPos, 1.0f);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("render/irradiance", cIrradiance_addSunTerm);
#ifdef SKIP_ASM
struct sMat_9CB8 {
    t4Vector r[4];
    sMat_9CB8() {}
    sMat_9CB8(const sMat_9CB8& s)
    {
        Mat4CopyVolatile(this, &s);
    }
    sMat_9CB8& operator=(const sMat_9CB8& s)
    {
        Mat4CopyVolatile(this, &s);
        return *this;
    }
};

struct sMat3_9CB8 {
    float m[3][3];
};

extern float D_004A43C0[];
extern int cIrradiance_addSunTerm_initFlag;
extern char* cGraphicsMan_TheGraphicsMan_9CB8 __asm__("cGraphicsMan_TheGraphicsMan");
extern sMat_9CB8 t4mat_Identity_9CB8 __asm__("t4mat_Identity");
extern sMat_9CB8 cIrradiance_addSunTerm_axisSwapMatrix;

extern "C" void func_00389840(t4Vector* out, sMat3_9CB8* m, int a, int b);

static inline t4Vector GetPos_9CB8(const sMat_9CB8& m)
{
    return m.r[3];
}

// PORT: PS2-only VU0 inline asm (4x4 matrix * vector).
static inline t4Vector MulVec_9CB8(const sMat_9CB8* m, const t4Vector& v)
{
#if EE_INLINE_ASM
    t4Vector r;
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
    t4Vector r;
    r.x = m->r[0].x * v.x + m->r[1].x * v.y + m->r[2].x * v.z + m->r[3].x * v.w;
    r.y = m->r[0].y * v.x + m->r[1].y * v.y + m->r[2].y * v.z + m->r[3].y * v.w;
    r.z = m->r[0].z * v.x + m->r[1].z * v.y + m->r[2].z * v.z + m->r[3].z * v.w;
    r.w = m->r[0].w * v.x + m->r[1].w * v.y + m->r[2].w * v.z + m->r[3].w * v.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (4x4 matrix product d = a * b).
static inline void MulMat_9CB8(sMat_9CB8* d, const sMat_9CB8* a, const sMat_9CB8* b)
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
    sMat_9CB8 result;
    for (int i = 0; i < 4; i++) {
        result.r[i].x = a->r[0].x * b->r[i].x + a->r[1].x * b->r[i].y + a->r[2].x * b->r[i].z + a->r[3].x * b->r[i].w;
        result.r[i].y = a->r[0].y * b->r[i].x + a->r[1].y * b->r[i].y + a->r[2].y * b->r[i].z + a->r[3].y * b->r[i].w;
        result.r[i].z = a->r[0].z * b->r[i].x + a->r[1].z * b->r[i].y + a->r[2].z * b->r[i].z + a->r[3].z * b->r[i].w;
        result.r[i].w = a->r[0].w * b->r[i].x + a->r[1].w * b->r[i].y + a->r[2].w * b->r[i].z + a->r[3].w * b->r[i].w;
    }
    *d = result;
#endif /* EE_INLINE_ASM */
}

// Fills m column by column.
static inline void SetCols_9CB8(sMat_9CB8* m, float a00, float a10, float a20, float a30, float a01, float a11,
                                float a21, float a31, float a02, float a12, float a22, float a32, float a03,
                                float a13, float a23, float a33)
{
    m->r[0].x = a00;
    m->r[1].x = a10;
    m->r[2].x = a20;
    m->r[3].x = a30;
    m->r[0].y = a01;
    m->r[1].y = a11;
    m->r[2].y = a21;
    m->r[3].y = a31;
    m->r[0].z = a02;
    m->r[1].z = a12;
    m->r[2].z = a22;
    m->r[3].z = a32;
    m->r[0].w = a03;
    m->r[1].w = a13;
    m->r[2].w = a23;
    m->r[3].w = a33;
}

// Fills m column by column.
static inline void SetColsR_9CB8(sMat_9CB8* m, float a00, float a10, float a20, float a30,
                                 float a01, float a11, float a21, float a31,
                                 float a02, float a12, float a22, float a32,
                                 float a03, float a13, float a23, const float& a33)
{
    m->r[0].x = a00;
    m->r[1].x = a10;
    m->r[2].x = a20;
    m->r[3].x = a30;
    m->r[0].y = a01;
    m->r[1].y = a11;
    m->r[2].y = a21;
    m->r[3].y = a31;
    m->r[0].z = a02;
    m->r[1].z = a12;
    m->r[2].z = a22;
    m->r[3].z = a32;
    m->r[0].w = a03;
    m->r[1].w = a13;
    m->r[2].w = a23;
    m->r[3].w = a33;
}

typedef int tMmiQuad __attribute__((mode(TI)));

// PORT: hand-written MMI 4x4 transpose in place (lq/pextlw/pextuw/pcpyld/pcpyud/sq: no gcc 2.95 pattern); a port
// swaps m[i][j] and m[j][i] in plain C.
#if EE_INLINE_ASM
#define MMI_TRANSPOSE4(m)                                                                                              \
    {                                                                                                                  \
        tMmiQuad r0_, r1_, r2_, r3_, t0_, t1_, t2_, t3_;                                                               \
        __asm__ __volatile__(                                                                                          \
            "lq      %0, 0x0(%8)\n"                                                                                    \
            "lq      %1, 0x10(%8)\n"                                                                                   \
            "lq      %2, 0x20(%8)\n"                                                                                   \
            "lq      %3, 0x30(%8)\n"                                                                                   \
            "pextlw  %4, %1, %0\n"                                                                                     \
            "pextuw  %5, %1, %0\n"                                                                                     \
            "pextlw  %6, %3, %2\n"                                                                                     \
            "pextuw  %7, %3, %2\n"                                                                                     \
            "pcpyld  %0, %6, %4\n"                                                                                     \
            "pcpyud  %1, %4, %6\n"                                                                                     \
            "pcpyld  %2, %7, %5\n"                                                                                     \
            "pcpyud  %3, %5, %7\n"                                                                                     \
            "sq      %0, 0x0(%8)\n"                                                                                    \
            "sq      %1, 0x10(%8)\n"                                                                                   \
            "sq      %2, 0x20(%8)\n"                                                                                   \
            "sq      %3, 0x30(%8)\n"                                                                                   \
            : "=&r"(r0_), "=&r"(r1_), "=&r"(r2_), "=&r"(r3_), "=&r"(t0_), "=&r"(t1_), "=&r"(t2_), "=&r"(t3_)          \
            : "r"(m)                                                                                                   \
            : "memory");                                                                                               \
    }
#else
// The host transposes through a plain array: element (i, j) of the result is element (j, i) of the input.
#define MMI_TRANSPOSE4(m)                                                                                              \
    {                                                                                                                  \
        float in_[4][4], out_[4][4];                                                                                   \
        __builtin_memcpy(in_, (m), sizeof(in_));                                                                       \
        for (int i_ = 0; i_ < 4; i_++)                                                                                 \
            for (int j_ = 0; j_ < 4; j_++)                                                                             \
                out_[i_][j_] = in_[j_][i_];                                                                            \
        __builtin_memcpy((m), out_, sizeof(out_));                                                                     \
    }
#endif /* EE_INLINE_ASM */

// PORT: PS2-only VU0 inline asm (row 3 = m * v: translate in the matrix's own frame).
static inline void Translate_9CB8(sMat_9CB8* m, const t4Vector& v)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        "lqc2      $vf4, 0x0(%0)\n"
        "lqc2      $vf5, 0x10(%0)\n"
        "lqc2      $vf6, 0x20(%0)\n"
        "lqc2      $vf7, 0x30(%0)\n"
        "lqc2      $vf8, %1\n"
        "vmulax.xyzw ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw $vf12, $vf7, $vf8w\n"
        "sqc2      $vf12, 0x30(%0)\n"
        :
        : "r"(m), "m"(v)
        : "memory");
#else
    m->r[3].x = m->r[0].x * v.x + m->r[1].x * v.y + m->r[2].x * v.z + m->r[3].x * v.w;
    m->r[3].y = m->r[0].y * v.x + m->r[1].y * v.y + m->r[2].y * v.z + m->r[3].y * v.w;
    m->r[3].z = m->r[0].z * v.x + m->r[1].z * v.y + m->r[2].z * v.z + m->r[3].z * v.w;
    m->r[3].w = m->r[0].w * v.x + m->r[1].w * v.y + m->r[2].w * v.z + m->r[3].w * v.w;
#endif /* EE_INLINE_ASM */
}

static inline sMat_9CB8 Mul_9CB8(const sMat_9CB8& a, const sMat_9CB8& b)
{
    sMat_9CB8 d;
    MulMat_9CB8(&d, &a, &b);
    return d;
}

static inline sMat3_9CB8 ToMat3_9CB8(const sMat_9CB8& m)
{
    sMat3_9CB8 r;
    r.m[0][0] = m.r[0].x;
    r.m[0][1] = m.r[0].y;
    r.m[0][2] = m.r[0].z;
    r.m[1][0] = m.r[1].x;
    r.m[1][1] = m.r[1].y;
    r.m[1][2] = m.r[1].z;
    r.m[2][0] = m.r[2].x;
    r.m[2][1] = m.r[2].y;
    r.m[2][2] = m.r[2].z;
    return r;
}

static inline float Clamp_9CB8(float v, float lo, float hi)
{
    if (v >= lo) {
        return MinOf(v, hi);
    }
    return lo;
}

// Rotates R about axis by angle, keeping its translation: R = Rot(axis, angle, t) * R'.
static inline void RotateAxis_9CB8(sMat_9CB8* R, const t4Vector* axis, float angle)
{
    sMat_9CB8 old = *R;
    t4Vector t = old.r[3];
    old.r[3] = t4vect_Origin;
    float s;
    float c;
    fSinCos(&s, &c, angle);
    float one = 1.0f;
    float k = one - c;
    float x = axis->x;
    float y = axis->y;
    float z = axis->z;
    float tx = k * x;
    float ty = k * y;
    float tz = k * z;
    float sx = s * x;
    float sy = s * y;
    float sz = s * z;
    SetColsR_9CB8(R, tx * x + c, tx * y + sz, tx * z - sy, 0.0f,
                 ty * x - sz, ty * y + c, ty * z + sx, 0.0f,
                 tz * x + sy, tz * y - sx, tz * z + c, 0.0f,
                 0.0f, 0.0f, 0.0f, one);
    R->r[3] = t;
    MulMat_9CB8(R, R, &old);
}

/**
 * Adds a sun term to the fourth (w) components of irradiance set @p out: a fixed lobe of coefficients turned toward the
 * sun as seen from the camera.
 *
 * Ten w coefficients are set to a fixed lobe (0.4954, 0, D_004A43C0[0], -1.48625, 0, 0, 0, 0.20467, 0, 0). The camera
 * position comes from the graphics manager's view (virtual slot 35, cPS2GraphicsMan_GetView__FPv); the direction from
 * it to *@p sunp gives an elevation (func_0031C228) and an azimuth (from func_0031C128 against the x axis). A rotation
 * built from them (translate to the eye, rotate about y by -elevation and z by -azimuth, then a fixed axis swap held in
 * the function-static cIrradiance_addSunTerm_axisSwapMatrix, set up on first use with guard cIrradiance_addSunTerm_initFlag) is reduced to 3 x 3 and applied to the
 * lobe by func_00389840; the result times @p scale * 0.7500066 is added with cIrradiance_addScaledW. cIrradiance_buildDefault calls it.
 *
 * @param out  the set to add to
 * @param sunp  the sun position
 * @param scale  factor for the sun term
 */
// PORT: hand-written MMI 4x4 transpose (MMI_TRANSPOSE4: lq/pextlw/pextuw/pcpyld/pcpyud/sq, no gcc 2.95 pattern;
// retail's registers differ per call site, so an operand asm) plus VU0 macro asm; a port replaces them with a plain
// C transpose and C vector math.
void cIrradiance::addSunTerm(t4Vector* out, void* sunp, float scale)
{
    t4Vector* sun = (t4Vector*)sunp;
    t4Vector prm[10];
    prm[0].w = 0.495416f;
    prm[1].w = 0.0f;
    prm[2].w = D_004A43C0[0];
    prm[3].w = -1.48625f;
    prm[4].w = 0.0f;
    prm[5].w = 0.0f;
    prm[6].w = 0.0f;
    prm[7].w = 0.20466559f;
    prm[8].w = 0.0f;
    prm[9].w = 0.0f;
    cPS2GraphicsMan* mgr = (cPS2GraphicsMan*)cGraphicsMan_TheGraphicsMan_9CB8;
    sMat_9CB8 cam = *(sMat_9CB8*)mgr->GetView();
    t4Vector eye = Vec4Scale(GetPos_9CB8(cam), -1.0f);
    MMI_TRANSPOSE4(&cam);
    eye = MulVec_9CB8(&cam, eye);
    eye.w = 1.0f;
    t4Vector sunDir = Vec4Normalize(Vec4Sub(*sun, eye));
    float z = sunDir.z;
    sunDir.z = 0.0f;
    float len = Vec4Length(sunDir);
    float elev = -func_0031C228(z / len);
    float azim;
    if (0.0f < len) {
        float normProduct = SqrtF(Vec4Dot(sunDir, sunDir) * Vec4Dot(t4vect_XAxis, t4vect_XAxis));
        if (normProduct < 0.001f) {
            azim = 0.0f;
        } else {
            azim = 1.5707964f -
                   func_0031C128(Clamp_9CB8(Vec4Dot(sunDir, t4vect_XAxis) / normProduct, -1.0f, 1.0f));
        }
        if (sunDir.y < 0.0f) {
            azim = 6.2831855f - azim;
        }
    } else {
        azim = 0.0f;
    }
    sMat_9CB8 sunFrame = t4mat_Identity_9CB8;
    Translate_9CB8(&sunFrame, eye);
    RotateAxis_9CB8(&sunFrame, &t4vect_YAxis, -elev);
    RotateAxis_9CB8(&sunFrame, &t4vect_ZAxis, -azim);
    MMI_TRANSPOSE4(&sunFrame);
    // NOTE: cIrradiance_addSunTerm_axisSwapMatrix is a function-static matrix and cIrradiance_addSunTerm_initFlag its first-use guard.
    if (cIrradiance_addSunTerm_initFlag == 0) {
        SetCols_9CB8(&cIrradiance_addSunTerm_axisSwapMatrix, 0.0f, -1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f,
                     1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f);
        cIrradiance_addSunTerm_initFlag = 1;
    }
    sMat_9CB8 basisRotation = Mul_9CB8(cIrradiance_addSunTerm_axisSwapMatrix, sunFrame);
    sMat3_9CB8 rotation3x3 = ToMat3_9CB8(basisRotation);
    func_00389840(prm, &rotation3x3, 3, 3);
    ((cIrradiance*)out)->addScaledW((cIrradiance*)prm, scale * 0.75000656f);
}
#endif

//100%
INCLUDE_ASM("render/irradiance", testSpotLightReach);
#ifdef SKIP_ASM
/**
 * Tests whether @p point is inside a spot light's radius; if so returns true with the unit direction to the light, the
 * distance, its inverse and the cosine against the light's direction.
 *
 * The light position is at +0x38 and the radius at +0x1C; returns false when the point is farther than the radius. When
 * the point is exactly at the light the direction stays zero and the distance and inverse are 1. @p planeD gets minus
 * the dot product of the direction with the light's direction (+0x2C), i.e. the cosine of the point's angle off the
 * beam. cIrradiance_addWorldLight calls it for type 1 lights.
 *
 * @param point  the lit point
 * @param n  receives the unit direction from the point to the light (w = 1)
 * @param forceSrc  the light
 * @param dist  receives the distance
 * @param inv  receives 1 / distance
 * @param planeD  receives the cosine against the light's direction
 * @return true when the point is within the radius
 */
extern "C" bool testSpotLightReach(float* point, float* n, tLightRecord* forceSrc, float* dist, float* inv, float* planeD)
{
    float length;
    float k;
    float dx = forceSrc->m_fvWorldPos[0] - point[0];
    float dy = forceSrc->m_fvWorldPos[1] - point[1];
    float radius = forceSrc->m_fMaxDistance;
    float dz = forceSrc->m_fvWorldPos[2] - point[2];
    float distSq = dx * dx + dy * dy + dz * dz;
    if (radius * radius < distSq) {
        return false;
    }
    if (distSq != 0.0f) {
        length = SqrtF(distSq);
        k = 1.0f / length;
    } else {
        k = 1.0f;
        length = k;
    }
    dx *= k;
    dy *= k;
    dz *= k;
    *planeD = -(dx * forceSrc->m_fvDirection[0] + dy * forceSrc->m_fvDirection[1] + dz * forceSrc->m_fvDirection[2]);
    *dist = length;
    *inv = k;
    n[0] = dx;
    n[1] = dy;
    n[2] = dz;
    n[3] = 1.0f;
    return true;
}
#endif

//100%
INCLUDE_ASM("render/irradiance", testPointLightReach);
#ifdef SKIP_ASM
/**
 * Tests whether @p point is inside a point light's radius; if so returns true with the unit direction to the light, the
 * distance and its inverse.
 *
 * The light position is at +0x38 and the radius at +0x1C; returns false when the point is farther than the radius.
 * Unlike testSpotLightReach there is no check for a zero distance before dividing. cIrradiance_addWorldLight calls it for type 2 lights.
 *
 * @param point  the lit point
 * @param n  receives the unit direction from the point to the light (w = 1)
 * @param forceSrc  the light
 * @param dist  receives the distance
 * @param inv  receives 1 / distance
 * @return true when the point is within the radius
 */
extern "C" bool testPointLightReach(float* point, float* n, tLightRecord* forceSrc, float* dist, float* inv)
{
    float dx = forceSrc->m_fvWorldPos[0] - point[0];
    float dy = forceSrc->m_fvWorldPos[1] - point[1];
    float radius = forceSrc->m_fMaxDistance;
    float dz = forceSrc->m_fvWorldPos[2] - point[2];
    float distSq = dx * dx + dy * dy + dz * dz;
    if (radius * radius < distSq) {
        return false;
    }
    float length;
    length = SqrtF(distSq);
    *dist = length;
    float k = 1.0f / length;
    *inv = k;
    dy *= k;
    dz *= k;
    dx *= k;
    n[3] = 1.0f;
    n[0] = dx;
    n[1] = dy;
    n[2] = dz;
    return true;
}
#endif

//100%
INCLUDE_ASM("render/irradiance", cIrradiance_addWorldLight);
#ifdef SKIP_ASM
static inline float powgen_38A6A8(float x, int n)
{
    if (x == 0.0f)
        return 0.0f;
    if (n < 0) {
        n = -n;
        x = 1.0f / x;
    }
    float r = 1.0f;
    while (n != 0) {
        if (n & 1)
            r *= x;
        n >>= 1;
        x *= x;
    }
    return r;
}

static inline float powi_38A6A8(float x, int n)
{
    switch (n) {
    case 0:
        return 1.0f;
    case 1:
        return x;
    case 2:
        return x * x;
    case 3:
        return x * x * x;
    case 4:
        return x * x * x * x;
    }
    return powgen_38A6A8(x, n);
}

static inline float fade_38A6A8(tLightRecord* s, float dist)
{
    if (s->m_fMaxDistance < 5000.0f || dist <= 3750.0f)
        return 1.0f;
    return 1.0f - (dist - 3750.0f) * 0.0008f;
}

static inline float curve_38A6A8(tLightRecord* s, float t)
{
    int c = s->m_cDecayRate;
    t *= 100.0f;
    if (t < 1.0f) {
        switch (c) {
        case 1:
            return t;
        case 2:
            return t * t;
        case 3:
            return t * t * t;
        }
    }
    return 1.0f;
}

static inline float clamp_38A6A8(float x, float hi)
{
    return x >= 0.0f ? MinOf(x, hi) : 0.0f;
}

/**
 * Adds one world light's contribution at @p point to irradiance set @p self.
 *
 * Type (+0x10, eNEWLightType) eNEWLight_Directional adds nothing. eNEWLight_Spot: testSpotLightReach gives the direction,
 * distance and beam cosine; nothing is added outside the radius or when the cosine is below the inner limit (+0x60).
 * The strength (+0x14) is shaped by the falloff curve (+0x64: 1, 2 or 3 for (100 / distance) to that power once the
 * distance passes 100), a fade from 3750 to 5000 units for lights whose radius is at least 5000, and the beam term (the
 * cosine to the power +0x65 above the outer limit +0x5C, a linear ramp between the limits), then clamped to 0..5.
 * eNEWLight_Point: testPointLightReach, the same without the beam term. The light's colour (+0x20, which the C calls dir)
 * times that factor is added from the light's direction with cIrradiance_addLightFromDirection. cWorldLightMan_IntersectLights1 and
 * cRider_SetRiderLights call it.
 *
 * @param point  the lit point
 * @param forceSrc  the world light
 */
void cIrradiance::addWorldLight(float* point, tLightRecord* forceSrc)
{
    t4Vector n;
    t3Vector out;
    float dist;
    float inv;
    float planeD;
    float k;
    float fade;

    switch (forceSrc->m_eLightType) {
    case eNEWLight_Directional:
        break;
    case eNEWLight_Spot:
        if (!testSpotLightReach(point, (float*)&n, (tLightRecord*)forceSrc, &dist, &inv, &planeD))
            return;
        if (!(planeD >= forceSrc->mSpotOuterCos))
            return;
        fade = fade_38A6A8(forceSrc, dist);
        k = curve_38A6A8(forceSrc, inv) * forceSrc->m_fIntensity * fade;
        if (planeD >= forceSrc->mSpotInnerCos)
            k *= powi_38A6A8(planeD, forceSrc->m_cDropOff);
        else {
            k *= powi_38A6A8(forceSrc->mSpotInnerCos, forceSrc->m_cDropOff);
            k *= (planeD - forceSrc->mSpotOuterCos) / (forceSrc->mSpotInnerCos - forceSrc->mSpotOuterCos);
        }
        k = clamp_38A6A8(k, 5.0f);
        {
            float x = forceSrc->m_fvColor[0] * k;
            float y = forceSrc->m_fvColor[1] * k;
            float z = forceSrc->m_fvColor[2] * k;
            out.x = x;
            out.y = y;
            out.z = z;
        }
        addLightFromDirection((float*)&n, &out);
        break;
    case eNEWLight_Point:
        if (!testPointLightReach(point, (float*)&n, (tLightRecord*)forceSrc, &dist, &inv))
            return;
        fade = fade_38A6A8(forceSrc, dist);
        k = curve_38A6A8(forceSrc, inv) * forceSrc->m_fIntensity * fade;
        k = clamp_38A6A8(k, 5.0f);
        out.x = forceSrc->m_fvColor[0] * k;
        out.y = forceSrc->m_fvColor[1] * k;
        out.z = forceSrc->m_fvColor[2] * k;
        addLightFromDirection((float*)&n, &out);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("render/irradiance", cIrradianceDataBase_Get);
#ifdef SKIP_ASM
/**
 * Returns irradiance entry @p i of the irradiance database (mIrradianceArray), clamping @p i to the last entry
 * (mNumItem - 1).
 *
 * cIrradiance_buildDefault and cIrradianceDataBase_Get1 call it.
 *
 * @param i  the entry index
 * @return the entry
 */
cIrradiance* cIrradianceDataBase::Get(int i)
{
    int count = mNumItem;
    if (i >= count) {
        i = count - 1;
    }
    return &mIrradianceArray[i];
}
#endif

//100%
INCLUDE_ASM("render/irradiance", cIrradianceDataBase_Get1);
#ifdef SKIP_ASM
extern "C" int cIrradianceDataBase_GetIDByName(cIrradianceDataBase* self, const char* name);

/**
 * Returns the irradiance entry named @p name: cIrradianceDataBase_Get with the index from cIrradianceDataBase_GetIDByName (entry
 * 0 when the name is unknown).
 *
 * The front-end rider lighting (cFERider_render) looks up each rider's entry by name with it.
 *
 * @param name  the entry name
 * @return the entry
 */
cIrradiance* cIrradianceDataBase::Get1(const char* name)
{
    return Get(GetIDByName(name));
}
#endif

//100%
INCLUDE_ASM("render/irradiance", cIrradianceDataBase_GetIDByName);
#ifdef SKIP_ASM
/**
 * Looks up an irradiance entry by name.
 *
 * Compares @p name with strcmp (strcmp) against each 8-byte name entry of the table at +0xC, for the count at
 * +0x4. Returns 0 (the first entry) when nothing matches, as On Tour does. cSectionMan_setSky uses it for the sky
 * irradiance sets ("APBR1".."EPBR1").
 *
 * @param name  the irradiance name
 * @return the entry's index, or 0 when the name is unknown
 */
int cIrradianceDataBase::GetIDByName(const char* name)
{
    int i;
    for (i = 0; i < mNumItem; i++) {
        if (strcmp(name, mIrradianceNames + (i << 3)) == 0) {
            return i;
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("render/irradiance", cIrradianceDataBase_Load);
#ifdef SKIP_ASM
extern "C" void* FILE_load(const char* name, int flags);
extern "C" void* func_0041605C(void* dst, const void* src, int n);

/**
 * Loads the irradiance database from "data/worlds/irr.dat" into its own entry and sample arrays.
 *
 * The file holds a count n, then n 8-byte entries and n 0xA0-byte samples; they are copied into new
 * "IrradianceNames" (+0xC) and "IrradianceArray" (+0x8) blocks, n goes to +0x4 and the loaded file is freed,
 * leaving +0x0 pointing at the freed block.
 */
void cIrradianceDataBase::Load()
{
    int* file = (int*)FILE_load("data/worlds/irr.dat", 0x100);
    mData = (char*)file;
    int n = file[0];
    char* src = (char*)(file + 1);
    int indexSize = n * 8;
    int sampleSize = n * 160;
    mNumItem = n;
    mIrradianceNames = (char*)operator_new(indexSize, "IrradianceNames", 0, 0);
    char* src2 = src + indexSize;
    mIrradianceArray = (cIrradiance*)operator_new(sampleSize, "IrradianceArray", 0x2000000, 0);
    func_0041605C(mIrradianceNames, src, indexSize);
    func_0041605C(mIrradianceArray, src2, sampleSize);
    if ((int*)mData != 0) {
        cMemMan_free((int*)mData);
    }
}
#endif

//100%
INCLUDE_ASM("render/irradiance", cIrradianceDataBase_Purge);
#ifdef SKIP_ASM
/**
 * Frees the irradiance database's loaded arrays when it holds any items.
 *
 * When the word at +0x4 is non-zero it frees the blocks at +0xC and +0x8 with cMemMan_free, then zeroes +0xC, +0x8 and
 * +0x4. Callers: cRealFE_purge and cGame_purge.
 */
void cIrradianceDataBase::Purge()
{
    if (mNumItem != 0) {
        if (mIrradianceNames != 0) {
            cMemMan_free(mIrradianceNames);
        }
        if (mIrradianceArray != 0) {
            cMemMan_free(mIrradianceArray);
        }
        mIrradianceNames = 0;
        mIrradianceArray = 0;
        mNumItem = 0;
    }
}
#endif
