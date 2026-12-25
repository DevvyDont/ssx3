#include "common.h"
#include "bx/math3d.h"
#include "render/2drender.h"
#include "fe/ovstatehud.h"
#include "ui/uiengine.h"
#include "util/locale.h"
#include "ui/uiscreen.h"
#include "ui/uidata.h"
#include "ui/uiinput.h"
#include "ui/uithing.h"
#include "ui/uivector.h"
#include "render/ps2graphicsman.h"
#include "vtable.h"
#include "ui/uitext.h"
#include "ui/uiscrollbar.h"
#include "bx/mathconst.h"
#include "util/bxps2memcard.h"
#include "ui/uianimation.h"
#include "ui/uislider.h"
#include "ui/uiprogress.h"
#include "ui/uipair.h"
#include "ui/uilistbox.h"
#include "ui/uiicon.h"
#include "util/list.h"
#include "ui/uimenu.h"
#include "render/graphicsman.h"
#include "placementnew.h"
#include "bx/memory.h"
#include "seg/libgcc.h"

#ifdef SKIP_ASM
void cMemMan_free(void*);
extern "C" void* cUIThing_cUIThing(void* self, int a1, int a2);
#endif

//100%
INCLUDE_ASM("ui/uivector", render__15cTextureElementG5tRectG5tARGBi);
#ifdef SKIP_ASM
// The unit declares GrMan as char*; typed view by asm label.
extern int G2D_20A0 __asm__("G2D");
extern "C" void drawRect__9c2DRenderP9tBxVertexPf(int ctx, tBxVertex* v, tRect* r);
extern "C" void drawRotRect__9c2DRenderP9tBxVertexPf(int ctx, tBxVertex* v, tRect* r);

/**
 * Draws a texture element as a screen quad in a rectangle with a colour.
 *
 * Does nothing for a negative texture (+0x0). Sets the current draw state's texture, builds 4 vertices with the
 * element's UVs (+0xC..+0x18; flag 1 swaps u, flag 2 swaps v) and the colour scaled by 128, and submits them with
 * c2DRender::drawRotRect when flag 4 is set, else c2DRender::drawRect. Nothing in the retail code references it.
 *
 * @param rect  the screen rectangle (x, y, w, h)
 * @param colour  the colour (a, r, g, b), 0..1
 * @param flags  1 flip u, 2 flip v, 4 use c2DRender::drawRotRect
 */
void cTextureElement::render(tRect rect, tARGB colour, int flags)
{
    int tex = mSourceShape;
    if (tex < 0) {
        return;
    }
    GrMan->m_pCurrentDrawState->m_textureState.m_texid[0] = tex;
    float topV = mTop;
    float bottomV = mBottom;
    float leftU = mLeft;
    float rightU = mRight;
    if (flags & 1) {
        leftU = rightU;
        rightU = mLeft;
    }
    if (flags & 2) {
        topV = bottomV;
        bottomV = mTop;
    }
    tBxVertex quadVerts[4];
    for (int i = 0; i < 4; i++) {
        tBxVertex* vertPtr = &quadVerts[i];
        vertPtr->a = (int)(colour.A * 128.0f);
        vertPtr->r = (int)(colour.R * 128.0f);
        vertPtr->g = (int)(colour.G * 128.0f);
        vertPtr->b = (int)(colour.B * 128.0f);
        vertPtr->one = 1.0f;
    }
    quadVerts[0].u = leftU;
    quadVerts[0].v = topV;
    quadVerts[1].u = rightU;
    quadVerts[1].v = topV;
    quadVerts[2].u = leftU;
    quadVerts[2].v = bottomV;
    quadVerts[3].u = rightU;
    quadVerts[3].v = bottomV;
    if (flags & 4) {
        drawRotRect__9c2DRenderP9tBxVertexPf(G2D_20A0, quadVerts, &rect);
    } else {
        drawRect__9c2DRenderP9tBxVertexPf(G2D_20A0, quadVerts, &rect);
    }
}
#endif
//100%
INCLUDE_ASM("ui/uivector", render2__15cTextureElementG5tRectG5tARGBif);
#ifdef SKIP_ASM
// The unit declares GrMan as char*; typed views by asm label.
extern int G2D_2220 __asm__("G2D");
extern void c2DRender_drawRect_2220(int ctx, tBxVertex* v, tRect* r) __asm__("drawRect__9c2DRenderP9tBxVertexPf");
extern void c2DRender_drawRotRect_2220(int ctx, tBxVertex* v, tRect* r) __asm__("drawRotRect__9c2DRenderP9tBxVertexPf");

/**
 * Draws the bottom @p fillFraction part of a texture element as a screen quad, like a fill gauge.
 *
 * The rectangle and the top v are moved down by (1 - @p fillFraction) of their height, so only the bottom part shows. Unlike
 * cTextureElement::render it draws even a negative texture, ignores the flip flags and scales r, g, b by 255 (alpha by 128). Flag
 * 4 selects c2DRender::drawRotRect over c2DRender::drawRect. Nothing in the retail code references it.
 *
 * @param rect  the screen rectangle (x, y, w, h)
 * @param colour  the colour (a, r, g, b), 0..1
 * @param flags  4 uses c2DRender::drawRotRect
 * @param fillFraction  the shown fraction, 0..1
 */
