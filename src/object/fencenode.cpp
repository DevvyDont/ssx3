#include "vtable.h"
#include "common.h"
#include "eefpu.h"
#include "vu0.h"
#include "object/flagnode.h"
#include "world/worldcache.h"
#include "object/movenode.h"
#include "ai/rider.h"
#include "object/animframe.h"
#include "render/ps2gridmesh.h"
#include "world/instancerecord.h"
#include "bx/appman.h"
#include "object/flagset.h"
#include "object/animnode.h"
#include "object/fencenode.h"
#include "bx/math3d.h"
#include "world/world.h"
#include "replay/bxreplayframe.h"
#include "object/instancenode.h"
#include "render/ps2graphicsman.h"
#include "placementnew.h"
#include "bx/mathconst.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "render/graphicsman.h"
#include "visualfx/visualeffectsman.h"

#ifdef SKIP_ASM
void* operator new[](unsigned int size, const char* tag, unsigned int flags, int d) __asm__("operator_new__FUi");
// t4Vector with a 4-float constructor (the bound-box corners).
struct t4VectorXYZW : t4Vector {
    t4VectorXYZW() {}
    t4VectorXYZW(const float& a, const float& b, const float& c, const float& d) { x = a; y = b; z = c; w = d; }
};

// The graphics-manager slot the renders call by hand: 93 ClipBoundBox (its argument is a call).
typedef sVEntry<int(void*, t4Vector*, t4Vector*, t4Matrix*)> tClipBoundBoxSlot;

static inline int IsLoaded_34B9B0(tInstanceRecord* m)
{
    cWorldCache* wc = cWorld_m_pTheWorld->m_pWorldCache;
    if (m->m_SMap.m_uiSectionID == 0xFF)
        return 1;
    int ok = wc->m_WorldView.mp_SectionState[m->m_SMap.m_uiSectionID].state == 6;
    return ok ? wc->m_HullPages[m->m_SMap.m_iHullID].m_State == 3 : 0;
}
#endif

//100%
INCLUDE_ASM("object/fencenode", cFenceNode_cFenceNode1);
#ifdef SKIP_ASM
struct t3Vector_C8E8 {
    float x, y, z;
    t3Vector_C8E8() {}
    void* operator new[](unsigned int, void* p) { return p; }
};



struct sMat_C8E8 {
    float m[4][4];
} __attribute__((aligned(16)));

// PORT: PS2-only VU0 inline asm (4x4 matrix * vector).
static inline t4Vector MulMat_C8E8(const sMat_C8E8* m, const t4Vector* v)
{
#if EE_INLINE_ASM
    t4Vector r;
    __asm__(
        "lqc2      $vf8, %2\n"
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
        : "r"(m), "o"(*v)
        : "memory");
    return r;
#else
    t4Vector r;
    r.x = m->m[0][0] * v->x + m->m[1][0] * v->y + m->m[2][0] * v->z + m->m[3][0] * v->w;
    r.y = m->m[0][1] * v->x + m->m[1][1] * v->y + m->m[2][1] * v->z + m->m[3][1] * v->w;
    r.z = m->m[0][2] * v->x + m->m[1][2] * v->y + m->m[2][2] * v->z + m->m[3][2] * v->w;
    r.w = m->m[0][3] * v->x + m->m[1][3] * v->y + m->m[2][3] * v->z + m->m[3][3] * v->w;
    return r;
#endif /* EE_INLINE_ASM */
}

extern "C" void* cInstanceNode_cInstanceNode1(void* self, int a1, int type, void* obj);
extern "C" void cFenceNode_setupFence(cFenceNode* self);
extern "C" void cFenceNode_setForce(cFenceNode* self, float dt);
extern "C" void cFenceNode_makeNeighbour(cFenceNode* self, tInstanceRecord* obj, bool flag);

