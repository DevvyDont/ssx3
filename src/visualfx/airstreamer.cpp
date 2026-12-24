#include "common.h"
#include "vu0.h"
#include "worldpainter/worldpainterquery.h"
#include "render/2drender.h"
#include "main/game.h"
#include "ai/rider.h"
#include "bx/math3d.h"
#include "vtable.h"
#include "visualfx/visualeffectsman.h"
#include "visualfx/aivisualeffectsman.h"
#include "visualfx/avalanche.h"
#include "ai/riderhandler.h"
#include "render/ps2graphicsman.h"
#include "main/ssxapp.h"
#include "replay/replay.h"
#include "ai/ai.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "fe/ovstate.h"

//100%
INCLUDE_ASM("visualfx/airstreamer", cAirStreamerFX_cAirStreamerFX);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// PORT: operator_new__FUi really takes (size, tag, flags, d); bound by asm label
void* operator new[](unsigned int size, const char* tag, unsigned int flags, int d) __asm__("operator_new__FUi");

/**
 * Constructs an air streamer, the ribbon trail of an airborne rider; cRider is its virtual base.
 *
 * Builds the cRider base only when it is the most-derived object (a hidden second argument), sets the cRider
 * part's vtables, allocates the 25-entry ring of 0x20-byte trail segments (tag "cAirStreamerFX", StreamBuf) and
 * resets the trail (reset, retail cAirStreamerFX_reset).
 */
cAirStreamerFX::cAirStreamerFX()
{
    tAirStreamerSeg** slot = &StreamBuf;
    *slot = new ("cAirStreamerFX", 0, 0) tAirStreamerSeg[25];
    reset();
}
#endif

//100%
INCLUDE_ASM("visualfx/airstreamer", _$_14cAirStreamerFX);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Destroys an air streamer, freeing its segment ring (StreamBuf) if set.
 */
cAirStreamerFX::~cAirStreamerFX()
{
    if (StreamBuf != 0) cMemMan_free(StreamBuf);
}

#endif

//100%
INCLUDE_ASM("visualfx/airstreamer", cAirStreamerFX_reset);
#ifdef SKIP_ASM
/**
 * Resets the air streamer: empties the trail and picks its maximum length.
 *
 * Clears the head, count and texture scroll (StreamBufHead, StreamBufLen, mVOffset) and sets the length
 * (mMaxStreamerSegments) to 25 segments for a rider with a view (mViewIndex >= 0), otherwise 18. Despite the
 * name it reads nothing from a replay frame.
 */
void cAirStreamerFX::reset()
{
    int mode = (mViewIndex >= 0) ? 25 : 18;
    mVOffset = 0.0f;
    StreamBufHead = 0;
    StreamBufLen = 0;
    mMaxStreamerSegments = mode;
}
#endif

//100%
INCLUDE_ASM("visualfx/airstreamer", cAirStreamerFX_update);
#ifdef SKIP_ASM
static inline int Approach_EF6D0(int n, int step)
{
    return n > step ? n - step : (n > -step - 1 ? 0 : n + step);
}

/**
 * Grows the air streamer's trail while the rider is airborne, shrinks it otherwise, and scrolls its texture.
 *
 * In the air (MS_Air) the head segment gets two points 90 units either side of the board bone
 * (mBoneBoardChild) along its axis, minus 0.7 x the hips position; on even AI ticks the head moves on around
 * the 25-entry ring and the count grows up to the length. Otherwise the count drops by 2 per frame. The
 * texture offset moves by the rider's speed / 6000 and wraps into 0..1.
 */
void cAirStreamerFX::update()
{
    if ((static_cast<cRider*>(this))->getMotionState() == MS_Air) {
        char* riderPtr = ((char*)static_cast<cRider*>(this));
        t4Vector bodyOff = *(t4Vector*)(*(char**)(*(char**)(riderPtr + 0x780) + 0x30) + (*(int*)(riderPtr + 0x89C) << 6) + 0x30);
        t4Vector boardOff = *(t4Vector*)(*(char**)(*(char**)(riderPtr + 0x780) + 0x30) + (*(int*)(riderPtr + 0x8A4) << 6) + 0x30);
        t4Vector boardDir = *(t4Vector*)(*(char**)(*(char**)(riderPtr + 0x780) + 0x34) + (*(int*)(riderPtr + 0x8A4) << 6));
        t4Vector streamBase = Vec4Sub(boardOff, Vec4Scale(bodyOff, 0.7f));
        StreamBuf[StreamBufHead].l = Vec4Add(streamBase, Vec4Scale(boardDir, 90.0f));
        StreamBuf[StreamBufHead].r = Vec4Sub(streamBase, Vec4Scale(boardDir, 90.0f));
        if ((AITick() & 1) == 0) {
            int old = StreamBufHead;
            StreamBufHead = old + 1;
            StreamBufHead %= 25;
            if (StreamBufLen < mMaxStreamerSegments)
                StreamBufLen++;
            StreamBuf[StreamBufHead] = StreamBuf[old];
        }
    } else {
        int n = StreamBufLen;
        StreamBufLen = Approach_EF6D0(n, 2);
    }
    mVOffset -= Vec4Length(mVelocity) * 0.00016666666f;
    if (mVOffset < 0.0f)
        mVOffset += 1.0f;
    if (mVOffset > 1.0f)
        mVOffset -= 1.0f;
}
#endif

