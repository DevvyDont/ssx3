/**
 * @file sparkles.cpp
 * Round G1: the snow sparkles, the glimmer on the snow (notes/port/TERRAIN.md §11).
 *
 * On the PS2, cPS2BezierMan::DrawPatches ends with drawSnowSparkles: for each queued 8 x 8 patch, and each mixed
 * patch with an 8 x 8 edge, whose record has flag 0x800000, addSnowSparklePass uploads the patch's 16 coefficient
 * vectors, the sparkle matrix (identity turned about X, Y and Z by the camera position x cDetailSystem_m_SpinScale),
 * the colour (128) and the sizes, with a count from the patch's size and the world painter's sparkle density, and
 * runs VU1 chain 4's program 0x1460. That program picks count points (s, t) on the patch with RINIT / RNEXT, seeded
 * from the patch's own coefficients (so each patch's points stay put), lifts each point 12 units above the surface,
 * and dots a random vector of its own with a view vector: the guard-band matrix's z row turned by the sparkle matrix.
 * A sparkle whose dot is negative, or whose centre is outside the guard band, is skipped; the others are GS sprites
 * of alpha min(dot, 1) x 128, half-size clamped to 0..3 pixels, blended Cd x (1 + As), alpha-tested above 0x5C. As
 * the camera turns and moves, the dots change sign and size: the sparkles twinkle. This file runs the same arithmetic
 * on the CPU (float32, in the program's order) and queues the sprites as immediate triangles.
 */

#include <string.h>

#include "pcgraphicsman.h"
#include "gfxslots.h"
#include "charcache.h"
#include "../plat/hostlog.h"

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "world/patchrecord.h"
#pragma clang diagnostic pop

extern int cRenderToggles_m_DisableSparkles;   // the debug menu's sparkle switch
extern float cDetailSystem_m_SpinScale;        // the sparkle matrix's turn per world unit of camera motion (-0.0045)
extern float cDetailSystem_m_PS2SparkleCount;  // sparkles per 3,000,000 square units of box diagonal (8)
extern float cDetailSystem_m_PS2SparkleSize;   // the sprite's size (10: x the focal length / depth = half pixels)
extern float cDetailSystem_m_PS2MinSparkleSize;    // the half-size clamp in pixels (0 .. 3)
extern float cDetailSystem_m_PS2MaxSparkleSize;
extern "C" void fSinCos(float* s, float* c, float angle);

namespace {

/**
 * VU1's R register (as particles.cpp's): RINIT keeps the source's 23 mantissa bits under exponent 0 (a float in
 * [1, 2)); RNEXT steps the 23-bit LFSR (bits 4 and 22 fed back into bit 0) [G: PCSX2's documented taps].
 */
struct sSparkleRandom {
    unsigned int mR;
    void init(float seed)
    {
        unsigned int b;
        memcpy(&b, &seed, 4);
        mR = 0x3F800000u | (b & 0x7FFFFFu);
    }
    float next()
    {
        unsigned int x = (mR >> 4) & 1, y = (mR >> 22) & 1;
        mR = 0x3F800000u | (((mR << 1) ^ x ^ y) & 0x7FFFFFu);
        float f;
        memcpy(&f, &mR, 4);
        return f;
    }
};

/** Counts for SSX3_GFX_STATS: every mStatsEvery DrawPatches calls. */
struct sSparkleStats {
    int mCalls, mPatches, mFlagged, mTried, mBack, mClipped, mDrawn;
    float mDensity;
};
sSparkleStats sStats;

/** Rotates @p m by @p angle about unit axis (@p x, @p y, @p z): m = R x m (DrawPatches' ROTATE_B370). */
void Rotate(t4Matrix* m, float x, float y, float z, float angle)
{
    float s, c;
    fSinCos(&s, &c, angle);
    float t = 1.0f - c;
    float tx = t * x, ty = t * y, tz = t * z, sx = s * x, sy = s * y, sz = s * z;
    float r[3][3] = {{tx * x + c, ty * x - sz, tz * x + sy},
                     {tx * y + sz, ty * y + c, tz * y - sx},
                     {tx * z - sy, ty * z + sx, tz * z + c}};
    t4Matrix o = *m;
    t4Vector* rows[4] = {&m->row[0], &m->row[1], &m->row[2], &m->row[3]};
    for (int i = 0; i < 3; i++) {
        rows[i]->x = r[i][0] * o.row[0].x + r[i][1] * o.row[1].x + r[i][2] * o.row[2].x;
        rows[i]->y = r[i][0] * o.row[0].y + r[i][1] * o.row[1].y + r[i][2] * o.row[2].y;
        rows[i]->z = r[i][0] * o.row[0].z + r[i][1] * o.row[1].z + r[i][2] * o.row[2].z;
        rows[i]->w = r[i][0] * o.row[0].w + r[i][1] * o.row[1].w + r[i][2] * o.row[2].w;
    }
    // row 3 of R is (0, 0, 0, 1): row 3 of m is unchanged
}

/** 2 pi frac(@p a / 2 pi), as DrawPatches wraps its angles. */
float Wrap(float a)
{
    float f = a * 0.15915494f;
    return (f - (float)(int)f) * 6.2831855f;
}

}  // namespace

