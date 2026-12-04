// Host platform layer: plat/gfx, the board trails and the board wake (round S6; notes/port/RENDERER3D.md "S6 results",
// VU1.md §3). Never compiled by the PS2 build.
//
// Both slots send ribbons to chain 3's program 0x3A00 / 0x3A08 on the PS2. That program interleaves two rings of
// tBxVertex (ring A's vertex k, then ring B's), scales each vertex's alpha by clamp(fa + k * fb, 0, 1) (ITOF0, MUL,
// FTOI0) and branches into the tri-strip kernel 0x12B8, the one RenderTriStrip uses. So a ribbon here is a strip
// through cPCGraphicsMan::addStrip with the same batching as cPS2GraphicsMan_sendTrailRibbon / sendWakeRibbon.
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
    kTrailRing = 54,            ///< vertices per trail ring (cPS2GraphicsMan_sendTrailRibbon's modulus)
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
 * cPS2GraphicsMan_sendTrailRibbon's batches: @p count vertices of rings @p ia / @p ib from @p start (mod 54), 36 per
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
 * RenderMultipleBoardTrails (slot 89; cPS2GraphicsMan_RenderMultipleBoardTrails): the trails as the carved groove they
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
 * RenderBoardWake (slot 90; cPS2GraphicsMan_RenderBoardWake): the ribbons between neighbouring rows of the wake, with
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
