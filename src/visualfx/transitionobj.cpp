#include "common.h"
#include "minmax.h"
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
#include "bx/bxutil.h"
#include "bx/memory.h"
#include "object/flagnode.h"
#include "visualfx/ps2lensfx.h"
#include "visualfx/visualeffectsman.h"

//100%
INCLUDE_ASM("visualfx/transitionobj", FigureOutTransitionUVs);
#ifdef SKIP_ASM
/**
 * Reads the screen rectangle from the graphics manager and stores the transition texture coordinates derived from it.
 *
 * Calls cGraphicsMan_TheGraphicsMan's virtual slot 42, which returns a float array r, and sets gVStart = r[1],
 * gVEnd = r[1] + r[2] and gVHeight = r[2]. cFade_TObj::Draw, cWipe_TObj::Draw and cCircle_TObj::Draw use these as
 * the texture rectangle; cTransitionMan::render calls it before drawing.
 */
extern "C" void FigureOutTransitionUVs(void)
{
    cPS2GraphicsMan* obj = cGraphicsMan_TheGraphicsMan;
    float* screenRect = (float*)obj->GetTVDisplayFormat();
    float top = screenRect[1];
    float w = screenRect[2];
    gVStart = top;
    float bottom = w + top;
    gVEnd = bottom;
    gVHeight = bottom - top;
}
#endif

//100%
INCLUDE_ASM("visualfx/transitionobj", func_002EB938);
#ifdef SKIP_ASM
/**
 * Draws a flat rectangle on the screen as a strip of two triangles.
 *
 * @param pos  its place on the screen
 * @param uv  the part of the current texture on it
 * @param colour  its colour; under a texture 128 is full brightness, without one 255
 * @param z  its depth
 */
