#include "common.h"
#include "eefpu.h"
#include "visualfx/lensfx.h"
#include "object/rollermodifier.h"
#include "world/instancerecord.h"
#include "visualfx/worldlightman.h"
#include "world/worldrecords.h"
#include "sound/ssxaudio.h"
#include "bx/appman.h"
#include "util/list.h"
#include "world/ps2chunkresolve.h"
#include "world/chunkresolve.h"
#include "world/world.h"
#include "scripter/ssxscriptengine.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "world/worldcache.h"
#include "render/ps2lightman.h"
#include "ai/ai.h"
#include "bx/mathconst.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "fe/hudradar.h"
#include "libc.h"
#include "world/wscriptcache.h"

//100%
INCLUDE_ASM("world/chunkresolve", func_003AA2D8);
#ifdef SKIP_ASM
/**
 * Sets the word at +0x8 to -1 and returns @p self. No C caller in the source.
 *
 * @return @p self
 */
extern "C" void* func_003AA2D8(void* self)
{
    *(unsigned int*)((char*)self + 8) = 0xFFFFFFFF;
    return self;
}
#endif

//100%
INCLUDE_ASM("world/chunkresolve", cChunkResolve_cChunkResolve);
#ifdef SKIP_ASM
extern "C" void MEM_fill(void* dst, int c, int n);

struct cChunkResolve_cChunkResolve_sEntry {
    float dist;
    float scale;
    short a;
    short b;
};

struct cChunkResolve_cChunkResolve_sState {
    int f00;
    unsigned int flags;
    unsigned int f08;
    int f0C;
    cChunkResolve_cChunkResolve_sEntry entries[24];
};

extern cChunkResolve_cChunkResolve_sState cChunkResolve_cChunkResolve_colliderecord;

// splat labels cChunkResolve_cChunkResolve_colliderecord+8 separately
extern unsigned int D_00508F58[];
extern int cChunkResolve_cChunkResolve_initFlag;

/**
 * Constructs the stream chunk resolver and resets its shared state.
 *
 * Clears mp_World, initializes the static record cChunkResolve_cChunkResolve_colliderecord on first use, points
 * m_pDummyCollideRecord at it and zeroes it with MEM_fill, then sets its ids to -1, each of its 24 entries to
 * (1000.0, 0.5, 0, -1) and its flag bits.
 */
cChunkResolve::cChunkResolve()
{
    mp_World = 0;
    if (cChunkResolve_cChunkResolve_initFlag == 0) {
        cChunkResolve_cChunkResolve_colliderecord.f08 = 0xFFFFFFFF;
        cChunkResolve_cChunkResolve_initFlag = 1;
    }
    cChunkResolve_cChunkResolve_sState* sharedState = &cChunkResolve_cChunkResolve_colliderecord;
    m_pDummyCollideRecord = (tCollideRecord*)sharedState;
    MEM_fill(sharedState, 0, sizeof(cChunkResolve_cChunkResolve_sState));
    D_00508F58[0] = 0xFFFFFFFF;
    sharedState->f0C = -1;
    cChunkResolve_cChunkResolve_colliderecord.f00 = 0;
    int i;
    for (i = 0; i < 24; i++) {
        sharedState->entries[i].dist = 1000.0f;
        sharedState->entries[i].scale = 0.5f;
        sharedState->entries[i].a = 0;
        sharedState->entries[i].b = -1;
    }
    cChunkResolve_cChunkResolve_colliderecord.flags = (((cChunkResolve_cChunkResolve_colliderecord.flags | 1) & ~4) | 2) << 16;
}
#endif

//100%
INCLUDE_ASM("world/chunkresolve", cChunkResolve_resolveModel);
#ifdef SKIP_ASM
/**
 * Fixes up a streamed model record: turns its offsets at +0x8 and +0xC into pointers, then resolves the rest
 * through virtual slot 6 (probably resolveModelHeirarchy, On Tour's next method).
 *
 * @param pModel  the model record (On Tour tModelRecord*)
 * @return always 1
 */
