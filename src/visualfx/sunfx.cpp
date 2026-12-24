#include "common.h"
#include "minmax.h"
#include "eefpu.h"
#include "animation/rideranimbase.h"
#include "ai/rider.h"
#include "bx/math3d.h"
#include "visualfx/visualeffectsman.h"
#include "visualfx/lensfx.h"
#include "visualfx/splashfx.h"
#include "ai/riderhandler.h"
#include "render/ps2graphicsman.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "visualfx/attachedemitterfx.h"
#include "render/particle.h"
#include "camera/camera.h"
#include "worldpainter/worldpainterquery.h"
#include "pc_hook.h"
#include "units.h"
#include "ai/rideranim.h"
#include "visualfx/renderstateman.h"
#include "bx/mathconst.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "bx/ps2main.h"
#include "render/graphicsman.h"

#ifdef SKIP_ASM
// t2Vector with a const float& constructor (ctor only), for the draw call's size and uv temporaries.
struct t2VectorRef : t2Vector {
    t2VectorRef(const float& ax, const float& ay)
    {
        x = ax;
        y = ay;
    }
};

// Sets the @p mask-wide field at bit @p shift of draw-state word @p word to @p v (sDrawState keeps its named bit
// fields as plain words).
static inline void SetDrawBits(sDrawState* drawState, int word, unsigned int v, unsigned int mask, int shift)
{
    drawState->m_bitGroups[word] = (drawState->m_bitGroups[word] & ~(mask << shift)) | ((v << shift) & (mask << shift));
}
#endif

//100%
INCLUDE_ASM("visualfx/sunfx", __8cSunHalo);
#ifdef SKIP_ASM
extern "C" void cSunHalo_InitLens(void *);
inline void* operator new[](unsigned int, void* p) { return p; }

// A tSunLens with its (empty) constructor: [O] On Tour's mColor is a tARGB, whose constructor gives the lens array
// the (empty) construction loop retail runs.
struct tSunLensInit : tSunLens {
    tSunLensInit() {}
};

/**
 * Constructs the sun halo: the halo base, its lens-flare table and the default lens set.
 *
 * g++ runs the cHalo base constructor (cHalo_cHalo), then it constructs the 16 lens entries (mSunLens; trivial), clears the
 * occlusion factor (mfOcclude) and the halo's mbOnScreen / mbRequestZSample shorts, then calls cSunHalo_InitLens for
 * the default flare.
 */
cSunHalo::cSunHalo()
{
    new (mSunLens) tSunLensInit[16];
    mfOcclude = 0.0f;
    mbRequestZSample = 0;
    mbOnScreen = 0;
    InitLens();
}
#endif

//100%
INCLUDE_ASM("visualfx/sunfx", cSunHalo_InitLens);
#ifdef SKIP_ASM
struct sCol_43E0 {
    float r, g, b, a;
};

extern sCol_43E0 kLens0Colour_view __asm__("kLens0Colour");
extern sCol_43E0 kLens1Colour_view __asm__("kLens1Colour");
extern sCol_43E0 kLens2Colour_view __asm__("kLens2Colour");
extern sCol_43E0 kLens3Colour_view __asm__("kLens3Colour");
extern sCol_43E0 kLens4Colour_view __asm__("kLens4Colour");
extern sCol_43E0 kLens5Colour_view __asm__("kLens5Colour");
extern sCol_43E0 kLens6Colour_view __asm__("kLens6Colour");
extern sCol_43E0 kLens7Colour_view __asm__("kLens7Colour");
extern sCol_43E0 kLens8Colour_view __asm__("kLens8Colour");



/**
 * Sets up the sun's default lens flare: nine lens elements with type, position, scale and colour.
 *
 * Clears the lens count (+0x200; On Tour mNumLens), then fills lens entries 0..8 (0x1C bytes each from +0x30: type,
 * position along the flare axis, scale, colour from kLens0Colour..kLens8Colour, On Tour's kLensNColour) and counts each
 * one. Types 1, 3, 0, 2, 0, 0, 1, 3, 1; positions run from 1.3 down to -1.0.
 */
