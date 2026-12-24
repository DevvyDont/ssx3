#include "common.h"
#include "vu0.h"
#include "be/beintoption.h"
#include "util/consoleconfig.h"
#include "intersect/bxnash.h"
#include "main/game.h"
#include "ai/ai.h"
#include "world/worldrecords.h"
#include "world/instancerecord.h"
#include "render/occlusionman.h"
#include "bx/math3d.h"
#include "main/gamerender.h"
#include "sound/ssxaudio.h"
#include "render/ps2graphicsman.h"
#include "world/world.h"
#include "scripter/ssxscriptengine.h"
#include "main/ssxapp.h"
#include "render/graphicsman.h"
#include "main/loadindicator.h"
#include "util/locale.h"
#include "world/patchrecord.h"
#include "world/worldcache.h"
#include "visualfx/lensfx.h"
#include "main/streampause.h"
#include "camera/camera.h"      // cSimpleCamera: the host layout check of sCam_22B008
#include "main/loadscreens.h"
#include "object/skybox.h"
#include "fe/fereal.h"
#include "fe/debugfe.h"
#include "vu0prog.h"
#include "pc_hook.h"
#include "animation/rideranimbase.h"
#include "movie/mcoverlaymanager.h"
#include "render/garbageman.h"
#include "render/lightman.h"
#include "ui/uiengine.h"
#include "wscript/wscriptman.h"
#include "be/beintnewrace.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "fe/fepopupconfirm.h"
#include "render/bezierman.h"
#include "ui/uivector.h"

//100%
INCLUDE_ASM("main/frustum", vu0_storeTwoMatrices);
#ifdef SKIP_ASM
/**
 * Stores two 4x4 matrices in VU0 data memory, eight quadwords from the address 0x40 put in vi1.
 *
 * The matrices go in order, @p firstMatrix then @p secondMatrix, with vsqi (which advances vi1 by one quadword).
 * FrustumIntersector::FrustumIntersector calls it with its two matrices before gathering the visible world.
 *
 * @param firstMatrix  the first 4x4 matrix (16-byte aligned)
 * @param secondMatrix  the second 4x4 matrix (16-byte aligned)
 */
// Upload two 4x4 matrices (a, b) to VU0 data memory starting at quadword 0x40 (vi1 counts quadwords).
// PORT: PS2-only VU0 inline asm (ctc2/lqc2/vsqi); other builds store the matrices in gVu0Frustum
// (include/vu0prog.h).
extern "C" void vu0_storeTwoMatrices(const t4Matrix* firstMatrix, const t4Matrix* secondMatrix)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        ".set noreorder\n"
        "ctc2.ni   %0, $vi1\n"
        "lqc2      $vf1, 0x0(%1)\n"
        "lqc2      $vf2, 0x10(%1)\n"
        "lqc2      $vf3, 0x20(%1)\n"
        "lqc2      $vf4, 0x30(%1)\n"
        "vsqi.xyzw $vf1, ($vi1++)\n"
        "vsqi.xyzw $vf2, ($vi1++)\n"
        "vsqi.xyzw $vf3, ($vi1++)\n"
        "vsqi.xyzw $vf4, ($vi1++)\n"
        "lqc2      $vf1, 0x0(%2)\n"
        "lqc2      $vf2, 0x10(%2)\n"
        "lqc2      $vf3, 0x20(%2)\n"
        "lqc2      $vf4, 0x30(%2)\n"
        "vsqi.xyzw $vf1, ($vi1++)\n"
        "vsqi.xyzw $vf2, ($vi1++)\n"
        "vsqi.xyzw $vf3, ($vi1++)\n"
        "vsqi.xyzw $vf4, ($vi1++)\n"
        ".set reorder\n"
        :
        : "r"(0x40), "r"(firstMatrix), "r"(secondMatrix)
        : "memory");
#else
    gVu0Frustum.view = *firstMatrix;
    gVu0Frustum.guardBand = *secondMatrix;
#endif /* EE_INLINE_ASM */
}
#endif

//100%
INCLUDE_ASM("main/frustum", func_00229F80__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: FrustumIntersector::FrustumIntersector calls it right after vu0_storeTwoMatrices.
 */
void func_00229F80(void* self)
{
}
#endif

//100%
INCLUDE_ASM("main/frustum", vu0_storeVectorAndMatrix);
#ifdef SKIP_ASM
/**
 * Stores a vector and a 4x4 matrix (five quadwords) in VU0 data memory at quadword 80 + 5 * @p index.
 *
 * cOcclusionMan_updateView (movie player) calls it.
 *
 * @param index  the slot
 * @param vector  the vector (16-byte aligned)
 * @param matrix  the 4x4 matrix (16-byte aligned)
 */
// Upload a vector plus a 4x4 matrix (5 qwords) to VU0 data memory slot `index`,
// starting at qword 0x50 + index * 5.
// PORT: PS2-only VU0 inline asm (ctc2/lqc2/vsqi); other builds store the slot in gVu0Occluders
// (include/vu0prog.h).
extern "C" void vu0_storeVectorAndMatrix(int index, const t4Vector* vector, const t4Matrix* matrix)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        ".set noreorder\n"
        "ctc2.ni   %0, $vi1\n"
        "lqc2      $vf1, 0x0(%1)\n"
        "lqc2      $vf2, 0x0(%2)\n"
        "lqc2      $vf3, 0x10(%2)\n"
        "lqc2      $vf4, 0x20(%2)\n"
        "lqc2      $vf5, 0x30(%2)\n"
        "vsqi.xyzw $vf1, ($vi1++)\n"
        "vsqi.xyzw $vf2, ($vi1++)\n"
        "vsqi.xyzw $vf3, ($vi1++)\n"
        "vsqi.xyzw $vf4, ($vi1++)\n"
        "vsqi.xyzw $vf5, ($vi1++)\n"
        ".set reorder\n"
        :
        : "r"(index * 5 + 80), "r"(vector), "r"(matrix)
        : "memory");
#else
    Vu0OccluderVolume& slot = gVu0Occluders[index];
    int row;
    slot.planes[0] = *vector;
    for (row = 0; row < 4; row++)
        slot.planes[1 + row] = matrix->row[row];
#endif /* EE_INLINE_ASM */
}
#endif

//100%
INCLUDE_ASM("main/frustum", FrustumIntersector_crossinginstance);
#ifdef SKIP_ASM
struct sVisEnt_9FC8 {
    int a;
    int f4;
};
struct sVisRec_9FC8 {
    int f0;
    int pad[5];
};
struct sVisTbl_9FC8 {
    char pad0[0x20];
    sVisEnt_9FC8 ent[0x7A];
    sVisRec_9FC8 rec[1];
};

