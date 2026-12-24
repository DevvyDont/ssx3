#include "common.h"
#include "render/bezierman.h"
#include "visualfx/visualeffectsman.h"
#include "render/garbageman.h"
#include "render/bxps2deferman.h"
#include "ui/uianimation.h"
#include "ui/uithing.h"   // tARGB
#include "render/simpletube.h"
#include "bx/math3d.h"
#include "render/ps2gridmesh.h"
#include "render/particle.h"
#include "render/ps2bezierman.h"
#include "render/ps2lightman.h"
#include "render/playerlights.h"

//100%
INCLUDE_ASM("render/playerlights", cPlayerLights_Clear);
#ifdef SKIP_ASM
struct sFontQuad {
    int v[4];
} __attribute__((aligned(16)));


/**
 * Clears the player lights: no directional lights, no extra ambient light, neither rider nor board additive.
 */
void cPlayerLights::Clear()
{
    tRGB ambient;
    ambient.R = 0.0f;
    ambient.G = 0.0f;
    ambient.B = 0.0f;
    mNumDirectionalLights = 0;
    (*(&mExtraAmbientLight)) = ambient;
    mPlayerIsAdditive = 0;
    mBoardIsAdditive = 0;
}
#endif

//100%
INCLUDE_ASM("render/playerlights", cPlayerLights_AddAmbient);
#ifdef SKIP_ASM
/**
 * Adds a colour's R, G and B to mExtraAmbientLight.
 *
 * @param colour  the colour to add (three floats R, G, B)
 */
void cPlayerLights::AddAmbient(tRGB* colour)
{
    mExtraAmbientLight.R = (float) (mExtraAmbientLight.R + (colour->R));
    mExtraAmbientLight.G = (float) (mExtraAmbientLight.G + (colour->G));
    mExtraAmbientLight.B = (float) (mExtraAmbientLight.B + (colour->B));
}
#endif

//100%
INCLUDE_ASM("render/playerlights", cPlayerLights_AddDirectional);
#ifdef SKIP_ASM
/**
 * Appends a directional light: stores @p colour and @p direction at index mNumDirectionalLights and increments it.
 *
 * There is no bound check against the size of mDirectionalLightColours / mDirectionalLightDirections.
 *
 * @param direction  the light's direction (a 16-byte vector)
 * @param colour  the light's colour
 */
void cPlayerLights::AddDirectional(const t4Vector& direction, const tRGB& colour)
{
    ((&mDirectionalLightColours[0]))[mNumDirectionalLights] = colour;
    (&mDirectionalLightDirections[0])[mNumDirectionalLights] = direction;
    mNumDirectionalLights++;
}
#endif

//100%
INCLUDE_ASM("render/playerlights", cPlayerLights_PlayerIsAdditive);
#ifdef SKIP_ASM
/**
 * Sets mPlayerIsAdditive to @p value.
 *
 * @param value  the new flag
 */
void cPlayerLights::PlayerIsAdditive(int value)
{
    mPlayerIsAdditive = value;
}
#endif

//100%
INCLUDE_ASM("render/playerlights", cPlayerLights_BoardIsAdditive__FPvi);
#ifdef SKIP_ASM
/**
 * Sets the cPlayerLights flag mBoardIsAdditive (the word at +0xA4) to @p val.
 *
 * cTrickBoostFX_update sets it to 1 on the rider's player lights before adding a directional light.
 *
 * @param val  the new flag
 */
void cPlayerLights::BoardIsAdditive(bool val)
{
    mBoardIsAdditive = val;
}
#endif
