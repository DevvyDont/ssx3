#include "common.h"
#include "eefpu.h"
#include "vu0.h"
#include "vu0prog.h"
#include "bx/math3d.h"
#include "render/2drender.h"
#include "render/ps2lightman.h"
#include "render/font.h"
#include "render/ps2graphicsman.h"
#include "visualfx/visualeffectsman.h"
#include "bx/memory.h"

//100%
INCLUDE_ASM("render/2drender", transformPoint2D);
#ifdef SKIP_ASM
// PORT: PS2-only vector layout (16-byte aligned quads, copied with lq/sq).
// A t4Vector with EA's constructors (ours has none); the quad helpers below build the corners with it.
struct t4VectorXYZW : t4Vector {
    t4VectorXYZW() {}
    t4VectorXYZW(float ax, float ay, float az, float aw) { x = ax; y = ay; z = az; w = aw; }
};

/**
 * Transforms a 2D point by a 3x3 matrix and returns it as a 4-vector with z = 0 and w = 1.
 *
 * x' = m[0] x + m[3] y + m[6]; y' = m[1] x + m[4] y + m[7] (rows at +0, +0xC, +0x18). Callers: the matrix variants
 * c2DRender_drawRect1, c2DRender_drawRotRect1, c2DRender_drawRect3, c2DRender_drawRotRect3.
 *
 * @param point  the point {x, y}
 * @param mat  the 3x3 matrix (nine floats)
 * @return {x', y', 0, 1}, through the hidden result pointer
 */
extern "C" t4VectorXYZW transformPoint2D(float* point, float* mat)
{
    t4VectorXYZW result;
    float x = point[0];
    float y = point[1];
    result.z = 0.0f;
    result.w = 1.0f;
    result.x = mat[0] * x + mat[3] * y + mat[6];
    result.y = mat[1] * x + mat[4] * y + mat[7];
    return result;
}
#endif
//100%
INCLUDE_ASM("render/2drender", c2DRender_drawRect);
#ifdef SKIP_ASM
/**
 * Fills the four vertex positions of a quad from @p rect {x, y, w, h} and draws it.
 *
 * Corners in strip order: top-left, top-right, bottom-left, bottom-right, at z 0, w 1; the caller sets colours and UVs.
 * @p self is unused. Callers: cTextureElement_render and cTextureElement_render2.
 *
 * Submits the four vertices as a triangle strip through vtable slot 71 (cPS2GraphicsMan_RenderTriStrip).
 *
 * @param verts  the four vertices
 * @param rect  the rectangle {x, y, w, h}
 */
void c2DRender::drawRect(tBxVertex* verts, float* rect)
{
    verts[0].p = t4VectorXYZW(rect[0], rect[1], 0.0f, 1.0f);
    verts[1].p = t4VectorXYZW(rect[0] + rect[2], rect[1], 0.0f, 1.0f);
    verts[2].p = t4VectorXYZW(rect[0], rect[1] + rect[3], 0.0f, 1.0f);
    verts[3].p = t4VectorXYZW(rect[0] + rect[2], rect[1] + rect[3], 0.0f, 1.0f);
    cPS2GraphicsMan* ps2GraphicsMan = cGraphicsMan_TheGraphicsMan;
    ps2GraphicsMan->RenderTriStrip(4, verts, 0);
}
#endif
//100%
INCLUDE_ASM("render/2drender", c2DRender_drawRotRect);
#ifdef SKIP_ASM
// PORT: PS2-only vector layout (16-byte aligned quads, copied with lq/sq).

/**
 * Fills the four vertex positions of a quad from @p rect with the corners turned a quarter turn, and draws it.
 *
 * Vertex 0 gets the bottom-left corner, 1 the top-left, 2 the bottom-right and 3 the top-right, so colours and UVs the
 * caller set per vertex appear rotated by 90 degrees. Callers: cTextureElement_render and cTextureElement_render2.
 *
 * Submits the four vertices as a triangle strip through vtable slot 71 (cPS2GraphicsMan_RenderTriStrip).
 *
 * @param verts  the four vertices
 * @param rect  the rectangle {x, y, w, h}
 */
