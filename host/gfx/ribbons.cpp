// Host platform layer: plat/gfx, the board trails and the board wake (round S6; docs/port/RENDERER3D.md "S6 results",
// VU1.md §3). Never compiled by the PS2 build.
//
// Both slots send ribbons to chain 3's program 0x3A00 / 0x3A08 on the PS2. That program interleaves two rings of
// tBxVertex (ring A's vertex k, then ring B's), scales each vertex's alpha by clamp(fa + k * fb, 0, 1) (ITOF0, MUL,
// FTOI0) and branches into the tri-strip kernel 0x12B8, the one RenderTriStrip uses. So a ribbon here is a strip
// through cPCGraphicsMan::addStrip with the same batching as cPS2GraphicsMan::sendTrailRibbon / sendWakeRibbon.
#include <string.h>

#include "framepace.h"
#include "pcgraphicsman.h"
#include "gfxslots.h"
#include "charcache.h"
#include "../plat/hostlog.h"

#include "render/2drender.h"
#include "ai/riderhandler.h"

extern sDrawState gRibbonDefaultDrawState __asm__("sDrawState_s_defaultDrawState");
extern int cBoardTrail_m_Texture;           // { int texIndex; }: the effect texture (renderstateman: 55, "btrl")
extern int cBoardTrail_m_DrawFixupLayer;    // { int fba; }: the debug menu's "Draw Fixup Layer"

namespace {

enum {
    kTrailRing = 54,            ///< vertices per trail ring (cPS2GraphicsMan::sendTrailRibbon's modulus)
    kRibbonBatch = 36           ///< vertices per ring and VU1 batch
};

/** 0x3A00's alpha: FTOI0(ITOF0(a) * clamp(m, 0, 1)). */
int ScaleAlpha(int a, float m)
{
    m = m < 0.0f ? 0.0f : (m > 1.0f ? 1.0f : m);
    return (int)((float)a * m);
}

/** One batch of 0x3A00: rings @p a and @p b at @p index[0..n), interleaved into @p out (2n vertices). */
void Interleave(tBxVertex* out, const tBxVertex* a, const tBxVertex* b, const int* index, int n, float fa, float fb)
{
    for (int k = 0; k < n; k++) {
        float m = fa + fb * (float)k;
        out[2 * k] = a[index[k]];
        out[2 * k].a = (unsigned int)ScaleAlpha((int)a[index[k]].a, m);
        out[2 * k + 1] = b[index[k]];
        out[2 * k + 1].a = (unsigned int)ScaleAlpha((int)b[index[k]].a, m);
    }
}

}  // namespace

/**
 * cPS2GraphicsMan::sendTrailRibbon's batches: @p count vertices of rings @p ia / @p ib from @p start (mod 54), 36 per
 * batch with one vertex of overlap, the alpha multiplier @p fa growing by @p fb per vertex (and by fb * 36 per batch,
 * so the overlap vertex steps). Each batch becomes a strip with @p st's GS state; @p farZ puts every vertex at the far
 * plane (pass 3's guard band with z scale and offset 0). @return the triangles queued
 */
int cPCGraphicsMan::trailRibbon(tBxVertex** rings, int start, int count, int ia, int ib, float fa, float fb,
                                const sGfxRenderState& st, int farZ)
{
    int tris = 0;
    tBxVertex strip[2 * kRibbonBatch];
    int index[kRibbonBatch];
    while (count > 0) {
        int n = count < 37 ? count : kRibbonBatch;
        for (int k = 0; k < n; k++)
            index[k] = (start + k) % kTrailRing;
        Interleave(strip, rings[ia], rings[ib], index, n, fa, fb);
        sGfxDraw* d = addStrip(strip, 2 * n);
        if (d) {
            d->mState = st;
            // round FX1: the last batch ends at the trail's newest pair (renderBoardTrails: the ring's head)
            if (count == n && GfxPaceKeep())
                GfxDrawListAddFx(&mList, kGfxFxRibbonHead, rings[ia], 0, 0, 0);
            if (farZ)
                for (int i = 0; i < d->mNumVertices; i++)
                    mList.mVertices[d->mFirstVertex + i].mZ = mList.mVertices[d->mFirstVertex + i].mW;
            tris += 2 * n - 2;
        }
        fa += fb * (float)n;
        count -= n;
        if (count > 0) {
            count++;
            start = (start + n - 1) % kTrailRing;
        }
    }
    return tris;
}