/** cNullBezierMan's DrawPatches hook (GfxSetPatchDrawHook): the snow sparkles of @p ctx's queued patches. */
void cPCGraphicsMan::PatchDrawHook(void* ctx)
{
    ((cPCGraphicsMan*)ctx)->snowSparkles();
}

/**
 * Keeps queued @p patch (@p list as patchAdded's) for the sparkles when drawSnowSparkles would visit it: list 2 (8 x
 * 8, mLod 2) or list 3 with an 8 x 8 edge (cPS2BezierMan::AddPatch gives a mixed patch mLod 2 then, else 0).
 */
void cPCGraphicsMan::sparkleQueue(const tPatchRecord* patch, const unsigned char* edgeLods, int list)
{
    if (list == 2 && mNumSparkle8x8 < kMaxSparkle8x8)
        mSparkle8x8[mNumSparkle8x8++] = patch;
    else if (list == 3 && mNumSparkleMixed < kMaxSparkleMixed &&
             (edgeLods[0] == 8 || edgeLods[1] == 8 || edgeLods[2] == 8 || edgeLods[3] == 8))
        mSparkleMixed[mNumSparkleMixed++] = patch;
}

/**
 * cPS2BezierMan::drawSnowSparkles at the end of DrawPatches (whose own state pushes the host never makes): unless
 * cRenderToggles_m_DisableSparkles (or SSX3_GFX_EFFECTS=0), the game's draw state with Render_B370's edits (clamp
 * bits cleared, bits 4-5 set), effect texture m_SnowSparkleTextureId[6], blend mode 21 (Cd x As + Cd), layer 4,
 * ZTST GEQUAL, Z mask on, alpha test GREATER 0x5C, alpha-sort 2, program 4; the 8 x 8 patches, then the mixed ones.
 * The sparkle matrix is DrawPatches': the camera position (the view's inverse) x cDetailSystem_m_SpinScale wrapped to
 * 0 .. 2 pi, then identity turned about X by the y angle, about Y by the x angle and about Z by the z angle.
 */
