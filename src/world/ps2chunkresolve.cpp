#include "common.h"
#include "bx/math3d.h"
#include "visualfx/lensfx.h"
#include "object/rollermodifier.h"
#include "world/instancerecord.h"
#include "visualfx/worldlightman.h"
#include "world/worldrecords.h"
#include "sound/ssxaudio.h"
#include "util/list.h"
#include "world/ps2chunkresolve.h"
#include "render/ps2graphicsman.h"
#include "world/world.h"
#include "scripter/ssxscriptengine.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "world/worldcache.h"
#include "render/ps2lightman.h"
#include "ai/ai.h"
#include "be/be.h"
#include "render/occlusionman.h"
#include "worldpainter/worldpainterman.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "camera/trigger/cameratriggerman.h"
#include "fe/hudradar.h"
#include "sound/audiointerface.h"
#include "visualfx/avalanche.h"
#include "world/wscriptcache.h"

//100%
INCLUDE_ASM("world/ps2chunkresolve", _$_16cPS2ChunkResolve);
#ifdef SKIP_ASM
/**
 * Destroys a PS2 chunk resolver: runs its cleanup (cPS2ChunkResolve::purge, whose body is empty), then the base
 * destructor. On Tour calls this destructor cPspChunkResolve::~cPspChunkResolve.
 */
cPS2ChunkResolve::~cPS2ChunkResolve()
{
    purge();
}
#endif

//100%
INCLUDE_ASM("world/ps2chunkresolve", init__16cPS2ChunkResolvePQ24nash4Nash);
#ifdef SKIP_ASM
/**
 * Initialises the PS2 chunk resolver for the current world.
 *
 * Stores cWorld_m_pTheWorld at +0x0 (On Tour mp_World), @p pNash at +0xC (On Tour mp_Nash) and the world cache header's
 * image count (the short at +0x2A; On Tour m_iNumImages = getNumImages()) at +0x10. Virtual slot 2, called by
 * cWorldCache::init.
 *
 * @param pNash  the texture manager handle cWorldCache::init passes on (On Tour nash::Nash* pNash)
 */
void cPS2ChunkResolve::init(nash::Nash* pNash)
{
    cWorld* w = cWorld_m_pTheWorld;
    mp_Nash = pNash;
    mp_World = w;
    m_iNumImages = w->m_pWorldCache->mp_DataHeader->m_iTable[9];
}
#endif

//100%
INCLUDE_ASM("world/ps2chunkresolve", purge__16cPS2ChunkResolve);
#ifdef SKIP_ASM
/**
 * Releases the PS2 chunk resolver's platform data; does nothing in this build.
 */
void cPS2ChunkResolve::purge()
{
}
#endif

//100%
INCLUDE_ASM("world/ps2chunkresolve", resolve__16cPS2ChunkResolveiUiPc);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.

// PORT: the unit declares this later returning void*; bind this char* view by symbol.
char* cAudioInterface_getGame_AE68() __asm__("getGame__15cAudioInterface");
extern "C" void InitWorldAudioFile__11cWorldSoundPc(void* self, void* obj, unsigned int arg);
extern char* SSXApp_AE68 __asm__("SSXApp");
extern "C" bool cAI_swaploadInjectedPathFile(void* self, int a, unsigned int b, void* obj);
extern "C" void load1__13cWScriptCacheii(void* self, int a, void* obj);
void cBEMissionInterface_addStreamData_AE68(void* self, int a, void* p, int v) __asm__("addStreamData__19cBEMissionInterface");
extern "C" void cSSXAudio_AttachAudioBank(void* self, unsigned int arg, void* obj);

/**
 * Fixes up a chunk of streamed world data after it loads, by data type, and hands it to its owner.
 *
 * Models, instances, splines and the like are resolved through the resolver's own virtuals, and several go
 * into the space hash by their bounding box. Textures ("strm_tex") and light pages ("strm_lpg") go to the
 * graphics manager; others go to the world painter (15), the world-script cache (16), the script engine's
 * anchor table (18), the AI path data (14, freed if refused) and other systems.
 *
 * @param msg  the data type (On Tour eBxStreamDataType)
 * @param RID  the resource id (low byte: section; the rest: index)
 * @param obj  the loaded data (On Tour pData)
 * @return @p obj
 */
