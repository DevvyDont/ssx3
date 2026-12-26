#ifndef VISUALFX_AIVISUALEFFECTSMAN_H
#define VISUALFX_AIVISUALEFFECTSMAN_H
#pragma interface

// cAIVisualEffectsMan: the effects that go on by themselves, which is the avalanche. The names are EA's
// (docs/classes/visualeffectsman.md).

#include "layout.h"
#include "vtable.h"
#include "visualfx/renderstateman.h" /* eRenderStateQueryId */
#include "bx/memman.h"                  // __builtin_delete (the destructors' delete)

struct cAvalanche;
struct cVisualEffectsMan;

struct cAIVisualEffectsMan {
    cAvalanche* m_Avalanche;            // 0x0

    cAIVisualEffectsMan();

    // The virtuals, in retail slot order (cAIVisualEffectsMan_vtbl: the destructor, 2 x __pure_virtual).
    virtual ~cAIVisualEffectsMan() {}
    virtual void update() = 0;
    virtual void render() = 0;
    void commonUpdate(eRenderStateQueryId query);
};

CHECK_OFFSET(cAIVisualEffectsMan, m_Avalanche, 0x0);
CHECK_SIZE(cAIVisualEffectsMan, 0x8);
RETAIL_VTABLE_ALIAS("_vt$19cAIVisualEffectsMan", "cAIVisualEffectsMan_vtbl")

// cPS2AIVisualEffectsMan: the PS2 platform class; adds no members.
struct cPS2AIVisualEffectsMan : cAIVisualEffectsMan {

    cPS2AIVisualEffectsMan();

    // The cAIVisualEffectsMan virtuals it implements (cPS2AIVisualEffectsMan_vtbl slots 1-3).
    virtual ~cPS2AIVisualEffectsMan();
    virtual void update();
    virtual void render();
};

CHECK_SIZE(cPS2AIVisualEffectsMan, 0x8);
RETAIL_VTABLE_ALIAS("_vt$22cPS2AIVisualEffectsMan", "cPS2AIVisualEffectsMan_vtbl")

extern cAIVisualEffectsMan* gAIVisualEffectsMan;
extern cVisualEffectsMan* gVisualEffectsMan;
extern void* cAIVisualEffectsMan_vtbl[];

struct cAIVisualEffectsMan;
extern "C" cAIVisualEffectsMan* cAIVisualEffectsMan_construct();

#endif /* VISUALFX_AIVISUALEFFECTSMAN_H */
