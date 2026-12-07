/**
 * @file particles.cpp
 * Particles on the CPU: chain 4's programs (VU1.md §4.4; RENDERER3D.md "S6 results") as screen-aligned sprites.
 *
 * On the PS2 the EE uploads the emitter (tParticleEmitter, 21 qw) and, for the dynamic emitters, a ring of
 * sub-emitter snapshots; VU1 generates every particle each frame from per-stream random seeds and kicks one GS
 * SPRITE per particle (the seeded GIF tag: PRIM 0x56 = sprite, flat, textured, blended, unfogged; ST RGBAQ XYZ2 ST
 * XYZ2). This file runs the same per-particle arithmetic and queues each sprite as two triangles with the draw
 * state the PS2 queues ([F] for the formulas read in the listings, [G] where marked).
 */

#include <string.h>

#include "framepace.h"
#include "pcgraphicsman.h"
#include "gfxslots.h"
#include "charcache.h"
#include "../plat/hostlog.h"
#include "render/particle.h"
#include "visualfx/snowbox.h"
#include "visualfx/fog.h"

extern int cRenderToggles_m_DisableStaticEmitters;     // the debug menu's "Disable Static Emitters"
extern int cRenderToggles_m_DisableDynamicEmitters;    // ... "Disable Dynamic Emitters"

namespace {

/** The program a dynamic emitter runs (RenderDynamicParticleEmitter: 0x510; ...1: 0xA00, avalanche 0xF10). */
enum ePtKind { kPtStatic = 0, kPtDynamic = 1, kPtDynamicColour = 2 };

/**
 * VU1's R register: RINIT keeps the source's 23 mantissa bits under exponent 0 (a float in [1, 2)); RNEXT steps a
 * 23-bit LFSR (bits 4 and 22 fed back into bit 0) and returns the new value [G: the feedback taps are PCSX2's
 * documented behaviour, not checked on hardware; only the particles' scatter depends on them].
 */
struct sVuRandom {
    unsigned int mR;
    /** RINIT from @p seed's bits. */
    void init(float seed)
    {
        unsigned int b;
        memcpy(&b, &seed, 4);
        mR = 0x3F800000u | (b & 0x7FFFFFu);
    }
    /** RNEXT: @return the next value in [1, 2). */
    float next()
    {
        unsigned int x = (mR >> 4) & 1, y = (mR >> 22) & 1;
        mR = 0x3F800000u | (((mR << 1) ^ x ^ y) & 0x7FFFFFu);
        float f;
        memcpy(&f, &mR, 4);
        return f;
    }
};

/** One random stream of the static program: RINIT from the stored value, RNEXT, the result is the next value. */
static float NextStream(float* value)
{
    sVuRandom r;
    r.init(*value);
    *value = r.next();
    return *value;
}

/**
 * The programs' motion term: g(a) = -0.73 a + 0.113 a^2 with a <= 2.7 (a fit of e^-a - 1); a particle is at
 * X + F a + (F - V) g(a).
 */
static float Damping(float a)
{
    if (a > 2.7f)
        a = 2.7f;
    return -0.73f * a + 0.113f * a * a;
}

/** Clamps @p c to 0 .. @p hi (the programs' MAX with 0 and MINI with I). */
static float Clampf(float c, float hi)
{
    return c < 0.0f ? 0.0f : (hi < c ? hi : c);
}

/** GfxSetParticleAlphaClamp's flag: 1 while the static emitters drawn are SSX Tricky's (pc/tracks/particles.cpp). */
static int sClampAlpha;

/** The sprite sink: the screen transform, the size rule and the output vertices of one emitter's draw. */
struct sPtSink {
    t4Matrix mScreenWorld;          ///< world -> pixels times w (the host's view x screen)
    float mFocalX, mFocalY;         ///< pixels per world unit at depth 1 (qw 6 x qw 4 on the PS2 [G])
    float mMaxHalf;                 ///< the half-size clamp in pixels: 64 (0x0, 0x510) or 128 (0xA00)
    int mFlip;                      ///< 1: UpperUV at centre + half (0xA00 / 0x510); 0: at centre - half (0x0)
    float mU0, mV0, mU1, mV1;       ///< UpperUV, LowerUV
    sGfxVertex* mOut;
    int mUsed, mMax;
    int mClipped;

    /**
     * One particle: @p p (world) through the transform; dropped when the centre is outside the guard band (CLIPW
     * against the 2048-pixel window and the near / far planes); else a w-scaled rectangle of half-size min(size x
     * focal / w, clamp) with the emitter's UVs and the flat colour. @return 1 if queued
     */
    int emit(float x, float y, float z, float size, const float* rgba)
    {
        const t4Matrix& m = mScreenWorld;
        float sx = m.row[0].x * x + m.row[1].x * y + m.row[2].x * z + m.row[3].x;
        float sy = m.row[0].y * x + m.row[1].y * y + m.row[2].y * z + m.row[3].y;
        float sz = m.row[0].z * x + m.row[1].z * y + m.row[2].z * z + m.row[3].z;
        float sw = m.row[0].w * x + m.row[1].w * y + m.row[2].w * z + m.row[3].w;
        if (sw <= 0.0f || mUsed + 6 > mMax) {
            mClipped++;
            return 0;
        }
        float px = sx / sw, py = sy / sw;
        if (sz < 0.0f || sz > sw || px < 320.0f - 1024.0f || px > 320.0f + 1024.0f || py < 224.0f - 1024.0f ||
            py > 224.0f + 1024.0f) {
            mClipped++;
            return 0;
        }
        float hx = size * mFocalX / sw, hy = size * mFocalY / sw;
        hx = hx < 0.0f ? -hx : hx;
        hy = hy < 0.0f ? -hy : hy;
        hx = (hx < mMaxHalf ? hx : mMaxHalf) * sw;
        hy = (hy < mMaxHalf ? hy : mMaxHalf) * sw;
        // The GS sprite's two corners: (centre - half) and (centre + half); UpperUV at one, LowerUV at the other.
        float x0 = sx - hx, y0 = sy - hy, x1 = sx + hx, y1 = sy + hy;
        float ua = mFlip ? mU1 : mU0, va = mFlip ? mV1 : mV0, ub = mFlip ? mU0 : mU1, vb = mFlip ? mV0 : mV1;
        int a = (int)rgba[3];
        unsigned char c[4] = {(unsigned char)(int)rgba[0], (unsigned char)(int)rgba[1], (unsigned char)(int)rgba[2],
                              (unsigned char)a};
        float cx[4] = {x0, x1, x0, x1}, cy[4] = {y0, y0, y1, y1};
        float cu[4] = {ua, ub, ua, ub}, cv[4] = {va, va, vb, vb};
        static const int kOrder[6] = {0, 1, 2, 1, 3, 2};
        for (int i = 0; i < 6; i++) {
            int k = kOrder[i];
            sGfxVertex* v = &mOut[mUsed++];
            v->mX = cx[k] / (kGfxScreenWidth * 0.5f) - sw;
            v->mY = sw - cy[k] / (kGfxScreenHeight * 0.5f);
            v->mZ = sw - sz;
            v->mW = sw;
            v->mU = cu[k], v->mV = cv[k];
            v->mR = c[0], v->mG = c[1], v->mB = c[2], v->mA = c[3];
        }
        return 1;
    }
};

/**
 * Round FX1: the state an fx keeps of a particle draw (sGfxFx, GfxFxEval); a dynamic emitter's is followed by its
 * ring: mNum positions, mNum velocities (t4Vector) and, for 0xA00, mNum colours (tPackedRGBA).
 */
struct sPtFxHead {
    int mKind;                      ///< ePtKind
    int mNum, mWrap;                ///< dynamic: m_numSubEmitters, m_subEmitterId + 1 (the newest entry)
    float mFocalX, mFocalY;         ///< sPtSink's
    int mClampAlpha;                ///< static: GfxSetParticleAlphaClamp's value at the draw
    int mPad[2];
    tParticleEmitter mEmitter;
};

}  // namespace

/**
 * RenderParticleEmitter's particles (see there) of @p e into @p sink. Round FX1: shared with GfxFxEval, which runs it
 * at a picture's EndTime. @p clampAlpha (GfxSetParticleAlphaClamp): the alpha clamped to 0..255 as RGB is.
 * @return the live particles
 */