#ifdef HOST
// The host's FrustumIntersector has larger lists (gamerender.h, round GB1): this view keeps its fields at the host's
// offsets (world, numinstancesinside .. lastinstance), which differ from the PS2's below.
struct sVisOwner_9FC8 {
    char pad0[__builtin_offsetof(FrustumIntersector, world)];
    char **tblp;
    char pad94[__builtin_offsetof(FrustumIntersector, numinstancesinside)
               - __builtin_offsetof(FrustumIntersector, world) - sizeof(char**)];
    int countA;
    void *nodesA[kFrustumMaxInstancesInside];
    int countB;
    void *nodesB[kFrustumMaxInstancesCrossing];
    void *last;
};
typedef char check_sVisOwner_9FC8_last[__builtin_offsetof(sVisOwner_9FC8, last) ==
                                       __builtin_offsetof(FrustumIntersector, lastinstance) ? 1 : -1];
#else
struct sVisOwner_9FC8 {
    char pad0[0x90];
    char **tblp;                  // 0x90
    char pad94[0x209C - 0x94];
    int countA;                   // 0x209C
    void *nodesA[0x800];          // 0x20A0
    int countB;                   // 0x40A0
    void *nodesB[0x400];          // 0x40A4
    void *last;                   // 0x50A4
};
#endif /* HOST */

static inline int visOk_9FC8(sVisOwner_9FC8 *self, char *vvnode)
{
    tInstanceRecord* vnode = (tInstanceRecord*)vvnode;
    tInstanceRecord* node = (tInstanceRecord*)vnode;
    if ((node->m_iFlags & 3) != 3) {
        return 0;
    }
    sVisTbl_9FC8 *tbl = (sVisTbl_9FC8 *)*self->tblp;
    if (node->m_SMap.m_uiSectionID == 0xFF) {
        return 1;
    }
    if ((tbl->ent[node->m_SMap.m_uiSectionID].f4 ^ 6) == 0) {
        return tbl->rec[node->m_SMap.m_iHullID].f0 == 3;
    }
    return 0;
}

// PORT: PS2-only VU0 microprogram call (lqc2/ctc2/vcallms/cfc2) at 0xDB8; other builds call Vu0ClassifyObject
// (include/vu0prog.h) and keep its result in pendingTestResult, as the PS2 keeps it in vi1.
extern "C" void FrustumIntersector_crossinginstance_impl(sVisOwner_9FC8 *self, void *vnode, int frustum) __asm__("FrustumIntersector_crossinginstance");
/**
 * Files the previously tested world node by its VU0 frustum result, then starts the test for @p vnode.
 *
 * Reads the last microprogram's result (cfc2 of vi1) and files the pending node (+0x50A4): result 0 or 3 appends it to
 * the list at +0x20A0 (count +0x209C, 0x800 entries), 4 to the list at +0x40A4 (count +0x40A0, 0x400 entries), 1 or 2
 * drops it. Then @p vnode becomes pending. A node is tested only when the low two bits of its flags (+0x8) are set and
 * it is resident: its section byte (+0x7D) is 0xFF, or that section's state in the world cache's view is 6 and its hull
 * page (+0x7E) is loaded (m_State 3), the cache being m_pWorldCache of the world at +0x90. Otherwise the call returns
 * at once and the pending node waits for the next call. The test loads the node's box (+0x60 min, +0x6C max, w = 1) and
 * the vector at +0x50 into vf20-vf22 and @p frustum into vi14, and starts the VU0 microprogram at 0xDB8 (vcallms).
 * FrustumIntersector_AddAllInstancesCrossing calls it for each node, then once with null to file the last one.
 *
 * @param vnode  the node to test, or null to file the pending node
 * @param frustum  the occluder mask put in vi14 for the microprogram (0: no occluder test)
 */
extern "C" void FrustumIntersector_crossinginstance_impl(sVisOwner_9FC8 *self, void *vnode, int frustum)
{
    tInstanceRecord* node = (tInstanceRecord*)vnode;
    unsigned int testResult;
#if !EE_INLINE_ASM
    // the previous object's result, which the PS2 reads from VU0's vi1 in each branch below
    FrustumIntersector* intersector = (FrustumIntersector*)self;
    testResult = intersector->pendingTestResult;
#endif /* !EE_INLINE_ASM */

    if (((char*)node) != 0) {
        if (!visOk_9FC8(self, ((char*)node))) {
            return;
        }
        {
            float lo[4] __attribute__((aligned(16)));
            float hi[4] __attribute__((aligned(16)));
            lo[0] = node->m_fvMin.m[0];
            lo[1] = node->m_fvMin.m[1];
            lo[2] = node->m_fvMin.m[2];
            hi[0] = node->m_fvMax.m[0];
            hi[1] = node->m_fvMax.m[1];
            hi[2] = node->m_fvMax.m[2];
            lo[3] = 1.0f;
            hi[3] = 1.0f;
#if EE_INLINE_ASM
            __asm__ __volatile__("cfc2.i    %0, $vi1\n" : "=r"(testResult));
            __asm__ __volatile__(
                "lqc2      $vf20, 0x0(%0)\n"
                "lqc2      $vf21, 0x0(%1)\n"
                "lqc2      $vf22, 0x0(%2)\n"
                "ctc2.ni   %3, $vi14\n"
                "vcallms   0xDB8\n"
                :
                : "r"(lo), "r"(hi), "r"((char*)&node->m_fvBSphere), "r"(frustum));
#else
            intersector->pendingTestResult = Vu0ClassifyObject(frustum, node->m_fvMin, node->m_fvMax,
                                                               node->m_fvBSphere);
#endif /* EE_INLINE_ASM */
        }
    } else {
#if EE_INLINE_ASM
        __asm__ __volatile__("cfc2.i    %0, $vi1\n" : "=r"(testResult));
#endif /* EE_INLINE_ASM */
    }
    switch (testResult) {
    case 0:
    case 3:
        if (self->last != 0) {
#ifdef HOST
            if (FRUSTUM_LIST_ROOM(kFrustumInstancesInside, intersector->instancesinside, self->countA))
#endif /* HOST */
            self->nodesA[self->countA++] = self->last;
        }
        break;
    case 1:
    case 2:
        break;
    case 4:
        if (self->last != 0) {
#ifdef HOST
            if (FRUSTUM_LIST_ROOM(kFrustumInstancesCrossing, intersector->instancescrossing, self->countB))
#endif /* HOST */
            self->nodesB[self->countB++] = self->last;
        }
        break;
    }
    self->last = ((char*)node);
}
#endif

//100%
INCLUDE_ASM("main/frustum", FrustumIntersector_crossingpatch);
#ifdef SKIP_ASM
static inline int visOk_A128(FrustumIntersector *self, tPatchRecord *node)
{
    int idx = node->m_SMap.m_iHullID;
    cWorldCache *cache = self->world->m_pWorldCache;
    if (idx < 0) {
        return 0;
    }
    if ((cache->m_WorldView.mp_SectionState[node->m_SMap.m_uiSectionID].state ^ 6) == 0) {
        return cache->m_HullPages[idx].m_State == 3;
    }
    return 0;
}

