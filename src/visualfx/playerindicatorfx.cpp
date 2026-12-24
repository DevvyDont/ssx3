#include "common.h"
#include "eefpu.h"
#include "vu0.h"
#include "render/2drender.h"
#include "camera/camera.h"
#include "render/particle.h"
#include "main/gameviewman.h"
#include "main/sectionman.h"
#include "visualfx/snowfall.h"
#include "visualfx/lensfx.h"
#include "visualfx/transitionman.h"
#include "visualfx/transitionobj.h"
#include "be/beintnewrace.h"
#include "ai/riderhandler.h"
#include "render/ps2graphicsman.h"
#include "be/beintnetwork.h"
#include "scripter/ssxscriptengine.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "ai/ai.h"
#include "animation/rideranimbase.h"
#include "visualfx/attachedemitterfx.h"
#include "ai/rideranim.h"
#include "be/be.h"
#include "visualfx/splashfx.h"
#include "bx/memory.h"
#include "bx/ps2main.h"
#include "object/flagnode.h"
#include "visualfx/ps2lensfx.h"
#include "visualfx/visualeffectsman.h"
#include "visualfx/worldlightman.h"
#include "bx/math3d.h"

#ifdef SKIP_ASM
extern char* GrMan_boardwakefx __asm__("GrMan");
#endif

//100%
INCLUDE_ASM("visualfx/playerindicatorfx", cPlayerIndicatorFX_cPlayerIndicatorFX);
#ifdef SKIP_ASM
// g++ 2.95 vtable entry (no thunks): {delta, index, fn}. Vtables are double-aligned.
struct sVtEnt3680 {
    short delta;
    short index;
    void* fn;
};

struct sVt9_3680 {
    sVtEnt3680 e[9];
} __attribute__((aligned(8)));

struct sVt22_3680 {
    sVtEnt3680 e[22];
} __attribute__((aligned(8)));

extern "C" void cPlayerIndicatorFX_reset(cPlayerIndicatorFX* self);

/**
 * Constructs a rider's player indicator (the light beam above another player) and resets its colours.
 *
 * In a complete object the cRider virtual base (at +0x40) is built first.
 */
cPlayerIndicatorFX::cPlayerIndicatorFX()
{
    reset();
}
#endif

//100%
INCLUDE_ASM("visualfx/playerindicatorfx", _$_18cPlayerIndicatorFX);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Destroys a player indicator; this part of the destructor has nothing to free.
 */
cPlayerIndicatorFX::~cPlayerIndicatorFX()
{
}

#endif

//100%
INCLUDE_ASM("visualfx/playerindicatorfx", cPlayerIndicatorFX_reset);
#ifdef SKIP_ASM
// tARGB with On Tour's tARGB(float a, float r, float g, float b) constructor.
struct tARGBInit : tARGB {
    tARGBInit(float a, float r, float g, float b)
    {
        A = a;
        R = r;
        G = g;
        B = b;
    }
};

/**
 * Resets a player indicator's colours; despite the name it reads no replay data (it takes no frame).
 *
 * The pulse runs between (0.5, 1, 0, 0) and (0.7, 1, 0.7, 0.7), starting at the first; PulseAng is cleared.
 */
void cPlayerIndicatorFX::reset()
{
    MinColor = tARGBInit(0.5f, 1.0f, 0.0f, 0.0f);
    MaxColor = tARGBInit(0.7f, 1.0f, 0.7f, 0.7f);
    CurColor = MinColor;
    PulseAng = 0.0f;
}
#endif

//100%
INCLUDE_ASM("visualfx/playerindicatorfx", cPlayerIndicatorFX_update);
#ifdef SKIP_ASM
/**
 * Pulses a player indicator's colour between its two colours with a sine wave, while its rider is active.
 *
 * The phase advances by kBeamPulseRate / 60 each frame and wraps at 2 pi. Nothing happens when the rider's
 * virtual slot 8 (on its +0x6C0 part) returns 0.
 */
void cPlayerIndicatorFX::update()
{
    if (isHuman() == 0) return;
    float half = 0.5f;
    float newPhase = PulseAng + kBeamPulseRate * (1.0f / 60.0f);
    float turns = newPhase * (1.0f / 6.2831855f) + half;
    float wholeTurns;
    wholeTurns = TruncF(turns);
    if (turns < wholeTurns) wholeTurns -= 1.0f;
    float wrapped = newPhase - wholeTurns * 6.2831855f;
    PulseAng = wrapped;
    float blend = fCos(wrapped) * half + half;
    float invBlend = 1.0f - blend;
    CurColor.A = blend * MinColor.A + invBlend * MaxColor.A;
    CurColor.R = blend * MinColor.R + invBlend * MaxColor.R;
    CurColor.G = blend * MinColor.G + invBlend * MaxColor.G;
    CurColor.B = blend * MinColor.B + invBlend * MaxColor.B;
}
#endif