/**
 * Constructs a fence node (node type 9) for a fence instance that was hit, and sets it swinging.
 *
 * Runs the record constructor cInstanceNode_cInstanceNode1, installs cFenceNode_vtbl, constructs the 16 Verts (+0x44), copies the
 * fence make-data into FenceData (+0x1C) with InstId set to -1, zeroes Force, ForceMax and ForceStep (+0x2C..+0x34),
 * builds the grid (cFenceNode_setupFence) and zeroes NextPropTime/PrevPropTime (+0x38, +0x3C). The starting force is
 * 0.001 * |info +0x30| * (direction info +0x10 dotted with the fence's normalised x axis when it has a grid mesh
 * (+0x40), or with info +0x20 otherwise); it is applied with cFenceNode_setForce and passed on to the neighbour fences
 * (NextInstance +0x104, PrevInstance +0x108) through cFenceNode_makeNeighbour.
 *
 * @param bucket  update bucket the node joins
 * @param pInst  fence instance record
 * @param tdata  fence make-data (InstId, Type, Flexibility)
 * @param info  intersect info of the hit
 * @return self
 */
cFenceNode* cFenceNode::cFenceNode1(int bucket, void* pInst, tMakeFenceData* tdata, tCollideInfo* info)
{
#if RETAIL_VTABLES
    float force;
    cInstanceNode_cInstanceNode1((this), bucket, 9, pInst);
    FenceData.InstId = 0xFFFFFFFF;
    VPTR_OF(cObjNode, this) = cFenceNode_vtbl;
    new (((t3Vector_C8E8*)&Verts[0])) t3Vector_C8E8[16];
    *(&FenceData) = *tdata;
    ForceMax = 0.0f;
    Force = 0.0f;
    ForceStep = 0.0f;
    FenceData.InstId = 0xFFFFFFFF;
    setupFence();
    NextPropTime = 0;
    PrevPropTime = 0;
    if (GridMesh != 0) {
        t4Vector dir = Vec4Normalize(MulMat_C8E8((sMat_C8E8*)(&Instance->m_fmTransform), &t4vect_XAxis));
        float speed = AbsF(info->Vel);
        force = Vec4Dot(dir, info->Direct);
        force = speed * (force * 0.001f);
    } else {
        force = Vec4Dot(info->Reflect, info->Direct);
        force = force * 0.001f * AbsF(info->Vel);
    }
    setForce(force);
    if ((char*)NextInstance != 0)
        makeNeighbour((tInstanceRecord*)NextInstance, true);
    if ((char*)PrevInstance != 0)
        makeNeighbour((tInstanceRecord*)PrevInstance, false);
    return (this);
#else
    return new (this) cFenceNode(bucket, pInst, tdata, info);
#endif /* RETAIL_VTABLES */
}
#endif
#if !RETAIL_VTABLES
/**
 * Host build: the constructor retail's cFenceNode1 is the out-of-line form of. A fence node for a fence instance that
 * was hit: the make-data with no instance id, no force, the grid built and no propagation delay; the starting force
 * is 0.001 * the hit speed * the hit direction dotted with the fence's normalised x axis (with a grid mesh) or with
 * the reflection (without one); it is applied and passed on to the neighbouring fences.
 *
 * @param bucket  update bucket the node joins
 * @param pInst  fence instance record
 * @param tdata  fence make-data (InstId, Type, Flexibility)
 * @param info  intersect info of the hit
 */
cFenceNode::cFenceNode(int bucket, void* pInst, tMakeFenceData* tdata, tCollideInfo* info)
    : cInstanceNode(bucket, ATYPE_FENCE, (tInstanceRecord*)pInst)
{
    float force;
    FenceData = *tdata;
    ForceMax = 0.0f;
    Force = 0.0f;
    ForceStep = 0.0f;
    FenceData.InstId = 0xFFFFFFFF;
    setupFence();
    NextPropTime = 0;
    PrevPropTime = 0;
    if (GridMesh != 0) {
        t4Vector dir = Vec4Normalize(MulMat_C8E8((sMat_C8E8*)(&Instance->m_fmTransform), &t4vect_XAxis));
        float speed = AbsF(info->Vel);
        force = Vec4Dot(dir, info->Direct);
        force = speed * (force * 0.001f);
    } else {
        force = Vec4Dot(info->Reflect, info->Direct);
        force = force * 0.001f * AbsF(info->Vel);
    }
    setForce(force);
    if (NextInstance != 0)
        makeNeighbour(NextInstance, true);
    if (PrevInstance != 0)
        makeNeighbour(PrevInstance, false);
}
#endif /* !RETAIL_VTABLES */