//100%
INCLUDE_ASM("visualfx/airstreamer", cAirStreamerFX_render);
#ifdef SKIP_ASM
struct sRsColor_EF950 {
    float x, y, z, w;
    sRsColor_EF950() {}
    sRsColor_EF950(float a, float b, float c, float d) { x = a; y = b; z = c; w = d; }
};

struct sRsVertUV_EF950 {
    float x, y, z, w;
    sRsVertUV_EF950() {}
} __attribute__((aligned(16)));


// The graphics manager by its retail offsets. The host's cGraphicsMan has its vptr at 0 (g++ 2.95 put it at 0x10D8),
// which moves every member up 4 bytes: hostVptr stands for it there.
struct sRsCtx_EF950 {
#if !RETAIL_VTABLES
    void* hostVptr;
#endif /* RETAIL_VTABLES */
    char pad0[0xE84];
    sDrawState* top;            // 0xE84 cGraphicsMan::m_pCurrentDrawState
    char pad1[0x1044 - 0xE88];
    int tex1044;                // 0x1044
    int pad1048;
    int tex104C;                // 0x104C
};
#if !RETAIL_VTABLES
typedef char check_sRsCtx_EF950_top[
    DECOMP_OFFSETOF(sRsCtx_EF950, top) == DECOMP_OFFSETOF(cGraphicsMan, m_pCurrentDrawState) ? 1 : -1];
#endif /* RETAIL_VTABLES */



extern sRsCtx_EF950* GrMan_renderstateman __asm__("GrMan");
extern sDrawState sDrawState_s_defaultDrawState[];

static inline int rsTex1044_EF950(sRsCtx_EF950* ctx)
{
    return ctx->tex1044;
}

static inline int rsTex104C_EF950(sRsCtx_EF950* ctx)
{
    return ctx->tex104C;
}

static inline void rsPush_EF950(sRsCtx_EF950* ctx)
{
    ctx->top[1] = ctx->top[0];
    ctx->top++;
}

static inline void rsPop_EF950(sRsCtx_EF950* ctx)
{
    ctx->top--;
}

static inline void rsSetA_EF950(sRsCtx_EF950* ctx, int mask, int shift, int v)
{
    ctx->top->m_bitGroups[1] = ((int)ctx->top->m_bitGroups[1] & ~mask) | ((v << shift) & mask);
}

static inline void rsSetB_EF950(sRsCtx_EF950* ctx, int mask, int shift, int v)
{
    ctx->top->m_bitGroups[2] = ((int)ctx->top->m_bitGroups[2] & ~mask) | ((v << shift) & mask);
}

static inline t4Vector rsRow_EF950(char* base, int idx, int off)
{
    return *(t4Vector*)(base + (idx << 6) + off);
}

static inline void rsVert_EF950(tBxVertex* v, float u, float w, const sRsColor_EF950& c, const t4Vector& p)
{
    v->r = (int)(c.y * 255.0f);
    v->g = (int)(c.z * 255.0f);
    v->b = (int)(c.w * 255.0f);
    v->a = (int)(c.x * 128.0f);
    (*(sRsVertUV_EF950*)&v->u).z = 1.0f;
    (*(&v->p)) = p;
    (*(sRsVertUV_EF950*)&v->u).x = u;
    (*(sRsVertUV_EF950*)&v->u).y = w;
}

