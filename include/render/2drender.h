#ifndef RENDER_2DRENDER_H
#define RENDER_2DRENDER_H

// c2DRender: EA's stateless 2D quad/line helper. Its methods fill the positions (and UVs) of four tBxVertex from a
// tRect, optionally transform them by a 3x3 matrix (transformPoint2D), and submit them to the graphics manager
// (cGraphicsMan_TheGraphicsMan virtual slot 71 RenderTriStrip, slot 73 RenderLineStrip for drawLine). Callers: the UI
// text
// elements (cTextureElement::render, cTextureElement::render2, cTextureElement::render*), cHeartBeat::draw and cFadeScreen::drawFade.
// No EA source path in the preview's asserts (On Tour: render/all_in_one_render.cpp); retail methods are in the
// render/2drender splat unit (0x38E118..0x38EE78).
// Size 0x1 (an empty class): [R] cSSXApp::init allocates the only instance with cMemMan_alloc(1, "2DRender") and stores
// it
// in G2D (On Tour's global G2D, c2DRender*); [O] On Tour's c2DRender is 0x1 with no members. Every caller loads
// G2D into a0, and no method reads or writes through it (retail asm: 0 accesses through a0).
//
// Its methods' arguments are what carry the raw offsets, so the two argument types are laid out here too:
//   tBxVertex (0x30): stride 0x30 in every method (u/v stores at +0x0/+0x4, sqc2 of p at +0x20 per vertex);
//   tRect (0x10): X, Y, W, H read at +0x0..+0xC.
// Evidence tags: [R] retail allocation, [U] retail use (src/render/2drender.cpp and its asm), [O] SSX On Tour's DWARF
// (class c2DRender, struct tBxVertex, struct tRect). tBxVertex is a bx renderer type and may belong in a bx header.

#include "layout.h"
#include "bx/math3d.h"
#include "render/argb.h"

// One renderer vertex (On Tour tBxVertex, 0x30). Colours are 0..255 (alpha 0..128) ints, as the GS takes them.
// The other users of the type: cPS2GraphicsMan::RenderTriStrip(int, const tBxVertex*, bool) (vtable slot 71; [O] the
// PSP twin's signature), cSimpleTube::m_vertices ([O] tBxVertex[262], retail cSimpleTube_m_vertices: u 0, v 0/1,
// one 1.0, colour, p set per frame), cGraphicsMan::RenderIndexedTriList / RenderSpline (local tBxVertex arrays) and
// the transition objects' InitVertex(tBxVertex&, ...) ([O]).
// The empty default constructor is EA's ([O] On Tour lists tBxVertex::tBxVertex()): [R] retail code that declares a
// local array of them keeps the empty construction loop (cGraphicsMan::RenderIndexedTriList verts[3],
// cCircle_TObj::Draw top[80] / bot[80], cWorldPainterMan::render1 quadVerts[5]).
struct tBxVertex {
    float u;                        // 0x00 [O]; [U] drawRect2/3 and drawRotRect2/3 store the UVs; drawRect4 0/1
    float v;                        // 0x04 [O]
    float one;                      // 0x08 [O]; [U] drawRect4 stores 1.0 (the Q coordinate)
    float pad;                      // 0x0C [O]
    unsigned int r;                 // 0x10 [O]; [U] drawRect4/drawLine store (int)(colour.R * 255)
    unsigned int g;                 // 0x14 [O]; [U] (int)(colour.G * 255)
    unsigned int b;                 // 0x18 [O]; [U] (int)(colour.B * 255)
    unsigned int a;                 // 0x1C [O]; [U] (int)(colour.A * 128)
    t4Vector p;                     // 0x20 [O]; [U] every method stores the position (sqc2/sq), w = 1

    tBxVertex() {}                  // [O] tBxVertex::tBxVertex(); [R] the empty construction loops above
};

CHECK_OFFSET(tBxVertex, u, 0x00);
CHECK_OFFSET(tBxVertex, v, 0x04);
CHECK_OFFSET(tBxVertex, one, 0x08);
CHECK_OFFSET(tBxVertex, pad, 0x0C);
CHECK_OFFSET(tBxVertex, r, 0x10);
CHECK_OFFSET(tBxVertex, g, 0x14);
CHECK_OFFSET(tBxVertex, b, 0x18);
CHECK_OFFSET(tBxVertex, a, 0x1C);
CHECK_OFFSET(tBxVertex, p, 0x20);
CHECK_SIZE(tBxVertex, 0x30);

// Fills in a vertex (name ours). The GS takes an alpha of 128 as opaque.
inline void SetVertex(tBxVertex& vertex, float u, float v, const tARGB& colour, const t4Vector& p)
{
    vertex.r = (int)(colour.R * 255.0f);
    vertex.g = (int)(colour.G * 255.0f);
    vertex.b = (int)(colour.B * 255.0f);
    vertex.a = (int)(colour.A * 128.0f);
    vertex.one = 1.0f;
    vertex.p = p;
    vertex.u = u;
    vertex.v = v;
}
// The same for a vertex of an array, by its index.
inline void SetVertex(tBxVertex* vertices, int i, float u, float v, const tARGB& colour, const t4Vector& p)
{
    SetVertex(vertices[i], u, v, colour, p);
}

// A screen rectangle (On Tour tRect, 0x10).
struct tRect {
    float X;                        // 0x0 [O]; [U] left edge (lwc1 0x0)
    float Y;                        // 0x4 [O]; [U] top edge
    float W;                        // 0x8 [O]; [U] right = X + W
    float H;                        // 0xC [O]; [U] bottom = Y + H

    tRect() {}
    tRect(float ix, float iy, float iw, float ih) { X = ix; Y = iy; W = iw; H = ih; }
};

CHECK_OFFSET(tRect, X, 0x0);
CHECK_OFFSET(tRect, Y, 0x4);
CHECK_OFFSET(tRect, W, 0x8);
CHECK_OFFSET(tRect, H, 0xC);
CHECK_SIZE(tRect, 0x10);

struct t4Vector;

struct c2DRender {
    // no members ([O] On Tour size 0x1; [R] cMemMan_alloc(1, "2DRender"))

    void drawRect(tBxVertex* verts, float* rect);
    void drawRotRect(tBxVertex* verts, float* rect);
    void drawRect1(tBxVertex* verts, float* rect, float* mat);
    void drawRotRect1(tBxVertex* verts, float* rect, float* mat);
    void drawRect2(tBxVertex* vtx, float* rect, float* uv);
    void drawRotRect2(tBxVertex* vtx, float* rect, float* uv);
    void drawRect3(tBxVertex* vtx, float* rect, float* uv, float* mat);
    void drawRotRect3(tBxVertex* vtx, float* rect, float* uv, float* mat);
    void drawRect(const t2Vector& topLeft, const t2Vector& bottomRight, const tARGB& colour, float z);
    void drawLine(t4Vector* start, t4Vector* end, float* col);
};

CHECK_SIZE(c2DRender, 0x1);

#endif /* RENDER_2DRENDER_H */