// PORT: stores a pointer in an int field (offset -> pointer fixup); not 64-bit safe.
int cChunkResolve::resolveModel(tModelRecord* pModel)
{
    *(int*)&pModel->m_MeshHeirarchy += (int)pModel;
    *(int*)&pModel->m_MaterialBlock += (int)pModel;
    resolveModelHeirarchy(pModel);
    return 1;
}
#endif

//100%
INCLUDE_ASM("world/chunkresolve", cChunkResolve_resolveModelHeirarchy);
#ifdef SKIP_ASM
/**
 * Fixes up the pointers of a model's mesh hierarchy after it is loaded.
 *
 * For each of the @p pModel +0x4 entries in the array at +0x8: a mesh offset is made absolute and passed to virtual slot 7
 * with the model, a matrix offset of -1 becomes t4mat_Identity (otherwise made absolute), and an animation offset is
 * made absolute and passed to virtual slot 11 with the model as base.
 *
 * @param pModel  the loaded model record (On Tour pModel)
 * @return 1
 */
// PORT: stores pointers in int fields (offset -> pointer fixup); not 64-bit safe.
int cChunkResolve::resolveModelHeirarchy(tModelRecord* pModel)
{
    int n = pModel->m_iNumMeshes;
    tMeshHeirarchyRecord* meshHierarchy = pModel->m_MeshHeirarchy;
    int i;
    for (i = 0; i < n; i++, meshHierarchy++) {
        if ((meshHierarchy->m_Mesh) != 0) {
            (*(int*)&meshHierarchy->m_Mesh) += (int)pModel;
            resolveMesh(meshHierarchy->m_Mesh, (int)pModel);
        }
        if (((unsigned int)meshHierarchy->m_pMeshMatrix) == kNullOffset) {
            (*(unsigned int*)&meshHierarchy->m_pMeshMatrix) = (unsigned int)&t4mat_Identity;
        } else {
            (*(unsigned int*)&meshHierarchy->m_pMeshMatrix) += (int)pModel;
        }
        if ((meshHierarchy->m_MeshAnim) != 0) {
            (*(int*)&meshHierarchy->m_MeshAnim) += (int)pModel;
            resolveAnimation(meshHierarchy->m_MeshAnim, (int)pModel);
        }
    }
    return 1;
}
#endif

//100%
INCLUDE_ASM("world/chunkresolve", cChunkResolve_resolveMesh);
#ifdef SKIP_ASM
/**
 * Fixes up a mesh's context pointers after its model is loaded.
 *
 * Adds @p base to the table pointer at @p pMesh +0x20 and to each of its @p pMesh +0x1C entries, passing every entry to
 * virtual slot 8 with @p base.
 *
 * @param pMesh  the mesh record (On Tour pMesh)
 * @param base  the model record its offsets are relative to (On Tour pModel)
 * @return 1
 */
// PORT: stores pointers in int fields (offset -> pointer fixup); not 64-bit safe.
int cChunkResolve::resolveMesh(tMeshRecord* pMesh, int base)
{
    int i = 0;
    int* contextEntry = (int*)(*(int*)&pMesh->m_pContexts += base);
    for (; i < pMesh->m_iNumContexts; i++) {
        *contextEntry += base;
        resolveMeshContext((tMeshContextRecord*)*contextEntry++, base);
    }
    return 1;
}
#endif

//100%
INCLUDE_ASM("world/chunkresolve", cChunkResolve_resolveParticleModel);
#ifdef SKIP_ASM
/**
 * Fixes up a particle model's pointers after it is loaded.
 *
 * Adds the record's address to the offset at +0x8 and calls virtual slot 15 with the record.
 *
 * @param pModel  the particle model record (On Tour pModel)
 * @return 1
 */
// PORT: stores a pointer in an int field (offset -> pointer fixup); not 64-bit safe.
int cChunkResolve::resolveParticleModel(tParticleModelRecord* pModel)
{
    *(int*)&pModel->m_ParticleMeshHeirarchy += (int)pModel;
    resolveParticleModelHeirarchy(pModel);
    return 1;
}
#endif

