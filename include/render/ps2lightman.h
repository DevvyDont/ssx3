#ifndef RENDER_PS2LIGHTMAN_H
#define RENDER_PS2LIGHTMAN_H
#pragma interface

// cPS2LightMan: the light manager (cLightMan::TheLightMan): an array of light instances, the first n static (from the
// world's light records) followed by 50 dynamic slots handed out per frame. Size 0x14: [R] cLightMan::construct
// (cLightMan_construct__Fv, render/ps2lightman) does cMemMan_alloc(0x14, "LightMan") + the cLightMan ctor
// cLightMan_cLightMan__FP12cPSPLightMan (vtable cLightMan_vtbl, stores TheLightMan), then stores cPS2LightMan_vtbl (the
// inline cPS2LightMan ctor). Destructors cPS2LightMan__cPS2LightMan__FPv (slot 1; retail's implicit destructor, kept
// as C) -> _$_9cLightMan (restores cLightMan_vtbl, clears TheLightMan).
// Base: cLightMan (On Tour 0x4: vptr only). On Tour has cPSPLightMan in between (its PSP implementation); retail keeps
// that name only in the base ctor's symbol. The vptr is at 0x0 because cLightMan has no data.
// Virtuals: cPS2LightMan_vtbl fills cLightMan's 15 slots in its order (render/lightman.h): 1 the destructor,
// 2 GetLightObj, 3 Init, 4 Purge, 5 CreateLights, 6 ResetDynamicLights, 7 GetDynamicLight, 8 SetAmbient (empty),
// 9-12 CreateAmbient / Directional / Point / Spot (render/ps2lightman), 13-15 LoadLight / SetChannel / ClearChannel
// (empty).
// Instance global: cLightMan_TheLightMan (gp+0x2A9C) = cLightMan::TheLightMan, returned by cLightMan_getTheLightMan.
//
// Members: [O] On Tour's cPSPLightMan (0x18: m_iStartDynLight 4, m_iDynLight 8, m_iMaxLights 0xC, m_pLights 0x10,
// m_iHighWaterLightCount 0x14); retail has no high-water count and a different order, so each member is placed by
// [R] Init (cPS2LightMan_Init) and [U] the accessors.

#include "layout.h"
#include "vtable.h"
#include "render/lightman.h"

struct tLightRecord;

// How a light falls off with distance (tLightRecord::m_cDecayRate, the decay argument of cLightInst_CreatePoint /
// CreateSpot). [O] On Tour's enum eLightDecay (cLightInst::m_decayType; getIntensityInv(float, int decayRate)), names
// and values; [U] retail fits: getFalloffIntensity falls off as 1/d, 1/d^2, 1/d^3 and getIntensityInv ramps as x, x^2,
// x^3 for DECAY_LINEAR, DECAY_EXPONENTIAL2, DECAY_EXPONENTIAL3.
enum eLightDecay {
    DECAY_NONE = 0, DECAY_LINEAR = 1, DECAY_EXPONENTIAL2 = 2, DECAY_EXPONENTIAL3 = 3, NUMDECAYTYPES = 4
};

class cPS2LightMan : public cLightMan {
public:
    // 0x00: cLightMan's vptr
    cLightInst* m_pLights;           // 0x04 [O] (the lights themselves, 4 bytes each); [R] Init: = new((n + 50) * 4);
                                     //      [U] GetLightObj returns &m_pLights[i]; Purge frees it; CreateLights /
                                     //      Create* index it
    int m_iStartDynLight;            // 0x08 [O]; [R] Init: = n (the static light count); [U] GetDynamicLight adds it
    int m_iDynLight;                 // 0x0C [O]; [R] Init: = 0; [U] ResetDynamicLights = 0, GetDynamicLight post-increments it
    int m_iMaxLights;                // 0x10 [O]; [R] Init: = n + 50

    cPS2LightMan() {}

    // Methods bound to their retail symbols by asm labels.
    virtual cLightInst* GetLightObj(int index) __asm__("cPS2LightMan_GetLightObj__FPvi");
    virtual void Init(int numLights) __asm__("cPS2LightMan_Init");
    virtual void Purge() __asm__("cPS2LightMan_Purge");
    virtual void CreateLights(tLightRecord* lights, int n, int base) __asm__("cPS2LightMan_CreateLights");
    virtual void ResetDynamicLights() __asm__("cPS2LightMan_ResetDynamicLights__FPv");
    virtual int GetDynamicLight() __asm__("cPS2LightMan_GetDynamicLight");
    virtual void SetAmbient(const tARGB& ambient) __asm__("cPS2LightMan_SetAmbient__FPv");
    virtual void CreateAmbient(int light, int colour, float intensity) __asm__("cPS2LightMan_CreateAmbient");
    virtual void CreateDirectional(int light, int colour, int dir, float intensity)
        __asm__("cPS2LightMan_CreateDirectional");
    virtual void CreatePoint(int light, int colour, int pos, float intensity, int decay)
        __asm__("cPS2LightMan_CreatePoint");
    virtual void CreateSpot(int light, int colour, int pos, int dir, float x, float y, int decay, float z)
        __asm__("cPS2LightMan_CreateSpot");
    virtual void LoadLight(int index, int id) __asm__("cPS2LightMan_LoadLight__FPv");
    virtual void SetChannel(int channel, int mask) __asm__("cPS2LightMan_SetChannel__FPv");
    virtual void ClearChannel(int channel) __asm__("cPS2LightMan_ClearChannel__FPv");
};
RETAIL_VTABLE_ALIAS("_vt$12cPS2LightMan", "cPS2LightMan_vtbl")

CHECK_OFFSET(cPS2LightMan, m_pLights, 0x04);
CHECK_OFFSET(cPS2LightMan, m_iStartDynLight, 0x08);
CHECK_OFFSET(cPS2LightMan, m_iDynLight, 0x0C);
CHECK_OFFSET(cPS2LightMan, m_iMaxLights, 0x10);
CHECK_SIZE(cPS2LightMan, 0x14);

void cPS2LightMan__cPS2LightMan(void* vself, int flags) __asm__("cPS2LightMan__cPS2LightMan__FPv");

#endif /* RENDER_PS2LIGHTMAN_H */
