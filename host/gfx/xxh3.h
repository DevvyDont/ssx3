// Host platform layer: plat/gfx, XXH3-64 (xxHash's 64-bit XXH3, seed 0, the default secret): the hash PCSX2 names
// its dumped and replacement textures with (texpack.cpp). Never compiled by the PS2 build.
#ifndef HOST_GFX_XXH3_H
#define HOST_GFX_XXH3_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/** XXH3_64bits(@p data, @p len) of xxHash 0.8. */
unsigned long long GfxXxh3(const void* data, size_t len);

#ifdef __cplusplus
}
#endif
#endif /* HOST_GFX_XXH3_H */