//100%
INCLUDE_ASM("world/chunkresolve", cChunkResolve_resolveParticleModelHeirarchy);
#ifdef SKIP_ASM
/**
 * Fixes up the pointers of a particle model's mesh hierarchy.
 *
 * For each of the @p pModel +0x4 entries in the array at +0x8: a mesh offset is made absolute and passed to virtual slot
 * 16, a matrix offset of -1 becomes t4mat_Identity (otherwise made absolute), and an animation offset is made absolute
 * and passed to virtual slot 11 with a base of 0 (cChunkResolve_resolveModelHeirarchy passes the model).
 *
 * @param pModel  the particle model record (On Tour pModel)
 * @return 1
 */
// PORT: stores pointers in int fields (offset -> pointer fixup); not 64-bit safe.
int cChunkResolve::resolveParticleModelHeirarchy(tParticleModelRecord* pModel)
{
    int n = pModel->m_iNumParticleMeshes;
    tParticleMeshHeirarchyRecord* meshHierarchy = (tParticleMeshHeirarchyRecord*)pModel->m_ParticleMeshHeirarchy;
    int i;
    for (i = 0; i < n; i++, meshHierarchy++) {
        if ((meshHierarchy->m_ParticleMesh) != 0) {
            (*(int*)&meshHierarchy->m_ParticleMesh) += (int)pModel;
            resolveParticleMesh(meshHierarchy->m_ParticleMesh);
        }
        if (((unsigned int)meshHierarchy->m_pParticleMeshMatrix) == kNullOffset) {
            (*(unsigned int*)&meshHierarchy->m_pParticleMeshMatrix) = (unsigned int)&t4mat_Identity;
        } else {
            (*(unsigned int*)&meshHierarchy->m_pParticleMeshMatrix) += (int)pModel;
        }
        if ((meshHierarchy->m_ParticleMeshAnim) != 0) {
            (*(int*)&meshHierarchy->m_ParticleMeshAnim) += (int)pModel;
            resolveAnimation(meshHierarchy->m_ParticleMeshAnim, 0);
        }
    }
    return 1;
}
#endif

//100%
INCLUDE_ASM("world/chunkresolve", cChunkResolve_resolveParticleMesh);
#ifdef SKIP_ASM
/**
 * Fixes up a particle mesh's data pointer.
 *
 * Adds the record's address to the offset at +0x20.
 *
 * @param pMesh  the particle mesh record (On Tour pMesh)
 * @return 1
 */
int cChunkResolve::resolveParticleMesh(tParticleMeshRecord* pMesh)
{
    *(int*)&pMesh->m_ParticleVolumes += (int)pMesh;
    return 1;
}
#endif

//100%
INCLUDE_ASM("world/chunkresolve", cChunkResolve_resolveParticleInstance);
#ifdef SKIP_ASM
/**
 * Resolves a particle instance's model reference after its section is loaded.
 *
 * The id in @p pInstance's m_Model selects a section (low byte) and an entry (upper bits) of the section's
 * particle-model cache table; the entry's address (m_bfuiMemLoc, times 4) replaces the id, or 0 when the section is not
 * loaded or the entry is empty.
 *
 * @param pInstance  the particle instance record (On Tour pInstance)
 * @return 1
 */
// PORT: decodes an int handle into a pointer ((void*)(i << 2)); not 64-bit safe.
int cChunkResolve::resolveParticleInstance(tParticleInstanceRecord* pInstance)
{
    unsigned int resourceId = (unsigned int)pInstance->m_Model;
    cWorldCacheTable* sec = mp_World->m_pWorldCache->m_pSectionCacheTable[resourceId & 0xFF];
    void* res;
    unsigned int i;
    // m_pCacheTable[4]: kBxStreamData_ParticleModel
    if (sec == 0 || (i = sec->m_pCacheTable[4].m_pDataTag[resourceId >> 8].m_bfuiMemLoc) == 0) {
        res = 0;
    } else {
        res = (void*)(i << 2);
    }
    pInstance->m_Model = (tParticleModelRecord*)res;
    pInstance->m_pInstanceAudio = 0;
    return 1;
}
#endif

