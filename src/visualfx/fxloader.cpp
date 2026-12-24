#include "common.h"
#include "visualfx/fog.h"
#include "render/ps2graphicsman.h"
#include "bx/memory.h"

//100%
INCLUDE_ASM("visualfx/fxloader", cFXLoader_cFXLoader);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" int FILE_load(char*, int);
extern "C" SHAPE* SHAPE_locatez(int, char*);
extern "C" void MEM_free(int);
struct sFXShape_BD10 { char name[8]; int tex; };
extern sFXShape_BD10 gFXShape_BD10[] __asm__("D_004891B0");
/**
 * Constructs the effects loader: loads the effect texture shapes and registers each effect's texture.
 *
 * Loads "data/textures/particle.ssh" and, unless @p particlesOnly is set, "data/textures/effects.ssh" with FILE_load (0x100). For
 * each of the 0x51 effect shapes in D_004891B0 (an 8-byte name and a texture argument) it searches the loaded files
 * with SHAPE_locatez, registers the first hit through cGraphicsMan's AddTexture (slot 46: shape, name, texture
 * argument, 1, -1) and stores the texture ID, or -1, in cGraphicsMan_TheGraphicsMan's effect texture map (+0xF50). The
 * files are freed with MEM_free, and effect IDs 0x47..0x50 are copied to TheGraphicsMan's mCharSpecTexID (+0x10B0).
 *
 * The object itself gets no members: everything goes into the graphics manager.
 *
 * @param loader  the object to construct (this)
 * @param particlesOnly  non-zero to load only the particle shapes (On Tour ParticlesOnly)
 * @return @p loader
 */
extern "C" int cFXLoader_cFXLoader(int loader, int particlesOnly) {
    int files[2];
    int texId;
    SHAPE* shape;
    int n = 2;
    if (particlesOnly)
        n = 1;
    for (int i = 0; i < n; i++) {
        switch (i) {
        case 0:
            files[i] = FILE_load("data/textures/particle.ssh", 0x100);
            break;
        case 1:
            files[i] = FILE_load("data/textures/effects.ssh", 0x100);
            break;
        }
    }
    cPS2GraphicsMan* grMan = cGraphicsMan_TheGraphicsMan;
    for (int k = 0; k < 81; k++) {
        shape = 0;
        for (int i = 0; i < n; i++) {
            shape = SHAPE_locatez(files[i], gFXShape_BD10[k].name);
            if (shape != 0)
                break;
        }
        texId = -1;
        if (shape != 0)
            texId = cGraphicsMan_TheGraphicsMan->AddTexture(shape, gFXShape_BD10[k].name, gFXShape_BD10[k].tex, 1, -1);
        grMan->_EffectTexMap[k] = texId;
    }
    for (int i = 0; i < n; i++)
        MEM_free(files[i]);
    for (int i = 0; i < 10; i++)
        grMan->mCharSpecTexID[i] = grMan->getEffectTexMap(71 + i);
    return loader;
}
#endif

//100%
INCLUDE_ASM("visualfx/fxloader", cFXLoader__cFXLoader);
#ifdef SKIP_ASM
/**
 * Destroys the effects loader: removes each effect texture it registered.
 *
 * Walks cGraphicsMan_TheGraphicsMan's 0x51-entry effect texture map (+0xF50): every ID that is not -1 is removed
 * through RemoveTexture (slot 50) and reset to -1. Frees the object when bit 0 of @p flags is set.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cFXLoader__cFXLoader(int *self, int flags) {
    cPS2GraphicsMan* grMan = cGraphicsMan_TheGraphicsMan;
    int i;
    for (i = 0; i < 81; i++) {
        int* slot = &grMan->_EffectTexMap[i];
        if (*slot != -1) {
            grMan->RemoveTexture(*slot);
            *slot = -1;
        }
    }
    if (flags & 1) operator_delete(self);
}
#endif