void cTextureElement::render2(tRect rect, tARGB colour, int flags, float fillFraction)
{
    float k = 1.0f - fillFraction;
    int tex = mSourceShape;
    GrMan->m_pCurrentDrawState->m_textureState.m_texid[0] = tex;
    float topV = mTop;
    float bottomV = mBottom;
    float leftU = mLeft;
    float rightU = mRight;
    rect.Y += k * rect.H;
    rect.H *= 1.0f - k;
    topV += k * (bottomV - topV);
    tBxVertex quadVerts[4];
    for (int i = 0; i < 4; i++) {
        tBxVertex* vertPtr = &quadVerts[i];
        vertPtr->a = (int)(colour.A * 128.0f);
        vertPtr->r = (int)(colour.R * 255.0f);
        vertPtr->g = (int)(colour.G * 255.0f);
        vertPtr->b = (int)(colour.B * 255.0f);
        vertPtr->one = 1.0f;
    }
    quadVerts[0].u = leftU;
    quadVerts[0].v = topV;
    quadVerts[1].u = rightU;
    quadVerts[1].v = topV;
    quadVerts[2].u = leftU;
    quadVerts[2].v = bottomV;
    quadVerts[3].u = rightU;
    quadVerts[3].v = bottomV;
    if (flags & 4) {
        c2DRender_drawRotRect_2220(G2D_2220, quadVerts, &rect);
    } else {
        c2DRender_drawRect_2220(G2D_2220, quadVerts, &rect);
    }
}
#endif
//100%
INCLUDE_ASM("ui/uivector", renderTiled__15cTextureElementG5tRectG5tARGBiff);
#ifdef SKIP_ASM
// A tRect with EA's constructors (ours has none).
struct tRectInit : tRect {
    tRectInit() {}
    tRectInit(float x, float y, float w, float h) { X = x; Y = y; W = w; H = h; }
};
extern int G2D_23B8 __asm__("G2D");
extern "C" void drawRect2__9c2DRenderP9tBxVertexPfT2(int ctx, tBxVertex* v, tRect* dst, tRect* uv);
extern "C" void drawRotRect2__9c2DRenderP9tBxVertexPfT2(int ctx, tBxVertex* v, tRect* dst, tRect* uv);

/**
 * Draws the texture element @p element tiled @p tx times across and @p ty times down the rectangle @p destRect, cropping the last
 * partial row and column.
 *
 * Selects the element's texture (tex) as texture 0 of GrMan's current draw state, then returns at once if @p tx or
 * @p ty is not positive. Each tile is r.w / tx by r.h / ty. For floor(ty) rows it draws floor(tx) full tiles plus, when
 * @p tx has a fraction, a last tile cut to the rectangle's right edge with its texture range cut to the same fraction;
 * when @p ty has a fraction a last row cut to the bottom edge follows. Every quad goes to the 2D renderer G2D
 * through c2DRender::drawRect2, or c2DRender::drawRotRect2 (texture turned 90 degrees, so the fractions crop the other axis) when flag
 * bit 2 is set. Flag bit 0 swaps the left and right texture coordinates (u0/u1), bit 1 the top and bottom ones (v0/v1).
 *
 * The four vertices get alpha = c.a * 128 and red/green/blue = c * 255; cTextureElement::render scales all four by 128, so the
 * colour here is twice as strong. No caller in retail references it.
 *
 * @param destRect  the screen rectangle to fill (x, y, w, h)
 * @param colour  the colour (a, r, g, b in 0..1)
 * @param flags  bit 0 mirror horizontally, bit 1 mirror vertically, bit 2 draw the texture turned 90 degrees
 * @param tx  how many times the texture repeats across (may be fractional)
 * @param ty  how many times the texture repeats down (may be fractional)
 */
