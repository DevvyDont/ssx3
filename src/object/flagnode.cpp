#include "vtable.h"
#include "common.h"
#include "vu0.h"
#include "ai/rider.h"
#include "world/instancerecord.h"
#include "bx/appman.h"
#include "bx/math3d.h"
#include "object/flagset.h"
#include "object/flagnode.h"
#include "object/springrailnode.h"
#include "object/floatrailnode.h"
#include "replay/bxreplayframe.h"
#include "world/world.h"
#include "world/worldcache.h" /* tResourceID */
#include "world/worldrecords.h" /* tModelRecord */
#include "bx/mathconst.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "libc.h"
#include "util/objectinterface.h"
#include "object/movenode.h"
#include "object/animframe.h"
#include "render/ps2gridmesh.h"
#include "object/animnode.h"
#include "object/fencenode.h"
#include "object/instancenode.h"
#include "render/ps2graphicsman.h"
#include "placementnew.h"
#include "bx/bxutil.h"
#include "render/graphicsman.h"
#include "visualfx/visualeffectsman.h"

//100%
INCLUDE_ASM("object/flagnode", tFlagState_tFlagState);
#ifdef SKIP_ASM
static inline float perSec_34AC88(float x)
{
    return x * (1.0f / (float)cAppMan_TheAppMan->TimerHz);
}

/**
 * Converts flag make-data into the runtime flag state, turning per-second rates into per-frame ones.
 *
 * The held-side and over-saturate ints become bytes (mBaseSideHeld, mOppositeSideHeld, mPerpSideHeld, mOverSaturate);
 * the 4 wave Speeds and the U/V scroll rates are divided by the frame rate (cAppMan_TheAppMan +0x10); Magnitudes,
 * Frequencies, low/high wind movement and MinWindFactor are copied.
 *
 * @param out  tFlagState to fill (0x58 bytes)
 * @param src  tMakeFlagData to read
 * @return out
 */