void* cPS2ChunkResolve::resolve(int msg, unsigned int RID, char* obj)
{
    // the message type selects the record type obj (the loaded chunk) holds
    switch (msg) {
    case kBxStreamData_Patch: {
        tPatchRecord* patch = (tPatchRecord*)obj;
        patch->m_sTextures[1] += m_iNumImages;
        mp_Nash->addnode(nash::patch, &patch->m_iIntersect,
                         tBoundBox(as3Vector(patch->m_fvMin), as3Vector(patch->m_fvMax)));
        break;
    }
    case kBxStreamData_Image: {
        cPS2GraphicsMan* w = cGraphicsMan_TheGraphicsMan;
        w->AddTexture((const SHAPE*)obj, "strm_tex", 0, 0, RID >> 8);
        break;
    }
    case kBxStreamData_LightPage: {
        cPS2GraphicsMan* w = cGraphicsMan_TheGraphicsMan;
        w->AddTexture((const SHAPE*)obj, "strm_lpg", 0, 0, (RID >> 8) + m_iNumImages);
        break;
    }
    case kBxStreamData_Instance: {
        tInstanceRecord* inst = (tInstanceRecord*)obj;
        resolveInstance(inst);
        mp_Nash->addnode(nash::instance, &inst->m_iIntersect,
                         tBoundBox(as3Vector(inst->m_fvMin), as3Vector(inst->m_fvMax)));
        break;
    }
    case kBxStreamData_Model:
        resolveModel((tModelRecord*)obj);
        break;
    case kBxStreamData_Material:
        resolveMaterial((tMaterialRecord*)obj);
        break;
    case kBxStreamData_RealTimeLight: {
        tLightRecord* light = (tLightRecord*)obj;
        if (resolveLight(light)) {
            light->m_iIntersect.settype(kSNT_Light);
            mp_Nash->addnode(nash::typed, &light->m_iIntersect,
                             tBoundBox(as3Vector(light->m_fvMin), as3Vector(light->m_fvMax)));
        }
        break;
    }
    case kBxStreamData_HaloLight: {
        tHaloRecord* halo = (tHaloRecord*)obj;
        resolveHalo(halo);
        halo->m_iIntersect.settype(kSNT_Halo);
        mp_Nash->addnode(nash::typed, &halo->m_iIntersect,
                         tBoundBox(as3Vector(halo->m_fvMin), as3Vector(halo->m_fvMax)));
        break;
    }
    case kBxStreamData_Spline: {
        resolveSpline((tSplineRecord*)obj);
        tSplineSegmentRecord* segment = ((tSplineRecord*)obj)->m_HeaderSeg;
        for (int i = 0; i < ((tSplineRecord*)obj)->m_iNumSegments; i++) {
            segment->m_iIntersect.settype(kSNT_SplineSegment);
            mp_Nash->addnode(nash::typed, &segment->m_iIntersect,
                             tBoundBox(as3Vector(segment->m_fvMin), as3Vector(segment->m_fvMax)));
            segment = segment->m_NextSeg;
        }
        break;
    }
    case kBxStreamData_ParticleInstance: {
        tParticleInstanceRecord* particles = (tParticleInstanceRecord*)obj;
        resolveParticleInstance(particles);
        particles->m_iIntersect.settype(kSNT_FogVol);
        mp_Nash->addnode(nash::typed, &particles->m_iIntersect,
                         tBoundBox(as3Vector(particles->m_fvMin), as3Vector(particles->m_fvMax)));
        break;
    }
    case kBxStreamData_ParticleModel:
        resolveParticleModel((tParticleModelRecord*)obj);
        break;
    case kBxStreamData_CollideModel:
        resolveCollideModel(RID, (tCollideModelRecord*)obj);
        break;
    case kBxStreamData_IcePick:
        InitWorldAudioFile__11cWorldSoundPc(*(void**)(cAudioInterface_getGame_AE68() + 0x4C), obj, RID);
        break;
    case kBxStreamData_CameraFile:
        gCamTriggerMan_resolve((void*)RID, (int)obj);
        break;
    case kBxStreamData_WorldPainter:
        if (cWorld_m_pTheWorld) {
            cWorld_m_pTheWorld->m_pWorldPainterMan->load1(RID & 0xFF, (tWPHeader*)obj);
        }
        break;
    case kBxStreamData_ColdSpell:
        if (cWorld_m_pTheWorld) {
            int sectionIdx = RID & 0xFF;
            load1__13cWScriptCacheii((char**)cWorld_m_pTheWorld->m_pWScriptCache, sectionIdx, obj);
            ((cGame*)getGame())->loadWScriptManSection(sectionIdx);
        }
        break;
    case kBxStreamData_NISTable:
        ScriptEngine->AttachAnchorDataTable(RID & 0xFF, (unsigned int*)obj);
        break;
    case kBxStreamData_AudioBank:
        cSSXAudio_AttachAudioBank(cAudioInterface::bxAudio(), RID, obj);
        break;
    case kBxStreamData_Mission:
        cBEMissionInterface_addStreamData_AE68(cBE::getBE()->getInterface(10), RID & 0xFF, obj + 4, *(int*)obj);
        break;
    case kBxStreamData_Radar:
        setRadarCourseData((sRadarHeader*)obj);
        break;
    case kBxStreamData_VisCurtain:
        ((cOcclusionMan*)getOcclusionMan())->addVisCurtain((tVisCurtainRecord*)obj);
        break;
    case kBxStreamData_AIPath:
        if (!cAI_swaploadInjectedPathFile(*(void**)(*(char**)(SSXApp_AE68 + 0x84) + 0xC), RID & 0xFF, RID >> 8, obj)) {
            if (obj) {
                cMemMan_free(obj);
            }
        }
        break;
    case kBxStreamData_Avalanche:
        cAvalanche::resolve(obj);
        break;
    }
    return obj;
}
#endif