void c2DRender::drawRotRect(tBxVertex* verts, float* rect)
{
    verts[1].p = t4VectorXYZW(rect[0], rect[1], 0.0f, 1.0f);
    verts[3].p = t4VectorXYZW(rect[0] + rect[2], rect[1], 0.0f, 1.0f);
    verts[0].p = t4VectorXYZW(rect[0], rect[1] + rect[3], 0.0f, 1.0f);
    verts[2].p = t4VectorXYZW(rect[0] + rect[2], rect[1] + rect[3], 0.0f, 1.0f);
    cPS2GraphicsMan* ps2GraphicsMan = cGraphicsMan_TheGraphicsMan;
    ps2GraphicsMan->RenderTriStrip(4, verts, 0);
}
#endif
//100%
INCLUDE_ASM("render/2drender", c2DRender_drawRect1);
#ifdef SKIP_ASM
// PORT: PS2-only vector layout (16-byte aligned quads, copied with lq/sq).

extern "C" t4VectorXYZW transformPoint2D(float* p, float* m);

/**
 * Fills the four vertex positions of a quad from @p rect, transforms them by @p mat, and draws it.
 *
 * Same corner order as c2DRender_drawRect; each corner goes through transformPoint2D. Caller: cTextureElement_renderRot.
 *
 * Submits the four vertices as a triangle strip through vtable slot 71 (cPS2GraphicsMan_RenderTriStrip).
 *
 * @param verts  the four vertices
 * @param rect  the rectangle {x, y, w, h}
 * @param mat  the 3x3 transform
 */
void c2DRender::drawRect1(tBxVertex* verts, float* rect, float* mat)
{
    t4Vector* corner0 = &verts[0].p;
    t4Vector* corner1 = &verts[1].p;
    t4Vector* corner2 = &verts[2].p;
    t4Vector* corner3 = &verts[3].p;
    *corner0 = t4VectorXYZW(rect[0], rect[1], 0.0f, 1.0f);
    *corner1 = t4VectorXYZW(rect[0] + rect[2], rect[1], 0.0f, 1.0f);
    *corner2 = t4VectorXYZW(rect[0], rect[1] + rect[3], 0.0f, 1.0f);
    *corner3 = t4VectorXYZW(rect[0] + rect[2], rect[1] + rect[3], 0.0f, 1.0f);
    *corner0 = transformPoint2D(&corner0->x, mat);
    *corner1 = transformPoint2D(&corner1->x, mat);
    *corner2 = transformPoint2D(&corner2->x, mat);
    *corner3 = transformPoint2D(&corner3->x, mat);
    cPS2GraphicsMan* ps2GraphicsMan = cGraphicsMan_TheGraphicsMan;
    ps2GraphicsMan->RenderTriStrip(4, verts, 0);
}
#endif
//100%
INCLUDE_ASM("render/2drender", c2DRender_drawRotRect1);
#ifdef SKIP_ASM
// PORT: PS2-only vector layout (16-byte aligned quads, copied with lq/sq).


/**
 * Fills the four vertex positions of a quad from @p rect with the corners turned a quarter turn, transforms them by @p
 * mat, and draws it.
 *
 * Same corner order as c2DRender_drawRotRect; each corner goes through transformPoint2D. Caller: cTextureElement_renderRot.
 *
 * Submits the four vertices as a triangle strip through vtable slot 71 (cPS2GraphicsMan_RenderTriStrip).
 *
 * @param verts  the four vertices
 * @param rect  the rectangle {x, y, w, h}
 * @param mat  the 3x3 transform
 */
void c2DRender::drawRotRect1(tBxVertex* verts, float* rect, float* mat)
{
    t4Vector* corner0 = &verts[0].p;
    t4Vector* corner1 = &verts[1].p;
    t4Vector* corner2 = &verts[2].p;
    t4Vector* corner3 = &verts[3].p;
    *corner1 = t4VectorXYZW(rect[0], rect[1], 0.0f, 1.0f);
    *corner3 = t4VectorXYZW(rect[0] + rect[2], rect[1], 0.0f, 1.0f);
    *corner0 = t4VectorXYZW(rect[0], rect[1] + rect[3], 0.0f, 1.0f);
    *corner2 = t4VectorXYZW(rect[0] + rect[2], rect[1] + rect[3], 0.0f, 1.0f);
    *corner0 = transformPoint2D(&corner0->x, mat);
    *corner1 = transformPoint2D(&corner1->x, mat);
    *corner2 = transformPoint2D(&corner2->x, mat);
    *corner3 = transformPoint2D(&corner3->x, mat);
    cPS2GraphicsMan* ps2GraphicsMan = cGraphicsMan_TheGraphicsMan;
    ps2GraphicsMan->RenderTriStrip(4, verts, 0);
}
#endif
//100%
INCLUDE_ASM("render/2drender", c2DRender_drawRect2);
#ifdef SKIP_ASM
// PORT: PS2-only vector layout (16-byte aligned quads, copied with lq/sq).

