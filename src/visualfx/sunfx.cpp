#include "common.h"
#include "bx/bxutil.h"
#include "bx/math3d.h"
#include "bx/mathconst.h"
#include "pc_hook.h"
#include "render/ps2graphicsman.h"
#include "units.h"
#include "visualfx/fxloader.h"
#include "visualfx/lensfx.h"
#include "visualfx/renderstateman.h"
#include "visualfx/worldlightman.h"

//100%
INCLUDE_ASM("visualfx/sunfx", __8cSunHalo);
#ifdef SKIP_ASM
static const float kSunYaw = 107.0f;        // degrees, where a world does not say
static const float kSunPitch = 16.0f;
static const float kSunRadius = 320.0f;     // on the screen, where a world does not say
static const float kLensRadius = 300.0f;

cSunHalo::cSunHalo()
{
    mfOcclude = 0.0f;
    mbRequestZSample = 0;
    mbOnScreen = 0;
    InitLens();
}
#endif

//100%
INCLUDE_ASM("visualfx/sunfx", InitLens__8cSunHalo);
#ifdef SKIP_ASM
// The flare's nine rings, on the line from the sun (at 1) through the middle of the screen (at 0).
void cSunHalo::InitLens()
{
    mNumLens = 0;
    mSunLens[0].mType = tSunLens::kTopRight;
    mSunLens[0].mPosition = 1.3f;
    mSunLens[0].mScale = 0.04f;
    mSunLens[0].mColor = kLens0Colour;
    mNumLens++;
    mSunLens[1].mType = tSunLens::kBottomRight;
    mSunLens[1].mPosition = 0.5954133f;
    mSunLens[1].mScale = 0.03453768f;
    mSunLens[1].mColor = kLens1Colour;
    mNumLens++;
    mSunLens[2].mType = tSunLens::kTopLeft;
    mSunLens[2].mPosition = 0.5f;
    mSunLens[2].mScale = 0.2f;
    mSunLens[2].mColor = kLens2Colour;
    mNumLens++;
    mSunLens[3].mType = tSunLens::kBottomLeft;
    mSunLens[3].mPosition = 0.2f;
    mSunLens[3].mScale = 0.02507705f;
    mSunLens[3].mColor = kLens3Colour;
    mNumLens++;
    mSunLens[4].mType = tSunLens::kTopLeft;
    mSunLens[4].mPosition = 0.0f;
    mSunLens[4].mScale = 0.04f;
    mSunLens[4].mColor = kLens4Colour;
    mNumLens++;
    mSunLens[5].mType = tSunLens::kTopLeft;
    mSunLens[5].mPosition = -0.5141516f;
    mSunLens[5].mScale = 0.06998096f;
    mSunLens[5].mColor = kLens5Colour;
    mNumLens++;
    mSunLens[6].mType = tSunLens::kTopRight;
    mSunLens[6].mPosition = -0.40145567f;
    mSunLens[6].mScale = 0.03011895f;
    mSunLens[6].mColor = kLens6Colour;
    mNumLens++;
    mSunLens[7].mType = tSunLens::kBottomRight;
    mSunLens[7].mPosition = -0.61608493f;
    mSunLens[7].mScale = 0.04f;
    mSunLens[7].mColor = kLens7Colour;
    mNumLens++;
    mSunLens[8].mType = tSunLens::kTopRight;
    mSunLens[8].mPosition = -1.0f;
    mSunLens[8].mScale = 0.02068922f;
    mSunLens[8].mColor = kLens8Colour;
    mNumLens++;
}
#endif

