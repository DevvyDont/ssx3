#include "common.h"
#include "bx/math3d.h"
#include "luno/lunovar.h"
#include "luno/lunotable.h"
#include "sound/ssxaudio.h"
#include "wscript/wscriptmission.h"
#include "animation/animmodel.h"
#include "replay/frameptr.h"
#include "wscript/wscriptman.h"
#include "render/ps2graphicsman.h"
#include "be/beintnewrace.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "ai/ai.h"
#include "ai/rider.h"
#include "object/instancenode.h"
#include "be/beintmission.h"
#include "replay/playbackman.h"
#include "bx/memnew.h"
#include "bx/memory.h"

#ifdef SKIP_ASM
extern "C" void MEM_fill(void* dst, int value, int size);
#endif

//100%
INCLUDE_ASM("wscript/wscriptman_rest", __10cAnimModel);
#ifdef SKIP_ASM
struct sWSSlot8 {
    int a;
    int b;
};

/**
 * Constructs an empty animated model (cAnimModel): no parts, bones or matrices yet, and a scale of (1, 1, 1, 1).
 *
 * Nulls the bone matrices unk_030, unk_034 and unk_038, bones, parts, partIndex, boneChannelIndex, localPos and
 * localRot, zeroes numParts, unk_03C, the words at +0x12C and +0x130 and the second word of each lodInfo entry, and
 * sets unk_140 to (1, 1, 1, 1). feridermanager allocates 352 bytes tagged "AnimModel" for it, then calls
 * cAnimModel_init with (100, 15).
 */
cAnimModel::cAnimModel()
{
    t4Vector ones;
    InvDefaultMatrices = 0;
    SkelMatrices = 0;
    SkelMatricesScaled = 0;
    ones.x = 1.0f;
    ones.y = 1.0f;
    ones.z = 1.0f;
    ones.w = 1.0f;
    ScaleVect = ones;
    bones = 0;
    parts = 0;
    partIndex = 0;
    MorphChannels = 0;
    numParts = 0;
    NumTextureRefs = 0;
    TextureRefs = 0;
    localPos = 0;
    localRot = 0;
    boneChannelIndex = 0;
    for (int i = 3; i >= 0; i--) {
        ((sWSSlot8*)(&lodInfo[0].Table))[i].a = 0;
    }
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman_rest", cAnimModel__cAnimModel);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

// render context singleton (cGraphicsMan_TheGraphicsMan) accessor
static inline cPS2GraphicsMan* GetGfx_D540()
{
    return cGraphicsMan_TheGraphicsMan;
}

/**
 * Destroys an animated model: frees every per-slot and per-group array and releases its graphics resources.
 *
 * Each part's LOD variants hand their model to the graphics manager's PurgeCharModel (virtual slot 112) and each
 * valid TextureRefs id goes to its RemoveTexture (slot 50) before the arrays are freed.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cAnimModel__cAnimModel(cAnimModel* self, int flags)
{
    cPS2GraphicsMan* gfx = GetGfx_D540();
    int i;
    int j;
    int variant;
    int textureId;
    if (self->InvDefaultMatrices != 0) {
        cMemMan_free(self->InvDefaultMatrices);
    }
    if (self->parts != 0) {
        for (int k = 0; k < 4; k++) {
            if (self->lodInfo[k].Table != 0) {
                cMemMan_free((void*)self->lodInfo[k].Table);
            }
            for (j = 0; j < self->numParts; j++) {
                for (variant = 0; variant < self->numLodRefs; variant++) {
                    if (self->parts[j].lods[k].refs[variant].BlendTable.Table != 0) {
                        cMemMan_free((void*)self->parts[j].lods[k].refs[variant].BlendTable.Table);
                    }
                    gfx->PurgeCharModel((tMdfModelHeader*)self->parts[j].lods[k].refs[variant].part);
                    if (self->parts[j].lods[k].refs[variant].part != 0) {
                        cMemMan_free(self->parts[j].lods[k].refs[variant].part);
                    }
                }
                if (self->parts[j].lods[k].refs != 0) {
                    cMemMan_free(self->parts[j].lods[k].refs);
                }
            }
        }
    }
    if (self->TextureRefs != 0) {
        for (i = 0; i < self->NumTextureRefs; i++) {
            textureId = self->TextureRefs[i].TextureID;
            if (textureId >= 0) {
                gfx->RemoveTexture(textureId);
            }
        }
    }
    if (self->SkelMatrices != 0) {
        cMemMan_free(self->SkelMatrices);
    }
    if (self->SkelMatricesScaled != 0) {
        cMemMan_free(self->SkelMatricesScaled);
    }
    if (self->bones != 0) {
        cMemMan_free(self->bones);
    }
    if (self->parts != 0) {
        cMemMan_free(self->parts);
    }
    if (self->partIndex != 0) {
        cMemMan_free(self->partIndex);
    }
    if (self->MorphChannels != 0) {
        cMemMan_free(self->MorphChannels);
    }
    if (self->TextureRefs != 0) {
        cMemMan_free(self->TextureRefs);
    }
    if (self->localPos != 0) {
        cMemMan_free(self->localPos);
    }
    if (self->localRot != 0) {
        cMemMan_free(self->localRot);
    }
    if (self->boneChannelIndex != 0) {
        cMemMan_free(self->boneChannelIndex);
    }
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman_rest", cAnimModel_init);
#ifdef SKIP_ASM
// PORT: operator_new__FUi really takes (size, tag, flags, d), like cMemMan_alloc.


/**
 * Sets up an animated model's part storage: allocates @p count zeroed 0x58-byte sAnimModelPart records.
 *
 * Stores @p count as the part capacity (+0x0) and @p maxVariants as numLodRefs (+0x4), allocates parts (+0xC) with
 * operator new tagged "ModelRefs", clears them with MEM_fill, and zeroes numParts (+0x8) and the word at +0x60.
 * feridermanager calls it with (100, 15) right after cAnimModel::cAnimModel.
 *
 * @param count  how many parts the model can hold
 * @param maxVariants  refs per LOD slot (numLodRefs), how many cAnimModel_addModelPartLOD allocates
 */
void cAnimModel::init(int count, int maxVariants)
{
    numLodRefs = maxVariants;
    MaxModelParts = count;
    parts = (sAnimModelPart*)operator_new(count * 88, "ModelRefs", 0, 0);
    MEM_fill(parts, 0, MaxModelParts * 88);
    numParts = 0;
    NumTextureFiles = 0;
}
#endif