void cPCGraphicsMan::snowSparkles()
{
    int n8 = mNumSparkle8x8, nm = mNumSparkleMixed;
    mNumSparkle8x8 = mNumSparkleMixed = 0;
    if (cRenderToggles_m_DisableSparkles != 0 || !GfxEffectsEnabled() || n8 + nm == 0)
        return;
    double t0 = GfxNowMs();
    const t4Matrix& view = *GetView();
    float cam[3];
    for (int e = 0; e < 3; e++) {           // -(t R^T): the camera's world position
        const float* t = &view.row[3].x;
        const float* r = &view.row[e].x;
        cam[e] = -(t[0] * r[0] + t[1] * r[1] + t[2] * r[2]);
    }
    float ry = Wrap(cam[1] * cDetailSystem_m_SpinScale);
    float rx = Wrap(cam[0] * cDetailSystem_m_SpinScale);
    float rz = Wrap(cam[2] * cDetailSystem_m_SpinScale);
    t4Matrix sparkle;
    memset(&sparkle, 0, sizeof sparkle);
    sparkle.row[0].x = sparkle.row[1].y = sparkle.row[2].z = sparkle.row[3].w = 1.0f;
    Rotate(&sparkle, 1.0f, 0.0f, 0.0f, ry);
    Rotate(&sparkle, 0.0f, 1.0f, 0.0f, rx);
    Rotate(&sparkle, 0.0f, 0.0f, 1.0f, rz);

    sDrawState* ds = m_pCurrentDrawState;
    sDrawState saved = *ds;
    ds->m_bitGroups[0] = (ds->m_bitGroups[0] & ~0x3CCu) | 0x30u;   // Render_B370's edits of the game's state
    ds->m_bitGroups[3] &= 0xC0000000u;
    ds->m_textureState.m_texid[0] = (short)_EffectTexMap[m_SnowSparkleTextureId[6]];
    ds->m_bitGroups[1] = (ds->m_bitGroups[1] & ~0x7Cu) | 0x54u;
    ds->m_bitGroups[2] = (ds->m_bitGroups[2] & ~0x3E0u) | 0x80u;
    ds->m_bitGroups[1] = (ds->m_bitGroups[1] & 0xFE7FFFFFu) | 0x800000u;
    ds->m_bitGroups[1] = (ds->m_bitGroups[1] & 0xFFCFFFFFu) | 0x300000u;
    ds->m_bitGroups[1] = (ds->m_bitGroups[1] & 0xFFF00FFFu) | 0x5C000u;
    ds->m_bitGroups[1] = (ds->m_bitGroups[1] & 0xFFBFFFFFu) | 0x400000u;
    updateMatrices();
    ds->m_bitGroups[0] = (ds->m_bitGroups[0] & ~0x3C0u) | 0x100u;
    ds->m_bitGroups[3] &= 0xC0000000u;
    ds->m_bitGroups[1] = (ds->m_bitGroups[1] & ~3u) | 2u;
    ds->m_bitGroups[2] &= 0xE00003FFu;

    sStats.mDensity = m_SnowSparkleDensity[6];
    enum { kMaxVerts = 60000 };
    t4Matrix sw = screenWorld();
    sGfxVertex* out = addDraw(kMaxVerts, !mViewport.mOrthographic);
    int used = 0;
    if (out) {
        tagProj(sw, mList.mNumDraws - 1);
        for (int i = 0; i < n8 + nm; i++)
            used += sparklePatch(i < n8 ? mSparkle8x8[i] : mSparkleMixed[i - n8], sparkle, sw, out + used,
                                 kMaxVerts - used);
        finishParticles(kMaxVerts, used);
    }
    *ds = saved;
    sStats.mCalls++;
    sStats.mPatches += n8 + nm;
    sStats.mDrawn += used / 6;
    if (mStatsEvery && sStats.mCalls >= mStatsEvery) {
        HostLog("gfx", "sparkles (%d DrawPatches): density %g; %d patches, %d flagged; %d tried, %d facing away, %d"
                " outside, %d drawn", sStats.mCalls, (double)sStats.mDensity, sStats.mPatches, sStats.mFlagged,
                sStats.mTried, sStats.mBack, sStats.mClipped, sStats.mDrawn);
        memset(&sStats, 0, sizeof sStats);
    }
    mStats.mEffectMs += GfxNowMs() - t0;
}