/**
 * Draws the air streamer as two textured triangle strips that fade toward the tail.
 *
 * Needs at least two segments. Normally 15 units wide at alpha 0.3 with GrMan _EffectTexMap[63]; while a
 * trick boost runs (mPowerUpTrickTimer > 0 or the TestTrickBoost toggle) it glows: 37.5 wide, alpha 1, tinted
 * cAirStreamerFX::glowTint, _EffectTexMap[61] scrolled by the trail offset. Segment alpha falls off as 1 -
 * t^2/(len-1)^2, and the segments are placed back at 0.7 x the current hips position.
 */
void cAirStreamerFX::render()
{
    if (StreamBufLen < 2) {
        return;
    }
    rsPush_EF950(GrMan_renderstateman);
    *GrMan_renderstateman->top = sDrawState_s_defaultDrawState[0];
    int glow = 0;
    float alpha = 0.3f;
    float start = 0.0f;
    if (cPowerUpFXToggles::m_TestTrickBoost != 0 || 0.0f < mPowerUpTrickTimer) {
        glow = 1;
        alpha = 1.0f;
        *GrMan_renderstateman->top->m_textureState.m_texid = rsTex1044_EF950(GrMan_renderstateman);
        GrMan_renderstateman->top->m_bitGroups[0] = (int)GrMan_renderstateman->top->m_bitGroups[0] & ~0xC;
        start = mVOffset;
    } else {
        sRsCtx_EF950* renderCtx = GrMan_renderstateman;
        renderCtx->top->m_bitGroups[0] |= 0xC;
        *renderCtx->top->m_textureState.m_texid = rsTex104C_EF950(renderCtx);
    }
    sRsCtx_EF950* ctx = GrMan_renderstateman;
    rsSetA_EF950(ctx, 0x400000, 22, 1);
    rsSetA_EF950(ctx, 0x1800000, 23, 0);
    rsSetA_EF950(ctx, 0x300000, 20, 0);
    rsSetA_EF950(ctx, 0xFF000, 12, 20);
    rsSetA_EF950(ctx, 0x3, 0, 0);
    rsSetB_EF950(ctx, 0x1FFFFC00, 10, 0);
    rsSetB_EF950(ctx, 0x3E0, 5, 8);
    rsSetA_EF950(ctx, 0x7C, 2, 7);
    tBxVertex vertsL[52];
    tBxVertex vertsR[52];
    cRider* rider = this;
    float uvy = start;
    float invSq = 1.0f / (float)((mMaxStreamerSegments - 1) * (mMaxStreamerSegments - 1));
    t4Vector off = Vec4Scale(rsRow_EF950((char*)rider->mAnimModel->SkelMatrices, rider->mBoneHips, 0x30), 0.7f);
    float dv = 1.0f / (float)StreamBufLen;
    float falloffT = 0.0f;
    int nverts = 0;
    sRsColor_EF950 color;
    color.x = 1.0f;
    color.y = 1.0f;
    color.z = 1.0f;
    color.w = 1.0f;
    t4Vector leftPos;
    t4Vector rightPos;
    rider = this;
    t4Vector col = rsRow_EF950((char*)rider->mAnimModel->SkelMatricesScaled, rider->mBoneBoardChild, 0x20);
    float size = 15.0f;
    if (glow) {
        float k = cAirStreamerFX::glowTint;
        color = sRsColor_EF950(1.0f, k, k, k);
        size = 37.5f;
    }
    t4Vector half = Vec4Scale(col, size * 0.5f);
    int j = StreamBufHead;
    int k = 0;
    for (int i = 0; i < StreamBufLen; i++) {
        if (j < 0) {
            j = 24;
        }
        color.x = alpha * (1.0f - falloffT * falloffT * invSq);
        if (color.x < 0.0f) {
            color.x = 0.0f;
        }
        leftPos = Vec4Add((*(&StreamBuf[j].l)), off);
        rightPos = Vec4Add((*(&StreamBuf[j].r)), off);
        rsVert_EF950(&vertsL[k], 0.0f, uvy, color, Vec4Sub(leftPos, half));
        rsVert_EF950(&vertsR[k], 0.0f, uvy, color, Vec4Sub(rightPos, half));
        k++;
        rsVert_EF950(&vertsL[k], 1.0f, uvy, color, Vec4Add(leftPos, half));
        rsVert_EF950(&vertsR[k], 1.0f, uvy, color, Vec4Add(rightPos, half));
        k++;
        uvy += dv;
        nverts += 2;
        j--;
        falloffT += 1.0f;
    }
    GrMan->RenderTriStrip(nverts, vertsL, 0);
    GrMan->RenderTriStrip(nverts, vertsR, 0);
    rsPop_EF950(GrMan_renderstateman);
}
#endif