void cTextureElement::renderTiled(tRect destRect, tARGB colour, int flags, float tx, float ty)
{
    int tex = mSourceShape;
    GrMan->m_pCurrentDrawState->m_textureState.m_texid[0] = tex;
    float x0 = destRect.X;
    float y0 = destRect.Y;
    float topV = mTop;
    float bottomV = mBottom;
    float leftU = mLeft;
    float rightU = mRight;
    if (tx <= 0.0f) {
        return;
    }
    if (ty <= 0.0f) {
        return;
    }
    float w = destRect.W / tx;
    float tileHeight = destRect.H / ty;
    if (flags & 1) {
        leftU = rightU;
        rightU = mLeft;
    }
    if (flags & 2) {
        topV = bottomV;
        bottomV = mTop;
    }
    int nx = (int)tx;
    float y = y0;
    int ny = (int)ty;
    tBxVertex quadVerts[4];
    float fny = (float)ny;
    for (int i = 0; i < 4; i++) {
        tBxVertex* vert = &quadVerts[i];
        vert->a = (int)(colour.A * 128.0f);
        vert->r = (int)(colour.R * 255.0f);
        vert->g = (int)(colour.G * 255.0f);
        vert->b = (int)(colour.B * 255.0f);
        vert->one = 1.0f;
    }
    int j;
    float x;
    if (ny != 0) {
        for (y = y0, j = 0; j < ny; j++) {
            x = x0;
            if (flags & 4) {
                for (int i = 0; i < nx; i++) {
                    tRectInit dst(x, y, w, tileHeight);
                    tRectInit uv(leftU, topV, rightU - leftU, bottomV - topV);
                    drawRotRect2__9c2DRenderP9tBxVertexPfT2(G2D_23B8, quadVerts, &dst, &uv);
                    x += w;
                }
                if ((float)nx != tx) {
                    tRectInit dst(x, y, (x0 + destRect.W) - x, tileHeight);
                    tRectInit uv(leftU, topV, rightU - leftU, (topV + (bottomV - topV) * (tx - (float)nx)) - topV);
                    drawRotRect2__9c2DRenderP9tBxVertexPfT2(G2D_23B8, quadVerts, &dst, &uv);
                }
            } else {
                for (int i = 0; i < nx; i++) {
                    tRectInit dst(x, y, w, tileHeight);
                    tRectInit uv(leftU, topV, rightU - leftU, bottomV - topV);
                    drawRect2__9c2DRenderP9tBxVertexPfT2(G2D_23B8, quadVerts, &dst, &uv);
                    x += w;
                }
                if ((float)nx != tx) {
                    tRectInit dst(x, y, (x0 + destRect.W) - x, tileHeight);
                    tRectInit uv(leftU, topV, (leftU + (rightU - leftU) * (tx - (float)nx)) - leftU, bottomV - topV);
                    drawRect2__9c2DRenderP9tBxVertexPfT2(G2D_23B8, quadVerts, &dst, &uv);
                }
            }
            y += tileHeight;
        }
    }
    if (fny != ty) {
        x = x0;
        if (flags & 4) {
            float u0b = leftU + (rightU - leftU) * (1.0f - (ty - fny));
            float hh = (y0 + destRect.H) - y;
            for (int i = 0; i < nx; i++) {
                tRectInit dst(x, y, w, hh);
                tRectInit uv(u0b, topV, rightU - u0b, bottomV - topV);
                drawRotRect2__9c2DRenderP9tBxVertexPfT2(G2D_23B8, quadVerts, &dst, &uv);
                x += w;
            }
            if ((float)nx != tx) {
                tRectInit dst(x, y, (x0 + destRect.W) - x, hh);
                tRectInit uv(u0b, topV, rightU - u0b, (topV + (bottomV - topV) * (tx - (float)nx)) - topV);
                drawRotRect2__9c2DRenderP9tBxVertexPfT2(G2D_23B8, quadVerts, &dst, &uv);
            }
        } else {
            float v1b = topV + (bottomV - topV) * (ty - fny);
            float hh = (y0 + destRect.H) - y;
            for (int i = 0; i < nx; i++) {
                tRectInit dst(x, y, w, hh);
                tRectInit uv(leftU, topV, rightU - leftU, v1b - topV);
                drawRect2__9c2DRenderP9tBxVertexPfT2(G2D_23B8, quadVerts, &dst, &uv);
                x += w;
            }
            if ((float)nx != tx) {
                tRectInit dst(x, y, (x0 + destRect.W) - x, hh);
                tRectInit uv(leftU, topV, (leftU + (rightU - leftU) * (tx - (float)nx)) - leftU, v1b - topV);
                drawRect2__9c2DRenderP9tBxVertexPfT2(G2D_23B8, quadVerts, &dst, &uv);
            }
        }
    }
}
#endif
//100%
INCLUDE_ASM("ui/uivector", renderRot__15cTextureElementG5tRectG8t3MatrixG5tARGBi);
#ifdef SKIP_ASM
extern int G2D_2A00 __asm__("G2D");
extern "C" void drawRect1__9c2DRenderP9tBxVertexPfT2(int ctx, tBxVertex* v, tRect* r, t3Matrix* m);
extern "C" void drawRotRect1__9c2DRenderP9tBxVertexPfT2(int ctx, tBxVertex* v, tRect* r, t3Matrix* m);

/**
 * Draws the texture element @p element once over the rectangle @p destRect, with the corners transformed by the 3x3 matrix @p transform.
 *
 * Selects the element's texture (tex) as texture 0 of GrMan's current draw state, sets the four vertices' texture
 * coordinates to the element's rectangle (u0/u1 swapped when flag bit 0 is set, v0/v1 when bit 1 is set) and their
 * colour to alpha = c.a * 128, red/green/blue = c * 255 (cTextureElement::render scales all four by 128), then hands the quad to
 * the 2D renderer G2D through c2DRender::drawRect1, or c2DRender::drawRotRect1 (corners in the order that turns the texture 90
 * degrees) when bit 2 is set; both transform each corner by @p transform (transformPoint2D) before submitting. No caller in retail
 * references it.
 *
 * @param destRect  the screen rectangle (x, y, w, h) before the transform
 * @param transform  the 3x3 transform applied to each corner (rows of three floats)
 * @param colour  the colour (a, r, g, b in 0..1)
 * @param flags  bit 0 mirror horizontally, bit 1 mirror vertically, bit 2 draw the texture turned 90 degrees
 */