/**
 * Fills the four vertex positions from @p rect and their UVs from @p uv, and draws the quad.
 *
 * Corners top-left, top-right, bottom-left, bottom-right, with the matching corners of the UV rectangle. Caller:
 * cTextureElement_renderTiled.
 *
 * Submits the four vertices as a triangle strip through vtable slot 71 (cPS2GraphicsMan_RenderTriStrip).
 *
 * @param vtx  the four vertices
 * @param rect  the rectangle {x, y, w, h}
 * @param uv  the UV rectangle {u, v, w, h}
 */
void c2DRender::drawRect2(tBxVertex* vtx, float* rect, float* uv)
{
    vtx[0].p = t4VectorXYZW(rect[0], rect[1], 0.0f, 1.0f);
    vtx[0].u = uv[0];
    vtx[0].v = uv[1];
    vtx[1].p = t4VectorXYZW(rect[0] + rect[2], rect[1], 0.0f, 1.0f);
    vtx[1].u = uv[0] + uv[2];
    vtx[1].v = uv[1];
    vtx[2].p = t4VectorXYZW(rect[0], rect[1] + rect[3], 0.0f, 1.0f);
    vtx[2].u = uv[0];
    vtx[2].v = uv[1] + uv[3];
    vtx[3].p = t4VectorXYZW(rect[0] + rect[2], rect[1] + rect[3], 0.0f, 1.0f);
    vtx[3].u = uv[0] + uv[2];
    vtx[3].v = uv[1] + uv[3];
    cPS2GraphicsMan* ps2GraphicsMan = cGraphicsMan_TheGraphicsMan;
    ps2GraphicsMan->RenderTriStrip(4, vtx, 0);
}
#endif
//100%
INCLUDE_ASM("render/2drender", c2DRender_drawRotRect2);
#ifdef SKIP_ASM
// PORT: PS2-only vector layout (16-byte aligned quads, copied with lq/sq).

/**
 * Fills the four vertex positions from @p rect and their UVs from @p uv turned a quarter turn, and draws the quad.
 *
 * Positions as in c2DRender_drawRect2; the UVs go top-left (u + w, v), top-right (u + w, v + h), bottom-left (u, v),
 * bottom-right (u, v + h), so the texture appears rotated by 90 degrees. Caller: cTextureElement_renderTiled.
 *
 * Submits the four vertices as a triangle strip through vtable slot 71 (cPS2GraphicsMan_RenderTriStrip).
 *
 * @param vtx  the four vertices
 * @param rect  the rectangle {x, y, w, h}
 * @param uv  the UV rectangle {u, v, w, h}
 */
void c2DRender::drawRotRect2(tBxVertex* vtx, float* rect, float* uv)
{
    vtx[0].p = t4VectorXYZW(rect[0], rect[1], 0.0f, 1.0f);
    vtx[0].u = uv[0] + uv[2];
    vtx[0].v = uv[1];
    vtx[1].p = t4VectorXYZW(rect[0] + rect[2], rect[1], 0.0f, 1.0f);
    vtx[1].u = uv[0] + uv[2];
    vtx[1].v = uv[1] + uv[3];
    vtx[2].p = t4VectorXYZW(rect[0], rect[1] + rect[3], 0.0f, 1.0f);
    vtx[2].u = uv[0];
    vtx[2].v = uv[1];
    vtx[3].p = t4VectorXYZW(rect[0] + rect[2], rect[1] + rect[3], 0.0f, 1.0f);
    vtx[3].u = uv[0];
    vtx[3].v = uv[1] + uv[3];
    cPS2GraphicsMan* ps2GraphicsMan = cGraphicsMan_TheGraphicsMan;
    ps2GraphicsMan->RenderTriStrip(4, vtx, 0);
}
#endif
//100%
INCLUDE_ASM("render/2drender", c2DRender_drawRect3);
#ifdef SKIP_ASM
/**
 * Fills the four vertex positions from @p rect and their UVs from @p uv, transforms the positions by @p mat, and draws
 * the quad.
 *
 * Layout as in c2DRender_drawRect2; each position goes through transformPoint2D. Caller: cTextureElement_renderRotTiled.
 *
 * Submits the four vertices as a triangle strip through vtable slot 71 (cPS2GraphicsMan_RenderTriStrip).
 *
 * @param vtx  the four vertices
 * @param rect  the rectangle {x, y, w, h}
 * @param uv  the UV rectangle {u, v, w, h}
 * @param mat  the 3x3 transform
 */