/**
 * addSnowSparklePass and program 0x1460 for one patch: nothing unless flag 0x800000; count = |max - min|^2 x
 * (cDetailSystem_m_PS2SparkleCount x 3.333e-7) x m_SnowSparkleDensity[6] (every entry here has mLod 2: never
 * halved), its low 16 bits as the loop count (MTIR). With q the 16 coefficient vectors and K = 1.0441176 (0x3F85A5A5),
 * the seeds start as v = (q1.x + q2.w, q2.y + q1.y, q3.z + q0.w) + K, s = sum(q0 + q1 + K), t = sum(q1 + q2 + K),
 * s^2 = s^3 = t^3 = 0; each sparkle steps them (the listing's order), draws s and t in [0, 1) and a random vector
 * v - 1.5, and evaluates P(s, t) = sum_a row_a(s) t^(3-a) + (0, 0, 12). Its dot with d = (S0 g.x + S1 g.y + S2 g.z)
 * + S2 g.w (S = the sparkle matrix's rows, g = the guard-band matrix's z row; the program loads row 2 twice) gives
 * the sprite's alpha, min(dot, 1) x 128 truncated; dot < 0 skips it, and so does a centre outside the guard band
 * (CLIPW). The sprite: half-size |size x focal / w| clamped to min .. max pixels, (0, 0) at centre + half, (1, 1) at
 * centre - half, RGB 128, the centre's depth. @p sparkle: the sparkle matrix; @p screen: screenWorld.
 * @return the vertices written to @p out (at most @p room)
 */