//100%
INCLUDE_ASM("object/fencenode", cFenceNode_cFenceNode2);
#ifdef SKIP_ASM
// PORT: the unit declares this as void (callers ignore the result); bound by asm label.
#if RETAIL_VTABLES
/**
 * Constructs a fence node for a neighbouring fence instance that a swinging fence pushes.
 *
 * Runs the record constructor cInstanceNode_cInstanceNode1 (node type 9), installs cFenceNode_vtbl, constructs the Verts, copies desc
 * into FenceData with InstId -1, zeroes Force/ForceMax/ForceStep, builds the grid (cFenceNode_setupFence), applies dt
 * (cFenceNode_setForce) and sets both NextPropTime and PrevPropTime (+0x38, +0x3C) to 4. flag is not used.
 *
 * @param bucket  update bucket the node joins
 * @param obj  fence instance record
 * @param desc  fence make-data copied from the pushing fence
 * @param flag  whether this is the next (1) or previous (0) neighbour; unused
 * @param dt  force to start with
 * @return self
 */
extern "C" cFenceNode* cFenceNode_cFenceNode2(cFenceNode* self, int bucket, void* obj, tMakeFenceData* desc,
                                                  int flag, float dt)
{
    cInstanceNode_cInstanceNode1(self, bucket, 9, obj);
    self->FenceData.InstId = 0xFFFFFFFF;
    VPTR_OF(cObjNode, self) = cFenceNode_vtbl;
    new ((t3Vector_C8E8*)&self->Verts[0]) t3Vector_C8E8[16];
    self->FenceData = *desc;
    self->ForceMax = 0.0f;
    self->Force = 0.0f;
    self->ForceStep = 0.0f;
    self->FenceData.InstId = 0xFFFFFFFF;
    self->setupFence();
    self->setForce(dt);
    self->NextPropTime = 4;
    self->PrevPropTime = 4;
    return self;
}
#else
/**
 * Constructs a fence node for a neighbouring fence instance that a swinging fence pushes: the make-data with no
 * instance id, no force, the grid built, the force @p dt applied, and both propagation delays 4.
 *
 * @param bucket  update bucket the node joins
 * @param obj  fence instance record
 * @param desc  fence make-data copied from the pushing fence
 * @param flag  whether this is the next (1) or previous (0) neighbour; unused
 * @param dt  force to start with
 */
cFenceNode::cFenceNode(int bucket, void* obj, tMakeFenceData* desc, int flag, float dt)
    : cInstanceNode(bucket, ATYPE_FENCE, (tInstanceRecord*)obj)
{
    FenceData = *desc;
    ForceMax = 0.0f;
    Force = 0.0f;
    ForceStep = 0.0f;
    FenceData.InstId = 0xFFFFFFFF;
    setupFence();
    setForce(dt);
    NextPropTime = 4;
    PrevPropTime = 4;
}
#endif /* RETAIL_VTABLES */
#endif
#if !RETAIL_VTABLES
/**
 * Host build: retail's constructor under its C name, for the C caller (makeNeighbour).
 *
 * @param bucket  update bucket the node joins
 * @param obj  fence instance record
 * @param desc  fence make-data copied from the pushing fence
 * @param flag  whether this is the next (1) or previous (0) neighbour; unused
 * @param dt  force to start with
 * @return the fence node (@p self)
 */
extern "C" cFenceNode* cFenceNode_cFenceNode2(cFenceNode* self, int bucket, void* obj, tMakeFenceData* desc,
                                                  int flag, float dt)
{
    return new (self) cFenceNode(bucket, obj, desc, flag, dt);
}
#endif /* !RETAIL_VTABLES */

//100%
INCLUDE_ASM("object/fencenode", _$_10cFenceNode);
#ifdef SKIP_ASM
/**
 * Destroys a fence node: deletes its grid mesh (GridMesh) through the graphics manager when it has one; the
 * cInstanceNode part does the rest and frees it when asked.
 */
cFenceNode::~cFenceNode()
{
    cGridMesh* gridMesh = GridMesh;
    if (gridMesh != 0) {
        cGraphicsMan_TheGraphicsMan->DeleteGridMesh(gridMesh);
    }
}
#endif

//100%
INCLUDE_ASM("object/fencenode", cFenceNode_cFenceNode);
#ifdef SKIP_ASM
extern "C" void* cInstanceNode_cInstanceNode(void* self, void* a1, void* stream);

