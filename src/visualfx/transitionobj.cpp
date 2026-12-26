#include "common.h"
#include "animation/rideranimbase.h"
#include "bx/bxutil.h"
#include "bx/math3d.h"
#include "object/flagnode.h"
#include "render/2drender.h"
#include "render/ps2graphicsman.h"
#include "visualfx/ps2lensfx.h"
#include "visualfx/transitionobj.h"

// The transitions are drawn on a screen of 640 by 480, with the picture's part of the screen's texture on them.
//100%
INCLUDE_ASM("visualfx/transitionobj", FigureOutTransitionUVs__Fv);
#ifdef SKIP_ASM
void FigureOutTransitionUVs()
{
    const tTVDisplayFormat* format = cGraphicsMan_TheGraphicsMan->GetTVDisplayFormat();
    gVStart = format->mfTVYOffset;
    gVEnd = format->mfTVYScale + gVStart;
    gVHeight = gVEnd - gVStart;
}
#endif

//100%
INCLUDE_ASM("visualfx/transitionobj", drawRect__FRC5tRectT0RC5tARGBf);
#ifdef SKIP_ASM
void drawRect(const tRect& pos, const tRect& uv, const tARGB& colour, float z)
{
    tBxVertex v[4];
    // With a texture the GS takes 128 as a colour's full strength.
    if (cGraphicsMan_TheGraphicsMan->m_pCurrentDrawState->texId(0) != sTextureState::kNoTexture) {
        v[0].r = (int)(colour.R * 128.0f);
        v[0].g = (int)(colour.G * 128.0f);
        v[0].b = (int)(colour.B * 128.0f);
        v[0].a = (int)(colour.A * 128.0f);
    } else {
        v[0].r = (int)(colour.R * 255.0f);
        v[0].g = (int)(colour.G * 255.0f);
        v[0].b = (int)(colour.B * 255.0f);
        v[0].a = (int)(colour.A * 128.0f);
    }
    v[0].one = 1.0f;
    v[1] = v[2] = v[3] = v[0];
    v[0].p = t4Vector(pos.X, pos.Y, z, 1.0f);
    v[1].p = t4Vector(pos.X + pos.W, pos.Y, z, 1.0f);
    v[2].p = t4Vector(pos.X, pos.Y + pos.H, z, 1.0f);
    v[3].p = t4Vector(pos.X + pos.W, pos.Y + pos.H, z, 1.0f);
    v[0].u = uv.X;
    v[0].v = uv.Y;
    v[1].u = uv.X + uv.W;
    v[1].v = uv.Y;
    v[2].u = uv.X;
    v[2].v = uv.Y + uv.H;
    v[3].u = uv.X + uv.W;
    v[3].v = uv.Y + uv.H;
    cGraphicsMan_TheGraphicsMan->RenderTriStrip(4, v, 0);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("visualfx/transitionobj", Draw__10cFade_TObjf);
#ifdef SKIP_ASM
void cFade_TObj::Draw(float amount)
{
    tARGB colour = mColour;
    colour.A = mColour.A * amount;
    tRect pos(0.0f, 0.0f, 640.0f, 480.0f);
    tRect uv(gUStart, gVStart, gUWidth, gVHeight);
    drawRect(pos, uv, colour, 0.0f);
}
#endif

//100%
INCLUDE_ASM("visualfx/transitionobj", __10cWipe_TObjG5tARGB21eTransitionHorizontal19eTransitionVertical);
#ifdef SKIP_ASM
/**
 * Constructs a wipe transition object with a colour and a horizontal and vertical direction.
 *
 * Runs the cTransitionObj base constructor (g++ then installs cWipe_TObj_vtbl) and stores the colour and the
 * directions, which Draw uses to slide the rectangle in. cSSXScriptEngine::MakeTransitionObject builds it with
 * (-1, 0), (1, 0), (0, -1) or (0, 1).
 *
 * @param colour  the colour (alpha first)
 * @param horizontalDir  horizontal direction: -1, 0 or 1
 * @param verticalDir  vertical direction: -1, 0 or 1
 */
cWipe_TObj::cWipe_TObj(tARGB colour, eTransitionHorizontal horizontalDir, eTransitionVertical verticalDir)
    : mColour(colour), mHDir(horizontalDir), mVDir(verticalDir)
{
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("visualfx/transitionobj", Draw__10cWipe_TObjf);
#ifdef SKIP_ASM
// The rectangle comes in from the side it wipes from; the part of it that is on the screen is drawn.
void cWipe_TObj::Draw(float amount)
{
    float left = 1.0f - amount;
    float x = (float)mHDir * left * 640.0f;
    float y = (float)mVDir * left * -480.0f;
    float w = 640.0f;
    float uStart, uEnd;
    if (x < 0.0f) {
        w = x + w;
        uStart = gUStart + gUWidth * (1.0f / 640.0f) * x;
        uEnd = gUEnd;
        x = 0.0f;
    } else {
        w = w - x;
        uStart = gUStart;
        uEnd = uStart + gUWidth * (1.0f / 640.0f) * w;
    }
    float h;
    float vStart, vEnd;
    if (y < 0.0f) {
        h = y + 480.0f;
        vStart = gVStart + gVHeight * (1.0f / 480.0f) * y;
        vEnd = gVEnd;
        y = 0.0f;
    } else {
        h = 480.0f - y;
        vStart = gVStart;
        vEnd = vStart + gVHeight * (1.0f / 480.0f) * h;
    }
    tRect pos(x, y, w, h);
    tRect uv(uStart, vStart, uEnd - uStart, vEnd - vStart);
    drawRect(pos, uv, mColour, 0.0f);
}
#endif

//100%
INCLUDE_ASM("visualfx/transitionobj", __12cCircle_TObjG5tARGBff);
#ifdef SKIP_ASM
/**
 * Constructs a circle transition object with a colour and an explicit circle centre.
 *
 * Runs the cTransitionObj base constructor (g++ then installs cCircle_TObj_vtbl) and stores the colour and the
 * centre that Draw closes the circle around. Nothing in the retail code references it; cCircle_TObj::cCircle_TObj is
 * the variant with a random centre.
 *
 * @param screenColour  the colour (alpha first)
 * @param originX  centre x in screen units (0..640)
 * @param originY  centre y in screen units (0..480)
 */
cCircle_TObj::cCircle_TObj(tARGB screenColour, float originX, float originY)
    : mScreenColour(screenColour), mOriginX(originX), mOriginY(originY)
{
}
#endif

//100%
INCLUDE_ASM("visualfx/transitionobj", __12cCircle_TObjG5tARGB);
#ifdef SKIP_ASM
cCircle_TObj::cCircle_TObj(tARGB screenColour) : mScreenColour(screenColour)
{
    mOriginX = (float)(BXrand() % 1000) * (640.0f * 0.001f);
    mOriginY = (float)(BXrand() % 1000) * (480.0f * 0.001f);
}
#endif

//100%
INCLUDE_ASM("visualfx/transitionobj", InitVertex__FR9tBxVertexffRC5tARGB);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
void InitVertex(tBxVertex& vertex, float x, float y, const tARGB& colour)
{
    if (cGraphicsMan_TheGraphicsMan->m_pCurrentDrawState->texId(0) != sTextureState::kNoTexture) {
        vertex.r = (int)(colour.R * 128.0f);
        vertex.g = (int)(colour.G * 128.0f);
        vertex.b = (int)(colour.B * 128.0f);
        vertex.a = (int)(colour.A * 128.0f);
    } else {
        vertex.r = (int)(colour.R * 255.0f);
        vertex.g = (int)(colour.G * 255.0f);
        vertex.b = (int)(colour.B * 255.0f);
        vertex.a = (int)(colour.A * 128.0f);
    }
    vertex.one = 1.0f;
    vertex.p = t4Vector(x, y, 0.0f, 1.0f);
    vertex.u = gUStart + gUWidth * (1.0f / 640.0f) * x;
    vertex.v = gVStart + gVHeight * (1.0f / 480.0f) * y;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("visualfx/transitionobj", Draw__12cCircle_TObjf);
#ifdef SKIP_ASM
// Half a circle, in steps of @p angleStep: how far each point is above or below the centre, and its place across the
// screen.
static inline void calcArc(float* heights, float* xs, const float& originX, float radius, float angleStep)
{
    float angle = 0.0f;
    for (int i = 0; i < cCircle_TObj::kNumArcPoints; i++, angle += angleStep) {
        int entry = (int)(angle * 81.48733f) & 0x1FF;       // 512 entries to the turn, the cosine a quarter further on
        heights[i] = radius * cSinCosTable_gSinCosTable[entry];
        float x = originX + radius * cSinCosTable_gSinCosTable[entry + 0x80];
        xs[i] = bracket(0.0f, x, 640.0f);
    }
}

// From peak3project's fork (github.com/peak3project/ssx3).
// The screen but for a circle that closes: a rectangle on each side of it, and a strip above and below.
void cCircle_TObj::Draw(float amount)
{
    float radius = (1.0f - amount) * 800.0f;
    float right = mOriginX + radius;
    float left = mOriginX - radius;
    tRect pos;
    tRect uv;
    pos.X = 0.0f;
    pos.Y = 0.0f;
    pos.W = left;
    pos.H = 480.0f;
    uv.W = gUStart + gUWidth * (1.0f / 640.0f) * left;
    uv.X = gUStart;
    uv.Y = gVStart;
    uv.H = gVHeight;
    drawRect(pos, uv, mScreenColour, 0.0f);
    float w = 640.0f - right;
    pos.X = right;
    pos.Y = 0.0f;
    pos.W = w;
    pos.H = 480.0f;
    uv.X = gUStart + gUWidth * (1.0f / 640.0f) * right;
    uv.Y = gVStart;
    uv.W = gUStart + gUWidth * w * (1.0f / 640.0f);
    uv.H = gVHeight;
    drawRect(pos, uv, mScreenColour, 0.0f);

    float heights[kNumArcPoints];
    float xs[kNumArcPoints];
    calcArc(heights, xs, mOriginX, radius, 3.1415927f / (kNumArcPoints - 1));

    tBxVertex above[2 * kNumArcPoints];
    tBxVertex below[2 * kNumArcPoints];
    for (int i = 0; i < kNumArcPoints; i++) {
        InitVertex(above[i * 2], xs[i], 0.0f, mScreenColour);
        InitVertex(above[i * 2 + 1], xs[i], bracket(0.0f, mOriginY - heights[i], 480.0f), mScreenColour);
        InitVertex(below[i * 2], xs[i], bracket(0.0f, mOriginY + heights[i], 480.0f), mScreenColour);
        InitVertex(below[i * 2 + 1], xs[i], 480.0f, mScreenColour);
    }
    cGraphicsMan_TheGraphicsMan->RenderTriStrip(2 * kNumArcPoints, above, 0);
    cGraphicsMan_TheGraphicsMan->RenderTriStrip(2 * kNumArcPoints, below, 0);
}
#endif