//100%
INCLUDE_ASM("visualfx/sunfx", RenderLens__8cSunHaloR9tViewInfo);
#ifdef SKIP_ASM
void cSunHalo::RenderLens(tViewInfo& viewInfo)
{
    float centerX = (float)GrMan->GetScreenWidth() * 0.5f;
    float centerY = (float)GrMan->GetScreenHeight() * 0.5f;
    t2Vector center(centerX, centerY);
    t2Vector sun(mScreenPosition.x, mScreenPosition.y);
    t2Vector line = sun - center;
    GrMan->SetTexture(GrMan->getEffectTexMap(kEffectTex_Lens), 0);
    for (int i = 0; i < mNumLens; i++) {
        t2Vector position = center + line * mSunLens[i].mPosition;
        t2Vector uv0;
        tARGB colour = mSunLens[i].mColor;
        colour.A *= mfOcclude * cRenderStateMan::LensIntensity(eRSCamera0);
        t2Vector uv1;
        switch (mSunLens[i].mType) {
        case tSunLens::kTopLeft:
            uv0 = t2Vector(0.0f, 0.0f);
            uv1 = t2Vector(0.5f, 0.5f);
            break;
        case tSunLens::kTopRight:
            uv0 = t2Vector(0.5f, 0.0f);
            uv1 = t2Vector(1.0f, 0.5f);
            break;
        case tSunLens::kBottomLeft:
            uv0 = t2Vector(0.0f, 0.5f);
            uv1 = t2Vector(0.5f, 1.0f);
            break;
        case tSunLens::kBottomRight:
            uv0 = t2Vector(0.5f, 0.5f);
            uv1 = t2Vector(1.0f, 1.0f);
            break;
        default:
            uv0 = t2Vector(0.0f, 0.0f);
            uv1 = t2Vector(0.5f, 1.0f);
            break;
        }
        float radius = mSunLens[i].mScale * kLensRadius;
        t2Vector size(radius, radius);
        GrMan->DrawSprite(t4Vector(position, 0.0f, 1.0f), size, uv0, uv1, colour);
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/sunfx", Render__8cSunHaloR9tViewInfoi);
#ifdef SKIP_ASM
// Draws the sun, and over it the flare, as much as was to be seen of the sun when SampleLens last looked.
void cSunHalo::Render(tViewInfo& viewInfo, int viewId)
{
    if (!mbOnScreen) {
        return;
    }
    int camera = !viewId ? eRSCamera0 : eRSCamera1;
    float red = cRenderStateMan::SunColorR(camera);
    float green = cRenderStateMan::SunColorG(camera);
    float blue = cRenderStateMan::SunColorB(camera);
    tARGB colour;
    colour = tARGB(1.0f, red, green, blue);
    colour.A *= mfOcclude * cRenderStateMan::SunIntensity(camera);
    float size = cRenderStateMan::SunRadius(camera);
    int type = cRenderStateMan::SunType(camera);
    if (size == 1.0f) size = kSunRadius;
    if (colour.A <= 0.0f) {
        return;
    }
    cPS2GraphicsMan* gfx = cGraphicsMan_TheGraphicsMan;
    gfx->PushDrawState();
    gfx->SetDefaultDrawState();
    gfx->PushViewport();
    gfx->SetViewportOrthographic(viewInfo.mViewRect.X, viewInfo.mViewRect.Y, viewInfo.mViewRect.W,
                                 viewInfo.mViewRect.H, 0.0f, 1.0f, 1, 0);
    gfx->PushView();
    gfx->SetView1(t4mat_Identity);
    gfx->SetDepthMask(1);
    gfx->SetPixelTest(GM_DEPTH_ALWAYS, GM_ATEST_NONE, 20);
    gfx->SetAlphaSort(GM_SORT_OPAQUE, 0);
    gfx->SetBlendMode(GM_SRCxSRC_ALPHA__DSTxONE, 0);
    gfx->SetDrawLayer(GM_DRAWLAYER_SCREENFX);
    gfx->SetTexture(gfx->getEffectTexMap(kEffectTex_Sun1 + type), 0);
    t4Vector position(mScreenPosition.x, mScreenPosition.y, 0.0f, 1.0f);
    PC_HOOK(sun_flare, this, 1);        // PC: the flare's sprites move with the sun between ticks (pc/framerate.cpp)
    gfx->DrawSprite(position, t2Vector(size, size), t2Vector(0.0f, 0.0f), t2Vector(1.0f, 1.0f), colour);
    RenderLens(viewInfo);
    PC_HOOK(sun_flare, this, 0);
    gfx->PopDrawState();
    gfx->PopView();
    gfx->PopViewport();
}
#endif

//100%
INCLUDE_ASM("visualfx/sunfx", Process__8cSunHaloR9tViewInfoi);
#ifdef SKIP_ASM
// @p out: the vector through the transpose of the matrix, so back through its rotation.
static inline void unrotate(t4Vector& out, const t4Vector& v, const t4Matrix& m)
{
    out = v;
    out.x = v.x * m.row[0].x + v.y * m.row[0].y + v.z * m.row[0].z + v.w * m.row[0].w;
    out.y = v.x * m.row[1].x + v.y * m.row[1].y + v.z * m.row[1].z + v.w * m.row[1].w;
    out.z = v.x * m.row[2].x + v.y * m.row[2].y + v.z * m.row[2].z + v.w * m.row[2].w;
    out.w = v.x * m.row[3].x + v.y * m.row[3].y + v.z * m.row[3].z + v.w * m.row[3].w;
}

// Finds the sun on the screen, a point near the far end of the view the way the world's settings say, and the square
// around it whose depth SampleLens will look at.
void cSunHalo::Process(tViewInfo& viewInfo, int viewId)
{
    cPS2GraphicsMan* gfx = cGraphicsMan_TheGraphicsMan;
    PC_HOOK(track_sun, this, viewId);   // PC: an imported track's sun setting in the sun record (pc/tracks/sun.cpp)
    if (cRenderStateMan::SunType(eRSCamera0) == -1) {
        mbOnScreen = 0;
        mbRequestZSample = 0;
        return;
    }
    float distance = viewInfo.mZFar - 500.0f;
    int camera = !viewId ? eRSCamera0 : eRSCamera1;
    float yaw = deg2rad(cRenderStateMan::SunYawOffset(camera));
    float pitch = deg2rad(cRenderStateMan::SunPitchOffset(camera));
    float sinYaw, cosYaw, sinPitch, cosPitch;
    if (yaw == 0.0f && pitch == 0.0f) {
        fSinCos(deg2rad(kSunYaw), sinYaw, cosYaw);
        fSinCos(deg2rad(kSunPitch), sinPitch, cosPitch);
    } else {
        fSinCos(yaw, sinYaw, cosYaw);
        fSinCos(pitch, sinPitch, cosPitch);
    }
    t4Vector eye;
    t4Vector sun;
    {
        // offset * -1.0f; the operator would keep offset's address in a register.
        t4Vector offset = viewInfo.mViewMat.getOffset();
        t4Vector back;
#if EE_INLINE_ASM
        int scale;
        __asm__(
            "mfc1      %1, %3\n"
            "lqc2      $vf4, %2\n"
            "qmtc2.ni  %1, $vf3\n"
            "vmulx.xyzw $vf5, $vf4, $vf3x\n"
            "sqc2      $vf5, %0\n"
            : "=m"(back), "=&r"(scale)
            : "m"(offset), "f"(-1.0f)
            : "memory");
#else
        back = offset * -1.0f;
#endif /* EE_INLINE_ASM */
        eye = back;
    }
    unrotate(sun, eye, viewInfo.mViewMat);
    eye = sun;
    eye.w = 1.0f;
    sun.x = cosYaw * cosPitch;
    sun.y = sinYaw * cosPitch;
    sun.z = sinPitch;
    sun.w = 0.0f;
    sun *= distance;
    sun += eye;
    if (gfx->GetOutCode(sun)) {
        mbOnScreen = 0;
        mbRequestZSample = 0;
        mfOcclude = 0.0f;
        return;
    }
    mbOnScreen = 1;
    mbRequestZSample = 1;
    mScreenPosition = gfx->GetScreenCoord(sun);
    PC_HOOK(sun_place, this, &sun);     // PC: the sun's point, its flare between ticks (pc/framerate.cpp)
    mZRect.X = mScreenPosition.x - 8.0f;
    mZRect.Y = mScreenPosition.y - 8.0f;
    mZRect.W = 16.0f;
    mZRect.H = 16.0f;
    mZSRect = mZRect;
    mZSRect.X = bracket(0.0f, mZSRect.X, viewInfo.mViewRect.X + viewInfo.mViewRect.W - 16.0f);
    mZSRect.Y = bracket(0.0f, mZSRect.Y, viewInfo.mViewRect.X + viewInfo.mViewRect.H - 16.0f);
    mZDist = mScreenPosition.z;
}
#endif
