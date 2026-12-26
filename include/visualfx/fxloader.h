#ifndef VISUALFX_FXLOADER_H
#define VISUALFX_FXLOADER_H

#include "bx/memory.h"

// The effects' textures, as indices of cGraphicsMan::getEffectTexMap (names ours, after the names of their shapes in
// the game's files, which kEffectTextureShapes lists in this order).
enum eEffectTexture {
    kEffectTex_Particle = 0, kEffectTex_Fog = 4, kEffectTex_Spray = 5, kEffectTex_Impact = 6, kEffectTex_Noise = 7,
    kEffectTex_Snowfall = 8, kEffectTex_Splash = 11, kEffectTex_Star = 13, kEffectTex_Tumble = 14,
    kEffectTex_Spark = 22, kEffectTex_Exclamation = 23, kEffectTex_PunchSpark = 24, kEffectTex_Breath = 25,
    kEffectTex_Beam = 43, kEffectTex_Halo = 44, kEffectTex_Lens = 45, kEffectTex_Specular = 46,
    kEffectTex_Rim = 47, kEffectTex_Glow = 48,
    kEffectTex_PatchSpecular = 49, kEffectTex_Shadow = 50, kEffectTex_Sun1 = 51, kEffectTex_Sun2 = 52,
    kEffectTex_SmallHalo = 53, kEffectTex_MediumHalo = 54, kEffectTex_BoardTrail = 55, kEffectTex_Wake = 56,
    kEffectTex_YellowRibbon = 57, kEffectTex_OrangeRibbon = 58, kEffectTex_RedRibbon = 59, kEffectTex_BlueRibbon = 60,
    kEffectTex_PurpleRibbon = 61, kEffectTex_PowerSmear = 62, kEffectTex_Streamer = 63, kEffectTex_Flash = 65,
    kEffectTex_IceSmall = 66, kEffectTex_IceLarge = 67,
    kEffectTex_Glitter = 68, kEffectTex_Mist = 69, kEffectTex_Loading = 70,
    kEffectTex_CharSpecular = 71,       // the first of ten
    kNumEffectTextures = 81
};

// cFXLoader: loads the effects' textures into the graphics manager's effect texture map for as long as it lives. The
// front end needs the particles' only. No members ([R] both owners allocate one byte).
struct cFXLoader {
    cFXLoader(bool particlesOnly);
    ~cFXLoader();
    static void operator delete(void* p) { operator_delete((int*)p); }
};

#endif // VISUALFX_FXLOADER_H