int cPCGraphicsMan::sparklePatch(const tPatchRecord* patch, const t4Matrix& sparkle, const t4Matrix& screen,
                                 sGfxVertex* out, int room)
{
    if ((patch->m_iFlags & 0x800000) == 0)
        return 0;
    sStats.mFlagged++;
    float bz = patch->m_fvMin.m[2] - patch->m_fvMax.m[2];
    float bx = patch->m_fvMin.m[0] - patch->m_fvMax.m[0];
    float by = patch->m_fvMin.m[1] - patch->m_fvMax.m[1];
    int count = (int)((bx * bx + by * by + bz * bz) * (cDetailSystem_m_PS2SparkleCount * 3.3333333249174757e-07f) *
                      m_SnowSparkleDensity[6]);
    if (count <= 0)
        return 0;
    count &= 0xFFFF;                        // MTIR: the low 16 bits; 0 runs the loop 65536 times
    if (count == 0)
        count = 0x10000;
    const float* q[16];
    for (int k = 0; k < 4; k++) {
        q[k] = patch->m_fBm0[k], q[4 + k] = patch->m_fBm1[k];
        q[8 + k] = patch->m_fBm2[k], q[12 + k] = patch->m_fBm3[k];
    }
    // the view vector d: the guard band's z row through the sparkle matrix (row 2 standing in for row 3)
    const t4Vector& g = mGuardBandMatrix.row[2];
    float d[3];
    for (int e = 0; e < 3; e++) {
        const float* s0 = &sparkle.row[0].x;
        const float* s1 = &sparkle.row[1].x;
        const float* s2 = &sparkle.row[2].x;
        d[e] = ((s0[e] * g.x + s1[e] * g.y) + s2[e] * g.z) + s2[e] * g.w;
    }
    const float kK = 1.0441175699234009f;
    float a0[3], a1[3];
    for (int e = 0; e < 3; e++) {
        a0[e] = (q[0][e] + q[1][e]) + kK;
        a1[e] = (q[1][e] + q[2][e]) + kK;
    }
    float s = (a0[2] + a0[1]) + a0[0], t = (a1[2] + a1[1]) + a1[0];
    float s2 = 0.0f, s3 = 0.0f, t3 = 0.0f;
    float v[3] = {(q[1][0] + q[2][3]) + kK, (q[2][1] + q[1][1]) + kK, (q[3][2] + q[0][3]) + kK};
    const t4Matrix& gb = mGuardBandMatrix;
    float size = cDetailSystem_m_PS2SparkleSize;
    float lo = cDetailSystem_m_PS2MinSparkleSize, hi = cDetailSystem_m_PS2MaxSparkleSize;
    float focalX = mViewport.mScreen.row[0].x, focalY = mViewport.mScreen.row[1].y;
    int used = 0;
    sSparkleRandom r;
    for (int i = 0; i < count; i++) {
        sStats.mTried++;
        v[2] = v[2] + s3;
        v[0] = v[0] + s2;
        v[1] = v[1] + t;
        float seed = v[2] + t3;
        v[0] = v[0] + v[1];
        v[1] = v[1] + v[2];
        r.init(seed);
        v[2] = r.next();
        r.init(v[0]);
        seed = s + t;
        v[0] = r.next();
        r.init(v[1]);
        v[1] = r.next();
        float seedT = t + seed;
        r.init(seed);
        s = r.next() - 1.0f;
        for (int e = 0; e < 3; e++)
            v[e] = v[e] - 1.5f;
        r.init(seedT);
        t = r.next() - 1.0f;
        s2 = s * s;
        float t2 = t * t;
        t3 = t2 * t;
        float dot = (v[0] * d[0] + v[1] * d[1]) + v[2] * d[2];
        s3 = s2 * s;
        if (dot < 0.0f) {
            sStats.mBack++;
            continue;
        }
        float p[3];
        for (int e = 0; e < 3; e++) {
            float row[4];
            for (int a = 0; a < 4; a++)
                row[a] = ((q[4 * a][e] * s3 + q[4 * a + 1][e] * s2) + q[4 * a + 2][e] * s) + q[4 * a + 3][e];
            p[e] = ((row[0] * t3 + row[1] * t2) + row[2] * t) + row[3];
        }
        p[2] = p[2] + 12.0f;
        float cx = ((gb.row[0].x * p[0] + gb.row[1].x * p[1]) + gb.row[2].x * p[2]) + gb.row[3].x;
        float cy = ((gb.row[0].y * p[0] + gb.row[1].y * p[1]) + gb.row[2].y * p[2]) + gb.row[3].y;
        float cz = ((gb.row[0].z * p[0] + gb.row[1].z * p[1]) + gb.row[2].z * p[2]) + gb.row[3].z;
        float cw = ((gb.row[0].w * p[0] + gb.row[1].w * p[1]) + gb.row[2].w * p[2]) + gb.row[3].w;
        float aw = cw < 0.0f ? -cw : cw;
        if (cx > aw || cx < -aw || cy > aw || cy < -aw || cz > aw || cz < -aw) {
            sStats.mClipped++;
            continue;
        }
        float sx = screen.row[0].x * p[0] + screen.row[1].x * p[1] + screen.row[2].x * p[2] + screen.row[3].x;
        float sy = screen.row[0].y * p[0] + screen.row[1].y * p[1] + screen.row[2].y * p[2] + screen.row[3].y;
        float sz = screen.row[0].z * p[0] + screen.row[1].z * p[1] + screen.row[2].z * p[2] + screen.row[3].z;
        float sw = screen.row[0].w * p[0] + screen.row[1].w * p[1] + screen.row[2].w * p[2] + screen.row[3].w;
        if (sw <= 0.0f || used + 6 > room) {
            sStats.mClipped++;
            continue;
        }
        float hx = size * focalX / sw, hy = size * focalY / sw;
        hx = hx < 0.0f ? -hx : hx;
        hy = hy < 0.0f ? -hy : hy;
        hx = (hx < lo ? lo : (hx > hi ? hi : hx)) * sw;
        hy = (hy < lo ? lo : (hy > hi ? hi : hy)) * sw;
        int alpha = (int)((dot < 1.0f ? dot : 1.0f) * 128.0f);
        // corner 0 = centre + half with ST (0, 0); corner 1 = centre - half with (1, 1)
        float cxs[2] = {sx + hx, sx - hx}, cys[2] = {sy + hy, sy - hy};
        static const int kOrder[6][2] = {{0, 0}, {1, 0}, {0, 1}, {1, 0}, {1, 1}, {0, 1}};
        for (int k = 0; k < 6; k++) {
            int ix = kOrder[k][0], iy = kOrder[k][1];
            sGfxVertex* o = &out[used++];
            o->mX = cxs[ix] / (kGfxScreenWidth * 0.5f) - sw;
            o->mY = sw - cys[iy] / (kGfxScreenHeight * 0.5f);
            o->mZ = sw - sz;
            o->mW = sw;
            o->mU = (float)ix, o->mV = (float)iy;
            o->mR = o->mG = o->mB = 128;
            o->mA = (unsigned char)alpha;
        }
    }
    return used;
}