void c2DRender::drawRect3(tBxVertex* vtx, float* rect, float* uv, float* mat)
{
    t4Vector* corner0 = &vtx[0].p;
    t4Vector* corner1 = &vtx[1].p;
    t4Vector* corner2 = &vtx[2].p;
    t4Vector* corner3 = &vtx[3].p;
    *corner0 = t4VectorXYZW(rect[0], rect[1], 0.0f, 1.0f);
    vtx[0].u = uv[0];
    vtx[0].v = uv[1];
    *corner1 = t4VectorXYZW(rect[0] + rect[2], rect[1], 0.0f, 1.0f);
    vtx[1].u = uv[0] + uv[2];
    vtx[1].v = uv[1];
    *corner2 = t4VectorXYZW(rect[0], rect[1] + rect[3], 0.0f, 1.0f);
    vtx[2].u = uv[0];
    vtx[2].v = uv[1] + uv[3];
    *corner3 = t4VectorXYZW(rect[0] + rect[2], rect[1] + rect[3], 0.0f, 1.0f);
    vtx[3].u = uv[0] + uv[2];
    vtx[3].v = uv[1] + uv[3];
    *corner0 = transformPoint2D(&corner0->x, mat);
    *corner1 = transformPoint2D(&corner1->x, mat);
    *corner2 = transformPoint2D(&corner2->x, mat);
    *corner3 = transformPoint2D(&corner3->x, mat);
    cPS2GraphicsMan* ps2GraphicsMan = cGraphicsMan_TheGraphicsMan;
    ps2GraphicsMan->RenderTriStrip(4, vtx, 0);
}
#endif
//100%
INCLUDE_ASM("render/2drender", c2DRender_drawRotRect3);
#ifdef SKIP_ASM
/**
 * Fills the four vertex positions from @p rect and their UVs from @p uv turned a quarter turn, transforms the positions
 * by @p mat, and draws the quad.
 *
 * Layout as in c2DRender_drawRotRect2; each position goes through transformPoint2D. Caller: cTextureElement_renderRotTiled.
 *
 * Submits the four vertices as a triangle strip through vtable slot 71 (cPS2GraphicsMan_RenderTriStrip).
 *
 * @param vtx  the four vertices
 * @param rect  the rectangle {x, y, w, h}
 * @param uv  the UV rectangle {u, v, w, h}
 * @param mat  the 3x3 transform
 */
void c2DRender::drawRotRect3(tBxVertex* vtx, float* rect, float* uv, float* mat)
{
    t4Vector* corner0 = &vtx[0].p;
    t4Vector* corner1 = &vtx[1].p;
    t4Vector* corner2 = &vtx[2].p;
    t4Vector* corner3 = &vtx[3].p;
    *corner0 = t4VectorXYZW(rect[0], rect[1], 0.0f, 1.0f);
    vtx[0].u = uv[0] + uv[2];
    vtx[0].v = uv[1];
    *corner1 = t4VectorXYZW(rect[0] + rect[2], rect[1], 0.0f, 1.0f);
    vtx[1].u = uv[0] + uv[2];
    vtx[1].v = uv[1] + uv[3];
    *corner2 = t4VectorXYZW(rect[0], rect[1] + rect[3], 0.0f, 1.0f);
    vtx[2].u = uv[0];
    vtx[2].v = uv[1];
    *corner3 = t4VectorXYZW(rect[0] + rect[2], rect[1] + rect[3], 0.0f, 1.0f);
    vtx[3].u = uv[0];
    vtx[3].v = uv[1] + uv[3];
    *corner0 = transformPoint2D(&corner0->x, mat);
    *corner1 = transformPoint2D(&corner1->x, mat);
    *corner2 = transformPoint2D(&corner2->x, mat);
    *corner3 = transformPoint2D(&corner3->x, mat);
    cPS2GraphicsMan* ps2GraphicsMan = cGraphicsMan_TheGraphicsMan;
    ps2GraphicsMan->RenderTriStrip(4, vtx, 0);
}
#endif

