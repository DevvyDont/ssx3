#include "vtable.h"
#include "world/wctag.h"
#include "common.h"
#include "vu0.h"
#include "object/effectmodifier.h"
#include "bx/math3d.h"
#include "object/movenode.h"
#include "world/instancerecord.h"
#include "replay/frameptr.h"
#include "object/skybox.h"
#include "object/flexbridgenode.h"
#include "object/physicsmodifier.h"
#include "render/ps2graphicsman.h"
#include "object/transformmodifier.h"
#include "render/graphicsman.h"
#include "placementnew.h"
#include "object/rollermodifier.h"
#include "bx/mathconst.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "util/objectinterface.h"
#include "visualfx/visualeffectsman.h"
#include "object/splinemodifier.h"
#include "object/multisplinemodifier.h"
#include "object/parentmodifier.h"
#include "object/magnetmodifier.h"
#include "object/avasplinemodifier.h"
#include "object/boostmodifier.h"

//100%
INCLUDE_ASM("object/skybox", cSkyBox_cSkyBox__FPv);
#ifdef SKIP_ASM
#if RETAIL_VTABLES
/**
 * Constructs the sky box: no section and no sky instance yet.
 *
 * Stores cSkyBox_vtbl (+0xC), clears the list links (+0x4, +0x8), sets the section id (+0x10) to -1 and the sky
 * instance (+0x14) to 0. cGame_load allocates it (0x18 bytes, "SkyBox").
 *
 * @return the constructed sky box (self)
 */
void* cSkyBox_cSkyBox(void* vself)
{
    cSkyBox* self = (cSkyBox*)vself;
    VPTR_OF(cObjNode, self) = cSkyBox_vtbl;
    self->m_iSectionID = -1;
    self->Next = 0;
    self->Prev = 0;
    self->m_pInstanceSky = 0;
    return ((void*)self);
}
#else
/**
 * Constructs the sky box: no section (-1) and no sky instance yet; cObjNode's constructor clears the list links.
 */
cSkyBox::cSkyBox() : m_iSectionID(-1), m_pInstanceSky(0)
{
}
#endif /* RETAIL_VTABLES */
#endif
#if !RETAIL_VTABLES
/**
 * Host build: retail's constructor under its C name, for the C caller (cGame_load's sky box).
 *
 * @param vself  the memory to build the sky box in
 * @return the sky box (@p vself)
 */
void* cSkyBox_cSkyBox(void* vself)
{
    return new (vself) cSkyBox;
}
#endif /* !RETAIL_VTABLES */

//100%
INCLUDE_ASM("object/skybox", _$_7cSkyBox);
#ifdef SKIP_ASM
/**
 * Destroys the sky box; it owns nothing of its own, so its cObjNode part does the work (it takes the node out of its
 * render bucket) and frees it when asked.
 */
cSkyBox::~cSkyBox()
{
}
#endif

//100%
INCLUDE_ASM("object/skybox", cSkyBox_render);
#ifdef SKIP_ASM
// PORT: cObjectInterface_getCurrentCameraNum is defined returning void*, but its value is the rider index passed to cObjectInterface_getCameraPosition(int).
extern "C" int cObjectInterface_getCurrentCameraNum_i() __asm__("cObjectInterface_getCurrentCameraNum");



// Words 0 and 1 of sDrawState::m_bitGroups as the bit-fields cSkyBox::render stores.
struct sRS_53B10 {
    unsigned int f0lo : 2;
    unsigned int f0b : 2;
    unsigned int f0hi : 28;
    unsigned int f4lo : 12;
    unsigned int alpha : 8;
    unsigned int zmode : 2;
    unsigned int zon : 1;
    unsigned int blendm : 2;
    unsigned int f4hi : 7;
};

static inline void SetZOn_53B10(sRS_53B10* r, int v) { r->zon = v; }
static inline void SetBlendM_53B10(sRS_53B10* r, int v) { r->blendm = v; }
static inline void SetZMode_53B10(sRS_53B10* r, int v) { r->zmode = v; }
static inline void SetAlpha_53B10(sRS_53B10* r, int v) { r->alpha = v; }

/**
 * Draws the sky box instance around the current view's position with its own draw state.
 *
 * Skipped when the "Disable Sky Box" debug toggle (cRenderToggles::m_DisableSkyBox) is set or there is no sky instance
 * (+0x14, On Tour m_pInstanceSky). Pushes a copy of the draw state with the blend field (bits 5-9 of word 8) cleared,
 * zon 1, blendm 2, zmode 0 and alpha 0x14, sets bit 2 and clears bit 1 of the record's flags, and draws
 * through the graphics manager's slot 95 with an identity matrix moved to the current view's position
 * (cObjectInterface_getCameraPosition) and flags 0x5420. Then pops the state and writes the saved blend bits back.
 */
