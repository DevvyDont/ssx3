#ifndef RENDER_BEZIERMAN_H
#define RENDER_BEZIERMAN_H
#pragma interface

// cBezierMan: the abstract Bezier patch manager - the base of cPS2BezierMan (render/ps2bezierman.h), which does all the
// work (patch queues, LODs, VIF caches, drawing). The base keeps the patch distance and the vptr.
// cBezierMan::TheBezierMan (retail cBezierMan_TheBezierMan, gp+0x1158) is the singleton: the ctor sets it, the dtor
// clears it, cBezierMan_getBezierMan returns it; cGame::gainFocus, cGame::renderPatches,
// cPatchLodContext::cPatchLodContext and cPS2DeferManager_writeVu1ProgramSetup read it. cBezierMan_construct__Fv (On
// Tour cBezierMan::construct, render/ps2bezierman) creates the PS2 manager: cMemMan_alloc(0x9C90, "PS2BezierMan") +
// cPS2BezierMan_cPS2BezierMan__FPv.
// EA's source path is not in the preview's strings; the header name follows the unit, render/ps2bezierman.cpp.
//
// Size 0x8: [O] On Tour's cBezierMan is 0x8 (m_currPatchDist at 0x0, then the vptr); [R] cBezierMan_cBezierMan /
// _$_10cBezierMan store cBezierMan_vtbl at 0x4 (g++ 2.95: the vptr follows the own data of the class that
// declares the first virtual); [P] the preview's GetPatchDist__10cBezierMan / SetPatchDist__10cBezierManf read and
// write the float at 0x0, its inline AddPatch loads the vptr from 0x4.
// No base class. A real C++ class (`#pragma interface`; the equate after the class binds g++'s vtable name to the
// retail table); cPS2BezierMan (render/ps2bezierman.h) derives from it.
//
// Vtable cBezierMan_vtbl (0x00493820; 8-byte {delta, fn} entries, entry 0 = RTTI), names and order [O] On Tour's
// cBezierMan, [P] the preview's _vt$10cBezierMan (0x461500, the same 22 slots):
//   1 ~cBezierMan (_$_10cBezierMan)  2 Init  3 Purge  4 Reset (cBezierMan_Reset__FPv, empty)
//   5 UpdatePatchesCache (cBezierMan_UpdatePatchesCache__FPv, empty)  6 SetNearLOD  7 SetFarLOD  8 GetNearLOD
//   9 GetFarLOD  10 SetLmapStart  11 EnableWireMode  12 EnableLightMaps  13 EnableShadows  14 IsWireModeEnabled
//   15 IsLightMapsEnabled  16 IsShadowsEnabled  17 ClearPatches  18 DrawPatches
//   19 SetPatchDist (cBezierMan_SetPatchDist__FPvf)  20 GetPatchDist (cBezierMan_GetPatchDist__FPv)
//   21 AddPatch (pure; cPS2BezierMan_AddPatch)
//   22 AddPatch(tPatchRecord*, const unsigned char*, const int*, bool, tLightMats*) ([P] the preview's mangled name):
//      cBezierMan_AddPatch, which calls slot 22 again through the vptr (+0xB0) - cPS2BezierMan overrides slot 22
//      with cPS2BezierMan_queuePatch (func_0038B190), so it forwards there. On Tour declares a single AddPatch.
// Slots 2, 3, 6-18 and 21 are __pure_virtual in cBezierMan_vtbl.

#include "layout.h"
#include "vtable.h"
#include "bx/memman.h"      // __builtin_delete (the destructor's delete)

struct tPatchRecord;        // world/patchrecord.h
struct tLightMats;          // the preview's AddPatch argument (not laid out)

struct cBezierMan;
struct cBezierMan {
    float m_currPatchDist;           // 0x0 [O] cBezierMan::m_currPatchDist; [P] GetPatchDist (lwc1 0) / SetPatchDist
                                     //     (swc1 0); [U] cBezierMan_GetPatchDist__FPv / cBezierMan_SetPatchDist__FPvf
                                     //     (slots 20 / 19); no ctor initialises it
    // vptr at 0x4: [R] cBezierMan_cBezierMan / the destructor store cBezierMan_vtbl, cPS2BezierMan's ctor / dtor its
    //     own (cPS2BezierMan_vtbl); [U] cBezierMan_AddPatch, cPS2BezierMan_AddPatch,
    //     cPS2BezierMan_invokeClearPatches, cGame::gainFocus, cGame::renderPatches call through it

    cBezierMan() __asm__("cBezierMan_cBezierMan");

    // The virtuals, in retail slot order (cBezierMan_vtbl; the pure ones are __pure_virtual there). Bools are words.
    virtual ~cBezierMan();                                                          // 1
    virtual void Init() = 0;                                                        // 2
    virtual void Purge() = 0;                                                       // 3
    virtual void Reset() __asm__("cBezierMan_Reset__FPv");                          // 4
    virtual void UpdatePatchesCache() __asm__("cBezierMan_UpdatePatchesCache__FPv"); // 5
    virtual void SetNearLOD(float nearLOD) = 0;                                     // 6
    virtual void SetFarLOD(float farLOD) = 0;                                       // 7
    virtual float GetNearLOD() = 0;                                                 // 8
    virtual float GetFarLOD() = 0;                                                  // 9
    virtual void SetLmapStart(int lmapStart) = 0;                                   // 10
    virtual void EnableWireMode(bool enable) = 0;                                    // 11
    virtual void EnableLightMaps(bool enable) = 0;                                   // 12
    virtual void EnableShadows(bool enable) = 0;                                     // 13
    virtual int IsWireModeEnabled() = 0;                                            // 14
    virtual int IsLightMapsEnabled() = 0;                                           // 15
    virtual int IsShadowsEnabled() = 0;                                             // 16
    virtual void ClearPatches() = 0;                                                // 17
    virtual void DrawPatches() = 0;                                                 // 18
    virtual void SetPatchDist(float val) __asm__("cBezierMan_SetPatchDist__FPvf");  // 19
    virtual float GetPatchDist() __asm__("cBezierMan_GetPatchDist__FPv");           // 20
    virtual void AddPatch(tPatchRecord* patch, const unsigned char* edgeLods, const int* textureIds, int clip) = 0;
    virtual void AddPatch(tPatchRecord* patch, const unsigned char* edgeLods, const int* textureIds, int clip,
                          tLightMats* lightMats) __asm__("cBezierMan_AddPatch");    // 21, 22
    static cBezierMan* getBezierMan() __asm__("cBezierMan_getBezierMan");
};

CHECK_OFFSET(cBezierMan, m_currPatchDist, 0x0);
CHECK_SIZE(cBezierMan, 0x8);
RETAIL_VTABLE_ALIAS("_vt$10cBezierMan", "cBezierMan_vtbl")

// The Bezier manager singleton ([O] static cBezierMan* TheBezierMan).
extern cBezierMan* cBezierMan_TheBezierMan;

void* cBezierMan_construct();

#endif /* RENDER_BEZIERMAN_H */