static int StaticLoop(const tParticleEmitter& e, sPtSink& sink, int clampAlpha)
{
    int blur = e.NumBlur > 1 ? e.NumBlur : 1;
    float sLife = e.SeedLife, sV0 = e.SeedV0, sV1 = e.SeedV1, sV2 = e.SeedV2, sC0 = e.SeedC0, sC1 = e.SeedC1;
    float sX0 = e.SeedX0, sX1 = e.SeedX1, sSize = e.SeedSize;
    float age = e.EndTime;
    int alive = 0;
    for (int i = 0; i < e.NumParticles; i++) {
        float rLife = NextStream(&sLife), rV0 = NextStream(&sV0), rC0 = NextStream(&sC0);
        float rV1 = NextStream(&sV1), rV2 = NextStream(&sV2), rX0 = NextStream(&sX0), rX1 = NextStream(&sX1);
        float rC1 = NextStream(&sC1), rSize = NextStream(&sSize);
        float life = e.Life0 + e.LifeR * rLife;
        if (age - life < 0.0f) {
            float fi = (float)i;
            float X[3] = {e.X0.x + e.Xi.x * fi + e.Xr0.x * rX0 + e.Xr1.x * rX1,
                          e.X0.y + e.Xi.y * fi + e.Xr0.y * rX0 + e.Xr1.y * rX1,
                          e.X0.z + e.Xi.z * fi + e.Xr0.z * rX0 + e.Xr1.z * rX1};
            float D[3] = {e.Force.x - (e.V0.x + e.Vr0.x * rV0 + e.Vr1.x * rV1 + e.Vr2.x * rV2),
                          e.Force.y - (e.V0.y + e.Vr0.y * rV0 + e.Vr1.y * rV1 + e.Vr2.y * rV2),
                          e.Force.z - (e.V0.z + e.Vr0.z * rV0 + e.Vr1.z * rV1 + e.Vr2.z * rV2)};
            float size = e.Size0 + e.SizeR * rSize + e.SizeFinalDelta * age / life;
            float col[4] = {e.C0.x + e.Cr0.x * rC0 + e.Ct.x * age + e.Cr1.x * rC1,
                            e.C0.y + e.Cr0.y * rC0 + e.Ct.y * age + e.Cr1.y * rC1,
                            e.C0.z + e.Cr0.z * rC0 + e.Ct.z * age + e.Cr1.z * rC1,
                            e.C0.w + e.Cr0.w * rC0 + e.Ct.w * age + e.Cr1.w * rC1};
            float baseA = col[3];
            for (int k = 0; k < 3; k++)
                col[k] = Clampf(col[k], 255.0f);
            alive++;
            float a = age, fade = 1.0f;
            for (int b = blur; b > 0; b--) {
                float g = Damping(a);
                col[3] = clampAlpha ? Clampf(baseA * fade, 255.0f) : baseA * fade;
                if (sink.emit(X[0] + e.Force.x * a + D[0] * g, X[1] + e.Force.y * a + D[1] * g,
                              X[2] + e.Force.z * a + D[2] * g, size, col))
                    fade -= e.BlurAlpha;        // in the kick path's delay slot: a culled copy keeps the alpha
                a -= e.BlurStep;
                if (a < 0.0f)
                    break;
            }
        }
        age -= e.TimeStep;
        if (age < 0.0f)
            break;
    }
    return alive;
}

/**
 * dynamicParticles' particles (see there): emitter @p e's ring of @p n sub-emitters (@p wrap: m_subEmitterId + 1, the
 * newest) into @p sink. Round FX1: shared with GfxFxEval, which runs it with every age less @p ageShift (0: the
 * game's picture), and skips the particles not born yet (age < 0). @return the live particles
 */
static int DynamicLoop(const tParticleEmitter& e, int n, int wrap, const t4Vector* positions,
                       const t4Vector* velocities, const tPackedRGBA* colours, int kind, float ageShift, sPtSink& sink)
{
    int step = e.NumParticles / n;
    float fstep = (float)step;
    int perSub = step > 1 ? step : 1;
    int blur = e.NumBlur > 1 ? e.NumBlur : 1;
    float colHi = kind == kPtDynamicColour ? 128.0f : 255.0f;
    int alive = 0;
    for (int g = 0; g < n; g++) {
        int k = ((g + wrap) % n + n) % n;
        int k1 = g + 1 < n ? ((g + 1 + wrap) % n + n) % n : k;
        float age = (float)(g * step) * e.TimeStep - ageShift;
        const t4Vector& p0 = positions[k];
        const t4Vector& p1 = positions[k1];
        const t4Vector& v0 = velocities[k];
        const t4Vector& v1 = velocities[k1];
        if (v0.w - 1.0f < 0.0f)
            continue;
        float c0[4] = {1.0f, 1.0f, 1.0f, 1.0f}, c1[4] = {1.0f, 1.0f, 1.0f, 1.0f};
        if (colours) {
            const unsigned char* a = (const unsigned char*)&colours[k];
            const unsigned char* b = (const unsigned char*)&colours[k1];
            for (int i = 0; i < 4; i++)
                c0[i] = a[i] * (1.0f / 255.0f), c1[i] = b[i] * (1.0f / 255.0f);
        }
        sVuRandom R;
        R.init(v0.w);
        float t = 0.0f;
        for (int j = 0; j < perSub; j++, age += e.TimeStep, t += 1.0f / fstep) {
            float r[10];
            for (int i = 1; i <= 9; i++)
                r[i] = R.next();
            float u = 1.0f - t;
            float life = e.Life0 + e.LifeR * r[9];
            if (age - life >= 0.0f || (ageShift > 0.0f && age < 0.0f))
                continue;
            float X[3] = {p0.x * u + p1.x * t + e.X0.x + e.Xi.x * age + e.Xr0.x * r[1] + e.Xr1.x * r[2],
                          p0.y * u + p1.y * t + e.X0.y + e.Xi.y * age + e.Xr0.y * r[1] + e.Xr1.y * r[2],
                          p0.z * u + p1.z * t + e.X0.z + e.Xi.z * age + e.Xr0.z * r[1] + e.Xr1.z * r[2]};
            float D[3];
            const float* F = &e.Force.x;
            const float* W0 = &e.V0.x;
            const float* Wr0 = &e.Vr0.x;
            const float* Wr1 = &e.Vr1.x;
            const float* Wr2 = &e.Vr2.x;
            const float* q0 = &v0.x;
            const float* q1 = &v1.x;
            for (int i = 0; i < 3; i++)
                D[i] = F[i] - (q0[i] * u + q1[i] * t + W0[i] + Wr0[i] * r[3] + Wr1[i] * r[4] + Wr2[i] * r[5]);
            const float* C0 = &e.C0.x;
            const float* Cr0 = &e.Cr0.x;
            const float* Cr1 = &e.Cr1.x;
            const float* Ct = &e.Ct.x;
            float col[4];
            for (int i = 0; i < 4; i++) {
                float sub = colours ? c0[i] * u + c1[i] * t : 1.0f;
                col[i] = C0[i] * sub + Cr0[i] * r[6] + Ct[i] * age + Cr1[i] * r[7];
            }
            for (int i = 0; i < 3; i++)
                col[i] = Clampf(col[i], colHi);
            float baseA = col[3] < 0.0f ? 0.0f : col[3];
            float size = e.Size0 + e.SizeR * r[8] + e.SizeFinalDelta * age / life;
            alive++;
            float a = age, fade = 1.0f;
            for (int b = blur; b > 0; b--) {
                float gd = Damping(a);
                col[3] = baseA * fade;
                sink.emit(X[0] + e.Force.x * a + D[0] * gd, X[1] + e.Force.y * a + D[1] * gd,
                          X[2] + e.Force.z * a + D[2] * gd, size, col);
                fade -= e.BlurAlpha;
                a -= e.BlurStep;
                if (a < 0.0f)
                    break;
            }
        }
    }
    return alive;
}

