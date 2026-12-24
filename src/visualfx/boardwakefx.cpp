#include "vtable.h"
#include "common.h"
#include "pc_hook.h"
#include "minmax.h"
#include "eefpu.h"
#include "vu0.h"
#include "camera/camera.h"
#include "util/surfprop.h"
#include "render/particle.h"
#include "visualfx/boardwakefx.h"
#include "visualfx/snowfall.h"
#include "visualfx/lensfx.h"
#include "visualfx/transitionman.h"
#include "visualfx/transitionobj.h"
#include "be/beintnewrace.h"
#include "units.h"
#include "placementnew.h" // cSnowFall's snow boxes, built in place in cMemMan_alloc blocks
#include "ai/riderhandler.h"
#include "render/ps2graphicsman.h"
#include "be/beintnetwork.h"
#include "scripter/ssxscriptengine.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "ai/rider.h"
#include "ai/ai.h"
#include "animation/rideranimbase.h"
#include "visualfx/renderstateman.h"
#include "visualfx/attachedemitterfx.h"
#include "ai/rideranim.h"
#include "visualfx/splashfx.h"
#include "bx/mathconst.h"
#include "bx/memory.h"
#include "object/flagnode.h"
#include "util/objectinterface.h"
#include "visualfx/ps2lensfx.h"
#include "visualfx/visualeffectsman.h"

//100%
INCLUDE_ASM("visualfx/boardwakefx", cBoardWakeFX_cBoardWakeFX);
#ifdef SKIP_ASM
// g++ 2.95 vtable entry (no thunks): {delta, index, fn}. Vtables are double-aligned.
struct sVtEntBW {
    short delta;
    short index;
    void* fn;
};

struct sVt9_BW {
    sVtEntBW e[9];
} __attribute__((aligned(8)));

struct sVt22_BW {
    sVtEntBW e[22];
} __attribute__((aligned(8)));

extern "C" void cRider_cRider(void* self);
extern "C" void cBoardWakeFX_reset(cBoardWakeFX* self);
// PORT: operator_new__FUi really takes (size, tag, flags, d); bound by asm label
void* operator new[](unsigned int size, const char* tag, unsigned int flags, int d) __asm__("operator_new__FUi");

// Ours: allocation stand-ins for tWakeLine (sWakeStripBW, 0x70) and tBoardWakeVertex (sWakeElemBW, 0x30) with
// empty constructors. EA's t4Vector has one ([O] On Tour), so retail's new[] keeps the (empty) element loops; ours
// has none (bx/math3d.h).
struct sWakePtBW {
    float v[4];
    sWakePtBW() {}
};

struct sWakeStripBW {
    int hdr[8];
    sWakePtBW pts[5];
    sWakeStripBW() {}
};

struct sWakeElemBW {
    char data[0x30];
    sWakeElemBW() {}
};

/**
 * Constructs a rider's board wake effect: 32 wake segments and five rows of 32 points, then resets it.
 *
 * In a complete object the cRider virtual base (at +0xC0) is built first.
 *
 * The arrays are "WakeLines_cBoardWakeFX" (+0xC) and "WakeVerts_cBoardWakeFX" (one block of 160, split into
 * the five rows at +0x10). +0xB4 starts at -1 and the reset (cBoardWakeFX_reset) sets the
 * sizes.
 */
cBoardWakeFX::cBoardWakeFX()
{
    sWakeStripBW*& strips = (sWakeStripBW*&)mWakeLines;
    strips = new ("WakeLines_cBoardWakeFX", 0, 0) sWakeStripBW[32];
    sWakeElemBW** rows = (sWakeElemBW**)(&mWakeVerts[0]);
    rows[0] = new ("WakeVerts_cBoardWakeFX", 0, 0) sWakeElemBW[160];
    for (int i = 1; i < 5; i++) {
        mWakeVerts[i] = mWakeVerts[0] + i * 32;
    }
    mWakeLineSegs = -1;
    reset();
}
#endif

//100%
INCLUDE_ASM("visualfx/boardwakefx", _$_12cBoardWakeFX);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).