//100%
INCLUDE_ASM("world/ps2chunkresolve", unresolve__16cPS2ChunkResolveUiUiPc);
#ifdef SKIP_ASM
// PORT: cBEMissionInterface::remStreamData is called with a second (byte) argument here.
void cBEMissionInterface_remStreamData_2(void* iface, unsigned char id) __asm__("remStreamData__19cBEMissionInterface");
extern "C" void gCamTriggerMan_unresolve(unsigned int param);
extern "C" void clearRadarCourseData(void* data);
extern "C" void UnAttachAudioBank__9cSSXAudioUi(void* p, unsigned int param, void* data);
extern "C" void PurgeWorldAudioFile__11cWorldSoundPc(void* p, void* data, unsigned int param);
extern "C" void unload__20cWorldPainterSection(void* entry);

/**
 * Undoes the resolve of a stream data chunk that is about to be unloaded.
 *
 * Dispatches on @p msg: spatial types take their nodes out of the world's spatial hash (nash::Nash::findkey,
 * nash::Cell::remnode) and free them; type 13 purges a world audio file (cWorldSound::PurgeWorldAudioFile), 15 unloads
 * a world-painter section (cWorldPainterSection::unload), 18 detaches a script anchor table, 20 unattaches an audio
 * bank, 19 removes mission stream data through BE interface 10, 11 removes an occlusion curtain
 * (cOcclusionMan::removeVisCurtain), 14 drops an AI file (cAI::removeInjectedFile) and 22 resets the avalanche; types
 * 17 and 21 go to gCamTriggerMan_unresolve and clearRadarCourseData. Other types need nothing.
 *
 * @param msg  stream data type of the chunk (On Tour eBxStreamDataType type)
 * @param resourceId  resource id of the chunk (On Tour RID)
 * @param data  the chunk's data (On Tour pData)
 * @return @p data, or 0 for type 14
 */