/**
 * RenderParticleEmitter (slot 82; cPS2GraphicsMan::RenderParticleEmitter, program 0x0). The PS2 pushes the draw
 * state with program 4, alpha-sort 2, word 2 bits 10-28 cleared and layer 7, queues the emitter and pops. Per
 * particle i (age = EndTime - i TimeStep, newest last; the loop ends after the first negative age): each seed stream
 * steps once; life = Life0 + LifeR r; X = X0 + Xi i + Xr0 r + Xr1 r; V = V0 + Vr0 r + Vr1 r + Vr2 r; alive while
 * age < life: size = Size0 + SizeR r + SizeFinalDelta age / life, colour = C0 + Cr0 r + Ct age + Cr1 r (RGB 0..255),
 * and max(NumBlur, 1) copies at ages a = age, age - BlurStep, ... (>= 0) at X + F a + (F - V) g(a), alpha times
 * 1, 1 - BlurAlpha, ...
 */
void cPCGraphicsMan::RenderParticleEmitter(const tParticleEmitter& e)
{
    GFX_SLOT("RenderParticleEmitter", "%p", (const void*)&e);
    if (cRenderToggles_m_DisableStaticEmitters != 0 || !GfxEffectsEnabled())
        return;
    double t0 = GfxNowMs();
    sDrawState* ds = m_pCurrentDrawState;
    sDrawState saved = *ds;
    ds->m_bitGroups[0] = (ds->m_bitGroups[0] & ~0x3C0u) | 0x100u;
    ds->m_bitGroups[3] &= 0xC0000000u;
    ds->m_bitGroups[1] = (ds->m_bitGroups[1] & ~3u) | 2u;
    ds->m_bitGroups[2] &= 0xE00003FFu;
    ds->m_bitGroups[2] = (ds->m_bitGroups[2] & ~0x3E0u) | 0xE0u;

    int blur = e.NumBlur > 1 ? e.NumBlur : 1;
    int maxVerts = (e.NumParticles > 0 ? e.NumParticles : 1) * blur * 6;
    if (maxVerts > 600000)
        maxVerts = 600000;
    sPtSink sink;
    sink.mScreenWorld = screenWorld();
    sink.mFocalX = mViewport.mScreen.row[0].x, sink.mFocalY = mViewport.mScreen.row[1].y;
    sink.mMaxHalf = 64.0f;
    sink.mFlip = 0;
    sink.mU0 = e.UpperUV.x, sink.mV0 = e.UpperUV.y, sink.mU1 = e.LowerUV.x, sink.mV1 = e.LowerUV.y;
    sink.mOut = addDraw(maxVerts, !mViewport.mOrthographic);
    sink.mUsed = 0, sink.mMax = sink.mOut ? maxVerts : 0, sink.mClipped = 0;
    if (sink.mOut)
        tagProj(sink.mScreenWorld, mList.mNumDraws - 1);

    if (sink.mOut && GfxPaceKeep()) {           // round FX1: what GfxFxEval needs to run it again
        sPtFxHead h;
        memset(&h, 0, sizeof h);
        h.mKind = kPtStatic, h.mFocalX = sink.mFocalX, h.mFocalY = sink.mFocalY, h.mClampAlpha = sClampAlpha;
        memcpy(&h.mEmitter, &e, sizeof h.mEmitter);
        GfxDrawListAddFx(&mList, kGfxFxParticles, &e, &h, (int)sizeof h, maxVerts);
    }
    int alive = StaticLoop(e, sink, sClampAlpha);
    finishParticles(sink.mOut ? maxVerts : 0, sink.mUsed);
    mStats.mEmitters[0]++;
    mStats.mParticles += alive;
    mStats.mParticleQuads += sink.mUsed / 6;
    *ds = saved;
    mStats.mEffectMs += GfxNowMs() - t0;
}

/**
 * Round R2J: while @p on, RenderParticleEmitter (and its pictures' GfxFxEval) clamps each particle's alpha to 0..255,
 * as SSX Tricky's static particle program does (SLUS_203.26's VU1 code: MAX with 0 and MINI with 255 on all four
 * channels before FTOI0; TRICKY.md). SSX 3's program clamps RGB only: a negative alpha wraps in the GS's byte (the
 * colour's spread and fade can take it below 0), which Tricky's emitters reach. Set by pc/tracks/particles.cpp around
 * its draws; 0 otherwise.
 */
void GfxSetParticleAlphaClamp(int on)
{
    sClampAlpha = on != 0;
}

/** Drops the unused tail of the last draw (@p reserved vertices queued, @p used filled), or the draw when empty. */
void cPCGraphicsMan::finishParticles(int reserved, int used)
{
    if (reserved <= 0 || mList.mNumDraws <= 0)
        return;
    sGfxDraw* d = &mList.mDraws[mList.mNumDraws - 1];
    mList.mNumVertices -= reserved - used;
    if (used == 0)
        mList.mNumDraws--;
    else
        d->mNumVertices = used;
}

/**
 * RenderDynamicParticleEmitter (slot 83, program 0x510) and RenderDynamicParticleEmitter1 (slot 84, 0xA00; the
 * avalanche's 0xF10 is taken as 0xA00 [G]): the PS2 sets program 4 in the current draw state (kept after the call)
 * and sends the ring of sub-emitter snapshots, oldest-first from m_subEmitterId + 1. Sub-emitter g (ring entry k,
 * the next one k1; the last uses itself) spawns step = NumParticles / n particles; its seed is velocity[k].w (< 1:
 * skipped). Particle j: t = j / step, age = (g step + j) TimeStep; nine RNEXTs r1..r9; X = lerp(pos) + X0 + Xi age
 * + Xr0 r1 + Xr1 r2; V = lerp(vel) + V0 + Vr0 r3 + Vr1 r4 + Vr2 r5; colour = C0 x lerp(colour) / 255 + Cr0 r6 + Ct
 * age + Cr1 r7, RGB 0..128 (0xA00; 0x510: C0 + ..., 0..255, the r order taken as 0xA00's [G]); life = Life0 +
 * LifeR r9; size = Size0 + SizeR r8 + SizeFinalDelta age / life; blur copies as the static program.
 */
