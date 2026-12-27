#ifndef WORLD_PATCHRECORD_H
#define WORLD_PATCHRECORD_H

// tPatchRecord: one Bezier terrain patch of a world section (the records cGameRender::patchesinside / patchescrossing,
// cOverlapList::patches, tBezierPatchEntry::mpPatch and the rider's surface Patch point at). The PS2 renderer copies a
// record to the scratchpad and draws it from there (render/ps2bezierman), and caches its tessellation in the Bezier
// patch
// cache (render/beziercache cBezierCache::cachePatch).
// Size 0x1B0: [U] cPS2BezierMan::emitUniformPatch / cPS2BezierMan::emitMixedPatch / cPS2BezierMan::drawSnowSparkles copy 432 bytes of it to the scratchpad
// (scratchpad_loadSpareArea(obj, 432, 2)); [O] the PSP record is likewise padded to a 16-byte multiple after its last field
// (tPatchRecord_PSP::m_PadBytes).
// Name and member names: [O] SSX On Tour's DWARF (struct tPatchRecord : tPatchRecord_PSP : _tPSPPatch, 0x290). Retail
// agrees with _tPSPPatch up to 0x140 (the PSP record adds m_fmControl[4][4][4] there); after it only the members that
// retail use places are named. Its vectors are the float-array tf* types ([O]; world/instancerecord.h).
// EA's header: unknown (On Tour's DWARF has no file). Local definitions it replaces: the patch views of
// render/ps2bezierman (patchRec / objData / patchCopy byte offsets) and render/particle (the mat / src parameters).
//
// Evidence tags: [O] On Tour's DWARF; [P] the July 2003 preview's asserts; [U] how retail code uses the field.

#include "layout.h"
#include "bx/math3d.h"
#include "world/instancerecord.h" /* tf3Vector */

struct tPatchRecord {
    nash::Node m_iIntersect;         // 0x000 [O] int m_iIntersect[2] (typed as tInstanceRecord's); [U] the nash link:
                                    //       FrustumIntersector::AddAllPatchesInside walks a cell's patch list
                                    //       (nodesinside[1]) through next
    short m_sSurfaceType;           // 0x008 [O]; [U] terrainIntersect (src/intersect/worldsphtree.cpp, view
                                    //       sTriObj_333EF8 id) copies it into the hit's surface type
    unsigned short m_sSurfaceFlags; // 0x00A [O] short; [U] terrainIntersect tests & 0x41 (lhu)
    // The m_sSurfaceFlags bits a patch needs for collision (name ours): [U] terrainIntersect and
    // TerrainCallback::intersectpatch skip a patch unless both are set; cWorldCache::activateSectionPatches sets 0x40
    // on each patch of a section that comes in (no retail write of 0x01 seen).
    enum { kCollideFlags = 0x41 };
    // A texture layer's type, 3 bits per layer in m_iFlags (names ours). [U] cRenderStateMan::calculatePatchColour
    // samples a kPatchLayer_Lightmap layer in the m_fMapScale rectangle (the lightmap UVs, cBezierCache::fillPatchLightmapUVs) and a
    // kPatchLayer_Base layer at the m_fUV0 corner UVs, giving its base and lightmap colours.
    enum ePatchLayerType { kPatchLayer_Base = 1, kPatchLayer_Lightmap = 5 };
    int m_iFlags;                   // 0x00C [O]; [U] bezierman: 0x800000 snow sparkle (cPS2BezierMan::addSnowSparklePass), 0x600000 shine
                                    //       (cPS2BezierMan::emitUniformPatch / CE20, Render_B370), 0x400000 (cPS2BezierMan::addShinePass), 0x180000
                                    //       pass selection (cPS2BezierMan::emitUniformPatch)
    // Its bits for the renderer (names ours).
    enum {
        kClampU = 0x80000, kClampV = 0x100000, kClampUV = 0x180000,     // the texture does not repeat
        kShineByAlpha = 0x400000,       // shine as the texture's alpha has it
        kShine = 0x600000,              // either bit: ice or wet snow
        kSparkles = 0x800000
    };
    float m_fMapScale[4];           // 0x010 [O]; [U] cBezierCache::fillPatchLightmapUVs: the lightmap-UV rectangle (origin +0x10, size +0x18)
    float m_fUV0[2][4];             // 0x020 [O]; [U] cBezierCache::fillPatchUVs: the four corner UVs (+0x20 / +0x28 first row,
                                    //       +0x30 / +0x38 last row)
    float m_fBm0[4][4];             // 0x040 [O]; [U] cBezierCache::evalPatchPositions / cBezierCache::computePatchNormals load the 16 coefficient rows from
                                    //       +0x40 (four 4x4 power-basis blocks); cPS2BezierMan::addSnowSparklePass copies them
    float m_fBm1[4][4];             // 0x080 [O]; [U] as m_fBm0
    float m_fBm2[4][4];             // 0x0C0 [O]; [U] as m_fBm0
    float m_fBm3[4][4];             // 0x100 [O]; [U] as m_fBm0
    tf4Vector m_fvBSphere;          // 0x140 [O] name (On Tour's sits elsewhere in its larger record); [U] the bounding
                                    //       sphere: FrustumIntersector_crossingpatch loads it into vf22 for the VU0
                                    //       box test (as crossinginstance does tInstanceRecord::m_fvBSphere);
                                    //       AddAllPatchesInside sphere-tests it (microprogram 0xEF0)
    unsigned int m_RID;             // 0x150 [O] tResourceID m_RID (On Tour's name; placed by retail use); [U] the
                                    //       patch's id: cAirMotion::resolve / cGroundMotion_setupGroundVectors copy it
                                    //       to the rider's mGroundPolyId, cAirPredictor::simStep to GuessLandPatchRID,
                                    //       the ground hit sort (isBetter_13D1B8) compares it unsigned
    tStreamMap m_SMap;              // 0x154 [O] (in On Tour after the box); [U] FrustumIntersector_crossingpatch /
                                    //       AddAllPatchesInside: section +0x155 (lbu), hull page +0x156 (lh), tested
                                    //       as crossinginstance tests tInstanceRecord::m_SMap
    tf3Vector m_fvMin;              // 0x158 [O] (after the bound sphere in On Tour); [U] cPS2BezierMan::testProjectiveTextureHits passes it as Min
                                    //       of cPS2GraphicsMan::CheckProjectiveTexturesHits ([O] (const t4Vector& Min,
                                    //       const t4Vector& Max)); cPS2BezierMan::addSnowSparklePass: the box diagonal (sparkle count)
    tf3Vector m_fvMax;              // 0x164 [O]; [U] cPS2BezierMan::testProjectiveTextureHits: Max; cPS2BezierMan::addSnowSparklePass
    t3Vector m_corners[4];          // 0x170 name ours; the points (0, 0), (0, 1), (1, 0), (1, 1): docs/port/TERRAIN.md
    short m_sTextures[3];           // 0x1A0 [O]; [U] cPS2BezierMan::emitUniformPatch: +0x1A0 / +0x1A2 go into the draw state's two texture
                                    //       ids (and the deferred entry's tex / tex2); cPS2BezierMan::addShinePass: +0x1A4 = the shine
                                    //       texture (mSpecTexID when negative)
    short m_sCacheRecord[3];        // 0x1A6 [P] assert "Patch->m_sCacheRecord[Size] < 0"; [U] cBezierCache::cachePatch stores the
                                    //       cache record index at +0x1A6[lod]; cPS2BezierMan::AddPatch reads +0x1A6 / +0x1A8 /
                                    //       +0x1AA into tBezierPatchEntry::unk_0C
    char unk_1AC[0x4];              // 0x1AC padding to the 0x1B0 size

