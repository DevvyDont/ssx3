#ifndef RENDER_SIMPLETUBE_H
#define RENDER_SIMPLETUBE_H
#pragma interface

// cSimpleTube: a segmented tube (a ribbon strip with sides) drawn through a chain of points - the flex rails' and flex
// bridges' "Tube" (cFlexRailNode::Tube, object/flexrailnode.h +0x58; cFlexBridgeNode's ctors build one with
// NumNodes * 8 - 9 segments). The 262 vertices it draws are static and shared by every tube (cSimpleTube_m_vertices, filled once
// by the first ctor; updateColours refreshes their colour from the tube colour statics cTube_m_R..E8, On Tour
// cTube::m_R/G/B); render rebuilds them from the points and draws two strips through graphics slots 71 and 73.
// EA's source file is unknown (the preview's assert strings do not name it); On Tour compiles it in
// render/all_in_one_render.cpp and retail keeps it in splat unit render/simpletube (0x00372520 ctor .. 0x003726C8
// render), plus setPosition (cSimpleTube_setPosition) in render/all_in_one_render, hence render/.
//
// Size 0xC: [R] cFlexBridgeNode's two ctors do new (0xC, "Tube") cSimpleTube(segments)
// (src/object/flexbridgenode.cpp); the ctor writes 0x0-0x8. On Tour: 0xC, same offsets.
// Base: cTube (slot 2 cTube_update__FPv is shared with cTube_vtbl), itself a cVisualEffect (vptr only, statics only;
// the inline base destructors leave cVisualEffect_vtbl: cTube's own vtable store is dead).
// g++ 2.95 puts the vptr at 0x0 (the first class with virtuals has no data). Vtable cSimpleTube_vtbl (0x00493068,
// 5 slots): 1 dtor _$_11cSimpleTube, 2 update cTube_update__FPv (calls updateColours), 3 render
// cSimpleTube_render, 4 deferredRender cVisualEffect_deferredRender__FPv, 5 setPosition cSimpleTube_setPosition.
//
// A real class (g++'s vptr bound to cSimpleTube_vtbl by the equate below). Evidence tags:
//   [R] retail ctor cSimpleTube_cSimpleTube, dtor _$_11cSimpleTube and the 0xC allocation;
//   [P] none (no paired methods, no inline accessors);
//   [U] how retail code uses the field;
//   [O] SSX On Tour's DWARF (class cSimpleTube 0xC: m_numSegments 0x4, m_positions 0x8; static m_vertices[262],
//       m_initialized; setPosition(int id, t4Vector& position)).

#include "layout.h"
#include "vtable.h"
#include "bx/math3d.h"
#include "visualfx/visualeffectsman.h"   /* cTube */
#include "render/2drender.h"

struct cSimpleTube : cTube {
    // cTube / cVisualEffect (vptr only): the vptr 0x0 [R] cSimpleTube_vtbl (ctor; dtor, after which the inline base
    //   destructors store cVisualEffect_vtbl)
    int m_numSegments;              // 0x4 [O]; [R] the ctor stores its count argument; [U] render: the strips use
                                    //     m_numSegments + 1 points (m_positions[0 .. m_numSegments])
    t4Vector* m_positions;          // 0x8 [O]; [R] ctor 0; [U] the dtor frees it (cMemMan_free) when set, render reads
                                    //     the points (lq), setPosition (cSimpleTube_setPosition) stores m_positions[id]

    // Methods bound to their retail symbols by asm labels; the virtuals in cSimpleTube_vtbl's slot order (2 is
    // cTube's update, 4 cVisualEffect's deferredRender).
    cSimpleTube(int numSegments) __asm__("cSimpleTube_cSimpleTube");
    virtual ~cSimpleTube();                                                         // 1
    virtual void render() __asm__("cSimpleTube_render");                            // 3
    virtual void setPosition(int index, t4Vector& src) __asm__("cSimpleTube_setPosition"); // 5
    void* updateColours() __asm__("cSimpleTube_updateColours");

    static int m_initialized __asm__("cSimpleTube_m_initialized");
    static tBxVertex m_vertices[] __asm__("cSimpleTube_m_vertices");
};

CHECK_OFFSET(cSimpleTube, m_numSegments, 0x4);
CHECK_OFFSET(cSimpleTube, m_positions, 0x8);
CHECK_SIZE(cSimpleTube, 0xC);
RETAIL_VTABLE_ALIAS("_vt$11cSimpleTube", "cSimpleTube_vtbl")

#endif /* RENDER_SIMPLETUBE_H */
