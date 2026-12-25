#include "common.h"
#include "world/instancerecord.h"
#include "object/animframe.h"
#include "ai/rider.h"
#include "bx/appman.h"
#include "object/conveyornode.h"
#include "object/counternode.h"
#include "object/debouncenode.h"
#include "render/ps2graphicsman.h"
#include "replay/bxreplayframe.h"
#include "object/instancenode.h"
#include "object/effectmodifier.h"

//100%
INCLUDE_ASM("object/counternode", __12cCounterNodeiP15tInstanceRecordP16tMakeCounterData);
#ifdef SKIP_ASM
/**
 * Constructs a counter node (node type 7) for a placed instance.
 *
 * Runs the record constructor cInstanceNode::cInstanceNode, installs cCounterNode_vtbl, sets the count (+0x1C) to the short StartCount
 * at counterData +0x4 and the counted value (+0x20) to 0.
 *
 * @param bucket  update bucket the node joins
 * @param inst  instance record the node belongs to
 * @param counterData  counter make-data (StartCount at +0x4)
 */
cCounterNode::cCounterNode(int bucket, tInstanceRecord* inst, tMakeCounterData* counterData)
    : cInstanceNode(bucket, ATYPE_COUNTER, inst)
{
    Count = (short)counterData->StartCount;
    Counted = 0;
}
#endif

//100%
INCLUDE_ASM("object/counternode", __12cCounterNodeiP14cBxReplayFrame);
#ifdef SKIP_ASM
/**
 * Constructs a counter node from a replay frame.
 *
 * Runs the cInstanceNode replay constructor, then reads 8 bytes at +0x1C (the count and the received-level
 * bits) through the frame's read method (slot 2).
 *
 * @param bucket  update bucket
 * @param stream  the replay frame to read (On Tour cBxReplayFrame*)
 */
cCounterNode::cCounterNode(int bucket, cBxReplayFrame* stream) : cInstanceNode(bucket, stream)
{
    stream->read((char*)&Count, 0x8);
}
#endif

//100%
INCLUDE_ASM("object/counternode", update__12cCounterNode);
#ifdef SKIP_ASM
/**
 * Expires the counter node once its count has reached zero.
 *
 * When the count (offset 0x1C, decremented by cCounterNode::signal) is 0, sets it to -1 so this happens once, and
 * calls the node's expire virtual (slot 34, cInstanceNode::expire) with 1.
 */
void cCounterNode::update()
{
    if (Count == 0) {
        Count = -1;
        expire(true);
    }
}
#endif

//100%
INCLUDE_ASM("object/counternode", signal__12cCounterNodeif);
#ifdef SKIP_ASM
/**
 * Counts a signal towards a counter node's target; each counted signal decrements the count (+0x1C) while
 * positive.
 *
 * Levels 1-10 map to bits 0-9 of the received mask (+0x20). kCounterSignal_Level counts each level once, in any order;
 * kCounterSignal_LevelInOrder counts each level once and only in sequence (level 1 first, then a level whose
 * predecessor was received); kCounterSignal_Count always counts. Other signals do nothing.
 *
 * @param msg    signal number (On Tour signal)
 * @param level  the signal's argument: the level 1-10 (On Tour arg)
 */
void cCounterNode::signal(int msg, float level)
{
    int bit = 0;
    int fire = 0;
    if (level == 1.0f)
        bit = 1;
    else if (level == 2.0f)
        bit = 2;
    else if (level == 3.0f)
        bit = 4;
    else if (level == 4.0f)
        bit = 8;
    else if (level == 5.0f)
        bit = 0x10;
    else if (level == 6.0f)
        bit = 0x20;
    else if (level == 7.0f)
        bit = 0x40;
    else if (level == 8.0f)
        bit = 0x80;
    else if (level == 9.0f)
        bit = 0x100;
    else if (level == 10.0f)
        bit = 0x200;
    if (msg == cCounterNode::kCounterSignal_Level)
    {
        int seenLevels = Counted;
        if ((seenLevels & bit) == 0)
        {
            fire = 1;
            Counted = seenLevels | bit;
        }
    }
    else if (msg == cCounterNode::kCounterSignal_LevelInOrder)
    {
        int seenLevels = Counted;
        if ((seenLevels & bit) == 0)
        {
            if (level == 1.0f)
            {
                fire = 1;
                Counted = seenLevels | 1;
            }
            else if (seenLevels & (bit >> 1))
            {
                fire = 1;
                Counted = seenLevels | bit;
            }
        }
    }
    else
    {
        fire = msg == cCounterNode::kCounterSignal_Count;
    }
    if (fire)
    {
        int remaining = Count;
        if (remaining > 0)
            Count = remaining - 1;
    }
}
#endif

//100%
INCLUDE_ASM("object/counternode", writeToReplayFrame__12cCounterNodeP14cBxReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes a counter node's state to a replay frame.
 *
 * Writes the instance-node part with cInstanceNode::writeToReplayFrame(), then the 8 bytes at offset 0x1C (the
 * count and the signal-level bits) through the stream's write virtual (slot 1).
 *
 * @param stream  replay stream to write to
 */
void cCounterNode::writeToReplayFrame(cBxReplayFrame* stream)
{
    cInstanceNode::writeToReplayFrame(stream);
    stream->write((const char*)&Count, 0x8);
}
#endif
