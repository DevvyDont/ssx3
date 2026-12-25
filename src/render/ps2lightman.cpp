#include "common.h"
#include "eefpu.h"
#include "vu0prog.h"
#include "visualfx/worldlightman.h"
#include "render/2drender.h"
#include "render/ps2lightman.h"
#include "render/font.h"
#include "render/ps2graphicsman.h"
#include "visualfx/visualeffectsman.h"
#include "bx/cubicspline.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "render/lightman.h"

#ifdef HOST
// PORT: the host's stand-ins for the parts of VU0 data memory the EE writes and reads (include/vu0prog.h): on the
// PS2 the patch program's output overlaps the other two, here each has its own storage.
Vu0FrustumMatrices gVu0Frustum;
Vu0OccluderVolume gVu0Occluders[kVu0OccluderSlots];
Vu0PatchVertices gVu0PatchVertices;
#endif /* HOST */

//100%
INCLUDE_ASM("render/ps2lightman", construct__9cLightMan);
#ifdef SKIP_ASM
/**
 * Creates the light manager: a cPS2LightMan in 0x14 bytes tagged "LightMan".
 *
 * Its constructor runs cLightMan's, which registers the object as the global light manager (cLightMan_TheLightMan),
 * and then installs cPS2LightMan_vtbl.
 *
 * @return the new manager
 */
cLightMan* cLightMan::construct()
{
    return new ("LightMan", 0, 0) cPS2LightMan;
}
#endif

//100%
INCLUDE_ASM("render/ps2lightman", func_0038DC20);
#ifdef SKIP_ASM
/**
 * Does nothing.
 *
 * No caller.
 */
extern "C" void func_0038DC20(void) {

}
#endif
//100%
INCLUDE_ASM("render/ps2lightman", func_0038DC28);
#ifdef SKIP_ASM
/**
 * Sets the four words at @p self to -1.
 *
 * No caller.
 */
extern "C" void func_0038DC28(unsigned int* self)
{
    self[0] = 0xFFFFFFFF;
    self[1] = 0xFFFFFFFF;
    self[2] = 0xFFFFFFFF;
    self[3] = 0xFFFFFFFF;
}
#endif
//100%
INCLUDE_ASM("render/ps2lightman", func_0038DC48);
#ifdef SKIP_ASM
/**
 * Does nothing.
 *
 * No caller.
 */
extern "C" void func_0038DC48(void) {

}
#endif

//100%
INCLUDE_ASM("render/ps2lightman", CreateAmbient__10cLightInst);
#ifdef SKIP_ASM
/**
 * Does nothing.
 *
 * No caller.
 */
void cLightInst::CreateAmbient()
{
}
#endif

//100%
INCLUDE_ASM("render/ps2lightman", CreateDirectional__10cLightInst);
#ifdef SKIP_ASM
/**
 * Does nothing.
 *
 * No caller.
 */
void cLightInst::CreateDirectional()
{
}
#endif

//100%
INCLUDE_ASM("render/ps2lightman", CreatePoint__10cLightInst);
#ifdef SKIP_ASM
/**
 * Does nothing.
 *
 * No caller.
 */
void cLightInst::CreatePoint()
{
}
#endif

//100%
INCLUDE_ASM("render/ps2lightman", CreateSpot__10cLightInst);
#ifdef SKIP_ASM
/**
 * Does nothing.
 *
 * No caller.
 */
void cLightInst::CreateSpot()
{
}
#endif

//100%
INCLUDE_ASM("render/ps2lightman", CreateLights__12cPS2LightManP12tLightRecordii);
#ifdef SKIP_ASM
struct sV3_DC70 {
    float x, y, z;
    sV3_DC70() {}
    sV3_DC70(float ax, float ay, float az) : x(ax), y(ay), z(az) {}
    sV3_DC70(const sV3_DC70& o) : x(o.x), y(o.y), z(o.z) {}
};

struct sCol_DC70 {
    float a, r, g, b;
};

