#include "vtable.h"
#include "common.h"
#include "vu0.h"
#include "world/worldrecords.h"
#include "ai/rider.h"
#include "world/instancerecord.h"
#include "object/animframe.h"
#include "bx/appman.h"
#include "bx/math3d.h"
#include "object/animdeltanode.h"
#include "object/railmannode.h"
#include "object/animcombonode.h"
#include "object/animnode.h"
#include "object/splinemodifier.h"
#include "object/physicsmodifier.h"
#include "replay/bxreplayframe.h"
#include "render/particle.h"
#include "bx/mathconst.h"
#include "bx/memnew.h"
#include "bx/memory.h"

#ifdef SKIP_ASM
void* operator new[](unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");
#endif

//100%
INCLUDE_ASM("object/animcombonode", cAnimComboNode_cAnimComboNode1);
#ifdef SKIP_ASM
// PORT: operator_new__FUi really takes (size, tag, flags, d); bound by asm label
void* operator_new_tag(unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");
// PORT: same symbol as the unit's cAnimObjectNode::cAnimObjectNode(void*, int, int, int, int); pointer-typed view.
extern "C" void cAnimObjectNode_cAnimObjectNode1_8C80(void* self, int a, int type, void* b, const void* c) __asm__("__15cAnimObjectNodei12tObjNodeTypeP15tInstanceRecordPC19tMakeAnimObjectBase");
extern char cAnimComboNode_vtbl[];
extern char str_ComboXform[];

inline void* operator new[](unsigned int, void* p) { return p; }

struct sMPElem8C80 {
    char pad_0x0[0x40];
    sMPElem8C80() {}
};

// One-member union view of a float field (see the FAKEMATCH note on cAnimComboNode_cAnimComboNode1).
union uFloat8C80 { float v; };




/**
 * Constructs an anim combo node: an animated object that can switch to a second time range on a signal.
 *
 * Builds the cAnimObjectNode part at +0x18 (cAnimObjectNode::cAnimObjectNode, node type 3) and installs cAnimComboNode_vtbl. From adata: the second
 * range's start (+0x8) = FromTime2, or ToTime when FromTime2 is negative, in seconds/30; its end (+0xC) = ToTime2 / 30,
 * or the animation length when negative; step (+0x0) = Speed2 / 30 / frame rate; Stop flags (+0x16 Stop != 0, +0x17
 * Stop < 0). Allocates the "ComboXform" matrices (+0x84, one per animated mesh) and clears the active/stopped bytes and
 * the current time.
 *
 * @param bucket  update bucket
 * @param pInstance  instance record
 * @param adata  anim combo make-data (tMakeAnimComboData)
 * @return self
 */
// FAKEMATCH: the fC (life) store goes through a one-member union view (uFloat8C80), which makes it MEM_IN_STRUCT so sched1
// no longer keeps the TheAppMan (cAppMan_TheAppMan) load after it; plain form 91.43%. Byte-identical and behaves like the plain form;
// landed marked under the 2026-11-14 ruling (portable, behaviour-preserving steering only); replace it when an honest
// spelling matches.
// cAnimComboNode::cAnimComboNode(int bucket, tInstanceRecord* pInstance, const tMakeAnimComboData* adata)
// (SSX On Tour symbols; frame counts are scaled by 1/30, and f0 is then divided by the cAppMan tick rate like ticks2secs).
#if RETAIL_VTABLES
extern "C" void* cAnimComboNode_cAnimComboNode1(cAnimComboNode* self, int bucket, tInstanceRecord* pInstance, const tMakeAnimComboData* adata)
{
    cAnimObjectNode_cAnimObjectNode1_8C80((char*)&self->AnimType, bucket, 3, pInstance, adata);
    VPTR_AT(self, ANIMCOMBONODE_VPTR) = (void**)cAnimComboNode_vtbl;
    float* rate = &self->FromTime2;
    tModelRecord* pModel = (tModelRecord*)pInstance->m_Model;
    *rate = (adata->FromTime2 < 0.0f ? adata->ToTime : adata->FromTime2) * 0.03333333507180214f;
    uFloat8C80* life = (uFloat8C80*)&self->ToTime2;
    life->v = adata->ToTime2 < 0.0f ? pModel->m_fAnimTime : adata->ToTime2 * 0.03333333507180214f;
    int fps = cAppMan_TheAppMan->TimerHz;
    self->AnimSpeed2 = adata->Speed2 * 0.03333333507180214f / (float)fps;
    self->Stop = adata->Stop != 0;
    self->StopInPlace = adata->Stop < 0;
    int n = self->NumAnimMeshes;
    sMPElem8C80** slot = (sMPElem8C80**)&self->ComboXform;
    *slot = new (operator_new_tag(n << 6, str_ComboXform, 0x20000000, 0)) sMPElem8C80[n];
    self->AnimActive2 = 0;
    self->AnimComplete2 = 0;
    *(int*)&self->CurrTime2 = 0;
    return (self);
}
#else
/**
 * Constructs an anim combo node: an animated object (node type ATYPE_ANIMCOMBO) that can switch to a second time range
 * on a signal.
 *
 * From adata: FromTime2 = FromTime2 (ToTime when negative) / 30, ToTime2 = ToTime2 / 30 (the model's animation length
 * when negative), AnimSpeed2 = Speed2 / 30 / the frame rate, Stop = (Stop != 0), StopInPlace = (Stop < 0). Allocates
 * the "ComboXform" matrices (one per animated mesh) and clears the second range's active and complete flags and time.
 *
 * @param bucket  update bucket
 * @param pInstance  instance record
 * @param adata  anim combo make-data
 */
cAnimComboNode::cAnimComboNode(int bucket, tInstanceRecord* pInstance, const tMakeAnimComboData* adata)
    : cAnimObjectNode(bucket, ATYPE_ANIMCOMBO, pInstance, adata)
{
    const float kFrameTime = 1.0f / 30.0f;   // the make-data's times are in frames
    tModelRecord* pModel = pInstance->m_Model;
    FromTime2 = (adata->FromTime2 < 0.0f ? adata->ToTime : adata->FromTime2) * kFrameTime;
    ToTime2 = adata->ToTime2 < 0.0f ? pModel->m_fAnimTime : adata->ToTime2 * kFrameTime;
    AnimSpeed2 = adata->Speed2 * kFrameTime / (float)cAppMan_TheAppMan->TimerHz;
    Stop = adata->Stop != 0;
    StopInPlace = adata->Stop < 0;
    ComboXform = new (str_ComboXform, 0x20000000, 0) t4Matrix[NumAnimMeshes];
    AnimActive2 = 0;
    AnimComplete2 = 0;
    CurrTime2 = 0.0f;
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("object/animcombonode", __14cAnimComboNodeiP14cBxReplayFrame);
#ifdef SKIP_ASM
// Element type with an empty constructor; the array new leaves only its loop counters.
struct sParticle_8DB0 {
    char data[0x40];
    sParticle_8DB0() {}
};

/**
 * Rebuilds an animation combo node from a replay frame: its embedded animated-object node, combo state and
 * combo matrices.
 *
 * Runs the cAnimObjectNode replay constructor (on +0x18) and reads the 0x18-byte cAnimComboNodeState. ComboXform gets
 * one 0x40-byte matrix per animated mesh ("ComboXform"), filled by setComboXform.
 *
 * @param bucket  bucket index, passed on to the cAnimObjectNode constructor
 * @param stream  replay frame to read from (On Tour cBxReplayFrame*)
 */
cAnimComboNode::cAnimComboNode(int bucket, cBxReplayFrame* stream) : cAnimObjectNode(bucket, stream)
{
    sParticle_8DB0** pp = (sParticle_8DB0**)(&ComboXform);
    stream->read((char*)static_cast<cAnimComboNodeState*>(this), sizeof(cAnimComboNodeState));
    *pp = new ("ComboXform", 0x20000000, 0) sParticle_8DB0[NumAnimMeshes];
    setComboXform();
}
#endif

//100%
INCLUDE_ASM("object/animcombonode", _$_14cAnimComboNode);
#ifdef SKIP_ASM
/**
 * Destroys an anim combo node: frees ComboXform; the cAnimObjectNode part does the rest, and the node frees itself
 * when asked.
 */
cAnimComboNode::~cAnimComboNode()
{
    void* buf = ComboXform;
    if (buf != 0) {
        cMemMan_free(buf);
    }
}
#endif

//100%
INCLUDE_ASM("object/animcombonode", updateNode__14cAnimComboNode);
#ifdef SKIP_ASM
/**
 * Updates an anim combo node for one frame.
 *
 * Resets the frame-event times (+0x3C, +0x40) to 1e10. When stopped (+0x15) it returns true at once. When the second
 * range is not active (+0x14) it runs the normal animated-object update (cAnimObjectNode::updateNode). When active it
 * counts down the start delay (+0x24); once that is 0 it advances the time (+0x4) by the step, sets the frame events to
 * the current frame, and on reaching the end (+0xC) clamps there, ends the range and marks the node stopped if Stop is
 * set; it returns 0 when the frame-update script (cAnimNode::frameUpdate) says so. Otherwise sets RootTransformDirty
 * (+0x5A) and returns true.
 *
 * @return false when the frame-update script asks to stop updating, else true
 */
bool cAnimComboNode::updateNode()
{
    FrameStart = 1.0e10f;
    FrameEnd = 1.0e10f;
    if (AnimComplete2 == 0) {
        if (AnimActive2 != 0) {
            int countdown = Delay;
            if (countdown >= 0) {
                if (countdown > 0) {
                    Delay = countdown - 1;
                } else {
                    float pos = CurrTime2 + AnimSpeed2;
                    float max = ToTime2;
                    float frameTime = CurrTime;
                    FrameStart = frameTime;
                    FrameEnd = frameTime;
                    CurrTime2 = pos;
                    if (max <= pos) {
                        CurrTime2 = max;
                        if (Stop != 0) {
                            AnimComplete2 = 1;
                        }
                        AnimActive2 = 0;
                    }
                    if (!frameUpdate()) {
                        return false;
                    }
                }
            }
        } else {
            cAnimObjectNode::updateNode();
            return true;
        }
        Flags |= 1;
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("object/animcombonode", updateIntersectInfo__14cAnimComboNodeR14tIntersectInfo);
#ifdef SKIP_ASM
/**
 * Fills an intersection with a combo node: the plain cMoveNode result with no velocity.
 *
 * Calls cMoveNode::updateIntersectInfo() on the cMoveNode part (+0x48), then sets the info's velocity (+0x20) and
 * angular velocity (+0x30) to t4vect_Zero: unlike cAnimNode's version, the animation's motion is not passed on.
 *
 * @param out  the intersection info (On Tour tIntersectInfo& intInfo)
 */
void cAnimComboNode::updateIntersectInfo(tIntersectInfo& out)
{
    cMoveNode::updateIntersectInfo(out);
    out.Ivel = t4vect_Zero;
    out.Iangvel = t4vect_Zero;
}
#endif

//100%
INCLUDE_ASM("object/animcombonode", signal__14cAnimComboNodeif);
#ifdef SKIP_ASM
/**
 * Handles a signal on an anim combo node: kAnimComboSignal_Start2 starts the second time range.
 *
 * For kAnimComboSignal_Start2, when neither active nor stopped (AnimActive2, AnimComplete2), it copies CacheTime to
 * ComboTime, snapshots the current mesh matrices (setComboXform), marks the range active and sets the time to its
 * start (FromTime2). Any other signal goes to the animated-object handler, cAnimObjectNode::signal.
 *
 * @param msg  signal id
 * @param value  the signal's argument, passed on with any other signal
 */
void cAnimComboNode::signal(int msg, float value)
{
    if (msg == kAnimComboSignal_Start2) {
        if (*(unsigned short*)&AnimActive2 == 0) {
            ComboTime = CacheTime;
            setComboXform();
            AnimActive2 = 1;
            CurrTime2 = FromTime2;
        }
    } else {
        cAnimObjectNode::signal(msg, value);
    }
}
#endif

//100%
INCLUDE_ASM("object/animcombonode", setComboXform__14cAnimComboNode);
#ifdef SKIP_ASM
/**
 * Copies the current matrices of the instance's animated meshes into the ComboXform buffer (+0x84).
 *
 * Does nothing when the node has no animated meshes. For each model part with anim info it copies the next frame's
 * matrix in order.
 *
 * @param vself  the anim combo node
 */
// Gathers the world matrices of the model's active parts into the matrix buffer at 0x84.
void cAnimComboNode::setComboXform()
{
    cAnimComboNode* self = this;
    if (self->NumAnimMeshes <= 0) {
        return;
    }
    tModelRecord* model = ((self->Instance)->m_Model);
    int n = 0;
    tMeshHeirarchyRecord* part = model->m_MeshHeirarchy;
    for (int i = 0; i < model->m_iNumMeshes; i++, part++) {
        if (part->m_MeshAnim != 0) {
            cAnimNode* animNode = this; // the cAnimNode part (+0x34)
            Mat4CopyVolatile(&(self->ComboXform)[n], &animNode->AnimFrames[n].FrameMatrix);
            n++;
        }
    }
}
#endif

//100%
INCLUDE_ASM("object/animcombonode", loseFocus__14cAnimComboNode);
#ifdef SKIP_ASM
/**
 * Passes loseFocus to the anim-combo node's embedded instance node unless the combo has finished.
 *
 * Calls cInstanceNode::loseFocus() on the node at offset 0x48 only while byte 0x15 is 0; the update sets that
 * byte when the animation reaches its end with byte 0x16 set.
 */
void cAnimComboNode::loseFocus()
{
    if (AnimComplete2 == 0) {
        cInstanceNode::loseFocus();
    }
}
#endif

//100%
INCLUDE_ASM("object/animcombonode", writeToReplayFrame__14cAnimComboNodeP14cBxReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes an anim combo node to a replay frame: the animated-object part (cAnimObjectNode::writeToReplayFrame on +0x18), then its 0x18-byte
 * combo block.
 *
 * @param obj  replay stream to write to
 */
void cAnimComboNode::writeToReplayFrame(cBxReplayFrame* obj)
{
    cAnimObjectNode::writeToReplayFrame(obj);
    obj->write((const char*)static_cast<cAnimComboNodeState*>(this), sizeof(cAnimComboNodeState));
}
#endif

//100%
INCLUDE_ASM("object/animcombonode", cacheFrame__14cAnimComboNode);
#ifdef SKIP_ASM
/**
 * Caches a combo node's animation frame and applies its combo transforms to every animated mesh.
 *
 * Runs cAnimNode::cacheFrame on the cAnimNode part (+0x34) first. If there are frames (+0x7C) and the node is in combo mode
 * (+0x14 set, or both +0x17 and +0x15 set), each mesh of the instance's model (+0x60, model +0x80) that has an
 * animation (part info +0x1C) gets its frame transformed by the next ComboXform matrix (+0x84) with cMeshAnimFrame::transform.
 */
void cAnimComboNode::cacheFrame()
{
    cAnimNode::cacheFrame();
    if ((AnimFrames) == 0) {
        return;
    }
    if (AnimActive2 == 0) {
        if (StopInPlace == 0) {
            return;
        }
        if (AnimComplete2 == 0) {
            return;
        }
    }
    tModelRecord* model = (Instance->m_Model);
    int n = 0;
    tMeshHeirarchyRecord* meshPart = model->m_MeshHeirarchy;
    for (int i = 0; i < model->m_iNumMeshes; i++, meshPart++) {
        if (meshPart->m_MeshAnim->m_NumChannels != 0) {
            AnimFrames[n].transform(ComboXform[n]);
            n++;
        }
    }
}
#endif