//100%
INCLUDE_ASM("world/chunkresolve", cChunkResolve_resolveMaterial);
#ifdef SKIP_ASM
/**
 * Fixes up a material record's data pointer.
 *
 * Sets @p pMaterial's m_TextureFlip to 0 when it holds -1, otherwise to the address of the flip table that follows the
 * record.
 *
 * @param pMaterial  the material record (On Tour pMaterial)
 * @return 1
 */
// PORT: stores a pointer in an int field (int typing needed to match); not 64-bit safe.
int cChunkResolve::resolveMaterial(tMaterialRecord* pMaterial)
{
    if (pMaterial->m_TextureFlip.m_iTextureFlip == kNullOffset) {
        pMaterial->m_TextureFlip.m_iTextureFlip = 0;
    } else {
        pMaterial->m_TextureFlip.m_iTextureFlip = (int)(pMaterial + 1); // the flip table follows the record
    }
    return 1;
}
#endif

//100%
INCLUDE_ASM("world/chunkresolve", cChunkResolve_resolveMaterialBlocks);
#ifdef SKIP_ASM
/**
 * Resolves the material references of a list of material blocks.
 *
 * Each of the @p n blocks starts with a count followed by that many ids; every id (section in the low byte, entry in
 * the upper bits) is replaced by the cached material's address, or 0 when its section is not loaded or the entry is
 * empty. The next block follows the last id.
 *
 * @param n  number of blocks (On Tour iNumBlocks)
 * @param data  the first block (On Tour pMaterialBlocks)
 * @return 1
 */
// PORT: decodes int handles into pointers ((void*)(i << 2)); not 64-bit safe.
int cChunkResolve::resolveMaterialBlocks(int n, int* data)
{
    int blockIndex;
    for (blockIndex = 0; blockIndex < n; blockIndex++) {
        int j;
        // ORIGINAL-PTR: the blocks are variable-length records (a count, then that many ids); the next block
        // follows the last id
        unsigned int* hp = (unsigned int*)(data + 1);
        for (j = 0; j < *data; j++, hp++) {
            unsigned int materialId = *hp;
            cWorldCacheTable* sec = mp_World->m_pWorldCache->m_pSectionCacheTable[materialId & 0xFF];
            void* res;
            unsigned int i;
            // m_pCacheTable[0]: kBxStreamData_Material
            if (sec == 0 || (i = sec->m_pCacheTable[0].m_pDataTag[materialId >> 8].m_bfuiMemLoc) == 0) {
                res = 0;
            } else {
                res = (void*)(i << 2);
            }
            *(void**)hp = res;
        }
        data += *data + 1;
    }
    return 1;
}
#endif

//100%
INCLUDE_ASM("world/chunkresolve", cChunkResolve_resolveAnimation);
#ifdef SKIP_ASM
/**
 * Fixes up an animation's channel pointers.
 *
 * Adds @p base to the table pointer at @p pAnimation +0x20 and to each of its @p pAnimation +0x1C entries, passing every channel to
 * virtual slot 12 with @p base.
 *
 * @param pAnimation  the animation record (On Tour pAnimation)
 * @param base  address its offsets are relative to (On Tour pBase)
 * @return 1
 */
// PORT: stores pointers in int fields (offset -> pointer fixup); not 64-bit safe.
int cChunkResolve::resolveAnimation(tAnimRecord* pAnimation, int base)
{
    int i = 0;
    int* channelId = (int*)(*(int*)&pAnimation->m_pChannels += base);
    for (; i < pAnimation->m_NumChannels; i++) {
        *channelId += base;
        resolveChannel((tChannelRecord*)*channelId++, base);
    }
    return 1;
}
#endif

//100%
INCLUDE_ASM("world/chunkresolve", cChunkResolve_resolveChannel);
#ifdef SKIP_ASM
/**
 * Fixes up an animation channel's data pointer.
 *
 * Adds @p pBase to the offset at @p pChannel +0x4.
 *
 * @param pChannel  the channel record (On Tour pChannel)
 * @param pBase  address the offset is relative to (On Tour pBase)
 * @return 1
 */
int cChunkResolve::resolveChannel(tChannelRecord* pChannel, int pBase)
{
    *(int*)&pChannel->m_Segments += pBase;
    return 1;
}
#endif