void cSkyBox::render()
{
    if (cRenderToggles::m_DisableSkyBox != 0)
        return;
    cPS2GraphicsMan* ctx = cGraphicsMan_TheGraphicsMan;
    if (m_pInstanceSky == 0)
        return;
    t4Matrix skyMatrix;
    Mat4CopyVolatile(&skyMatrix, &t4mat_Identity);
    t4Vector pos = *(t4Vector*)cObjectInterface_getCameraPosition(cObjectInterface_getCurrentCameraNum_i());
    *(t4Vector*)&((float*)&skyMatrix.row[0])[12] = pos;
    ctx->m_pCurrentDrawState[1] = ctx->m_pCurrentDrawState[0];
    sDrawState* drawState = ctx->m_pCurrentDrawState;
    ctx->m_pCurrentDrawState = drawState + 1;
    int stateFlags = drawState[1].m_bitGroups[2];
    drawState[1].m_bitGroups[2] = stateFlags & ~0x3E0;
    int old = (unsigned int)(stateFlags & 0x3E0) >> 5;
    ((sRS_53B10*)ctx->m_pCurrentDrawState)->f0b = 3;
    SetZOn_53B10(((sRS_53B10*)ctx->m_pCurrentDrawState), 1);
    SetBlendM_53B10(((sRS_53B10*)ctx->m_pCurrentDrawState), 2);
    SetZMode_53B10(((sRS_53B10*)ctx->m_pCurrentDrawState), 0);
    SetAlpha_53B10(((sRS_53B10*)ctx->m_pCurrentDrawState), 20);
    tInstanceRecord* skyInstance = m_pInstanceSky;
    if (((char*)skyInstance) != 0)
    {
        skyInstance->m_iFlags = ((unsigned int)skyInstance->m_iFlags & ~2u) | 4;
        tInstanceRecord* instToDraw = m_pInstanceSky;
        ctx->RenderModel(instToDraw, instToDraw->m_Model->m_MaterialBlock, skyMatrix, 1.0f, 0, (const t4Matrix*)(0), 21536);
    }
    sDrawState* topDrawState = ctx->m_pCurrentDrawState;
    ctx->m_pCurrentDrawState = topDrawState - 1;
    unsigned int* pf = &topDrawState[-1].m_bitGroups[2];
    *pf = ((int)*pf & ~0x3E0) | (old << 5);
}
#endif

//100%
INCLUDE_ASM("object/skybox", cSkyBox_setSection);
#ifdef SKIP_ASM
struct sMbTrackEntry3CF0 {
    char pad_0x0[0x26];
    short count;            // 0x26
    char pad_0x28[0x30];
};

struct sMbTrackTable3CF0 {
    char pad_0x0[0x14];
    sMbTrackEntry3CF0* entries; // 0x14
};

struct sMbModelSet3CF0 {
    char pad_0x0[0x1C];
    unsigned int* refs;     // 0x1C
};

struct sMbWorld3CF0 {
    sMbTrackTable3CF0* table;   // 0x0
    int field_0x4;
    sMbModelSet3CF0** sets;     // 0x8
};


static inline void* refToPtr3CF0(unsigned int p)
{
    return (void*)(p << 2);
}

struct sMbModelRef3CF0 {
    unsigned int id;

    void* get(sMbWorld3CF0* w)
    {
        sMbModelSet3CF0* set = w->sets[id & 0xFF];
        if (set == 0) {
            return 0;
        }
        unsigned int p = WC_TAG_LOC(set->refs[id >> 8]);
        if (p == 0) {
            return 0;
        }
        return refToPtr3CF0(p);
    }
};

/**
 * Points the sky box at a world section's sky instance.
 *
 * Stores id as the section (+0x10). A negative id resets the sky box (cSkyBox_reset); otherwise, when the world's
 * section table has entries for it, the sky instance (+0x14) becomes record 0 of that section's resource set.
 *
 * @param id  world section id, or negative for none
 */
void cSkyBox::setSection(int id)
{
    m_iSectionID = id;
    if (id < 0) {
        reset();
        return;
    }
    sMbWorld3CF0* w = *(sMbWorld3CF0**)cObjectInterface_getWorld();
    if (w->table->entries[id].count > 0) {
        sMbModelRef3CF0 ref;
        ref.id = id & 0xFF;
        m_pInstanceSky = (tInstanceRecord*)ref.get(w);
    }
}
#endif

//100%
INCLUDE_ASM("object/skybox", cSkyBox_reset__FPv);
#ifdef SKIP_ASM
/**
 * Resets the sky box: section -1 (+0x10) and no sky instance (+0x14).
 *
 * @return -1 (left over from the store; callers ignore it)
 */
int cSkyBox::reset()
{
    int invalid = -1;
    m_pInstanceSky = 0;
    m_iSectionID = invalid;
    return invalid;
}
#endif
