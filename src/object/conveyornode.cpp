#include "vtable.h"
#include "common.h"
#include "vu0.h"
#include "world/instancerecord.h"
#include "object/animframe.h"
#include "world/worldcache.h"
#include "world/worldrecords.h"
#include "bx/math3d.h"
#include "ai/rider.h"
#include "bx/appman.h"
#include "object/conveyornode.h"
#include "object/counternode.h"
#include "object/debouncenode.h"
#include "render/ps2graphicsman.h"
#include "world/world.h"
#include "replay/bxreplayframe.h"
#include "object/instancenode.h"
#include "bx/mathconst.h"
#include "bx/memory.h"
#include "object/effectmodifier.h"

//100%
INCLUDE_ASM("object/conveyornode", cConveyorNode_cConveyorNode);
#ifdef SKIP_ASM
/**
 * Constructs a conveyor node (node type 0xF) for a placed instance from its make-data.
 *
 * Runs the record constructor cInstanceNode_cInstanceNode1, installs the conveyor vtable cConveyorNode_vtbl, then fills the node state at
 * +0x1C: Vel (+0x1C) from desc +0x4, UVScroll (+0x38) from desc +0x8/+0xC, UV (+0x40/+0x44) zeroed, and the first 8
 * Rotate flags (+0x20) from desc +0x10..+0x17 (entries 8 and up are left as they are). Finally clears bit 0x2 and sets
 * bit 0x4 in the instance record's flags.
 *
 * @param bucket  update bucket the node joins
 * @param instRecord  instance record the node drives
 * @param desc  conveyor make-data (Vel, UScroll, VScroll, Rotate0..7)
 */
cConveyorNode::cConveyorNode(int bucket, tInstanceRecord* instRecord, tMakeConveyorData* desc)
    : cInstanceNode(bucket, ATYPE_CONVEYOR, instRecord)
{
    Vel = desc->Vel;
    t2Vector uvScroll;
    uvScroll.x = desc->UScroll;
    uvScroll.y = desc->VScroll;
    UVScroll = uvScroll;
    UV.x = 0.0f;
    UV.y = 0.0f;
    for (int i = 0; i < 8; i++) {
        Rotate[i] = ((int*)&desc->Rotate0)[i];
    }
    Instance->m_iFlags = (Instance->m_iFlags & ~2u) | 4;
}
#endif

//100%
INCLUDE_ASM("object/conveyornode", cConveyorNode_cConveyorNode1);
#ifdef SKIP_ASM
/**
 * Constructs a conveyor node from a replay frame.
 *
 * Runs the replay constructor cInstanceNode_cInstanceNode, installs the conveyor vtable cConveyorNode_vtbl and reads the
 * 44-byte node state (+0x1C..+0x47: Vel, Rotate flags, UVScroll, UV) through the stream's read slot (vtable entry 2).
 *
 * @param bucket  update bucket, passed on to cInstanceNode_cInstanceNode
 * @param stream  replay stream to read from
 */
cConveyorNode::cConveyorNode(int bucket, cBxReplayFrame* stream) : cInstanceNode(bucket, stream)
{
    stream->read((char*)&Vel, 44);
}
#endif

//100%
INCLUDE_ASM("object/conveyornode", cConveyorNode_updateIntersectInfo);
#ifdef SKIP_ASM
// PORT: 128-bit TImode quadword (the PC port needs a 16-byte struct).
typedef int cQuad3130 __attribute__((mode(TI)));
extern cQuad3130 t4vect_YAxis_view __asm__("t4vect_YAxis");


// t4Matrix with the copies retail inlines here: a VU0 quadword copy (lqc2/sqc2) for the copy constructor and the
// assignment. Adds no members.
struct t4MatrixVU : t4Matrix {
    t4MatrixVU() {}
    t4MatrixVU(const t4MatrixVU& o)
    {
        Mat4CopyVolatile(this, &o);
    }
    t4MatrixVU& operator=(const t4MatrixVU& o)
    {
        Mat4CopyVolatile(this, &o);
        return *this;
    }
} __attribute__((aligned(16)));

