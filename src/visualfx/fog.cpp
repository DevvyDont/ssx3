#include "common.h"
#include "bx/floatbits.h"
#include "bx/math3d.h"
#include "bx/matrixvu.h"
#include "libc.h"
#include "render/ps2graphicsman.h"
#include "render/ps2scratchpad.h"
#include "visualfx/fog.h"
#include "visualfx/fxloader.h"
#include "world/worldrecords.h"

//100%
INCLUDE_ASM("visualfx/fog", __15cFogParticleMan);
#ifdef SKIP_ASM
cFogParticleMan::cFogParticleMan()
{
    miNumSphere = 0;
}
#endif

//100%
INCLUDE_ASM("visualfx/fog", render__15cFogParticleMan);
#ifdef SKIP_ASM
// Draws the frame's puffs of fog, the far ones first, and forgets them.
void cFogParticleMan::render()
{
    if (miNumSphere) {
        qsort(mSortKey, miNumSphere, sizeof(tFogSortKey), _FogSortFuc);
        GrMan->PushDrawState();
        int texture = GrMan->getEffectTexMap(kEffectTex_Fog);
        GrMan->SetDrawLayer(GM_DRAWLAYER_FX);
        GrMan->SetAlphaSort(GM_SORT_TRANSLUCENT, 0x3FF);
        GrMan->SetTexture(texture, 0);
        GrMan->SetTextureClamp(GM_CLAMP_CLAMPU_CLAMPV, 0);
        GrMan->SetTexture(sTextureState::kNoTexture, 1);
        GrMan->SetBlendMode(GM_SRCxSRC_ALPHA__DSTxONE_MINUS_SRC_ALPHA, 0);
        GrMan->SetDepthMask(1);
        GrMan->SetPixelTest(GM_DEPTH_GREATER, GM_ATEST_GREATER, 0);
        platformrender();
        GrMan->PopDrawState();
        miNumSphere = 0;
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/fog", _FogSortFuc__15cFogParticleManPCvT1);
#ifdef SKIP_ASM
int cFogParticleMan::_FogSortFuc(const void* lhs, const void* rhs)
{
    int lhsZ = ((const tFogSortKey*)lhs)->miZ;
    int rhsZ = ((const tFogSortKey*)rhs)->miZ;
    if (lhsZ >= rhsZ) {
        return (rhsZ >= lhsZ) ? 0 : -1;
    }
    return 1;
}
#endif

//100%
INCLUDE_ASM("visualfx/fog", addFogInstance__18cPS2FogParticleManPCP23tParticleInstanceRecordii);
#ifdef SKIP_ASM
// EA's names; in units.
static const float kFogFadeOutDistBegin = 18000.0f;
static const float kFogFadeOutDistEnd = 25000.0f;
static const float kFogFadeInDistBegin = 500.0f;
static const float kFogFadeInDistEnd = 2499.6675f;

static inline const t4MatrixVU& asVU(const t4Matrix& m) { return static_cast<const t4MatrixVU&>(m); }

// Puts the puffs of fog volumes on the list as sprites on the screen. A volume fades out with the distance, a puff also
// right in front of the camera. @p clip: leave out the sprites that are not in view. Nothing checks for the list's end.
void cPS2FogParticleMan::addFogInstance(tParticleInstanceRecord* const* instances, int count, int clip)
{
    cPS2GraphicsMan* gfx = cGraphicsMan_TheGraphicsMan;
    gfx->updateNetMat();
    for (int i = 0; i < count; i++) {
        tParticleInstanceRecord* instance = instances[i];
        t4Vector center =
            gfx->mScreenWorld * t4Vector((as3Vector(instance->m_fvMin) + as3Vector(instance->m_fvMax)) * 0.5f, 1.0f);
        float volumeDepth = (int)center.w;
        if (volumeDepth >= kFogFadeOutDistEnd) continue;
        float fade;
        if (volumeDepth < kFogFadeOutDistBegin) {
            fade = 1.0f;
        } else {
            fade = (kFogFadeOutDistEnd - volumeDepth) * (1.0f / (kFogFadeOutDistEnd - kFogFadeOutDistBegin));
        }
        t4MatrixVU toScreen;
        toScreen = asVU(gfx->mScreenWorld) * asVU(as4Matrix(instance->m_fmTransform));
        tParticleModelRecord* model = instance->m_Model;
        // Draws the first mesh again for each one there is; the fog's models have one.
        tParticleMeshHeirarchyRecord* meshes = model->m_ParticleMeshHeirarchy;
        for (int j = 0; j < model->m_iNumParticleMeshes; j++) {
            tParticleMeshRecord* mesh = meshes->m_ParticleMesh;
            if (mesh == 0 || mesh->m_iNumParticleVolumes == 0) continue;
            tParticleVolumeRecord* puff = mesh->m_ParticleVolumes;
            for (int k = 0; k < mesh->m_iNumParticleVolumes; k++, puff++) {
                t4Vector pos = toScreen * t4Vector(puff->m_fvPos.m[0], puff->m_fvPos.m[1], puff->m_fvPos.m[2], 1.0f);
                int depth = (int)pos.w;
                if (depth <= 0) continue;
                float distance = depth;
                float nearFade;
                if (distance <= kFogFadeInDistBegin) {
                    nearFade = 0.0f;
                } else if (distance < kFogFadeInDistEnd) {
                    nearFade = (distance - kFogFadeInDistBegin) * (1.0f / (kFogFadeInDistEnd - kFogFadeInDistBegin));
                } else {
                    nearFade = 1.0f;
                }
                float alpha = fade * nearFade;
                if (alpha == 0.0f) continue;
                pos.w = 1.0f / pos.w;
                unsigned short index = miNumSphere;
                mSortKey[index].mIdx = index;
                mSortKey[index].miZ = depth;
                pos.x *= pos.w;
                pos.y *= pos.w;
                float radius = puff->m_fRadius * pos.w;
                t4Vector halfSize(gfx->mScreenMatrix.row[0].x * radius, gfx->mScreenMatrix.row[1].y * radius, 0.0f,
                                  0.0f);
                mSprites[miNumSphere].mTopLeft = pos - halfSize;
                mSprites[miNumSphere].mBottomRight = pos + halfSize;
                if (clip) {
                    if (gfx->projOutCode(mSprites[miNumSphere].mTopLeft) &
                        gfx->projOutCode(mSprites[miNumSphere].mBottomRight)) {
                        continue;
                    }
                }
                mSprites[miNumSphere].mColour.A = alpha * 128.0f;
                mSprites[miNumSphere].mColour.R = puff->m_fvRGB.m[0] * 128.0f;
                mSprites[miNumSphere].mColour.G = puff->m_fvRGB.m[1] * 128.0f;
                mSprites[miNumSphere].mColour.B = puff->m_fvRGB.m[2] * 128.0f;
                miNumSphere++;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/fog", platformrender__18cPS2FogParticleMan);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
// Draws the sprites render() has sorted, far to near, in packets of what a scratchpad block holds.
void cPS2FogParticleMan::platformrender()
{
    int left = miNumSphere;
    int start = 0;
    int max = ((SPRMan->GetMaxBlockSize() >> 4) - 4) * 2 / 5 - 1;      // five doublewords a sprite
    cPS2GraphicsMan* gfx = cGraphicsMan_TheGraphicsMan;
    if (left <= 0) return;
    float one = 1.0f;
    do {
        int n = max;
        ulong* packetStart = gfx->mVifCursor;
        if (left < n) n = left;
        ulong* packet = SPRMan->claimBuffer(packetStart, -1, 0);
        int odd;
        int quads;
        t2Vector uv0;
        t2Vector uv1;
        uv0.x = 0.0f;
        uv0.y = 0.0f;
        uv1.x = one;
        uv1.y = one;
        if ((n & 1) == 0) {
            odd = 0;
            quads = (n * 5 >> 1) + 3;
        } else {
            odd = 1;
            quads = (n * 5 >> 1) + 4;
        }
        packet[0] = DMA_TAG(kDMATag_CNT, quads + 1);
        packet[1] = 0;
        packet[2] = 0;
        packet[3] = VIF_PAIR(0, VIF_DIRECT(quads));
        packet[4] = GIF_TAG(1, 1, 0, 0, kGIF_REGLIST, 1);
        packet[5] = kGIF_PRIM;
        packet[6] = 0x56;       // sprites, textured and blended
        packet[7] = 0;
        packet[8] = GIF_TAG(n, 1, 0, 0, kGIF_REGLIST, 5);
        packet[9] = 0x52512;    // ST RGBAQ XYZ2, ST XYZ2
        int rest = left - n;
        packet += 10;
        for (int i = start; i < start + n; i++) {
            tFogSprite* sprite = &mSprites[mSortKey[i].mIdx];
            float invW = sprite->mTopLeft.w;
            packet[0] = GS_ST(floatBits(uv0.x * invW), floatBits(uv0.y * invW));
            packet[1] = GS_RGBAQ((int)sprite->mColour.R, (int)sprite->mColour.G, (int)sprite->mColour.B,
                                 (int)sprite->mColour.A, floatBits(invW));
            packet[2] = GS_XYZ((int)sprite->mTopLeft.x, (int)sprite->mTopLeft.y, (int)(sprite->mTopLeft.z * invW));
            packet[3] = GS_ST(floatBits(uv1.x * invW), floatBits(uv1.y * invW));
            packet[4] = GS_XYZ((int)sprite->mBottomRight.x, (int)sprite->mBottomRight.y,
                               (int)(sprite->mBottomRight.z * invW));
            packet += 5;
        }
        if (odd) *packet++ = 0;
        ulong* packetEnd = SPRMan->flushBufferTo(packet, 4);
        gfx->AddDMAToWorld(packetStart, packetEnd, false);
        gfx->mVifCursor = packetEnd + 2;
        left = rest;
        start += n;
    } while (left > 0);
}
#endif
