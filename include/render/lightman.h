#ifndef RENDER_LIGHTMAN_H
#define RENDER_LIGHTMAN_H
#pragma interface

// cLightInst: one light of the light manager (cPS2LightMan::m_pLights, render/ps2lightman.h) - on the PS2 only a
// handle on the world light record it was created from. The manager allocates them as one array and hands them out
// by index (GetLightObj); cPS2LightMan_CreateLights points each at its tLightRecord (visualfx/worldlightman.h) and then
// calls the cLightInst creator for the record's type, but all four creators are empty on the PS2.
// EA's source: render/lightman.cpp (the unit that holds the creators; no preview assert path).
//
// Size 0x4: [R] cPS2LightMan_Init allocates the array as operator new((n + 50) * 4, "LightInst") and
// cPS2LightMan_GetLightObj returns m_pLights + index * 4 (the July 2003 preview's out-of-line Init__12cPS2LightMani /
// GetLightObj__12cPS2LightMani do the same, tag "LightInst"). [O] On Tour's cPSPLightMan has `cLightInst* m_pLights`
// and `cLightInst* GetLightObj(int)`, so the array holds the objects themselves (4 bytes each), not pointers.
// [O] On Tour's cLightInst is 0x40 (m_dir, m_type, m_pos, m_intensity, m_colour, m_decayType, m_angle, m_dropoff,
// _pad), the state its PSP creators fill; retail's creators are empty, so none of those members exist here.
// No vtable, no base class. A FLAT layout, like main/game.h.
//
// cLightMan: the abstract light manager - the base of cPS2LightMan (render/ps2lightman.h). It holds no data, only the
// vptr; the light array and counters are the derived class's. cLightMan_TheLightMan (retail gp+0x2A9C; On Tour's
// static cLightMan::TheLightMan) is the singleton: the ctor sets it, the dtor clears it, cLightMan_getTheLightMan
// returns it. cLightMan::construct (retail cLightMan_construct__Fv, render/ps2lightman) creates the PS2 manager:
// `new ("LightMan") cPS2LightMan` (cMemMan_alloc(0x14), the out-of-line base ctor, then the inline derived ctor's
// cPS2LightMan_vtbl store); cSSXApp::init calls it once.
// EA's source path is not in the preview's strings for this file (only ../source/render/ps2lightman.h); the header
// name follows the unit, render/lightman.cpp.
//
// Size 0x4: [O] On Tour's cLightMan is 0x4 (no data members: the vptr); [R] the ctor
// cLightMan_cLightMan__FP12cPSPLightMan and the dtor _$_9cLightMan store cLightMan_vtbl at 0x0 and nothing else;
// cPS2LightMan's own members start at 0x4 (its Init, GetLightObj). A real polymorphic class: g++ 2.95 puts the vptr
// after the own data of the class that first declares virtuals, and cLightMan has none, so it is at 0x0 and the
// derived class's data follows it.
//
// Vtable cLightMan_vtbl (0x004936D8; 8-byte {delta, fn} entries, entry 0 = RTTI), slot names and order [O] On Tour's
// cLightMan / cPSPLightMan, [P] the preview's _vt$9cLightMan (0x461680) and its out-of-line inlines
// (CreateAmbient__9cLightManiRC5tARGBf, LoadLight__9cLightManii, SetChannel__9cLightManii, ClearChannel__9cLightMani),
// as declared below. Slots 2-8 and 10-12 are __pure_virtual in cLightMan_vtbl; cPS2LightMan_vtbl (0x00493650) fills
// all 15. Parameter types are the PS2 implementations' (render/lightman.cpp): the colour, direction and position
// arguments arrive as addresses (On Tour const tARGB& / const t3vect&).

#include "layout.h"
#include "vtable.h"
#include "bx/memman.h" /* __builtin_delete: the deleting destructor */

struct t4Matrix;
struct t4Vector;
struct t4vect;

struct tLightRecord;                 // visualfx/worldlightman.h (0x70 bytes)
struct tARGB;
struct t4Matrix;
struct t4vect;

struct cLightInst {
    tLightRecord* mpRecord;          // 0x0 (ours) [U] cPS2LightMan_CreateLights stores the light's record (`obj[0] =
                                     //     &lights[i]`) before calling the creator; no reader found (cSSXApp::init
                                     //     drops cLightMan_construct's result, and cLightMan_TheLightMan is only
                                     //     touched by the ctor / dtor and cLightMan_getTheLightMan, which nothing
                                     //     calls)

    // Methods bound to their retail symbols by asm labels.
    void CreateAmbient() __asm__("cLightInst_CreateAmbient__FPv");
    void CreateDirectional() __asm__("cLightInst_CreateDirectional__FPv");
    void CreatePoint() __asm__("cLightInst_CreatePoint__FPv");
    void CreateSpot() __asm__("cLightInst_CreateSpot__FPv");
};

CHECK_OFFSET(cLightInst, mpRecord, 0x0);
CHECK_SIZE(cLightInst, 0x4);

class cLightMan {
public:
    cLightMan() __asm__("cLightMan_cLightMan__FP12cPSPLightMan");
    static cLightMan* construct() __asm__("cLightMan_construct__Fv");
    static cLightMan* getTheLightMan() __asm__("cLightMan_getTheLightMan");
    // 0x0: the vptr ([R] the ctor / dtor store cLightMan_vtbl, construct then cPS2LightMan_vtbl)
    virtual ~cLightMan();                                                            // 1
    virtual cLightInst* GetLightObj(int index) = 0;                                  // 2
    virtual void Init(int numLights) = 0;                                            // 3
    virtual void Purge() = 0;                                                        // 4
    virtual void CreateLights(tLightRecord* lights, int n, int base) = 0;            // 5
    virtual void ResetDynamicLights() = 0;                                           // 6
    virtual int GetDynamicLight() = 0;                                               // 7
    virtual void SetAmbient(const tARGB& ambient) = 0;                               // 8
    virtual void CreateAmbient(int light, int colour, float intensity)               // 9 (empty)
        __asm__("cLightMan_CreateAmbient__FPv");
    virtual void CreateDirectional(int light, int colour, int dir, float intensity) = 0;            // 10
    virtual void CreatePoint(int light, int colour, int pos, float intensity, int decay) = 0;       // 11
    virtual void CreateSpot(int light, int colour, int pos, int dir, float x, float y, int decay,   // 12
                            float z) = 0;
    virtual void LoadLight(int index, int id) __asm__("cLightMan_LoadLight__FPv");   // 13 (empty)
    virtual void SetChannel(int channel, int mask) __asm__("cLightMan_SetChannel__FPv"); // 14 (empty)
    virtual void ClearChannel(int channel) __asm__("cLightMan_ClearChannel__FPv");   // 15 (empty)
};
RETAIL_VTABLE_ALIAS("_vt$9cLightMan", "cLightMan_vtbl")

CHECK_SIZE(cLightMan, 0x4);

// The light manager singleton ([O] static cLightMan* TheLightMan).
extern cLightMan* cLightMan_TheLightMan;

extern "C" bool PlayThunder();
extern "C" int tex_reorder4BitBlock(void* self, unsigned char* src, unsigned char* dst);
extern "C" void dma_waitFromScratchpadIdle();
extern "C" void dma_waitToScratchpadIdle();
extern "C" void DoLightningFlash(float flashDistance);
extern "C" void vu0_readDataMemory(void* self, t4vect* dst);
extern "C" void vu0_runProgramWithMatrices(void* self, const t4Matrix* mats);

#endif /* RENDER_LIGHTMAN_H */