void cPCGraphicsMan::dynamicParticles(const void* obj, int kind)
{
    const cBaseClass_DynamicEmitter* de = (const cBaseClass_DynamicEmitter*)obj;
    const tParticleEmitter& e = de->m_emitter;
    sDrawState* ds = m_pCurrentDrawState;
    ds->m_bitGroups[0] = (ds->m_bitGroups[0] & ~0x3C0u) | 0x100u;
    ds->m_bitGroups[3] &= 0xC0000000u;
    int n = de->m_numSubEmitters;
    if (n <= 0 || !de->m_positions || !de->m_velocities || !GfxEffectsEnabled())
        return;
    const tPackedRGBA* colours = kind == kPtDynamicColour ? ((const cDynamicColourEmitter*)obj)->m_colours : 0;
    if (kind == kPtDynamicColour && !colours)
        return;
    double t0 = GfxNowMs();
    int step = e.NumParticles / n;
    int perSub = step > 1 ? step : 1;
    int blur = e.NumBlur > 1 ? e.NumBlur : 1;
    int maxVerts = n * perSub * blur * 6;
    if (maxVerts > 600000)
        maxVerts = 600000;
    sPtSink sink;
    sink.mScreenWorld = screenWorld();
    sink.mFocalX = mViewport.mScreen.row[0].x, sink.mFocalY = mViewport.mScreen.row[1].y;
    sink.mMaxHalf = kind == kPtDynamicColour ? 128.0f : 64.0f;
    sink.mFlip = 1;
    sink.mU0 = e.UpperUV.x, sink.mV0 = e.UpperUV.y, sink.mU1 = e.LowerUV.x, sink.mV1 = e.LowerUV.y;
    sink.mOut = addDraw(maxVerts, !mViewport.mOrthographic);
    sink.mUsed = 0, sink.mMax = sink.mOut ? maxVerts : 0, sink.mClipped = 0;
    if (sink.mOut)
        tagProj(sink.mScreenWorld, mList.mNumDraws - 1);

    int wrap = de->m_subEmitterId + 1;
    static int sLog = -2;
    if (sLog == -2) {
        const char* v = GfxGetEnv("SSX3_PT_LOG");
        sLog = v ? 0 : -1;
        for (; v && *v >= '0' && *v <= '9'; v++)
            sLog = sLog * 10 + (*v - '0');
    }
    if (sLog >= 0 && mFrameCount == sLog) {    // debug: the emitter's constants and its newest sub-emitter
        int k = ((wrap % n) + n) % n;
        const unsigned char* c = colours ? (const unsigned char*)&colours[k] : 0;
        HostLog("gfx", "pt kind %d n %d np %d blur %d ts %g end %g st %08x %08x %08x tex %d; C0 %g %g %g %g"
                " Cr0 %g %g %g %g Cr1 %g %g %g %g Ct %g %g %g %g; size %g %g %g life %g %g;"
                " F %g %g %g V0 %g %g %g X0 %g %g %g;"
                " sub pos %g %g %g vel %g %g %g w %g col %d %d %d %d", kind, n, e.NumParticles, e.NumBlur, e.TimeStep,
                e.EndTime, ds->m_bitGroups[0], ds->m_bitGroups[1], ds->m_bitGroups[2], ds->m_textureState.m_texid[0],
                e.C0.x, e.C0.y, e.C0.z, e.C0.w, e.Cr0.x, e.Cr0.y, e.Cr0.z, e.Cr0.w, e.Cr1.x, e.Cr1.y, e.Cr1.z, e.Cr1.w,
                e.Ct.x, e.Ct.y, e.Ct.z, e.Ct.w, e.Size0, e.SizeR, e.SizeFinalDelta, e.Life0, e.LifeR, e.Force.x,
                e.Force.y, e.Force.z, e.V0.x, e.V0.y, e.V0.z, e.X0.x, e.X0.y, e.X0.z, de->m_positions[k].x,
                de->m_positions[k].y, de->m_positions[k].z, de->m_velocities[k].x, de->m_velocities[k].y,
                de->m_velocities[k].z, de->m_velocities[k].w, c ? c[0] : -1, c ? c[1] : -1, c ? c[2] : -1,
                c ? c[3] : -1);
    }
    if (sink.mOut && GfxPaceKeep())
        fxDynamic(de, kind, colours, sink.mFocalX, sink.mFocalY, maxVerts);
    int alive = DynamicLoop(e, n, wrap, de->m_positions, de->m_velocities, colours, kind, 0.0f, sink);
    finishParticles(sink.mOut ? maxVerts : 0, sink.mUsed);
    mStats.mEmitters[kind]++;
    mStats.mParticles += alive;
    mStats.mParticleQuads += sink.mUsed / 6;
    mStats.mEffectMs += GfxNowMs() - t0;
}

/** RenderDynamicParticleEmitter (slot 83): chain 4's 0x510 (dynamicParticles). */
void cPCGraphicsMan::RenderDynamicParticleEmitter(const cDynamicEmitter* emitter)
{
    GFX_SLOT("RenderDynamicParticleEmitter", "%p", (const void*)emitter);
    if (cRenderToggles_m_DisableDynamicEmitters != 0 || !emitter)
        return;
    dynamicParticles(emitter, kPtDynamic);
}

/** RenderDynamicParticleEmitter1 (slot 84): chain 4's 0xA00 / 0xF10 (dynamicParticles). */
void cPCGraphicsMan::RenderDynamicParticleEmitter1(const cDynamicColourEmitter* emitter)
{
    GFX_SLOT("RenderDynamicParticleEmitter1", "%p", (const void*)emitter);
    if (cRenderToggles_m_DisableDynamicEmitters != 0 || !emitter)
        return;
    dynamicParticles(emitter, kPtDynamicColour);
}

/*
 * The snow box (chain 5, round S9; VU1.md §10). cSnowFall::render pushes a draw state (layer 7, alpha mode 5 or the
 * test's additive 7, effect texture 8) and calls cSnowBox::render per box, which fills a tSnowBoxData: the box ->
 * view matrix (the box matrix times the view's rotation; the camera sits at the box origin), the unit cell
 * [min, min + 1] the flakes wrap into (it starts at the camera direction x 0.6 - 0.5), the cell offset (minus 1.5),
 * the colour (R, G, B, A x 128), the count, three seeds, the flake size and the box scale. The PS2 sends that with
 * the box matrix times mViewProj; the chain's constants are the screen scale / offset and (viewProj[0], [5]).
 *
 * Both programs: per axis, one random stream (RINIT from the value, RNEXT: [1, 2)), seeded from the three seeds;
 * position = offset + r, then + 1 where it is below min, then - 1 where it is not below max (each axis apart);
 * through the matrix; a GS sprite of half-size flakeSize x (viewProj[0], viewProj[5]) x screen scale / w around the
 * centre: ST (0, 0) at centre + half, ST (1, 1) at centre - half, the flat colour, Z of the centre.
 * - 0x0 (flakes): a flake whose centre fails CLIPW (|x|, |y|, |z| <= |w|) is dropped; no size clamp.
 * - 0x408 (fluffs): no clip test. Alpha fades with d = clip z / box scale: the full alpha up to d = 0.8, then
 *   x clamp(1 - 3.33 (d - 0.8), 0, 1). A fade-in branch (x clamp(3.33 d, 0, 1)) is taken only when d <= the
 *   fluff's z - max.z (a register the wrap test reuses), which leaves it to fluffs at or behind the eye.
 *   [G] 0.8: the I register the same pair's LOI replaces is read as the old value (0.8, not 0.3).
 */
namespace {

/** One box: the PS2 constants in host terms and the sprite output. */
struct sSnowSink {
    t4Matrix mClip;                 ///< box -> clip (mViewProj, x, y, z within +-w)
    t4Matrix mScreen;               ///< box -> pixels x w, GS depth x w (mViewport.mScreen)
    float mHalfX, mHalfY;           ///< flakeSize x the screen focal lengths: qw 2 x qw 0, signed
    sGfxVertex* mOut;
    int mUsed, mMax;

