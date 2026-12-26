#include "common.h"
#include "bx/memory.h"
#include "ealib/file.h"
#include "ealib/mem.h"
#include "ealib/shape.h"
#include "render/ps2graphicsman.h"
#include "visualfx/fxloader.h"

//100%
INCLUDE_ASM("visualfx/fxloader", __9cFXLoaderb);
#ifdef SKIP_ASM
struct tEffectTextureShape {
    char Name[8];
    int LockType;           // eGMTexLockType
};
extern tEffectTextureShape kEffectTextureShapes[kNumEffectTextures];

// From peak3project's fork (github.com/peak3project/ssx3).
cFXLoader::cFXLoader(bool particlesOnly)
{
    SHAPEFILE* files[2];
    int texId;
    int numFiles = 2;
    if (particlesOnly) numFiles = 1;
    for (int i = 0; i < numFiles; i++) {
        switch (i) {
        case 0:
            files[i] = (SHAPEFILE*)FILE_load("data/textures/particle.ssh", 0x100);
            break;
        case 1:
            files[i] = (SHAPEFILE*)FILE_load("data/textures/effects.ssh", 0x100);
            break;
        }
    }
    cPS2GraphicsMan* GrMan = cGraphicsMan_TheGraphicsMan;
    for (int texture = 0; texture < kNumEffectTextures; texture++) {
        SHAPE* shape = 0;
        for (int i = 0; i < numFiles; i++) {
            shape = SHAPE_locatez(files[i], kEffectTextureShapes[texture].Name);
            if (shape != 0) break;
        }
        texId = -1;
        if (shape != 0) {
            texId = cGraphicsMan_TheGraphicsMan->AddTexture(shape, kEffectTextureShapes[texture].Name,
                                                            kEffectTextureShapes[texture].LockType, 1, -1);
        }
        GrMan->_EffectTexMap[texture] = texId;
    }
    for (int i = 0; i < numFiles; i++) {
        MEM_free(files[i]);
    }
    for (int i = 0; i < 10; i++) {
        GrMan->mCharSpecTexID[i] = GrMan->getEffectTexMap(kEffectTex_CharSpecular + i);
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/fxloader", _$_9cFXLoader);
#ifdef SKIP_ASM
cFXLoader::~cFXLoader()
{
    cPS2GraphicsMan* GrMan = cGraphicsMan_TheGraphicsMan;
    for (int i = 0; i < kNumEffectTextures; i++) {
        int& texId = GrMan->_EffectTexMap[i];
        if (texId != -1) {
            GrMan->RemoveTexture(texId);
            texId = -1;
        }
    }
}
#endif