//100%
INCLUDE_ASM("render/2drender", c2DRender_drawRect4);
#ifdef SKIP_ASM
struct sLmQuadVec4 {
    float x, y, z, w;
    sLmQuadVec4() {}
    sLmQuadVec4(float ax, float ay, float az, float aw) : x(ax), y(ay), z(az), w(aw) {}
} __attribute__((aligned(16)));

struct sLmQuadVtx {
    float s;                // 0x0
    float t;                // 0x4
    float q;                // 0x8
    int pad_0xC;
    int c[4];               // 0x10
    sLmQuadVec4 pos;        // 0x20
};

/**
 * Draws a solid-colour rectangle from @p topLeft to @p bottomRight at depth @p z.
 *
 * Builds four vertices with colour R, G, B = col[1..3] * 255 and A = col[0] * 128, UVs (0, 0) to (1, 1) and Q = 1, and
 * submits them through vtable slot 71 (cPS2GraphicsMan_RenderTriStrip). Callers: cHeartBeat_draw and
 * cFadeScreen_drawFade.
 *
 * @param topLeft  the top-left corner {x, y}
 * @param bottomRight  the bottom-right corner {x, y}
 * @param col  the colour {a, r, g, b} in 0..1
 * @param z  the depth
 */
void c2DRender::drawRect4(float* topLeft, float* bottomRight, float* col, float z)
{
    sLmQuadVtx verts[4];
    float zero = 0.0f;
    float one = 1.0f;
    verts[0].q = one;
    verts[0].c[0] = (int)(col[1] * 255.0f);
    verts[0].c[1] = (int)(col[2] * 255.0f);
    verts[0].c[2] = (int)(col[3] * 255.0f);
    verts[0].c[3] = (int)(col[0] * 128.0f);
    verts[0].pos = sLmQuadVec4(topLeft[0], topLeft[1], z, one);
    verts[3] = verts[0];
    verts[2] = verts[0];
    verts[1] = verts[0];
    verts[3].pos.x = bottomRight[0];
    verts[1].pos.x = bottomRight[0];
    verts[3].pos.y = bottomRight[1];
    verts[2].pos.y = bottomRight[1];
    verts[0].t = zero;
    verts[0].s = zero;
    verts[1].s = one;
    verts[1].t = zero;
    verts[2].s = zero;
    verts[2].t = one;
    verts[3].s = one;
    verts[3].t = one;
    cPS2GraphicsMan* ps2GraphicsMan = cGraphicsMan_TheGraphicsMan;
    ps2GraphicsMan->RenderTriStrip(4, (tBxVertex*)verts, 0);
}
#endif

//100%
INCLUDE_ASM("render/2drender", c2DRender_drawLine);
#ifdef SKIP_ASM
// PORT: PS2-only vector layout (16-byte aligned quads, copied with lq/sq).

/**
 * Draws a line from @p start to @p end in colour @p col.
 *
 * Both vertices get R, G, B = col[1..3] * 255 and A = col[0] * 128 and go to vtable slot 73 (cPS2GraphicsMan_RenderLineStrip) with a
 * count of 2. No caller.
 *
 * @param start  the first end point
 * @param end  the second end point
 * @param col  the colour {a, r, g, b} in 0..1
 */
void c2DRender::drawLine(t4Vector* start, t4Vector* end, float* col)
{
    tBxVertex verts[2];
    int red = (int)(col[1] * 255.0f);
    int green = (int)(col[2] * 255.0f);
    int blue = (int)(col[3] * 255.0f);
    int alpha = (int)(col[0] * 128.0f);
    verts[0].p = *start;
    verts[1].p = *end;
    verts[1].r = red;
    verts[1].g = green;
    verts[1].b = blue;
    verts[1].a = alpha;
    verts[0].r = red;
    verts[0].g = green;
    verts[0].b = blue;
    verts[0].a = alpha;
    cPS2GraphicsMan* ctx = cGraphicsMan_TheGraphicsMan;
    ctx->RenderLineStrip(2, verts, 0);
}
#endif