    /** One sprite at box position @p p, alpha @p a (GS units), colour @p rgb. */
    void emit(const float* p, const unsigned char* rgb, int a)
    {
        const t4Matrix& m = mScreen;
        float sx = m.row[0].x * p[0] + m.row[1].x * p[1] + m.row[2].x * p[2] + m.row[3].x;
        float sy = m.row[0].y * p[0] + m.row[1].y * p[1] + m.row[2].y * p[2] + m.row[3].y;
        float sz = m.row[0].z * p[0] + m.row[1].z * p[1] + m.row[2].z * p[2] + m.row[3].z;
        float sw = m.row[0].w * p[0] + m.row[1].w * p[1] + m.row[2].w * p[2] + m.row[3].w;
        if (sw <= 0.0f || mUsed + 6 > mMax)
            return;
        // The GS's 4096-pixel space: a centre beyond it would wrap on the PS2 (the fluffs are not clipped).
        float px = sx / sw, py = sy / sw;
        if (px < 320.0f - 2048.0f || px > 320.0f + 2048.0f || py < 224.0f - 2048.0f || py > 224.0f + 2048.0f)
            return;
        // corner A = centre + half (ST 0, 0), corner B = centre - half (ST 1, 1); half = (mHalfX, mHalfY) / w
        float ax = sx + mHalfX, ay = sy + mHalfY, bx = sx - mHalfX, by = sy - mHalfY;
        float cx[4] = {ax, bx, ax, bx}, cy[4] = {ay, ay, by, by};
        float cu[4] = {0.0f, 1.0f, 0.0f, 1.0f}, cv[4] = {0.0f, 0.0f, 1.0f, 1.0f};
        static const int kOrder[6] = {0, 1, 2, 1, 3, 2};
        for (int i = 0; i < 6; i++) {
            int k = kOrder[i];
            sGfxVertex* v = &mOut[mUsed++];
            v->mX = cx[k] / (kGfxScreenWidth * 0.5f) - sw;
            v->mY = sw - cy[k] / (kGfxScreenHeight * 0.5f);
            v->mZ = sw - sz;
            v->mW = sw;
            v->mU = cu[k], v->mV = cv[k];
            v->mR = rgb[0], v->mG = rgb[1], v->mB = rgb[2], v->mA = (unsigned char)a;
        }
    }
};

/** VU1's ITOF-free RINIT from an integer register's bits, then RNEXT. */
static float SeedStream(int seed)
{
    sVuRandom r;
    r.mR = 0x3F800000u | ((unsigned int)seed & 0x7FFFFFu);
    return r.next();
}

/** The flakes' and fluffs' wrap of @p v (offset + r) into the cell: @return v - max.z after the min wrap (z only). */
static float WrapCell(float* v, const float* mn, const float* mx)
{
    for (int k = 0; k < 3; k++)
        if (v[k] - mn[k] < 0.0f)
            v[k] += 1.0f;
    float t = v[2] - mx[2];
    for (int k = 0; k < 3; k++)
        if (!(v[k] - mx[k] < 0.0f))
            v[k] -= 1.0f;
    return t;
}

/**
 * Round F2: what one box's flakes are drawn from (a kGfxFxSnow's state): tSnowBoxData in host terms and the viewport's
 * projection. The box -> view matrix carries the camera's turn (the view's rotation; the box sits at the eye), the
 * offset its travel and the wind (modulo the box), the cell its direction.
 */
struct sSnowState {
    t4Matrix mBox;                  ///< box -> view (tSnowBoxData::mSnowBoxToWorldMatrix)
    t4Matrix mViewProj;             ///< view -> clip (mViewport.mProj.mViewProj)
    t4Matrix mScreen;               ///< view -> pixels x w, GS depth x w (mViewport.mScreen)
    float mOffset[3];               ///< mParticleOffset (box units)
    float mMin[3], mMax[3];         ///< the cell
    float mColour[4];               ///< R, G, B, A x 128
    float mFlakeSize, mBoxScale;
    int mSeed[3];
    int mNumFlakes;
    int mFluffs;                    ///< 0: program 0x0 (flakes), 1: 0x408 (fluffs)
};

/** The sink of @p s: box -> clip and box -> screen (the PS2's box matrix times mViewProj / the screen matrix). */
void SnowSink(const sSnowState& s, sSnowSink* sink)
{
    for (int i = 0; i < 4; i++) {
        const t4Vector& r = s.mBox.row[i];
        const t4Matrix& vp = s.mViewProj;
        const t4Matrix& sc = s.mScreen;
        for (int c = 0; c < 4; c++) {
            (&sink->mClip.row[i].x)[c] = r.x * (&vp.row[0].x)[c] + r.y * (&vp.row[1].x)[c] +
                                         r.z * (&vp.row[2].x)[c] + r.w * (&vp.row[3].x)[c];
            (&sink->mScreen.row[i].x)[c] = r.x * (&sc.row[0].x)[c] + r.y * (&sc.row[1].x)[c] +
                                           r.z * (&sc.row[2].x)[c] + r.w * (&sc.row[3].x)[c];
        }
    }
    sink->mHalfX = s.mFlakeSize * s.mScreen.row[0].x;
    sink->mHalfY = s.mFlakeSize * s.mScreen.row[1].y;
}

/** Flake @p i's place in the cell (box units) after @p r's streams stepped; @return WrapCell's z - max.z. */
float SnowFlakeAt(const sSnowState& s, float* r, float* p)
{
    for (int k = 0; k < 3; k++)
        NextStream(&r[k]);
    for (int k = 0; k < 3; k++)
        p[k] = r[k] + s.mOffset[k];
    return WrapCell(p, s.mMin, s.mMax);
}

/** Chain 5's loop for one box (both programs) into @p sink. @return the flakes drawn */
int SnowLoop(const sSnowState& s, sSnowSink& sink)
{
    unsigned char rgb[3] = {(unsigned char)(int)s.mColour[0], (unsigned char)(int)s.mColour[1],
                            (unsigned char)(int)s.mColour[2]};
    float alpha = s.mColour[3];
    float r[3] = {SeedStream(s.mSeed[0]), SeedStream(s.mSeed[1]), SeedStream(s.mSeed[2])};
    float invScale = 1.0f / s.mBoxScale;
    int drawn = 0;
    for (int i = 0; i < s.mNumFlakes; i++) {
        float p[3];
        float t = SnowFlakeAt(s, r, p);
        const t4Matrix& m = sink.mClip;
        float cz = m.row[0].z * p[0] + m.row[1].z * p[1] + m.row[2].z * p[2] + m.row[3].z;
        int a = (int)alpha;
        if (!s.mFluffs) {
            float cx = m.row[0].x * p[0] + m.row[1].x * p[1] + m.row[2].x * p[2] + m.row[3].x;
            float cy = m.row[0].y * p[0] + m.row[1].y * p[1] + m.row[2].y * p[2] + m.row[3].y;
            float cw = m.row[0].w * p[0] + m.row[1].w * p[1] + m.row[2].w * p[2] + m.row[3].w;
            float aw = cw < 0.0f ? -cw : cw;
            if (cx > aw || cx < -aw || cy > aw || cy < -aw || cz > aw || cz < -aw)
                continue;
        } else {
            float d = cz * invScale, f;
            if (!(t - d < 0.0f))
                f = d * 3.33f;
            else if (0.8f - d < 0.0f)
                f = 1.0f - (d - 0.8f) * 3.33f;
            else
                f = 1.0f;
            f = f < 1.0f ? f : 1.0f;
            f = f > 0.0f ? f : 0.0f;
            a = (int)(alpha * f);
        }
        int before = sink.mUsed;
        sink.emit(p, rgb, a);
        drawn += sink.mUsed != before;
    }
    return drawn;
}

/** SSX3_PACE_SNOW=0 (round F2): the snow boxes as the newer tick's (read once). */
int SnowPaced()
{
    static int sOn = -1;
    if (sOn < 0) {
        const char* e = GfxGetEnv("SSX3_PACE_SNOW");
        sOn = !e || *e != '0';
    }
    return sOn;
}

}  // namespace

/**
 * Chain 5 (both programs) for one box; @p fluffs 0: 0x0 (flakes), 1: 0x408 (fluffs). Round F2: with GfxPaceKeep the
 * draw keeps its state (kGfxFxSnow, keyed by the box's seeds), from which the pacer draws it at each picture's camera.
 */
void cPCGraphicsMan::snowBox(const tSnowBoxData& box, int fluffs)
{
    double t0 = GfxNowMs();
    sDrawState* ds = m_pCurrentDrawState;
    ds->m_bitGroups[0] = (ds->m_bitGroups[0] & ~0x3C0u) | 0x140u;
    ds->m_bitGroups[3] &= 0xC0000000u;
    ds->m_bitGroups[1] = (ds->m_bitGroups[1] & ~3u) | 2u;
    ds->m_bitGroups[2] &= 0xE00003FFu;
    updateMatrices();
    int n = box.mNumFlakes;
    if (n > 0 && GfxEffectsEnabled()) {
        int maxVerts = (n < 100000 ? n : 100000) * 6;
        sSnowState st;
        memset(&st, 0, sizeof st);
        st.mBox = box.mSnowBoxToWorldMatrix;
        st.mViewProj = mViewport.mProj.mViewProj;
        st.mScreen = mViewport.mScreen;
        memcpy(st.mOffset, &box.mParticleOffset.x, sizeof st.mOffset);
        st.mMin[0] = box.mMinX, st.mMin[1] = box.mMinY, st.mMin[2] = box.mMinZ;
        st.mMax[0] = box.mMaxX, st.mMax[1] = box.mMaxY, st.mMax[2] = box.mMaxZ;
        memcpy(st.mColour, &box.mColour.A, sizeof st.mColour);  // cSnowBox::render's quadword: R, G, B, A x 128
        st.mFlakeSize = box.mFlakeSize, st.mBoxScale = box.mBoxScale;
        st.mSeed[0] = box.mRandSeed, st.mSeed[1] = box.mRandSeed2, st.mSeed[2] = box.mRandSeed3;
        st.mNumFlakes = n;
        st.mFluffs = fluffs;
        sSnowSink sink;
        SnowSink(st, &sink);
        sink.mOut = addDraw(maxVerts, !mViewport.mOrthographic);
        sink.mUsed = 0, sink.mMax = sink.mOut ? maxVerts : 0;
        if (sink.mOut && GfxPaceKeep()) {
            unsigned int key = (unsigned int)st.mSeed[0] ^ ((unsigned int)st.mSeed[1] << 1)
                               ^ ((unsigned int)st.mSeed[2] << 2) ^ (unsigned int)fluffs;
            GfxDrawListAddFx(&mList, kGfxFxSnow, (const void*)(unsigned long)key, &st, (int)sizeof st, maxVerts);
        }
        int drawn = SnowLoop(st, sink);
        finishParticles(sink.mOut ? maxVerts : 0, sink.mUsed);
        mStats.mEmitters[3]++;
        mStats.mParticles += n;
        mStats.mParticleQuads += drawn;
    }
    ds->m_bitGroups[1] &= ~3u;
    ds->m_bitGroups[2] &= 0xE00003FFu;
    ds->m_bitGroups[0] &= ~0x3C0u;
    ds->m_bitGroups[3] &= 0xC0000000u;
    mStats.mEffectMs += GfxNowMs() - t0;
}