void* cPS2ChunkResolve::unresolve(unsigned int msg, unsigned int resourceId, char* data)
{
    switch (msg) {
    case kBxStreamData_Material:
        break;
    case kBxStreamData_Patch: {
        tPatchRecord* patch = (tPatchRecord*)data;
        mp_Nash->remnode(nash::patch, &patch->m_iIntersect,
                         tBoundBox(as3Vector(patch->m_fvMin), as3Vector(patch->m_fvMax)));
        break;
    }
    case kBxStreamData_Image: {
        cPS2GraphicsMan* ps2GraphicsMan = cGraphicsMan_TheGraphicsMan;
        ps2GraphicsMan->RemoveTexture(resourceId >> 8);
        break;
    }
    case kBxStreamData_LightPage: {
        cPS2GraphicsMan* ps2GraphicsMan = cGraphicsMan_TheGraphicsMan;
        ps2GraphicsMan->RemoveTexture((resourceId >> 8) + m_iNumImages);
        break;
    }
    case kBxStreamData_Instance: {
        tInstanceRecord* inst = (tInstanceRecord*)data;
        mp_Nash->remnode(nash::instance, &inst->m_iIntersect,
                         tBoundBox(as3Vector(inst->m_fvMin), as3Vector(inst->m_fvMax)));
        break;
    }
    case kBxStreamData_Spline: {
        tSplineSegmentRecord* segment = ((tSplineRecord*)data)->m_HeaderSeg;
        for (int i = 0; i < ((tSplineRecord*)data)->m_iNumSegments; i++) {
            segment->m_iIntersect.settype(kSNT_SplineSegment);
            mp_Nash->remnode(nash::typed, &segment->m_iIntersect,
                             tBoundBox(as3Vector(segment->m_fvMin), as3Vector(segment->m_fvMax)));
            segment = segment->m_NextSeg;
        }
        break;
    }
    case kBxStreamData_RealTimeLight: {
        tLightRecord* light = (tLightRecord*)data;
        if (unresolveLight(light)) {
            light->m_iIntersect.settype(kSNT_Light);
            mp_Nash->remnode(nash::typed, &light->m_iIntersect,
                             tBoundBox(as3Vector(light->m_fvMin), as3Vector(light->m_fvMax)));
        }
        break;
    }
    case kBxStreamData_HaloLight: {
        tHaloRecord* halo = (tHaloRecord*)data;
        halo->m_iIntersect.settype(kSNT_Halo);
        mp_Nash->remnode(nash::typed, &halo->m_iIntersect,
                         tBoundBox(as3Vector(halo->m_fvMin), as3Vector(halo->m_fvMax)));
        break;
    }
    case kBxStreamData_ParticleInstance: {
        tParticleInstanceRecord* particles = (tParticleInstanceRecord*)data;
        particles->m_iIntersect.settype(kSNT_FogVol);
        mp_Nash->remnode(nash::typed, &particles->m_iIntersect,
                         tBoundBox(as3Vector(particles->m_fvMin), as3Vector(particles->m_fvMax)));
        break;
    }
    case kBxStreamData_IcePick:
        PurgeWorldAudioFile__11cWorldSoundPc(cAudioInterface::getGame()->WorldSound, data, resourceId);
        break;
    case kBxStreamData_CameraFile:
        gCamTriggerMan_unresolve(resourceId);
        break;
    case kBxStreamData_WorldPainter:
        if (cWorld_m_pTheWorld != 0) {
            unload__20cWorldPainterSection(((char**)(char**)cWorld_m_pTheWorld->m_pWorldPainterMan)[1] + (unsigned char)resourceId * 12);
        }
        break;
    case kBxStreamData_NISTable:
        ScriptEngine->DetachAnchorDataTable((unsigned char)resourceId);
        break;
    case kBxStreamData_AudioBank:
        UnAttachAudioBank__9cSSXAudioUi(cAudioInterface::bxAudio(), resourceId, data);
        break;
    case kBxStreamData_Mission:
        cBEMissionInterface_remStreamData_2(cBE::getBE()->getInterface(10), resourceId);
        break;
    case kBxStreamData_Radar:
        clearRadarCourseData(data);
        break;
    case kBxStreamData_VisCurtain:
        ((cOcclusionMan*)getOcclusionMan())->removeVisCurtain((tVisCurtainRecord*)data);
        break;
    case kBxStreamData_AIPath:
        data = 0;
        SSXApp->Game->AI->removeInjectedFile((unsigned char)resourceId);
        break;
    case kBxStreamData_Avalanche:
        cAvalanche::reset();
        break;
    }
    return data;
}
#endif

//100%
INCLUDE_ASM("world/ps2chunkresolve", resolveModel__16cPS2ChunkResolveP12tModelRecord);
#ifdef SKIP_ASM
/**
 * Fixes up a streamed model record on the PS2.
 *
 * Turns its m_MeshHeirarchy and m_MaterialBlock offsets into pointers, replaces each resource id in the material
 * block's list (GetMaterialRecordList) with its pointer, then calls resolveModelHeirarchy (virtual slot 6) and
 * cPS2ChunkResolve::resolveModelDma().
 *
 * @param pModel  the model record (On Tour tModelRecord*)
 * @return always 1
 */
// PORT: stores pointers in int fields (offset -> pointer fixup); not 64-bit safe.
int cPS2ChunkResolve::resolveModel(tModelRecord* pModel)
{
    int i = 0;
    *(int*)&pModel->m_MeshHeirarchy += (int)pModel;
    *(int*)&pModel->m_MaterialBlock += (int)pModel;
    tMaterialBlockRecord* block = pModel->m_MaterialBlock;
    tMaterialRecord** entry = block->GetMaterialRecordList();
    for (; i < block->m_iNumMaterials; i++, entry++) {
        *entry = mp_World->getMaterialResource((unsigned int)*entry);
    }
    resolveModelHeirarchy(pModel);
    this->resolveModelDma(pModel);
    return 1;
}
#endif

//100%
INCLUDE_ASM("world/ps2chunkresolve", resolveModelDma__16cPS2ChunkResolveP12tModelRecord);
#ifdef SKIP_ASM
extern "C" void fixupModelMeshes__16cPS2ChunkResolveP12tModelRecord(void* self, void* a1);

/**
 * Turns a streamed model's DMA data offset (m_pDmaData, +0x24) into a pointer and fixes up its mesh packets
 * (cPS2ChunkResolve::fixupModelMeshes).
 *
 * Called by cPS2ChunkResolve::resolveModel.
 *
 * @param model  the model record
 * @return 1
 */
// PORT: adds a pointer to an int field (offset -> pointer fixup); not 64-bit safe.
int cPS2ChunkResolve::resolveModelDma(tModelRecord* model)
{
    *(int*)&model->m_pDmaData += (int)model;
    fixupModelMeshes(model);
    return 1;
}
#endif