/**
 * RenderMultipleBoardTrails (slot 89; cPS2GraphicsMan::RenderMultipleBoardTrails): the trails as the carved groove they
 * are on the PS2. The draw state becomes the default one with layer 3, blend mode 5, Z mask, Z test ALWAYS and the
 * texture _EffectTexMap[cBoardTrail_m_Texture]; one defer entry holds every pass, so the passes keep their order:
 *   1. ribbon 0-1 (the footprint, flat, untextured, no blend), alpha only, Z test ALWAYS: frame alpha = the ribbon's;
 *   2. the same with Z GEQUAL and FBA: alpha bit 7 where the footprint is visible (here: the mask plane = 1);
 *   3. the same where bit 7 is set (DATE / DATM 1), Z writes on, the guard band's z at 0: depth = far there;
 *   4. RGB again, Z GEQUAL: the textured groove ribbons 2-0, 0-3, 3-4, 4-1, 1-5 with each trail's own alpha (FBA
 *      when the fixup layer is on: mask plane = 2), seen through the hole pass 3 cut in the depth;
 *   5. with the fixup layer: ribbon 0-1 textured where bit 7 is clear (mask plane still 1) and Z GEQUAL.
 * The mask plane is cleared before pass 1. The draw state is left as the default one, as retail leaves it.
 */