//100%
INCLUDE_ASM("world/chunkresolve", cChunkResolve_resolveInstance);
#ifdef SKIP_ASM
static inline tModelRecord *refToPtr_A8F0(unsigned i) { return (tModelRecord*)(i << 2); }
static inline tModelRecord *conv_A8F0(unsigned i) { if (i == 0) return 0; return refToPtr_A8F0(i); }
/**
 * Fixes up a streamed instance record: replaces its model resource id (m_Model) with the model pointer.
 *
 * The id's low byte picks the section, the rest the entry of the section's model table. Also copies the
 * model's m_MaterialBlock to the instance's and clears m_pInstanceAudio.
 *
 * @param node  the instance record (On Tour tInstanceRecord*)
 * @return always 1
 */
// Resolves the node's object handle (0x80) to its object pointer and caches the object's 0xC field.
int cChunkResolve::resolveInstance(tInstanceRecord* node)
{
    unsigned id = (unsigned int)node->m_Model;
    cWorldCacheTable *section = mp_World->m_pWorldCache->m_pSectionCacheTable[id & 0xFF];
    unsigned i;
    tModelRecord *resolved;
    if (!section)
        resolved = 0;
    else {
        i = section->m_pCacheTable[2].m_pDataTag[id >> 8].m_bfuiMemLoc; // [2]: kBxStreamData_Model
        tModelRecord *converted = conv_A8F0(i);
        resolved = converted;
    }
    node->m_Model = resolved;
    tMaterialBlockRecord* materialBlock = resolved->m_MaterialBlock;
    node->m_pInstanceAudio = 0;
    node->m_MaterialBlock = materialBlock;
    return 1;
}
#endif

//100%
INCLUDE_ASM("world/chunkresolve", cChunkResolve_resolveSpline);
#ifdef SKIP_ASM
/**
 * Links a loaded spline's segments together.
 *
 * Points m_HeaderSeg at the segment array that follows the record. For each of the m_iNumSegments segments, a
 * previous or next index (m_PrevSeg / m_NextSeg) that is not -1 becomes a pointer to the neighbouring segment (wrapping
 * around the ends), -1 becomes 0, and m_Parent is set to the spline.
 *
 * @param list  the spline record (On Tour pSpline)
 * @return 1
 */
// PORT: the link fields hold -1 or an index before the fix-up (tested as ints); not 64-bit safe.
int cChunkResolve::resolveSpline(tSplineRecord* list)
{
    int i;
    int count = list->m_iNumSegments;
    // ORIGINAL-PTR: the segment records follow the spline record in the loaded chunk (a variable-length record)
    tSplineSegmentRecord* nodes = (tSplineSegmentRecord*)(list + 1);
    int next = 1;
    list->m_HeaderSeg = nodes;
    int prev = count - 1;
    for (i = 0; i < list->m_iNumSegments; i++) {
        if ((int)nodes[i].m_PrevSeg != kNullOffset) {
            nodes[i].m_PrevSeg = &nodes[prev];
        } else {
            nodes[i].m_PrevSeg = 0;
        }
        if ((int)nodes[i].m_NextSeg != kNullOffset) {
            nodes[i].m_NextSeg = &nodes[next];
        } else {
            nodes[i].m_NextSeg = 0;
        }
        prev++;
        next++;
        if (prev >= list->m_iNumSegments) {
            prev = 0;
        }
        if (next >= list->m_iNumSegments) {
            next = 0;
        }
        nodes[i].m_Parent = list;
    }
    return 1;
}
#endif

//100%
INCLUDE_ASM("world/chunkresolve", cChunkResolve_resolveCollideModel);
#ifdef SKIP_ASM
extern "C" void SphereTree_init(void* self);




/**
 * Builds a collision model's runtime data after it is loaded.
 *
 * Offsets of -1 (kNullOffset) at +0x4 (data), +0x8 (list) and +0xC (items) become 0, others become pointers into the
 * record. For type 3 (CR_SphereTree) the list gets the record's mesh count and item array; every 0x140-byte item is
 * initialized with SphereTree_init and then loaded from consecutive data with bxSphereTree_Load. For type 1
 * (CR_Polygon) each mesh's four offsets are made absolute and stored in the item array.
 *
 * @param RID  resource id of the model, passed on to bxSphereTree_Load (On Tour RID)
 * @param pCollideModel  the collision model record (On Tour pCollideModel)
 * @return 1
 */
