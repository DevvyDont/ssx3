#include "common.h"
#include "vu0.h"
#include "render/bezierman.h"
#include "visualfx/snowbox.h"
#include "render/graphicsman.h"
#include "visualfx/visualeffectsman.h"
#include "visualfx/transitionman.h"
#include "render/2drender.h"
#include "render/simpletube.h"
#include "render/ps2gridmesh.h"
#include "render/particle.h"
#include "render/ps2bezierman.h"
#include "render/ps2graphicsman.h"
#include "bx/mathconst.h"
#include "bx/memory.h"

extern "C" void* cSimpleTube_updateColours(cSimpleTube* self);

//100%
INCLUDE_ASM("render/simpletube", cTube_update__FPv);
#ifdef SKIP_ASM
/**
 * Updates a tube effect for the frame: refreshes the shared tube vertex colours (cSimpleTube_updateColours).
 *
 * It is the update slot (slot 2) of both tube vtables, cTube_vtbl (the 4-byte "Tube" effect) and cSimpleTube_vtbl (the
 * segmented tube built by cSimpleTube_cSimpleTube). @p self is only passed on.
 */
void cTube::update()
{
    ((cSimpleTube*)this)->updateColours();
}
#endif

//100%
INCLUDE_ASM("render/simpletube", cSimpleTube_cSimpleTube);
#ifdef SKIP_ASM
/**
 * Constructs a segmented tube effect with @p numSegments segments and, the first time, fills the shared tube vertex
 * array.
 *
 * g++ installs cSimpleTube_vtbl; the tube starts with no point array. While the flag cSimpleTube::m_initialized is
 * clear it sets up all 262 shared vertices of cSimpleTube::m_vertices: alpha 0xFF, red/green/blue from the tube colour
 * cTube::m_R, cTube::m_G and cTube::m_B, position x 0, z 1 and w 0, and y alternating 0 (even) and 1 (odd); then sets
 * the flag. cFlexBridgeNode's constructors build one (0xC bytes, "Tube") with NumNodes * 8 - 9 segments.
 *
 * @param numSegments  the number of segments
 */
cSimpleTube::cSimpleTube(int numSegments) : m_numSegments(numSegments), m_positions(0)
{
    int i;
    if (cSimpleTube::m_initialized == 0) {
        tBxVertex* vertex = cSimpleTube::m_vertices;
        for (i = 0; i < 262; i++, vertex++) {
            vertex->a = 0xFF;
            vertex->r = cTube::m_R;
            vertex->g = cTube::m_G;
            vertex->b = cTube::m_B;
            vertex->one = 1.0f;
            vertex->pad = 0.0f;
            vertex->u = 0.0f;
            if (i & 1) {
                vertex->v = 1.0f;
            } else {
                vertex->v = 0.0f;
            }
        }
        cSimpleTube::m_initialized = 1;
    }
}
#endif

//100%
INCLUDE_ASM("render/simpletube", cSimpleTube_updateColours);
#ifdef SKIP_ASM
extern float cSimpleTube_updateColours_r;
extern float cSimpleTube_updateColours_g;
extern float cSimpleTube_updateColours_b;

/**
 * Refreshes the colour of the 262 shared tube vertices (cSimpleTube::m_vertices) when the tube colour has changed.
 *
 * Compares the cached floats cSimpleTube_updateColours_r, cSimpleTube_updateColours_g and cSimpleTube_updateColours_b
 * with the tube colour ints cTube::m_R, cTube::m_G and cTube::m_B; if any differs, it writes the three ints into every
 * vertex's r, g and b and caches the new values as floats. @p self is not used. Called by cTube_update.
 *
 * @return nothing meaningful: declared as returning void* but falls off the end without a return value
 */
void* cSimpleTube::updateColours()
{
    if (cSimpleTube_updateColours_r != (float)cTube::m_R || cSimpleTube_updateColours_g != (float)cTube::m_G
        || cSimpleTube_updateColours_b != (float)cTube::m_B) {
        int i;
        for (i = 0; i < 262; i++) {
            tBxVertex* vertex = &cSimpleTube::m_vertices[i];
            vertex->r = cTube::m_R;
            vertex->g = cTube::m_G;
            vertex->b = cTube::m_B;
        }
        cSimpleTube_updateColours_r = (float)cTube::m_R;
        cSimpleTube_updateColours_g = (float)cTube::m_G;
        cSimpleTube_updateColours_b = (float)cTube::m_B;
    }
#ifdef HOST
    return 0; // retail returns no value here ($v0 holds a leftover)
#endif /* HOST */
}
#endif

//100%
INCLUDE_ASM("render/simpletube", _$_11cSimpleTube);
#ifdef SKIP_ASM
/**
 * Destroys a segmented tube effect: frees its point array and the object itself when asked.
 *
 * g++ re-installs cSimpleTube_vtbl; the point array is freed with cMemMan_free when it is set; the inline base
 * destructors then install cVisualEffect_vtbl and free the object when asked. Slot 1 of cSimpleTube_vtbl.
 */
cSimpleTube::~cSimpleTube()
{
    if (m_positions != 0) {
        cMemMan_free(m_positions);
    }
}
#endif