// PORT: PS2-only VU0 microprogram call (lqc2/ctc2/vcallms/cfc2) at 0xDB8; other builds call Vu0ClassifyObject
// (include/vu0prog.h) and keep its result in pendingTestResult, as the PS2 keeps it in vi1.
/**
 * Files the previously tested patch (a tPatchRecord) by its VU0 frustum result, then starts the test for @p vnode.
 *
 * Same pipeline as FrustumIntersector_crossinginstance for patches: the pending one is lastpatch; result 0 or 3
 * appends it to patchesinside (count numpatchesinside, 0x800 entries), 4 to patchescrossing (count
 * numpatchescrossing, 0x200 entries). A patch is tested only when its m_SMap hull page is not negative, the state of
 * its section in the world cache's view is 6 and the page is loaded (m_State 3). The test uses the box m_fvMin /
 * m_fvMax and m_fvBSphere. FrustumIntersector_AddAllPatchesCrossing calls it.
 *
 * @param vnode  the node to test, or null to file the pending node
 * @param frustum  the occluder mask put in vi14 for the microprogram (0: no occluder test)
 */
void FrustumIntersector::crossingpatch(void *vnode, unsigned int frustum)
{
    tPatchRecord *node = (tPatchRecord *)vnode;
    unsigned int testResult;
#if !EE_INLINE_ASM
    // the previous object's result, which the PS2 reads from VU0's vi1 in each branch below
    testResult = pendingTestResult;
#endif /* !EE_INLINE_ASM */

    if (node != 0) {
        if (!visOk_A128(this, node)) {
            return;
        }
        {
            float lo[4] __attribute__((aligned(16)));
            float hi[4] __attribute__((aligned(16)));
            lo[0] = node->m_fvMin.m[0];
            lo[1] = node->m_fvMin.m[1];
            lo[2] = node->m_fvMin.m[2];
            hi[0] = node->m_fvMax.m[0];
            hi[1] = node->m_fvMax.m[1];
            hi[2] = node->m_fvMax.m[2];
            lo[3] = 1.0f;
            hi[3] = 1.0f;
#if EE_INLINE_ASM
            __asm__ __volatile__("cfc2.i    %0, $vi1\n" : "=r"(testResult));
            __asm__ __volatile__(
                "lqc2      $vf20, 0x0(%0)\n"
                "lqc2      $vf21, 0x0(%1)\n"
                "lqc2      $vf22, 0x0(%2)\n"
                "ctc2.ni   %3, $vi14\n"
                "vcallms   0xDB8\n"
                :
                : "r"(lo), "r"(hi), "r"((char*)&node->m_fvBSphere), "r"(frustum));
#else
            pendingTestResult = Vu0ClassifyObject(frustum, node->m_fvMin, node->m_fvMax, node->m_fvBSphere);
#endif /* EE_INLINE_ASM */
        }
    } else {
#if EE_INLINE_ASM
        __asm__ __volatile__("cfc2.i    %0, $vi1\n" : "=r"(testResult));
#endif /* EE_INLINE_ASM */
    }
    switch (testResult) {
    case 0:
    case 3:
        if (lastpatch != 0) {
#ifdef HOST
            if (FRUSTUM_LIST_ROOM(kFrustumPatchesInside, patchesinside, numpatchesinside))
#endif /* HOST */
            patchesinside[numpatchesinside++] = lastpatch;
        }
        break;
    case 1:
    case 2:
        break;
    case 4:
        if (lastpatch != 0) {
#ifdef HOST
            if (FRUSTUM_LIST_ROOM(kFrustumPatchesCrossing, patchescrossing, numpatchescrossing))
#endif /* HOST */
            patchescrossing[numpatchescrossing++] = lastpatch;
        }
        break;
    }
    lastpatch = node;
}
#endif

//100%
INCLUDE_ASM("main/frustum", FrustumIntersector_crossingfogvolume);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Files the previously tested object by its VU0 frustum result, then starts the test for @p obj.
 *
 * Same pipeline as FrustumIntersector_crossinginstance without the residency checks: the pending object is
 * lastfogvolume, result 0 or 3 appends it to fogvolumesinside, 4 to fogvolumescrossing. The test uses the box
 * (m_fvMin / m_fvMax) and the bounding sphere (m_fvBSphere). FrustumIntersector_AddAllTypedCrossing calls it for
 * objects of type 7.
 *
 * @param obj  the object to test, or null to file the pending object
 * @param frustum  the occluder mask put in vi14 for the microprogram (0: no occluder test)
 */