//100%
INCLUDE_ASM("world/ps2chunkresolve", fixupModelMeshes__16cPS2ChunkResolveP12tModelRecord);
#ifdef SKIP_ASM
extern "C" void fixupMesh__16cPS2ChunkResolvePvT1(void* self, void* item, void* list);



/**
 * Fixes up the DMA packets of each mesh of a model: cPS2ChunkResolve::fixupMesh on every non-null mesh in the model's list (count
 * +0x4, 16-byte entries at +0x8, mesh at +0x4).
 *
 * @param list  the tModelRecord
 * @return 1
 */
int cPS2ChunkResolve::fixupModelMeshes(tModelRecord* list)
{
    int n = list->m_iNumMeshes;
    tMeshHeirarchyRecord* entry = list->m_MeshHeirarchy;
    int i;
    for (i = 0; i < n; i++, entry++) {
        if (((void*)entry->m_Mesh) != 0) {
            fixupMesh(entry->m_Mesh, list);
        }
    }
    return 1;
}
#endif

//100%
INCLUDE_ASM("world/ps2chunkresolve", fixupMesh__16cPS2ChunkResolvePvT1);
#ifdef SKIP_ASM
extern "C" void patchSubMeshChain__16cPS2ChunkResolvePcT1i(void* self, void* obj, void* list, int index);

/**
 * Fixes up a mesh's DMA packets: cPS2ChunkResolve::patchSubMeshChain on each of its +0x1C sub-meshes (pointers at +0x20), with its index.
 *
 * @param vitem  the mesh
 * @param list  the tModelRecord
 * @return 1
 */
int cPS2ChunkResolve::fixupMesh(void* vitem, void* list)
{
    tMeshRecord* item = (tMeshRecord*)vitem;
    void** childPtr = (void**)item->m_pContexts;
    int i;
    for (i = 0; i < item->m_iNumContexts; i++, childPtr++) {
        patchSubMeshChain((char*)(*childPtr), (char*)list, i);
    }
    return 1;
}
#endif

//100%
INCLUDE_ASM("world/ps2chunkresolve", patchSubMeshChain__16cPS2ChunkResolvePcT1i);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern char D_2270[];
extern char D_22C8[];

/**
 * Patches one sub-mesh's DMA chain in place so it can be sent to VU1.
 *
 * Walks the chain from @p obj's +0x4 offset, relative to the model's data (+0x24), until a ret tag (ID 6). Each pair of
 * ref tags (ID 3) gets its offsets turned into addresses, and the last quadword of the second block gets the VIF code
 * MSCAL of a VU1 microprogram (0x14000000 | address >> 3): D_2270 for the first pair, D_22C8 for later ones. When bit
 * 31 of a tag's address is set (cleared here), or @p obj's flags have 0x60000, extra ref tags to the shared packets
 * cPS2ChunkResolve::mscal2400Packet, cPS2ChunkResolve::mscal2270Packet (first) or cPS2ChunkResolve::mscal22C8Packet
 * that func_003AD290 builds are written into the chain, ending with a ret
 * tag (0x60000000) before the chain's own end.
 *
 * @param obj  the sub-mesh
 * @param ctx  the tModelRecord
 * @param index  the sub-mesh index (unused)
 * @return 1
 */