// PORT: the unit's empty stubs take (void*); these callers pass more, bound by asm label.
void cLightInst_CreateAmbient_DC70(void* p, sCol_DC70* c, float f) __asm__("CreateAmbient__10cLightInst");
void cLightInst_CreateDirectional_DC70(void* p, sCol_DC70* c, sV3_DC70* d, float f) __asm__("CreateDirectional__10cLightInst");
void cLightInst_CreatePoint_DC70(void* p, sCol_DC70* c, void* pos, float f, int e) __asm__("CreatePoint__10cLightInst");
void cLightInst_CreateSpot_DC70(void* p, sCol_DC70* c, void* pos, sV3_DC70* d, float x, float y, int e, float z) __asm__("CreateSpot__10cLightInst");

static inline sV3_DC70 Normalize_DC70(float x, float y, float z)
{
    float d2 = x * x + y * y + z * z;
    float d;
    d = SqrtF(d2);
    if (d != 0.0f) {
        float k = 1.0f / d;
        return sV3_DC70(x * k, y * k, z * k);
    }
    return sV3_DC70(x, y, z);
}

/**
 * Creates the light instances for a block of light records (directional, spot, point or ambient).
 *
 * For each record i, fetches light @p base + i with the virtual GetLightObj (cPS2LightMan::GetLightObj), stores the
 * record pointer in its first word and builds an ARGB colour (alpha 1.0, rgb from +0x20). The record type (+0x10) picks
 * the cLightInst creator: eNEWLight_Directional (cLightInst::CreateDirectional, normalised direction +0x2C),
 * eNEWLight_Point (cLightInst::CreatePoint, position +0x38, decay byte +0x64), eNEWLight_Spot (cLightInst::CreateSpot,
 * cone angle pi/2 - func_0031C128(+0x5C), decay and dropoff bytes +0x64/+0x65), eNEWLight_Ambient
 * (cLightInst::CreateAmbient); intensity is +0x14. On the PS2 the four cLightInst creators are empty stubs, so only the
 * record pointer sticks. Vtable slot 5 of vt_00493650.
 *
 * @param lights  the light records (0x70 bytes each)
 * @param n       how many records to create
 * @param base    index of the first light to fill (On Tour: index)
 */
void cPS2LightMan::CreateLights(tLightRecord* lights, int n, int base)
{
    int i;
    for (i = 0; i < n; i++) {
        cLightInst* obj = GetLightObj(base + i);
        obj->mpRecord = &lights[i];
        sCol_DC70 col;
        col.a = 1.0f;
        col.r = lights[i].m_fvColor[0];
        col.g = lights[i].m_fvColor[1];
        col.b = lights[i].m_fvColor[2];
        switch (lights[i].m_eLightType) {
        case eNEWLight_Directional: {
            sV3_DC70 dir = Normalize_DC70(lights[i].m_fvDirection[0], lights[i].m_fvDirection[1],
                                          lights[i].m_fvDirection[2]);
            cLightInst_CreateDirectional_DC70(obj, &col, &dir, lights[i].m_fIntensity);
            break;
        }
        case eNEWLight_Point:
            cLightInst_CreatePoint_DC70(obj, &col, ((char*)&lights[i].m_fvWorldPos[0]), lights[i].m_fIntensity, lights[i].m_cDecayRate);
            break;
        case eNEWLight_Spot: {
            char* pos = ((char*)&lights[i].m_fvWorldPos[0]);
            sV3_DC70 dir = Normalize_DC70(lights[i].m_fvDirection[0], lights[i].m_fvDirection[1],
                                          lights[i].m_fvDirection[2]);
            cLightInst_CreateSpot_DC70(obj, &col, pos, &dir,
                    1.5707964f - func_0031C128(lights[i].mSpotInnerCos), lights[i].m_fIntensity,
                    lights[i].m_cDecayRate, (float)lights[i].m_cDropOff);
            break;
        }
        case eNEWLight_Ambient:
            cLightInst_CreateAmbient_DC70(obj, &col, lights[i].m_fIntensity);
            break;
        }
    }
}
#endif

//100%
INCLUDE_ASM("render/ps2lightman", cPS2LightMan_CreateAmbient);
#ifdef SKIP_ASM
// PORT: the unit defines cLightInst::CreateAmbient(void*) (an empty stub), but this caller
// passes (void*, int, float); bind the 3-arg call by asm label.
void cLightInst_CreateAmbient_3(void* p, int b, float f) __asm__("CreateAmbient__10cLightInst");