// PORT: PS2-only VU0 microprogram call (lqc2/ctc2/vcallms/cfc2) at 0xDB8; other builds call Vu0ClassifyObject
// (include/vu0prog.h) and keep its result in pendingTestResult, as the PS2 keeps it in vi1.
// Files the previous object by the result of its test, then starts the test for this one.
void FrustumIntersector::crossingfogvolume(tParticleInstanceRecord* obj, unsigned int frustum)
{
    unsigned int testResult;
#if !EE_INLINE_ASM
    // the previous object's result, which the PS2 reads from VU0's vi1 in each branch below
    testResult = pendingTestResult;
#endif /* !EE_INLINE_ASM */
    if (obj != 0) {
        float lo[4] __attribute__((aligned(16)));
        float hi[4] __attribute__((aligned(16)));
        lo[0] = obj->m_fvMin.m[0];
        lo[1] = obj->m_fvMin.m[1];
        lo[2] = obj->m_fvMin.m[2];
        hi[0] = obj->m_fvMax.m[0];
        hi[1] = obj->m_fvMax.m[1];
        hi[2] = obj->m_fvMax.m[2];
        lo[3] = 1.0f;
        hi[3] = 1.0f;
#if EE_INLINE_ASM
        __asm__ __volatile__("cfc2.i    %0, $vi1
" : "=r"(testResult));
        __asm__ __volatile__(
            "lqc2      $vf20, 0x0(%0)
"
            "lqc2      $vf21, 0x0(%1)
"
            "lqc2      $vf22, 0x0(%2)
"
            "ctc2.ni   %3, $vi14
"
            "vcallms   3512
"
            :
            : "r"(lo), "r"(hi), "r"(obj->m_fvBSphere.m), "r"(frustum));
#else
        pendingTestResult = Vu0ClassifyObject(frustum, obj->m_fvMin, obj->m_fvMax, obj->m_fvBSphere);
#endif /* EE_INLINE_ASM */
    } else {
#if EE_INLINE_ASM
        __asm__ __volatile__("cfc2.i    %0, $vi1
" : "=r"(testResult));
#endif /* EE_INLINE_ASM */
    }
    switch (testResult) {
    case 0:
    case 3:
        if (lastfogvolume != 0) {
#ifdef HOST
            if (FRUSTUM_LIST_ROOM(kFrustumFogVolumesInside, fogvolumesinside, numfogvolumesinside))
#endif /* HOST */
            fogvolumesinside[numfogvolumesinside++] = lastfogvolume;
        }
        break;
    case 1:
    case 2:
        break;
    case 4:
        if (lastfogvolume != 0) {
#ifdef HOST
            if (FRUSTUM_LIST_ROOM(kFrustumFogVolumesCrossing, fogvolumescrossing, numfogvolumescrossing))
#endif /* HOST */
            fogvolumescrossing[numfogvolumescrossing++] = lastfogvolume;
        }
        break;
    }
    lastfogvolume = obj;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("main/frustum", FrustumIntersector_AddAllInstancesCrossing);
#ifdef SKIP_ASM
extern "C" void FrustumIntersector_crossinginstance(void* self, void* node, int frustum);

/**
 * Frustum-tests the nodes of each listed source with FrustumIntersector_crossinginstance, then files the last pending one.
 *
 * Each of the @p count 8-byte entries holds a cell and a frustum value; the cell's instance list (nodesinside[0], at
 * +0x20) is walked through each node's next link. Ends with FrustumIntersector_crossinginstance(self, 0, 0) when a node
 * is pending (lastinstance). FrustumIntersector::FrustumIntersector calls it.
 *
 * @param list  the source entries
 * @param count  the number of entries
 */
void FrustumIntersector::AddAllInstancesCrossing(CellClipT* list, int count)
{
    for (; count > 0; count--, list++) {
        nash_Node* n = list->pCell->nodesinside[0].head;
        while (n != 0) {
            FrustumIntersector_crossinginstance(this, n, ((int)list->uVisMask));
            n = n->next;
        }
    }
    if (lastinstance != 0) {
        FrustumIntersector_crossinginstance(this, 0, 0);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("main/frustum", FrustumIntersector_AddAllPatchesCrossing);
#ifdef SKIP_ASM
/**
 * Frustum-tests the nodes of each listed source with FrustumIntersector_crossingpatch, then files the last pending one.
 *
 * Same as FrustumIntersector_AddAllInstancesCrossing with each cell's patch list (nodesinside[1], at +0x24) and the
 * pending node in lastpatch. FrustumIntersector::FrustumIntersector calls it.
 *
 * @param list  the source entries
 * @param count  the number of entries
 */
void FrustumIntersector::AddAllPatchesCrossing(CellClipT* list, int count)
{
    for (; count > 0; count--, list++) {
        nash_Node* n = list->pCell->nodesinside[1].head;
        while (n != 0) {
            crossingpatch(n, (list->uVisMask));
            n = n->next;
        }
    }
    if (lastpatch != 0) {
        crossingpatch(0, 0);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("main/frustum", FrustumIntersector_AddAllTypedCrossing);
#ifdef SKIP_ASM
/**
 * Sorts the objects of each listed source: kSNT_FogVol (7) is frustum-tested (FrustumIntersector_crossingfogvolume),
 * kSNT_Halo (8) goes straight into lighthalosinside (count numlighthalosinside).
 *
 * Walks the typed list (nodesinside[2]) of each of the @p n entries' cells (cell, frustum value), switching on each
 * object's type. Other types are skipped. Ends with FrustumIntersector_crossingfogvolume(self, 0, 0) when an object
 * is pending (lastfogvolume).
 * FrustumIntersector::FrustumIntersector calls it.
 *
 * @param items  the source entries
 * @param n  the number of entries
 */
void FrustumIntersector::AddAllTypedCrossing(CellClipT* items, int n)
{
    for (; n > 0; n--, items++) {
        cTypedSpaceNode* object = (cTypedSpaceNode*)items->pCell->nodesinside[2].head;
        for (; object != 0; object = ((cTypedSpaceNode*)object->next)) {
            if (object->type == kSNT_FogVol) {
                crossingfogvolume((tParticleInstanceRecord*)object, (items->uVisMask));
            } else if (object->type == kSNT_Halo) {
#ifdef HOST
                if (FRUSTUM_LIST_ROOM(kFrustumLightHalosInside, lighthalosinside, numlighthalosinside))
#endif /* HOST */
                lighthalosinside[numlighthalosinside++] = (tHaloRecord*)object;
            }
        }
    }
    if (lastfogvolume != 0) {
        crossingfogvolume(0, 0);
    }
}
#endif

//100%
INCLUDE_ASM("main/frustum", FrustumIntersector_AddAllInstancesInside);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
struct sVisNode_A5A0 {
    sVisNode_A5A0* next;    // 0x00
    int pad_0x4;
    unsigned int flags;     // 0x08
    char pad_0xC[0x44];
    tf4Vector sphere;       // 0x50
    char pad_0x60[0x1D];
    unsigned char slot;     // 0x7D
    short path;             // 0x7E
};

struct sVisSrc_A5A0 {
    char pad_0x0[0x20];
    sVisNode_A5A0* head;    // 0x20
};

struct sVisList_A5A0 {
    sVisSrc_A5A0* src;
    int vuFrustum;
};

struct sVisSlot_A5A0 {
    int f0;
    int type;
};

struct sVisCam_A5A0 {
    char pad_0x0[0x20];
    sVisSlot_A5A0 slots[(0x3F0 - 0x20) / 8];  // 0x20
    struct {
        int kind;
        char pad[0x14];
    } paths[1];                     // 0x3F0
};

struct sVisOwner_A5A0 {
    char pad_0x0[0x90];
    sVisCam_A5A0** cam;             // 0x90
    char pad_0x94[0x209C - 0x94];
    int count;                      // 0x209C
    sVisNode_A5A0* nodes[1];        // 0x20A0
};

// PORT: PS2-only VU0 microprogram call (lqc2/ctc2/vcallms/cfc2) at 0xEF0; other builds call
// Vu0SphereHiddenByOccluders (include/vu0prog.h).
static inline int visSphereTest_A5A0(tf4Vector* sphere, int frustum)
{
    int r;
#if EE_INLINE_ASM
    __asm__ __volatile__(
        "lqc2      $vf22, 0x0(%1)\n"
        "ctc2.ni   %2, $vi14\n"
        "vcallms   0xEF0\n"
        "cfc2.i    %0, $vi1\n"
        : "=&r"(r)
        : "r"(sphere), "r"(frustum));
#else
    r = Vu0SphereHiddenByOccluders(frustum, *sphere);
#endif /* EE_INLINE_ASM */
    return r;
}

static inline bool IsT6_A5A0(sVisCam_A5A0* c, int i)
{
    return c->slots[i].type == 6;
}

// Path-bound nodes are usable when unassigned (slot 0xFF) or when their slot is a type-6 camera slot on a kind-3 path.
static inline int visOnPath_A5A0(sVisCam_A5A0* cam, sVisNode_A5A0* n)
{
    if (n->slot == 0xFF)
        return 1;
    if (IsT6_A5A0(cam, n->slot))
        return cam->paths[n->path].kind == 3;
    return 0;
}

static inline int visUsable_A5A0(sVisOwner_A5A0* self, sVisNode_A5A0* n)
{
    if ((n->flags & 3) != 3)
        return 0;
    return visOnPath_A5A0(*self->cam, n);
}

/**
 * Collects the visible, path-usable objects of each listed octree cell into the world view's object list at +0x20A0.
 *
 * Each of the @p count 8-byte entries holds a cell (its linked object list starts at +0x20, next link at +0x0) and the
 * cell's remaining clip-plane mask. An object qualifies when both low bits of its flags (+0x8) are set and it is either
 * unassigned (slot +0x7D is 0xFF) or its slot in the camera-slot table (*(self + 0x90), entries at +0x20) has type 6
 * and the path it names (+0x7E) has kind 3. Qualifying objects are sphere-tested against the masked occluders by the
 * VU0 microprogram at 0xEF0 (skipped when the mask is 0; kSphereTestOccluded: an occluder hides the object) and, unless
 * hidden, appended to the list at +0x20A0, count +0x209C (no bounds check). FrustumIntersector::FrustumIntersector
 * calls it with the fully-inside cell list (+0x98, count +0x94).
 *
 * @param list_  the cell entries (cell, plane mask)
 * @param count  the number of entries
 */
void FrustumIntersector::AddAllInstancesInside(CellClipT* list_, int count)
{
    sVisOwner_A5A0* self = (sVisOwner_A5A0*)this;
    sVisList_A5A0* list = (sVisList_A5A0*)list_;
    for (; count > 0; count--, list++) {
        sVisNode_A5A0* n = list->src->head;
        while (n != 0) {

                int frustum = list->vuFrustum;
                if (visUsable_A5A0(self, n)) {
                    if (frustum == 0 || visSphereTest_A5A0(&n->sphere, frustum) != kSphereTestOccluded) {
#ifdef HOST
                        // the host's lists are larger (gamerender.h): the members, not the view's retail offsets
                        if (FRUSTUM_LIST_ROOM(kFrustumInstancesInside, instancesinside, numinstancesinside))
                            instancesinside[numinstancesinside++] = (tInstanceRecord*)n;
#else
                        self->nodes[self->count++] = n;
#endif /* HOST */
                    }
                }
                n = n->next;

        }
    }
}
#endif

//100%
INCLUDE_ASM("main/frustum", FrustumIntersector_AddAllPatchesInside);
#ifdef SKIP_ASM
// PORT: PS2-only VU0 microprogram call (lqc2/ctc2/vcallms/cfc2) at 0xEF0; other builds call
// Vu0SphereHiddenByOccluders (include/vu0prog.h).
static inline int visSphereTest_A698(tf4Vector* sphere, int frustum)
{
    int r;
#if EE_INLINE_ASM
    __asm__ __volatile__(
        "lqc2      $vf22, 0x0(%1)\n"
        "ctc2.ni   %2, $vi14\n"
        "vcallms   0xEF0\n"
        "cfc2.i    %0, $vi1\n"
        : "=&r"(r)
        : "r"(sphere), "r"(frustum));
#else
    r = Vu0SphereHiddenByOccluders(frustum, *sphere);
#endif /* EE_INLINE_ASM */
    return r;
}

static inline bool IsT6_A698(cWorldCache* c, int i)
{
    return c->m_WorldView.mp_SectionState[i].state == 6;
}

static inline int visOnPath_A698(cWorldCache* cache, tPatchRecord* n)
{
    if (n->m_SMap.m_iHullID < 0)
        return 0;
    if (IsT6_A698(cache, n->m_SMap.m_uiSectionID))
        return cache->m_HullPages[n->m_SMap.m_iHullID].m_State == 3;
    return 0;
}

/**
 * Collects the visible patches of each listed octree cell into patchesinside.
 *
 * Same walk as FrustumIntersector_AddAllInstancesInside over each cell's patch list (nodesinside[1]): a patch qualifies
 * when its m_SMap hull page is not negative, its section's state in the world cache's view is 6 and that page is loaded
 * (m_State 3). Its m_fvBSphere is tested on VU0 (microprogram 0xEF0, kSphereTestOccluded = hidden) unless the entry's
 * plane mask is 0; survivors go to patchesinside, count numpatchesinside (no bounds check).
 *
 * @param list_  the cell entries (cell, plane mask)
 * @param count  the number of entries
 */
void FrustumIntersector::AddAllPatchesInside(CellClipT* list_, int count)
{
    CellClipT* list = list_;
    for (; count > 0; count--, list++) {
        tPatchRecord* n = (tPatchRecord*)list->pCell->nodesinside[1].head;
        while (n != 0) {
            // A do/while(0) block around the body (as a macro would) reproduces the target's register choice.
            do {
                int frustum = ((int)list->uVisMask);
                if (visOnPath_A698(world->m_pWorldCache, n)) {
                    if (frustum == 0 || visSphereTest_A698(&n->m_fvBSphere, frustum) != kSphereTestOccluded) {
#ifdef HOST
                        if (FRUSTUM_LIST_ROOM(kFrustumPatchesInside, patchesinside, numpatchesinside))
#endif /* HOST */
                        patchesinside[numpatchesinside++] = n;
                    }
                }
                n = (tPatchRecord*)n->m_iIntersect.next;
            } while (0);
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/frustum", FrustumIntersector_AddAllTypedInside);
#ifdef SKIP_ASM
// PORT: PS2-only VU0 microprogram call (lqc2/ctc2/vcallms/cfc2) at 0xEF0; other builds call
// Vu0SphereHiddenByOccluders (include/vu0prog.h).
static inline int visSphereTest_A770(tf4Vector* sphere, int frustum)
{
    int r;
#if EE_INLINE_ASM
    __asm__ __volatile__(
        "lqc2      $vf22, 0x0(%1)\n"
        "ctc2.ni   %0, $vi14\n"
        "vcallms   0xEF0\n"
        "cfc2.i    %0, $vi1\n"
        : "=r"(r)
        : "r"(sphere), "0"(frustum));
#else
    r = Vu0SphereHiddenByOccluders(frustum, *sphere);
#endif /* EE_INLINE_ASM */
    return r;
}

/**
 * Sorts the objects of each listed octree cell by type into two lists of the world view.
 *
 * Walks each entry's cell's typed list (nodesinside[2]), switching on each node's type. Fog volumes (kSNT_FogVol) are
 * sphere-tested on VU0 (microprogram 0xEF0, kSphereTestOccluded = hidden; skipped when the entry's plane mask is 0) and
 * appended to fogvolumesinside (count numfogvolumesinside); light halos (kSNT_Halo) go to lighthalosinside (count
 * numlighthalosinside) untested. Other types are skipped. Neither append checks for overflow.
 *
 * @param list  the cell entries (cell, plane mask)
 * @param count  the number of entries
 */
void FrustumIntersector::AddAllTypedInside(CellClipT* list, int count)
{
    for (; count > 0; count--, list++) {
        cTypedSpaceNode* n = (cTypedSpaceNode*)list->pCell->nodesinside[2].head;
        while (n != 0) {
            if (n->type == kSNT_FogVol) {
                // the typed records begin with the cTypedSpaceNode words: the casts view the node as its record
                tParticleInstanceRecord* fog = (tParticleInstanceRecord*)n;
                int frustum = ((int)list->uVisMask);
                if (frustum == 0 || visSphereTest_A770(&fog->m_fvBSphere, frustum) != kSphereTestOccluded) {
#ifdef HOST
                    if (FRUSTUM_LIST_ROOM(kFrustumFogVolumesInside, fogvolumesinside, numfogvolumesinside))
#endif /* HOST */
                    fogvolumesinside[numfogvolumesinside++] = fog;
                }
            } else if (n->type == kSNT_Halo) {
#ifdef HOST
                if (FRUSTUM_LIST_ROOM(kFrustumLightHalosInside, lighthalosinside, numlighthalosinside))
#endif /* HOST */
                lighthalosinside[numlighthalosinside++] = (tHaloRecord*)n;
            }
            n = (cTypedSpaceNode*)n->next;
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/frustum", FrustumCallback_operatorCall);
#ifdef SKIP_ASM
extern char D_948[];





static inline float cellScale_A830(int level)
{
    union { int i; float f; } s;
    s.i = (level + 127) << 23;
    return s.f;
}

// PORT: PS2-only VU0 microprogram call (lqc2/ctc2/vcallmsr/cfc2) at D_948; other builds call
// Vu0ClassifySphereAgainstCurtain (include/vu0prog.h).
static inline int sphereTest_A830(cOcclusionMan* inst, int* mask, t4Vector* sphere)
{
    int res = 1;
    for (int i = 0; i < inst->m_iNumActive; i++) {
        int bit = 1 << i;
        if (*mask & bit) {
            t4Vector* m = ((&inst->m_InView[i].pVis->m_fvPlaneCoeffs));
            int r;
#if EE_INLINE_ASM
            __asm__ __volatile__(
                "lqc2      $vf1, %1\n"
                "lqc2      $vf2, %2\n"
                "lqc2      $vf3, %3\n"
                "lqc2      $vf4, %4\n"
                "lqc2      $vf5, %5\n"
                "lqc2      $vf6, %6\n"
                "ctc2.ni   %7, $vi27\n"
                "vnop\n"
                "vnop\n"
                "vcallmsr  $vi27\n"
                "cfc2.i    %0, $vi1\n"
                : "=r"(r)
                : "m"(m[0]), "m"(m[1]), "m"(m[2]), "m"(m[3]), "m"(m[4]), "m"(*sphere), "r"((int)D_948 >> 3)
                : "memory");
#else
            r = Vu0ClassifySphereAgainstCurtain(*inst->m_InView[i].pVis, *sphere);
#endif /* EE_INLINE_ASM */
            if (r == 0)
                return 0;
            if (r == 2)
                res = 2;
            else
                *mask &= ~bit;
        }
    }
    return res;
}

static inline void boxResult_A830(int* r)
{
    int out, part;
    __asm__ __volatile__(
        "cfc2.i    %0, $vi1\n"
        "cfc2.ni   %1, $vi2\n"
        : "=r"(part), "=r"(out));
    if (out != 0)
        *r = 1;
    else if (part != 0)
        *r = 2;
    else
        *r = 0;
}

/**
 * Culls one octree cell against the view and, when it is visible, files it and recurses into its eight children.
 *
 * The context @p vctx holds the world view being built (+0x0), the clip-plane source (+0x4: plane count at +0x10C,
 * planes at +0x8 in 8-byte steps), the mask of planes still to test (+0x8) and an inside flag (+0xC). A cell's size is
 * 2^level (built from the float exponent). Unless the parent was fully inside, the cell box goes through the VU0
 * box-vs-frustum microprogram at 0x570 (matrices at FrustumCallback::cellBoxExtents and the view's +0x10;
 * GMClipCodes): GM_CLIPCODE_OUTSIDE returns, GM_CLIPCODE_CROSSING is partly inside, GM_CLIPCODE_INSIDE is inside. With
 * a non-zero mask the cell's bounding sphere (center at the cell middle, radius 1.2124 * size) is then tested against
 * each masked plane by the microprogram at D_948: 0 culls the cell, and planes the sphere is wholly in front of are
 * cleared from the mask. A fully-inside cell is appended (node, mask) to the list at +0x98 (count +0x94) and its
 * children are visited with the inside flag set; a partly-inside one goes to the list at +0x109C (count +0x1098) and
 * its children are box-tested again. Children are visited unless the level is kLeafLevel (11); child index bit 2 is
 * +x, bit 1 +y, bit 0 +z. No list bounds checks.
 *
 * @param vctx  the cull context (view, plane source, plane mask, inside flag)
 * @param vnode  the octree node (eight child pointers)
 * @param vcfg  the cell: level (+0x0) and integer x, y, z (+0x4..+0xC)
 */
extern "C" void FrustumCallback_operatorCall(void* vctx, void* vnode, void* vcfg)
{
    FrustumCallback* ctx = (FrustumCallback*)vctx;
    nash_Cell* node = (nash_Cell*)vnode;
    nash_CellKey* cfg = (nash_CellKey*)vcfg;
    int vec[4] __attribute__((aligned(16)));
    t4Vector sphere;
    int mask = ((int)ctx->vismask_);
    int cullResult;
    if (ctx->insidefrustum_ != 0) {
        cullResult = GM_CLIPCODE_INSIDE;
        if (mask != 0)
            { t4Vector cellSphere; float cellSize = cellScale_A830(cfg->level); cellSphere.w = cellSize * 1.2124354839324951f; cellSphere.x = ((float)cfg->x + 0.5f) * cellSize; cellSphere.y = ((float)cfg->y + 0.5f) * cellSize; cellSphere.z = ((float)cfg->z + 0.5f) * cellSize; sphere = cellSphere; }
    } else {
        vec[0] = cfg->x;
        vec[1] = cfg->y;
        vec[2] = cfg->z;
        vec[3] = (cfg->level + 127) << 23;
        // PORT: PS2-only VU0 microprogram call (box vs frustum test at 0x570); other builds call Vu0ClipBox
        // (include/vu0prog.h) on the same box.
#if EE_INLINE_ASM
        __asm__ __volatile__(
            "lqc2      $vf1, 0x0(%0)\n"
            "lqc2      $vf2, 0x0(%1)\n"
            "lqc2      $vf3, 0x10(%1)\n"
            "vitof0.xyz $vf1, $vf1\n"
            "lqc2      $vf10, 0x0(%2)\n"
            "lqc2      $vf11, 0x10(%2)\n"
            "lqc2      $vf12, 0x20(%2)\n"
            "lqc2      $vf13, 0x30(%2)\n"
            "vmulaw.xyz ACC, $vf1, $vf1w\n"
            "vmaddw.xyz $vf15, $vf2, $vf1w\n"
            "vmulaw.xyz ACC, $vf1, $vf1w\n"
            "vmaddw.xyz $vf16, $vf3, $vf1w\n"
            "vcallms   0x570\n"
            :
            : "r"(vec), "r"(FrustumCallback::cellBoxExtents), "r"((char*)&ctx->intersector->VFIntersect)
            : "memory");
#else
        // the cell's box: (corner + extent) * size in cell units, summed as the PS2's vmulaw / vmaddw pair does
        float boxSize = cellScale_A830(cfg->level);
        t4Vector boxMin, boxMax;
        boxMin.x = (float)cfg->x * boxSize + FrustumCallback::cellBoxExtents[0].x * boxSize;
        boxMin.y = (float)cfg->y * boxSize + FrustumCallback::cellBoxExtents[0].y * boxSize;
        boxMin.z = (float)cfg->z * boxSize + FrustumCallback::cellBoxExtents[0].z * boxSize;
        boxMax.x = (float)cfg->x * boxSize + FrustumCallback::cellBoxExtents[1].x * boxSize;
        boxMax.y = (float)cfg->y * boxSize + FrustumCallback::cellBoxExtents[1].y * boxSize;
        boxMax.z = (float)cfg->z * boxSize + FrustumCallback::cellBoxExtents[1].z * boxSize;
        Vu0BoxClipCodes cellClip = Vu0ClipBox(ctx->intersector->VFIntersect, boxMin, boxMax);
        if (cellClip.everyCorner != 0)
            cullResult = GM_CLIPCODE_OUTSIDE;
        else if (cellClip.anyCorner != 0)
            cullResult = GM_CLIPCODE_CROSSING;
        else
            cullResult = GM_CLIPCODE_INSIDE;
#endif /* EE_INLINE_ASM */
        if (mask != 0)
            { t4Vector cellSphere; float cellSize = cellScale_A830(cfg->level); cellSphere.w = cellSize * 1.2124354839324951f; cellSphere.x = ((float)cfg->x + 0.5f) * cellSize; cellSphere.y = ((float)cfg->y + 0.5f) * cellSize; cellSphere.z = ((float)cfg->z + 0.5f) * cellSize; sphere = cellSphere; }
#if EE_INLINE_ASM
        boxResult_A830(&cullResult); // VU0 ran the box test while the EE built the sphere
#endif /* EE_INLINE_ASM */
    }
    bool out_ = cullResult == GM_CLIPCODE_OUTSIDE;
    if (out_)
        return;
    if (mask != 0 && sphereTest_A830(ctx->occlusionman, &mask, &sphere) == 0)
        return;
    if (cullResult == GM_CLIPCODE_INSIDE) {
#ifdef HOST
        FrustumIntersector* fi = ctx->intersector;
        if (!FRUSTUM_LIST_ROOM(kFrustumCellsInside, fi->cellsinside, fi->numcellsinside))
            return; // the bound (gamerender.h): this cell and its children are not filed
#endif /* HOST */
        ctx->intersector->cellsinside[ctx->intersector->numcellsinside].pCell = node;
        ctx->intersector->cellsinside[ctx->intersector->numcellsinside].uVisMask = mask;
        ctx->intersector->numcellsinside++;
        FrustumCallback childCtx;
        childCtx.insidefrustum_ = 1;
        childCtx.intersector = ctx->intersector;
        childCtx.occlusionman = ctx->occlusionman;
        childCtx.vismask_ = mask;
        if (cfg->level != nash_CellKey::kLeafLevel) {
            nash_CellKey n;
            n.level = cfg->level - 1;
            n.x = cfg->x * 2;
            n.y = cfg->y * 2;
            n.z = cfg->z * 2;
            if (node->children[0][0][0]) FrustumCallback_operatorCall(&childCtx, node->children[0][0][0], &n);
            n.x++;
            if (node->children[1][0][0]) FrustumCallback_operatorCall(&childCtx, node->children[1][0][0], &n);
            n.y++;
            if (node->children[1][1][0]) FrustumCallback_operatorCall(&childCtx, node->children[1][1][0], &n);
            n.x--;
            if (node->children[0][1][0]) FrustumCallback_operatorCall(&childCtx, node->children[0][1][0], &n);
            n.z++;
            if (node->children[0][1][1]) FrustumCallback_operatorCall(&childCtx, node->children[0][1][1], &n);
            n.x++;
            if (node->children[1][1][1]) FrustumCallback_operatorCall(&childCtx, node->children[1][1][1], &n);
            n.y--;
            if (node->children[1][0][1]) FrustumCallback_operatorCall(&childCtx, node->children[1][0][1], &n);
            n.x--;
            if (node->children[0][0][1]) FrustumCallback_operatorCall(&childCtx, node->children[0][0][1], &n);
        }
    } else if (cullResult == GM_CLIPCODE_CROSSING) {
#ifdef HOST
        FrustumIntersector* fi = ctx->intersector;
        if (!FRUSTUM_LIST_ROOM(kFrustumCellsCrossing, fi->cellscrossing, fi->numcellscrossing))
            return; // the bound (gamerender.h): this cell and its children are not filed
#endif /* HOST */
        ctx->intersector->cellscrossing[ctx->intersector->numcellscrossing].pCell = node;
        ctx->intersector->cellscrossing[ctx->intersector->numcellscrossing].uVisMask = mask;
        ctx->intersector->numcellscrossing++;
        FrustumCallback childCtx;
        childCtx.insidefrustum_ = 0;
        childCtx.intersector = ctx->intersector;
        childCtx.occlusionman = ctx->occlusionman;
        childCtx.vismask_ = mask;
        if (cfg->level != nash_CellKey::kLeafLevel) {
            nash_CellKey n;
            n.level = cfg->level - 1;
            n.x = cfg->x * 2;
            n.y = cfg->y * 2;
            n.z = cfg->z * 2;
            if (node->children[0][0][0]) FrustumCallback_operatorCall(&childCtx, node->children[0][0][0], &n);
            n.x++;
            if (node->children[1][0][0]) FrustumCallback_operatorCall(&childCtx, node->children[1][0][0], &n);
            n.y++;
            if (node->children[1][1][0]) FrustumCallback_operatorCall(&childCtx, node->children[1][1][0], &n);
            n.x--;
            if (node->children[0][1][0]) FrustumCallback_operatorCall(&childCtx, node->children[0][1][0], &n);
            n.z++;
            if (node->children[0][1][1]) FrustumCallback_operatorCall(&childCtx, node->children[0][1][1], &n);
            n.x++;
            if (node->children[1][1][1]) FrustumCallback_operatorCall(&childCtx, node->children[1][1][1], &n);
            n.y--;
            if (node->children[1][0][1]) FrustumCallback_operatorCall(&childCtx, node->children[1][0][1], &n);
            n.x--;
            if (node->children[0][0][1]) FrustumCallback_operatorCall(&childCtx, node->children[0][0][1], &n);
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("main/frustum", __18FrustumIntersectorP7cBXNashP13cOcclusionManPC9tBoundBoxP6cWorld);
#ifdef SKIP_ASM
static inline void Load_22ADD8(FrustumCallback* callback, nash_Cell* root, nash_Octant* octant)
{
    if (root) {
        FrustumCallback_operatorCall(callback, root, octant);
    }
}

extern "C" FrustumIntersector* __18FrustumIntersectorP7cBXNashP13cOcclusionManPC9tBoundBoxP6cWorld(
        FrustumIntersector* self, cBXNash* nash, cOcclusionMan* occlusionMan, const tBoundBox* cameraBox,
        cWorld* world);

/**
 * Builds a camera view's visible world: culls the octree and fills the view's object lists.
 *
 * Stores @p occlusionMan, @p cameraBox and @p world and zeroes every list count (numcellsinside ..
 * numlighthaloscrossing) and pending object (lastinstance, lastpatch, lastfogvolume). Copies the matrix returned by
 * the graphics manager's GetNetMatrix (vtable slot 43) to VFIntersect and GrMan's mGuardBandMatrix to GFIntersect,
 * calls cOcclusionMan_updateView(@p occlusionMan, @p cameraBox), loads both matrices into VU0 with vu0_storeTwoMatrices and
 * calls func_00229F80 (empty). Then runs FrustumCallback_operatorCall on the root cell of each of the Nash's eight
 * octants that has one, with the occlusion man's m_uiVisMask as the plane mask, and sorts the culled cells' objects:
 * FrustumIntersector_AddAllPatchesInside, FrustumIntersector_AddAllInstancesInside and
 * FrustumIntersector_AddAllTypedInside over cellsinside, FrustumIntersector_AddAllPatchesCrossing,
 * FrustumIntersector_AddAllInstancesCrossing and FrustumIntersector_AddAllTypedCrossing over cellscrossing.
 * cGame_render calls it once per view with a stack-allocated view.
 *
 * @param nash  the world's Nash grid (its eight octants, walked in flat order)
 * @param occlusionMan  the occlusion manager: holds the clip planes and the initial plane mask (m_uiVisMask)
 * @param cameraBox  the view's bounding box (passed to cOcclusionMan_updateView)
 * @param world  the world (read by FrustumIntersector_AddAllInstancesInside and FrustumIntersector_AddAllPatchesInside)
 */
FrustumIntersector::FrustumIntersector(cBXNash* nash, cOcclusionMan* occlusionMan, const tBoundBox* cameraBox,
                                       cWorld* world)
{
    occlusionman = occlusionMan;
    camerabox = cameraBox;
    this->world = world;
    numcellsinside = 0;
    numcellscrossing = 0;
    numinstancesinside = 0;
    numinstancescrossing = 0;
    numpatchesinside = 0;
    numpatchescrossing = 0;
    numfogvolumesinside = 0;
    numfogvolumescrossing = 0;
    numlighthalosinside = 0;
    numlighthaloscrossing = 0;
    lastinstance = 0;
    lastpatch = 0;
    lastfogvolume = 0;
#if !EE_INLINE_ASM
    pendingTestResult = 0; // nothing pending: last* are null (the PS2's vi1 holds whatever the last program left)
#endif /* !EE_INLINE_ASM */
    {
        cPS2GraphicsMan* ps2GraphicsMan = GrMan;
        t4Matrix gfxMatrix = ps2GraphicsMan->GetNetMatrix();
        Mat4CopyVolatile(&VFIntersect, &gfxMatrix);
    }
#ifdef HOST
    {
        // The PS2 renderer's guard-band matrix is its own member (cPS2GraphicsMan::mGuardBandMatrix, no cGraphicsMan
        // slot). A host renderer clips in hardware and has no guard band: the frustum (the net matrix) stands in, so
        // the cells VU0 finds "crossing" are those crossing the view itself.
        t4Matrix guardBand = GrMan->GetNetMatrix();
        PC_HOOK(track_guard_band, &guardBand.row[0].x); // PC: an imported track's PS2 band (pc/tracks/frustum.cpp)
        Mat4CopyVolatile(&GFIntersect, &guardBand);
    }
#else
    Mat4CopyVolatile(&GFIntersect, ((&GrMan->mGuardBandMatrix)));
#endif /* HOST */
    occlusionman->updateView(*camerabox);
    vu0_storeTwoMatrices(&VFIntersect, &GFIntersect);
    func_00229F80((void*)camerabox);
    if (PC_HOOK_HANDLED(frustum_walk, this)) // PC: a re-simulated frame's dropped render (pc/net/rollback.cpp)
        return;
    FrustumCallback callback;
    cOcclusionMan* om = occlusionman;
    unsigned int visMask = om->m_uiVisMask;
    callback.intersector = this;
    callback.occlusionman = om;
    callback.vismask_ = visMask;
    callback.insidefrustum_ = 0;
    Load_22ADD8(&callback, nash->octant[0][0][0].rootcell, &nash->octant[0][0][0]);
    Load_22ADD8(&callback, nash->octant[0][0][1].rootcell, &nash->octant[0][0][1]);
    Load_22ADD8(&callback, nash->octant[0][1][0].rootcell, &nash->octant[0][1][0]);
    Load_22ADD8(&callback, nash->octant[0][1][1].rootcell, &nash->octant[0][1][1]);
    Load_22ADD8(&callback, nash->octant[1][0][0].rootcell, &nash->octant[1][0][0]);
    Load_22ADD8(&callback, nash->octant[1][0][1].rootcell, &nash->octant[1][0][1]);
    Load_22ADD8(&callback, nash->octant[1][1][0].rootcell, &nash->octant[1][1][0]);
    Load_22ADD8(&callback, nash->octant[1][1][1].rootcell, &nash->octant[1][1][1]);
    AddAllPatchesInside(cellsinside, numcellsinside);
    AddAllInstancesInside(cellsinside, numcellsinside);
    AddAllTypedInside(cellsinside, numcellsinside);
    AddAllPatchesCrossing(cellscrossing, numcellscrossing);
    AddAllInstancesCrossing(cellscrossing, numcellscrossing);
    AddAllTypedCrossing(cellscrossing, numcellscrossing);
#ifdef HOST
    GfxFrustumListsDone(this); // the lists' peaks under the test switch SSX3_FRUSTUM_STATS (gamerender.h)
#endif /* HOST */
}
#endif