void cPCGraphicsMan::RenderMultipleBoardTrails(BoardTrailInfoT* trails, int numTrails)
{
    GFX_SLOT("RenderMultipleBoardTrails", "%d", numTrails);
    sDrawState* ds = m_pCurrentDrawState;
    *ds = gRibbonDefaultDrawState;
    ds->m_bitGroups[2] = (ds->m_bitGroups[2] & ~0x3E0u) | 0x60u;
    ds->m_bitGroups[0] = (ds->m_bitGroups[0] & ~0x3C0u) | 0xC0u;
    ds->m_bitGroups[3] &= 0xC0000000u;
    ds->m_bitGroups[1] = (ds->m_bitGroups[1] & ~0x400000u) | 0x400000u;
    ds->m_bitGroups[1] = (ds->m_bitGroups[1] & ~0x1800000u) | 0x1000000u;
    ds->m_bitGroups[1] &= ~0x300000u;
    ds->m_bitGroups[1] &= ~0xFF000u;
    ds->m_bitGroups[1] = (ds->m_bitGroups[1] & ~0x7Cu) | 0x14u;
    ds->m_textureState.m_texid[0] = (short)_EffectTexMap[cBoardTrail_m_Texture];
    int fixup = cBoardTrail_m_DrawFixupLayer != 0;
    if (GfxEffectsEnabled() && numTrails > 0) {
        double t0 = GfxNowMs();
        // the textured state from the draw state (blend 5, MODULATE, CLAMP from word 0), then the passes' GS edits
        sGfxRenderState tex = stateFor(1);
        tex.mAlphaTest = 0;                     // TEST: ATE off in every pass
        tex.mZTest = 1;
        sGfxRenderState flat = tex;             // PRIM 4: flat, untextured, no blend
        flat.mTexture = -1;
        flat.mBlend = 0;
        flat.mZWrite = 0;
        flat.mZFunc = kGfxZAlways;
        flat.mWriteMask = kGfxWriteNoRgb;       // FRAME.FBMSK 0xFFFFFF
        sGfxRenderState p1 = flat, p2 = flat, p3 = flat;
        p1.mStencil = kGfxStencilClear;
        p2.mZFunc = kGfxZGEqual;
        p2.mWriteMask = kGfxWriteNoRgb | kGfxWriteNoAlpha;
        p2.mStencil = kGfxStencilWrite, p2.mStencilRef = 1;
        p3.mZWrite = 1;
        p3.mStencil = kGfxStencilTest, p3.mStencilRef = 1;
        tex.mZFunc = kGfxZGEqual;
        tex.mZWrite = 1;
        sGfxRenderState p4 = tex, p5 = tex;
        if (fixup)
            p4.mStencil = kGfxStencilWrite, p4.mStencilRef = 2;
        p5.mStencil = kGfxStencilTest, p5.mStencilRef = 1;
        static int sLog = -2;
        if (sLog == -2) {
            const char* v = GfxGetEnv("SSX3_TRAIL_LOG");
            sLog = v ? 0 : -1;
            for (; v && *v >= '0' && *v <= '9'; v++)
                sLog = sLog * 10 + (*v - '0');
        }
        if (sLog >= 0 && mFrameCount == sLog) {    // debug: the first trail's rings
            const BoardTrailInfoT& t = trails[0];
            HostLog("gfx", "trails %d fixup %d tex %d st %08x %08x; trail 0 start %d len %d alpha %g %g", numTrails,
                    fixup, tex.mTexture, ds->m_bitGroups[0], ds->m_bitGroups[1], t.startIndex, t.stripLength,
                    t.alphaMultiplier, t.alphaDelta);
            for (int r = 0; r < 6; r++)
                for (int k = 0; k < t.stripLength; k += t.stripLength / 3 + 1) {
                    const tBxVertex& v = t.verts[r][(t.startIndex + k) % kTrailRing];
                    HostLog("gfx", "  ring %d k %d uvq %g %g %g c %u %u %u %u p %g %g %g %g", r, k, v.u, v.v, v.one,
                            v.r, v.g, v.b, v.a, v.p.x, v.p.y, v.p.z, v.p.w);
                }
        }
        static const int kGroove[5][2] = {{2, 0}, {0, 3}, {3, 4}, {4, 1}, {1, 5}};
        for (int pass = 0; pass < 5; pass++) {
            if (pass == 4 && !fixup)
                break;
            for (int i = 0; i < numTrails; i++) {
                const BoardTrailInfoT& t = trails[i];
                if (t.stripLength < 2)
                    continue;
                if (pass < 3) {
                    const sGfxRenderState& st = pass == 0 ? p1 : (pass == 1 ? p2 : p3);
                    mStats.mTrailTris += trailRibbon(t.verts, t.startIndex, t.stripLength, 0, 1, 0.0f, 0.0f, st,
                                                     pass == 2);
                    if (pass == 0)
                        p1.mStencil = 0;        // the clear goes with the first draw only
                } else if (pass == 3) {
                    for (int r = 0; r < 5; r++)
                        mStats.mTrailTris += trailRibbon(t.verts, t.startIndex, t.stripLength, kGroove[r][0],
                                                         kGroove[r][1], t.alphaMultiplier, t.alphaDelta, p4, 0);
                } else {
                    mStats.mTrailTris += trailRibbon(t.verts, t.startIndex, t.stripLength, 0, 1, t.alphaMultiplier,
                                                     t.alphaDelta, p5, 0);
                }
                if (pass == 0)
                    mStats.mTrails++;
            }
        }
        mStats.mEffectMs += GfxNowMs() - t0;
    }
    ds->m_bitGroups[0] &= ~0x3C0u;
    ds->m_bitGroups[3] &= 0xC0000000u;
    *ds = gRibbonDefaultDrawState;
}

/**
 * RenderBoardWake (slot 90; cPS2GraphicsMan::RenderBoardWake): the ribbons between neighbouring rows of the wake, with
 * the caller's draw state (cBoardWakeFX::render: texture "wake", layer 7, blend 5, Z mask). sendWakeRibbon's batches:
 * the first sends vertex @p startIndex inline then the rest of the ring; a later batch sends vertex 1 of the row
 * inline (retail's quirk: its index is not the batch's start), then the ring from where the last batch stopped. The
 * draw state is left as the default one, as retail leaves it.
 */