void cSunHalo::InitLens()
{
    mNumLens = 0;
    ((&mSunLens[0]))[0].mType = 1;
    ((&mSunLens[0]))[0].mPosition = 1.3f;
    ((&mSunLens[0]))[0].mScale = 0.04f;
    (*(sCol_43E0*)&((&mSunLens[0]))[0].mColor[0]) = kLens0Colour_view;
    mNumLens++;
    ((&mSunLens[0]))[1].mType = 3;
    ((&mSunLens[0]))[1].mPosition = 0.5954133f;
    ((&mSunLens[0]))[1].mScale = 0.03453768f;
    (*(sCol_43E0*)&((&mSunLens[0]))[1].mColor[0]) = kLens1Colour_view;
    mNumLens++;
    ((&mSunLens[0]))[2].mType = 0;
    ((&mSunLens[0]))[2].mPosition = 0.5f;
    ((&mSunLens[0]))[2].mScale = 0.2f;
    (*(sCol_43E0*)&((&mSunLens[0]))[2].mColor[0]) = kLens2Colour_view;
    mNumLens++;
    ((&mSunLens[0]))[3].mType = 2;
    ((&mSunLens[0]))[3].mPosition = 0.2f;
    ((&mSunLens[0]))[3].mScale = 0.02507705f;
    (*(sCol_43E0*)&((&mSunLens[0]))[3].mColor[0]) = kLens3Colour_view;
    mNumLens++;
    ((&mSunLens[0]))[4].mType = 0;
    ((&mSunLens[0]))[4].mPosition = 0.0f;
    ((&mSunLens[0]))[4].mScale = 0.04f;
    (*(sCol_43E0*)&((&mSunLens[0]))[4].mColor[0]) = kLens4Colour_view;
    mNumLens++;
    ((&mSunLens[0]))[5].mType = 0;
    ((&mSunLens[0]))[5].mPosition = -0.5141516f;
    ((&mSunLens[0]))[5].mScale = 0.06998096f;
    (*(sCol_43E0*)&((&mSunLens[0]))[5].mColor[0]) = kLens5Colour_view;
    mNumLens++;
    ((&mSunLens[0]))[6].mType = 1;
    ((&mSunLens[0]))[6].mPosition = -0.40145567f;
    ((&mSunLens[0]))[6].mScale = 0.03011895f;
    (*(sCol_43E0*)&((&mSunLens[0]))[6].mColor[0]) = kLens6Colour_view;
    mNumLens++;
    ((&mSunLens[0]))[7].mType = 3;
    ((&mSunLens[0]))[7].mPosition = -0.61608493f;
    ((&mSunLens[0]))[7].mScale = 0.04f;
    (*(sCol_43E0*)&((&mSunLens[0]))[7].mColor[0]) = kLens7Colour_view;
    mNumLens++;
    ((&mSunLens[0]))[8].mType = 1;
    ((&mSunLens[0]))[8].mPosition = -1.0f;
    ((&mSunLens[0]))[8].mScale = 0.02068922f;
    (*(sCol_43E0*)&((&mSunLens[0]))[8].mColor[0]) = kLens8Colour_view;
    mNumLens++;
}
#endif

//100%
INCLUDE_ASM("visualfx/sunfx", cSunHalo_RenderLens);
#ifdef SKIP_ASM
static inline t2Vector operator-(const t2Vector& a, const t2Vector& b)
{
    return t2Vector(a.x - b.x, a.y - b.y);
}

static inline t2Vector operator+(const t2Vector& a, const t2Vector& b)
{
    return t2Vector(a.x + b.x, a.y + b.y);
}

static inline t2Vector operator*(const t2Vector& a, float s)
{
    return t2Vector(a.x * s, a.y * s);
}

// t4Vector with a by-reference float constructor (ctor only), for the sprite positions.
struct t4VectorRef : t4Vector {
    t4VectorRef(const float& ax, const float& ay, const float& az, const float& aw)
    {
        x = ax;
        y = ay;
        z = az;
        w = aw;
    }
};

/**
 * Draws the sun's lens-flare elements along the line from the screen centre through the sun.
 *
 * Sets the current draw state's texture to the graphics manager's _EffectTexMap[45]. Each of the mNumLens entries of
 * the lens table (mSunLens: kind, distance, size, colour) sits at centre + (sun - centre) * distance, where the sun is
 * mScreenPosition; its alpha is scaled by mfOcclude *
 * cRenderStateMan_LensIntensity(6), its UVs pick a quarter of the texture by kind (0-3; others the left half) and it is
 * drawn as a size * 300 square with cPS2GraphicsMan_DrawSprite (virtual slot 78). cSunHalo_Render calls it.
 */