int cPS2ChunkResolve::patchSubMeshChain(char* obj, char* ctx, int index)
{
    int done = 0;
    int first = 1;
    int split = 0;
    if (*(unsigned int*)obj & 0x60000) split = 1;
    char* tagPtr = (char*)(*(int*)(obj + 4) + *(int*)(ctx + 0x24));
    int64_t tag;
    do {
        tag = *(int64_t*)tagPtr;
        switch (((int)((tag << 4) >> 32)) & 7) {
        case kDMATag_REF: {
            if (*(unsigned int*)(tagPtr + 4) & 0x80000000) {
                split = 1;
                *(unsigned int*)(tagPtr + 4) &= 0x7FFFFFFF;
            }
            *(int*)(tagPtr + 4) = *(int*)(ctx + 0x24) + *(int*)(tagPtr + 4);
            tagPtr += 0x10;
            tag = *(int64_t*)tagPtr;
            int* ap = (int*)(tagPtr + 4);
            *ap = *(int*)(ctx + 0x24) + *ap;
            int qwc = ((int)tag) & 0xFFFF;
            tagPtr += 0x10;
            char* lastQword = *(char**)ap;
            lastQword += (qwc - 1) * 0x10;
            if (first) {
                *(int*)(lastQword + 8) = ((unsigned int)D_2270 >> 3) | 0x14000000;
            } else {
                *(int*)(lastQword + 8) = ((unsigned int)D_22C8 >> 3) | 0x14000000;
            }
            if (split) {
                char* next = tagPtr + 0x10;
                if ((((int)((*(int64_t*)next << 4) >> 32)) & 7) == kDMATag_RET) {
                    *(int64_t*)(tagPtr + 0x8) = 0;
                    *(int64_t*)tagPtr = ((ulong)(unsigned int)cPS2ChunkResolve::mscal2400Packet << 32) | 0x30000001;
                    if (first) {
                        *(int64_t*)(tagPtr + 0x10) = ((ulong)(unsigned int)cPS2ChunkResolve::mscal2270Packet << 32) |
                                                     0x30000001;
                        *(int64_t*)(tagPtr + 0x18) = 0;
                    } else {
                        *(int64_t*)(tagPtr + 0x10) = ((ulong)(unsigned int)cPS2ChunkResolve::mscal22C8Packet << 32) |
                                                     0x30000001;
                        *(int64_t*)(tagPtr + 0x18) = 0;
                    }
                    *(int64_t*)(tagPtr + 0x20) = 0x60000000;
                    *(int64_t*)(tagPtr + 0x28) = 0;
                } else {
                    if (*(unsigned int*)(tagPtr + 4) & 0x80000000) {
                        split = 1;
                        *(unsigned int*)(tagPtr + 4) &= 0x7FFFFFFF;
                    }
                    *(int*)(tagPtr + 4) = *(int*)(ctx + 0x24) + *(int*)(tagPtr + 4);
                    tagPtr = next;
                    tag = *(int64_t*)tagPtr;
                    ap = (int*)(tagPtr + 4);
                    *ap = *(int*)(ctx + 0x24) + *ap;
                    qwc = ((int)tag) & 0xFFFF;
                    tagPtr += 0x10;
                    lastQword = *(char**)ap;
                    lastQword += (qwc - 1) * 0x10;
                    *(int*)(lastQword + 8) = ((unsigned int)D_22C8 >> 3) | 0x14000000;
                    if (first) {
                        *(int64_t*)tagPtr = ((ulong)(unsigned int)cPS2ChunkResolve::mscal2270Packet << 32) | 0x30000001;
                    } else {
                        *(int64_t*)tagPtr = ((ulong)(unsigned int)cPS2ChunkResolve::mscal22C8Packet << 32) | 0x30000001;
                    }
                    *(int64_t*)(tagPtr + 0x8) = 0;
                    *(int64_t*)(tagPtr + 0x10) = ((ulong)(unsigned int)cPS2ChunkResolve::mscal22C8Packet << 32) |
                                                 0x30000001;
                    *(int64_t*)(tagPtr + 0x18) = 0;
                }
                tagPtr += 0x20;
            }
            first = 0;
            break;
        }
        case kDMATag_RET:
            tagPtr += 0x10;
            done = 1;
            break;
        }
    } while (done == 0);
    return 1;
}
#endif

//100%
INCLUDE_ASM("world/ps2chunkresolve", resolveInstance__16cPS2ChunkResolveP15tInstanceRecord);
#ifdef SKIP_ASM
extern "C" int resolveInstanceDma__16cPS2ChunkResolveP15tInstanceRecord(cPS2ChunkResolve* self, tInstanceRecord* a1);

/**
 * Fixes up a streamed instance record on the PS2.
 *
 * Replaces its model resource id (+0x80) with the model pointer, copies the model's +0xC word to +0x94,
 * clears +0x8C, stores the resolver's view at +0x88, rebuilds the flag word (+0x8) from it and calls
 * cPS2ChunkResolve::resolveInstanceDma().
 *
 * @param pInstance  the instance record (On Tour tInstanceRecord*)
 * @return always 1
 */
// PORT: stores pointers in int fields; not 64-bit safe.
int cPS2ChunkResolve::resolveInstance(tInstanceRecord* pInstance)
{
    tModelRecord* model = mp_World->getModelResource((unsigned int)pInstance->m_Model);
    pInstance->m_Model = model;
    pInstance->m_MaterialBlock = model->m_MaterialBlock;
    pInstance->m_pInstanceAudio = 0;
    pInstance->m_pCollideRecord = (tCollideRecord*)(m_pDummyCollideRecord);
    int x = m_pDummyCollideRecord->InitFlags & 0xFFFF0000;
    pInstance->m_iFlags = x | (x >> 16) | 2;
    this->resolveInstanceDma(pInstance);
    return 1;
}
#endif

//100%
INCLUDE_ASM("world/ps2chunkresolve", resolveInstanceDma__16cPS2ChunkResolveP15tInstanceRecord);
#ifdef SKIP_ASM
extern "C" void* patchInstanceChain__16cPS2ChunkResolveP15tInstanceRecordP12tModelRecordPv(cPS2ChunkResolve* self, tInstanceRecord* a1, tModelRecord* list, void* cur);