void cPCGraphicsMan::RenderBoardWake(tBoardWakeVertex** verts, int numSegmentsWide, int startIndex, int numIndices,
                                     int stripLength, float alphaMultiplier, float alphaDelta)
{
    GFX_SLOT("RenderBoardWake", "%d, %d, %d, %d", numSegmentsWide, startIndex, numIndices, stripLength);
    sDrawState* ds = m_pCurrentDrawState;
    if (GfxEffectsEnabled() && numIndices > 0) {
        double t0 = GfxNowMs();
        tBxVertex** rows = (tBxVertex**)verts;
        tBxVertex strip[2 * kRibbonBatch];
        int index[kRibbonBatch];
        for (int r = 0; r + 1 < numSegmentsWide; r++) {
            int start = startIndex, count = stripLength, first = 1;
            float alpha = alphaMultiplier;
            while (count > 0) {
                int n = count < 37 ? count : kRibbonBatch;
                int head = numIndices - start < n ? numIndices - start : n;
                int k = 1;
                if (first)
                    k = start, head--, start++;
                int m = 0;
                index[m++] = k;
                for (int i = 0; i < head && m < n; i++)
                    index[m++] = start + i;
                for (int i = 0; m < n; i++)
                    index[m++] = i;
                Interleave(strip, rows[r], rows[r + 1], index, n, alpha, alphaDelta);
                if (addStrip(strip, 2 * n))
                    mStats.mWakeTris += 2 * n - 2;
                count -= n;
                alpha += alphaDelta * (float)n;
                if (count > 0) {
                    start = (start + n - 1) % numIndices;
                    count++;
                    first = 0;
                }
            }
        }
        mStats.mWakes++;
        mStats.mEffectMs += GfxNowMs() - t0;
    }
    ds->m_bitGroups[0] &= ~0x3C0u;
    ds->m_bitGroups[3] &= 0xC0000000u;
    *ds = gRibbonDefaultDrawState;
}

// ---- round J1: RenderTriStrip ribbons between ticks -------------------------------------------------------------
//
// cAirStreamerFX::render (the trail of an airborne board), cSpeedBoostFX::render (the boost ribbons) and
// cTrickBoostFX::render (the trick boost's board blur) build their strips each tick from a ring of stored rows, moved
// by the rider's current state: + 0.7 x the hips' position, +- the board's axis x half the width, the head row
// rewritten; the ring steps every tick or every second one. Re-projected only, a strip stood still in the world for a
// tick while the rider moved on, then jumped. Here each strip keeps its world vertices; a picture pairs the rows of
// the two ticks (the shift along the ring with the most rigid motion) and draws them between.