/**
 * Makes one light an ambient light of the given colour and intensity.
 *
 * Fetches light @p light with GetLightObj (entry @p light of m_pLights) and passes the rest
 * to the cLightInst creator cLightInst::CreateAmbient, an empty stub on the PS2. Vtable slot 9 of vt_00493650.
 *
 * @param light    index of the light to set up
 * @param colour    the colour (const tARGB&, passed by address)
 * @param intensity    the intensity
 */
void cPS2LightMan::CreateAmbient(int light, int colour, float intensity)
{
    cLightInst* obj = GetLightObj(light);
    cLightInst_CreateAmbient_3(obj, colour, intensity);
}
#endif

//100%
INCLUDE_ASM("render/ps2lightman", CreateDirectional__12cPS2LightManiiif);
#ifdef SKIP_ASM
// PORT: the unit defines cLightInst::CreateDirectional(void*) (an empty stub), but this caller
// passes (void*, int, int, float); bind the 4-arg call by asm label.
void cLightInst_CreateDirectional_4(void* p, int b, int c, float f) __asm__("CreateDirectional__10cLightInst");

/**
 * Makes one light a directional light of the given colour, direction and intensity.
 *
 * Fetches light @p light with GetLightObj (entry @p light of m_pLights) and passes the rest
 * to the cLightInst creator cLightInst::CreateDirectional, an empty stub on the PS2. Vtable slot 10 of vt_00493650.
 *
 * @param light    index of the light to set up
 * @param colour    the colour (const tARGB&, passed by address)
 * @param dir    the direction (const t3vect&)
 * @param intensity    the intensity
 */
void cPS2LightMan::CreateDirectional(int light, int colour, int dir, float intensity)
{
    cLightInst* obj = GetLightObj(light);
    cLightInst_CreateDirectional_4(obj, colour, dir, intensity);
}
#endif

//100%
INCLUDE_ASM("render/ps2lightman", CreatePoint__12cPS2LightManiiifi);
#ifdef SKIP_ASM
// PORT: the unit defines cLightInst::CreatePoint(void*) (an empty stub), but this caller
// passes (void*, int, int, float, int); bind the 5-arg call by asm label.
void cLightInst_CreatePoint_5(void* p, int b, int c, float f, int d) __asm__("CreatePoint__10cLightInst");

/**
 * Makes one light a point light of the given colour, position, intensity and decay.
 *
 * Fetches light @p light with GetLightObj (entry @p light of m_pLights) and passes the rest
 * to the cLightInst creator cLightInst::CreatePoint, an empty stub on the PS2. Vtable slot 11 of vt_00493650.
 *
 * @param light    index of the light to set up
 * @param colour    the colour (const tARGB&, passed by address)
 * @param pos    the position (const t3vect&)
 * @param intensity    the intensity
 * @param decay    the decay type
 */
void cPS2LightMan::CreatePoint(int light, int colour, int pos, float intensity, int decay)
{
    cLightInst* obj = GetLightObj(light);
    cLightInst_CreatePoint_5(obj, colour, pos, intensity, decay);
}
#endif

//100%
INCLUDE_ASM("render/ps2lightman", CreateSpot__12cPS2LightManiiiiffif);
#ifdef SKIP_ASM
// PORT: the unit defines cLightInst::CreateSpot(void*) (an empty stub), but this caller
// passes (void*, int, int, int, float, float, int, float); bind the call by asm label.
void cLightInst_CreateSpot_8(void* p, int b, int c, int d, float x, float y, int e, float z) __asm__("CreateSpot__10cLightInst");

/**
 * Makes one light a spot light of the given colour, position, direction, angle, intensity, decay and dropoff.
 *
 * Fetches light @p light with GetLightObj (entry @p light of m_pLights) and passes the rest
 * to the cLightInst creator cLightInst::CreateSpot, an empty stub on the PS2. Vtable slot 12 of vt_00493650.
 *
 * @param light    index of the light to set up
 * @param colour    the colour (const tARGB&, passed by address)
 * @param pos    the position (const t3vect&)
 * @param dir    the direction (const t3vect&)
 * @param x    the cone angle (On Tour Ang)
 * @param y    the intensity
 * @param decay    the decay type
 * @param z    the dropoff
 */
void cPS2LightMan::CreateSpot(int light, int colour, int pos, int dir, float x, float y, int decay, float z)
{
    cLightInst* obj = GetLightObj(light);
    cLightInst_CreateSpot_8(obj, colour, pos, dir, x, y, decay, z);
}
#endif