void cSunHalo::RenderLens()
{
    // the screen size converts as unsigned (cvt with the 2^32 fix-up), as retail does
    float cx = (float)GrMan->GetScreenWidth() * 0.5f;
    float cy = (float)(unsigned int)GrMan->GetScreenHeight() * 0.5f;
    t2Vector center(cx, cy);
    t2Vector sun(mScreenPosition.x, mScreenPosition.y);
    t2Vector dir = sun - center;
    cPS2GraphicsMan* gfx = GrMan;
    gfx->m_pCurrentDrawState->m_textureState.m_texid[0] = gfx->getEffectTexMap(45);
    for (int i = 0; i < mNumLens; i++) {
        t2Vector pos = center + dir * mSunLens[i].mPosition;
        t2Vector uv0;
        tARGB col = *(tARGB*)mSunLens[i].mColor; // same layout: mColor is On Tour's tARGB (A, R, G, B)
        col.A *= mfOcclude * cRenderStateMan::LensIntensity(6);
        t2Vector uv1;
        switch (mSunLens[i].mType) {
        case 0:
            uv0 = t2Vector(0.0f, 0.0f);
            uv1 = t2Vector(0.5f, 0.5f);
            break;
        case 1:
            uv0 = t2Vector(0.5f, 0.0f);
            uv1 = t2Vector(1.0f, 0.5f);
            break;
        case 2:
            uv0 = t2Vector(0.0f, 0.5f);
            uv1 = t2Vector(0.5f, 1.0f);
            break;
        case 3:
            uv0 = t2Vector(0.5f, 0.5f);
            uv1 = t2Vector(1.0f, 1.0f);
            break;
        default:
            uv0 = t2Vector(0.0f, 0.0f);
            uv1 = t2Vector(0.5f, 1.0f);
            break;
        }
        float spriteSize = mSunLens[i].mScale * 300.0f;
        t2Vector sz(spriteSize, spriteSize);
        GrMan->DrawSprite(t4VectorRef(pos.x, pos.y, 0.0f, 1.0f), sz, uv0, uv1, col);
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/sunfx", cSunHalo_Render);
#ifdef SKIP_ASM
extern "C" void cSunHalo_RenderLens_4A08(cSunHalo*, tViewInfo*) __asm__("cSunHalo_RenderLens");

// tARGB with by-reference float constructors (ctor only), for the sprite's colour (t4VectorRef: cSunHalo_RenderLens).
struct tARGBRef : tARGB {
    tARGBRef() {}
    tARGBRef(const float& a, const float& r, const float& g, const float& b)
    {
        A = a;
        R = r;
        G = g;
        B = b;
    }
};

/**
 * Draws the sun sprite and its lens flare for one view, in a pushed orthographic viewport.
 *
 * Skipped while the sun is not on screen (mbOnScreen). Uses render-state set 6 for view 0, else 7: the colour is
 * (1, SunColorR/G/B) with its alpha scaled by mfOcclude * SunIntensity, the size is SunRadius (1 means 320) and the
 * texture is _EffectTexMap[51 + SunType]; nothing is drawn when the alpha is not positive. Pushes a default draw state
 * (blend and texture fields set), the view's rectangle as an orthographic viewport and an identity view, draws a
 * size-square sprite at mScreenPosition (DrawSprite), calls cSunHalo_RenderLens and pops everything again.
 *
 * @param viewInfo  the view (On Tour ViewInfo): its mViewRect is the viewport
 * @param viewId  the view index (On Tour ViewID): render-state set 6 for view 0, 7 otherwise
 */
void cSunHalo::Render(tViewInfo* viewInfo, int viewId)
{
    if (mbOnScreen == 0)
        return;
    int id = !viewId ? 6 : 7;
    float sunRed = cRenderStateMan::SunColorR(id);
    float sunGreen = cRenderStateMan::SunColorG(id);
    float sunBlue = cRenderStateMan::SunColorB(id);
    tARGBRef col;
    col = tARGBRef(1.0f, sunRed, sunGreen, sunBlue);
    col.A *= mfOcclude * cRenderStateMan::SunIntensity(id);
    float size = cRenderStateMan::SunRadius(id);
    int tex = cRenderStateMan::SunType(id);
    if (size == 1.0f)
        size = 320.0f;
    if (col.A <= 0.0f)
        return;
    cPS2GraphicsMan* gfx = cGraphicsMan_TheGraphicsMan;
    gfx->m_pCurrentDrawState[1] = gfx->m_pCurrentDrawState[0];
    gfx->m_pCurrentDrawState++;
    *gfx->m_pCurrentDrawState = sDrawState::s_defaultDrawState;
    gfx->PushViewport();
    gfx->SetViewportOrthographic(viewInfo->mViewRect.X, viewInfo->mViewRect.Y, viewInfo->mViewRect.W,
                                 viewInfo->mViewRect.H, 0.0f, 1.0f, 1, 0);
    gfx->PushView();
    gfx->SetView1(t4mat_Identity);
    SetDrawBits(gfx->m_pCurrentDrawState, 1, 1, 1, 22);
    SetDrawBits(gfx->m_pCurrentDrawState, 1, 2, 3, 23);
    SetDrawBits(gfx->m_pCurrentDrawState, 1, 0, 3, 20);
    SetDrawBits(gfx->m_pCurrentDrawState, 1, 20, 0xFF, 12);
    SetDrawBits(gfx->m_pCurrentDrawState, 1, 0, 3, 0);
    SetDrawBits(gfx->m_pCurrentDrawState, 2, 0, 0x7FFFF, 10);
    SetDrawBits(gfx->m_pCurrentDrawState, 1, 7, 0x1F, 2);
    SetDrawBits(gfx->m_pCurrentDrawState, 2, 8, 0x1F, 5);
    gfx->m_pCurrentDrawState->m_textureState.m_texid[0] = gfx->getEffectTexMap(tex + 51);
    t4VectorRef pos(mScreenPosition.x, mScreenPosition.y, 0.0f, 1.0f);
    PC_HOOK(sun_flare, this, 1);        // PC: the flare's sprites move with the sun between ticks (pc/framerate.cpp)
    gfx->DrawSprite(pos, t2VectorRef(size, size), t2VectorRef(0.0f, 0.0f), t2VectorRef(1.0f, 1.0f), col);
    cSunHalo_RenderLens_4A08(this, viewInfo);
    PC_HOOK(sun_flare, this, 0);
    gfx->m_pCurrentDrawState--;
    gfx->PopView();
    gfx->PopViewport();
}
#endif

//100%
INCLUDE_ASM("visualfx/sunfx", cSunHalo_Process);
#ifdef SKIP_ASM
extern "C" float cRenderStateMan_SunPitchOffset(int);
extern "C" float cRenderStateMan_SunYawOffset(int);

struct sV4_4DB8 : t4Vector {
    sV4_4DB8() {}
    sV4_4DB8(float ax, float ay, float az, float aw) { x = ax; y = ay; z = az; w = aw; }
};

struct sRect_4DB8 {
    float x, y, w, h;
};

struct sCam_4DB8 {
    sRect_4DB8 vp;
    sV4_4DB8 m[4];
    char pad50[8];
    float farClip;
    void MulVec(sV4_4DB8* out, const sV4_4DB8& v) const
    {
        *out = v;
        out->x = v.x * m[0].x + v.y * m[0].y + v.z * m[0].z + v.w * m[0].w;
        out->y = v.x * m[1].x + v.y * m[1].y + v.z * m[1].z + v.w * m[1].w;
        out->z = v.x * m[2].x + v.y * m[2].y + v.z * m[2].z + v.w * m[2].w;
        out->w = v.x * m[3].x + v.y * m[3].y + v.z * m[3].z + v.w * m[3].w;
    }
};

// PORT: PS2-only VU0 inline asm (in-place vector * scalar).
static inline void ScaleEq_4DB8(sV4_4DB8& v, float s)
{
#if EE_INLINE_ASM
    int t;
    __asm__(
        "mfc1      %1, %3\n"
        "lqc2      $vf4, %2\n"
        "qmtc2.ni  %1, $vf3\n"
        "vmulx.xyzw $vf5, $vf4, $vf3x\n"
        "sqc2      $vf5, %0\n"
        : "=m"(v), "=&r"(t)
        : "m"(v), "f"(s)
        : "memory");
#else
    v.x *= s;
    v.y *= s;
    v.z *= s;
    v.w *= s;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (in-place vector add).
static inline void AddEq_4DB8(sV4_4DB8& a, const sV4_4DB8& b)
{
#if EE_INLINE_ASM
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(a)
        : "m"(a), "m"(b)
        : "memory");
#else
    a.x += b.x;
    a.y += b.y;
    a.z += b.z;
    a.w += b.w;
#endif /* EE_INLINE_ASM */
}

static inline float clamp_4DB8(float v, float lo, float hi)
{
    return (v >= lo) ? MinOf(v, hi) : lo;
}

/**
 * Places the sun on screen for one view and works out whether it is visible.
 *
 * With no sun (cRenderStateMan_SunType(6) == -1) it clears mbOnScreen and mbRequestZSample (+0x2C, +0x2E). Otherwise
 * the direction comes from render-state set 6, or 7 when @p flag is set: SunYawOffset and SunPitchOffset in degrees, or
 * a default of 107 and 16 degrees when both are 0. The sun is put that direction at the view's far clip (+0x58) - 500
 * from the camera position (from the view matrix); if cPS2GraphicsMan_GetOutCode (slot 91) culls it, both flags and
 * mfOcclude (+0x204) are cleared. Else both flags are set, mScreenPosition (+0x1F0) becomes
 * cPS2GraphicsMan_GetScreenCoord's result (slot 92), the 16x16 rectangle around it is mZRect (+0x0), a copy clamped to
 * the view is mZSRect (+0x10) and the depth is mZDist (+0x24). Likely bug: the y clamp uses the viewport's x plus its
 * height as the upper bound.
 *
 * @param cam  the view info: viewport rectangle, view matrix (+0x10) and far clip (+0x58)
 * @param flag  nonzero picks render-state set 7 instead of 6
 */
extern "C" void cSunHalo_Process(cSunHalo* self, sCam_4DB8* cam, int flag)
{
    cPS2GraphicsMan* ps2GraphicsMan = cGraphicsMan_TheGraphicsMan;
    PC_HOOK(track_sun, self, flag);     // PC: an imported track's sun setting in the sun record (pc/tracks/sun.cpp)
    if (cRenderStateMan::SunType(6) == -1) {
        self->mbOnScreen = 0;
        self->mbRequestZSample = 0;
        return;
    }
    float dist = cam->farClip - 500.0f;
    int id = !flag ? 6 : 7;
    float azimuth = deg2rad(cRenderStateMan_SunYawOffset(id));
    float elevation = deg2rad(cRenderStateMan_SunPitchOffset(id));
    float sa, ca, sb, cb;
    if (azimuth == 0.0f && elevation == 0.0f) {
        fSinCos(&sa, &ca, deg2rad(107.0f));
        fSinCos(&sb, &cb, deg2rad(16.0f));
    } else {
        fSinCos(&sa, &ca, azimuth);
        fSinCos(&sb, &cb, elevation);
    }
    sV4_4DB8 dir;
    sV4_4DB8 sun;
    {
        // PORT: PS2-only VU0 inline asm (dir = row 3 of the view matrix * -1; written out in place:
        // an inline helper's parameter/frame pseudo keeps &temp in an s-reg up to the Project call).
        sV4_4DB8 viewPos = cam->m[3];
        sV4_4DB8 negViewPos;
        int scaleBits;
#if EE_INLINE_ASM
        __asm__(
            "mfc1      %1, %3\n"
            "lqc2      $vf4, %2\n"
            "qmtc2.ni  %1, $vf3\n"
            "vmulx.xyzw $vf5, $vf4, $vf3x\n"
            "sqc2      $vf5, %0\n"
            : "=m"(negViewPos), "=&r"(scaleBits)
            : "m"(viewPos), "f"(-1.0f)
            : "memory");
#else
        negViewPos.x = viewPos.x * -1.0f;
        negViewPos.y = viewPos.y * -1.0f;
        negViewPos.z = viewPos.z * -1.0f;
        negViewPos.w = viewPos.w * -1.0f;
#endif /* EE_INLINE_ASM */
        dir = negViewPos;
    }
    cam->MulVec(&sun, dir);
    dir = sun;
    dir.w = 1.0f;
    sun.x = ca * cb;
    sun.y = sa * cb;
    sun.z = sb;
    sun.w = 0.0f;
    ScaleEq_4DB8(sun, dist);
    AddEq_4DB8(sun, dir);
    if (ps2GraphicsMan->GetOutCode(sun)) {
        self->mbOnScreen = 0;
        self->mbRequestZSample = 0;
        self->mfOcclude = 0.0f;
        return;
    }
    self->mbOnScreen = 1;
    self->mbRequestZSample = 1;
    self->mScreenPosition = ps2GraphicsMan->GetScreenCoord(sun);
    PC_HOOK(sun_place, self, &sun);     // PC: the sun's point, its flare between ticks (pc/framerate.cpp)
    self->mZRect.X = self->mScreenPosition.x - 8.0f;
    self->mZRect.Y = self->mScreenPosition.y - 8.0f;
    self->mZRect.W = 16.0f;
    self->mZRect.H = 16.0f;
    *(sRect_4DB8*)&self->mZSRect = *(sRect_4DB8*)&self->mZRect;
    self->mZSRect.X = clamp_4DB8(self->mZSRect.X, 0.0f, cam->vp.x + cam->vp.w - 16.0f);
    self->mZSRect.Y = clamp_4DB8(self->mZSRect.Y, 0.0f, cam->vp.x + cam->vp.h - 16.0f);
    self->mZDist = self->mScreenPosition.z;
}
#endif