//100%
INCLUDE_ASM("visualfx/playerindicatorfx", cPlayerIndicatorFX_render);
#ifdef SKIP_ASM
struct sVtx_3AF8 {
    float s, t, q, pad;
    int r, g, b, a;
    t4Vector pos;
    sVtx_3AF8() {}
};


extern sDrawState sDrawState_s_defaultDrawState_3AF8 __asm__("sDrawState_s_defaultDrawState");

// Render context (GrMan): state stack at 0xE84, vtable at 0x10D8.
struct sRCtx_3AF8 {
    char pad[0xE84];
    sDrawState* top;            // 0xE84
    char padE88[0xFFC - 0xE88];
    int tex;                    // 0xFFC
    char pad1000[0x10D8 - 0x1000];
    virtual void v01();
    virtual void v02();
    virtual void v03();
    virtual void v04();
    virtual void v05();
    virtual void v06();
    virtual void v07();
    virtual void v08();
    virtual void v09();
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
    virtual float* GetView();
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
    virtual void RenderTriStrip(int n, sVtx_3AF8* v, int a);
};

static inline void Set4_3AF8(t4Vector& v, float x, float y, float z, float w)
{
    v.x = x;
    v.y = y;
    v.z = z;
    v.w = w;
}

static inline void rsSetA_3AF8(sRCtx_3AF8* ctx, int mask, int shift, int v)
{
    ctx->top->m_bitGroups[1] = ((int)ctx->top->m_bitGroups[1] & ~mask) | ((v << shift) & mask);
}

static inline void rsSetB_3AF8(sRCtx_3AF8* ctx, int mask, int shift, int v)
{
    ctx->top->m_bitGroups[2] = ((int)ctx->top->m_bitGroups[2] & ~mask) | ((v << shift) & mask);
}

static inline int rsTex_3AF8(sRCtx_3AF8* ctx)
{
    return ctx->tex;
}

static inline int ShouldDraw_3AF8(cPlayerIndicatorFX* self)
{
    int vis = 0;
    if (SSXApp->Game->AI->NumberOfPlayersAllocated >= 2) {
        if (self->isHuman()) {
            cGameViewMan* views = SSXApp->Game->ViewMan;
            if (views->m_uiNumView >= 2) {
                vis = (int)views->m_uiCurrentView != self->mViewIndex;
            }
        }
        SSXApp->BE->getInterface(7);
        if (cBENetworkInterface_networkOpt.bIsNetworkGame != 0) {
            vis = self->mIsLocal == 0;
        }
    } else if (!self->isHuman()) {
        cBE::getBE()->getInterface(0);
        if ((unsigned int)(cBENewRaceInterface_newRace.cGameEvent - 4) < 2) {
            int mode = SSXApp->Game->SectionMan->mBELocationID;
            if ((unsigned int)(mode - 14) < 3) vis = 1;
        }
    }
    if (self->mIsInNIS) {
        vis = 0;
    }
    return vis;
}

/**
 * Draws a player indicator: a tall beam of light (about 20000 units) rising from the rider's head.
 *
 * It faces the camera, is 170 units wide and fades out at both ends. It is drawn in split screen for the
 * other player's rider seen from the other view, for remote riders in network games, and for AI riders in
 * some event modes. It is never drawn during an in-game cutscene (mIsInNIS).
 */