//100%
INCLUDE_ASM("render/simpletube", cSimpleTube_render);
#ifdef SKIP_ASM
/**
 * Draws a segmented tube effect: a ribbon of two tilted sides along its points, then a line strip along the points.
 *
 * Does nothing while the tube enable flag cTube::m_Enable is 0. The direction is the normalised vector from point 0 to
 * point n (n = m_numSegments, the points m_positions); the side vector is the normalised cross product of it with
 * t4vect_ZAxis scaled by the width cTube::m_ScaleWidth, and both it and its negation are lowered along Z by the height
 * cTube::m_ScaleHeight. For each of the n + 1 points it fills four of the shared vertices cSimpleTube::m_vertices:
 * point + negated side and the point for the first strip, the point and point + side for the second; two extra
 * vertices copy their neighbours so the two strips join in one degenerate tri strip.
 *
 * Pushes a copy of the current draw state and loads sDrawState_s_defaultDrawState, draws 4 * (n + 1) + 2 vertices
 * through cGraphicsMan_TheGraphicsMan's virtual slot 71 (cPS2GraphicsMan_RenderTriStrip), then copies the points into
 * the first n + 1 vertices and draws them through slot 73 (cPS2GraphicsMan_RenderLineStrip, a line strip), and pops the draw state. Slot
 * 3 (render) of cSimpleTube_vtbl.
 */
void cSimpleTube::render()
{
    if (cTube::m_Enable == 0) {
        return;
    }
    t4Vector dir = Vec4Normalize(Vec4Sub(m_positions[m_numSegments], m_positions[0]));
    t4Vector sideOffset = Vec4Scale(Vec4Normalize(Vec3Cross(dir, t4vect_ZAxis)), cTube::m_ScaleWidth);
    t4Vector otherSideOffset = Vec4Scale(sideOffset, -1.0f);
    Vec4SubInPlaceSplit(sideOffset, Vec4Scale(t4vect_ZAxis, cTube::m_ScaleHeight));
    Vec4SubInPlaceSplit(otherSideOffset, Vec4Scale(t4vect_ZAxis, cTube::m_ScaleHeight));
    for (int i = 0; i < m_numSegments + 1; i++) {
        cSimpleTube::m_vertices[2 * i].p = Vec4Add(m_positions[i], otherSideOffset);
        cSimpleTube::m_vertices[2 * i + 1].p = m_positions[i];
        cSimpleTube::m_vertices[2 * (i + m_numSegments + 2)].p = m_positions[i];
        cSimpleTube::m_vertices[((m_numSegments + i) << 1) + 5].p = Vec4Add(m_positions[i], sideOffset);
    }
    cSimpleTube::m_vertices[2 * m_numSegments + 2] = cSimpleTube::m_vertices[2 * m_numSegments + 1];
    cSimpleTube::m_vertices[2 * m_numSegments + 3] = cSimpleTube::m_vertices[2 * m_numSegments + 4];
    cPS2GraphicsMan* ctx = cGraphicsMan_TheGraphicsMan;
    ctx->m_pCurrentDrawState[1] = ctx->m_pCurrentDrawState[0];
    ctx->m_pCurrentDrawState++;
    *ctx->m_pCurrentDrawState = sDrawState::s_defaultDrawState;
    ctx->RenderTriStrip(((m_numSegments + 1) << 2) | 2, cSimpleTube::m_vertices, 0);
    for (int i = 0; i < m_numSegments + 1; i++) {
        cSimpleTube::m_vertices[i].p = m_positions[i];
    }
    ctx->RenderLineStrip(m_numSegments + 1, cSimpleTube::m_vertices, 0);
    ctx->m_pCurrentDrawState--;
}
#endif

//100%
INCLUDE_ASM("render/simpletube", cPathArrow_cPathArrow);
#ifdef SKIP_ASM
struct sPtVert_2AA0 {
    float x;        // 0x0
    float y;        // 0x4
    float z;        // 0x8
    int w;          // 0xC
    int r;          // 0x10
    int g;          // 0x14
    int b;          // 0x18
    int a;          // 0x1C
    char pad[0x10];
};
extern sPtVert_2AA0 cPathArrow_m_vertices[];

/**
 * Constructs the path-arrow visual effect and, the first time, fills its 8 shared vertices.
 *
 * While the flag cPathArrow::m_initialized is clear it sets each of the 8 vertices of cPathArrow_m_vertices to
 * red/green/blue/alpha cPathArrow::m_R, cPathArrow::m_G, cPathArrow::m_B and cPathArrow::m_A, z 1 and x, y, w 0, then
 * sets the flag. cPS2VisualEffectsMan_cPS2VisualEffectsMan allocates it (4 bytes, "PathArrow") as its object 16.
 */
cPathArrow::cPathArrow()
{
    int i;
    if (cPathArrow::m_initialized == 0) {
        for (i = 0; i < 8; i++) {
            cPathArrow_m_vertices[i].a = cPathArrow::m_A;
            cPathArrow_m_vertices[i].r = cPathArrow::m_R;
            cPathArrow_m_vertices[i].g = cPathArrow::m_G;
            cPathArrow_m_vertices[i].b = cPathArrow::m_B;
            cPathArrow_m_vertices[i].z = 1.0f;
            cPathArrow_m_vertices[i].w = 0;
            cPathArrow_m_vertices[i].x = 0.0f;
            cPathArrow_m_vertices[i].y = 0.0f;
        }
        cPathArrow::m_initialized = 1;
    }
}
#endif