struct sFlagElem_CBE8 {
    float v[4];
    sFlagElem_CBE8() {}
    void* operator new[](unsigned int, void* p) { return p; }
};

#if RETAIL_VTABLES
/**
 * Recreates a swinging fence node from a replay frame: the instance-node part, its 0x24-byte swing state and
 * its mesh.
 *
 * @param bucket  the bucket the node belongs to
 * @param stream  the replay frame (On Tour cBxReplayFrame* data)
 * @return @p self
 */
extern "C" void* cFenceNode_cFenceNode(cFenceNode* self, void* bucket, cBxReplayFrame* stream)
{
    cInstanceNode_cInstanceNode(self, bucket, stream);
    self->FenceData.InstId = 0xFFFFFFFF;
    VPTR_OF(cObjNode, self) = cFenceNode_vtbl;
    new ((char*)&self->GridMesh) sFlagElem_CBE8[16];
    stream->read((char*)&self->FenceData, 36);
    self->setupFence();
    return ((void*)self);
}
#else
/**
 * Recreates a swinging fence node from a replay frame: the instance-node part, its 0x24-byte swing state (from
 * FenceData on, 36 bytes) and its mesh.
 *
 * @param bucket  the bucket the node belongs to
 * @param stream  the replay frame (On Tour cBxReplayFrame* data)
 */
cFenceNode::cFenceNode(int bucket, cBxReplayFrame* stream) : cInstanceNode(bucket, stream)
{
    FenceData.InstId = 0xFFFFFFFF;
    stream->read((char*)&FenceData, 36);
    setupFence();
}
#endif /* RETAIL_VTABLES */
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("object/fencenode", cFenceNode_makeNeighbour);
#ifdef SKIP_ASM
extern "C" void cFenceNode_neighbourCollide(cFenceNode* self, bool flag, float force);

/**
 * Passes a fence's swing on to one neighbouring fence instance.
 *
 * Does nothing without a grid mesh (+0x40) or neighbour. The force passed on is ForceMax (+0x30) * 0.4, with the sign
 * opposite to ForceStep (+0x34). If the neighbour already has a node (+0xC) that is a fence (isType(9)) and |force| is
 * at least 0.25, the node of NextInstance (+0x104) when flag is set, else of PrevInstance (+0x108), gets cFenceNode_neighbourCollide.
 * If the neighbour has no node and |force| is at least 0.25, a 268-byte "Fence" node is allocated and built with
 * cFenceNode_cFenceNode2 (bucket 1, this fence's FenceData).
 *
 * @param obj  neighbour instance record (NextInstance or PrevInstance)
 * @param flag  1 for the next neighbour, 0 for the previous
 */
void cFenceNode::makeNeighbour(tInstanceRecord* obj, bool flag)
{
    if (GridMesh == 0) {
        return;
    }
    if (((char*)obj) == 0) {
        return;
    }
    float force;
    if (ForceStep < 0.0f) {
        force = ForceMax * 0.4f;
    } else {
        force = ForceMax * -0.4f;
    }
    cInstanceNode* node = obj->m_pActiveNode;
    if (node != 0) {
        if (!node->isType(9)) {
            return;
        }
        if (!(0.25f <= AbsF(force))) {
            return;
        }
        if (flag != 0) {
            tInstanceRecord* neighbor = NextInstance;
            if (((char*)neighbor) == 0) {
                return;
            }
            cFenceNode* neighborNode = (cFenceNode*)neighbor->m_pActiveNode;
            if (neighborNode == 0) {
                return;
            }
            neighborNode->neighbourCollide(flag, force);
        } else {
            tInstanceRecord* neighbor = PrevInstance;
            if (((char*)neighbor) == 0) {
                return;
            }
            cFenceNode* neighborNode = (cFenceNode*)neighbor->m_pActiveNode;
            if (neighborNode == 0) {
                return;
            }
            neighborNode->neighbourCollide(false, force);
        }
    } else if (0.25f <= AbsF(force)) {
        void* fence = cMemMan_alloc(268, "Fence", 0x20000000, 0);
        cFenceNode_cFenceNode2((cFenceNode*)fence, 1, obj, &FenceData, flag, force);
    }
}
#endif