extern "C" tFlagState* tFlagState_tFlagState(tFlagState* out, void* src)
{
    tFlagState* flagState = out;
    tMakeFlagData* makeData = (tMakeFlagData*)src;
    flagState->mBaseSideHeld = makeData->BaseSideHeld != 0;
    flagState->mOppositeSideHeld = makeData->OppositeSideHeld != 0;
    flagState->mPerpSideHeld = makeData->PerpSideHeld != 0;
    flagState->mOverSaturate = makeData->OverSaturate != 0;
    {
        float x = makeData->LowWindX;
        float y = makeData->LowWindY;
        float z = makeData->LowWindZ;
        flagState->mLowWindMovement[0] = x;
        flagState->mLowWindMovement[1] = y;
        flagState->mLowWindMovement[2] = z;
    }
    {
        float x = makeData->HighWindX;
        float y = makeData->HighWindY;
        float z = makeData->HighWindZ;
        flagState->mHighWindMovement[0] = x;
        flagState->mHighWindMovement[1] = y;
        flagState->mHighWindMovement[2] = z;
    }
    flagState->mMinWindFactor = makeData->MinWindFactor;
    flagState->mUScrollRate = perSec_34AC88(makeData->UScroll);
    flagState->mVScrollRate = perSec_34AC88(makeData->VScroll);
    flagState->mSpeed[0] = perSec_34AC88(makeData->Speed1);
    flagState->mMagnitude[0] = makeData->Magnitude1;
    flagState->mFrequency[0] = makeData->Frequency1;
    flagState->mSpeed[1] = perSec_34AC88(makeData->Speed2);
    flagState->mMagnitude[1] = makeData->Magnitude2;
    flagState->mFrequency[1] = makeData->Frequency2;
    flagState->mSpeed[2] = perSec_34AC88(makeData->Speed3);
    flagState->mMagnitude[2] = makeData->Magnitude3;
    flagState->mFrequency[2] = makeData->Frequency3;
    flagState->mSpeed[3] = perSec_34AC88(makeData->Speed4);
    flagState->mMagnitude[3] = makeData->Magnitude4;
    flagState->mFrequency[3] = makeData->Frequency4;
    return out;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("object/flagnode", __9cFlagNodeiP15tInstanceRecordPv);
#ifdef SKIP_ASM
/**
 * Constructs a flag node (node type 10) and registers the flag with the flag manager.
 *
 * Runs the record constructor cInstanceNode::cInstanceNode, installs cFlagNode_vtbl, sets the record's m_iFlags to
 * (m_iFlags & ~0x2) | 0x4,
 * converts src (tFlagState_tFlagState) and adds the instance to the flag manager (cFlagManager::AddFlag on cObjectInterface_getFlagManager()).
 *
 * @param bucket  update bucket
 * @param node  flag instance record
 * @param src  flag make-data
 */
cFlagNode::cFlagNode(int bucket, tInstanceRecord* node, void* src) : cInstanceNode(bucket, ATYPE_FLAG, node)
{
    tFlagState desc;
    node->m_iFlags = (node->m_iFlags & 0xFFFFFFFD) | 4;
    tFlagState_tFlagState(&desc, src);
    ((cFlagManager*)cObjectInterface_getFlagManager())->AddFlag(node, &desc);
}
#endif

//100%
INCLUDE_ASM("object/flagnode", __9cFlagNodeiP14cBxReplayFrame);
#ifdef SKIP_ASM
/**
 * Constructs a flag node on top of the instance-node constructor.
 *
 * Runs the cInstanceNode replay constructor (cInstanceNode::cInstanceNode) with the bucket and frame, then stores
 * cFlagNode's vtable.
 *
 * @param bucket  update bucket
 * @param stream  the replay frame, passed on to the cInstanceNode replay constructor
 */
cFlagNode::cFlagNode(int bucket, cBxReplayFrame* stream) : cInstanceNode(bucket, stream)
{
}
#endif

//100%
INCLUDE_ASM("object/flagnode", _$_9cFlagNode);
#ifdef SKIP_ASM
/**
 * Destroys a flag node: removes its flag from the flag manager (cFlagManager::RemoveFlag); the cInstanceNode part does
 * the rest and frees it when asked.
 */
cFlagNode::~cFlagNode()
{
    ((cFlagManager*)cObjectInterface_getFlagManager())->RemoveFlag(Instance);
}
#endif

//100%
INCLUDE_ASM("object/flagnode", writeToReplayFrame__9cFlagNodeP14cBxReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes the flag node's replay data using the base cInstanceNode::writeToReplayFrame().
 *
 * @param stream  the replay frame stream
 */
void cFlagNode::writeToReplayFrame(cBxReplayFrame* stream)
{
    cInstanceNode::writeToReplayFrame(stream);
}
#endif

//100%
INCLUDE_ASM("object/flagnode", render__9cFlagNode);
#ifdef SKIP_ASM
/**
 * Draws nothing: the flag node's render has an empty body.
 */
void cFlagNode::render()
{
}
#endif

//100%
INCLUDE_ASM("object/flagnode", __13tFlagSetState);
#ifdef SKIP_ASM
/**
 * Constructs a flag-set state: no instances, model id -1.
 *
 * Sets mCurrentNumInstances to 0 and mModelID to -1. The state is the base (the first 0x60 bytes) of a cFlagSet.
 */
tFlagSetState::tFlagSetState()
{
    mCurrentNumInstances = 0;
    mModelID = 0xFFFFFFFFU;
}
#endif

//100%
INCLUDE_ASM("object/flagnode", __8cFlagSet);
#ifdef SKIP_ASM
/**
 * Constructs an empty flag set.
 *
 * The tFlagSetState base runs first; then it nulls mGridMesh and mVerts, clears the 60 mInstances and gives the set
 * the current grid-update parity cFlagSet::mgFrameToUpdateGridCounter (mFrameToUpdateGrid), which then alternates 0/1
 * for the next set.
 */
cFlagSet::cFlagSet() : mGridMesh(0), mVerts(0)
{
    int i;
    for (i = 0; i < 60; i++) {
        mInstances[i] = 0;
    }
    int id = cFlagSet::mgFrameToUpdateGridCounter;
    mFrameToUpdateGrid = id;
    cFlagSet::mgFrameToUpdateGridCounter = id + 1;
    if (cFlagSet::mgFrameToUpdateGridCounter >= 2) {
        cFlagSet::mgFrameToUpdateGridCounter = 0;
    }
}
#endif

//100%
INCLUDE_ASM("object/flagnode", _$_8cFlagSet);
#ifdef SKIP_ASM
/**
 * Destroys a flag set: nothing of its own to release (it is freed when the destructor is called to delete it).
 */
cFlagSet::~cFlagSet()
{
}
#endif

//100%
INCLUDE_ASM("object/flagnode", SameKind__8cFlagSetP10tFlagStateP15tInstanceRecord);
#ifdef SKIP_ASM
/**
 * Returns whether a flag set in use already holds flags of the same kind as a new one.
 *
 * True when the set has instances (+0x5C), its model id (+0x58) equals the instance's model id (first word of ctx
 * +0x80) and the 0x58-byte flag data compares equal (memcmp).
 *
 * @param data  converted flag data of the new flag
 * @param ctx  instance record of the new flag
 * @return true if the flag can join this set
 */
bool cFlagSet::SameKind(tFlagState* data, tInstanceRecord* ctx)
{
    if (mCurrentNumInstances == 0) {
        return false;
    }
    if (*(int*)ctx->m_Model != mModelID) {
        return false;
    }
    return memcmp(data, this, 88) == 0;
}
#endif

//100%
INCLUDE_ASM("object/flagnode", AddFlag__8cFlagSetP10tFlagStateP15tInstanceRecord);
#ifdef SKIP_ASM
/**
 * Adds a flag instance to a flag set, creating the set's cloth mesh for the first one.
 *
 * For an empty set it copies the flag data (mFlagData), stores the instance's model id (mModelID) and builds the mesh
 * (cFlagSet::CreateMesh). The instance is appended to mInstances and mCurrentNumInstances incremented; nothing checks
 * the 60-entry limit.
 *
 * @param def  converted flag data
 * @param mesh  instance record of the flag
 */
void cFlagSet::AddFlag(tFlagState* def, tInstanceRecord* mesh)
{
    if (mCurrentNumInstances == 0) {
        mFlagData = *def;
        mModelID = mesh->m_Model->m_RID;
        CreateMesh(mesh);
    }
    mInstances[mCurrentNumInstances] = mesh;
    mCurrentNumInstances++;
}
#endif

//100%
INCLUDE_ASM("object/flagnode", RemoveFlag__8cFlagSetP15tInstanceRecord);
#ifdef SKIP_ASM
/**
 * Removes a flag instance from a flag set, purging the mesh when the set empties.
 *
 * Fails when the set is empty or its model id (+0x58) differs from the instance's. Otherwise finds the instance by id
 * (+0x78), moves the last instance into its place, clears the last slot and decrements the count; an empty set frees
 * its mesh (cFlagSet::PurgeMesh).
 *
 * @param rider  instance record of the flag to remove
 * @return true if the instance was removed
 */
bool cFlagSet::RemoveFlag(tInstanceRecord* rider)
{
    if (mCurrentNumInstances == 0) {
        return false;
    }
    if (*((int*)rider->m_Model) != mModelID) {
        return false;
    }
    for (int i = 0; i < mCurrentNumInstances; i++) {
        if (((int)mInstances[i]->m_RID) == ((int)rider->m_RID)) {
            mInstances[i] = mInstances[mCurrentNumInstances - 1];
            mInstances[mCurrentNumInstances - 1] = 0;
            if (--mCurrentNumInstances == 0) {
                PurgeMesh();
            }
            return true;
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("object/flagnode", CreateMesh__8cFlagSetP15tInstanceRecord);
#ifdef SKIP_ASM
extern "C" void updateGrid__8cFlagSetP8t3Vector(cFlagSet* self, t3Vector* verts);

// PORT: operator_new__FUi really takes (size, tag, flags, d); bound by asm label
void* operator new[](unsigned int size, const char* tag, unsigned int flags, int d) __asm__("operator_new__FUi");

struct sFsV2_CM : t2Vector {
    sFsV2_CM() {}
    sFsV2_CM(float ax, float ay) { x = ax; y = ay; }
};

struct sFsCol_CM : tARGB {
    sFsCol_CM() {}
};

inline t3Vector operator+(const t3Vector& a, const t3Vector& b) { return t3Vector(a.x + b.x, a.y + b.y, a.z + b.z); }
inline t3Vector operator*(const t3Vector& a, float s) { return t3Vector(a.x * s, a.y * s, a.z * s); }
inline sFsV2_CM operator+(const sFsV2_CM& a, const sFsV2_CM& b) { return sFsV2_CM(a.x + b.x, a.y + b.y); }
inline sFsV2_CM operator*(const sFsV2_CM& a, float s) { return sFsV2_CM(a.x * s, a.y * s); }

// Uniform float in [0, 1) built from the random mantissa bits.
static inline float randf_CM()
{
    union {
        int i;
        float f;
    } u;
    u.i = (BXrand() & 0x7FFFFF) | 0x3F800000;
    return u.f - 1.0f;
}



/**
 * Builds a flag set's cloth grid mesh from a flag instance's quad, then computes its first frame.
 *
 * The grid is 8 by 2 vertices when the set has almost no wind, otherwise 8 by 5; positions, UVs and colours
 * are
 * interpolated from the quad's corners (renderer slot 97). The four flag phases start random.
 *
 * @param item  the flag's instance record (On Tour tInstanceRecord* pInst)
 */
void cFlagSet::CreateMesh(tInstanceRecord* item)
{
    cFlagSet* self = this;
    int i;
    for (i = 0; i < 4; i++) {
        self->mFlagTime[i] = randf_CM();
    }
    self->mScrollU = 0.0f;
    self->mScrollV = 0.0f;
    cPS2GraphicsMan* mgr = cGraphicsMan_TheGraphicsMan;
    sFsV2_CM quv[4];
    sFsCol_CM qcol[4];
    t3Vector pos[4];
    mgr->GetMeshQuad(item, 0, pos, quv, qcol);
    if (self->mFlagData.mMagnitude[2] < 0.01f && self->mFlagData.mMagnitude[3] < 0.01f) {
        self->mFlagVertsHorizontal = 8;
        self->mFlagVertsVertical = 2;
    } else {
        self->mFlagVertsHorizontal = 8;
        self->mFlagVertsVertical = 5;
    }
    self->mfFlagVertsHorizontalMinusOne = (float)(self->mFlagVertsHorizontal - 1);
    self->mfFlagVertsVerticalMinusOne = (float)(self->mFlagVertsVertical - 1);
    self->mGridMesh = mgr->CreateGridMesh(self->mFlagVertsHorizontal, self->mFlagVertsVertical, 0x60000000u);
    if (self->mGridMesh == 0) {
        return;
    }
    int n = self->mFlagVertsHorizontal * self->mFlagVertsVertical;
    t3Vector** pv = &self->mVerts;
    *pv = new ("Flag Verts", 0x20000000, 0) t3Vector[n];
    sFsV2_CM uv[50];
    sFsCol_CM col[50];
    int idx = 0;
    for (int row = 0; row < self->mFlagVertsVertical; row++) {
        for (int column = 0; column < self->mFlagVertsHorizontal; column++) {
            float fc = (float)column / self->mfFlagVertsHorizontalMinusOne;
            float fr = (float)row / self->mfFlagVertsVerticalMinusOne;
            self->mVerts[idx] =
                (pos[0] * (1.0f - fc) + pos[1] * fc) * (1.0f - fr) + (pos[2] * (1.0f - fc) + pos[3] * fc) * fr;
            uv[idx] = (quv[0] * (1.0f - fc) + quv[1] * fc) * (1.0f - fr) + (quv[2] * (1.0f - fc) + quv[3] * fc) * fr;
            col[idx].A = 1.0f;
            col[idx].R = (qcol[0].R * (1.0f - fc) + qcol[1].R * fc) * (1.0f - fr) +
                         (qcol[2].R * (1.0f - fc) + qcol[3].R * fc) * fr;
            col[idx].G = (qcol[0].G * (1.0f - fc) + qcol[1].G * fc) * (1.0f - fr) +
                         (qcol[2].G * (1.0f - fc) + qcol[3].G * fc) * fr;
            col[idx].B = (qcol[0].B * (1.0f - fc) + qcol[1].B * fc) * (1.0f - fr) +
                         (qcol[2].B * (1.0f - fc) + qcol[3].B * fc) * fr;
            idx++;
        }
    }
    t3Vector verts[50];
    self->updateGrid((t3Vector*)verts);
    self->mGridMesh->Update((float*)verts, (float*)col, (float*)uv);
}
#endif

//100%
INCLUDE_ASM("object/flagnode", PurgeMesh__8cFlagSet);
#ifdef SKIP_ASM
/**
 * Frees a flag set's grid mesh and vertex buffer.
 *
 * Releases the grid mesh (+0x60) through graphics-manager slot 77 and frees the vertex array (+0x74) with cMemMan_free,
 * nulling each pointer.
 */
void cFlagSet::PurgeMesh()
{
    cGridMesh* mesh = mGridMesh;
    if (mesh != 0) {
        cGraphicsMan_TheGraphicsMan->DeleteGridMesh(mesh);
        mGridMesh = 0;
    }
    void* verts = mVerts;
    if (verts != 0) {
        cMemMan_free(verts);
        mVerts = 0;
    }
}
#endif

//100%
INCLUDE_ASM("object/flagnode", update__8cFlagSet);
#ifdef SKIP_ASM
cFlagManager* cObjectInterface_getFlagManager_view() __asm__("cObjectInterface_getFlagManager");
extern "C" int cObjectInterface_getAITick();





/**
 * Updates a flag set: advances its wave clocks, regenerates the cloth every other frame and scrolls its texture.
 *
 * Returns when flag updates are off (cFlags::m_EnableUpdate), the set is empty (+0x5C) or has no grid mesh (+0x60).
 * The wind blend is mMinWindFactor (+0x4C) + the flag manager's wind factor (cObjectInterface_getFlagManager() +0x10)
 * * (1 - mMinWindFactor); each of the 4 clocks mFlagTime (+0x78) advances by mSpeed[i] (+0x4) times that and wraps at
 * 1. On frames whose parity (cObjectInterface_getAITick() % 2) equals mFrameToUpdateGrid (+0x90) it builds up to 50
 * vertices with cFlagSet::updateGrid and hands them to the mesh's vtable entry 3. When either scroll rate (+0x50,
 * +0x54) exceeds 0.001 it adds them to mScrollU/V (+0x88, +0x8C), wrapping at 1.
 *
 */
void cFlagSet::update()
{
    cFlagSet* self = this;
    if (cFlags::m_EnableUpdate == 0) {
        return;
    }
    if (self->mCurrentNumInstances == 0) {
        return;
    }
    if (self->mGridMesh == 0) {
        return;
    }
    cFlagManager* wind = cObjectInterface_getFlagManager_view();
    float k = self->mFlagData.mMinWindFactor;
    float windBlend = k + wind->mCurrentWindFactor * (1.0f - k);
    int i;
    for (i = 0; i < 4; i++) {
        self->mFlagTime[i] += self->mFlagData.mSpeed[i] * windBlend;
        if (1.0f <= self->mFlagTime[i]) {
            self->mFlagTime[i] -= 1.0f;
        }
    }
    if (cObjectInterface_getAITick() % 2 == self->mFrameToUpdateGrid) {
        t3Vector verts[50];
        self->updateGrid(verts);
        self->mGridMesh->Update((t3Vector*)verts);
    }
    if (0.001f < self->mFlagData.mUScrollRate || 0.001f < self->mFlagData.mVScrollRate) {
        self->mScrollU += self->mFlagData.mUScrollRate;
        if (1.0f < self->mScrollU) {
            self->mScrollU -= 1.0f;
        }
        self->mScrollV += self->mFlagData.mVScrollRate;
        if (1.0f < self->mScrollV) {
            self->mScrollV -= 1.0f;
        }
    }
}
#endif

//100%
INCLUDE_ASM("object/flagnode", render__8cFlagSet);
#ifdef SKIP_ASM
// PORT: 128-bit integer mode for VU0 asm memory operands
typedef int cQuad128_34B9B0 __attribute__((mode(TI)));


// t4Vector with a 4-float constructor (the bound-box corners).
struct t4VectorXYZW : t4Vector {
    t4VectorXYZW() {}
    t4VectorXYZW(const float& a, const float& b, const float& c, const float& d) { x = a; y = b; z = c; w = d; }
};

// A draw state's alpha field (bits 12-19 of its first word) and blend mode (bits 2-6 of its second).
static inline void SetDrawStateAlpha(sDrawState* ds, int v)
{
    ds->m_bitGroups[0] = ((v << 12) & 0xFF000) | ((int)ds->m_bitGroups[0] & ~0xFF000);
}
static inline void SetDrawStateBlendMode(sDrawState* ds, int v)
{
    ds->m_bitGroups[1] = ((int)ds->m_bitGroups[1] & ~0x7C) | ((v << 2) & 0x7C);
}

// The graphics-manager slot the renders call by hand: 93 ClipBoundBox (its argument is a call).
typedef sVEntry<int(void*, t4Vector*, t4Vector*, t4Matrix*)> tClipBoundBoxSlot;
// The grid mesh's draw slot 7: (instance matrix, material block, texture matrix).


static inline int IsLoaded_34B9B0(tInstanceRecord* m)
{
    cWorldCache* wc = cWorld_m_pTheWorld->m_pWorldCache;
    if (m->m_SMap.m_uiSectionID == 0xFF)
        return 1;
    int ok = wc->m_WorldView.mp_SectionState[m->m_SMap.m_uiSectionID].state == 6;
    return ok ? wc->m_HullPages[m->m_SMap.m_iHullID].m_State == 3 : 0;
}


/**
 * Draws every instance of a flag set with its cloth mesh and scrolled texture.
 *
 * Returns when flag rendering is off (cFlags::m_EnableRender). Pushes a copy of the default draw state; with
 * mOverSaturate (+0x3) set it forces the alpha field to 0xFF and blend mode 11, otherwise blend mode 5. For each
 * instance in mInstances (+0x94, count +0x5C) whose world-cache page is loaded and whose bounding box (+0x60..+0x74)
 * survives the cull (graphics-manager slot 93 against slot 43's view), it builds an identity texture matrix translated
 * by mScrollU/V (+0x88, +0x8C) and draws the grid mesh (+0x60, its vtable entry 7, with the instance matrix and its
 * +0x94) or, without a mesh, the instance itself (graphics-manager slot 96). Pops the draw state.
 *
 */
void cFlagSet::render()
{
    if (cFlags::m_EnableRender == 0) {
        return;
    }
    cPS2GraphicsMan* gm = cGraphicsMan_TheGraphicsMan;
    gm->m_pCurrentDrawState[1] = gm->m_pCurrentDrawState[0];
    *++gm->m_pCurrentDrawState = sDrawState::s_defaultDrawState;
    if (mFlagData.mOverSaturate != 0) {
        SetDrawStateAlpha(cGraphicsMan_TheGraphicsMan->m_pCurrentDrawState, 0xFF);
        SetDrawStateBlendMode(cGraphicsMan_TheGraphicsMan->m_pCurrentDrawState, 11);
    } else {
        SetDrawStateBlendMode(gm->m_pCurrentDrawState, 5);
    }
    float one = 1.0f;
    for (int i = 0; i < mCurrentNumInstances; i++) {
        tInstanceRecord* instRecord = mInstances[i];
        if (!IsLoaded_34B9B0(instRecord)) {
            continue;
        }
        {
#if RETAIL_VTABLES
            tClipBoundBoxSlot* vt = (tClipBoundBoxSlot*)VPTR_OF(cGraphicsMan, gm);
            void* thisp = vthis(gm, vt[93]);
            t4VectorXYZW boxMin(instRecord->m_fvMin.m[0], instRecord->m_fvMin.m[1], instRecord->m_fvMin.m[2], one);
            t4VectorXYZW boxMax(instRecord->m_fvMax.m[0], instRecord->m_fvMax.m[1], instRecord->m_fvMax.m[2], one);
            t4Vector* pb = &boxMax;
            t4Matrix viewMat = gm->GetNetMatrix();
            if (vt[93].fn(thisp, &boxMin, pb, &viewMat) == GM_CLIPCODE_OUTSIDE) {
#else
            t4VectorXYZW boxMin(instRecord->m_fvMin.m[0], instRecord->m_fvMin.m[1], instRecord->m_fvMin.m[2], one);
            t4VectorXYZW boxMax(instRecord->m_fvMax.m[0], instRecord->m_fvMax.m[1], instRecord->m_fvMax.m[2], one);
            t4Matrix viewMat = gm->GetNetMatrix();
            if (gm->ClipBoundBox(boxMin, boxMax, viewMat) == GM_CLIPCODE_OUTSIDE) {
#endif /* RETAIL_VTABLES */
                continue;
            }
        }
        {
            void* pos = &instRecord->m_fmTransform;
            t4Matrix mat;
            Mat4Copy(&mat, &t4mat_Identity);
            mat.row[3].x = mScrollU;
            mat.row[3].y = mScrollV;
            cGridMesh* gridMesh = mGridMesh;
            if (gridMesh != 0) {
                gridMesh->Render((const t4Matrix*)pos, instRecord->m_MaterialBlock, &mat);
            } else {
                gm->RenderModel(instRecord, 0, 0, 0);
            }
        }
    }
    gm->m_pCurrentDrawState--;
}
#endif

//100%
INCLUDE_ASM("object/flagnode", updateGrid__8cFlagSetP8t3Vector);
#ifdef SKIP_ASM
// Element i of v (x, y, z).
inline float& elem_BCA0(t3Vector& v, int i) { return (&v.x)[i]; }
inline const float& elem_BCA0(const t3Vector& v, int i) { return (&v.x)[i]; }

inline t3Vector& operator+=(t3Vector& a, const t3Vector& b)
{
    elem_BCA0(a, 0) += elem_BCA0(b, 0);
    elem_BCA0(a, 1) += elem_BCA0(b, 1);
    elem_BCA0(a, 2) += elem_BCA0(b, 2);
    return a;
}

/**
 * Computes the animated cloth vertices of a flag set into out.
 *
 * The wind blend is mMinWindFactor + wind factor * (1 - mMinWindFactor); wave phase i is mFlagTime[i] * -2pi and wave
 * amplitude i is mMagnitude[i] times the blend. Per column it accumulates two sine waves (frequencies +0x24, +0x28)
 * into a horizontal offset plus the low/high wind movement (+0x34, +0x40) weighted by the blend; the ratio along the
 * flag depends on which sides are held (mBaseSideHeld +0x0, mOppositeSideHeld +0x1: both, neither, or one, which
 * mirrors the columns). Per vertex it adds the column offset to the rest vertex (mVerts +0x74; the top row stays put
 * when mPerpSideHeld +0x2 is set) and two ripple waves (+0x2C, +0x30) when their amplitude exceeds 0.01. Sines and
 * cosines come from the 512-entry table cSinCosTable_gSinCosTable. Grid size: mFlagVertsHorizontal/Vertical (+0x64, +0x68).
 *
 * Likely bug: vertexIndex only advances in the moving branch, so when the top row is held its rest vertices are copied
 * but the index does not move past them, and the next row overwrites them.
 *
 * @param vself  the flag set
 * @param vout  output vertex array (cols * rows t3Vectors)
 */
// cFlagSet::updateGrid(t3Vector* verts) (SSX On Tour symbols). Animates the flag mesh: waves along the columns, then per-vertex ripples, into out[cols * rows].
void cFlagSet::updateGrid(t3Vector* vout)
{
    t3Vector* out = (t3Vector*)vout;
    int bothHeld = mFlagData.mBaseSideHeld != 0 && mFlagData.mOppositeSideHeld != 0;
    int neitherHeld = mFlagData.mBaseSideHeld == 0 && mFlagData.mOppositeSideHeld == 0;
    float windRatio = mFlagData.mMinWindFactor
        + cObjectInterface_getFlagManager_view()->mCurrentWindFactor * (1.0f - mFlagData.mMinWindFactor);
    float aTime[4];
    float mag[4];
    int i;
    for (i = 0; i < 4; i++) {
        aTime[i] = mFlagTime[i] * -6.2831855f;
        mag[i] = mFlagData.mMagnitude[i] * windRatio;
    }
    t3Vector horizontalOffset[10];
    float fi = 0.0f;
    float accX = 0.0f;
    float accY = 0.0f;
    for (i = 0; i < mFlagVertsHorizontal; i++) {
        float iRatioMultiplier = fi / mfFlagVertsHorizontalMinusOne;
        float iRatio = iRatioMultiplier;
        int idx = i;
        if (neitherHeld) {
            iRatioMultiplier = 1.0f;
        } else if (bothHeld) {
            if (iRatioMultiplier > 0.5f) {
                iRatioMultiplier = 1.0f - iRatioMultiplier;
            }
        } else if (mFlagData.mOppositeSideHeld == true) {
            idx = mFlagVertsHorizontal - i - 1;
        }
        float colAngle = iRatio * 6.2831855f;
        int n = (int)((aTime[0] + colAngle * mFlagData.mFrequency[0]) * 81.48733f) & 0x1FF;
        float waveSin = cSinCosTable_gSinCosTable[n];
        float waveCos = cSinCosTable_gSinCosTable[n + 0x80];
        if (!bothHeld) {
            accX += mag[0] * iRatioMultiplier * waveCos;
        }
        horizontalOffset[idx] = t3Vector(mag[0] * iRatioMultiplier * waveSin, accX, 0.0f);
        n = (int)((aTime[1] + colAngle * mFlagData.mFrequency[1]) * 81.48733f) & 0x1FF;
        waveSin = cSinCosTable_gSinCosTable[n];
        waveCos = cSinCosTable_gSinCosTable[n + 0x80];
        if (!bothHeld) {
            accY += mag[1] * iRatioMultiplier * waveCos;
        }
        horizontalOffset[idx] += t3Vector(mag[1] * iRatioMultiplier * waveSin, accY, 0.0f);
        t3Vector highWindMovement(mFlagData.mHighWindMovement[0] * iRatioMultiplier * windRatio,
                                  mFlagData.mHighWindMovement[1] * iRatioMultiplier * windRatio,
                                  mFlagData.mHighWindMovement[2] * iRatioMultiplier * windRatio);
        t3Vector lowWindMovement(mFlagData.mLowWindMovement[0] * iRatioMultiplier * (1.0f - windRatio),
                                 mFlagData.mLowWindMovement[1] * iRatioMultiplier * (1.0f - windRatio),
                                 mFlagData.mLowWindMovement[2] * iRatioMultiplier * (1.0f - windRatio));
        horizontalOffset[idx] += highWindMovement + lowWindMovement;
        fi += 1.0f;
    }
    int vertexIndex = 0;
    float fj = 0.0f;
    int j;
    for (j = 0; j < mFlagVertsVertical; j++) {
        float fi = 0.0f;
        int i;
        for (i = 0; i < mFlagVertsHorizontal; i++, fi += 1.0f) {
            float iRatioMultiplier = fi / mfFlagVertsHorizontalMinusOne;
            float jRatio = fj / mfFlagVertsVerticalMinusOne;
            float iRatio = iRatioMultiplier;
            if (bothHeld) {
                if (iRatioMultiplier > 0.5f) {
                    iRatioMultiplier = 1.0f - iRatioMultiplier;
                }
            } else if (mFlagData.mOppositeSideHeld == true) {
                iRatioMultiplier = 1.0f - iRatioMultiplier;
                iRatio = iRatioMultiplier;
            } else if (neitherHeld) {
                iRatioMultiplier = 1.0f;
            }
            if (mFlagData.mPerpSideHeld && jRatio == 0.0f) {
                out[vertexIndex] = ((t3Vector*)mVerts)[vertexIndex];
            } else {
                out[vertexIndex] = ((t3Vector*)mVerts)[vertexIndex] + horizontalOffset[i];
                if (iRatio > 0.0f && mag[2] > 0.01f) {
                    float tRatio = (iRatio + jRatio) * 0.5f;
                    float tRatioMultiplier = (iRatioMultiplier + jRatio) * 0.5f;
                    int n = (int)((aTime[2] + tRatio * (mFlagData.mFrequency[2] * 6.2831855f))
                                  * 81.48733f) & 0x1FF;
                    float waveSin = cSinCosTable_gSinCosTable[n];
                    float waveCos = cSinCosTable_gSinCosTable[n + 0x80];
                    out[vertexIndex] += t3Vector(mag[2] * iRatioMultiplier * waveSin,
                            mag[2] * tRatioMultiplier * waveCos, mag[2] * jRatio * waveSin);
                }
                if (iRatio > 0.0f && mag[3] > 0.01f) {
                    float tRatio = (iRatio + jRatio) * 0.5f;
                    float tRatioMultiplier = (iRatioMultiplier + jRatio) * 0.5f;
                    int n = (int)((aTime[3] + tRatio * (mFlagData.mFrequency[3] * 6.2831855f))
                                  * 81.48733f) & 0x1FF;
                    float waveSin = cSinCosTable_gSinCosTable[n];
                    float waveCos = cSinCosTable_gSinCosTable[n + 0x80];
                    out[vertexIndex] += t3Vector(mag[3] * iRatioMultiplier * waveSin,
                            mag[3] * tRatioMultiplier * waveCos, mag[3] * (1.0f - jRatio) * waveSin);
                }
                vertexIndex++;
            }
        }
        fj += 1.0f;
    }
}
#endif

//100%
INCLUDE_ASM("object/flagnode", writeToReplayFrame__8cFlagSetP14cBxReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes a flag set to a replay frame.
 *
 * Writes the first 0x60 bytes of the tFlagSetState base (flag data, model id, instance count) through the stream's
 * write slot (vtable entry 1), then each instance in mInstances (+0x94, count +0x5C) through the instance-write slot
 * (vtable entry 5). The copy starts at the base, not at the object: the host puts cFlagSet's vptr first, so a copy
 * from `this` would miss mCurrentNumInstances and the read would loop over the live count.
 *
 * @param stream  replay stream to write to
 */
void cFlagSet::writeToReplayFrame(cBxReplayFrame* stream)
{
    int i;
    cFlagSet* self = this;
    stream->write((const char*)static_cast<tFlagSetState*>(self), 0x60);
    for (i = 0; i < self->mCurrentNumInstances; i++) {
        stream->writeReplayInstance(self->mInstances[i]);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("object/flagnode", readFromReplayFrame__8cFlagSetP14cBxReplayFrame);
#ifdef SKIP_ASM
/**
 * Reads a flag set back from a replay frame.
 *
 * Reads the 0x60 bytes of the tFlagSetState base back through the stream's read slot (vtable entry 2), then each
 * instance pointer through vtable entry 3 into mInstances (+0x94), and rebuilds the cloth mesh from the first instance
 * (cFlagSet::CreateMesh) when the set is not empty.
 *
 * @param stream  replay stream to read from
 */
void cFlagSet::readFromReplayFrame(cBxReplayFrame* stream)
{
    int i;
    cFlagSet* self = this;
    stream->read((char*)static_cast<tFlagSetState*>(self), 0x60);
    for (i = 0; i < self->mCurrentNumInstances; i++) {
        self->mInstances[i] = stream->readReplayInstance();
    }
    if (self->mCurrentNumInstances > 0) {
        self->CreateMesh(self->mInstances[0]);
    }
}
#endif

//100%
INCLUDE_ASM("object/flagnode", __12cFlagManageri);
#ifdef SKIP_ASM
/**
 * Constructs the flag manager object node with 15 empty flag sets (the member array mFlagSets) and its wind at base
 * 0.5, delta 0.25.
 *
 * @param bucket  the bucket the node belongs to
 */
cFlagManager::cFlagManager(int bucket) : cObjNode(bucket)
{
    mWindBase = 0.5f;
    mWindDelta = 0.25f;
    mWindTime = 0.0f;
    mCurrentWindFactor = 0.0f;
}
#endif

//100%
INCLUDE_ASM("object/flagnode", _$_12cFlagManager);
#ifdef SKIP_ASM
/**
 * Destroys the flag manager: the member array mFlagSets destroys its 15 flag sets, last to first, through each set's
 * virtual destructor (flags 0); the cObjNode part does the rest and frees it when asked.
 */
cFlagManager::~cFlagManager()
{
}
#endif

//100%
INCLUDE_ASM("object/flagnode", AddFlag__12cFlagManagerP15tInstanceRecordP10tFlagState);
#ifdef SKIP_ASM
/**
 * Adds a flag instance to the flag manager, grouping it with flags of the same kind.
 *
 * First looks for a set in use (+0x5C) among the 15 sets at +0x20 (0x188 bytes each) whose cFlagSet::SameKind says it
 * matches, and adds the flag there (cFlagSet::AddFlag); otherwise adds it to the first unused set. Quirk: when all 15 sets
 * are in use and none matches, the flag is silently dropped.
 *
 * @param node  instance record of the flag
 * @param desc  converted flag data (tFlagState, 0x58 bytes)
 */
void cFlagManager::AddFlag(tInstanceRecord* node, tFlagState* desc)
{
    int i;
    cFlagSet* existing;
    for (i = 0, existing = ((&mFlagSets[0])); i < 15; i++, existing++) {
        if (existing->mCurrentNumInstances != 0 && existing->SameKind(desc, node)) {
            existing->AddFlag(desc, node);
            return;
        }
    }
    cFlagSet* freeElem = ((&mFlagSets[0]));
    for (int j = 0; j < 15; j++, freeElem++) {
        if (freeElem->mCurrentNumInstances == 0) {
            freeElem->AddFlag(desc, node);
            return;
        }
    }
}
#endif

//100%
INCLUDE_ASM("object/flagnode", RemoveFlag__12cFlagManagerP15tInstanceRecord);
#ifdef SKIP_ASM
/**
 * Removes a flag instance from whichever flag-manager set holds it.
 *
 * Walks the 15 sets at +0x20 and stops at the first set in use whose cFlagSet::RemoveFlag removes the instance.
 *
 * @param instRecord  instance record of the flag
 */
void cFlagManager::RemoveFlag(tInstanceRecord* instRecord)
{
    int i;
    cFlagSet* elem = ((&mFlagSets[0]));
    for (i = 0; i < 15; i++, elem++) {
        if (elem->mCurrentNumInstances != 0 && elem->RemoveFlag(instRecord) != 0) {
            return;
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("object/flagnode", update__12cFlagManager);
#ifdef SKIP_ASM
// Uniform float in [0, 1) built from the random mantissa bits.
static inline float randf_34C668()
{
    union {
        int i;
        float f;
    } u;
    u.i = (BXrand() & 0x7FFFFF) | 0x3F800000;
    return u.f - 1.0f;
}

/**
 * Varies the wind once a second by a random step and updates every active flag set.
 *
 * The step's range is 0.15, 0.3 or 0.45 by a per-location level read from the new-race BE (cObjectInterface_getPeakNumber,
 * probably the location's wind); the wind is kept within 0..1 and interpolated over the second.
 */
void cFlagManager::update()
{
    float amp = 0.15f;
    switch (cObjectInterface_getPeakNumber()) {
    case 1:
        break;
    case 2:
        amp = 0.3f;
        break;
    case 3:
        amp = 0.45f;
        break;
    }
    float one = 1.0f;
    mWindTime += one / (float)cAppMan_TheAppMan->TimerHz;
    if (one <= mWindTime) {
        mWindTime -= one;
        mWindBase += mWindDelta;
        float lo = -amp;
        mWindDelta = lo + (amp - lo) * randf_34C668();
        if (mWindBase + mWindDelta < 0.0f) {
            mWindDelta = -mWindBase;
        }
        if (one < mWindBase + mWindDelta) {
            mWindDelta = one - mWindBase;
        }
    }
    mCurrentWindFactor = mWindBase + mWindDelta * mWindTime;
    int i;
    for (i = 0; i < 15; i++) {
        cFlagSet* entry = &((&mFlagSets[0]))[i];
        if (entry->mCurrentNumInstances != 0) {
            entry->update();
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("object/flagnode", render__12cFlagManager);
#ifdef SKIP_ASM
/**
 * Renders every active flag set held by the flag manager.
 *
 * Walks the 15 flag sets (mFlagSets) and calls cFlagSet::render() on each that holds instances (mCurrentNumInstances).
 */
void cFlagManager::render()
{
    int i;
    for (i = 0; i < 15; i++) {
        cFlagSet* entry = &mFlagSets[i];
        if (entry->mCurrentNumInstances != 0) {
            entry->render();
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("object/flagnode", writeToReplayFrame__12cFlagManagerP14cBxReplayFrame);
#ifdef SKIP_ASM
/**
 * Saves the flag manager's flags into a replay frame.
 *
 * Calls cFlagSet::writeToReplayFrame on each of its 15 flag records with @p stream; cFlagManager::readFromReplayFrame() reads them
 * back.
 *
 * @param stream  the replay frame
 */
void cFlagManager::writeToReplayFrame(cBxReplayFrame* stream)
{
    int i;
    for (i = 0; i < 15; i++) {
        (((&mFlagSets[0]))[i]).writeToReplayFrame(stream);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("object/flagnode", readFromReplayFrame__12cFlagManagerP14cBxReplayFrame);
#ifdef SKIP_ASM
/**
 * Restores the flag manager's flags from a replay frame.
 *
 * Calls cFlagSet::readFromReplayFrame on each of its 15 flag records with @p stream, the inverse of cFlagManager::writeToReplayFrame().
 *
 * @param stream  the replay frame
 */
void cFlagManager::readFromReplayFrame(cBxReplayFrame* stream)
{
    int i;
    for (i = 0; i < 15; i++) {
        (((&mFlagSets[0]))[i]).readFromReplayFrame(stream);
    }
}
#endif