/**
 * Turns a streamed instance's DMA data offset (+0x98) into a pointer and fixes up its per-instance packets.
 *
 * For every sub-mesh of every mesh of the instance's model (+0x80, as in cPS2ChunkResolve::fixupModelMeshes), cPS2ChunkResolve::patchInstanceChain patches the next
 * chain in the instance's data, continuing where the previous one ended. Called by cPS2ChunkResolve::resolveInstance.
 *
 * @param instance  the tInstanceRecord
 * @return 1
 */
// PORT: stores a pointer in an int field (offset -> pointer fixup); not 64-bit safe.
int cPS2ChunkResolve::resolveInstanceDma(tInstanceRecord* instance)
{
    int i;
    tModelRecord* list;
    void* cur;
    *(int*)((char*)instance + 0x98) += (int)instance;
    list = instance->m_Model;
    cur = *(void**)((char*)instance + 0x98);
    int n = list->m_iNumMeshes;
    tMeshHeirarchyRecord* entry = list->m_MeshHeirarchy;
    for (i = 0; i < n; i++, entry++) {
        tMeshRecord* object = entry->m_Mesh;
        if (object != 0) {
            int j;
            for (j = 0; j < object->m_iNumContexts; j++) {
                cur = patchInstanceChain(instance, list, cur);
            }
        }
    }
    return 1;
}
#endif

//100%
INCLUDE_ASM("world/ps2chunkresolve", patchDmaChainNoSplit);
#ifdef SKIP_ASM
extern char D_2320[];
extern char D_2358[];

/**
 * Patches a DMA chain in place like cPS2ChunkResolve::patchSubMeshChain without the split handling, using the microprograms D_2320 (first
 * pair) and D_2358.
 *
 * Offsets are relative to @p ctx's +0x24 data. No C caller in the source.
 *
 * @param ignored0  unused
 * @param ignored1  unused
 * @param ctx  the record whose +0x24 data the offsets are relative to
 * @param tagPtr  the first DMA tag
 * @return the address after the ret tag
 */
extern "C" char* patchDmaChainNoSplit(int ignored0, int ignored1, char* ctx, char* tagPtr)
{
    int done = 0;
    int first = 1;
    int64_t tag;
    do {
        tag = *(int64_t*)tagPtr;
        switch (((int)((tag << 4) >> 32)) & 7) {
        case kDMATag_REF: {
            *(int*)(tagPtr + 4) = *(int*)(ctx + 0x24) + *(int*)(tagPtr + 4);
            tagPtr += 0x10;
            tag = *(int64_t*)tagPtr;
            int* ap = (int*)(tagPtr + 4);
            *ap = *(int*)(ctx + 0x24) + *ap;
            int qwc = ((int)tag) & 0xFFFF;
            tagPtr += 0x10;
            char* tail = *(char**)ap;
            tail += (qwc - 1) * 0x10;
            if (first) {
                *(int*)(tail + 8) = ((unsigned int)D_2320 >> 3) | 0x14000000;
                first = 0;
            } else {
                *(int*)(tail + 8) = ((unsigned int)D_2358 >> 3) | 0x14000000;
            }
            break;
        }
        case kDMATag_RET:
            tagPtr += 0x10;
            done = 1;
            break;
        }
    } while (done == 0);
    return tagPtr;
}
#endif

//100%
INCLUDE_ASM("world/ps2chunkresolve", patchInstanceChain__16cPS2ChunkResolveP15tInstanceRecordP12tModelRecordPv);
#ifdef SKIP_ASM
// PORT: pointers held in int; VU microprogram addresses.

/**
 * Patches one per-instance DMA chain in place, like cPS2ChunkResolve::patchSubMeshChain.
 *
 * The first ref of each pair points into the model's data (+0x24 of @p list), the second into the instance's own data
 * (+0x98 of @p instance). MSCAL addresses are D_2270 for the first pair and D_22C8 after; a pair whose address has bit 31 set
 * gets the extra refs to cPS2ChunkResolve::mscal2400Packet (or two more converted refs) as in
 * cPS2ChunkResolve::patchSubMeshChain.
 *
 * @param instance  the tInstanceRecord
 * @param list  the tModelRecord
 * @param cur  the first DMA tag of this chain
 * @return the address after the ret tag (the next chain)
 */