/**
 * Destroys a board wake effect's arrays: frees the wake segments (mWakeLines) and the point rows (mWakeVerts).
 */
cBoardWakeFX::~cBoardWakeFX()
{
    if (mWakeLines != 0) cMemMan_free(mWakeLines);
    if (mWakeVerts[0] != 0) cMemMan_free(mWakeVerts[0]);
}

#endif

//100%
INCLUDE_ASM("visualfx/boardwakefx", cBoardWakeFX_reset);
#ifdef SKIP_ASM
extern "C" void cWakeParams_Clear(cWakeParams* self);

/**
 * Resets a board wake effect; despite the name it reads no replay data (it takes no frame, like On Tour's
 * reset).
 *
 * A rider with a view (a player) gets 5 rows, 32 segments and a 1.25 s life; others get 4 rows, 22 segments
 * and 0.8 s. It sets the colour to white and clears the state. When the row count changed, each row's points
 * get a height factor and the rows' sink speeds (0 down to -25) are recomputed.
 */
void cBoardWakeFX::reset()
{
    int old = mWakeLineSegs;
    float one;
    tARGB white;
    int i;
    if (mViewIndex >= 0) {
        mWakeLineSegs = 5;
        mWakeMaxNumLines = 0x20;
        mWakeLife = 1.25f;
    } else {
        mWakeLineSegs = 4;
        mWakeMaxNumLines = 22;
        mWakeLife = 0.8f;
    }
    one = 1.0f;
    white.A = one;
    white.R = one;
    white.G = one;
    white.B = one;
    mGroundColour = white;
    mWakeRandomnessSeed = 0.0f;
    mNumWakeLines = 0;
    mCurrentWakeLine = 0;
    mWasSpraying = 0;
    mWakeLength = 0;
    mWakeParams.Clear();
    if (old != mWakeLineSegs) {
        for (i = 0; i < 5; i++) {
            float heightFactor =
                0.99f - (float)i * (0.98f / (float)(mWakeLineSegs - 1));
            int j;
            for (j = 0; j < 32; j++) {
                mWakeVerts[i][j].u = 0.0f;
                mWakeVerts[i][j].v = heightFactor;
                mWakeVerts[i][j].one = 1.0f;
                mWakeVerts[i][j].w = 0;
            }
            mPreCalculatedGravityMultiplier[i] =
                (float)i / (float)(mWakeLineSegs - 1) * -25.000002f;
        }
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/boardwakefx", cBoardWakeFX_update);
#ifdef SKIP_ASM
struct sWakeParamsD0B8 {
    float strength;
    float grip;
};

extern "C" void cBoardWakeFX_createSeg_D0B8(void* self, void* surf, t4Vector* pos) __asm__("cBoardWakeFX_createSeg");

#define WAKE_MIN_D0B8(a, b) ((a) < (b) ? (a) : (b))
#define WAKE_MAX_D0B8(a, b) ((a) >= (b) ? (a) : (b))

static inline float wakeClampD0B8(float v, float lo, float hi)
{
    float r;
    if (v >= lo) {
        r = MinOf(v, hi);
    } else {
        r = lo;
    }
    return r;
}

static inline t4Vector wakeRow34D0B8(cRider* rider, int k)
{
    return *(t4Vector*)((char*)rider->mAnimModel->SkelMatricesScaled + (rider->mBoneBoardChild << 6) + k * 16);
}

static inline t4Vector wakeRowD0B8(cRider* rider, int k)
{
    return *(t4Vector*)((char*)rider->mAnimModel->SkelMatrices + (rider->mBoneBoardChild << 6) + k * 16);
}

static inline float wakeMaxSpeedD0B8()
{
    return kph2cps(60.0f);
}

static inline float wakeMinStrengthD0B8()
{
    return kph2cps(15.0f);
}

/**
 * Advances a rider's board wake by one frame: ages and spreads the segments, then starts or extends the wake.
 *
 * Segments older than the life are dropped; the rest drift outwards and their lower rows sink. The new wake
 * strength comes from the rider's speed, lean and sideways slip and the surface's WakeSpeed. There
 * is no wake off the ground, at a low strength, at a small lean or on a surface with little grip (WakeAlpha). A
 * running wake adds a segment every 50 units (createSeg, cBoardWakeFX_createSeg) and refreshes the current one
 * (fillCurrentSeg, cBoardWakeFX_fillCurrentSeg). It ends when the grip or strength falls too low or the lean changes side.
 */
void cBoardWakeFX::update()
{
    tSurfData* surf = &SSXApp->Game->SurfPropCache->SurfData[mSurfaceType];
    int i;
    for (i = 0; i < mNumWakeLines; i++) {
        int idx = (mCurrentWakeLine + i) % mWakeMaxNumLines;
        tWakeLine* elem = &mWakeLines[idx];
        elem->mAge += 1.0f / 60.0f;
        if (mWakeLife < elem->mAge) {
            mNumWakeLines = i;
            goto done;
        }
        float grow =
            ((1.0f - MinOf(elem->mAge * 20.0f, 1.0f)) * elem->mExtraInitalVelocityFactor + 1.0f) * (1.0f / 60.0f);
        float fade = MaxOf(1.0f - elem->mAge * 3.3333333f, 0.0f);
        t4Vector drift = Vec4Scale(Vec4Scale(elem->mAngleCorrection, fade), 1.0f / 60.0f);
        Vec4AddInPlaceSplit(mWakeVerts[0][idx].p, drift);
        for (int j = 1; j < mWakeLineSegs; j++) {
            Vec4AddInPlaceSplit(mWakeVerts[j][idx].p, Vec4Add(Vec4Scale(elem->mVel[j], grow), drift));
            elem->mVel[j].z += mPreCalculatedGravityMultiplier[j];
        }
    }
done:
    float lean = -mSlewed[0].cur;
    float k = 1.0f - AbsF(mSlewed[3].cur);
    t4Vector normal = mGroundNormal;
    float amt = AbsF(lean) * k;
    t4Vector side;
    t4Vector fwd;
    sWakeParamsD0B8 curParams;
    fwd = wakeRow34D0B8(static_cast<cRider*>(this), 0);
    if (IsRidingFakie != 0) {
        fwd = Vec4Scale(fwd, -1.0f);
    }
    t4Vector right = Vec3Cross(fwd, normal);
    side = lean < 0.0f ? Vec4Scale(right, -1.0f) : right;
    float speed = WAKE_MAX_D0B8(WAKE_MIN_D0B8(wakeMaxSpeedD0B8(), Vec4Length(mVelocity)), 0.0f);
    curParams.grip = surf->WakeAlpha;
    float sign = 1.0f;
    if (IsRidingFakie != 0) {
        sign = -1.0f;
    }
    float off = AbsF(mSlewed[2].cur) * 118.0f + -40.0f;
    t4Vector pos = Vec4Add(
        Vec4Add(wakeRowD0B8(this, 3),
                Vec4Scale(Vec4Scale(wakeRowD0B8(this, 0), off), sign)),
        Vec4Scale(Vec4Scale(Vec4Scale(wakeRowD0B8(this, 2), 15.0f), lean < 0.0f ? -1.0f : 1.0f),
            sign));
    t4Vector dirn = Vec4Normalize(mVelocity);
    float bal = MinOf(AbsF(Vec4Dot(mGroundSide, dirn)) * 0.8f + amt * 0.5f, 1.0f);
    float baseStrength = wakeClampD0B8(bal + bal, 0.0f, 0.25f);
    float speedBonus = 0.0f;
    if (kph2cps(20.0f) < speed) {
        speedBonus = wakeClampD0B8((bal - 0.25f) * 2.7f, 0.0f, 0.35f);
    }
    float width = 0.0f;
    if (surf->HasVeryTightTurnWake != 0 && kph2cps(40.0f) < speed) {
        width = wakeClampD0B8((bal - 0.54f) * 35.0f, 0.0f, 4.5f);
    }
    curParams.strength = speed * (baseStrength + speedBonus) * surf->WakeSpeed;
    int ok = 1;
    if ((static_cast<cRider*>(this))->getMotionState() != 0 || AbsF(mSlewed[11].cur) > 0.15f ||
        wakeMinStrengthD0B8() > curParams.strength || amt < 0.15f || curParams.grip < 0.05f) {
        curParams.strength = 0.0f;
        ok = 0;
    }
    if (PC_HOOK_HANDLED(board_fx_off, static_cast<cRider*>(this))) // PC: Tricky's moving ground (pc/tracks)
        curParams.strength = 0.0f, ok = 0;
    if (mWasSpraying != 0) {
        if (mLeanPositive != 0 ? lean < 0.0f : lean > 0.0f) {
            curParams.strength = 0.0f;
            mWakeParams.mSpeed = 0.0f;
        }
        if ((static_cast<cRider*>(this))->getMotionState() == 0) {
            mWakeParams.mUp = Vec4Add(Vec4Scale(mWakeParams.mUp, 0.8f),
                Vec4Scale(normal, 0.19999999f));
            mWakeParams.mSide = Vec4Add(Vec4Scale(mWakeParams.mSide, 0.8f),
                Vec4Scale(side, 0.19999999f));
            mWakeParams.mForward = Vec4Add(Vec4Scale(mWakeParams.mForward, 0.8f),
                Vec4Scale(fwd, 0.19999999f));
            mWakeParams.mAlpha = mWakeParams.mAlpha * 0.7f + curParams.grip * 0.3f;
            mWakeParams.mSpeed = mWakeParams.mSpeed * 0.8f + curParams.strength * 0.19999999f;
            if (mWakeParams.mAlpha > 0.05f && mWakeParams.mSpeed > kph2cps(2.0f)) {
                if (Vec4Length(Vec4Sub(pos, mLastWakePos)) > 50.0f) {
                    cBoardWakeFX_createSeg_D0B8(this, surf, &pos);
                    mLastWakePos = pos;
                }
                fillCurrentSeg(pos, fwd, width);
            } else {
                mWakeParams.mAlpha = 0.0f;
                mWasSpraying = 0;
                fillCurrentSeg(pos, fwd, mWakeParams.mAlpha);
            }
        } else {
            mWakeParams.mAlpha = 0.0f;
            mWasSpraying = 0;
            fillCurrentSeg(pos, fwd, mWakeParams.mAlpha);
        }
    } else if (ok) {
        mWakeParams.mSpeed = 0.0f;
        width = mWakeParams.mSpeed;
        mWakeParams.mForward = fwd;
        mWakeParams.mSide = side;
        mWakeParams.mUp = normal;
        mLastWakePos = pos;
        mWakeLength = 0;
        mLeanPositive = width < lean;
        mWakeParams.mAlpha = width;
        cBoardWakeFX_createSeg_D0B8(this, surf, &pos);
        fillCurrentSeg(pos, fwd, width);
        mWakeParams.mAlpha = curParams.grip;
        cBoardWakeFX_createSeg_D0B8(this, surf, &pos);
        fillCurrentSeg(pos, fwd, width);
        mWasSpraying = 1;
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/boardwakefx", cBoardWakeFX_render);
#ifdef SKIP_ASM
extern char* GrMan_boardwakefx __asm__("GrMan");

struct sGs_DAB8 {
    unsigned int f0_0 : 2;
    unsigned int f0_2 : 2;
    unsigned int f0_4 : 28;
    unsigned int f4_0 : 2;
    unsigned int f4_2 : 5;
    unsigned int f4_7 : 5;
    unsigned int f4_12 : 8;
    unsigned int f4_20 : 2;
    unsigned int f4_22 : 1;
    unsigned int f4_23 : 2;
    unsigned int f4_25 : 7;
    unsigned int f8_0 : 5;
    unsigned int f8_5 : 5;
    unsigned int f8_10 : 19;
    unsigned int f8_29 : 3;
    unsigned int wC;
    unsigned int f10 : 16;
    unsigned int f10hi : 16;
    void SetF22(int v) { f4_22 = v; }
};

extern sGs_DAB8 sDrawState_s_defaultDrawState_DAB8 __asm__("sDrawState_s_defaultDrawState");

class cGfx_DAB8 {
public:
    char pad[0xE84];
    sGs_DAB8* stateTop;
    void PushState() { stateTop[1] = stateTop[0]; stateTop++; }
    char padE88[0x10D8 - 0xE88];
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual void v6();
    virtual void v7();
    virtual void v8();
    virtual void v9();
    virtual void v10();
    virtual void v11();
    virtual void v12();
    virtual void v13();
    virtual void v14();
    virtual void v15();
    virtual void v16();
    virtual void v17();
    virtual void v18();
    virtual void v19();
    virtual void v20();
    virtual void v21();
    virtual void v22();
    virtual void v23();
    virtual void v24();
    virtual void v25();
    virtual void v26();
    virtual void v27();
    virtual void v28();
    virtual void v29();
    virtual void v30();
    virtual void v31();
    virtual void v32();
    virtual void v33();
    virtual void v34();
    virtual void v35();
    virtual void v36();
    virtual void v37();
    virtual void v38();
    virtual void v39();
    virtual void v40();
    virtual void v41();
    virtual void v42();
    virtual void v43();
    virtual void v44();
    virtual void v45();
    virtual void v46();
    virtual void v47();
    virtual void v48();
    virtual void v49();
    virtual void v50();
    virtual void v51();
    virtual void v52();
    virtual void v53();
    virtual void v54();
    virtual void v55();
    virtual void v56();
    virtual void v57();
    virtual void v58();
    virtual void v59();
    virtual void v60();
    virtual void v61();
    virtual void v62();
    virtual void v63();
    virtual void v64();
    virtual void v65();
    virtual void v66();
    virtual void v67();
    virtual void v68();
    virtual void v69();
    virtual void v70();
    virtual void v71();
    virtual void v72();
    virtual void v73();
    virtual void v74();
    virtual void v75();
    virtual void v76();
    virtual void v77();
    virtual void v78();
    virtual void v79();
    virtual void v80();
    virtual void v81();
    virtual void v82();
    virtual void v83();
    virtual void v84();
    virtual void v85();
    virtual void v86();
    virtual void v87();
    virtual void v88();
    virtual void v89();
    virtual void DrawStrip(void* verts, int tex, int first, int max, int n, float a, float da);
};

/**
 * Draws a board wake as a strip, fading its alpha from the newest point's age along the strip.
 *
 * Skipped when cRenderToggles::m_DisableBoardWake is set or there are no segments; at most max - 2 segments are drawn.
 */
void cBoardWakeFX::render()
{
    if (cRenderToggles::m_DisableBoardWake != 0 || mNumWakeLines == 0)
        return;
    ((cGfx_DAB8*)GrMan_boardwakefx)->PushState();
    *((cGfx_DAB8*)GrMan_boardwakefx)->stateTop = sDrawState_s_defaultDrawState_DAB8;
    *GrMan->m_pCurrentDrawState->m_textureState.m_texid = GrMan->getEffectTexMap(56);
    ((cGfx_DAB8*)GrMan_boardwakefx)->stateTop->f0_2 = 0;
    ((cGfx_DAB8*)GrMan_boardwakefx)->stateTop->SetF22(1);
    ((cGfx_DAB8*)GrMan_boardwakefx)->stateTop->f4_23 = 0;
    ((cGfx_DAB8*)GrMan_boardwakefx)->stateTop->f4_20 = 0;
    ((cGfx_DAB8*)GrMan_boardwakefx)->stateTop->f4_12 = 20;
    ((cGfx_DAB8*)GrMan_boardwakefx)->stateTop->f4_0 = 2;
    ((cGfx_DAB8*)GrMan_boardwakefx)->stateTop->f8_10 = 0;
    ((cGfx_DAB8*)GrMan_boardwakefx)->stateTop->f8_5 = 7;
    ((cGfx_DAB8*)GrMan_boardwakefx)->stateTop->f4_2 = 5;
    float k = 1.25f;
    int draw = mNumWakeLines;
    int n = draw;
    int over = draw + 2; over -= mWakeMaxNumLines;
    if (over >= 1)
        draw -= over;
    int last = (mCurrentWakeLine + n - 1) % mWakeMaxNumLines;
    float ageRatio = (mWakeLife - mWakeLines[last].mAge) / mWakeLife;
    float alphaStart = 1.0f;
    if (ageRatio <= 0.8f)
        alphaStart = ageRatio * k;
    float da = (alphaStart - k) / (float)n;
#if RETAIL_VTABLES
    if (draw >= 2)
        ((cGfx_DAB8*)GrMan_boardwakefx)->DrawStrip(((char*)&mWakeVerts[0]), mWakeLineSegs, mCurrentWakeLine,
                mWakeMaxNumLines, draw, k, da);
#else
    if (draw >= 2)
        GrMan->RenderBoardWake(mWakeVerts, mWakeLineSegs, mCurrentWakeLine, mWakeMaxNumLines, draw, k, da);
#endif /* RETAIL_VTABLES */
    ((cGfx_DAB8*)GrMan_boardwakefx)->stateTop--;
}
#endif

//100%
INCLUDE_ASM("visualfx/boardwakefx", cBoardWakeFX_fillCurrentSeg);
#ifdef SKIP_ASM
// Places a new segment's head vertex 5 units below @p pos along the ground normal. (Its address is formed before the
// VU0 arithmetic, as in retail.)
static inline void placeWakeHead(tBoardWakeVertex* head, const t4Vector& pos, const t4Vector& groundNormal)
{
    t4Vector x = Vec4Sub(pos, Vec4Scale(groundNormal, 5.0f));
    head->p = x;
}

/**
 * Fills the current board wake line from the wake parameters: its spray direction, its row points and the rows' head
 * positions.
 *
 * The line is mWakeLines[mCurrentWakeLine]. Its age and first point are zeroed and its mAngleCorrection becomes 0.85 *
 * (mVelocity - mForward * |mVelocity|). Point i of the mWakeLineSegs rows is (mSide * t * t * 0.75 + mUp * t) * w,
 * where t = i / (rows - 1) (times 0.9 for the last row) and w = mSpeed * (1 + 0.25 * perlinNoise(3,
 * mWakeRandomnessSeed)). Row 0's vertex at the head gets @p pos minus 5 * mGroundNormal and the alpha mAlpha * 128,
 * copied to the other rows. @p width goes to the line's mExtraInitalVelocityFactor.
 *
 * @param pos  the wake position
 * @param forward  the board's forward vector, which cBoardWakeFX_update passes (not read)
 * @param width  the line's extra initial velocity factor
 */
void cBoardWakeFX::fillCurrentSeg(const t4Vector& pos, const t4Vector& forward, float width)
{
    float w = mWakeParams.mSpeed * (perlinNoise(3, mWakeRandomnessSeed) * 0.25f + 1.0f);
    tWakeLine* wakeLine = &mWakeLines[mCurrentWakeLine];
    wakeLine->mAge = 0.0f;
    wakeLine->mVel[0] = t4vect_Zero;
    t4Vector dir = Vec4Scale(Vec4Scale(mWakeParams.mForward, -1.0f),
        Vec4Length(mVelocity));
    t4Vector neg = Vec4Scale(mVelocity, -1.0f);
    {
        t4Vector x = Vec4Scale(Vec4Sub(dir, neg), 0.85f);
        wakeLine->mAngleCorrection = x;
    }
    for (int i = 0; i < mWakeLineSegs; i++) {
        float rowFrac = (float)i / (float)(mWakeLineSegs - 1);
        float rowFracSq = rowFrac * rowFrac;
        if (i == mWakeLineSegs - 1) {
            rowFrac *= 0.9f;
        }
        t4Vector x = Vec4Scale(Vec4Add(Vec4Scale(Vec4Scale(mWakeParams.mSide, rowFracSq), 0.75f),
            Vec4Scale(mWakeParams.mUp, rowFrac)), w);
        wakeLine->mVel[i] = x;
    }
    placeWakeHead(&mWakeVerts[0][mCurrentWakeLine], pos, mGroundNormal);
    mWakeVerts[0][mCurrentWakeLine].a = (int)(mWakeParams.mAlpha * 128.0f);
    for (int j = 1; j < mWakeLineSegs; j++) {
        mWakeVerts[j][mCurrentWakeLine].p = mWakeVerts[0][mCurrentWakeLine].p;
        mWakeVerts[j][mCurrentWakeLine].a = mWakeVerts[0][mCurrentWakeLine].a;
    }
    wakeLine->mExtraInitalVelocityFactor = width;
}
#endif

//100%
INCLUDE_ASM("visualfx/boardwakefx", cBoardWakeFX_createSeg);
#ifdef SKIP_ASM
// cRenderStateMan::m_state: the per-view render states (visualfx/renderstateman.h, 8 rows of 0xF0 bytes).

static inline float wakeClampE058(float v, float lo, float hi)
{
    float r;
    if (v >= lo) {
        r = MinOf(v, hi);
    } else {
        r = lo;
    }
    return r;
}

/**
 * Starts a new board wake segment: advances the ring head and sets the new vertices' texture offset and ground colour.
 *
 * Advances mWakeRandomnessSeed by 1/30, wrapping at 4, grows mNumWakeLines up to mWakeMaxNumLines and moves
 * mCurrentWakeLine back one place in the ring. mGroundColour is the rider's render-state colour (row
 * kRiderVt_getAIIndex of cRenderStateMan::m_state), doubled and clamped to 0..1. Row 0's vertex at the head gets u =
 * mWakeLength * 0.5 wrapped into -32..32 and the colour * 128 as integers; rows 1..4 copy it. Then mWakeLength
 * increments.
 *
 * cBoardWakeFX_update calls it with a surface record and a position, which this definition does not declare or use.
 */
void cBoardWakeFX::createSeg()
{
    mWakeRandomnessSeed += 1.0f / 30.0f;
    if (mWakeRandomnessSeed >= 4.0f) {
        mWakeRandomnessSeed -= 4.0f;
    }
    if (mNumWakeLines < mWakeMaxNumLines) {
        mNumWakeLines++;
    }
    mCurrentWakeLine = (mCurrentWakeLine + mWakeMaxNumLines - 1) % mWakeMaxNumLines;
    tARGB col = cRenderStateMan::m_state[getAIIndex()].m_colour;
    col.A *= 2.0f;
    col.R *= 2.0f;
    col.G *= 2.0f;
    col.B *= 2.0f;
    col.R = wakeClampE058(col.R, 0.0f, 1.0f);
    col.G = wakeClampE058(col.G, 0.0f, 1.0f);
    col.B = wakeClampE058(col.B, 0.0f, 1.0f);
    col.A = wakeClampE058(col.A, 0.0f, 1.0f);
    mGroundColour = col;
    mWakeVerts[0][mCurrentWakeLine].u = (float)mWakeLength * 0.5f;
    mWakeVerts[0][mCurrentWakeLine].u -=
        (float)(int)(mWakeVerts[0][mCurrentWakeLine].u * 0.015625f) * 64.0f + 32.0f;
    mWakeVerts[0][mCurrentWakeLine].r = (int)(mGroundColour.R * 128.0f);
    mWakeVerts[0][mCurrentWakeLine].g = (int)(mGroundColour.G * 128.0f);
    mWakeVerts[0][mCurrentWakeLine].b = (int)(mGroundColour.B * 128.0f);
    int i;
    for (i = 1; i < 5; i++) {
        mWakeVerts[i][mCurrentWakeLine].u = mWakeVerts[0][mCurrentWakeLine].u;
        mWakeVerts[i][mCurrentWakeLine].r = mWakeVerts[0][mCurrentWakeLine].r;
        mWakeVerts[i][mCurrentWakeLine].g = mWakeVerts[0][mCurrentWakeLine].g;
        mWakeVerts[i][mCurrentWakeLine].b = mWakeVerts[0][mCurrentWakeLine].b;
    }
    mWakeLength++;
}
#endif