namespace {

enum {
    kStripMaxVerts = 128,       ///< longer strips are not kept (the effects above send at most 52)
    kStripMaxShift = 3          ///< the most rows a ring steps in a tick
};

/** A kept strip: the header, then mNum sStripVertex. */
struct sStripHead {
    int mNum;
    int mClampU, mClampV;       ///< the draw's CLAMP (a V that wraps is lerped forward under REPEAT)
    int mPad;
};

/** A kept strip vertex: tBxVertex's world position, its texture coordinates and its colour (GS bytes). */
struct sStripVertex {
    float mP[4];
    float mU, mV, mQ;
    unsigned char mRgba[4];
};

/** A kept strip's rows: @c lead (1: an odd leading vertex) and @c rows vertex pairs after it. */
struct sStripView {
    const sStripHead* mHead;
    const sStripVertex* mV;
    int mLead, mRows;
};

int StripView(const sGfxFx& f, const unsigned char* data, sStripView* v)
{
    if (f.mKind != kGfxFxStrip || f.mSize < (int)sizeof(sStripHead))
        return 0;
    v->mHead = (const sStripHead*)data;
    int n = v->mHead->mNum;
    if (n < 3 || f.mSize < (int)sizeof(sStripHead) + n * (int)sizeof(sStripVertex))
        return 0;
    v->mV = (const sStripVertex*)(data + sizeof(sStripHead));
    v->mLead = n & 1;
    v->mRows = (n - v->mLead) / 2;
    return 1;
}

/** The middle of row @p r (the side offsets cancel). */
void RowMid(const sStripView& s, int r, double out[3])
{
    const sStripVertex* v = s.mV + s.mLead + 2 * r;
    for (int k = 0; k < 3; k++)
        out[k] = 0.5 * ((double)v[0].mP[k] + v[1].mP[k]);
}

/**
 * The shift @p *shift (older row i is newer row i + shift) whose rows move most alike, past the older head (it is
 * rewritten each tick), and their mean motion @p meanD. Near-ties go to the smaller shift. @return the spread (mean
 * squared deviation from the mean motion), or -1 when no shift has two rows to compare
 */
double StripAlign(const sStripView& a, const sStripView& b, int* shift, double meanD[3])
{
    double best = -1.0;
    double costs[kStripMaxShift + 1], means[kStripMaxShift + 1][3];
    for (int d = 0; d <= kStripMaxShift; d++) {
        costs[d] = -1.0;
        int last = a.mRows < b.mRows - d ? a.mRows : b.mRows - d;
        if (last - 1 < 2)
            continue;
        double sum[3] = {0.0, 0.0, 0.0}, sq = 0.0;
        for (int i = 1; i < last; i++) {
            double ma[3], mb[3];
            RowMid(a, i, ma);
            RowMid(b, i + d, mb);
            for (int k = 0; k < 3; k++) {
                double x = mb[k] - ma[k];
                sum[k] += x, sq += x * x;
            }
        }
        int c = last - 1;
        double spread = sq / c;
        for (int k = 0; k < 3; k++)
            means[d][k] = sum[k] / c, spread -= means[d][k] * means[d][k];
        costs[d] = spread < 0.0 ? 0.0 : spread;
        if (best < 0.0 || costs[d] < best)
            best = costs[d];
    }
    if (best < 0.0) {           // too short to tell: the growth, no motion
        int d = b.mRows - a.mRows;
        *shift = d < 0 ? 0 : (d > kStripMaxShift ? kStripMaxShift : d);
        meanD[0] = meanD[1] = meanD[2] = 0.0;
        return -1.0;
    }
    for (int d = 0; d <= kStripMaxShift; d++)
        if (costs[d] >= 0.0 && costs[d] <= best * 1.25 + 0.01) {
            *shift = d;
            memcpy(meanD, means[d], sizeof means[d]);
            return costs[d];
        }
    return -1.0;
}

/** (x, y, z, w) x @p m, as cPCGraphicsMan::addStrip (Apply, then ToClip), with @p s's texture and colour. */
void StripOut(sGfxVertex* o, const float p[4], float u, float v, float q, const unsigned char rgba[4],
              const float m[4][4])
{
    float sx = m[0][0] * p[0] + m[1][0] * p[1] + m[2][0] * p[2] + m[3][0] * p[3];
    float sy = m[0][1] * p[0] + m[1][1] * p[1] + m[2][1] * p[2] + m[3][1] * p[3];
    float sz = m[0][2] * p[0] + m[1][2] * p[1] + m[2][2] * p[2] + m[3][2] * p[3];
    float sw = m[0][3] * p[0] + m[1][3] * p[1] + m[2][3] * p[2] + m[3][3] * p[3];
    o->mX = sx / (kGfxScreenWidth * 0.5f) - sw;
    o->mY = sw - sy / (kGfxScreenHeight * 0.5f);
    o->mZ = sw - sz;
    o->mW = sw;
    float r = q != 0.0f ? 1.0f / q : 1.0f;
    o->mU = u * r;
    o->mV = v * r;
    o->mR = rgba[0], o->mG = rgba[1], o->mB = rgba[2], o->mA = rgba[3];
}

/** @p a's texture coordinate as one to lerp toward @p b: a REPEAT coordinate that wrapped is unwrapped. */
float Unwrap(float a, float b, int clamp)
{
    if (b - a > 0.5f)
        return clamp ? b : a + 1.0f;
    if (a - b > 0.5f)
        return clamp ? b : a - 1.0f;
    return a;
}

/** Vertex @p va .. @p vb at @p alpha (k = 1 - alpha) into @p o (world), alpha 1 giving @p vb exactly. */
void StripLerp(sStripVertex* o, const sStripVertex& va, const sStripVertex& vb, float alpha, float k,
               const sStripHead& h)
{
    for (int j = 0; j < 4; j++)
        o->mP[j] = va.mP[j] * k + vb.mP[j] * alpha;
    o->mU = Unwrap(va.mU, vb.mU, h.mClampU) * k + vb.mU * alpha;
    o->mV = Unwrap(va.mV, vb.mV, h.mClampV) * k + vb.mV * alpha;
    o->mQ = va.mQ * k + vb.mQ * alpha;
    for (int j = 0; j < 4; j++)
        o->mRgba[j] = (unsigned char)((float)va.mRgba[j] * k + (float)vb.mRgba[j] * alpha + 0.5f);
}

}  // namespace