void drawRect(const tRect& pos, const tRect& uv, const tARGB& colour, float z)
{
    tBxVertex v[4];
    if (cGraphicsMan_TheGraphicsMan->m_pCurrentDrawState->m_textureState.m_texid[0] != sTextureState::kNoTexture) {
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
/**
 * Draws the fade transition: a full-screen (640x480) rectangle in the fade colour with its alpha scaled by @p amount.
 *
 * The texture rectangle is the screen's UV rectangle (gUStart, gVStart, gUWidth, gVHeight); drawn with
 * drawRect.
 *
 * @param amount  how far the fade has covered the screen, 0..1 (On Tour d)
 */
void cFade_TObj::Draw(float amount)
{
    tARGB color = mColour;
    color.A = mColour.A * amount;
    tRect pos;
    pos.X = 0.0f;
    pos.Y = 0.0f;
    pos.W = 640.0f;
    pos.H = 480.0f;
    tRect rect;
    rect.X = gUStart;
    rect.Y = gVStart;
    rect.W = gUWidth;
    rect.H = gVHeight;
    drawRect(pos, rect, color, pos.X);
}
#endif

//100%
INCLUDE_ASM("visualfx/transitionobj", __10cWipe_TObjG5tARGBii);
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
cWipe_TObj::cWipe_TObj(tARGB colour, int horizontalDir, int verticalDir)
    : mColour(colour), mHDir(horizontalDir), mVDir(verticalDir)
{
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("visualfx/transitionobj", Draw__10cWipe_TObjf);
#ifdef SKIP_ASM
/**
 * Draws the wipe transition: a full-screen rectangle in the wipe colour slid in from the side by @p amount.
 *
 * The rectangle is offset by (1 - @p amount) of the screen in the horizontal (+0x14) and vertical (+0x18) directions and
 * cropped to the screen, with its texture rectangle cropped to match; drawn with drawRect.
 *
 * @param amount  how far the wipe has covered the screen, 0..1 (On Tour d)
 */
void cWipe_TObj::Draw(float amount)
{
    float k = 1.0f - amount;
    float dx = (float)mHDir * k * 640.0f;
    float dy = (float)mVDir * k * -480.0f;
    float w = 640.0f;
    float uStart, uEnd;
    if (dx < 0.0f) {
        w = dx + w;
        uStart = gUStart + gUWidth * 0.0015625f * dx;
        uEnd = gUEnd;
        dx = 0.0f;
    } else {
        w = w - dx;
        uStart = gUStart;
        uEnd = uStart + gUWidth * 0.0015625f * w;
    }
    float height;
    float vStart, vEnd;
    if (dy < 0.0f) {
        height = dy + 480.0f;
        vStart = gVStart + gVHeight * (1.0f / 480.0f) * dy;
        vEnd = gVEnd;
        dy = 0.0f;
    } else {
        height = 480.0f - dy;
        vStart = gVStart;
        vEnd = vStart + gVHeight * (1.0f / 480.0f) * height;
    }
    float uw = uEnd - uStart;
    float vh = vEnd - vStart;
    tRect pos;
    pos.X = dx;
    pos.Y = dy;
    pos.W = w;
    pos.H = height;
    tRect rect;
    rect.X = uStart;
    rect.Y = vStart;
    rect.W = uw;
    rect.H = vh;
    drawRect(pos, rect, mColour, 0.0f);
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
/**
 * Constructs a circle transition object with a colour and a random circle centre.
 *
 * Runs the cTransitionObj base constructor (g++ then installs cCircle_TObj_vtbl), stores the colour and picks the
 * centre with BXrand: x = (rand % 1000) * 0.64 and y = (rand % 1000) * 0.48, so within the 640x480 screen.
 * cSSXScriptEngine::MakeTransitionObject builds it.
 *
 * @param screenColour  the colour (alpha first)
 */
cCircle_TObj::cCircle_TObj(tARGB screenColour) : mScreenColour(screenColour)
{
    unsigned int randX = BXrand() % 1000;
    float* outX = &mOriginX;
    *outX = (float)randX * 0.64000005f;
    unsigned int randY = BXrand() % 1000;
    float* outY = &mOriginY;
    *outY = (float)randY * 0.48000002f;
}
#endif

//100%
INCLUDE_ASM("visualfx/transitionobj", InitVertex);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
struct sBTVtx_BF48 {
    float x, y, z;
    int pad;
    int r, g, b, a;
    t4Vector st;
};

/**
 * Fills a screen-space vertex for the transition effects from a 2D position and a colour.
 *
 * Colour channels come from @p colour as (a, r, g, b) floats, scaled by 128 when the current draw state has a texture
 * (its +0x10 is not sTextureState::kNoTexture) and by 255 otherwise (alpha always by 128). z is 1, the texture
 * coordinates are (x, y, 0, 1) and the position maps @p x over 640 and @p y over 480 into the screen rectangle at
 * gUStart..gVHeight.
 *
 * @param vertex  the vertex to fill (On Tour v)
 * @param colour  the colour, as a, r, g, b floats (On Tour colour)
 * @param x  horizontal position on a 640-wide screen
 * @param y  vertical position on a 480-high screen
 */
extern "C" void InitVertex(sBTVtx_BF48* vertex, float* colour, float x, float y)
{
    if (cGraphicsMan_TheGraphicsMan->m_pCurrentDrawState->m_textureState.m_texid[0] != sTextureState::kNoTexture) {
        vertex->r = (int)(colour[1] * 128.0f);
        vertex->g = (int)(colour[2] * 128.0f);
        vertex->b = (int)(colour[3] * 128.0f);
        vertex->a = (int)(colour[0] * 128.0f);
    } else {
        vertex->r = (int)(colour[1] * 255.0f);
        vertex->g = (int)(colour[2] * 255.0f);
        vertex->b = (int)(colour[3] * 255.0f);
        vertex->a = (int)(colour[0] * 128.0f);
    }
    vertex->z = 1.0f;
    t4Vector texCoord;
    texCoord.w = 1.0f;
    texCoord.x = x;
    texCoord.y = y;
    texCoord.z = 0.0f;
    vertex->st = texCoord;
    vertex->x = gUStart + gUWidth * 0.0015625f * x;
    vertex->y = gVStart + gVHeight * (1.0f / 480.0f) * y;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("visualfx/transitionobj", Draw__12cCircle_TObjf);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).






// InitVertex = On Tour InitVertex(tBxVertex&, float x, float y, const tARGB&); float view of its vertex, same
// parameter order as its definition in this unit (EABI gives the same registers for any interleaving).
extern "C" void InitVertex_C060(float* out, float* col, float x, float y) __asm__("InitVertex");



static inline float clampBT(float v, float lo, float hi)
{
    float r;
    if (lo <= v)
        r = MinOf(v, hi);
    else
        r = lo;
    return r;
}

// Points of a half circle of radius r around x = cx, one every `step` radians: ys gets the sine part, xs the
// x position clamped to the screen. cSinCosTable_gSinCosTable is a 512-entry sine table (index = angle * 256/pi, +0x80 = cosine).
static inline void BuildArc_C060(float* ys, float* xs, const float& cx, float r, float step)
{
    float ang = 0.0f;
    for (int i = 0; i < 40; i++, ang += step) {
        int idx = (int)(ang * 81.48733f) & 0x1FF;
        ys[i] = r * cSinCosTable_gSinCosTable[idx];
        float x = cx + r * cSinCosTable_gSinCosTable[idx + 0x80];
        xs[i] = clampBT(x, 0.0f, 640.0f);
    }
}

/**
 * Draws the circle (iris) transition: the screen outside a circle around the origin is covered in the colour.
 *
 * The circle's radius is (1 - @p amount) * 800 around (+0x14, +0x18). Draws the rectangles left and right of it, then
 * the parts above and below the circle as two 80-vertex strips over 40 columns (BuildArc_C060, step pi / 39; y
 * clamped to 0..480) through GrMan slot 71.
 *
 * @param amount  how far the circle has closed, 0..1 (On Tour delta)
 */
void cCircle_TObj::Draw(float amount)
{
    float radius = (1.0f - amount) * 800.0f;
    float x1 = mOriginX + radius;
    float x0 = mOriginX - radius;
    tRect pos;
    tRect rect;
    pos.X = 0.0f;
    pos.Y = 0.0f;
    pos.W = x0;
    pos.H = 480.0f;
    rect.W = gUStart + gUWidth * 0.0015625f * x0;
    rect.X = gUStart;
    rect.Y = gVStart;
    rect.H = gVHeight;
    drawRect(pos, rect, mScreenColour, 0.0f);
    float w = 640.0f - x1;
    pos.X = x1;
    pos.Y = 0.0f;
    pos.W = w;
    pos.H = 480.0f;
    rect.X = gUStart + gUWidth * 0.0015625f * x1;
    rect.Y = gVStart;
    rect.W = gUStart + gUWidth * w * 0.0015625f;
    rect.H = gVHeight;
    drawRect(pos, rect, mScreenColour, 0.0f);

    float ys[40];
    float xs[40];
    BuildArc_C060(ys, xs, mOriginX, radius, 0.08055366f); // pi / 39

    tBxVertex top[80];
    tBxVertex bot[80];
    for (int i = 0; i < 40; i++) {
        tBxVertex* topVert = top + i * 2;
        InitVertex_C060(((float*)&topVert->u), (float*)(&mScreenColour), xs[i], 0.0f);
        tBxVertex* topArcVert = top + i * 2 + 1;
        float y0 = clampBT(mOriginY - ys[i], 0.0f, 480.0f);
        InitVertex_C060(((float*)&topArcVert->u), (float*)(&mScreenColour), xs[i], y0);
        float y1 = clampBT(mOriginY + ys[i], 0.0f, 480.0f);
        tBxVertex* botArcVert = bot + i * 2;
        InitVertex_C060(((float*)&botArcVert->u), (float*)(&mScreenColour), xs[i], y1);
        tBxVertex* botBaseVert = bot + i * 2 + 1;
        InitVertex_C060(((float*)&botBaseVert->u), (float*)(&mScreenColour), xs[i], 480.0f);
    }

    cPS2GraphicsMan* obj = cGraphicsMan_TheGraphicsMan;
    obj->RenderTriStrip(80, top, 0);
    obj = (cPS2GraphicsMan*)cGraphicsMan_TheGraphicsMan;
    obj->RenderTriStrip(80, bot, 0);
}
#endif