// Walks one instance DMA chain: relocates the ref tags (+0x98 instance base for geometry, m_pDmaData for the
// rest) and patches each packet's MSCAL (first one D_2270, later ones D_22C8).
void* cPS2ChunkResolve::patchInstanceChain(tInstanceRecord* instance, tModelRecord* list, void* cur)
{
    tModelRecord* ctx = (tModelRecord*)list;
    char* tagPtr = (char*)cur;
    int done = 0;
    int first = 1;
    int64_t tag;
    do {
        tag = *(int64_t*)tagPtr;
        switch (((int)((tag << 4) >> 32)) & 7) {
        case kDMATag_REF: {
            int flag = 0;
            if (*(int*)(tagPtr + 4) & 0x80000000) {
                *(int*)(tagPtr + 4) &= 0x7FFFFFFF;
                flag = 1;
            }
            *(int*)(tagPtr + 4) = (int)ctx->m_pDmaData + *(int*)(tagPtr + 4);
            tagPtr += 0x10;
            tag = *(int64_t*)tagPtr;
            int* ap = (int*)(tagPtr + 4);
            *ap = *(int*)((char*)instance + 0x98) + *ap;
            int qwc = ((int)tag) & 0xFFFF;
            tagPtr += 0x10;
            char* lastQword = *(char**)ap;
            lastQword += (qwc - 1) * 0x10;
            if (first) {
                *(int*)(lastQword + 8) = ((unsigned int)D_2270 >> 3) | 0x14000000;
            } else {
                *(int*)(lastQword + 8) = ((unsigned int)D_22C8 >> 3) | 0x14000000;
            }
            if (flag) {
                char* next = tagPtr + 0x10;
                if ((((int)((*(int64_t*)next << 4) >> 32)) & 7) == kDMATag_RET) {
                    tag = *(int64_t*)tagPtr;
                    int addr = (int)ctx->m_pDmaData + *(int*)(tagPtr + 4);
                    qwc = ((int)tag) & 0xFFFF;
                    lastQword = (char*)addr + (qwc - 1) * 0x10;
                    if (first) {
                        *(int*)(lastQword + 8) = ((unsigned int)D_2270 >> 3) | 0x14000000;
                    } else {
                        *(int*)(lastQword + 8) = ((unsigned int)D_22C8 >> 3) | 0x14000000;
                    }
                    *(int64_t*)(tagPtr + 0x20) = 0x60000000;
                    *(int64_t*)(tagPtr + 0x10) = (int64_t)(0x30000000 | qwc) | ((int64_t)addr << 32);
                    *(int64_t*)(tagPtr + 0x00) = ((ulong)(unsigned int)cPS2ChunkResolve::mscal2400Packet << 32) |
                                                 0x30000001;
                    *(int64_t*)(tagPtr + 0x08) = 0;
                    *(int64_t*)(tagPtr + 0x18) = 0;
                    *(int64_t*)(tagPtr + 0x28) = 0;
                    tagPtr += 0x20;
                } else {
                    if (*(int*)(tagPtr + 4) & 0x80000000) {
                        *(int*)(tagPtr + 4) &= 0x7FFFFFFF;
                    }
                    *(int*)(tagPtr + 4) = (int)ctx->m_pDmaData + *(int*)(tagPtr + 4);
                    tagPtr = next;
                    tag = *(int64_t*)tagPtr;
                    ap = (int*)(tagPtr + 4);
                    *ap = *(int*)((char*)instance + 0x98) + *ap;
                    qwc = ((int)tag) & 0xFFFF;
                    tagPtr += 0x10;
                    lastQword = *(char**)ap;
                    lastQword += (qwc - 1) * 0x10;
                    *(int*)(lastQword + 8) = ((unsigned int)D_22C8 >> 3) | 0x14000000;
                    tag = *(int64_t*)tagPtr;
                    ap = (int*)(tagPtr + 4);
                    *ap = (int)ctx->m_pDmaData + *ap;
                    qwc = ((int)tag) & 0xFFFF;
                    tagPtr += 0x10;
                    lastQword = *(char**)ap;
                    lastQword += (qwc - 1) * 0x10;
                    if (first) {
                        *(int*)(lastQword + 8) = ((unsigned int)D_2270 >> 3) | 0x14000000;
                    } else {
                        *(int*)(lastQword + 8) = ((unsigned int)D_22C8 >> 3) | 0x14000000;
                    }
                    tag = *(int64_t*)tagPtr;
                    ap = (int*)(tagPtr + 4);
                    *ap = (int)ctx->m_pDmaData + *ap;
                    qwc = ((int)tag) & 0xFFFF;
                    tagPtr += 0x10;
                    lastQword = *(char**)ap;
                    lastQword += (qwc - 1) * 0x10;
                    *(int*)(lastQword + 8) = ((unsigned int)D_22C8 >> 3) | 0x14000000;
                }
            }
            first = 0;
            break;
        }
        case kDMATag_RET:
            tagPtr += 0x10;
            done = 1;
            break;
        }
    } while (done == 0);
    return tagPtr;
}
#endif