void cTextureElement::renderRot(tRect destRect, t3Matrix transform, tARGB colour, int flags)
{
    int tex = mSourceShape;
    GrMan->m_pCurrentDrawState->m_textureState.m_texid[0] = tex;
    float topV = mTop;
    float bottomV = mBottom;
    float leftU = mLeft;
    float rightU = mRight;
    if (flags & 1) {
        leftU = rightU;
        rightU = mLeft;
    }
    if (flags & 2) {
        topV = bottomV;
        bottomV = mTop;
    }
    tBxVertex quadVerts[4];
    for (int i = 0; i < 4; i++) {
        tBxVertex* vert = &quadVerts[i];
        vert->a = (int)(colour.A * 128.0f);
        vert->r = (int)(colour.R * 255.0f);
        vert->g = (int)(colour.G * 255.0f);
        vert->b = (int)(colour.B * 255.0f);
        vert->one = 1.0f;
    }
    quadVerts[0].u = leftU;
    quadVerts[0].v = topV;
    quadVerts[1].u = rightU;
    quadVerts[1].v = topV;
    quadVerts[2].u = leftU;
    quadVerts[2].v = bottomV;
    quadVerts[3].u = rightU;
    quadVerts[3].v = bottomV;
    if (flags & 4) {
        drawRotRect1__9c2DRenderP9tBxVertexPfT2(G2D_2A00, quadVerts, &destRect, &transform);
    } else {
        drawRect1__9c2DRenderP9tBxVertexPfT2(G2D_2A00, quadVerts, &destRect, &transform);
    }
}
#endif
//100%
INCLUDE_ASM("ui/uivector", cTextureElement_renderRotTiled);
#ifdef SKIP_ASM
struct sRect_2BC8 {
    float x, y, w, h;
    sRect_2BC8() {}
    sRect_2BC8(float x_, float y_, float w_, float h_) : x(x_), y(y_), w(w_), h(h_) {}
};
struct sColor_2BC8 {
    float a, r, g, b;
};
// One vertex of a submitted quad (stride 0x30).
struct sQuadVtx_2BC8 {
    float s, t, q;
    int pad;
    int r, g, b, a;
    float pos[4];
    sQuadVtx_2BC8() {}
};
extern int G2D_2BC8 __asm__("G2D");
extern "C" void drawRect3__9c2DRenderP9tBxVertexPfN22(int ctx, sQuadVtx_2BC8* v, sRect_2BC8* dst, sRect_2BC8* uv, t3Matrix* m);
extern "C" void drawRotRect3__9c2DRenderP9tBxVertexPfN22(int ctx, sQuadVtx_2BC8* v, sRect_2BC8* dst, sRect_2BC8* uv, t3Matrix* m);

// cTextureElement (fe/ovstatehud.h) under its [O] member names.
struct sSprite_2BC8 {
    int mSourceShape;       // 0x0
    char pad[8];
    float mTop;             // 0xC
    float mLeft;            // 0x10
    float mRight;           // 0x14
    float mBottom;          // 0x18
};

/**
 * Draws the texture element @p element tiled @p tx times across and @p ty times down the rectangle @p destRect, like cTextureElement::renderTiled,
 * with every tile's corners transformed by the 3x3 matrix @p transform.
 *
 * Selects the element's texture (tex) as texture 0 of GrMan's current draw state and returns if @p tx or @p ty is not
 * positive. Tiles are r.w / tx by r.h / ty: floor(ty) rows of floor(tx) full tiles, a cropped last tile per row when @p
 * tx has a fraction and a cropped last row when @p ty has one (texture ranges cut by the same fractions). Each quad
 * goes to the 2D renderer G2D through c2DRender::drawRect3, or c2DRender::drawRotRect3 (texture turned 90 degrees) when flag bit
 * 2 is set; both transform the corners by @p transform. Flag bit 0 swaps the left and right texture coordinates, bit 1 the top
 * and bottom ones. Vertex colour: alpha = c.a * 128, red/green/blue = c * 255 (cTextureElement::render uses 128 for all four). No
 * caller in retail references it.
 *
 * @param element  the texture element: texture id (tex) and its texture rectangle (v0 top, u0 left, u1 right, v1 bottom)
 * @param destRect  the screen rectangle to fill (x, y, w, h) before the transform
 * @param transform  the 3x3 transform applied to every tile's corners
 * @param colour  the colour (a, r, g, b in 0..1)
 * @param flags  bit 0 mirror horizontally, bit 1 mirror vertically, bit 2 draw the texture turned 90 degrees
 * @param tx  how many times the texture repeats across (may be fractional)
 * @param ty  how many times the texture repeats down (may be fractional)
 */