int cChunkResolve::resolveCollideModel(unsigned int RID, tCollideModelRecord* pCollideModel)
{
    // ORIGINAL-PTR: the loaded record (a file blob) holds byte offsets from itself in m_pColData / m_pPolyModelList /
    // m_pSphTree, and each tPolyModelMesh byte offsets from itself in its four arrays; they are made absolute here
    if ((int)pCollideModel->m_pColData == kNullOffset) {
        pCollideModel->m_pColData = 0;
    } else {
        pCollideModel->m_pColData = (char*)pCollideModel + (int)pCollideModel->m_pColData;
    }
    if ((int)((tSphTreeList*)pCollideModel->m_pPolyModelList) == kNullOffset) {
        pCollideModel->m_pPolyModelList = 0;
    } else {
        (*(tSphTreeList**)&pCollideModel->m_pPolyModelList) = (tSphTreeList*)((char*)pCollideModel + (int)((tSphTreeList*)pCollideModel->m_pPolyModelList));
    }
    if ((int)((char*)pCollideModel->m_pSphTree) == kNullOffset) {
        pCollideModel->m_pSphTree = 0;
    } else {
        (*(char**)&pCollideModel->m_pSphTree) = (char*)pCollideModel + (int)((char*)pCollideModel->m_pSphTree);
    }
    if (pCollideModel->m_usMethod == CR_SphereTree) {
        tSphTreeList* modelList = ((tSphTreeList*)pCollideModel->m_pPolyModelList);
        modelList->NumMesh = 0;
        modelList->MeshTree = 0;
        modelList->NumMesh = pCollideModel->m_usNumMesh;
        (*(char**)&modelList->MeshTree) = ((char*)pCollideModel->m_pSphTree);
        for (int i = 0; i < modelList->NumMesh; i++) {
            SphereTree_init(&modelList->MeshTree[i]);
        }
        char* data = pCollideModel->m_pColData;
        for (int i = 0; i < modelList->NumMesh; i++) {
            data += modelList->MeshTree[i].Load(data, RID);
        }
    } else if (pCollideModel->m_usMethod == CR_Polygon) {
        tSphTreeList* modelList = ((tSphTreeList*)pCollideModel->m_pPolyModelList);
        modelList->NumMesh = 0;
        modelList->MeshTree = 0;
        modelList->NumMesh = pCollideModel->m_usNumMesh;
        (*(char**)&modelList->MeshTree) = ((char*)pCollideModel->m_pSphTree);
        tPolyModelMesh* node = (tPolyModelMesh*)pCollideModel->m_pColData;
        for (int i = 0; i < modelList->NumMesh; i++) {
            ((tPolyModelMesh**)modelList->MeshTree)[i] = node;
            (*(char**)&node->Face) = (char*)node + (int)((char*)node->Face);
            (*(char**)&node->Boxes) = (char*)node + (int)((char*)node->Boxes);
            (*(char**)&node->Vertex) = (char*)node + (int)((char*)node->Vertex);
            (*(char**)&node->Normal) = (char*)node + (int)((char*)node->Normal);
            node = (tPolyModelMesh*)&node->Normal[node->NumFaces];
        }
    }
    return 1;
}
#endif

//100%
INCLUDE_ASM("world/chunkresolve", cChunkResolve_resolveHalo);
#ifdef SKIP_ASM
/**
 * Sets up a light halo's bounds after it is loaded.
 *
 * Gets the radius for the halo type (flags & 0x70) from getHaloRadius, clears +0x40 and +0x44 and sets the box
 * +0x28..+0x3C to the position at +0x1C plus or minus that radius.
 *
 * @param obj  the halo record (On Tour pLightHalo)
 * @return 1
 */
