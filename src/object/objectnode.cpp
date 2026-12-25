#include "common.h"
#include "object/being.h"
#include "object/multisplinemodifier.h"
#include "world/instancerecord.h"
#include "ai/rider.h"
#include "bx/appman.h"
#include "object/objectnode.h"
#include "render/particle.h"
#include "object/modifierblock.h"
#include "object/physicsmodifier.h"
#include "object/particlenode.h"
#include "replay/bxreplayframe.h"
#include "object/positionmodifier.h"
#include "object/parentmodifier.h"
#include "object/magnetmodifier.h"
#include "object/avasplinemodifier.h"
#include "object/movenode.h"
#include "object/effectmodifier.h"
#include "visualfx/avalanche.h"
#include "object/splinemodifier.h"
#include "object/boostmodifier.h"

#ifdef SKIP_ASM
struct cMoveNode;
#endif

//100%
INCLUDE_ASM("object/objectnode", __11cObjectNodeiP15tInstanceRecordii);
#ifdef SKIP_ASM
struct sMoveFlags_6DB0 {
    char pad_0x00[0x8];
    unsigned int w;     // 0x8
};


/**
 * Constructs an object node (node type 17) for a placed instance.
 *
 * Runs the cMoveNode record constructor cMoveNode::cMoveNode and installs cObjectNode_vtbl. When the instance is forced visible or
 * the record flags have both bits 0x1 and 0x2, the flags get 0x4 and lose 0x2; for a solid object they get 0x20 and
 * lose 0x40.
 *
 * @param bucket  update bucket
 * @param instRecord  instance record
 * @param isSolid  solid flag
 * @param forceVisible  force the instance visible
 */
cObjectNode::cObjectNode(int bucket, tInstanceRecord* instRecord, int isSolid, int forceVisible)
    : cMoveNode(bucket, ATYPE_OBJECT, instRecord)
{
    if (forceVisible != 0 || (((sMoveFlags_6DB0*)Instance)->w & 3) == 3) {
        sMoveFlags_6DB0* recordFlags = (sMoveFlags_6DB0*)Instance;
        recordFlags->w = (recordFlags->w & ~2) | 4;
    }
    if (isSolid != 0) {
        sMoveFlags_6DB0* recordFlags = (sMoveFlags_6DB0*)Instance;
        recordFlags->w = (recordFlags->w & ~0x40) | 0x20;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("object/objectnode", __11cObjectNodeiP14cBxReplayFrame);
#ifdef SKIP_ASM
/**
 * Constructs an object node from a replay frame: cMoveNode::cMoveNode, then installs cObjectNode_vtbl.
 *
 * @param bucket  update bucket
 * @param stream  the replay frame, passed on to the cMoveNode replay constructor
 */
cObjectNode::cObjectNode(int bucket, cBxReplayFrame* stream) : cMoveNode(bucket, stream)
{
}
#endif

//99.29%
INCLUDE_ASM("object/objectnode", writeToReplayFrame__11cObjectNodeP14cBxReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes an object node to a replay frame by forwarding to cMoveNode::writeToReplayFrame.
 *
 * @param stream  the replay frame stream
 */
void cObjectNode::writeToReplayFrame(cBxReplayFrame* stream)
{
    cMoveNode::writeToReplayFrame(stream);
}
#endif