// PORT: PS2-only VU0 inline asm (4x4 matrix * matrix).
static inline t4MatrixVU mulMat3130(const t4MatrixVU& a, const t4MatrixVU& b)
{
#if EE_INLINE_ASM
    t4MatrixVU r;
    __asm__ __volatile__(
        "lqc2      $vf4, 0x0(%1)\n"
        "lqc2      $vf5, 0x10(%1)\n"
        "lqc2      $vf6, 0x20(%1)\n"
        "lqc2      $vf7, 0x30(%1)\n"
        "lqc2      $vf8, 0x0(%2)\n"
        "lqc2      $vf9, 0x10(%2)\n"
        "lqc2      $vf10, 0x20(%2)\n"
        "lqc2      $vf11, 0x30(%2)\n"
        "vmulax.xyzw ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw $vf12, $vf7, $vf8w\n"
        "vmulax.xyzw ACC, $vf4, $vf9x\n"
        "vmadday.xyzw ACC, $vf5, $vf9y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf9z\n"
        "vmaddw.xyzw $vf13, $vf7, $vf9w\n"
        "vmulax.xyzw ACC, $vf4, $vf10x\n"
        "vmadday.xyzw ACC, $vf5, $vf10y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf10z\n"
        "vmaddw.xyzw $vf14, $vf7, $vf10w\n"
        "vmulax.xyzw ACC, $vf4, $vf11x\n"
        "vmadday.xyzw ACC, $vf5, $vf11y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf11z\n"
        "vmaddw.xyzw $vf15, $vf7, $vf11w\n"
        "sqc2      $vf12, 0x0(%0)\n"
        "sqc2      $vf13, 0x10(%0)\n"
        "sqc2      $vf14, 0x20(%0)\n"
        "sqc2      $vf15, 0x30(%0)\n"
        :
        : "r"(&r), "r"(&a), "r"(&b)
        : "memory");
    return r;
#else
    t4MatrixVU r;
    t4MatrixVU result;
    for (int i = 0; i < 4; i++) {
        result.row[i].x = a.row[0].x * b.row[i].x + a.row[1].x * b.row[i].y + a.row[2].x * b.row[i].z
            + a.row[3].x * b.row[i].w;
        result.row[i].y = a.row[0].y * b.row[i].x + a.row[1].y * b.row[i].y + a.row[2].y * b.row[i].z
            + a.row[3].y * b.row[i].w;
        result.row[i].z = a.row[0].z * b.row[i].x + a.row[1].z * b.row[i].y + a.row[2].z * b.row[i].z
            + a.row[3].z * b.row[i].w;
        result.row[i].w = a.row[0].w * b.row[i].x + a.row[1].w * b.row[i].y + a.row[2].w * b.row[i].z
            + a.row[3].w * b.row[i].w;
    }
    r = result;
    return r;
#endif /* EE_INLINE_ASM */
}

#if EE_INLINE_ASM
// The helpers below pass a vector in VU0 register vf8: PS2-only (the host does their work in the caller).
// PORT: PS2-only VU0 inline asm (load a vector into vf8).
static inline void loadVf8_3130(const t4Vector& v)
{
    __asm__ __volatile__("lqc2      $vf8, 0x0(%0)\n" : : "r"(&v));
}

// PORT: PS2-only VU0 inline asm (4x4 matrix * vf8).
static inline t4Vector mulVec3130(const t4MatrixVU& m)
{
    t4Vector r;
    __asm__ __volatile__(
        "lqc2      $vf4, 0x0(%1)\n"
        "lqc2      $vf5, 0x10(%1)\n"
        "lqc2      $vf6, 0x20(%1)\n"
        "lqc2      $vf7, 0x30(%1)\n"
        "vmulax.xyzw ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw $vf12, $vf7, $vf8w\n"
        "sqc2      $vf12, %0\n"
        : "=m"(r)
        : "r"(&m)
        : "memory");
    return r;
}
#endif /* EE_INLINE_ASM */

