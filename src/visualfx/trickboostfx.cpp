#include "common.h"
#include "eefpu.h"
#include "render/graphicsman.h"
#include "ai/rider.h"
#include "animation/rideranimbase.h"
#include "bx/math3d.h"
#include "render/2drender.h"
#include "bx/appman.h"
#include "visualfx/transitionobj.h"
#include "visualfx/cutscenetransitionman.h"
#include "ai/riderhandler.h"
#include "render/ps2graphicsman.h"
#include "ai/rideranim.h"
#include "bx/memory.h"
#include "object/flagnode.h"
#include "visualfx/ps2lensfx.h"
#include "visualfx/visualeffectsman.h"

#ifdef SKIP_ASM
void* operator new[](unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");
#endif

//100%
INCLUDE_ASM("visualfx/trickboostfx", cTrickBoostFX_cTrickBoostFX);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

// Compile helper: EA's t4Vector has an empty default constructor ([O] On Tour), which g++ runs over a member array
// as an empty loop; the fork's t4Vector is a plain struct, so the constructor runs that loop through this.
struct sTrickBoostFXVec {
    float v[4];
    sTrickBoostFXVec() {}
};

// mPositionBuffer as the constructor builds it: three board quads of four corners.
struct sTrickBoostFXBuffer {
    sTrickBoostFXVec corner[3][4];
    void* operator new(unsigned int, void* p) { return p; }
};

/**
 * Constructs a trick boost effect and clears its ring of boost quads.
 *
 * Calls reset (cTrickBoostFX_reset__FPv), which zeroes the count and cursor. In a complete object the cRider
 * virtual base (at +0x110) is built first.
 */
cTrickBoostFX::cTrickBoostFX()
{
    new (mPositionBuffer) sTrickBoostFXBuffer;
    reset();
}
#endif

//100%
INCLUDE_ASM("visualfx/trickboostfx", _$_13cTrickBoostFX);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Destroys a trick boost effect; the body is empty.
 */
cTrickBoostFX::~cTrickBoostFX()
{
}

#endif

//100%
INCLUDE_ASM("visualfx/trickboostfx", cTrickBoostFX_reset__FPv);
#ifdef SKIP_ASM
/**
 * Clears the trick boost effect's quad count (+0xC) and ring cursor (+0x10).
 *
 * Takes no replay data and reads nothing, so it acts as a reset (On Tour has both reset and
 * readFromReplayFrame). Called by the constructor, cRiderHandler_resetRiderFX,
 * cRiderHandler_readFromReplayFrame and cTrickBoostFX_readFromReplayFrame.
 */
void cTrickBoostFX::reset()
{
    mNumActiveBlurBuffers = 0;
    mCurrentBlurBuffer = 0;
}
#endif

//100%
INCLUDE_ASM("visualfx/trickboostfx", cTrickBoostFX_update);
#ifdef SKIP_ASM
struct sV4_2EADD0
{
    float x, y, z, w;
} __attribute__((aligned(16)));

struct sV3_2EADD0
{
    float x, y, z;
};

struct sSlot_2EADD0
{
    sV4_2EADD0 v[4];
};

struct sNode_2EADD0
{
    sV4_2EADD0 fwd;     // 0x00
    sV4_2EADD0 pad10;   // 0x10
    sV4_2EADD0 side;    // 0x20
    sV4_2EADD0 pos;     // 0x30
};


// PORT: PS2-only VU0 inline asm (a + b).
static inline sV4_2EADD0 Add_2EADD0(const sV4_2EADD0& a, const sV4_2EADD0& b)
{
#if EE_INLINE_ASM
    sV4_2EADD0 r;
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
    sV4_2EADD0 r;
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    r.z = a.z + b.z;
    r.w = a.w + b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (a - b).
static inline sV4_2EADD0 Sub_2EADD0(const sV4_2EADD0& a, const sV4_2EADD0& b)
{
#if EE_INLINE_ASM
    sV4_2EADD0 r;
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
    sV4_2EADD0 r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
    r.w = a.w - b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (vector times scalar).
static inline sV4_2EADD0 Scale_2EADD0(const sV4_2EADD0& v, float s)
{
#if EE_INLINE_ASM
    sV4_2EADD0 r;
    int t;
    __asm__(
        "mfc1      %1, %3\n"
        "lqc2      $vf4, %2\n"
        "qmtc2.ni  %1, $vf3\n"
        "vmulx.xyzw $vf5, $vf4, $vf3x\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r), "=&r"(t)
        : "m"(v), "f"(s)
        : "memory");
    return r;
#else
    sV4_2EADD0 r;
    r.x = v.x * s;
    r.y = v.y * s;
    r.z = v.z * s;
    r.w = v.w * s;
    return r;
#endif /* EE_INLINE_ASM */
}

/**
 * Records the board outline for the trick boost effect while the rider's trick power-up runs.
 *
 * While mPowerUpTrickTimer (+0x2EC) is positive (or cPowerUpFXToggles::m_TestTrickBoost is set) it drives an
 * effect in the rider handler at +0xD30 (cPlayerLights_BoardIsAdditive, cPlayerLights_AddDirectional; blue, size 2). In the air (motion
 * state 1) it stores a 140 x 36 quad around the board bone in a ring of 3 (up to 3 kept), plus two points 12
 * to each side; otherwise the count drops to 0.
 */
void cTrickBoostFX::update()
{
    float speed = mPowerUpTrickTimer;
    if (cPowerUpFXToggles::m_TestTrickBoost != 0)
        speed = 10.0f;
    float zeroF = 0.0f;
    if (zeroF < speed)
    {
        mRiderHandler->BoardIsAdditive(true);
        cRider* riderBase = (cRider*)((char*)static_cast<cRider*>(this));
        sV3_2EADD0 sz;
        sz.x = 2.0f;
        sz.y = 2.0f;
        sz.z = 2.0f;
        cPlayerLights& fs = *riderBase->mRiderHandler;
        sV4_2EADD0 col;
        col.x = zeroF;
        col.y = zeroF;
        col.z = 1.0f;
        col.w = zeroF;
        fs.AddDirectional(*(t4Vector*)&col, *(tRGB*)&sz);
    }
    if (zeroF < speed && (static_cast<cRider*>(this))->getMotionState() == MS_Air)
    {
        mCurrentBlurBuffer = (mCurrentBlurBuffer + 2) % 3;
        int n = mNumActiveBlurBuffers + 1;
        mNumActiveBlurBuffers = n < 4 ? n : 3;
        cRider* riderPtr = (cRider*)((char*)static_cast<cRider*>(this));
        sV4_2EADD0 pos = ((sNode_2EADD0*)((char*)riderPtr->mAnimModel->SkelMatrices + (riderPtr->mBoneBoardChild << 6)))->pos;
        sV4_2EADD0 fwd = ((sNode_2EADD0*)((char*)riderPtr->mAnimModel->SkelMatrices + (riderPtr->mBoneBoardChild << 6)))->fwd;
        sV4_2EADD0 side = ((sNode_2EADD0*)((char*)riderPtr->mAnimModel->SkelMatrices + (riderPtr->mBoneBoardChild << 6)))->side;
        (*(sV4_2EADD0*)&mConnectVertLeft) = Sub_2EADD0(pos, Scale_2EADD0(side, 12.0f));
        (*(sV4_2EADD0*)&mConnectVertRight) = Add_2EADD0(pos, Scale_2EADD0(side, 12.0f));
        ((sSlot_2EADD0*)&mPositionBuffer[0][0])[mCurrentBlurBuffer].v[0] = Sub_2EADD0(Add_2EADD0(pos, Scale_2EADD0(fwd,
                70.0f)), Scale_2EADD0(side, 18.0f));
        ((sSlot_2EADD0*)&mPositionBuffer[0][0])[mCurrentBlurBuffer].v[1] = Add_2EADD0(Add_2EADD0(pos, Scale_2EADD0(fwd,
                70.0f)), Scale_2EADD0(side, 18.0f));
        ((sSlot_2EADD0*)&mPositionBuffer[0][0])[mCurrentBlurBuffer].v[2] = Add_2EADD0(Sub_2EADD0(pos, Scale_2EADD0(fwd,
                70.0f)), Scale_2EADD0(side, 18.0f));
        ((sSlot_2EADD0*)&mPositionBuffer[0][0])[mCurrentBlurBuffer].v[3] = Sub_2EADD0(Sub_2EADD0(pos, Scale_2EADD0(fwd,
                70.0f)), Scale_2EADD0(side, 18.0f));
    }
    else
    {
        mNumActiveBlurBuffers = 0;
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/trickboostfx", cTrickBoostFX_render);
#ifdef SKIP_ASM
struct sTrailCol_B198 {
    float a;
    float r;
    float g;
    float b;
};

// cGraphicsMan's draw-state push, inline (cGraphicsMan::PushDrawState is the out-of-line copy).
static inline void pushDrawState_B198(cPS2GraphicsMan* graphicsMan)
{
    graphicsMan->m_pCurrentDrawState[1] = graphicsMan->m_pCurrentDrawState[0];
    graphicsMan->m_pCurrentDrawState++;
}

static inline void addVtx_B198(tBxVertex* v, const sTrailCol_B198& c, float s, float t, const sV4_2EADD0& pos)
{
    v->r = (int)(c.r * 255.0f);
    v->g = (int)(c.g * 255.0f);
    v->b = (int)(c.b * 255.0f);
    v->a = (int)(c.a * 128.0f);
    v->one = 1.0f;
    (*(sV4_2EADD0*)&v->p) = pos;
    v->u = s;
    v->v = t;
}

/**
 * Draws the trick boost effect as four textured strips through its stored board quads.
 *
 * Needs at least 2 quads. Uses effect texture 62 and its own draw state; each quad edge pair forms a strip
 * whose v coordinate runs from 1 (newest) to 0, drawn through the graphics manager's virtual slot 71.
 */
void cTrickBoostFX::render()
{
    if (mNumActiveBlurBuffers < 2) {
        return;
    }
    pushDrawState_B198(GrMan);
    *GrMan->m_pCurrentDrawState = sDrawState::s_defaultDrawState;
    int tex = GrMan->_EffectTexMap[62];
    short* texSlot = &GrMan->m_pCurrentDrawState->m_textureState.m_texid[0];
    *texSlot = tex;
    GrMan->m_pCurrentDrawState->m_bitGroups[0] |= 0xC;
    GrMan->m_pCurrentDrawState->m_bitGroups[1] &= 0xFE7FFFFF;
    GrMan->m_pCurrentDrawState->m_bitGroups[1] &= 0xFFCFFFFF;
    GrMan->m_pCurrentDrawState->m_bitGroups[1] = (GrMan->m_pCurrentDrawState->m_bitGroups[1] & 0xFFF00FFF) | 0x14000;
    GrMan->m_pCurrentDrawState->m_bitGroups[1] = ((int)GrMan->m_pCurrentDrawState->m_bitGroups[1] & ~3) | 2;
    GrMan->m_pCurrentDrawState->m_bitGroups[2] &= 0xE00003FF;
    GrMan->m_pCurrentDrawState->m_bitGroups[2] = ((int)GrMan->m_pCurrentDrawState->m_bitGroups[2] & ~0x3E0) | 0xE0;
    GrMan->m_pCurrentDrawState->m_bitGroups[1] = ((int)GrMan->m_pCurrentDrawState->m_bitGroups[1] & ~0x7C) | 0x1C;
    GrMan->m_pCurrentDrawState->m_bitGroups[1] = (GrMan->m_pCurrentDrawState->m_bitGroups[1] & 0xFFBFFFFF) | 0x400000;

    tBxVertex verts[4][7];
    int counts[4];
    for (int k = 3; k >= 0; k--) {
        counts[k] = 0;
    }
    sTrailCol_B198 col;
    col.a = 1.0f;
    col.r = 1.0f;
    col.g = 1.0f;
    col.b = 1.0f;
    addVtx_B198(&verts[1][counts[1]++], col, 0.5f, 0.0f, (*(sV4_2EADD0*)&mConnectVertRight));
    addVtx_B198(&verts[3][counts[3]++], col, 0.5f, 0.0f, (*(sV4_2EADD0*)&mConnectVertLeft));
    for (int i = 0; i < mNumActiveBlurBuffers; i++) {
        int slotIdx = (mCurrentBlurBuffer + i) % 3;
        col.a = 0.5f;
        col.r = 0.5f;
        col.g = 0.5f;
        col.b = 0.5f;
        float texV = 1.0f - (float)i / (float)(mNumActiveBlurBuffers - 1);
        addVtx_B198(&verts[0][counts[0]++], col, 0.0f, texV, ((sSlot_2EADD0*)&mPositionBuffer[0][0])[slotIdx].v[0]);
        addVtx_B198(&verts[0][counts[0]++], col, 1.0f, texV, ((sSlot_2EADD0*)&mPositionBuffer[0][0])[slotIdx].v[1]);
        addVtx_B198(&verts[1][counts[1]++], col, 1.0f, texV, ((sSlot_2EADD0*)&mPositionBuffer[0][0])[slotIdx].v[1]);
        addVtx_B198(&verts[1][counts[1]++], col, 0.0f, texV, ((sSlot_2EADD0*)&mPositionBuffer[0][0])[slotIdx].v[2]);
        addVtx_B198(&verts[2][counts[2]++], col, 0.0f, texV, ((sSlot_2EADD0*)&mPositionBuffer[0][0])[slotIdx].v[2]);
        addVtx_B198(&verts[2][counts[2]++], col, 1.0f, texV, ((sSlot_2EADD0*)&mPositionBuffer[0][0])[slotIdx].v[3]);
        addVtx_B198(&verts[3][counts[3]++], col, 1.0f, texV, ((sSlot_2EADD0*)&mPositionBuffer[0][0])[slotIdx].v[3]);
        addVtx_B198(&verts[3][counts[3]++], col, 0.0f, texV, ((sSlot_2EADD0*)&mPositionBuffer[0][0])[slotIdx].v[0]);
    }
    for (int k = 0; k < 4; k++) {
        cPS2GraphicsMan* ctx = GrMan;
        ctx->RenderTriStrip(counts[k], verts[k], 0);
    }
    GrMan->m_pCurrentDrawState--;
}
#endif