//100%
INCLUDE_ASM("object/fencenode", cFenceNode_neighbourCollide);
#ifdef SKIP_ASM
/**
 * Applies a force arriving from a neighbouring fence and arms the propagation timer for that side.
 *
 * Calls cFenceNode_setForce with dt, then sets NextPropTime (+0x38) when on is set, else PrevPropTime (+0x3C), to 4 if it is
 * 0.
 *
 * @param on  1 when the force came through the next neighbour, 0 for the previous
 * @param dt  force to apply
 */
void cFenceNode::neighbourCollide(bool on, float dt)
{
    setForce(dt);
    if (on) {
        if (NextPropTime == 0) {
            NextPropTime = 4;
        }
    } else {
        if (PrevPropTime == 0) {
            PrevPropTime = 4;
        }
    }
}
#endif

//100%
INCLUDE_ASM("object/fencenode", cFenceNode_update);
#ifdef SKIP_ASM
extern "C" void cFenceNode_updateGrid(cFenceNode* self);


/**
 * Swings a hit fence section back and forth with a decaying amplitude and passes the swing on to its
 * neighbours.
 *
 * Each neighbour timer that runs out pushes the next or previous fence section (cFenceNode_makeNeighbour). At each end
 * of a
 * swing the amplitude halves; once it and the angle are near 0 the node expires (slot 34).
 */
void cFenceNode::update()
{
    if (NextPropTime > 0) {
        if (--NextPropTime == 0) {
            makeNeighbour((tInstanceRecord*)NextInstance, true);
        }
    }
    if (PrevPropTime > 0) {
        if (--PrevPropTime == 0) {
            makeNeighbour((tInstanceRecord*)PrevInstance, false);
        }
    }
    cFenceNodeState* state = (cFenceNodeState*)&FenceData; // the cFenceNodeState part (+0x1C)
    Force += ForceStep;
    if (ForceMax < 0.01f && AbsF(state->Force) < 0.01f) {
        expire(true);
        return;
    }
    if (0.0f <= ForceStep) {
        if (Force >= ForceMax) {
            float amplitude = ForceMax;
            Force = amplitude;
            float halfAmp = amplitude * 0.5f;
            ForceMax = halfAmp;
            ForceStep = -halfAmp * 0.1f;
        }
    } else {
        float amplitude = ForceMax;
        float na = -amplitude;
        if (Force <= na) {
            Force = na;
            float halfAmp = amplitude * 0.5f;
            ForceMax = halfAmp;
            ForceStep = halfAmp * 0.1f;
        }
    }
    updateGrid();
}
#endif

//100%
INCLUDE_ASM("object/fencenode", cFenceNode_updateGrid);
#ifdef SKIP_ASM
extern float cFenceNode_updateGrid_bendtable[];

struct sFsVec4_CF98 {
    float x, y, z, w;
    sFsVec4_CF98() {}
    sFsVec4_CF98(float ax, float ay, float az, float aw) : x(ax), y(ay), z(az), w(aw) {}
} __attribute__((aligned(16)));

struct sFsVec3_CF98 : t3Vector {
    sFsVec3_CF98() {}
    sFsVec3_CF98(float ax, float ay, float az) { x = ax; y = ay; z = az; }
};

// PORT: VU0 macro-mode vector scale in place (v *= s).
static inline void fsScaleIn_CF98(sFsVec4_CF98& v, float s)
{
#if EE_INLINE_ASM
    __asm__(
        "mfc1       $2, %2\n"
        "lqc2       $vf4, 0x0(%1)\n"
        "qmtc2.ni   $2, $vf3\n"
        "vmulx.xyzw $vf5, $vf4, $vf3x\n"
        "sqc2       $vf5, 0x0(%1)\n"
        : "=m"(v)
        : "r"(&v), "f"(s)
        : "$2");
#else
    v.x *= s;
    v.y *= s;
    v.z *= s;
    v.w *= s;
#endif /* EE_INLINE_ASM */
}