static inline t4Vector pos3130(const t4MatrixVU& m)
{
    return m.row[3];
}


/**
 * Applies the conveyor's push to a rider's intersect info for the bone it hit.
 *
 * Does nothing when the hit bone (+0x5C) is negative. Otherwise builds the bone's world matrix: its local matrix times
 * each parent's (model def +0x80, bone table +0x8, 16-byte bones with parent and matrix), then the node's root
 * transform (vtable entry 24). If the bone's Rotate flag (+0x20 + bone) is set, the push is linear: impulse = hit
 * direction (+0x10) scaled by Vel (+0x1C) over the distance from the bone origin to the hit point; impulse is added to
 * the velocity (+0x30) and offset cross impulse to the angular term (+0x20). If the flag is clear, only (bone Y axis
 * cross hit direction) scaled by Vel is added to +0x20.
 *
 * @param hit  intersect info of the collision (position, direction, accumulators, bone index)
 */
void cConveyorNode::updateIntersectInfo(tIntersectInfo& hit)
{
    if (hit.Mesh < 0) {
        return;
    }
    const t4MatrixVU* root = (const t4MatrixVU*)getRootTransform();
    tMeshHeirarchyRecord* bones = Instance->m_Model->m_MeshHeirarchy;
    // a bone's tf4Matrix has t4Matrix's layout (16 floats)
    t4MatrixVU boneMat = *((t4MatrixVU*)bones[hit.Mesh].m_pMeshMatrix);
    for (int parentIndex = bones[hit.Mesh].m_iParentID; parentIndex != tMeshHeirarchyRecord::kNoParent;
         parentIndex = bones[parentIndex].m_iParentID) {
        boneMat = mulMat3130(*((t4MatrixVU*)bones[parentIndex].m_pMeshMatrix), boneMat);
    }
    boneMat = mulMat3130(*root, boneMat);
    if (Rotate[hit.Mesh] != 0) {
        t4Vector offset = Vec4Sub((*(&hit.Ipos)), pos3130(boneMat));
        float k = Vel / Vec4Length(offset);
        t4Vector impulse = Vec4Scale((*(&hit.Inorm)), k);
        t4Vector torque = Vec3Cross(offset, impulse);
        Vec4AddInPlace((*(&hit.Ivel)), torque);
        Vec4AddInPlace((*(&hit.Iangvel)), impulse);
    } else {
#if EE_INLINE_ASM
        loadVf8_3130(*(t4Vector*)&t4vect_YAxis_view);
        t4Vector n = Vec4Normalize(mulVec3130(boneMat));
#else
        t4Vector n = Vec4Normalize(Mat4MulVec(&boneMat, *(t4Vector*)&t4vect_YAxis_view));
#endif /* EE_INLINE_ASM */
        t4Vector torque = Vec4Scale(Vec3Cross(n, (*(&hit.Inorm))), Vel);
        Vec4AddInPlace((*(&hit.Ivel)), torque);
    }
}
#endif

//100%
INCLUDE_ASM("object/conveyornode", cConveyorNode_update);
#ifdef SKIP_ASM
/**
 * Advances the conveyor's texture scroll by one frame.
 *
 * Adds UVScroll (+0x38/+0x3C) to UV (+0x40/+0x44) and wraps each component back into -1..1 by one step.
 */
void cConveyorNode::update()
{
    UV.x += UVScroll.x;
    UV.y += UVScroll.y;
    if (UV.x > 1.0f) {
        UV.x -= 1.0f;
    } else if (UV.x < -1.0f) {
        UV.x += 1.0f;
    }
    if (UV.y > 1.0f) {
        UV.y -= 1.0f;
    } else if (UV.y < -1.0f) {
        UV.y += 1.0f;
    }
}
#endif

//100%
INCLUDE_ASM("object/conveyornode", cConveyorNode_render);
#ifdef SKIP_ASM
// cGraphicsMan slot 93 (ClipBoundBox), for the hand-made call that keeps the vtable in a register across its
// GetNetMatrix argument
typedef int tClipBoundBoxFn(void* self, t4Vector* minp, t4Vector* maxp, const t4Matrix& mat);