static const void* sStripKey;       ///< GfxStripKey's

void GfxStripKey(const void* key)
{
    sStripKey = key;
}

int GfxRibbonEye(float eye[3])
{
    cPCGraphicsMan* gm = cPCGraphicsMan::sSunMan;   // the live PC renderer (0: the null one)
    if (!gm)
        return 0;
    // the eye is where a point's x, y and w all come out 0: three planes (row vectors: a column of the matrix each)
    const t4Matrix m = gm->immediateView();
    double p[3][4];
    for (int i = 0; i < 4; i++)
        p[0][i] = m.row[i].x, p[1][i] = m.row[i].y, p[2][i] = m.row[i].w;
    double c[3][3];                     // c[k]: the cross product of the other two planes' normals
    for (int k = 0; k < 3; k++) {
        const double *a = p[(k + 1) % 3], *b = p[(k + 2) % 3];
        for (int j = 0; j < 3; j++)
            c[k][j] = a[(j + 1) % 3] * b[(j + 2) % 3] - a[(j + 2) % 3] * b[(j + 1) % 3];
    }
    const double det = p[0][0] * c[0][0] + p[0][1] * c[0][1] + p[0][2] * c[0][2];
    if (det > -1e-9 && det < 1e-9)
        return 0;
    for (int j = 0; j < 3; j++)
        eye[j] = (float)(-(p[0][3] * c[0][j] + p[1][3] * c[1][j] + p[2][3] * c[2][j]) / det);
    return 1;
}

void GfxStripTag(sGfxDrawList* list, const tBxVertex* src, int numVerts, const void* key)
{
    if (sStripKey)
        key = sStripKey;
    if (numVerts < 3 || numVerts > kStripMaxVerts || list->mNumDraws <= 0)
        return;
    const sGfxDraw& d = list->mDraws[list->mNumDraws - 1];
    int size = (int)sizeof(sStripHead) + numVerts * (int)sizeof(sStripVertex);
    unsigned char* st = GfxDrawListAddFx(list, kGfxFxStrip, key, 0, size, 3 * (numVerts - 2));
    if (!st)
        return;
    sStripHead* h = (sStripHead*)st;
    h->mNum = numVerts;
    h->mClampU = d.mState.mClampU, h->mClampV = d.mState.mClampV, h->mPad = 0;
    sStripVertex* v = (sStripVertex*)(st + sizeof(sStripHead));
    for (int i = 0; i < numVerts; i++) {
        const tBxVertex& s = src[i];
        v[i].mP[0] = s.p.x, v[i].mP[1] = s.p.y, v[i].mP[2] = s.p.z, v[i].mP[3] = s.p.w;
        v[i].mU = s.u, v[i].mV = s.v, v[i].mQ = s.one;
        v[i].mRgba[0] = (unsigned char)s.r, v[i].mRgba[1] = (unsigned char)s.g;
        v[i].mRgba[2] = (unsigned char)s.b, v[i].mRgba[3] = (unsigned char)s.a;
    }
}