// PORT: VU0 macro-mode vector scale (a * s).
static inline sFsVec4_CF98 fsScale_CF98(const sFsVec4_CF98& a, float s)
{
#if EE_INLINE_ASM
    sFsVec4_CF98 r;
    __asm__(
        "mfc1       $2, %2\n"
        "lqc2       $vf4, 0x0(%1)\n"
        "qmtc2.ni   $2, $vf3\n"
        "vmulx.xyzw $vf5, $vf4, $vf3x\n"
        "sqc2       $vf5, %0\n"
        : "=m"(r)
        : "r"(&a), "f"(s)
        : "$2");
    return r;
#else
    sFsVec4_CF98 r;
    r.x = a.x * s;
    r.y = a.y * s;
    r.z = a.z * s;
    r.w = a.w * s;
    return r;
#endif /* EE_INLINE_ASM */
}

static inline sFsVec3_CF98 fsAdd_CF98(const t3Vector& a, const sFsVec4_CF98& b)
{
    return sFsVec3_CF98(a.x + b.x, a.y + b.y, a.z + b.z);
}



/**
 * Bends a fence's grid mesh by its current force.
 *
 * Does nothing without a grid mesh (+0x40). The sway vector is (200, 0, 0) * Force (+0x2C) * Flexibility (+0x24); each
 * of the 8 columns gets it scaled by the weight table cFenceNode_updateGrid_bendtable. The top row (+0x44) always
 * moves; the bottom row (+0xA4) moves too when the fence Type (+0x20) is kFenceType_SwingBottom, otherwise it stays at
 * rest. The 16 points go to the mesh's vtable entry 3.
 *
 */
void cFenceNode::updateGrid()
{
    cFenceNode* self = this;
    if (self->GridMesh == 0) {
        return;
    }
    float swing = self->Force * self->FenceData.Flexibility;
    sFsVec4_CF98 dir(200.0f, 0.0f, 0.0f, 0.0f);
    fsScaleIn_CF98(dir, swing);
    sFsVec4_CF98 offs[8];
    sFsVec4_CF98* offsetIter = offs;
    for (int i = 0; i < 8; i++) {
        *offsetIter++ = fsScale_CF98(dir, cFenceNode_updateGrid_bendtable[i]);
    }
    sFsVec3_CF98 pts[16];
    if (self->FenceData.Type == tMakeFenceData::kFenceType_SwingBottom) {
        for (int i = 0; i < 8; i++) {
            pts[i] = fsAdd_CF98(self->Verts[i], offs[i]);
            pts[i + 8] = fsAdd_CF98(self->Verts[i + 8], offs[i]);
        }
    } else {
        for (int i = 0; i < 8; i++) {
            pts[i] = fsAdd_CF98(self->Verts[i], offs[i]);
            pts[i + 8] = static_cast<const sFsVec3_CF98&>(self->Verts[i + 8]); // the bottom row stays at rest
        }
    }
    self->GridMesh->Update((t3Vector*)pts);
}
#endif

//100%
INCLUDE_ASM("object/fencenode", cFenceNode_setupFence);
#ifdef SKIP_ASM
// t3Vector / t2Vector / tARGB with the constructors the interpolation needs.
struct sFsV3_D1E8 : t3Vector {
    sFsV3_D1E8() {}
    sFsV3_D1E8(float ax, float ay, float az) { x = ax; y = ay; z = az; }
};

struct sFsV2_D1E8 : t2Vector {
    sFsV2_D1E8() {}
    sFsV2_D1E8(float ax, float ay) { x = ax; y = ay; }
};

struct sFsCol_D1E8 : tARGB {
    sFsCol_D1E8() {}
};

inline sFsV3_D1E8 operator+(const sFsV3_D1E8& a, const sFsV3_D1E8& b) { return sFsV3_D1E8(a.x + b.x, a.y + b.y, a.z + b.z); }
inline sFsV3_D1E8 operator-(const sFsV3_D1E8& a, const sFsV3_D1E8& b) { return sFsV3_D1E8(a.x - b.x, a.y - b.y, a.z - b.z); }
inline sFsV3_D1E8 operator*(const sFsV3_D1E8& a, float s) { return sFsV3_D1E8(a.x * s, a.y * s, a.z * s); }
inline sFsV2_D1E8 operator+(const sFsV2_D1E8& a, const sFsV2_D1E8& b) { return sFsV2_D1E8(a.x + b.x, a.y + b.y); }
inline sFsV2_D1E8 operator-(const sFsV2_D1E8& a, const sFsV2_D1E8& b) { return sFsV2_D1E8(a.x - b.x, a.y - b.y); }
inline sFsV2_D1E8 operator*(const sFsV2_D1E8& a, float s) { return sFsV2_D1E8(a.x * s, a.y * s); }