/** RenderSnowBoxFlakes (slot 85): chain 5's 0x0 (snowBox). */
void cPCGraphicsMan::RenderSnowBoxFlakes(const tSnowBoxData& box)
{
    GFX_SLOT("RenderSnowBoxFlakes", "%p", (const void*)&box);
    snowBox(box, 0);
}

/** RenderSnowBoxFluffs (slot 86): chain 5's 0x408 (snowBox). */
void cPCGraphicsMan::RenderSnowBoxFluffs(const tSnowBoxData& box)
{
    GFX_SLOT("RenderSnowBoxFluffs", "%p", (const void*)&box);
    snowBox(box, 1);
}

// ---- round F2: the snow boxes and the sun's flare between ticks (notes/port/FRAMERATE.md section 12) --------------

int GfxSnowAt(const sGfxFx& a, const unsigned char* dataA, const sGfxFx& b, const unsigned char* dataB, float alpha,
              int ticks, unsigned char* state)
{
    if (!SnowPaced() || a.mSize != (int)sizeof(sSnowState) || b.mSize != (int)sizeof(sSnowState) || !(alpha < 1.0f))
        return 0;
    sSnowState sa, s;
    memcpy(&sa, dataA, sizeof sa);
    memcpy(&s, dataB, sizeof s);
    if (memcmp(sa.mSeed, s.mSeed, sizeof s.mSeed) || sa.mFluffs != s.mFluffs || sa.mBoxScale != s.mBoxScale
        || !(s.mBoxScale > 0.0f))
        return 0;
    // a cut: the view turned more than the pacer's views may (R_A R_B^T's trace = 1 + 2 cos, R = the box's rows /
    // the box scale), or the camera moved more than 600 units a tick (the offset's step, box units, modulo 1)
    float trace = 0.0f;
    for (int i = 0; i < 3; i++)
        trace += sa.mBox.row[i].x * s.mBox.row[i].x + sa.mBox.row[i].y * s.mBox.row[i].y
                 + sa.mBox.row[i].z * s.mBox.row[i].z;
    if (!(trace >= (1.0f + 2.0f * 0.9f) * s.mBoxScale * s.mBoxScale))
        return 0;
    const float k = 1.0f - alpha, maxD = 600.0f * (float)ticks / s.mBoxScale;
    float d[3];
    for (int e = 0; e < 3; e++) {
        d[e] = s.mOffset[e] - sa.mOffset[e];
        d[e] -= __builtin_roundf(d[e]);
        if (!(d[e] <= maxD && d[e] >= -maxD))
            return 0;
    }
    for (int j = 0; j < 16; j++)
        (&s.mBox.row[0].x)[j] = (&sa.mBox.row[0].x)[j] * k + (&s.mBox.row[0].x)[j] * alpha;
    for (int e = 0; e < 3; e++) {
        s.mMin[e] = sa.mMin[e] * k + s.mMin[e] * alpha;
        s.mMax[e] = sa.mMax[e] * k + s.mMax[e] * alpha;
        // the offset where the PS2 keeps it for one wrap a flake (cSnowBox::render: min - 2 .. min)
        float o = s.mOffset[e] - d[e] * k;
        o = o < s.mMin[e] - 2.0f ? o + 1.0f : (o > s.mMin[e] ? o - 1.0f : o);
        s.mOffset[e] = o;
    }
    memcpy(state, &s, sizeof s);
    return 1;
}

int GfxSnowDraw(const unsigned char* state, int maxVertices, sGfxVertex* out)
{
    sSnowState s;
    memcpy(&s, state, sizeof s);
    sSnowSink sink;
    SnowSink(s, &sink);
    sink.mOut = out;
    sink.mUsed = 0, sink.mMax = maxVertices;
    SnowLoop(s, sink);
    return sink.mUsed;
}

int GfxSnowFlake(const unsigned char* state, int flake, float* x, float* y, float rel[3])
{
    sSnowState s;
    memcpy(&s, state, sizeof s);
    if (flake < 0 || flake >= s.mNumFlakes)
        return 0;
    float r[3] = {SeedStream(s.mSeed[0]), SeedStream(s.mSeed[1]), SeedStream(s.mSeed[2])}, p[3];
    for (int i = 0; i <= flake; i++)
        SnowFlakeAt(s, r, p);
    for (int e = 0; e < 3; e++)         // the box's axes are the world's, scaled (cSnowBox::mBoxMatrix)
        rel[e] = p[e] * s.mBoxScale;
    sSnowSink sink;
    SnowSink(s, &sink);
    const t4Matrix& m = sink.mScreen;
    float sx = m.row[0].x * p[0] + m.row[1].x * p[1] + m.row[2].x * p[2] + m.row[3].x;
    float sy = m.row[0].y * p[0] + m.row[1].y * p[1] + m.row[2].y * p[2] + m.row[3].y;
    float sw = m.row[0].w * p[0] + m.row[1].w * p[1] + m.row[2].w * p[2] + m.row[3].w;
    if (!(sw > 0.0f))
        return 0;
    *x = sx / sw, *y = sy / sw;
    return 1;
}

namespace {

/** A sun placed this frame (GfxSunPlace): its halo, the frame, its mark. */
struct sSunPlaced {
    const void* mKey;
    int mFrame;
    sGfxWorldMark mMark;
};
sSunPlaced sSuns[4];                ///< one per view's sun (cLensFxMan::mSunHalo[0][2]), a few spare

}  // namespace

cPCGraphicsMan* cPCGraphicsMan::sSunMan;

/**
 * The sun of @p key at world point @p world, as GetScreenCoord placed it: the mark's matrix is mNetMatrix then
 * GetScreenCoord's screen scale and offset into GS pixels (x w, y w, -, w), as the sprites are laid out.
 */
void cPCGraphicsMan::sunPlace(const void* key, const float world[4])
{
    updateMatrices();
    const sProjection& pr = mViewport.mProj;
    sSunPlaced* slot = 0;
    for (int i = 0; i < 4 && !slot; i++)
        if (sSuns[i].mKey == key || !sSuns[i].mKey)
            slot = &sSuns[i];
    if (!slot)
        slot = &sSuns[0];
    slot->mKey = key;
    slot->mFrame = mList.mFrame;
    sGfxWorldMark& m = slot->mMark;
    memcpy(m.mAnchor, world, sizeof m.mAnchor);
    m.mLayoutW = (float)kGfxScreenWidth;
    m.mLayoutH = (float)kGfxScreenHeight;
    const float ox = pr.mScreenOffset.x - (2048.0f - (float)((unsigned int)kScreenWidth >> 1));
    const float oy = pr.mScreenOffset.y - (2048.0f - (float)((unsigned int)kScreenHeight >> 1));
    for (int i = 0; i < 4; i++) {
        const t4Vector& r = mNetMatrix.row[i];
        m.mToLayout[i][0] = pr.mScreenScale.x * r.x + ox * r.w;
        m.mToLayout[i][1] = pr.mScreenScale.y * r.y + oy * r.w;
        m.mToLayout[i][2] = r.z;
        m.mToLayout[i][3] = r.w;
    }
}

/** The mark of the sun @p key placed this frame, or 0. */
const sGfxWorldMark* cPCGraphicsMan::sunMark(const void* key) const
{
    for (int i = 0; i < 4; i++)
        if (sSuns[i].mKey == key && sSuns[i].mFrame == mList.mFrame)
            return &sSuns[i].mMark;
    return 0;
}