float GfxStripPairCost(const sGfxFx& a, const unsigned char* dataA, const sGfxFx& b, const unsigned char* dataB,
                       float maxStep, int* maxVertices)
{
    sStripView va, vb;
    if (!StripView(a, dataA, &va) || !StripView(b, dataB, &vb) || va.mLead != vb.mLead)
        return -1.0f;
    *maxVertices = 3 * (va.mHead->mNum + vb.mHead->mNum);
    double dh = 0.0;
    for (int k = 0; k < 3; k++) {
        double x = (double)vb.mV[0].mP[k] - va.mV[0].mP[k];
        dh += x * x;
    }
    if (dh > (double)maxStep * maxStep)
        return -1.0f;
    int shift;
    double meanD[3];
    double spread = StripAlign(va, vb, &shift, meanD);
    if (spread < 0.0)
        return (float)(0.25 * dh);
    return (float)(spread + 0.25 * (meanD[0] * meanD[0] + meanD[1] * meanD[1] + meanD[2] * meanD[2]));
}

int GfxStripEval(const sGfxFx& a, const unsigned char* dataA, const sGfxFx& b, const unsigned char* dataB,
                 float alpha, const float screenWorld[4][4], sGfxVertex* out)
{
    static int sOn = -1;        // SSX3_PACE_STRIPS=0: the strips as the newer tick's, re-projected (round FX1)
    if (sOn < 0) {
        const char* e = GfxGetEnv("SSX3_PACE_STRIPS");
        sOn = !e || *e != '0';
    }
    sStripView va, vb;
    if (!sOn || !StripView(a, dataA, &va) || !StripView(b, dataB, &vb) || va.mLead != vb.mLead || va.mRows < 1
        || vb.mRows < 1)
        return -1;
    if (a.mSize == b.mSize && !memcmp(dataA, dataB, (size_t)b.mSize))
        return -1;              // the same strip both ticks: B's, re-projected
    int shift;
    double meanD[3];
    StripAlign(va, vb, &shift, meanD);
    const float k = 1.0f - alpha;
    const sStripHead& h = *vb.mHead;
    // the rows newest first: B's rows with their partners (a new row grows out of A's head row), then A's rows that
    // B no longer has, carried along by the mean motion and fading out
    sStripVertex rows[2 * kStripMaxVerts + 1];
    int n = 0;
    if (vb.mLead)
        StripLerp(&rows[n++], va.mV[0], vb.mV[0], alpha, k, h);
    for (int j = 0; j < vb.mRows; j++) {
        int i = j - shift;
        i = i < 0 ? 0 : (i >= va.mRows ? va.mRows - 1 : i);
        for (int e = 0; e < 2; e++)
            StripLerp(&rows[n++], va.mV[va.mLead + 2 * i + e], vb.mV[vb.mLead + 2 * j + e], alpha, k, h);
    }
    for (int i = vb.mRows - shift; alpha < 1.0f && i < va.mRows; i++) {
        if (i < 1 || n + 2 > 2 * kStripMaxVerts + 1)
            continue;
        for (int e = 0; e < 2; e++) {
            sStripVertex& o = rows[n++];
            o = va.mV[va.mLead + 2 * i + e];
            for (int j = 0; j < 3; j++)
                o.mP[j] = (float)((double)o.mP[j] + meanD[j] * alpha);
            o.mRgba[3] = (unsigned char)((float)o.mRgba[3] * k + 0.5f);
        }
    }
    if ((n - 2) * 3 > b.mMaxVertices)
        return -1;
    int used = 0;
    for (int s = 0; s + 2 < n; s++)
        for (int e = 0; e < 3; e++, used++) {
            const sStripVertex& v = rows[s + e];
            StripOut(&out[used], v.mP, v.mU, v.mV, v.mQ, v.mRgba, screenWorld);
        }
    return used;
}
