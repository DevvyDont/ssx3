#include "common.h"
#include "ai/rider.h"
#include "world/instancerecord.h"
#include "object/animframe.h"
#include "bx/appman.h"
#include "object/animdeltanode.h"
#include "object/railmannode.h"
#include "object/animcombonode.h"
#include "object/splinemodifier.h"
#include "object/physicsmodifier.h"
#include "replay/bxreplayframe.h"
#include "render/particle.h"

//100%
INCLUDE_ASM("object/animdeltanode", __14cAnimDeltaNodeiP15tInstanceRecordPC18tMakeAnimDeltaData);
#ifdef SKIP_ASM
/**
 * Constructs an anim delta node (node type ATYPE_ANIMDELTA): an animated object that plays while a delta budget lasts.
 *
 * Builds the cAnimObjectNode base from the make-data (tMakeAnimDeltaData has tMakeAnimObjectData's layout), then
 * zeroes Delta and clears AnimActive.
 *
 * @param bucket  update bucket
 * @param instRecord  instance record
 * @param animData  anim delta make-data
 */
cAnimDeltaNode::cAnimDeltaNode(int bucket, tInstanceRecord* instRecord, const tMakeAnimDeltaData* animData)
    : cAnimObjectNode(bucket, ATYPE_ANIMDELTA, instRecord, (const tMakeAnimObjectData*)animData)
{
    Delta = 0.0f;
    AnimActive = false;
}
#endif

//100%
INCLUDE_ASM("object/animdeltanode", __14cAnimDeltaNodeiP14cBxReplayFrame);
#ifdef SKIP_ASM
/**
 * Rebuilds an animation delta node from a replay frame: the cAnimObjectNode part, then its 4-byte Delta (On Tour
 * +0x68, here +0x6C).
 *
 * @param bucket  bucket index, passed on to the cAnimObjectNode constructor
 * @param stream  replay frame to read from (On Tour cBxReplayFrame*)
 */
cAnimDeltaNode::cAnimDeltaNode(int bucket, cBxReplayFrame* stream) : cAnimObjectNode(bucket, stream)
{
    stream->read((char*)&Delta, sizeof(Delta));
}
#endif

//100%
INCLUDE_ASM("object/animdeltanode", updateNode__14cAnimDeltaNode);
#ifdef SKIP_ASM
/**
 * Updates an anim delta node: the animation runs while Delta is positive and Delta drains by the speed.
 *
 * Resets the frame-event times (+0x24, +0x28). Unless the node is complete (+0x8): with Delta (+0x6C) above 0 and the
 * delay (+0xC) at 0, Delta drops by |speed| (+0x10) down to 0; the base update (cAnimObjectNode::updateNode) runs and +0x4 records
 * whether Delta is still positive. With Delta at 0 the delay counts down. RootTransformDirty (+0x42) is set unless the
 * animated branch returned early.
 *
 * Quirk: the branch that expires the node (vtable entry 34) re-tests +0x8, which is already known to be 0, so it never
 * runs.
 *
 * @return false only from that dead expire branch, else true
 */
bool cAnimDeltaNode::updateNode()
{
    FrameStart = 1.0e10f;
    FrameEnd = 1.0e10f;
    if (!AnimComplete) {
        float curDelta = Delta;
        int countdown = Delay;
        if (curDelta > 0.0f) {
            if (countdown >= 0) {
                if (countdown == 0 && curDelta > 0.0f) {
                    float newDelta = curDelta - __builtin_fabsf(AnimSpeed);
                    Delta = newDelta;
                    if (newDelta < 0.0f) {
                        Delta = 0.0f;
                    }
                }
                cAnimObjectNode::updateNode();
                if (Delta > 0.0f) {
                    AnimActive = true;
                } else {
                    AnimActive = false;
                }
                return true;
            }
        } else {
            if (countdown > 0) {
                Delay = countdown - 1;
            }
            if (AnimComplete) {
                expire(true);
                return false;
            }
        }
        Flags |= 1;
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("object/animdeltanode", signal__14cAnimDeltaNodeif);
#ifdef SKIP_ASM
/**
 * Handles a signal on an anim delta node: kAnimDeltaSignal_AddDelta adds arg / 30 to Delta (+0x6C); others go to
 * cAnimObjectNode::signal.
 *
 * @param id  signal id
 * @param signalArg  signal argument
 */
void cAnimDeltaNode::signal(int id, float signalArg)
{
    if (id == kAnimDeltaSignal_AddDelta) {
        Delta += signalArg * (1.0f / 30.0f);
    } else {
        cAnimObjectNode::signal(id, signalArg);
    }
}
#endif

//100%
INCLUDE_ASM("object/animdeltanode", writeToReplayFrame__14cAnimDeltaNodeP14cBxReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes an anim delta node to a replay frame: the animated-object part (cAnimObjectNode::writeToReplayFrame), then Delta (+0x6C).
 *
 * @param stream  replay stream to write to
 */
void cAnimDeltaNode::writeToReplayFrame(cBxReplayFrame* stream)
{
    cAnimObjectNode::writeToReplayFrame(stream);
    stream->write((const char*)&Delta, sizeof(Delta));
}
#endif