/**
 * Builds a fence's flexible grid mesh from its instance's quad: 8 columns of top and bottom vertices.
 *
 * Clears the neighbour instances (+0x104, +0x108) and marks the instance record (+0x18, flags +0x8: clear bit 1, set
 * bit 2). The graphics manager (cGraphicsMan_TheGraphicsMan, vtable +0x10D8) creates an 8x2 grid mesh (slot 76, flags
 * 0x60000000) into +0x40 and returns mesh 0's quad (slot 97: 4 corners, UVs, colours). The 8 top (+0x44) and bottom
 * (+0xA4) vertices, 16 UVs and 16 colours (alpha 1.0) are interpolated in sevenths between the quad's corners, handed
 * to the grid mesh (its slot 6), and cFenceNode_updateGrid updates the grid.
 *
 */
void cFenceNode::setupFence()
{
    cFenceNode* self = this;
    self->NextInstance = 0;
    self->PrevInstance = 0;
    self->Instance->m_iFlags = (self->Instance->m_iFlags & ~2u) | 4;
    cPS2GraphicsMan* mgr = cGraphicsMan_TheGraphicsMan;
    self->GridMesh = mgr->CreateGridMesh(8, 2, 0x60000000u);
    sFsV3_D1E8 pos[4];
    sFsV2_D1E8 quv[4];
    sFsCol_D1E8 qcol[4];
    mgr->GetMeshQuad(self->Instance, 0, pos, quv, qcol);
    sFsV2_D1E8 uv[16];
    sFsCol_D1E8 col[16];
    for (int i = 0; i < 8; i++) {
        float column = (float)i;
        self->Verts[i] = pos[0] + (pos[1] - pos[0]) * column * (1.0f / 7.0f);
        self->Verts[i + 8] = pos[2] + (pos[3] - pos[2]) * column * (1.0f / 7.0f);
        uv[i] = quv[0] + (quv[1] - quv[0]) * column * (1.0f / 7.0f);
        uv[i + 8] = quv[2] + (quv[3] - quv[2]) * column * (1.0f / 7.0f);
        col[i].A = 1.0f;
        col[i].R = qcol[0].R + (qcol[1].R - qcol[0].R) * column * (1.0f / 7.0f);
        col[i].G = qcol[0].G + (qcol[1].G - qcol[0].G) * column * (1.0f / 7.0f);
        col[i].B = qcol[0].B + (qcol[1].B - qcol[0].B) * column * (1.0f / 7.0f);
        col[i + 8].A = 1.0f;
        col[i + 8].R = qcol[2].R + (qcol[3].R - qcol[2].R) * column * (1.0f / 7.0f);
        col[i + 8].G = qcol[2].G + (qcol[3].G - qcol[2].G) * column * (1.0f / 7.0f);
        col[i + 8].B = qcol[2].B + (qcol[3].B - qcol[2].B) * column * (1.0f / 7.0f);
    }
    self->GridMesh->Update((float*)pos, (float*)col, (float*)uv);
    self->updateGrid();
}
#endif

//100%
INCLUDE_ASM("object/fencenode", cFenceNode_onCollide);
#ifdef SKIP_ASM
/**
 * Adds a collision's push to the fence's swing, unless it is already swinging fully, and arms both neighbour
 * timers.
 *
 * The C declaration keeps only the collision info (On Tour also passes the intersect info and the being).
 *
 * @param obj  the collision info (On Tour const tCollideInfo* tc)
 */
void cFenceNode::onCollide(const tCollideInfo* obj, const tIntersectInfo*, cBeing*)
{
    tCollideInfo* hitInfo = (tCollideInfo*)obj;
    if (ForceMax >= 1.0f) return;
    float dot = Vec4Dot(hitInfo->Reflect, hitInfo->Direct);
    setForce(dot * 0.001f * hitInfo->Vel);
    if (NextPropTime == 0) NextPropTime = 4;
    if (PrevPropTime == 0) PrevPropTime = 4;
}
#endif

