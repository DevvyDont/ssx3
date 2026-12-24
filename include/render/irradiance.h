#ifndef RENDER_IRRADIANCE_H
#define RENDER_IRRADIANCE_H

// cIrradianceDataBase: the irradiance data base: the loaded data, the item count, the cIrradiance array and their
// names. Methods in render/irradiance and render/irradiance.
//
// Size 0x10 (On Tour's; retail's methods reach mIrradianceNames at size - 4). Member names, order and offsets are EA's,
// from SSX On Tour's PSP DWARF ([O]), and every retail access through `this` falls on a member start
// (tools/gen/self_offsets.py).

#include "layout.h"
#include "bx/math3d.h"

// cIrradiance: one irradiance set, ten 16-byte vectors (0xA0) in retail (On Tour's PSP class is 0x44: a name, an
// ambient colour and two cLights - a different platform layout). Evidence: [R] cIrradianceDataBase_Get returns
// mIrradianceArray + i * 0xA0 ([O] cIrradianceDataBase::Get returns cIrradiance&, mIrradianceArray is cIrradiance*);
// [O] cWorldLightMan::IntersectLights(const t4Vector&, cOverlapList*, cIrradiance&, int) = retail
// cWorldLightMan_IntersectLights1(self, &entry->pos, list, &entry->RTlightInfo, 4); [U] the set is copied as 10
// quadwords (getRealTimeLights, cIrradiance_operatorPlus adds two sets vector by vector, cIrradiance_Scale / cIrradiance_tint scale
// and tint each of the 10 vectors, cIrradiance_Clear zeroes it). The preview's SetIrradiance__15cPS2GraphicsManRC15
// tIrradianceInfob takes the same 0xA0 block (cPS2GraphicsMan::mIrradianceInfo); whether tIrradianceInfo is a base
// or another name of this class is not known. What each vector holds is not known yet.
struct cIrradiance;
struct tLightRecord;

struct t4Vector;
struct tRGB;
struct cIrradiance {
    t4vect mVectors[10];          // 0x000 (name ours) [U] ten quadwords, scaled / tinted / added component-wise
                                    //        (x, y, z, w)

    // Methods bound to their retail symbols by asm labels.
    void addLightFromDirection(const t4vect& direction, const tRGB& colour)
        __asm__("cIrradiance_addLightFromDirection");
    void addScaledW(cIrradiance* src, float dt) __asm__("cIrradiance_addScaledW");
    void addWorldLight(const t4Vector& point, const tLightRecord* light) __asm__("cIrradiance_addWorldLight");
    void tint(float* weights) __asm__("cIrradiance_tint");
    static t4Vector* setVectors(t4Vector* dst, float fparg0, float fparg1, float fparg2, float fparg3, float fparg4,
                                float fparg5, float fparg6, float fparg7, float arg_sp0, float arg_sp8,
                                float arg_sp10, float arg_sp18, float arg_sp20, float arg_sp28, float arg_sp30,
                                float arg_sp38, float arg_sp40, float arg_sp48, float arg_sp50, float arg_sp58,
                                float arg_sp60, float arg_sp68, float arg_sp70, float arg_sp78, float arg_sp80,
                                float arg_sp88, float arg_sp90, float arg_sp98, float arg_spA0, float arg_spA8)
        __asm__("cIrradiance_setVectors");
    void Clear() __asm__("cIrradiance_Clear");
    void addAmbient(const tRGB& colour) __asm__("addVec3InPlace");
    static void addTinted(t4Vector* dst, t4Vector* src, t4Vector* weights, float scale)
        __asm__("cIrradiance_addTinted");
    static void Scale(t4Vector* vecs, float* weights, float scale) __asm__("cIrradiance_Scale");
    void addSunTerm(const t4Vector& sunPos, float scale) __asm__("cIrradiance_addSunTerm");

    static t4Vector kv4White __asm__("cIrradiance_kv4White");
};

CHECK_OFFSET(cIrradiance, mVectors, 0x000);
CHECK_SIZE(cIrradiance, 0xA0);

// tIrradianceInfo: the irradiance block the graphics manager is handed. [P] SetIrradiance__15cPS2GraphicsManRC15
// tIrradianceInfob takes one; [O] class tIrradianceInfo : cIrradiance adds no members; [R] cPS2GraphicsMan_SetIrradiance
// copies the 0xA0 block into mIrradianceInfo, and cRider passes its PlayerIrradiance (one 0xA0 block).
struct tIrradianceInfo : public cIrradiance {
};

CHECK_SIZE(tIrradianceInfo, 0xA0);

struct cIrradianceDataBase {
    char* mData;                    // 0x000 [O]
    int mNumItem;                   // 0x004 [O]
    cIrradiance* mIrradianceArray;  // 0x008 [O]
    char* mIrradianceNames;         // 0x00C [O]

    // Methods bound to their retail symbols by asm labels.
    void Load() __asm__("cIrradianceDataBase_Load");
    void Purge() __asm__("cIrradianceDataBase_Purge");
    cIrradiance* Get(int i) __asm__("cIrradianceDataBase_Get");
    cIrradiance* Get1(const char* name) __asm__("cIrradianceDataBase_Get1");
    int GetIDByName(const char* name) __asm__("cIrradianceDataBase_GetIDByName");

    static cIrradianceDataBase TheDataBase __asm__("cIrradianceDataBase_TheDataBase");
    static int mDefaultId __asm__("cIrradianceDataBase_mDefaultId");
};

CHECK_OFFSET(cIrradianceDataBase, mData, 0x000);
CHECK_OFFSET(cIrradianceDataBase, mNumItem, 0x004);
CHECK_OFFSET(cIrradianceDataBase, mIrradianceArray, 0x008);
CHECK_OFFSET(cIrradianceDataBase, mIrradianceNames, 0x00C);
CHECK_SIZE(cIrradianceDataBase, 0x10);

void cIrradiance_buildDefault(cIrradiance& self, const t4Vector* sunPos) __asm__("cIrradiance_buildDefault");
extern "C" void func_00389308(void* self, void* dst, float w, float x, float y, float z);

#endif