extern "C" void cTextureElement_renderRotTiled(sSprite_2BC8* element, sRect_2BC8 destRect, t3Matrix transform,
                                               sColor_2BC8 colour, int flags, float tx, float ty)
{
    int j;
    float x;
    int tex = element->mSourceShape;
    GrMan->m_pCurrentDrawState->m_textureState.m_texid[0] = tex;
    float x0 = destRect.x;
    float y0 = destRect.y;
    float topV = element->mTop;
    float bottomV = element->mBottom;
    float leftU = element->mLeft;
    float rightU = element->mRight;
    if (tx <= 0.0f) {
        return;
    }
    if (ty <= 0.0f) {
        return;
    }
    float w = destRect.w / tx;
    float tileHeight = destRect.h / ty;
    if (flags & 1) {
        leftU = rightU;
        rightU = element->mLeft;
    }
    if (flags & 2) {
        topV = bottomV;
        bottomV = element->mTop;
    }
    int nx = (int)tx;
    float y = y0;
    int ny = (int)ty;
    sQuadVtx_2BC8 quadVerts[4];
    for (int i = 0; i < 4; i++) {
        sQuadVtx_2BC8* vert = &quadVerts[i];
        vert->a = (int)(colour.a * 128.0f);
        vert->r = (int)(colour.r * 255.0f);
        vert->g = (int)(colour.g * 255.0f);
        vert->b = (int)(colour.b * 255.0f);
        vert->q = 1.0f;
    }
    if (ny != 0) {
        for (y = y0, j = 0; j < ny; j++) {
            x = x0;
            if (flags & 4) {
                for (int i = 0; i < nx; i++) {
                    sRect_2BC8 dst(x, y, w, tileHeight);
                    sRect_2BC8 uv(leftU, topV, rightU - leftU, bottomV - topV);
                    drawRotRect3__9c2DRenderP9tBxVertexPfN22(G2D_2BC8, quadVerts, &dst, &uv, &transform);
                    x += w;
                }
                if ((float)nx != tx) {
                    sRect_2BC8 dst(x, y, (x0 + destRect.w) - x, tileHeight);
                    sRect_2BC8 uv(leftU, topV, rightU - leftU, (topV + (bottomV - topV) * (tx - (float)nx)) - topV);
                    drawRotRect3__9c2DRenderP9tBxVertexPfN22(G2D_2BC8, quadVerts, &dst, &uv, &transform);
                }
            } else {
                for (int i = 0; i < nx; i++) {
                    sRect_2BC8 dst(x, y, w, tileHeight);
                    sRect_2BC8 uv(leftU, topV, rightU - leftU, bottomV - topV);
                    drawRect3__9c2DRenderP9tBxVertexPfN22(G2D_2BC8, quadVerts, &dst, &uv, &transform);
                    x += w;
                }
                if ((float)nx != tx) {
                    sRect_2BC8 dst(x, y, (x0 + destRect.w) - x, tileHeight);
                    sRect_2BC8 uv(leftU, topV, (leftU + (rightU - leftU) * (tx - (float)nx)) - leftU, bottomV - topV);
                    drawRect3__9c2DRenderP9tBxVertexPfN22(G2D_2BC8, quadVerts, &dst, &uv, &transform);
                }
            }
            y += tileHeight;
        }
    }
    if ((float)ny != ty) {
        x = x0;
        if (flags & 4) {
            float u0b = leftU + (rightU - leftU) * (1.0f - (ty - (float)ny));
            float hh = (y0 + destRect.h) - y;
            for (int i = 0; i < nx; i++) {
                sRect_2BC8 dst(x, y, w, hh);
                sRect_2BC8 uv(u0b, topV, rightU - u0b, bottomV - topV);
                drawRotRect3__9c2DRenderP9tBxVertexPfN22(G2D_2BC8, quadVerts, &dst, &uv, &transform);
                x += w;
            }
            if ((float)nx != tx) {
                sRect_2BC8 dst(x, y, (x0 + destRect.w) - x, hh);
                sRect_2BC8 uv(u0b, topV, rightU - u0b, (topV + (bottomV - topV) * (tx - (float)nx)) - topV);
                drawRotRect3__9c2DRenderP9tBxVertexPfN22(G2D_2BC8, quadVerts, &dst, &uv, &transform);
            }
        } else {
            float v1b = topV + (bottomV - topV) * (ty - (float)ny);
            float hh = (y0 + destRect.h) - y;
            for (int i = 0; i < nx; i++) {
                sRect_2BC8 dst(x, y, w, hh);
                sRect_2BC8 uv(leftU, topV, rightU - leftU, v1b - topV);
                drawRect3__9c2DRenderP9tBxVertexPfN22(G2D_2BC8, quadVerts, &dst, &uv, &transform);
                x += w;
            }
            if ((float)nx != tx) {
                sRect_2BC8 dst(x, y, (x0 + destRect.w) - x, hh);
                sRect_2BC8 uv(leftU, topV, (leftU + (rightU - leftU) * (tx - (float)nx)) - leftU, v1b - topV);
                drawRect3__9c2DRenderP9tBxVertexPfN22(G2D_2BC8, quadVerts, &dst, &uv, &transform);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIVector_cUIVector);
#ifdef SKIP_ASM
struct cUIVector_cUIVector_s {
    char pad0[0x8];
    void** vtbl; // 0x8
};

/**
 * Constructs an empty vector shape: the cUIThing constructor with the screen and parent, cUIVector_vtbl, mFill, mLoop
 * and mNumVertices clear and no triangle, colour, position, render-position, UV or vertex arrays.
 *
 * @param pScreen  the screen (On Tour cUIScreen* pScreen)
 * @param pParent  the parent object (On Tour cUIThing* pParent)
 * @return @p self
 */
#if RETAIL_VTABLES
extern "C" cUIVector_cUIVector_s* cUIVector_cUIVector(cUIVector* self, int pScreen, int pParent)
{
    cUIThing_cUIThing(((cUIVector_cUIVector_s*)self), pScreen, pParent);
    VPTR_OF(cListNode, self) = cUIVector_vtbl;
    self->mAttrVector.mFill = 0;
    self->mAttrVector.mLoop = 0;
    self->mAttrVector.mNumVertices = 0;
    self->mpTriangles = 0;
    self->mpVertexColour = 0;
    self->mpVertexPosition = 0;
    self->mpVertexPositionRender = 0;
    self->mpUV = 0;
    self->mpVertices = 0;
    return ((cUIVector_cUIVector_s*)self);
}
#else
/**
 * Constructs an empty vector shape: mFill, mLoop and mNumVertices clear and no triangle, colour, position,
 * render-position, UV or vertex arrays.
 *
 * @param pScreen  the screen (On Tour cUIScreen* pScreen)
 * @param pParent  the parent widget (On Tour cUIThing* pParent)
 */
cUIVector::cUIVector(cUIScreen* pScreen, cUIThing* pParent) : cUIThing(pScreen, pParent)
{
    mAttrVector.mFill = 0;
    mAttrVector.mLoop = 0;
    mAttrVector.mNumVertices = 0;
    mpTriangles = 0;
    mpVertexColour = 0;
    mpVertexPosition = 0;
    mpVertexPositionRender = 0;
    mpUV = 0;
    mpVertices = 0;
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("ui/uivector", _$_9cUIVector);
#ifdef SKIP_ASM
/**
 * Destroys a vector widget: frees its vertex colour, position, render-position, UV and vertex arrays when it has them;
 * the cUIThing part does the rest and frees it when asked.
 */
cUIVector::~cUIVector()
{
    if (mpVertexColour != 0) {
        cMemMan_free(mpVertexColour);
    }
    if (mpVertexPosition != 0) {
        cMemMan_free(mpVertexPosition);
    }
    if (mpVertexPositionRender != 0) {
        cMemMan_free(mpVertexPositionRender);
    }
    if (mpUV != 0) {
        cMemMan_free(mpUV);
    }
    if (mpVertices != 0) {
        cMemMan_free(mpVertices);
    }
}
#endif

//100%
INCLUDE_ASM("ui/uivector", setColour__9cUIVectorRC5tARGB);
#ifdef SKIP_ASM
/**
 * Sets a UI vector shape's colour, also recolouring every vertex.
 *
 * Stores the colour in mColour; when vertex colours exist, each gets the colour's components times 255,
 * truncated to whole numbers.
 *
 * @param colour  the new colour (components 0 to 1)
 */
void cUIVector::setColour(const tARGB& colour)
{
    tARGB scaled = colour;
    unsigned int i;
    mColour = colour;
    if (mpVertexColour == 0) {
        return;
    }
    scaled.A = (int)(colour.A * 255.0f);
    scaled.R = (int)(colour.R * 255.0f);
    scaled.G = (int)(colour.G * 255.0f);
    scaled.B = (int)(colour.B * 255.0f);
    for (i = 0; i < mAttrVector.mNumVertices; i++) {
        mpVertexColour[i] = scaled;
    }
}
#endif

// Flag words at cUIVector + 0x14 and + 0x74. The setters take an int and store it into a
// bool bitfield: that int->bool conversion is the `sltu` in their asm.
//100%
INCLUDE_ASM("ui/uivector", setUIData__9cUIVectorP13tUIBaseObject);
#ifdef SKIP_ASM
// The vertex arrays' element types: the real records with the empty constructors retail's new[] runs per element,
// allocated through the tagged operator_new__FUi.
struct tARGBElem : public tARGB {
    tARGBElem() {}
    void* operator new[](unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");
};

struct t3VectorElem : public t3Vector {
    t3VectorElem() {}
    void* operator new[](unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");
};

struct tBxVertexElem : public tBxVertex {
    tBxVertexElem() {}
    void* operator new[](unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");
};


/**
 * Sets up a UI vector shape from its record in the screen data.
 *
 * After the base cUIThing setup it copies the fill and loop flags and the triangle and vertex counts, points
 * the triangle list just past the record, and allocates the vertex colour, position (zeroed) and
 * render-position arrays. An unfilled (line) shape also gets an array of 0x30-byte line vertices.
 *
 * @param pUIBase  its record (On Tour tUIBaseObject*)
 */
void cUIVector::setUIData(tUIBaseObject* pUIBase)
{
    cUIVector* self = this;
    cUIThing::setUIData(pUIBase);
    tUIVector* pIYFVector = (tUIVector*)pUIBase;
    self->mAttrVector.mFill = pIYFVector->mFlags & 1;
    self->mAttrVector.mLoop = pIYFVector->mFlags & 2;
    self->mAttrVector.mNumTriangles = pIYFVector->mNumTriangles;
    if (self->mAttrVector.mNumTriangles)
        self->mpTriangles = (unsigned char*)&pIYFVector[1]; // the triangle list follows the record
    self->mAttrVector.mNumVertices = pIYFVector->mNumVertices;
    if (pIYFVector->mNumVertices)
    {
        tARGB** pa = &self->mpVertexColour;
        *pa = new ("UIVectorClr", 0x100, 0) tARGBElem[pIYFVector->mNumVertices];
        t3Vector** pb = &self->mpVertexPosition;
        *pb = new ("UIVectorVtx", 0x100, 0) t3VectorElem[pIYFVector->mNumVertices];
        t3Vector** pc = &self->mpVertexPositionRender;
        *pc = new ("UIVectorVtxRdr", 0x100, 0) t3VectorElem[pIYFVector->mNumVertices];
        for (int i = 0; i < pIYFVector->mNumVertices; i++)
            self->mpVertexPosition[i] = t3vect_Zero;
    }
    if (!self->mAttrVector.mFill)
    {
        tBxVertex** pd = &self->mpVertices;
        *pd = new ("UIVectorLine", 0x100, 0) tBxVertexElem[self->mAttrVector.mNumVertices];
    }
}
#endif

//100%
INCLUDE_ASM("ui/uivector", setChannelData__9cUIVectorUsf);
#ifdef SKIP_ASM
/**
 * Sets one animated channel of a UI vector shape.
 *
 * Channels below kUIChannel_FirstVertex (21) go to cUIThing::setChannelData(). Higher channels address vertex data,
 * kVertexChannels (nine) per vertex: x, y, z, u, v and the four colour components in tARGB order. Does nothing at all,
 * even for base channels, while the shape has no vertex positions; vertex channels past the last vertex are ignored.
 *
 * @param key  channel number (On Tour channel)
 * @param data    the channel's new value
 */
void cUIVector::setChannelData(unsigned short key, float data)
{
    if ((mpVertexPosition) == 0) {
        return;
    }
    if (key >= cUIThing::kUIChannel_FirstVertex) {
        key -= cUIThing::kUIChannel_FirstVertex;
        unsigned short idx = key / cUIVector::kVertexChannels;
        if (idx >= mAttrVector.mNumVertices) {
            return;
        }
        switch ((unsigned short)(key % cUIVector::kVertexChannels)) {
        case cUIVector::kVertexChannel_X: mpVertexPosition[idx].x = data; break;
        case cUIVector::kVertexChannel_Y: mpVertexPosition[idx].y = data; break;
        case cUIVector::kVertexChannel_Z: mpVertexPosition[idx].z = data; break;
        case cUIVector::kVertexChannel_U: mpUV[idx].x = data; break;
        case cUIVector::kVertexChannel_V: mpUV[idx].y = data; break;
        case cUIVector::kVertexChannel_Alpha: mpVertexColour[idx].A = data; break;
        case cUIVector::kVertexChannel_Red: mpVertexColour[idx].R = data; break;
        case cUIVector::kVertexChannel_Green: mpVertexColour[idx].G = data; break;
        case cUIVector::kVertexChannel_Blue: mpVertexColour[idx].B = data; break;
        }
    } else {
        cUIThing::setChannelData(key, data);
    }
}
#endif

//100%
INCLUDE_ASM("ui/uivector", setChannelDataKCP__9cUIVectorUiPs);
#ifdef SKIP_ASM
/**
 * Applies a list of keyframed (channel, value) pairs to a UI vector shape.
 *
 * Vertex channels (21 and up) set position or colour like cUIVector::setChannelData() (no UVs). Base channels
 * are handled here: 0/1 position, 6/7 size, 9/10 scale in percent, 12 the 6-bit attribute field at bits 13-18
 * (mPivot in On Tour's tAttrThing), 13-16 the colour components divided by 255. Nothing happens while the
 * shape has no vertex positions.
 *
 * @param n     number of pairs (On Tour NumChannels)
 * @param keys  the pairs, two shorts each (channel, value)
 */
void cUIVector::setChannelDataKCP(unsigned int n, short* keys)
{
    if ((mpVertexPosition) == 0) {
        return;
    }
    for (unsigned int i = 0; i < n; i++, keys += 2) {
        float data = (float)keys[1];
        int key = keys[0];
        if (key >= cUIThing::kUIChannel_FirstVertex) {
            key -= cUIThing::kUIChannel_FirstVertex;
            unsigned short idx = key / cUIVector::kVertexChannels;
            if (idx >= mAttrVector.mNumVertices) {
                continue;
            }
            switch (key % cUIVector::kVertexChannels) {
            case cUIVector::kVertexChannel_X: mpVertexPosition[idx].x = data; break;
            case cUIVector::kVertexChannel_Y: mpVertexPosition[idx].y = data; break;
            case cUIVector::kVertexChannel_Z: mpVertexPosition[idx].z = data; break;
            case cUIVector::kVertexChannel_Alpha: mpVertexColour[idx].A = data; break;
            case cUIVector::kVertexChannel_Red: mpVertexColour[idx].R = data; break;
            case cUIVector::kVertexChannel_Green: mpVertexColour[idx].G = data; break;
            case cUIVector::kVertexChannel_Blue: mpVertexColour[idx].B = data; break;
            }
        } else {
            switch (key) {
            case cUIThing::kUIChannel_PosX: mPosition.x = data; break;
            case cUIThing::kUIChannel_PosY: mPosition.y = data; break;
            case cUIThing::kUIChannel_ScaleX: mScale.x = data * 0.01f; break;
            case cUIThing::kUIChannel_ScaleY: mScale.y = data * 0.01f; break;
            case cUIThing::kUIChannel_Pivot: mAttr.mPivot = (int)data; break;
            case cUIThing::kUIChannel_Alpha: mColour.A = data * (1.0f / 255.0f); break;
            case cUIThing::kUIChannel_Red: mColour.R = data * (1.0f / 255.0f); break;
            case cUIThing::kUIChannel_Green: mColour.G = data * (1.0f / 255.0f); break;
            case cUIThing::kUIChannel_Blue: mColour.B = data * (1.0f / 255.0f); break;
            case cUIThing::kUIChannel_SizeX: mSize.x = data; break;
            case cUIThing::kUIChannel_SizeY: mSize.y = data; break;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("ui/uivector", render2D__9cUIVectorff);
#ifdef SKIP_ASM
// PORT: fptoui is libgcc's __fixunssfsi (float -> unsigned); called by its address name.


// The draw layer as retail reads it: one byte, bits 8-12 of mAttr (lbu 0x15; every word-level read of
// tAttrThing::mLayer compiles to lw / srl).
struct sFlags14_3A39F8 {
    unsigned char b14;
    unsigned char layer : 5;
};

// Colour component k of a line vertex (r, g, b, a are consecutive: 0 r .. 3 a), halved into the GS 0-128 range.
static inline void SetCol_3A39F8(tBxVertex& vtx, int k, float v)
{
    (&vtx.r)[k] = fptoui(v * 0.5f);
}

static inline void AddX_3A39F8(t4Vector& p, float d)
{
    p.x += d;
}

static inline void AddY_3A39F8(t4Vector& p, float d)
{
    p.y += d;
}

/**
 * Draws a UI vector shape at its position plus an offset.
 *
 * Scales the vertex positions by mScale, sets the draw layer from the thing's attributes, then either draws
 * the filled triangles through graphics manager slot 72 or, for an outline, builds the line vertices (offset
 * positions, colours halved into the GS 0-128 range) and draws them through slot 73.
 *
 * @param x  horizontal offset added to the position
 * @param y  vertical offset added to the position
 */
void cUIVector::render2D(float x, float y)
{
    if (mpVertexPosition == 0)
        return;
    for (unsigned int i = 0; i < mAttrVector.mNumVertices; i++)
    {
        mpVertexPositionRender[i] = mpVertexPosition[i];
        mpVertexPositionRender[i].x *= mScale.x;
        mpVertexPositionRender[i].y *= mScale.y;
    }
    sDrawState* rs = GrMan->m_pCurrentDrawState;
    rs->m_bitGroups[2] = (((int)rs->m_bitGroups[2]) & ~0x3E0)
                         | ((((sFlags14_3A39F8*)&mAttr)->layer + 9) << 5 & 0x3E0);
    *GrMan->m_pCurrentDrawState->m_textureState.m_texid = -1;
    if (mAttrVector.mFill)
    {
        float pos[3];
        pos[0] = mPosition.x + x;
        pos[1] = mPosition.y + y;
        pos[2] = 0.0f;
        cPS2GraphicsMan* ps2GraphicsMan = GrMan;
        ps2GraphicsMan->RenderIndexedTriList(mAttrVector.mNumTriangles, mAttrVector.mNumVertices,
                                             mpTriangles, mpVertexPositionRender, 0, mpVertexColour,
                                             *(const t3Vector*)pos);
        return;
    }
    if (mpVertices == 0)
        return;
    for (unsigned int i = 0; i < mAttrVector.mNumVertices; i++)
    {
        t4Vector tt;
        tt.x = mpVertexPositionRender[i].x;
        tt.y = mpVertexPositionRender[i].y;
        tt.z = mpVertexPositionRender[i].z;
        tt.w = 1.0f;
        mpVertices[i].p = tt;
        AddX_3A39F8(mpVertices[i].p, mPosition.x + x);
        AddY_3A39F8(mpVertices[i].p, mPosition.y + y);
        mpVertices[i].one = 1.0f;
        mpVertices[i].u = 0.0f;
        mpVertices[i].v = 0.0f;
        SetCol_3A39F8(mpVertices[i], 3, mpVertexColour[i].A);
        SetCol_3A39F8(mpVertices[i], 0, mpVertexColour[i].R);
        SetCol_3A39F8(mpVertices[i], 1, mpVertexColour[i].G);
        SetCol_3A39F8(mpVertices[i], 2, mpVertexColour[i].B);
    }
    cPS2GraphicsMan* ps2GraphicsMan = GrMan;
    ps2GraphicsMan->RenderLineStrip(mAttrVector.mNumVertices, mpVertices, 0);
}
#endif

//100%
INCLUDE_ASM("ui/uivector", update__9cUIVectorUs);
#ifdef SKIP_ASM
/**
 * Advances a UI vector shape's animation, if it has one, to a frame.
 *
 * @param ev  the frame number (On Tour FrameNum)
 */
void cUIVector::update(unsigned short ev)
{
    cUIAnimation* anim = mpAnim;
    if (anim != 0) {
        anim->updateThing(this, mAnimPlaybackStatus, ev);
        mpAnim->updateFrame(mAnimPlaybackStatus);
    }
}
#endif

//100%
INCLUDE_ASM("ui/uivector", cUIVector_getSize);
#ifdef SKIP_ASM
/**
 * Returns a UI vector shape's size: the width and height of its vertices' bounding box.
 *
 * z is 0. The box starts from +/-1000, so vertices further out are not measured correctly. @p out is left
 * untouched when there are no vertex positions.
 *
 * @param out  receives the size
 */
void cUIVector::getSize(t3Vector* out)
{
    if (mpVertexPosition == 0) {
        return;
    }
    *out = t3vect_Zero;
    float minX = 1000.0f;
    float maxX = -1000.0f;
    float minY = 1000.0f;
    float maxY = -1000.0f;
    unsigned int i;
    for (i = 0; i < mAttrVector.mNumVertices; i++) {
        t3Vector* vertexPos = &mpVertexPosition[i];
        if (vertexPos->x < minX) {
            minX = vertexPos->x;
        }
        if (maxX < vertexPos->x) {
            maxX = vertexPos->x;
        }
        if (vertexPos->y < minY) {
            minY = vertexPos->y;
        }
        if (maxY < vertexPos->y) {
            maxY = vertexPos->y;
        }
    }
    out->x = maxX - minX;
    out->y = maxY - minY;
}
#endif

//100%
INCLUDE_ASM("ui/uivector", setSize__9cUIVectorRC8t3Vector);
#ifdef SKIP_ASM
/**
 * Sets a UI vector's size, rebuilding its corners when it is a four-vertex quad.
 *
 * With exactly four vertices, vertex 0 stays put and the others become v0 + (x, 0), v0 + (x, y) and v0 + (0, y),
 * in order 1, 2, 3; the z offset is ignored. mSize is set to @p off whatever the vertex count.
 *
 * @param off  new width and height (x, y); z is only copied into mSize
 */
void cUIVector::setSize(const t3Vector& off)
{
    if (mAttrVector.mNumVertices == cUIVector::kQuadVertices) {
        signed char i;
        for (i = 1; i < cUIVector::kQuadVertices; i++) {
            mpVertexPosition[i] = mpVertexPosition[0];
        }
        mpVertexPosition[1].x += off.x;
        mpVertexPosition[3].y += off.y;
        mpVertexPosition[2].x += off.x;
        mpVertexPosition[2].y += off.y;
    }
    mSize = off;
}
#endif

//100%
INCLUDE_ASM("ui/uivector", func_003A3F08);
#ifdef SKIP_ASM
/**
 * Returns its first argument unchanged.
 *
 * A variadic function: it spills the remaining integer and float argument registers to its stack frame and uses none of
 * them. Nothing in retail calls or references it.
 *
 * @return the first argument
 */
extern "C" void* func_003A3F08(void* self, ...)
{
    return self;
}
#endif