    // The UVs at a corner: 0 and 1 the first row's ends, 2 and 3 the last row's.
    const t2Vector& getCornerUV(int corner) const { return ((const t2Vector*)m_fUV0)[corner]; }
    // Its rectangle in the lightmap.
    const t2Vector& getLightmapOffset() const { return ((const t2Vector*)m_fMapScale)[0]; }
    const t2Vector& getLightmapSize() const { return ((const t2Vector*)m_fMapScale)[1]; }
};

CHECK_OFFSET(tPatchRecord, m_iIntersect, 0x000);
CHECK_OFFSET(tPatchRecord, m_sSurfaceType, 0x008);
CHECK_OFFSET(tPatchRecord, m_sSurfaceFlags, 0x00A);
CHECK_OFFSET(tPatchRecord, m_iFlags, 0x00C);
CHECK_OFFSET(tPatchRecord, m_fMapScale, 0x010);
CHECK_OFFSET(tPatchRecord, m_fUV0, 0x020);
CHECK_OFFSET(tPatchRecord, m_fBm0, 0x040);
CHECK_OFFSET(tPatchRecord, m_fBm1, 0x080);
CHECK_OFFSET(tPatchRecord, m_fBm2, 0x0C0);
CHECK_OFFSET(tPatchRecord, m_fBm3, 0x100);
CHECK_OFFSET(tPatchRecord, m_fvBSphere, 0x140);
CHECK_OFFSET(tPatchRecord, m_RID, 0x150);
CHECK_OFFSET(tPatchRecord, m_SMap, 0x154);
CHECK_OFFSET(tPatchRecord, m_fvMin, 0x158);
CHECK_OFFSET(tPatchRecord, m_fvMax, 0x164);
CHECK_OFFSET(tPatchRecord, m_corners, 0x170);
CHECK_OFFSET(tPatchRecord, m_sTextures, 0x1A0);
CHECK_OFFSET(tPatchRecord, m_sCacheRecord, 0x1A6);
CHECK_OFFSET(tPatchRecord, unk_1AC, 0x1AC);
CHECK_SIZE(tPatchRecord, 0x1B0);

#endif /* WORLD_PATCHRECORD_H */