static inline bool sectionActive(cWorldCache* cache, int i)
{
    return cache->m_WorldView.mp_SectionState[i].state == 6;
}

// Whether an instance's world-cache page is in memory: always for a shared instance (section 0xFF), else when its
// section is active (state 6) and its hull page loaded (m_State 3).
static inline int instancePageLoaded(cWorldCache* cache, tInstanceRecord* inst)
{
    if (inst->m_SMap.m_uiSectionID == 0xFF) {
        return 1;
    }
    if (sectionActive(cache, inst->m_SMap.m_uiSectionID)) {
        return cache->m_HullPages[inst->m_SMap.m_iHullID].m_State == 3;
    }
    return 0;
}

/**
 * Draws the conveyor's instance with its texture scrolled by the current UV.
 *
 * Returns when the instance's world-cache page is not loaded, or when graphics-manager slot 93 culls the instance's
 * bounding box (m_fvMin .. m_fvMax) against the view matrix from slot 43. Otherwise copies the identity matrix
 * t4mat_Identity, puts UV (+0x40/+0x44) into its translation x/y and draws the instance through graphics-manager
 * slot 96 with that texture matrix and mode 2.
 */
void cConveyorNode::render()
{
    cWorldCache* cache = cWorld_m_pTheWorld->m_pWorldCache;
    if (!instancePageLoaded(cache, Instance)) {
        return;
    }
    cPS2GraphicsMan* gfx = cGraphicsMan_TheGraphicsMan;
    {
#if RETAIL_VTABLES
        sVEntry<void>* vt = (sVEntry<void>*)VPTR_OF(cGraphicsMan, gfx);
        void* clipThis = vthis(gfx, vt[93]);
        t4Vector cullBox[2];
        cullBox[0].x = Instance->m_fvMin.m[0];
        cullBox[0].y = Instance->m_fvMin.m[1];
        cullBox[0].z = Instance->m_fvMin.m[2];
        cullBox[0].w = 1.0f;
        cullBox[1].x = Instance->m_fvMax.m[0];
        cullBox[1].y = Instance->m_fvMax.m[1];
        cullBox[1].z = Instance->m_fvMax.m[2];
        cullBox[1].w = 1.0f;
        int res = ((tClipBoundBoxFn*)vt[93].fn)(clipThis, &cullBox[0], &cullBox[1],
                                                 gfx->GetNetMatrix());
#else
        t4Vector cullBox[2];
        cullBox[0].x = Instance->m_fvMin.m[0];
        cullBox[0].y = Instance->m_fvMin.m[1];
        cullBox[0].z = Instance->m_fvMin.m[2];
        cullBox[0].w = 1.0f;
        cullBox[1].x = Instance->m_fvMax.m[0];
        cullBox[1].y = Instance->m_fvMax.m[1];
        cullBox[1].z = Instance->m_fvMax.m[2];
        cullBox[1].w = 1.0f;
        int res = gfx->ClipBoundBox(cullBox[0], cullBox[1], gfx->GetNetMatrix());
#endif /* RETAIL_VTABLES */
        if (res == GM_CLIPCODE_OUTSIDE) {
            return;
        }
    }
    t4Matrix xf;
    Mat4Copy(&xf, &t4mat_Identity);
    xf.row[3].x = UV.x;
    xf.row[3].y = UV.y;
    gfx->RenderModel(Instance, 0, &xf, 2);
}
#endif

//100%
INCLUDE_ASM("object/conveyornode", cConveyorNode_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes the conveyor node to a replay frame.
 *
 * Writes the instance-node part (cInstanceNode_writeToReplayFrame), then the 44-byte node state at +0x1C (Vel, Rotate
 * flags, UVScroll, UV) through the stream's write slot (vtable entry 1).
 *
 * @param stream  replay stream to write to
 */
void cConveyorNode::writeToReplayFrame(cBxReplayFrame* stream)
{
    cInstanceNode::writeToReplayFrame(stream);
    stream->write((const char*)&Vel, 44);
}
#endif