void GfxSunPlace(const void* key, const float world[4])
{
    static int sLog = -1;               // SSX3_FX_LOG: the first 20 suns placed
    if (sLog < 0)
        sLog = GfxGetEnv("SSX3_FX_LOG") ? 20 : 0;
    if (sLog > 0 && sLog--)
        HostLog("gfx", "sun %p placed at %.0f %.0f %.0f (frame %d)", key, world[0], world[1], world[2],
                cPCGraphicsMan::sSunMan ? cPCGraphicsMan::sSunMan->frameCount() : -1);
    if (cPCGraphicsMan::sSunMan && GfxPaceKeep())
        cPCGraphicsMan::sSunMan->sunPlace(key, world);
}

void GfxSunFlareBegin(const void* key, const float* factors, int count)
{
    cPCGraphicsMan* gm = cPCGraphicsMan::sSunMan;
    static int sLog = -1;               // SSX3_FX_LOG: the first 20 flares drawn
    if (sLog < 0)
        sLog = GfxGetEnv("SSX3_FX_LOG") ? 20 : 0;
    if (sLog > 0 && sLog--)
        HostLog("gfx", "sun %p flare: %d sprites, mark %s (frame %d)", key, count,
                gm && gm->sunMark(key) ? "found" : "missing", gm ? gm->frameCount() : -1);
    if (gm && GfxPaceKeep())
        GfxFlareTag(key, gm->sunMark(key), factors, count);
}

void GfxSunFlareEnd()
{
    GfxFlareTag(0, 0, 0, 0);
}

// ---- fog-volume sprites (round S9) ----------------------------------------------------------------------------------
//
// cGame::renderFogVolumes hands cFogParticleMan the frustum query's fog-sphere instances (inside, then crossing with
// clip 2) and calls render, which sorts cFogParticleMan_mSortKey far to near, pushes a draw state (the effect texture
// _EffectTexMap[4], its blend) and calls platformrender. On the PS2 (seg/seg_1DCD10) addFogInstance projects each
// instance's mesh points with the screen matrix: an instance whose bounding-box centre is 25000 or more away is
// skipped, from 18000 it fades out; a point at depth 500 or less is skipped, and it fades in up to 2500. Each point
// becomes a sprite of half size `size` x the screen focal lengths / w, colour x 128 and alpha x 128, and
// platformrender draws them as GS sprites (ST 0,0 at mTopLeft, 1,1 at mBottomRight). The crossing list's outcode test
// (both corners outside one side of the clip box) is left to the GPU's clipping [G].

extern tFogSortKey cFogParticleMan_mSortKey[];

namespace {
struct sFogPart {
    char pad_0x0[0x1C];
    int mCount;                     ///< 0x1C
    const float* mVerts;            ///< 0x20 7 floats a point: position, colour (0..1), size
};
struct sFogList {
    int f0;
    const sFogPart* mPart;          ///< 0x4
};
struct sFogMesh {
    int f0;
    int mCount;                     ///< 0x4
    const sFogList* mList;          ///< 0x8
};
struct sFogInstance {
    char pad_0x0[0x10];
    t4Matrix mMat;                  ///< 0x10 the instance -> world matrix
    char pad_0x50[0x14];
    const sFogMesh* mMesh;          ///< 0x64
    float mMin[3], mMax[3];         ///< 0x68, 0x74 the world bounding box
};
}  // namespace

/** @p r = (x, y, z, w) through @p m (row vectors). */
static inline void ApplyPoint(const t4Matrix& m, float x, float y, float z, float w, float* r)
{
    for (int c = 0; c < 4; c++)
        r[c] = (&m.row[0].x)[c] * x + (&m.row[1].x)[c] * y + (&m.row[2].x)[c] * z + (&m.row[3].x)[c] * w;
}

void cPCGraphicsMan::FogAddHook(void* ctx, cFogParticleMan* man, void* instances, int count, int clip)
{
    (void)clip;
    ((cPCGraphicsMan*)ctx)->fogAdd(man, instances, count);
}

void cPCGraphicsMan::FogRenderHook(void* ctx, cFogParticleMan* man)
{
    ((cPCGraphicsMan*)ctx)->fogRender(man);
}

/** cPS2FogParticleMan::addFogInstance on the PC: queues the sprites and their sort keys (at most 256 a frame). */
void cPCGraphicsMan::fogAdd(cFogParticleMan* man, void* instances, int count)
{
    double t0 = GfxNowMs();
    updateMatrices();
    t4Matrix sw = screenWorld();
    mFogScreenWorld = sw;
    float fx = mViewport.mScreen.row[0].x, fy = mViewport.mScreen.row[1].y;
    int n = man->miNumSphere;
    for (int i = 0; i < count; i++) {
        const sFogInstance* obj = ((const sFogInstance* const*)instances)[i];
        float c[4];
        ApplyPoint(sw, (obj->mMin[0] + obj->mMax[0]) * 0.5f, (obj->mMin[1] + obj->mMax[1]) * 0.5f,
                   (obj->mMin[2] + obj->mMax[2]) * 0.5f, 1.0f, c);
        float centreDepth = (float)(int)c[3];
        if (centreDepth >= 25000.0f)
            continue;
        float fade = centreDepth < 18000.0f ? 1.0f : (25000.0f - centreDepth) * 0.000142857141f;
        t4Matrix mv;                    // instance -> world -> screen
        for (int r = 0; r < 4; r++)
            ApplyPoint(sw, obj->mMat.row[r].x, obj->mMat.row[r].y, obj->mMat.row[r].z, obj->mMat.row[r].w,
                       &mv.row[r].x);
        const sFogMesh* mesh = obj->mMesh;
        if (!mesh || !mesh->mList)
            continue;
        // As retail: each of the mesh's mCount passes reads the list's first part [U].
        for (int j = 0; j < mesh->mCount; j++) {
            const sFogPart* part = mesh->mList->mPart;
            if (!part || part->mCount == 0)
                continue;
            const float* v = part->mVerts;
            for (int k = 0; k < part->mCount; k++, v += 7) {
                float p[4];
                ApplyPoint(mv, v[0], v[1], v[2], 1.0f, p);
                int depth = (int)p[3];
                if (depth <= 0)
                    continue;
                float fd = (float)depth;
                float nearFade = fd <= 500.0f ? 0.0f : fd < 2499.66748046875f ? (fd - 500.0f) * 0.00050008314f : 1.0f;
                float alpha = fade * nearFade;
                if (alpha == 0.0f || n >= kMaxFogSprites)
                    continue;
                cFogParticleMan_mSortKey[n].mIdx = n;
                cFogParticleMan_mSortKey[n].miZ = depth;
                sFogSprite& s = mFogSprites[n];
                s.mX = p[0], s.mY = p[1], s.mZ = p[2], s.mW = p[3];
                s.mHalfX = fx * v[6], s.mHalfY = fy * v[6];
                s.mRgba[0] = (unsigned char)(int)(v[3] * 128.0f);
                s.mRgba[1] = (unsigned char)(int)(v[4] * 128.0f);
                s.mRgba[2] = (unsigned char)(int)(v[5] * 128.0f);
                s.mRgba[3] = (unsigned char)(int)(alpha * 128.0f);
                n++;
            }
        }
    }
    man->miNumSphere = n;
    mStats.mEffectMs += GfxNowMs() - t0;
}