void cPlayerIndicatorFX::render()
{
    if (!ShouldDraw_3AF8(this)) {
        return;
    }
    {
        sRCtx_3AF8* renderCtx = (sRCtx_3AF8*)GrMan_boardwakefx;
        renderCtx->top[1] = renderCtx->top[0];
        renderCtx->top++;
    }
    *((sRCtx_3AF8*)GrMan_boardwakefx)->top = sDrawState_s_defaultDrawState_3AF8;
    {
        sRCtx_3AF8* renderCtx = (sRCtx_3AF8*)GrMan_boardwakefx;
        rsSetA_3AF8(renderCtx, 0x400000, 22, 1);
        rsSetA_3AF8(renderCtx, 0x7C, 2, 7);
        rsSetA_3AF8(renderCtx, 0x3, 0, 2);
        rsSetB_3AF8(renderCtx, 0x1FFFFC00, 10, 0);
        rsSetB_3AF8(renderCtx, 0x3E0, 5, 7);
        *renderCtx->top->m_textureState.m_texid = rsTex_3AF8(renderCtx);
    }
    float* viewMat = (float *)GrMan->GetView();
    t4Vector side;
    Set4_3AF8(side, viewMat[0], viewMat[4], viewMat[8], 0.0f);
    t4Vector up;
    Set4_3AF8(up, viewMat[1], viewMat[5], viewMat[9], 0.0f);
    const t4Matrix& headBone = mAnimModel->SkelMatrices[mBoneHead];
    t4Vector pos = headBone.row[3];
    const t4Vector* base = &pos;
    t4Vector beamTip = Vec4Add(*base, Vec4Scale(up, 20260.0f));
    t4Vector beamUpper = Vec4Add(*base, Vec4Scale(up, 20130.0f));
    t4Vector beamLower = Vec4Add(*base, Vec4Scale(up, 130.0f));
    t4Vector off = Vec4Scale(side, 85.0f);
    tARGB fade;
    fade.A = 0.0f;
    fade.R = CurColor.R;
    fade.G = CurColor.G;
    fade.B = CurColor.B;
    sVtx_3AF8 verts[8];
    {
        t4Vector vertPos = Vec4Sub(*base, off);
        verts[0].r = (int)(fade.R * 255.0f);
        verts[0].g = (int)(fade.G * 255.0f);
        verts[0].b = (int)(fade.B * 255.0f);
        verts[0].a = (int)(fade.A * 128.0f);
        verts[0].q = 1.0f;
        verts[0].pos = vertPos;
        verts[0].s = 0.0f;
        verts[0].t = 1.0f;
    }
    {
        t4Vector vertPos = Vec4Add(*base, off);
        verts[1].r = (int)(fade.R * 255.0f);
        verts[1].g = (int)(fade.G * 255.0f);
        verts[1].b = (int)(fade.B * 255.0f);
        verts[1].a = (int)(fade.A * 128.0f);
        verts[1].q = 1.0f;
        verts[1].pos = vertPos;
        verts[1].s = 1.0f;
        verts[1].t = 1.0f;
    }
    {
        t4Vector vertPos = Vec4Sub(beamLower, off);
        verts[2].r = (int)(CurColor.R * 255.0f);
        verts[2].g = (int)(CurColor.G * 255.0f);
        verts[2].b = (int)(CurColor.B * 255.0f);
        verts[2].a = (int)(CurColor.A * 128.0f);
        verts[2].q = 1.0f;
        verts[2].pos = vertPos;
        verts[2].s = 0.0f;
        verts[2].t = 0.0f;
    }
    {
        t4Vector vertPos = Vec4Add(beamLower, off);
        verts[3].r = (int)(CurColor.R * 255.0f);
        verts[3].g = (int)(CurColor.G * 255.0f);
        verts[3].b = (int)(CurColor.B * 255.0f);
        verts[3].a = (int)(CurColor.A * 128.0f);
        verts[3].q = 1.0f;
        verts[3].pos = vertPos;
        verts[3].s = 1.0f;
        verts[3].t = 0.0f;
    }
    {
        t4Vector vertPos = Vec4Sub(beamUpper, off);
        verts[4].r = (int)(CurColor.R * 255.0f);
        verts[4].g = (int)(CurColor.G * 255.0f);
        verts[4].b = (int)(CurColor.B * 255.0f);
        verts[4].a = (int)(CurColor.A * 128.0f);
        verts[4].q = 1.0f;
        verts[4].pos = vertPos;
        verts[4].s = 0.0f;
        verts[4].t = 1.0f;
    }
    {
        t4Vector vertPos = Vec4Add(beamUpper, off);
        verts[5].r = (int)(CurColor.R * 255.0f);
        verts[5].g = (int)(CurColor.G * 255.0f);
        verts[5].b = (int)(CurColor.B * 255.0f);
        verts[5].a = (int)(CurColor.A * 128.0f);
        verts[5].q = 1.0f;
        verts[5].pos = vertPos;
        verts[5].s = 1.0f;
        verts[5].t = 1.0f;
    }
    {
        t4Vector vertPos = Vec4Sub(beamTip, off);
        verts[6].r = (int)(fade.R * 255.0f);
        verts[6].g = (int)(fade.G * 255.0f);
        verts[6].b = (int)(fade.B * 255.0f);
        verts[6].a = (int)(fade.A * 128.0f);
        verts[6].q = 1.0f;
        verts[6].pos = vertPos;
        verts[6].s = 0.0f;
        verts[6].t = 0.0f;
    }
    {
        t4Vector vertPos = Vec4Add(beamTip, off);
        verts[7].r = (int)(fade.R * 255.0f);
        verts[7].g = (int)(fade.G * 255.0f);
        verts[7].b = (int)(fade.B * 255.0f);
        verts[7].a = (int)(fade.A * 128.0f);
        verts[7].q = 1.0f;
        verts[7].pos = vertPos;
        verts[7].s = 1.0f;
        verts[7].t = 0.0f;
    }
    GrMan->RenderTriStrip(8, (tBxVertex*)verts, 0);
    GrMan->m_pCurrentDrawState--;
}
#endif