int cChunkResolve::resolveHalo(tHaloRecord* obj)
{
    float haloRadius = getHaloRadius(((int)obj->m_iFlags) & 0x70);
    obj->m_fOcclude[1] = 0.0f;
    obj->m_fOcclude[0] = 0.0f;
    obj->m_fvMin[0] = obj->m_fvWorldPos[0] - haloRadius;
    obj->m_fvMin[1] = obj->m_fvWorldPos[1] - haloRadius;
    obj->m_fvMin[2] = obj->m_fvWorldPos[2] - haloRadius;
    obj->m_fvMax[0] = obj->m_fvWorldPos[0] + haloRadius;
    obj->m_fvMax[1] = obj->m_fvWorldPos[1] + haloRadius;
    obj->m_fvMax[2] = obj->m_fvWorldPos[2] + haloRadius;
    return 1;
}
#endif

//100%
INCLUDE_ASM("world/chunkresolve", cChunkResolve_resolveLight);
#ifdef SKIP_ASM
/**
 * Accepts a loaded real-time light, limiting its range.
 *
 * Returns false for a light with flag 0x100 or a type (+0x10) other than 1 or 2; otherwise caps the range at +0x1C to
 * 5000 and returns true.
 *
 * @param obj  the light record (On Tour pRTLight)
 * @return true when the light is used, else false
 */
bool cChunkResolve::resolveLight(tLightRecord* obj)
{
    if (obj->m_iFlags & 0x100) {
        return false;
    }
    int lightType = obj->m_eLightType;
    if (lightType < 3) {
        if (lightType > 0) {
            if (obj->m_fMaxDistance > 5000.0f) {
                obj->m_fMaxDistance = 5000.0f;
            }
            return true;
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("world/chunkresolve", cChunkResolve_unresolveLight);
#ifdef SKIP_ASM
/**
 * Tells whether a real-time light being unloaded was one the resolver accepted.
 *
 * @param pRTLight  the light record (On Tour pRTLight)
 * @return true for a spot or point light (type 1 or 2) without flag 0x100, else false
 */
bool cChunkResolve::unresolveLight(tLightRecord* pRTLight)
{
    if (pRTLight->m_iFlags & 0x100) {
        return false;
    }
    switch (pRTLight->m_eLightType) {
    case eNEWLight_Spot:
    case eNEWLight_Point:
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("world/chunkresolve", cChunkResolve_calcMaxLightDistance);
#ifdef SKIP_ASM
/**
 * Returns how far a light reaches before its strength falls to @p divisor.
 *
 * The strength is the light's m_fIntensity times m_fRGBIntensity. By the falloff type m_cDecayRate: 1 gives
 * strength / @p divisor x 100, 2
 * the square root of that ratio x 100, 3 the cube root (logf log, expf exp of a third) x 100; any
 * other type gives 1e7. No C caller in the source.
 *
 * @param light  the tLightRecord
 * @param divisor  the threshold strength
 * @return the distance
 */
float cChunkResolve::calcMaxLightDistance(tLightRecord* light, float divisor)
{
    float prod = light->m_fIntensity * light->m_fRGBIntensity;
    float ratio = prod / divisor;
    switch (light->m_cDecayRate) {
    case DECAY_LINEAR:
        return ratio * 100.0f;
    case DECAY_EXPONENTIAL2: {
        float root;
        root = SqrtF(ratio);
        return root * 100.0f;
    }
    case DECAY_EXPONENTIAL3:
    {
        float third = 1.0f / 3.0f;
        float logRatio = logf(ratio);
        return expf(logRatio * third) * 100.0f;
    }
    default:
        return 1e7f;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("world/chunkresolve", cChunkResolve_construct);
#ifdef SKIP_ASM
// PORT: cMemMan_alloc called as the game's operator new(size, tag, flags, align).

/**
 * Creates the PS2 chunk resolver: allocates it ("cPS2ChunkResolve", 0x14 bytes), runs the base constructor
 * and stores the cPS2ChunkResolve vtable.
 *
 * @return the new resolver
 */
extern "C" void* cChunkResolve_construct()
{
    return new ("cPS2ChunkResolve", 0, 0) cPS2ChunkResolve;
}
#endif