//100%
INCLUDE_ASM("object/fencenode", cFenceNode_setForce);
#ifdef SKIP_ASM
/**
 * Adds a hit force to a fence's swing.
 *
 * ForceMax (+0x30) grows by |force| up to 1. ForceStep (+0x34) becomes ForceMax * 0.1, signed like force when the fence
 * is at rest (ForceStep 0) and keeping its current sign otherwise.
 *
 * @param force  force to add (sign gives the direction when at rest)
 */
void cFenceNode::setForce(float force)
{
    cFenceNode* self = this;
    self->ForceMax += AbsF(force);
    if (self->ForceMax > 1.0f) {
        self->ForceMax = 1.0f;
    }
    if (self->ForceStep == 0.0f) {
        if (force < 0.0f) {
            self->ForceStep = self->ForceMax * -0.1f;
        } else {
            self->ForceStep = self->ForceMax * 0.1f;
        }
    } else if (self->ForceStep < 0.0f) {
        self->ForceStep = self->ForceMax * -0.1f;
    } else {
        self->ForceStep = self->ForceMax * 0.1f;
    }
}
#endif

//100%
INCLUDE_ASM("object/fencenode", cFenceNode_render);
#ifdef SKIP_ASM
/**
 * Draws a fence section, through its swinging grid mesh when it has one, unless its model is culled or not
 * loaded.
 */
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
void cFenceNode::render()
{
    if (!IsLoaded_34B9B0(Instance)) {
        return;
    }
    cPS2GraphicsMan* gm = cGraphicsMan_TheGraphicsMan;
    float one = 1.0f;
    {
        tInstanceRecord* model = Instance;
#if RETAIL_VTABLES
        tClipBoundBoxSlot* vt = (tClipBoundBoxSlot*)VPTR_OF(cGraphicsMan, gm);
        void* thisp = vthis(gm, vt[93]);
        t4VectorXYZW boxMin(model->m_fvMin.m[0], model->m_fvMin.m[1], model->m_fvMin.m[2], one);
        t4VectorXYZW boxMax(model->m_fvMax.m[0], model->m_fvMax.m[1], model->m_fvMax.m[2], one);
        t4Vector* pb = &boxMax;
        t4Matrix cullInfo = gm->GetNetMatrix();
        if (vt[93].fn(thisp, &boxMin, pb, &cullInfo) == GM_CLIPCODE_OUTSIDE) {
#else
        t4VectorXYZW boxMin(model->m_fvMin.m[0], model->m_fvMin.m[1], model->m_fvMin.m[2], one);
        t4VectorXYZW boxMax(model->m_fvMax.m[0], model->m_fvMax.m[1], model->m_fvMax.m[2], one);
        t4Matrix cullInfo = gm->GetNetMatrix();
        if (gm->ClipBoundBox(boxMin, boxMax, cullInfo) == GM_CLIPCODE_OUTSIDE) {
#endif /* RETAIL_VTABLES */
            return;
        }
    }
    gm->m_pCurrentDrawState[1] = gm->m_pCurrentDrawState[0];
    sDrawState* renderState = gm->m_pCurrentDrawState;
    gm->m_pCurrentDrawState = renderState + 1;
    // the pushed state's blend mode (bits 2-6 of its second word) = 5
    renderState[1].m_bitGroups[1] = ((int)renderState[1].m_bitGroups[1] & ~0x7C) | 0x14;
    tInstanceRecord* model = Instance;
    void* pos = &model->m_fmTransform;
    cGridMesh* gridMesh = GridMesh;
    if (gridMesh != 0) {
        gridMesh->Render((const t4Matrix*)pos, model->m_MaterialBlock, 0);
    } else {
        gm->RenderModel(model, 0, 0, 0);
    }
    gm->m_pCurrentDrawState--;
}
#endif

//100%
INCLUDE_ASM("object/fencenode", cFenceNode_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes a fence node to a replay frame: the instance-node part and its 0x24-byte swing state.
 *
 * @param stream  the replay frame (On Tour cBxReplayFrame* data)
 */
void cFenceNode::writeToReplayFrame(cBxReplayFrame* stream)
{
    cInstanceNode::writeToReplayFrame(stream);
    stream->write((const char*)&FenceData, 36);
}
#endif
