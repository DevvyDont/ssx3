#ifndef VISUALFX_AIVISUALEFFECTSMAN_H
#define VISUALFX_AIVISUALEFFECTSMAN_H
#pragma interface

// cAIVisualEffectsMan: the manager of the AI-driven visual effects, i.e. the avalanche (cAvalanche,
// visualfx/avalanche.h). An abstract base (update and render are pure virtuals, func_00411530) whose ctor makes the
// object the current manager (gAIVisualEffectsMan, returned by aivisualEffectsMan()); cAIVisualEffectsMan_construct builds the
// platform class cPS2AIVisualEffectsMan, which allocates the cAvalanche and forwards update / render to it.
// cGame::load wraps the result in a cAIVisualEffectsObjNode (main/gameobjnodes.h). On Tour also declares
// commonUpdate(eRenderStateQueryId); retail's empty func_002F0388 sits where cVisualEffectsMan's commonUpdate sits
// (right after the ctor), so it is probably that, unreferenced.
// EA's source: d:/ssx/code/source/visualfx/aivisualeffectsman.cpp (July 2003 preview assert strings). Retail
// methods: unit visualfx/aivisualeffectsman (0x002F0360 aivisualEffectsMan .. 0x002F04E0 cPS2AIVisualEffectsMan_render)
// and visualfx/all_in_one_visualfx (0x002F8340, the base dtor).
//
// Sizes: cAIVisualEffectsMan 0x8 and cPS2AIVisualEffectsMan 0x8 (it adds no members): [R] cAIVisualEffectsMan_construct
// does cMemMan_alloc(8, "PS2AIVisualEffectsMan") + cPS2AIVisualEffectsMan_cPS2AIVisualEffectsMan; the ctors write 0x0
// and 0x4. On Tour: cAIVisualEffectsMan 0x8 (m_Avalanche 0x0), cPSPAIVisualEffectsMan 0x8 (no members).
// No base class; g++ 2.95 puts the vptr after the class's data: 0x4. Vtables (3 slots: 1 dtor, 2 update, 3 render):
// cAIVisualEffectsMan_vtbl 0x00487D78 (slots 2 / 3 pure), cPS2AIVisualEffectsMan_vtbl 0x00487D50
// (_$_22cPS2AIVisualEffectsMan, _update, _render).
//
// Real C++ classes (`#pragma interface`; the equates bind g++'s vtable names to the retail tables; the base's inline
// destructor keeps its out-of-line copy cAIVisualEffectsMan__cAIVisualEffectsMan as a C function). Evidence tags:
//   [R] retail ctors cAIVisualEffectsMan_cAIVisualEffectsMan / cPS2AIVisualEffectsMan_cPS2AIVisualEffectsMan, dtors and
//       the 8-byte allocation;
//   [P] tools/layout_xlate.py pairs three cPS2AIVisualEffectsMan methods: 0x0 and 0x4, preview == retail; no inline
//       accessors;
//   [U] how retail code uses the field;
//   [O] SSX On Tour's DWARF (class cAIVisualEffectsMan 0x8: m_Avalanche; cPSPAIVisualEffectsMan).

#include "layout.h"
#include "vtable.h"
#include "bx/memman.h"                  // __builtin_delete (the destructors' delete)

struct cAvalanche;
struct cVisualEffectsMan;


struct cAIVisualEffectsMan {
    cAvalanche* m_Avalanche;            // 0x0 [O]; [R] base ctor 0; the PS2 ctor stores a new 4-byte "Avalanche"
                                        //     (cAvalanche_vtbl + cAvalanche_init)
    // vptr at 0x4: [R] cAIVisualEffectsMan_vtbl (ctor and dtor); [U] cAIVisualEffectsObjNode calls slots 1-3

    cAIVisualEffectsMan() __asm__("cAIVisualEffectsMan_cAIVisualEffectsMan");

    // The virtuals, in retail slot order (cAIVisualEffectsMan_vtbl: the destructor, 2 x __pure_virtual).
    virtual ~cAIVisualEffectsMan() {}
    virtual void update() = 0;
    virtual void render() = 0;
};

CHECK_OFFSET(cAIVisualEffectsMan, m_Avalanche, 0x0);
CHECK_SIZE(cAIVisualEffectsMan, 0x8);
RETAIL_VTABLE_ALIAS("_vt$19cAIVisualEffectsMan", "cAIVisualEffectsMan_vtbl")

// cPS2AIVisualEffectsMan: the PS2 platform class (On Tour's PSP twin is cPSPAIVisualEffectsMan); adds no members.
struct cPS2AIVisualEffectsMan : cAIVisualEffectsMan {
    // inherited (0x0-0x7): m_Avalanche ([R] the ctor stores the new "Avalanche"; [U] update / render call its slots
    // 2 / 3, the dtor its slot 1 (flags 3) when non-null), the vptr (0x4: [R] cPS2AIVisualEffectsMan_vtbl, ctor; dtor,
    // which then stores cAIVisualEffectsMan_vtbl)

    cPS2AIVisualEffectsMan() __asm__("cPS2AIVisualEffectsMan_cPS2AIVisualEffectsMan");

    // The cAIVisualEffectsMan virtuals it implements (cPS2AIVisualEffectsMan_vtbl slots 1-3).
    virtual ~cPS2AIVisualEffectsMan();
    virtual void update() __asm__("cPS2AIVisualEffectsMan_update");
    virtual void render() __asm__("cPS2AIVisualEffectsMan_render");
};

CHECK_SIZE(cPS2AIVisualEffectsMan, 0x8);
RETAIL_VTABLE_ALIAS("_vt$22cPS2AIVisualEffectsMan", "cPS2AIVisualEffectsMan_vtbl")

extern cAIVisualEffectsMan* gAIVisualEffectsMan;
extern cVisualEffectsMan* gVisualEffectsMan;
extern void* cAIVisualEffectsMan_vtbl[];

struct cAIVisualEffectsMan;
extern "C" cAIVisualEffectsMan* cAIVisualEffectsMan_construct();

#endif /* VISUALFX_AIVISUALEFFECTSMAN_H */