/** cPS2FogParticleMan::platformrender on the PC: the sorted sprites, one draw under the state render pushed. */
void cPCGraphicsMan::fogRender(cFogParticleMan* man)
{
    int n = man->miNumSphere;
    if (n <= 0 || n > kMaxFogSprites)
        return;
    double t0 = GfxNowMs();
    sGfxVertex* out = addDraw(n * 6, !mViewport.mOrthographic);
    if (!out)
        return;
    tagProj(mFogScreenWorld, mList.mNumDraws - 1);
    int used = 0;
    static const int kOrder[6] = {0, 1, 2, 1, 3, 2};
    for (int i = 0; i < n; i++) {
        int idx = cFogParticleMan_mSortKey[i].mIdx;
        if (idx < 0 || idx >= n)
            continue;
        const sFogSprite& s = mFogSprites[idx];
        // mTopLeft = centre - half (ST 0, 0), mBottomRight = centre + half (ST 1, 1)
        float ax = s.mX - s.mHalfX, ay = s.mY - s.mHalfY, bx = s.mX + s.mHalfX, by = s.mY + s.mHalfY;
        float cx[4] = {ax, bx, ax, bx}, cy[4] = {ay, ay, by, by};
        float cu[4] = {0.0f, 1.0f, 0.0f, 1.0f}, cv[4] = {0.0f, 0.0f, 1.0f, 1.0f};
        for (int q = 0; q < 6; q++) {
            int k = kOrder[q];
            sGfxVertex* v = &out[used++];
            v->mX = cx[k] / (kGfxScreenWidth * 0.5f) - s.mW;
            v->mY = s.mW - cy[k] / (kGfxScreenHeight * 0.5f);
            v->mZ = s.mW - s.mZ;
            v->mW = s.mW;
            v->mU = cu[k], v->mV = cv[k];
            v->mR = s.mRgba[0], v->mG = s.mRgba[1], v->mB = s.mRgba[2], v->mA = s.mRgba[3];
        }
    }
    finishParticles(n * 6, used);
    mStats.mFogSprites += used / 6;
    mStats.mEffectMs += GfxNowMs() - t0;
}

/** Round FX1: tags the dynamic emitter's draw just queued with its ring (sPtFxHead), for GfxFxEval. */
void cPCGraphicsMan::fxDynamic(const void* obj, int kind, const void* colours, float focalX, float focalY,
                               int maxVertices)
{
    const cBaseClass_DynamicEmitter* de = (const cBaseClass_DynamicEmitter*)obj;
    int n = de->m_numSubEmitters;
    int size = (int)sizeof(sPtFxHead) + n * (int)sizeof(t4Vector) * 2 + (colours ? n * (int)sizeof(tPackedRGBA) : 0);
    unsigned char* q = GfxDrawListAddFx(&mList, kind == kPtDynamicColour ? kGfxFxDynamicColour : kGfxFxDynamic, obj,
                                        0, size, maxVertices);
    if (!q)
        return;
    sPtFxHead h;
    memset(&h, 0, sizeof h);
    h.mKind = kind, h.mNum = n, h.mWrap = de->m_subEmitterId + 1, h.mFocalX = focalX, h.mFocalY = focalY;
    memcpy(&h.mEmitter, &de->m_emitter, sizeof h.mEmitter);
    memcpy(q, &h, sizeof h), q += sizeof h;
    memcpy(q, de->m_positions, sizeof(t4Vector) * (size_t)n), q += sizeof(t4Vector) * (size_t)n;
    memcpy(q, de->m_velocities, sizeof(t4Vector) * (size_t)n), q += sizeof(t4Vector) * (size_t)n;
    if (colours)
        memcpy(q, colours, sizeof(tPackedRGBA) * (size_t)n);
}

/**
 * Round FX1. A static emitter is closed-form in its EndTime: the pair's EndTime (and emitter position X0) at alpha,
 * the rest the newer tick's; a restart (EndTime back, a different seed or count) does not fit. A dynamic emitter's
 * ring gains d entries a tick (m_subEmitterId steps down): the newer ring at ages less (1 - alpha) d step TimeStep,
 * the particles not born yet left out; the newer tick's entry d must be the older tick's newest.
 */
int GfxFxEval(const sGfxFx& a, const unsigned char* dataA, const sGfxFx& b, const unsigned char* dataB, float alpha,
              int ticks, const float screenWorld[4][4], sGfxVertex* out)
{
    if (b.mKind == kGfxFxStrip)         // round J1: a RenderTriStrip strip (ribbons.cpp)
        return GfxStripEval(a, dataA, b, dataB, alpha, screenWorld, out);
    const int head = (int)sizeof(sPtFxHead);
    if (b.mKind < kGfxFxParticles || b.mKind > kGfxFxDynamicColour || a.mSize < head || b.mSize < head)
        return -1;
    sPtFxHead ha, hb;
    memcpy(&ha, dataA, sizeof ha);
    memcpy(&hb, dataB, sizeof hb);
    const tParticleEmitter& ea = ha.mEmitter;
    tParticleEmitter e = hb.mEmitter;
    if (ha.mKind != hb.mKind || ea.NumParticles != e.NumParticles || ea.TimeStep != e.TimeStep
        || ea.NumBlur != e.NumBlur)
        return -1;
    sPtSink sink;
    memcpy(&sink.mScreenWorld, screenWorld, sizeof sink.mScreenWorld);
    sink.mFocalX = hb.mFocalX, sink.mFocalY = hb.mFocalY;
    sink.mMaxHalf = hb.mKind == kPtDynamicColour ? 128.0f : 64.0f;
    sink.mFlip = hb.mKind == kPtStatic ? 0 : 1;
    sink.mU0 = e.UpperUV.x, sink.mV0 = e.UpperUV.y, sink.mU1 = e.LowerUV.x, sink.mV1 = e.LowerUV.y;
    sink.mOut = out;
    sink.mUsed = 0, sink.mMax = b.mMaxVertices, sink.mClipped = 0;
    static int sLog = -1;
    if (sLog < 0)
        sLog = GfxGetEnv("SSX3_FX_LOG") ? 20 : 0;
    if (hb.mKind == kPtStatic) {
        float dt = e.EndTime - ea.EndTime;
        if (sLog > 0 && alpha == 1.0f && sLog--)
            HostLog("gfx", "fx static %p: EndTime %g -> %g, n %d, step %g", b.mKey, ea.EndTime, e.EndTime,
                    e.NumParticles, e.TimeStep);
        if (ea.SeedLife != e.SeedLife || ea.SeedX0 != e.SeedX0 || ea.SeedV0 != e.SeedV0 || !(dt >= 0.0f)
            || dt > 0.5f * (float)ticks)
            return -1;
        e.EndTime = ea.EndTime + dt * alpha;
        float dx = e.X0.x - ea.X0.x, dy = e.X0.y - ea.X0.y, dz = e.X0.z - ea.X0.z;
        if (dx * dx + dy * dy + dz * dz <= 360000.0f * (float)(ticks * ticks)) {   // 600 units a tick
            float k = 1.0f - alpha;
            e.X0.x = ea.X0.x * k + e.X0.x * alpha;
            e.X0.y = ea.X0.y * k + e.X0.y * alpha;
            e.X0.z = ea.X0.z * k + e.X0.z * alpha;
        }
        StaticLoop(e, sink, hb.mClampAlpha);
        return sink.mUsed;
    }
    int n = hb.mNum;
    int ring = n * (int)sizeof(t4Vector) * 2 + (hb.mKind == kPtDynamicColour ? n * (int)sizeof(tPackedRGBA) : 0);
    if (n <= 0 || ha.mNum != n || a.mSize < head + ring || b.mSize < head + ring)
        return -1;
    const t4Vector* posA = (const t4Vector*)(dataA + head);
    const t4Vector* velA = posA + n;
    const t4Vector* posB = (const t4Vector*)(dataB + head);
    const t4Vector* velB = posB + n;
    const tPackedRGBA* colB = hb.mKind == kPtDynamicColour ? (const tPackedRGBA*)(velB + n) : 0;
    int d = ((ha.mWrap - hb.mWrap) % n + n) % n;
    if (sLog > 0 && alpha == 1.0f && sLog--)
        HostLog("gfx", "fx dynamic %p: n %d wrap %d -> %d (d %d), np %d, step %g", b.mKey, n, ha.mWrap, hb.mWrap, d,
                e.NumParticles, e.TimeStep);
    if (d > 2 * ticks)
        return -1;
    if (d > 0) {
        int kb = (d + hb.mWrap) % n, ka = ha.mWrap % n;
        if (memcmp(&posB[kb], &posA[ka], sizeof(t4Vector)) || memcmp(&velB[kb], &velA[ka], sizeof(t4Vector)))
            return -1;
    }
    float shift = (1.0f - alpha) * (float)d * (float)(e.NumParticles / n) * e.TimeStep;
    DynamicLoop(e, n, hb.mWrap, posB, velB, colB, hb.mKind, shift, sink);
    return sink.mUsed;
}
